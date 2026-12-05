"""Settings, read from environment variables or Backend_py/.env (see .env.example)."""

import os
from pathlib import Path

from dotenv import load_dotenv

BACKEND_DIR = Path(__file__).resolve().parent
load_dotenv(BACKEND_DIR / ".env")

# The app's own connection: reads and writes models, model_files and the large objects
DATABASE_URL = os.getenv("DATABASE_URL", "postgresql://localhost:5432/AssetLibrary")

# The agent's connection, as the read-only llm_reader role (SELECT on models / model_files only)
LLM_DATABASE_URL = os.getenv("LLM_DATABASE_URL", "")

OPENROUTER_URL = os.getenv("OPENROUTER_URL", "https://openrouter.ai/api/v1/chat/completions")
OPENROUTER_MODEL = os.getenv("OPENROUTER_MODEL", "openai/gpt-6-luna")   # GPT-6 Luna
OPENROUTER_TIMEOUT = float(os.getenv("OPENROUTER_TIMEOUT", "60"))

HOST = os.getenv("BACKEND_HOST", "127.0.0.1")
PORT = int(os.getenv("BACKEND_PORT", "8765"))

# A model's main file has one of these formats; anything uploaded with it is a companion file
GEOMETRY_FORMATS = {"gltf", "glb", "obj", "stl", "fbx", "dae", "ply", "3ds", "blend"}
CHARACTER_CATEGORY = "Character"
