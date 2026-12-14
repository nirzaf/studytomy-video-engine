"""A looping red blood cell turntable for the Year 6 opening."""
import bpy
import math
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
prefs = bpy.context.preferences.addons["cycles"].preferences
prefs.compute_device_type = "CUDA"
prefs.refresh_devices()
for device in prefs.devices:
    device.use = device.type == "CUDA"
assert any(d.use for d in prefs.devices)
scene.cycles.device = "GPU"
scene.cycles.samples = 12
scene.cycles.use_denoising = False
scene.render.film_transparent = True
scene.render.resolution_x = scene.render.resolution_y = 800
scene.render.resolution_percentage = 100
scene.view_settings.view_transform = "Standard"
bpy.ops.mesh.primitive_uv_sphere_add(segments=96, ring_count=64)
cell = bpy.context.object
for v in cell.data.vertices:
    r = v.co.x**2 + v.co.y**2
    v.co.z *= 0.115 + 0.64*r
bpy.ops.object.shade_smooth()
mat = bpy.data.materials.new("Haemoglobin")
mat.use_nodes = True
shader = mat.node_tree.nodes["Principled BSDF"]
shader.inputs["Base Color"].default_value = (0.72,0.013,0.025,1)
shader.inputs["Roughness"].default_value = 0.36
cell.data.materials.append(mat)
for pos, power, color in [((-3,-2,4),420,(1,.74,.65)), ((2,3,-1),600,(1,.32,.15)), ((3,1,4),180,(.7,.8,1))]:
    bpy.ops.object.light_add(type="AREA",location=pos)
    light = bpy.context.object
    light.rotation_euler = (-Vector(pos)).to_track_quat("-Z","Y").to_euler()
    light.data.energy, light.data.size, light.data.color = power, 3, color
bpy.ops.object.camera_add(location=(0,0,5))
scene.camera = bpy.context.object
scene.camera.data.type = "ORTHO"
scene.camera.data.ortho_scale = 2.15
for i in range(60):
    cell.rotation_euler = (0.8 + 0.48*math.sin(i*math.pi/30),0.2,-0.55)
    scene.render.filepath = f"/tmp/study/cells/{i}.png"
    bpy.ops.render.render(write_still=True)
