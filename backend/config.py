import os
from functools import lru_cache
from pydantic import BaseModel


class Settings(BaseModel):
    app_name: str = "Smart Irrigation Backend"

    database_url: str = os.getenv(
        "DATABASE_URL",
        "postgresql+psycopg2://irrigation:irrigation@localhost:5432/irrigation",
    )

    mqtt_broker_host: str = os.getenv("MQTT_BROKER_HOST", "broker.hivemq.com")
    mqtt_broker_port: int = int(os.getenv("MQTT_BROKER_PORT", "1883"))

    mqtt_topic_sensor_data: str = os.getenv(
        "MQTT_TOPIC_SENSOR_DATA", "smart_irrigation/sensors"
    )
    mqtt_topic_pump_commands: str = os.getenv(
        "MQTT_TOPIC_PUMP_COMMANDS", "smart_irrigation/commands/pumps"
    )
    mqtt_topic_threshold_update: str = os.getenv(
        "MQTT_TOPIC_THRESHOLD_UPDATE", "smart_irrigation/config/thresholds"
    )

    openweather_api_key: str = os.getenv("OPENWEATHER_API_KEY", "")
    openweather_lat: float = float(os.getenv("OPENWEATHER_LAT", "0.0"))
    openweather_lon: float = float(os.getenv("OPENWEATHER_LON", "0.0"))

    nasa_api_key: str = os.getenv("NASA_API_KEY", "")


@lru_cache(maxsize=1)
def get_settings() -> Settings:
    return Settings()
