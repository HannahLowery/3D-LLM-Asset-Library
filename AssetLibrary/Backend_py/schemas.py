"""Pydantic models: the JSON the API sends and receives, and the structured JSON the agent reads."""

from __future__ import annotations

from datetime import datetime
from typing import Literal
from uuid import UUID

from pydantic import BaseModel, ConfigDict, Field

from LLM_py.sketch import SketchDescription, SketchStrokeIn

FileRole = Literal["geometry", "material", "texture"]
ModelType = Literal["character", "clothing"]


# ---- Models and their files ------------------------------------------------------------

class ModelFileOut(BaseModel):
    file_id: UUID
    model_id: UUID
    file_name: str
    file_format: str
    file_role: FileRole
    file_size: int | None
    created_on: datetime | None
    # For role "texture": which slot the viewer puts it in
    texture_slot: Literal["diffuse", "specular"] | None = None


class ModelCreate(BaseModel):
    model_name: str = Field(min_length=1, max_length=100)
    description: str = ""
    # "Character" for characters, otherwise the closet category (Tops, Bottoms, ...)
    category: str = Field(min_length=1, max_length=50)
    # The character that owns this item; null = All characters
    parent_character_id: UUID | None = None
    owner_user_id: UUID | None = None


class ModelUpdate(BaseModel):
    """Only the fields that are sent are changed (send parent_character_id: null for All)."""
    model_name: str | None = Field(default=None, min_length=1, max_length=100)
    description: str | None = None
    category: str | None = Field(default=None, min_length=1, max_length=50)
    parent_character_id: UUID | None = None


class ModelOut(BaseModel):
    model_id: UUID
    model_name: str
    description: str
    category: str
    type: ModelType
    parent_character_id: UUID | None
    owner_user_id: UUID | None
    created_on: datetime | None
    updated_on: datetime | None
    files: list[ModelFileOut] = []


# ---- Closet categories --------------------------------------------------------------------

class CategoryIn(BaseModel):
    name: str = Field(min_length=1, max_length=50)


class CategoryOut(BaseModel):
    name: str
    created: bool


class CategoryInfo(BaseModel):
    name: str
    is_default: bool               # built-in drawers can't be deleted


# ---- Settings ---------------------------------------------------------------------------

class ApiKeyIn(BaseModel):
    api_key: str = Field(min_length=8, max_length=500)


class ApiKeyStatus(BaseModel):
    configured: bool
    hint: str | None      # last 4 characters, e.g. "…a1b2"; the key itself is never returned
    error: str | None = None


# ---- Agent ------------------------------------------------------------------------------

class AgentRequest(BaseModel):
    message: str = Field(min_length=1, max_length=2000)
    # The character loaded in the viewer (null = none): the agent only sees its closet
    character_id: UUID | None = None
    # What is selected right now, so "take off the red shirt" can work
    selected_ids: list[UUID] = []


class CatalogItem(BaseModel):
    """One closet item, as the LLM reads it."""
    model_id: str
    model_name: str
    type: ModelType
    category: str
    description: str
    owner: str                      # character name, or "All"
    file_names: list[str]           # e.g. "high_rise_blue_pants.gltf"; names often hold color/style
    currently_selected: bool


class CatalogCharacter(BaseModel):
    model_id: str
    model_name: str
    description: str


class AgentCatalog(BaseModel):
    """Everything the LLM is given: the character and the clothes it can wear."""
    character: CatalogCharacter | None
    categories: list[str]
    items: list[CatalogItem]


class AgentDecision(BaseModel):
    """The LLM's structured answer (sent to OpenRouter as a strict JSON schema)."""
    model_config = ConfigDict(extra="forbid")

    action: Literal["show", "add", "remove", "none", "off_topic"] = Field(
        description="show: wear exactly these (replaces what is selected in their categories); "
                    "add: wear these too, keeping the current selection; remove: take these off; "
                    "none: a closet command but nothing matched; "
                    "off_topic: not a command to put clothes on or take them off")
    model_ids: list[str] = Field(description="model_id values copied exactly from the catalog")
    reply: str | None = Field(
        description="null when items were found and for off_topic. Only for none: one short sentence saying what was not found")
    send_to_blender: bool = Field(
        description="true when the user asks to send / import / export the outfit into Blender")


class SketchRequest(BaseModel):
    """A drawing made with the annotation tool in Classify mode."""
    strokes: list[SketchStrokeIn] = Field(min_length=1, max_length=200)
    character_id: UUID | None = None
    selected_ids: list[UUID] = []


class AgentResponse(BaseModel):
    action: Literal["show", "add", "remove", "none"]
    model_ids: list[UUID]
    reply: str | None
    # The app presses "Send to Blender" after applying the action
    send_to_blender: bool = False
    # For a drawing: the structured JSON it was turned into
    sketch: SketchDescription | None = None
