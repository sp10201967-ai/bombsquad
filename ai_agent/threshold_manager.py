from typing import Dict


GROWTH_STAGE_MULTIPLIERS: Dict[str, float] = {
    "seedling": 1.5,
    "vegetative": 1.0,
    "flowering": 1.2,
    "mature": 0.8,
}


SOIL_WATER_RETENTION: Dict[str, float] = {
    # Relative water retention capacity coefficients
    "sandy": 0.8,
    "loam": 1.0,
    "clay": 1.2,
}


def compute_moisture_threshold(
    base_threshold: float,
    soil_type: str,
    growth_stage: str,
) -> float:
    soil_coeff = SOIL_WATER_RETENTION.get(soil_type.lower(), 1.0)
    stage_coeff = GROWTH_STAGE_MULTIPLIERS.get(growth_stage.lower(), 1.0)
    return base_threshold * soil_coeff * stage_coeff
