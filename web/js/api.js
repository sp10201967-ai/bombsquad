const Api = (() => {
  const BASE = "";

  async function getJson(path) {
    const res = await fetch(BASE + path);
    if (!res.ok) throw new Error(`GET ${path} failed: ${res.status}`);
    return res.json();
  }

  async function postJson(path, body) {
    const res = await fetch(BASE + path, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(body),
    });
    if (!res.ok) throw new Error(`POST ${path} failed: ${res.status}`);
    return res.json();
  }

  return {
    health: () => getJson("/health"),
    sensorsCurrent: () => getJson("/api/sensors/current"),
    sensorHistory: (sensorId, limit = 100) =>
      getJson(`/api/sensors/history?sensor_id=${encodeURIComponent(sensorId)}&limit=${limit}`),
    weatherCurrent: () => getJson("/api/weather/current"),
    weatherForecast: () => getJson("/api/weather/forecast"),
    cropHealth: () => getJson("/api/crop/health"),
    alerts: () => getJson("/api/alerts"),
    controlPump: (pumpId, on) =>
      postJson("/api/pumps/control", { pump_id: pumpId, on }),
    setCropConfig: (config) => postJson("/api/crop/config", config),
  };
})();
