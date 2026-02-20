from datetime import datetime

from sqlalchemy import (
    Boolean,
    Column,
    DateTime,
    Float,
    Integer,
    JSON,
    String,
    Text,
)

from backend.database import Base


class SensorReading(Base):
    __tablename__ = "sensor_readings"

    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True, nullable=False)
    device_id = Column(String(64), index=True, nullable=False)
    sensor_id = Column(String(64), index=True, nullable=False)
    value = Column(Float, nullable=False)
    location = Column(String(128), nullable=True)
    extra = Column(JSON, nullable=True)


class PumpEvent(Base):
    __tablename__ = "pump_events"

    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True, nullable=False)
    pump_id = Column(Integer, nullable=False)
    action = Column(String(16), nullable=False)  # "on" or "off"
    duration_seconds = Column(Float, nullable=True)
    reason = Column(Text, nullable=True)


class WeatherData(Base):
    __tablename__ = "weather_data"

    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True, nullable=False)
    temperature_c = Column(Float, nullable=True)
    humidity_pct = Column(Float, nullable=True)
    precipitation_prob = Column(Float, nullable=True)
    raw = Column(JSON, nullable=True)


class SatelliteImage(Base):
    __tablename__ = "satellite_images"

    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True, nullable=False)
    image_url = Column(Text, nullable=False)
    crop_health_score = Column(Float, nullable=True)
    image_metadata = Column(JSON, nullable=True)


class CropConfig(Base):
    __tablename__ = "crop_config"

    id = Column(Integer, primary_key=True, index=True)
    crop_type = Column(String(64), nullable=False)
    soil_type = Column(String(64), nullable=False)
    growth_stage = Column(String(32), nullable=False)
    moisture_threshold = Column(Float, nullable=False)
    water_level_threshold = Column(Float, nullable=False)
    config_json = Column(JSON, nullable=True)


class Alert(Base):
    __tablename__ = "alerts"

    id = Column(Integer, primary_key=True, index=True)
    timestamp = Column(DateTime, default=datetime.utcnow, index=True, nullable=False)
    type = Column(String(64), nullable=False)
    message = Column(Text, nullable=False)
    severity = Column(String(16), nullable=False, default="info")
    acknowledged = Column(Boolean, default=False, nullable=False)
