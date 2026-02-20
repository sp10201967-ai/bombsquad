from typing import Dict


def irrigation_factor_from_rain_probability(precip_prob: float) -> float:
    """
    Map probability of precipitation (0-100) to an irrigation factor:
    - 0-30%: 1.0 (full watering)
    - 30-70%: 0.5 (partial)
    - 70-90%: 0.25 (minimal)
    - 90%+: 0.0 (skip)
    """
    if precip_prob >= 90.0:
        return 0.0
    if precip_prob >= 70.0:
        return 0.25
    if precip_prob >= 30.0:
        return 0.5
    return 1.0


def summarize_weather(weather_row: Dict) -> Dict:
    return {
        "temperature_c": weather_row.get("temperature_c"),
        "humidity_pct": weather_row.get("humidity_pct"),
        "precipitation_prob": weather_row.get("precipitation_prob", 0.0),
    }
