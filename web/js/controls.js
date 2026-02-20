const Controls = (() => {
  async function setPump(pumpId, on) {
    try {
      await Api.controlPump(pumpId, on);
      alert(`Pump ${pumpId} turned ${on ? "ON" : "OFF"}`);
    } catch (err) {
      console.error("Pump control failed", err);
      alert("Failed to control pump; see console for details.");
    }
  }

  function bindCropConfigForm() {
    const form = document.getElementById("crop-config-form");
    const status = document.getElementById("crop-config-status");
    if (!form) return;

    form.addEventListener("submit", async (e) => {
      e.preventDefault();
      const data = Object.fromEntries(new FormData(form).entries());
      data.moisture_threshold = Number(data.moisture_threshold);
      data.water_level_threshold = Number(data.water_level_threshold);

      status.textContent = "Saving configuration...";
      try {
        await Api.setCropConfig(data);
        status.textContent = "Configuration saved.";
      } catch (err) {
        console.error("Failed to save crop config", err);
        status.textContent = "Error saving configuration.";
      }
    });
  }

  return {
    setPump,
    bindCropConfigForm,
  };
})();
