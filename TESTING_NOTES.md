## Smart Irrigation System - Testing Checklist

- **Firmware & Hardware**
  - Flash ESP32 firmware from `firmware/` using PlatformIO or Arduino CLI.
  - Verify sensor wiring matches pin mapping in `config.h`.
  - Open serial monitor at 115200 baud and confirm periodic sensor logs.
  - Disconnect WiFi and confirm:
    - No MQTT publishes occur.
    - `handleOfflineControl` still drives pumps based on soil moisture and water level.
  - Reconnect WiFi and confirm normal operation resumes.

- **Backend**
  - Start PostgreSQL and create database using `backend/database/schema.sql`.
  - Install `backend/requirements.txt` and run `uvicorn backend.main:app`.
  - Confirm `/health` returns `{"status":"ok"}`.
  - Watch that sensor readings from ESP32 appear in `sensor_readings` table.

- **AI Agent**
  - Install `ai_agent/requirements.txt`.
  - Run `python -m ai_agent.main` and observe logged decisions and crop health summaries.
  - Verify MQTT pump commands are published when irrigation is requested.

- **Web Dashboard**
  - Serve `web/` via a simple static server (or FastAPI static files).
  - Open the dashboard and verify:
    - Live sensor values update.
    - Soil/temperature charts populate from history.
    - Weather and forecast widgets show OpenWeatherMap data.
    - Manual pump ON/OFF buttons send commands and pumps react.
    - Crop configuration form saves without errors.
    - Alerts list displays any active alerts from the backend.

- **End-to-End**
  - Simulate different soil moisture levels (by wetting/drying probes) and verify:
    - AI agent decisions (full/partial/minimal/skip) follow rain probability rules.
    - Pump activity aligns with thresholds and growth stage configuration.
  - Confirm offline summaries are persisted and that the system behaves safely if WiFi fails.
