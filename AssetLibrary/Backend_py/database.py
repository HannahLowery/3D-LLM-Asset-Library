"""Postgres access: the app's connection pool, the agent's read-only pool and the queries.

Model files are kept as Postgres large objects; model_files.file_oid points at them.
"""

from __future__ import annotations

from contextlib import contextmanager
from pathlib import PurePosixPath
from uuid import UUID

from psycopg.rows import dict_row
from psycopg_pool import ConnectionPool

import config

_app_pool: ConnectionPool | None = None
_llm_pool: ConnectionPool | None = None


def open_pools() -> None:
    global _app_pool, _llm_pool
    _app_pool = ConnectionPool(config.DATABASE_URL, min_size=1, max_size=5, timeout=10,
                               kwargs={"row_factory": dict_row}, open=True)
    if config.LLM_DATABASE_URL:
        # Read-only on both ends: the role only has SELECT, and the session refuses writes too
        _llm_pool = ConnectionPool(config.LLM_DATABASE_URL, min_size=0, max_size=2, timeout=10,
                                   kwargs={"row_factory": dict_row}, configure=_read_only,
                                   open=True)


def _read_only(connection) -> None:
    connection.execute("SET default_transaction_read_only = on")
    connection.commit()


def close_pools() -> None:
    for pool in (_app_pool, _llm_pool):
        if pool is not None:
            pool.close()


@contextmanager
def app_connection():
    """A connection as the app role; commits when the block ends without an error."""
    if _app_pool is None:
        raise RuntimeError("Database pool is not open")
    with _app_pool.connection() as connection:
        yield connection


@contextmanager
def llm_connection():
    """A connection as llm_reader, for the agent."""
    if _llm_pool is None:
        raise RuntimeError("LLM_DATABASE_URL is not set: add the llm_reader connection to Backend_py/.env")
    with _llm_pool.connection() as connection:
        yield connection


# ---- Rows -> API shape ------------------------------------------------------------------

TEXTURE_TYPES = ("diffuse", "specular")


def texture_slot(file_name: str) -> str:
    """Fallback for a texture with no model_textures row: guess the slot from its name."""
    return "specular" if "spec" in PurePosixPath(file_name).name.lower() else "diffuse"


def file_out(row: dict) -> dict:
    return {
        "file_id": row["modelfile_id"],
        "model_id": row["models_id"],
        "file_name": row["file_name"],
        "file_format": row["file_format"],
        "file_role": row["file_role"],
        "file_size": row["file_size"],
        "created_on": row["created_on"],
        # model_textures says which slot (texture_path = the file's file_name in model_files)
        "texture_slot": (row.get("texture_type") or texture_slot(row["file_name"]))
                        if row["file_role"] == "texture" else None,
    }


def model_out(row: dict, files: list[dict]) -> dict:
    return {
        "model_id": row["model_id"],
        "model_name": row["model_name"],
        "description": row["description"] or "",
        "category": row["category"],
        "type": "character" if row["category"] == config.CHARACTER_CATEGORY else "clothing",
        "parent_character_id": row["parent_charmodel"],
        "owner_user_id": row["owner_user_id"],
        "created_on": row["created_on"],
        "updated_on": row["updated_on"],
        "files": [file_out(f) for f in files],
    }


MODEL_COLUMNS = ("model_id, owner_user_id, model_name, description, created_on, updated_on, "
                 "category, parent_charmodel")
FILE_COLUMNS = "modelfile_id, models_id, file_name, file_format, file_role, file_size, created_on"
# model_files joined with model_textures, for the texture slot
FILE_SELECT = f"""SELECT f.modelfile_id, f.models_id, f.file_name, f.file_format, f.file_role, f.file_size,
                         f.created_on, f.file_oid, t.texture_type
                  FROM model_files f
                  LEFT JOIN model_textures t ON t.model_id = f.models_id AND t.texture_path = f.file_name"""


def files_by_model(connection, model_ids: list[UUID]) -> dict[UUID, list[dict]]:
    result: dict[UUID, list[dict]] = {model_id: [] for model_id in model_ids}
    if not model_ids:
        return result
    rows = connection.execute(
        f"{FILE_SELECT} WHERE f.models_id = ANY(%s) ORDER BY f.created_on, f.file_name",
        (model_ids,)).fetchall()
    for row in rows:
        result[row["models_id"]].append(row)
    return result


# ---- Models -----------------------------------------------------------------------------

def list_models(category: str | None = None, parent: UUID | None = None, include_all: bool = True) -> list[dict]:
    """parent: only that character's items (plus items for All when include_all)."""
    where, params = [], []
    if category:
        where.append("category = %s")
        params.append(category)
    if parent is not None:
        where.append("(parent_charmodel = %s OR parent_charmodel IS NULL)" if include_all else "parent_charmodel = %s")
        params.append(parent)
    sql = f"SELECT {MODEL_COLUMNS} FROM models"
    if where:
        sql += " WHERE " + " AND ".join(where)
    sql += " ORDER BY created_on, model_name"
    with app_connection() as connection:
        rows = connection.execute(sql, params).fetchall()
        files = files_by_model(connection, [r["model_id"] for r in rows])
    return [model_out(r, files[r["model_id"]]) for r in rows]


def get_model(model_id: UUID) -> dict | None:
    with app_connection() as connection:
        row = connection.execute(f"SELECT {MODEL_COLUMNS} FROM models WHERE model_id = %s", (model_id,)).fetchone()
        if row is None:
            return None
        files = files_by_model(connection, [model_id])
    return model_out(row, files[model_id])


def _check_parent(connection, parent: UUID | None) -> None:
    if parent is None:
        return
    row = connection.execute("SELECT category FROM models WHERE model_id = %s", (parent,)).fetchone()
    if row is None or row["category"] != config.CHARACTER_CATEGORY:
        raise ValueError("parent_character_id must be a character's model_id")


def _register_category(connection, category: str) -> None:
    """A model put in a drawer that isn't listed yet adds the drawer."""
    if category == config.CHARACTER_CATEGORY:
        return
    connection.execute(
        """INSERT INTO closet_categories (category_name, sort_order)
           SELECT %s, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM closet_categories)
           WHERE NOT EXISTS (SELECT 1 FROM closet_categories WHERE lower(category_name) = lower(%s))""",
        (category, category))


def create_model(name: str, description: str, category: str, parent: UUID | None, owner_user: UUID | None) -> dict:
    with app_connection() as connection:
        _check_parent(connection, parent)
        _register_category(connection, category)
        row = connection.execute(
            f"""INSERT INTO models (model_name, description, category, parent_charmodel, owner_user_id)
                VALUES (%s, %s, %s, %s, %s) RETURNING {MODEL_COLUMNS}""",
            (name, description, category, parent, owner_user)).fetchone()
    return model_out(row, [])


def update_model(model_id: UUID, changes: dict) -> dict | None:
    columns = {"model_name": "model_name", "description": "description",
               "category": "category", "parent_character_id": "parent_charmodel"}
    sets, params = [], []
    for field, value in changes.items():
        sets.append(f"{columns[field]} = %s")
        params.append(value)
    with app_connection() as connection:
        if "parent_character_id" in changes:
            if changes["parent_character_id"] == model_id:
                raise ValueError("A model can't own itself")
            _check_parent(connection, changes["parent_character_id"])
        if changes.get("category"):
            _register_category(connection, changes["category"])
        sets.append("updated_on = CURRENT_TIMESTAMP")
        row = connection.execute(
            f"UPDATE models SET {', '.join(sets)} WHERE model_id = %s RETURNING {MODEL_COLUMNS}",
            (*params, model_id)).fetchone()
        if row is None:
            return None
        files = files_by_model(connection, [model_id])
    return model_out(row, files[model_id])


def delete_model(model_id: UUID) -> bool:
    """Deletes the model, its files and their large objects. A character's items move to All
    (parent_charmodel is ON DELETE SET NULL)."""
    with app_connection() as connection:
        with connection.transaction():
            exists = connection.execute("SELECT 1 FROM models WHERE model_id = %s FOR UPDATE", (model_id,)).fetchone()
            if exists is None:
                return False
            oids = connection.execute("SELECT file_oid FROM model_files WHERE models_id = %s",
                                      (model_id,)).fetchall()
            for row in oids:
                connection.execute("SELECT lo_unlink(%s)", (row["file_oid"],))
            connection.execute("DELETE FROM model_files WHERE models_id = %s", (model_id,))
            connection.execute("DELETE FROM models WHERE model_id = %s", (model_id,))
    return True


# ---- Closet categories (drawers): your closet_categories table ------------------------------
# Built-in drawers have is_default = true; drawers added from the app are is_default = false.

def list_categories() -> list[dict]:
    with app_connection() as connection:
        rows = connection.execute(
            """SELECT category_name, is_default FROM closet_categories
               ORDER BY sort_order, created_on, category_name""").fetchall()
    return [{"name": row["category_name"], "is_default": row["is_default"]} for row in rows]


def delete_category(name: str) -> tuple[str, str | None, int]:
    """("deleted" | "missing" | "default" | "in_use", the stored name, how many models use it).
    Only an empty drawer the user added can go: its clothes would otherwise point at nothing."""
    with app_connection() as connection:
        with connection.transaction():
            row = connection.execute(
                """SELECT category_id, category_name, is_default FROM closet_categories
                   WHERE lower(category_name) = lower(%s) FOR UPDATE""", (name,)).fetchone()
            if row is None:
                return "missing", None, 0
            if row["is_default"]:
                return "default", row["category_name"], 0
            used = connection.execute("SELECT count(*) AS n FROM models WHERE lower(category) = lower(%s)",
                                      (name,)).fetchone()["n"]
            if used:
                return "in_use", row["category_name"], used
            connection.execute("DELETE FROM closet_categories WHERE category_id = %s", (row["category_id"],))
    return "deleted", row["category_name"], 0


def add_category(name: str) -> tuple[str, bool]:
    """(the stored name, True if it was new). Names are unique whatever the capitalization."""
    with app_connection() as connection:
        existing = connection.execute(
            "SELECT category_name FROM closet_categories WHERE lower(category_name) = lower(%s)", (name,)).fetchone()
        if existing:
            return existing["category_name"], False
        connection.execute(
            """INSERT INTO closet_categories (category_name, sort_order)
               VALUES (%s, (SELECT COALESCE(MAX(sort_order), 0) + 1 FROM closet_categories))""", (name,))
    return name, True


# ---- Files (large objects) ---------------------------------------------------------------

def add_file(model_id: UUID, file_name: str, file_format: str, file_role: str, data: bytes,
             texture_type: str | None = None) -> dict:
    """The bytes go in a large object (model_files). A texture picked for a slot also gets a
    model_textures row: texture_type = diffuse | specular, texture_path = this file's file_name."""
    with app_connection() as connection:
        with connection.transaction():
            exists = connection.execute("SELECT 1 FROM models WHERE model_id = %s", (model_id,)).fetchone()
            if exists is None:
                raise LookupError("Model not found")
            oid = connection.execute("SELECT lo_from_bytea(0, %s) AS oid", (data,)).fetchone()["oid"]
            row = connection.execute(
                f"""INSERT INTO model_files (models_id, file_name, file_format, file_role, file_oid, file_size)
                    VALUES (%s, %s, %s, %s, %s, %s) RETURNING {FILE_COLUMNS}""",
                (model_id, file_name, file_format, file_role, oid, len(data))).fetchone()
            row = dict(row)
            if file_role == "texture" and texture_type in TEXTURE_TYPES:
                connection.execute("DELETE FROM model_textures WHERE model_id = %s AND texture_path = %s",
                                   (model_id, file_name))
                connection.execute(
                    """INSERT INTO model_textures (model_id, texture_name, texture_type, texture_path)
                       VALUES (%s, %s, %s, %s)""",
                    (model_id, PurePosixPath(file_name).name[:100], texture_type, file_name))
                row["texture_type"] = texture_type
            connection.execute("UPDATE models SET updated_on = CURRENT_TIMESTAMP WHERE model_id = %s", (model_id,))
    return file_out(row)


def read_file(file_id: UUID) -> tuple[dict, bytes] | None:
    with app_connection() as connection:
        row = connection.execute(f"{FILE_SELECT} WHERE f.modelfile_id = %s", (file_id,)).fetchone()
        if row is None:
            return None
        data = connection.execute("SELECT lo_get(%s) AS data", (row["file_oid"],)).fetchone()["data"]
    return file_out(row), bytes(data)


def delete_file(file_id: UUID) -> bool:
    with app_connection() as connection:
        with connection.transaction():
            row = connection.execute(
                "DELETE FROM model_files WHERE modelfile_id = %s RETURNING file_oid, models_id, file_name",
                (file_id,)).fetchone()
            if row is None:
                return False
            connection.execute("DELETE FROM model_textures WHERE model_id = %s AND texture_path = %s",
                               (row["models_id"], row["file_name"]))
            connection.execute("SELECT lo_unlink(%s)", (row["file_oid"],))
    return True


# ---- What the agent reads (as llm_reader) ------------------------------------------------

def agent_catalog_rows(character_id: UUID | None) -> tuple[dict | None, list[dict], dict[UUID, list[str]]]:
    """The character, the clothes it can wear (its own + All) and each item's file names."""
    with llm_connection() as connection:
        character = None
        if character_id is not None:
            character = connection.execute(
                "SELECT model_id, model_name, description FROM models WHERE model_id = %s AND category = %s",
                (character_id, config.CHARACTER_CATEGORY)).fetchone()
        if character is not None:
            items = connection.execute(
                f"""SELECT m.model_id, m.model_name, m.description, m.category, m.parent_charmodel,
                           p.model_name AS owner_name
                    FROM models m LEFT JOIN models p ON p.model_id = m.parent_charmodel
                    WHERE m.category <> %s AND (m.parent_charmodel = %s OR m.parent_charmodel IS NULL)
                    ORDER BY m.category, m.model_name""",
                (config.CHARACTER_CATEGORY, character_id)).fetchall()
        else:
            items = connection.execute(
                """SELECT m.model_id, m.model_name, m.description, m.category, m.parent_charmodel,
                          NULL AS owner_name
                   FROM models m WHERE m.category <> %s AND m.parent_charmodel IS NULL
                   ORDER BY m.category, m.model_name""",
                (config.CHARACTER_CATEGORY,)).fetchall()
        names: dict[UUID, list[str]] = {row["model_id"]: [] for row in items}
        if items:
            for row in connection.execute(
                    "SELECT models_id, file_name FROM model_files WHERE models_id = ANY(%s) ORDER BY file_name",
                    (list(names),)).fetchall():
                names[row["models_id"]].append(row["file_name"])
    return character, items, names
