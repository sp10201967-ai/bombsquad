import os
from functools import lru_cache
from pydantic import BaseModel


class AgentSettings(BaseModel):
    database_url: str = os.getenv(
        "DATABASE_URL",
        "postgresql+psycopg2://irrigation:irrigation@localhost:5432/irrigation",
    )

    openweather_api_key: str = os.getenv("OPENWEATHER_API_KEY", "")
    nasa_api_key: str = os.getenv("NASA_API_KEY", "")


@lru_cache(maxsize=1)
def get_agent_settings() -> AgentSettings:
    return AgentSettings()
