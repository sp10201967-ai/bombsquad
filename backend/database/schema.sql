CREATE TABLE IF NOT EXISTS sensor_readings (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    device_id VARCHAR(64) NOT NULL,
    sensor_id VARCHAR(64) NOT NULL,
    value DOUBLE PRECISION NOT NULL,
    location VARCHAR(128),
    extra JSON
);

CREATE INDEX IF NOT EXISTS idx_sensor_readings_timestamp
    ON sensor_readings (timestamp);

CREATE TABLE IF NOT EXISTS pump_events (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    pump_id INTEGER NOT NULL,
    action VARCHAR(16) NOT NULL,
    duration_seconds DOUBLE PRECISION,
    reason TEXT
);

CREATE INDEX IF NOT EXISTS idx_pump_events_timestamp
    ON pump_events (timestamp);

CREATE TABLE IF NOT EXISTS weather_data (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    temperature_c DOUBLE PRECISION,
    humidity_pct DOUBLE PRECISION,
    precipitation_prob DOUBLE PRECISION,
    raw JSON
);

CREATE INDEX IF NOT EXISTS idx_weather_data_timestamp
    ON weather_data (timestamp);

CREATE TABLE IF NOT EXISTS satellite_images (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    image_url TEXT NOT NULL,
    crop_health_score DOUBLE PRECISION,
    image_metadata JSON
);

CREATE INDEX IF NOT EXISTS idx_satellite_images_timestamp
    ON satellite_images (timestamp);

CREATE TABLE IF NOT EXISTS crop_config (
    id SERIAL PRIMARY KEY,
    crop_type VARCHAR(64) NOT NULL,
    soil_type VARCHAR(64) NOT NULL,
    growth_stage VARCHAR(32) NOT NULL,
    moisture_threshold DOUBLE PRECISION NOT NULL,
    water_level_threshold DOUBLE PRECISION NOT NULL,
    config_json JSON
);

CREATE TABLE IF NOT EXISTS alerts (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    type VARCHAR(64) NOT NULL,
    message TEXT NOT NULL,
    severity VARCHAR(16) NOT NULL DEFAULT 'info',
    acknowledged BOOLEAN NOT NULL DEFAULT FALSE
);

CREATE INDEX IF NOT EXISTS idx_alerts_timestamp
    ON alerts (timestamp);
