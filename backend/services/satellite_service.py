from datetime import datetime
from typing import Any, Dict, Optional

import httpx
from sqlalchemy.orm import Session

from backend.config import get_settings
from backend.database.models import SatelliteImage


async def fetch_latest_satellite_image(db: Session) -> Optional[SatelliteImage]:
    """
    Fetch metadata for the latest satellite image using a simple NASA endpoint.

    This is a placeholder implementation using NASA's Earth assets API; in a real
    deployment, you would tailor the request to your AOI and product (e.g., Landsat).
    """
    settings = get_settings()
    if not settings.nasa_api_key:
        return None

    # Example: NASA Earth assets (metadata only). Replace lat/lon with field coordinates.
    url = (
        "https://api.nasa.gov/planetary/earth/assets"
        f"?lat={settings.openweather_lat}&lon={settings.openweather_lon}"
        f"&dim=0.1&api_key={settings.nasa_api_key}"
    )
    async with httpx.AsyncClient(timeout=15.0) as client:
        resp = await client.get(url)
        resp.raise_for_status()
        data: Dict[str, Any] = resp.json()

    image_url = data.get("url")
    if not image_url:
        return None

    # Crop health score is a placeholder; real implementation would compute NDVI, etc.
    crop_health_score = None

    row = SatelliteImage(
        timestamp=datetime.utcnow(),
        image_url=image_url,
        crop_health_score=crop_health_score,
        image_metadata=data,
    )
    db.add(row)
    db.commit()
    db.refresh(row)

    return row
