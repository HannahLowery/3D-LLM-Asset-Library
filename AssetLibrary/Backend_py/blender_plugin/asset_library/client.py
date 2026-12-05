"""Talks to the Asset Library backend (Backend_py/main.py) and downloads model files.

Standard library only, so nothing has to be installed into Blender's Python.
"""

from __future__ import annotations

import ipaddress
import json
import os
import posixpath
import tempfile
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime

CHARACTER_CATEGORY = "Character"
TIMEOUT = 15


class BackendError(Exception):
    pass


def is_local(base_url: str) -> bool:
    """True when the backend runs on this computer (no internet access needed)."""
    host = urllib.parse.urlsplit(base_url).hostname or ""
    if host == "localhost":
        return True
    try:
        return ipaddress.ip_address(host).is_loopback
    except ValueError:
        return False


def _request(base_url: str, path: str) -> bytes:
    url = base_url.rstrip("/") + path
    try:
        with urllib.request.urlopen(url, timeout=TIMEOUT) as response:
            return response.read()
    except urllib.error.HTTPError as error:
        try:
            detail = json.loads(error.read()).get("detail", error.reason)
        except ValueError:
            detail = error.reason
        raise BackendError(f"{detail} ({error.code})") from error
    except (urllib.error.URLError, OSError) as error:
        raise BackendError("Can't reach the Asset Library backend at "
                           f"{base_url}. Is the app (or Backend_py/main.py) running?") from error


def _json(base_url: str, path: str):
    try:
        return json.loads(_request(base_url, path))
    except ValueError as error:
        raise BackendError(f"The backend sent something that isn't JSON for {path}") from error


def all_models(base_url: str) -> list[dict]:
    """Every character and clothing item, each with its files."""
    return _json(base_url, "/models")


def get_model(base_url: str, model_id: str) -> dict:
    return _json(base_url, "/models/" + urllib.parse.quote(model_id))


def categories(base_url: str) -> list[str]:
    """The closet drawers in order (Tops, Bottoms, ...)."""
    names = []
    for entry in _json(base_url, "/categories"):
        names.append(entry["name"] if isinstance(entry, dict) else str(entry))
    return names


# ---- Downloading ----------------------------------------------------------------------------

GEOMETRY_FORMATS = ("gltf", "glb", "fbx", "obj", "stl", "ply")


def _safe_relative(name: str) -> str | None:
    """A relative path that stays inside the model's folder ("textures/skin.png"), else None."""
    path = posixpath.normpath(name.replace("\\", "/"))
    if path.startswith(("/", "../")) or path in ("..", ".") or ":" in path.split("/")[0]:
        return None
    return path


def _created(file: dict) -> float | None:
    value = file.get("created_on")
    if not value:
        return None
    try:
        return datetime.fromisoformat(value).timestamp()
    except ValueError:
        return None


def download(base_url: str, model: dict, cache_root: str) -> tuple[str, list[str]]:
    """Downloads a model's files into cache_root/<model_id>/ (only what is missing or out of
    date) and returns (the main geometry file, the texture files)."""
    folder = os.path.join(cache_root, str(model["model_id"]))
    os.makedirs(folder, exist_ok=True)
    main_file, textures = None, []
    for file in model.get("files", []):
        relative = _safe_relative(file["file_name"])
        if relative is None:
            continue
        target = os.path.join(folder, *relative.split("/"))
        os.makedirs(os.path.dirname(target), exist_ok=True)
        fresh = (os.path.isfile(target) and os.path.getsize(target) == file.get("file_size")
                 and (_created(file) is None or os.path.getmtime(target) >= _created(file)))
        if not fresh:
            data = _request(base_url, "/files/" + urllib.parse.quote(str(file["file_id"])))
            # write next to the target, then swap, so a failed download never leaves half a file
            handle, temp = tempfile.mkstemp(dir=os.path.dirname(target))
            with os.fdopen(handle, "wb") as out:
                out.write(data)
            os.replace(temp, target)
        fmt = (file.get("file_format") or "").lower()
        if file.get("file_role") == "texture":
            textures.append((target, file.get("texture_slot") or "diffuse"))
        elif fmt in GEOMETRY_FORMATS and main_file is None:
            main_file = target
    if main_file is None:
        raise BackendError(f"\"{model['model_name']}\" has no model file Blender can open.")
    return main_file, textures
