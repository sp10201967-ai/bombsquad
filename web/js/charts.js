const Charts = (() => {
  let soilChart;
  let tempChart;

  function initCharts() {
    const soilCtx = document.getElementById("soil-chart").getContext("2d");
    const tempCtx = document.getElementById("temp-chart").getContext("2d");

    soilChart = new Chart(soilCtx, {
      type: "line",
      data: {
        labels: [],
        datasets: [
          {
            label: "Soil Moisture (Zone 1)",
            data: [],
            borderColor: "#22c55e",
            backgroundColor: "rgba(34,197,94,0.15)",
            tension: 0.25,
          },
        ],
      },
      options: {
        responsive: true,
        plugins: { legend: { labels: { color: "#e5e7eb" } } },
        scales: {
          x: { ticks: { color: "#9ca3af" } },
          y: { ticks: { color: "#9ca3af" } },
        },
      },
    });

    tempChart = new Chart(tempCtx, {
      type: "line",
      data: {
        labels: [],
        datasets: [
          {
            label: "Temperature (°C)",
            data: [],
            borderColor: "#38bdf8",
            backgroundColor: "rgba(56,189,248,0.15)",
            tension: 0.25,
          },
        ],
      },
      options: {
        responsive: true,
        plugins: { legend: { labels: { color: "#e5e7eb" } } },
        scales: {
          x: { ticks: { color: "#9ca3af" } },
          y: { ticks: { color: "#9ca3af" } },
        },
      },
    });
  }

  async function refreshCharts() {
    try {
      const soilHistory = await Api.sensorHistory("soil1", 50);
      const tempHistory = await Api.sensorHistory("temperature", 50);

      soilChart.data.labels = soilHistory
        .map((p) => new Date(p.timestamp).toLocaleTimeString())
        .reverse();
      soilChart.data.datasets[0].data = soilHistory.map((p) => p.value).reverse();
      soilChart.update("none");

      tempChart.data.labels = tempHistory
        .map((p) => new Date(p.timestamp).toLocaleTimeString())
        .reverse();
      tempChart.data.datasets[0].data = tempHistory.map((p) => p.value).reverse();
      tempChart.update("none");
    } catch (err) {
      console.error("Failed to refresh charts", err);
    }
  }

  return { initCharts, refreshCharts };
})();
