from datetime import datetime
from typing import Any, Dict, Optional

import httpx
from sqlalchemy.orm import Session

from backend.config import get_settings
from backend.database.models import WeatherData


async def fetch_and_store_current_weather(db: Session) -> Optional[WeatherData]:
    settings = get_settings()
    if not settings.openweather_api_key:
        return None

    url = (
        "https://api.openweathermap.org/data/2.5/weather"
        f"?lat={settings.openweather_lat}&lon={settings.openweather_lon}"
        f"&appid={settings.openweather_api_key}&units=metric"
    )
    async with httpx.AsyncClient(timeout=10.0) as client:
        resp = await client.get(url)
        resp.raise_for_status()
        data: Dict[str, Any] = resp.json()

    temperature = float(data["main"]["temp"])
    humidity = float(data["main"]["humidity"])

    weather = WeatherData(
        timestamp=datetime.utcnow(),
        temperature_c=temperature,
        humidity_pct=humidity,
        precipitation_prob=None,
        raw=data,
    )
    db.add(weather)
    db.commit()
    db.refresh(weather)

    return weather


async def fetch_forecast(db: Session) -> Dict[str, Any]:
    """Fetch forecast and persist the most relevant summary row."""
    settings = get_settings()
    if not settings.openweather_api_key:
        return {}

    url = (
        "https://api.openweathermap.org/data/2.5/forecast"
        f"?lat={settings.openweather_lat}&lon={settings.openweather_lon}"
        f"&appid={settings.openweather_api_key}&units=metric"
    )
    async with httpx.AsyncClient(timeout=10.0) as client:
        resp = await client.get(url)
        resp.raise_for_status()
        data: Dict[str, Any] = resp.json()

    # Approximate precipitation probability from first forecast entry if present
    precip_prob = None
    first = (data.get("list") or [{}])[0]
    if "pop" in first:
        precip_prob = float(first["pop"]) * 100.0

    row = WeatherData(
        timestamp=datetime.utcnow(),
        temperature_c=first.get("main", {}).get("temp"),
        humidity_pct=first.get("main", {}).get("humidity"),
        precipitation_prob=precip_prob,
        raw=data,
    )
    db.add(row)
    db.commit()
    db.refresh(row)

    return data
