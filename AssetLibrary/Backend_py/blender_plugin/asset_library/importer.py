"""Imports downloaded Asset Library models into the scene.

Everything goes into an "Asset Library" collection, one child collection per model, and every
object is tagged with the model's id (custom property "assetlib_model_id") and its closet
category, so a later import can replace it. Clothes keep the coordinates they were modelled at,
so they line up on the character just like in the app.
"""

from __future__ import annotations

import os

import bpy

ROOT_COLLECTION = "Asset Library"
ID_PROP = "assetlib_model_id"
CATEGORY_PROP = "assetlib_category"


def _importer(path: str):
    ext = os.path.splitext(path)[1].lower()
    ops = bpy.ops
    if ext in (".gltf", ".glb"):
        return lambda: ops.import_scene.gltf(filepath=path)
    if ext == ".obj":
        return lambda: ops.wm.obj_import(filepath=path)
    if ext == ".stl":
        return lambda: ops.wm.stl_import(filepath=path)
    if ext == ".ply":
        return lambda: ops.wm.ply_import(filepath=path)
    if ext == ".fbx":
        # the built-in C++ importer (Blender 4.5+), else the Python one
        if hasattr(ops.wm, "fbx_import"):
            return lambda: ops.wm.fbx_import(filepath=path)
        return lambda: ops.import_scene.fbx(filepath=path)
    raise RuntimeError(f"Blender can't import {ext} files")


def root_collection(scene) -> bpy.types.Collection:
    collection = bpy.data.collections.get(ROOT_COLLECTION)
    if collection is None:
        collection = bpy.data.collections.new(ROOT_COLLECTION)
    if collection.name not in scene.collection.children:
        scene.collection.children.link(collection)
    return collection


def remove_imported(scene, model_ids=None, categories=None) -> int:
    """Deletes earlier imports: all of them, or those of the given model ids / categories."""
    root = bpy.data.collections.get(ROOT_COLLECTION)
    if root is None:
        return 0
    removed = 0
    for child in list(root.children):
        model_id = child.get(ID_PROP)
        category = child.get(CATEGORY_PROP)
        if model_ids is None and categories is None or \
                (model_ids and model_id in model_ids) or (categories and category in categories):
            data = set()
            for obj in list(child.all_objects):
                if obj.data is not None:
                    data.add(obj.data)
                bpy.data.objects.remove(obj, do_unlink=True)
            bpy.data.collections.remove(child)
            _remove_unused(data)
            removed += 1
    return removed


def _remove_unused(data_blocks) -> None:
    """Deletes the meshes (and their materials / images) of removed objects that nothing else
    uses. Only what this add-on imported is touched."""
    materials = set()
    for block in data_blocks:
        materials.update(m for m in getattr(block, "materials", []) if m)
        if block.users == 0:
            _remove_block(block)
    images = set()
    for material in materials:
        if material.users == 0:
            if material.node_tree:
                images.update(n.image for n in material.node_tree.nodes if n.type == "TEX_IMAGE" and n.image)
            bpy.data.materials.remove(material)
    for image in images:
        if image.users == 0:
            bpy.data.images.remove(image)


def _remove_block(block) -> None:
    for store in (bpy.data.meshes, bpy.data.armatures, bpy.data.curves, bpy.data.cameras, bpy.data.lights):
        if block.name in store and store[block.name] == block:
            store.remove(block)
            return


def _apply_textures(objects, textures) -> None:
    """Formats without their own materials (OBJ without .mtl, STL, PLY): give them the
    model's diffuse texture, as the app's viewer does."""
    diffuse = next((path for path, slot in textures if slot == "diffuse"), None)
    if diffuse is None:
        return
    meshes = [o for o in objects if o.type == "MESH"]
    textured = any(node.type == "TEX_IMAGE"
                   for o in meshes for slot in o.material_slots if slot.material and slot.material.node_tree
                   for node in slot.material.node_tree.nodes)
    if not meshes or textured:
        return
    material = bpy.data.materials.new(os.path.basename(diffuse))
    material.use_nodes = True
    nodes = material.node_tree.nodes
    bsdf = next(n for n in nodes if n.type == "BSDF_PRINCIPLED")
    image = nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(diffuse, check_existing=True)
    image.location = (bsdf.location.x - 320, bsdf.location.y)
    material.node_tree.links.new(image.outputs["Color"], bsdf.inputs["Base Color"])
    for obj in meshes:
        obj.data.materials.clear()
        obj.data.materials.append(material)


def import_model(scene, model: dict, path: str, textures) -> bpy.types.Collection:
    """Imports one model file and moves what it created into its own collection."""
    before = set(bpy.data.objects)
    result = _importer(path)()
    if "FINISHED" not in result:
        raise RuntimeError(f"Blender couldn't import {os.path.basename(path)}")
    created = [o for o in bpy.data.objects if o not in before]

    collection = bpy.data.collections.new(model["model_name"])
    collection[ID_PROP] = str(model["model_id"])
    collection[CATEGORY_PROP] = model["category"]
    root_collection(scene).children.link(collection)
    for obj in created:
        for owner in list(obj.users_collection):
            owner.objects.unlink(obj)
        collection.objects.link(obj)
        obj[ID_PROP] = str(model["model_id"])
        obj[CATEGORY_PROP] = model["category"]
    _apply_textures(created, textures)
    return collection
