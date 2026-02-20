"""
Standalone entry point for running the AI agent as a background service.

In a production deployment this process would periodically:
- Read latest sensor and weather data from the database
- Evaluate irrigation decisions
- Emit pump commands via MQTT (or write a decision table)
- Update crop health predictions and alerts
"""

from datetime import datetime, timedelta
from time import sleep
from typing import Dict, List

from sqlalchemy import create_engine, select
from sqlalchemy.orm import Session

from ai_agent.config import get_agent_settings
from ai_agent.crop_health_predictor import summarize_crop_health
from ai_agent.decision_engine import IrrigationDecision, decide_irrigation
from backend.config import get_settings as get_backend_settings
from backend.database.models import CropConfig, SensorReading, WeatherData
from backend.mqtt_handler import publish_pump_command


def _load_latest_crop_config(db: Session) -> Dict:
    row = db.execute(
        select(CropConfig).order_by(CropConfig.id.desc()).limit(1)
    ).scalar_one_or_none()
    if row is None:
        return {
            "crop_type": "generic",
            "soil_type": "loam",
            "growth_stage": "vegetative",
            "moisture_threshold": 2000.0,
            "water_level_threshold": 0.0,
        }
    return {
        "crop_type": row.crop_type,
        "soil_type": row.soil_type,
        "growth_stage": row.growth_stage,
        "moisture_threshold": row.moisture_threshold,
        "water_level_threshold": row.water_level_threshold,
    }


def _load_latest_weather(db: Session) -> Dict:
    row = db.execute(
        select(WeatherData).order_by(WeatherData.timestamp.desc()).limit(1)
    ).scalar_one_or_none()
    if row is None:
        return {}
    return {
        "temperature_c": row.temperature_c,
        "humidity_pct": row.humidity_pct,
        "precipitation_prob": row.precipitation_prob,
    }


def _load_recent_window(db: Session, minutes: int = 60) -> Dict[str, List[float]]:
    since = datetime.utcnow() - timedelta(minutes=minutes)
    rows = (
        db.query(SensorReading)
        .filter(SensorReading.timestamp >= since)
        .all()
    )
    soil_vals: List[float] = []
    temps: List[float] = []
    for r in rows:
        if r.sensor_id.startswith("soil"):
            soil_vals.append(float(r.value))
        elif r.sensor_id == "temperature":
            temps.append(float(r.value))
    return {
        "soil": soil_vals,
        "temperature_c": temps,
    }


def _latest_sensors_from_window(window: Dict[str, List[float]]) -> Dict[str, float]:
    latest: Dict[str, float] = {}
    # For the prototype we only need average soil value
    if window["soil"]:
        avg_soil = sum(window["soil"]) / len(window["soil"])
        latest["soil1"] = avg_soil
        latest["soil2"] = avg_soil
        latest["soil3"] = avg_soil
        latest["soil4"] = avg_soil
    return latest


def run_loop(interval_seconds: int = 300) -> None:
    agent_settings = get_agent_settings()
    engine = create_engine(agent_settings.database_url, future=True)

    backend_settings = get_backend_settings()
    print("AI agent started; using DB:", agent_settings.database_url)

    while True:
        with Session(engine) as db:
            crop_cfg = _load_latest_crop_config(db)
            weather = _load_latest_weather(db)

            window = _load_recent_window(db, minutes=60)
            latest_sensors = _latest_sensors_from_window(window)

            decision: IrrigationDecision = decide_irrigation(
                latest_sensors=latest_sensors,
                crop_config=crop_cfg,
                latest_weather=weather,
            )

            health_summary = summarize_crop_health(window)

            print(
                f"[{datetime.utcnow().isoformat()}] Decision: {decision}, "
                f"health: {health_summary}"
            )

            # Emit pump commands according to decision
            for pump_id in decision.pumps:
                on = decision.duration_multiplier > 0.0
                publish_pump_command(pump_id, on)

        sleep(interval_seconds)


if __name__ == "__main__":
    run_loop()
