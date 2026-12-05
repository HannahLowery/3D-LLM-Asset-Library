import bpy, sys
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
bpy.ops.import_scene.gltf(filepath=sys.argv[-1])
d="/private/tmp/claude-501/s/831643559478/scratchpad/fmt/"
bpy.ops.object.select_all(action="SELECT")
bpy.ops.export_scene.fbx(filepath=d+"girl_default.fbx")
bpy.ops.wm.obj_export(filepath=d+"girl_default.obj")
bpy.ops.wm.stl_export(filepath=d+"girl_default.stl")
bpy.ops.wm.stl_export(filepath=d+"girl_yup.stl", forward_axis="NEGATIVE_Z", up_axis="Y")
bpy.ops.wm.ply_export(filepath=d+"girl_default.ply")
bpy.ops.export_scene.gltf(filepath=d+"girl_default.glb")
