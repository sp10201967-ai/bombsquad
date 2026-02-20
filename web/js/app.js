async function refreshStatus() {
  const el = document.getElementById("backend-status");
  try {
    await Api.health();
    el.classList.remove("status-error", "status-unknown");
    el.classList.add("status-ok");
    el.textContent = "Backend: OK";
  } catch {
    el.classList.remove("status-ok", "status-unknown");
    el.classList.add("status-error");
    el.textContent = "Backend: DOWN";
  }
}

async function refreshSensorsAndHealth() {
  try {
    const sensors = await Api.sensorsCurrent();
    document.getElementById("soil1-val").textContent = sensors.soil1 ?? "-";
    document.getElementById("soil2-val").textContent = sensors.soil2 ?? "-";
    document.getElementById("soil3-val").textContent = sensors.soil3 ?? "-";
    document.getElementById("soil4-val").textContent = sensors.soil4 ?? "-";
    document.getElementById("temp-val").textContent = sensors.temperature_c ?? "-";
    document.getElementById("hum-val").textContent = sensors.humidity_pct ?? "-";
    document.getElementById("tank-val").textContent = sensors.tank_level_low ? "LOW" : "OK";
    document.getElementById("field-val").textContent = sensors.field_waterlogged ? "WET" : "OK";
  } catch (err) {
    console.error("Failed to load sensors", err);
  }

  try {
    const health = await Api.cropHealth();
    if (health && typeof health.health_score === "number") {
      document.getElementById("health-score").textContent = health.health_score.toFixed(2);
      document.getElementById("health-soil").textContent =
        health.avg_soil != null ? health.avg_soil.toFixed(0) : "-";
      document.getElementById("health-temp").textContent =
        health.latest_weather?.temperature_c != null
          ? health.latest_weather.temperature_c.toFixed(1)
          : "-";
    }
  } catch (err) {
    console.error("Failed to load crop health", err);
  }
}

async function refreshWeather() {
  try {
    const cur = await Api.weatherCurrent();
    document.getElementById("w-temp").textContent =
      cur.temperature_c != null ? cur.temperature_c.toFixed(1) : "-";
    document.getElementById("w-hum").textContent =
      cur.humidity_pct != null ? cur.humidity_pct.toFixed(0) : "-";
    document.getElementById("w-pop").textContent =
      cur.precipitation_prob != null ? cur.precipitation_prob.toFixed(0) : "-";
  } catch (err) {
    console.error("Failed to load current weather", err);
  }

  try {
    const forecast = await Api.weatherForecast();
    document.getElementById("weather-forecast").textContent = JSON.stringify(
      forecast,
      null,
      2
    );
  } catch (err) {
    console.error("Failed to load forecast", err);
  }
}

async function refreshAlerts() {
  try {
    const alerts = await Api.alerts();
    const list = document.getElementById("alerts-list");
    list.innerHTML = "";
    alerts.forEach((a) => {
      const li = document.createElement("li");
      li.classList.add(`severity-${a.severity || "info"}`);
      li.innerHTML = `<span class="severity">${a.severity || "info"}</span>${new Date(
        a.timestamp
      ).toLocaleString()} – ${a.message}`;
      list.appendChild(li);
    });
  } catch (err) {
    console.error("Failed to load alerts", err);
  }
}

window.addEventListener("DOMContentLoaded", () => {
  Charts.initCharts();
  Controls.bindCropConfigForm();

  refreshStatus();
  refreshSensorsAndHealth();
  Charts.refreshCharts();
  refreshWeather();
  refreshAlerts();

  setInterval(refreshStatus, 15000);
  setInterval(refreshSensorsAndHealth, 5000);
  setInterval(Charts.refreshCharts, 30000);
  setInterval(refreshWeather, 600000);
  setInterval(refreshAlerts, 30000);
});
