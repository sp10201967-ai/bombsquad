from dataclasses import dataclass
from typing import Dict, List, Optional

from ai_agent.threshold_manager import compute_moisture_threshold
from ai_agent.weather_analyzer import irrigation_factor_from_rain_probability


@dataclass
class IrrigationDecision:
    action: str  # "full", "partial", "minimal", "skip"
    pumps: List[int]
    duration_multiplier: float
    reason: str


def decide_irrigation(
    latest_sensors: Dict[str, float],
    crop_config: Dict,
    latest_weather: Optional[Dict],
) -> IrrigationDecision:
    """
    Core decision logic combining soil moisture, crop config, and weather.
    """
    soil_values = [
        latest_sensors.get("soil1"),
        latest_sensors.get("soil2"),
        latest_sensors.get("soil3"),
        latest_sensors.get("soil4"),
    ]
    soil_values = [v for v in soil_values if v is not None]

    if not soil_values:
        return IrrigationDecision(
            action="skip",
            pumps=[],
            duration_multiplier=0.0,
            reason="No soil moisture data available",
        )

    avg_soil = sum(soil_values) / len(soil_values)

    base_threshold = float(crop_config.get("moisture_threshold", 2000.0))
    soil_type = crop_config.get("soil_type", "loam")
    growth_stage = crop_config.get("growth_stage", "vegetative")

    moisture_threshold = compute_moisture_threshold(
        base_threshold=base_threshold,
        soil_type=soil_type,
        growth_stage=growth_stage,
    )

    precip_prob = 0.0
    if latest_weather is not None:
        precip_prob = float(latest_weather.get("precipitation_prob") or 0.0)

    ir_factor = irrigation_factor_from_rain_probability(precip_prob)

    if avg_soil >= moisture_threshold:
        return IrrigationDecision(
            action="skip",
            pumps=[],
            duration_multiplier=0.0,
            reason="Soil moisture above threshold",
        )

    if ir_factor == 0.0:
        return IrrigationDecision(
            action="skip",
            pumps=[],
            duration_multiplier=0.0,
            reason=f"High rain probability ({precip_prob:.1f}%)",
        )

    if ir_factor >= 1.0:
        action = "full"
    elif ir_factor >= 0.5:
        action = "partial"
    else:
        action = "minimal"

    return IrrigationDecision(
        action=action,
        pumps=[1, 2, 3, 4],
        duration_multiplier=ir_factor,
        reason=(
            f"Soil below threshold ({avg_soil:.0f} < {moisture_threshold:.0f}), "
            f"rain probability {precip_prob:.1f}% -> irrigation factor {ir_factor:.2f}"
        ),
    )
