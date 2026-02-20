from typing import Dict, List


def simple_health_score(
    recent_soil_values: List[float],
    recent_temps: List[float],
) -> float:
    """
    Very lightweight heuristic health score from 0-1 based on ranges of
    soil moisture and temperature, intended as a placeholder for a learned model.
    """
    if not recent_soil_values or not recent_temps:
        return 0.5

    avg_soil = sum(recent_soil_values) / len(recent_soil_values)
    avg_temp = sum(recent_temps) / len(recent_temps)

    soil_score = max(0.0, min(1.0, (avg_soil - 1500.0) / 2000.0))
    temp_score = max(0.0, min(1.0, 1.0 - abs(avg_temp - 25.0) / 20.0))

    return (soil_score + temp_score) / 2.0


def summarize_crop_health(data_window: Dict[str, list]) -> Dict:
    soil_vals = data_window.get("soil", [])
    temps = data_window.get("temperature_c", [])
    score = simple_health_score(soil_vals, temps)
    return {
        "health_score": score,
        "avg_soil": sum(soil_vals) / len(soil_vals) if soil_vals else None,
        "avg_temp": sum(temps) / len(temps) if temps else None,
    }
