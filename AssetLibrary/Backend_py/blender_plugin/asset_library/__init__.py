"""Asset Library for Blender.

* View3D sidebar (N) → "Asset Library": pick a character and clothes from the Asset Library
  database and import them, without opening the app.
* "Send to Blender" in the app: the app sends the outfit it shows, and it is imported here
  (see link.py).

Models are downloaded from the Asset Library backend (Backend_py/main.py, http://127.0.0.1:8765
by default) into the add-on's cache folder, then imported with Blender's own importers.
"""

from __future__ import annotations

import os
import queue
import tempfile

import bpy
from bpy.props import (BoolProperty, CollectionProperty, EnumProperty, IntProperty, PointerProperty,
                       StringProperty)

from . import client, importer, link

ADDON_VERSION = "1.0.0"
NO_CHARACTER = "NONE"


# ---- Preferences ----------------------------------------------------------------------------

def _prefs():
    addon = bpy.context.preferences.addons.get(__package__)
    return addon.preferences if addon else None


def _restart_link(_self=None, _context=None):
    prefs = _prefs()
    link.stop()
    state = _state()
    if prefs is None or not prefs.listen:
        if state:
            state.link_error = ""
        return
    error = link.start(prefs.port, {"blender": bpy.app.version_string, "addon": ADDON_VERSION})
    if state:
        state.link_error = error or ""


class ASSETLIB_Preferences(bpy.types.AddonPreferences):
    bl_idname = __package__

    backend_url: StringProperty(
        name="Backend URL", default="http://127.0.0.1:8765",
        description="Where the Asset Library backend runs (Backend_py/main.py)")
    listen: BoolProperty(
        name="Accept outfits from the app", default=True, update=_restart_link,
        description="Lets \"Send to Blender\" in the Asset Library app import its outfit here "
                    "(listens on this computer only)")
    port: IntProperty(name="Port", default=8766, min=1024, max=65535, update=_restart_link,
                      description="The app's Settings → Plugins → Blender uses the same port")

    def draw(self, context):
        layout = self.layout
        layout.prop(self, "backend_url")
        row = layout.row()
        row.prop(self, "listen")
        sub = row.row()
        sub.enabled = self.listen
        sub.prop(self, "port")
        if not client.is_local(self.backend_url) and not bpy.app.online_access:
            layout.label(text="This backend isn't on this computer: turn on Allow Online Access "
                              "(Preferences → System) to use it.", icon="ERROR")


# ---- State (per Blender session, not saved in the .blend) -------------------------------------

class ASSETLIB_Model(bpy.types.PropertyGroup):
    model_id: StringProperty()
    name: StringProperty()
    category: StringProperty()
    owner_id: StringProperty(description="The character it belongs to; empty = All characters")
    selected: BoolProperty(name="Import", default=False)


_character_enum: list = [(NO_CHARACTER, "None (clothes for All)", "")]


def _character_items(_self, _context):
    # Blender needs these strings kept alive, hence the module-level list
    return _character_enum


class ASSETLIB_State(bpy.types.PropertyGroup):
    characters: CollectionProperty(type=ASSETLIB_Model)
    items: CollectionProperty(type=ASSETLIB_Model)
    category_order: StringProperty(description="Closet drawers in order, separated by newlines")
    character: EnumProperty(name="Character", items=_character_items,
                            description="Whose closet to show (their clothes + clothes for All)")
    include_character: BoolProperty(name="Import the character", default=True)
    replace: EnumProperty(
        name="Earlier imports",
        items=[("SAME_KIND", "Replace the same kind",
                "A new top replaces the imported top, a new character the imported character"),
               ("ALL", "Replace everything", "Remove everything imported from Asset Library first"),
               ("KEEP", "Keep them", "Add to what is already imported")],
        default="SAME_KIND")
    loaded: BoolProperty(default=False)
    status: StringProperty()
    status_error: BoolProperty(default=False)
    link_error: StringProperty()


def _state():
    wm = bpy.context.window_manager if bpy.context else None
    return getattr(wm, "assetlib", None) if wm else None


def _set_status(text: str, error: bool = False) -> None:
    state = _state()
    if state is not None:
        state.status = text
        state.status_error = error
    for window in getattr(bpy.context.window_manager, "windows", []):
        for area in (window.screen.areas if window.screen else []):
            if area.type == "VIEW_3D":
                area.tag_redraw()


def visible_items(state):
    """Clothes the chosen character can wear: its own and those for All."""
    character = state.character if state.character != NO_CHARACTER else ""
    return [i for i in state.items if not i.owner_id or i.owner_id == character]


# ---- Loading and importing --------------------------------------------------------------------

def _backend_url() -> str:
    prefs = _prefs()
    url = prefs.backend_url if prefs else "http://127.0.0.1:8765"
    if not client.is_local(url) and not bpy.app.online_access:
        raise client.BackendError("The backend isn't on this computer and Blender's "
                                  "\"Allow Online Access\" is off (Preferences → System).")
    return url


def _cache_dir() -> str:
    try:
        return bpy.utils.extension_path_user(__package__, path="cache", create=True)
    except (ValueError, AttributeError):      # not installed as an extension (e.g. tests)
        path = os.path.join(tempfile.gettempdir(), "asset_library_cache")
        os.makedirs(path, exist_ok=True)
        return path


def load_closet(state) -> None:
    url = _backend_url()
    models = client.all_models(url)
    drawers = client.categories(url)
    selected = {i.model_id for i in state.items if i.selected}
    previous_character = state.character

    state.characters.clear()
    state.items.clear()
    for model in models:
        target = state.characters if model["category"] == client.CHARACTER_CATEGORY else state.items
        entry = target.add()
        entry.model_id = str(model["model_id"])
        entry.name = model["model_name"]
        entry.category = model["category"]
        entry.owner_id = str(model.get("parent_character_id") or "")
        entry.selected = entry.model_id in selected
    for item in state.items:
        if item.category not in drawers:
            drawers.append(item.category)
    state.category_order = "\n".join(drawers)

    _character_enum[:] = [(NO_CHARACTER, "None (clothes for All)", "")] + [
        (c.model_id, c.name, "") for c in state.characters]
    ids = {c.model_id for c in state.characters}
    state.character = previous_character if previous_character in ids else NO_CHARACTER
    state.loaded = True


def run_import(scene, character_id: str | None, item_ids: list[str], replace: str) -> str:
    """Downloads and imports a character and clothes; returns a short summary."""
    url = _backend_url()
    cache = _cache_dir()
    models = []
    if character_id:
        models.append(client.get_model(url, character_id))
    for item_id in item_ids:
        models.append(client.get_model(url, item_id))
    if not models:
        raise client.BackendError("Pick a character or some clothes first.")
    # download everything before touching the scene, so a failure changes nothing
    downloaded = [(m, *client.download(url, m, cache)) for m in models]

    if replace == "ALL":
        importer.remove_imported(scene)
    elif replace == "SAME_KIND":
        importer.remove_imported(scene, model_ids={str(m["model_id"]) for m in models},
                                 categories={m["category"] for m in models})
    for model, path, textures in downloaded:
        importer.import_model(scene, model, path, textures)

    names = [m["model_name"] for m in models]
    return "Imported " + (", ".join(names) if len(names) <= 3 else f"{names[0]} + {len(names) - 1} more")


class ASSETLIB_OT_refresh(bpy.types.Operator):
    bl_idname = "asset_library.refresh"
    bl_label = "Refresh"
    bl_description = "Load the characters, clothes and drawers from the Asset Library database"

    def execute(self, context):
        state = context.window_manager.assetlib
        try:
            load_closet(state)
        except client.BackendError as error:
            _set_status(str(error), True)
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        _set_status(f"{len(state.characters)} characters, {len(state.items)} clothes")
        return {"FINISHED"}


class ASSETLIB_OT_import(bpy.types.Operator):
    bl_idname = "asset_library.import_outfit"
    bl_label = "Import"
    bl_description = "Download the chosen character and clothes and add them to the scene"
    bl_options = {"REGISTER", "UNDO"}

    def execute(self, context):
        state = context.window_manager.assetlib
        character = state.character if state.include_character and state.character != NO_CHARACTER else None
        items = [i.model_id for i in visible_items(state) if i.selected]
        try:
            summary = run_import(context.scene, character, items, state.replace)
        except (client.BackendError, RuntimeError) as error:
            _set_status(str(error), True)
            self.report({"ERROR"}, str(error))
            return {"CANCELLED"}
        _set_status(summary)
        self.report({"INFO"}, summary)
        return {"FINISHED"}


class ASSETLIB_OT_clear(bpy.types.Operator):
    bl_idname = "asset_library.clear"
    bl_label = "Remove Imported"
    bl_description = "Delete everything imported from Asset Library from this file"
    bl_options = {"REGISTER", "UNDO"}

    def execute(self, context):
        count = importer.remove_imported(context.scene)
        _set_status(f"Removed {count} imported model{'s' if count != 1 else ''}")
        return {"FINISHED"}


class ASSETLIB_OT_select(bpy.types.Operator):
    bl_idname = "asset_library.select"
    bl_label = "Select"
    bl_description = "Tick or untick every item in this drawer"
    category: StringProperty()
    value: BoolProperty()

    def execute(self, context):
        for item in visible_items(context.window_manager.assetlib):
            if item.category == self.category:
                item.selected = self.value
        return {"FINISHED"}


# ---- Panel -------------------------------------------------------------------------------------

class ASSETLIB_PT_panel(bpy.types.Panel):
    bl_label = "Asset Library"
    bl_space_type = "VIEW_3D"
    bl_region_type = "UI"
    bl_category = "Asset Library"

    def draw(self, context):
        layout = self.layout
        state = context.window_manager.assetlib

        row = layout.row(align=True)
        row.operator(ASSETLIB_OT_refresh.bl_idname, icon="FILE_REFRESH")
        if not state.loaded:
            layout.label(text="Press Refresh to load the closet.")
            self._draw_footer(layout, state)
            return

        layout.prop(state, "character")
        items = visible_items(state)
        order = [c for c in state.category_order.split("\n") if c]
        for category in order:
            in_drawer = [i for i in items if i.category == category]
            if not in_drawer:
                continue
            box = layout.box()
            header = box.row()
            header.label(text=category)
            all_on = all(i.selected for i in in_drawer)
            op = header.operator(ASSETLIB_OT_select.bl_idname, text="",
                                 icon="CHECKBOX_HLT" if all_on else "CHECKBOX_DEHLT", emboss=False)
            op.category, op.value = category, not all_on
            column = box.column(align=True)
            for item in in_drawer:
                column.prop(item, "selected", text=item.name)
        if not items:
            layout.label(text="No clothes for this character yet.")

        column = layout.column()
        column.prop(state, "include_character")
        column.prop(state, "replace", text="")
        chosen = sum(1 for i in items if i.selected)
        with_character = state.include_character and state.character != NO_CHARACTER
        row = layout.row()
        row.scale_y = 1.4
        row.enabled = chosen > 0 or with_character
        label = "Import Outfit" if chosen else ("Import Character" if with_character else "Import")
        row.operator(ASSETLIB_OT_import.bl_idname, text=label, icon="IMPORT")
        layout.operator(ASSETLIB_OT_clear.bl_idname, icon="TRASH")
        self._draw_footer(layout, state)

    @staticmethod
    def _draw_footer(layout, state):
        if state.status:
            box = layout.box()
            box.label(text=state.status, icon="ERROR" if state.status_error else "INFO")
        prefs = _prefs()
        if state.link_error:
            layout.label(text=state.link_error, icon="ERROR")
        elif prefs and prefs.listen and link.running():
            layout.label(text=f"The app can send outfits (port {prefs.port})", icon="LINKED")


# ---- Requests from the app ---------------------------------------------------------------------

def _drain_requests():
    """Runs on Blender's main thread: imports what the app sent."""
    try:
        job = link.requests.get_nowait()
    except queue.Empty:
        return 0.5
    state = _state()
    replace = state.replace if state else "SAME_KIND"
    wm = bpy.context.window_manager
    window = wm.windows[0] if wm and wm.windows else None
    try:
        if window is not None:
            with bpy.context.temp_override(window=window):
                summary = run_import(window.scene, job["character_id"], job["item_ids"], replace)
        else:
            summary = run_import(bpy.context.scene, job["character_id"], job["item_ids"], replace)
        _set_status("From the app: " + summary)
        print("Asset Library:", summary)
    except Exception as error:      # keep the timer alive whatever happens
        _set_status(f"From the app: {error}", True)
        print("Asset Library: import from the app failed:", error)
    return 0.1


# ---- Registration -----------------------------------------------------------------------------

classes = (ASSETLIB_Preferences, ASSETLIB_Model, ASSETLIB_State, ASSETLIB_OT_refresh,
           ASSETLIB_OT_import, ASSETLIB_OT_clear, ASSETLIB_OT_select, ASSETLIB_PT_panel)


def _start_link_later():
    _restart_link()
    return None


def register():
    for cls in classes:
        bpy.utils.register_class(cls)
    bpy.types.WindowManager.assetlib = PointerProperty(type=ASSETLIB_State)
    bpy.app.timers.register(_drain_requests, first_interval=1.0, persistent=True)
    # preferences are readable once registration is over
    bpy.app.timers.register(_start_link_later, first_interval=0.1, persistent=True)


def unregister():
    link.stop()
    for timer in (_drain_requests, _start_link_later):
        if bpy.app.timers.is_registered(timer):
            bpy.app.timers.unregister(timer)
    del bpy.types.WindowManager.assetlib
    for cls in reversed(classes):
        bpy.utils.unregister_class(cls)
