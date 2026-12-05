#fastapi file for LLM Calls/ database calls/ and backend functionality calls---
"""Asset Library backend (FastAPI).
"""

from __future__ import annotations

from contextlib import asynccontextmanager
from pathlib import PurePosixPath
from urllib.parse import quote
from uuid import UUID

import psycopg
import psycopg_pool
import uvicorn
from fastapi import FastAPI, File, Form, HTTPException, Request, Response, UploadFile
from fastapi.responses import JSONResponse

import API_Encyption
import config
import database
from LLM_py import agent
from LLM_py import sketch
from schemas import (AgentRequest, SketchRequest, CategoryIn, CategoryInfo, CategoryOut, AgentResponse, ApiKeyIn, ApiKeyStatus, ModelCreate, ModelFileOut,
                     ModelOut, ModelUpdate)


@asynccontextmanager
async def lifespan(_: FastAPI):
    database.open_pools()
    yield
    database.close_pools()


# Telemetry off: nothing here exports it, and FastAPI 0.165 breaks with opentelemetry-api 1.46
app = FastAPI(title="Asset Library backend", version="1.0", lifespan=lifespan,
              telemetry={"tracing": False, "metrics": False, "logs": False})


@app.exception_handler(psycopg.OperationalError)
@app.exception_handler(psycopg_pool.PoolTimeout)
async def database_unavailable(_: Request, error: Exception):
    return JSONResponse(status_code=503, content={
        "detail": "Can't reach the database. Is Postgres running, and is Backend_py/.env right?"})


@app.exception_handler(agent.AgentError)
async def agent_failed(_: Request, error: agent.AgentError):
    return JSONResponse(status_code=error.status, content={"detail": str(error)})


@app.get("/health")
def health():
    return {"status": "ok", "agent_database": bool(config.LLM_DATABASE_URL), "model": config.OPENROUTER_MODEL}


# Models

@app.get("/models", response_model=list[ModelOut])
def list_models(category: str | None = None, parent: UUID | None = None):
    return database.list_models(category, parent)


@app.post("/models", response_model=ModelOut, status_code=201)
def create_model(model: ModelCreate):
    try:
        return database.create_model(model.model_name.strip(), model.description, model.category.strip(),
                                     model.parent_character_id, model.owner_user_id)
    except ValueError as error:
        raise HTTPException(422, str(error)) from error


@app.get("/models/{model_id}", response_model=ModelOut)
def get_model(model_id: UUID):
    model = database.get_model(model_id)
    if model is None:
        raise HTTPException(404, "Model not found")
    return model


@app.patch("/models/{model_id}", response_model=ModelOut)
def update_model(model_id: UUID, changes: ModelUpdate):
    fields = changes.model_dump(include=changes.model_fields_set)
    for required in ("model_name", "category"):
        if required in fields and fields[required] is None:
            raise HTTPException(422, f"{required} can't be empty")
    if not fields:
        return get_model(model_id)
    try:
        model = database.update_model(model_id, fields)
    except ValueError as error:
        raise HTTPException(422, str(error)) from error
    if model is None:
        raise HTTPException(404, "Model not found")
    return model


@app.delete("/models/{model_id}", status_code=204)
def delete_model(model_id: UUID):
    if not database.delete_model(model_id):
        raise HTTPException(404, "Model not found")
    return Response(status_code=204)


# Closet categories 

@app.get("/categories", response_model=list[CategoryInfo])
def list_categories():
    return database.list_categories()


@app.delete("/categories/{name}", status_code=204)
def delete_category(name: str):
    result, stored, used = database.delete_category(name.strip())
    if result == "default":
        raise HTTPException(409, f'"{stored}" is a built-in drawer and can\'t be deleted')
    if result == "in_use":
        raise HTTPException(409, f'"{stored}" still has {used} item{"s" if used != 1 else ""}: '
                                 "move or delete them first")
    return Response(status_code=204)


@app.post("/categories", response_model=CategoryOut, status_code=201)
def add_category(body: CategoryIn, response: Response):
    name = body.name.strip()
    if name.lower() == config.CHARACTER_CATEGORY.lower():
        raise HTTPException(422, '"Character" is reserved for characters')
    stored, created = database.add_category(name)
    if not created:
        response.status_code = 200
    return {"name": stored, "created": created}


#  Files 

def _clean_name(name: str) -> str:
    """A relative path like "textures/skin.png" (glTF files refer to their files that way)."""
    path = PurePosixPath(name.replace("\\", "/"))
    parts = [p for p in path.parts if p not in ("", ".", "/")]
    if not parts or ".." in parts:
        raise HTTPException(422, f"Bad file name: {name!r}")
    cleaned = "/".join(parts)
    if len(cleaned) > 100:
        raise HTTPException(422, f"File name is longer than 100 characters: {cleaned!r}")
    return cleaned


def _guess_role(file_name: str) -> str:
    extension = PurePosixPath(file_name).suffix.lower().lstrip(".")
    if extension in config.GEOMETRY_FORMATS or extension == "bin":
        return "geometry"
    if extension == "mtl":
        return "material"
    return "texture"


@app.post("/models/{model_id}/files", response_model=list[ModelFileOut], status_code=201)
async def upload_files(model_id: UUID,
                       files: list[UploadFile] = File(...),
                       names: list[str] | None = Form(None),
                       roles: list[str] | None = Form(None),
                       texture_types: list[str] | None = Form(None)):
    """names[i] / roles[i] / texture_types[i] go with files[i]; all are optional.
    roles: geometry (model file, .bin), material (files the model refers to: .mtl, its images),
    texture (textures picked in Upload Model).
    texture_types: "diffuse" or "specular" for a texture ("" otherwise); saved in model_textures."""
    for extra in (names, roles, texture_types):
        if extra and len(extra) != len(files):
            raise HTTPException(422, "names, roles and texture_types must have one entry per file")
    saved = []
    for index, upload in enumerate(files):
        name = _clean_name(names[index] if names else (upload.filename or "file"))
        role = roles[index] if roles else _guess_role(name)
        if role not in ("geometry", "material", "texture"):
            raise HTTPException(422, f"Bad file role: {role!r}")
        texture_type = (texture_types[index] if texture_types else "") or None
        if texture_type not in (None, *database.TEXTURE_TYPES):
            raise HTTPException(422, f"Bad texture type: {texture_type!r}")
        file_format = (PurePosixPath(name).suffix.lstrip(".").lower() or "bin")[:20]
        data = await upload.read()
        try:
            saved.append(database.add_file(model_id, name, file_format, role, data, texture_type))
        except LookupError as error:
            raise HTTPException(404, str(error)) from error
    return saved


@app.get("/files/{file_id}")
def download_file(file_id: UUID):
    found = database.read_file(file_id)
    if found is None:
        raise HTTPException(404, "File not found")
    info, data = found
    name = PurePosixPath(info["file_name"]).name
    return Response(content=data, media_type="application/octet-stream",
                    headers={"Content-Disposition": f"attachment; filename*=UTF-8''{quote(name)}"})


@app.delete("/files/{file_id}", status_code=204)
def delete_file(file_id: UUID):
    if not database.delete_file(file_id):
        raise HTTPException(404, "File not found")
    return Response(status_code=204)


# API key (AES-GCM, local only) 

@app.get("/settings/api-key", response_model=ApiKeyStatus)
def api_key_status():
    return API_Encyption.api_key_status()


@app.put("/settings/api-key", response_model=ApiKeyStatus)
def save_api_key(body: ApiKeyIn):
    try:
        API_Encyption.save_api_key(body.api_key)
    except ValueError as error:
        raise HTTPException(422, str(error)) from error
    return API_Encyption.api_key_status()


@app.delete("/settings/api-key", response_model=ApiKeyStatus)
def delete_api_key():
    API_Encyption.delete_api_key()
    return API_Encyption.api_key_status()


# Agent 

@app.post("/agent/command", response_model=AgentResponse)
def agent_command(request: AgentRequest):
    try:
        return agent.run(request)
    except RuntimeError as error:   # llm_reader connection not configured
        raise HTTPException(503, str(error)) from error


@app.post("/agent/sketch", response_model=AgentResponse)
def agent_sketch(request: SketchRequest):
    """A drawing from the annotation tool (Classify mode): described as JSON, then matched."""
    try:
        return agent.run_sketch(request)
    except RuntimeError as error:
        raise HTTPException(503, str(error)) from error


@app.post("/sketch/describe", response_model=sketch.SketchDescription)
def describe_sketch(request: SketchRequest):
    return sketch.describe(request.strokes)


if __name__ == "__main__":
    # Local only: the API key settings cannot be reachable from other machines
    uvicorn.run(app, host=config.HOST, port=config.PORT)
