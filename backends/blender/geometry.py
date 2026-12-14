"""Run inside Blender 4.x. Render only the transparent model layer."""
import json
import math
import os
from pathlib import Path
import sys

import bpy
from mathutils import Vector

directory, pixels, count, *quality = sys.argv[sys.argv.index("--") + 1:]
folder = Path(directory)
views = int(count)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
scene.cycles.samples = 4
if os.environ.get("STUDYTOMY_CUDA") == "1":
    prefs = bpy.context.preferences.addons["cycles"].preferences
    prefs.compute_device_type = "CUDA"
    prefs.refresh_devices()
    for device in prefs.devices:
        device.use = device.type == "CUDA"
    names = [device.name for device in prefs.devices if device.use]
    if not names:
        raise RuntimeError("No Cycles CUDA device available")
    scene.cycles.device = "GPU"
    scene.cycles.samples = 32
    (folder / "cuda.json").write_text(json.dumps(names))
budget = int(quality[0]) if quality else 0
scene.cycles.use_denoising = bool(budget)
if budget:
    scene.cycles.samples = budget
    scene.cycles.use_adaptive_sampling = True
    scene.cycles.adaptive_threshold = .025
scene.render.film_transparent = True
scene.render.resolution_x = scene.render.resolution_y = int(pixels)
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"
scene.view_settings.view_transform = "Standard"

# A diffuse studio gradient evaluated from the world normal avoids noisy
# indirect lighting on the short turntable sequence.
def material(name, color):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    links = mat.node_tree.links
    normal = nodes.new("ShaderNodeNewGeometry").outputs["Normal"]
    dot = nodes.new("ShaderNodeVectorMath")
    dot.operation = "DOT_PRODUCT"
    dot.inputs[1].default_value = (-0.48, -0.6, 0.64)
    links.new(normal, dot.inputs[0])
    strength = nodes.new("ShaderNodeMath")
    strength.operation = "MULTIPLY_ADD"
    strength.inputs[1].default_value = 0.5
    strength.inputs[2].default_value = 0.62
    links.new(dot.outputs["Value"], strength.inputs[0])
    shader = nodes.new("ShaderNodeEmission")
    shader.inputs["Color"].default_value = (*color, 1)
    links.new(strength.outputs[0], shader.inputs["Strength"])
    links.new(shader.outputs[0], nodes.get("Material Output").inputs["Surface"])
    return mat


bpy.ops.wm.obj_import(filepath=str(folder / "model.obj"), forward_axis="NEGATIVE_Y", up_axis="Z")
obj, = [o for o in scene.objects if o.type == "MESH"]
design = json.loads((folder / "design.json").read_text())["commands"][0]
d = design["params"]
cylinder = "radius" in d
xy = [2*d["radius"]]*2 if cylinder else [d["length"], d["width"]]
for expected, actual in zip([*xy, d["height"]], obj.dimensions):
    if not math.isclose(expected, actual, rel_tol=0.001):
        raise ValueError("Unexpected dimensions in Blender OBJ import")
obj.data.materials.clear()
obj.data.materials.append(material("Body", (0.035, 0.3, 0.49)))
obj.data.materials.append(material("Base area", (1, 0.27, 0.015)))
for face in obj.data.polygons:
    face.material_index = int(abs(face.normal.z) > 0.99)

# Centre and scale the display copy only. CAD exports remain in millimetres.
centre = sum((Vector(c) for c in obj.bound_box), Vector()) / 8
scale = 2 / math.hypot(math.hypot(*xy) if not cylinder else xy[0], d["height"])
obj.location = -centre * scale
obj.scale = (scale,) * 3
bpy.ops.object.camera_add()
camera = scene.camera = bpy.context.object
camera.data.type = "ORTHO"
camera.data.ortho_scale = 2.28
for i in range(views):
    t = i / (views - 1) if views > 1 else 1
    t = t*t*(3 - 2*t)
    azimuth = math.radians(75 - 48*t)
    elevation = math.radians(65 - 41*t)
    camera.location = Vector((math.sin(azimuth), -math.cos(azimuth), math.tan(elevation))).normalized() * 5
    camera.rotation_euler = (-camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.keyframe_insert("location", frame=i + 1)
    camera.keyframe_insert("rotation_euler", frame=i + 1)
    scene.frame_set(i + 1)
    scene.render.filepath = str(folder / f"{i}.png")
    bpy.ops.render.render(write_still=True)

scene.frame_end = views
scene.frame_set(views)
scene.render.filepath = "//render/"
bpy.ops.wm.save_as_mainfile(filepath=str(folder / "model.blend"))
