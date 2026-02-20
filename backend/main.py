from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles

from backend.api.routes import router as api_router
from backend.config import get_settings
from backend.database import Base, engine
from backend.mqtt_handler import start_mqtt_loop


def create_app() -> FastAPI:
    settings = get_settings()

    Base.metadata.create_all(bind=engine)

    app = FastAPI(title=settings.app_name)

    app.add_middleware(
        CORSMiddleware,
        allow_origins=["*"],
        allow_credentials=True,
        allow_methods=["*"],
        allow_headers=["*"],
    )

    app.include_router(api_router)

    @app.get("/health")
    async def health():
        return {"status": "ok"}

    app.mount("/", StaticFiles(directory="web", html=True), name="web")

    @app.on_event("startup")
    def _startup():
        start_mqtt_loop()

    return app


app = create_app()
