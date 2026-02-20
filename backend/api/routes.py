from datetime import datetime
from typing import Any, Dict, List, Optional

from fastapi import APIRouter, Depends, HTTPException, Query
from sqlalchemy.orm import Session

from backend.database import get_db
from backend.database.models import Alert, CropConfig, PumpEvent, SensorReading, WeatherData
from backend.mqtt_handler import get_latest_readings, publish_pump_command
from backend.services.weather_service import fetch_and_store_current_weather, fetch_forecast
from backend.services.satellite_service import fetch_latest_satellite_image

router = APIRouter(prefix="/api")


@router.get("/sensors/current")
def get_current_sensors() -> Dict[str, Any]:
    return get_latest_readings()


@router.get("/sensors/history")
def get_sensor_history(
    sensor_id: str = Query(..., description="Sensor ID, e.g., soil1"),
    limit: int = Query(100, ge=1, le=1000),
    db: Session = Depends(get_db),
) -> List[Dict[str, Any]]:
    rows = (
        db.query(SensorReading)
        .filter(SensorReading.sensor_id == sensor_id)
        .order_by(SensorReading.timestamp.desc())
        .limit(limit)
        .all()
    )
    return [
        {
            "timestamp": r.timestamp.isoformat(),
            "sensor_id": r.sensor_id,
            "value": r.value,
        }
        for r in rows
    ]


@router.post("/pumps/control")
def control_pump(
    payload: Dict[str, Any],
    db: Session = Depends(get_db),
) -> Dict[str, Any]:
    pump_id = int(payload.get("pump_id", 0))
    on = bool(payload.get("on", False))
    if pump_id not in (1, 2, 3, 4):
        raise HTTPException(status_code=400, detail="pump_id must be 1-4")

    publish_pump_command(pump_id, on)

    event = PumpEvent(
        pump_id=pump_id,
        action="on" if on else "off",
        duration_seconds=None,
        reason=payload.get("reason"),
    )
    db.add(event)
    db.commit()

    return {"status": "ok"}


@router.get("/weather/current")
async def api_weather_current(db: Session = Depends(get_db)) -> Dict[str, Any]:
    row: Optional[WeatherData] = (
        db.query(WeatherData).order_by(WeatherData.timestamp.desc()).first()
    )
    if row is None or (datetime.utcnow() - row.timestamp).total_seconds() > 1800:
        row = await fetch_and_store_current_weather(db)  # type: ignore[arg-type]

    if row is None:
        return {}

    return {
        "timestamp": row.timestamp.isoformat(),
        "temperature_c": row.temperature_c,
        "humidity_pct": row.humidity_pct,
        "precipitation_prob": row.precipitation_prob,
    }


@router.get("/weather/forecast")
async def api_weather_forecast(db: Session = Depends(get_db)) -> Dict[str, Any]:
    data = await fetch_forecast(db)  # type: ignore[arg-type]
    return data


@router.get("/crop/health")
async def api_crop_health(db: Session = Depends(get_db)) -> Dict[str, Any]:
    """
    Lightweight crop health endpoint.

    A more advanced version would invoke ML models from the ai_agent package.
    For now, we compute a simple heuristic score based on recent soil moisture and weather.
    """
    latest_sensors = get_latest_readings()
    weather: Optional[WeatherData] = (
        db.query(WeatherData).order_by(WeatherData.timestamp.desc()).first()
    )

    soil_values = [
        latest_sensors.get("soil1"),
        latest_sensors.get("soil2"),
        latest_sensors.get("soil3"),
        latest_sensors.get("soil4"),
    ]
    soil_values = [v for v in soil_values if v is not None]

    avg_soil = sum(soil_values) / len(soil_values) if soil_values else None

    health_score = 0.5
    if avg_soil is not None and weather is not None:
        # Very crude heuristic: closer soil moisture to mid-range and mild temperature = better
        normalized_soil = max(0.0, min(1.0, (avg_soil - 1500.0) / 2000.0))
        temp_penalty = abs((weather.temperature_c or 25.0) - 25.0) / 20.0
        health_score = max(0.0, min(1.0, normalized_soil * (1.0 - temp_penalty)))

    return {
        "health_score": health_score,
        "avg_soil": avg_soil,
        "latest_weather": {
            "temperature_c": getattr(weather, "temperature_c", None),
            "humidity_pct": getattr(weather, "humidity_pct", None),
            "precipitation_prob": getattr(weather, "precipitation_prob", None),
        },
    }


@router.post("/crop/config")
def api_set_crop_config(payload: Dict[str, Any], db: Session = Depends(get_db)) -> Dict[str, Any]:
    crop_type = payload.get("crop_type")
    soil_type = payload.get("soil_type")
    growth_stage = payload.get("growth_stage")
    moisture_threshold = payload.get("moisture_threshold")
    water_level_threshold = payload.get("water_level_threshold")

    if not all([crop_type, soil_type, growth_stage, moisture_threshold, water_level_threshold]):
        raise HTTPException(status_code=400, detail="Missing fields in crop config")

    cfg = CropConfig(
        crop_type=crop_type,
        soil_type=soil_type,
        growth_stage=growth_stage,
        moisture_threshold=float(moisture_threshold),
        water_level_threshold=float(water_level_threshold),
        config_json=payload,
    )
    db.add(cfg)
    db.commit()

    return {"status": "ok", "id": cfg.id}


@router.get("/alerts")
def api_get_alerts(
    only_active: bool = Query(True),
    db: Session = Depends(get_db),
) -> List[Dict[str, Any]]:
    q = db.query(Alert).order_by(Alert.timestamp.desc())
    if only_active:
        q = q.filter(Alert.acknowledged.is_(False))
    rows = q.all()
    return [
        {
            "id": r.id,
            "timestamp": r.timestamp.isoformat(),
            "type": r.type,
            "message": r.message,
            "severity": r.severity,
            "acknowledged": r.acknowledged,
        }
        for r in rows
    ]
