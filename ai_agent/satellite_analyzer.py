from typing import Dict


def estimate_crop_health_from_satellite(metadata: Dict) -> float:
    """
    Placeholder function which, in a real system, would compute NDVI or other
    vegetation indices from multispectral imagery.

    For now, return a mid-range score and rely on ground sensors more heavily.
    """
    # In a full implementation, parse metadata and compute a better estimate.
    return 0.6
