import threading
from typing import Dict, Optional

import paho.mqtt.client as mqtt
from sqlalchemy.orm import Session

from backend.config import get_settings
from backend.database import SessionLocal
from backend.database.models import SensorReading

settings = get_settings()

_client: Optional[mqtt.Client] = None
_latest_readings: Dict[str, float] = {}


def _on_connect(client: mqtt.Client, _userdata, _flags, rc: int):
    if rc == 0:
        client.subscribe(settings.mqtt_topic_sensor_data)
    else:
        # Connection failed; nothing else to do here in library code
        pass


def _on_message(client: mqtt.Client, _userdata, msg: mqtt.MQTTMessage):
    """
    Expected payload format from firmware:
    ts,soil1,soil2,soil3,soil4,temp,hum,tankLow,fieldWaterlogged
    """
    payload = msg.payload.decode("utf-8").strip()
    parts = payload.split(",")
    if len(parts) < 9:
        return

    try:
        ts_ms = int(parts[0])
        soil_values = list(map(float, parts[1:5]))
        temp_c = float(parts[5])
        hum = float(parts[6])
        tank_low = bool(int(parts[7]))
        field_waterlogged = bool(int(parts[8]))
    except (ValueError, IndexError):
        return

    # Update in-memory latest readings summary
    _latest_readings.update(
        {
            "soil1": soil_values[0],
            "soil2": soil_values[1],
            "soil3": soil_values[2],
            "soil4": soil_values[3],
            "temperature_c": temp_c,
            "humidity_pct": hum,
            "tank_level_low": 1 if tank_low else 0,
            "field_waterlogged": 1 if field_waterlogged else 0,
            "timestamp_ms": ts_ms,
        }
    )

    # Persist readings to database
    db: Session = SessionLocal()
    try:
        sensor_ids = [
            "soil1",
            "soil2",
            "soil3",
            "soil4",
            "temperature",
            "humidity",
            "tank_level_low",
            "field_waterlogged",
        ]
        values = soil_values + [temp_c, hum, int(tank_low), int(field_waterlogged)]

        for sensor_id, value in zip(sensor_ids, values):
            row = SensorReading(
                device_id="esp32-node-1",
                sensor_id=sensor_id,
                value=float(value),
            )
            db.add(row)

        db.commit()
    finally:
        db.close()


def start_mqtt_loop() -> None:
    global _client
    if _client is not None:
        return

    client = mqtt.Client()
    client.on_connect = _on_connect
    client.on_message = _on_message

    client.connect(settings.mqtt_broker_host, settings.mqtt_broker_port, keepalive=60)

    _client = client

    thread = threading.Thread(target=client.loop_forever, daemon=True)
    thread.start()


def get_latest_readings() -> Dict[str, float]:
    return dict(_latest_readings)


def publish_pump_command(pump_id: int, on: bool) -> None:
    if _client is None:
        return
    payload = f"{pump_id}:{1 if on else 0}"
    _client.publish(settings.mqtt_topic_pump_commands, payload)
