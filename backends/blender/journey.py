"""Cycles illustrations for a Year 6 circulation lesson. Units are illustrative."""
import bpy
from mathutils import Vector
from math import sin, cos, pi
import random
from pathlib import Path

random.seed(14)
bpy.ops.wm.read_factory_settings(use_empty=True)
s = bpy.context.scene
s.render.engine = "CYCLES"
prefs = bpy.context.preferences.addons["cycles"].preferences
prefs.compute_device_type = "CUDA"
prefs.refresh_devices()
for dev in prefs.devices:
    dev.use = dev.type == "CUDA"
assert any(d.use for d in prefs.devices)
s.cycles.device = "GPU"
import json
lesson = json.loads(Path("lesson.json").read_text())
s.cycles.samples = lesson.get("studio",{}).get("cyclesSamples",128)
s.cycles.use_adaptive_sampling = True
s.cycles.adaptive_threshold = .04
s.cycles.adaptive_min_samples = 4
s.cycles.denoiser = "OPENIMAGEDENOISE"
if hasattr(s.cycles,"denoising_use_gpu"): s.cycles.denoising_use_gpu = True
s.cycles.max_bounces = 2
s.cycles.use_denoising = True
s.render.use_persistent_data = True
s.render.resolution_percentage = 100
s.render.fps = 60
s.render.image_settings.compression = 12
s.view_settings.view_transform = "AgX"
s.view_settings.look = "AgX - Medium High Contrast"
s.world = bpy.data.worlds.new("Studio")
s.world.color = (.08,.06,.08)
bpy.ops.object.camera_add()
cam = s.camera = bpy.context.object

def material(name, color, rough=.38):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    node = m.node_tree.nodes["Principled BSDF"]
    node.inputs["Base Color"].default_value = (*color,1)
    node.inputs["Roughness"].default_value = rough
    if name != "Vessel wall":
        node.inputs["Subsurface Weight"].default_value = .075
        node.inputs["Subsurface Scale"].default_value = .032
        noise = m.node_tree.nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 38 if name=="Lungs" else 16
        bump = m.node_tree.nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = .17
        bump.inputs["Distance"].default_value = .018
        m.node_tree.links.new(noise.outputs["Fac"],bump.inputs["Height"])
        m.node_tree.links.new(bump.outputs[0],node.inputs["Normal"])
    return m

def ball(loc, scale, mat, parent=None):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=56, ring_count=32, location=loc)
    o = bpy.context.object
    o.scale = scale
    o.parent = parent
    o.data.materials.append(mat)
    bpy.ops.object.shade_smooth()
    return o

def tube(pts, width, mat, parent=None):
    c = bpy.data.curves.new("Vessel","CURVE")
    c.dimensions = "3D"
    c.bevel_depth = width
    c.bevel_resolution = 4
    c.use_fill_caps = True
    sp = c.splines.new("BEZIER")
    sp.bezier_points.add(len(pts)-1)
    for p,v in zip(sp.bezier_points,pts):
        p.co = v[:3]
        p.handle_left_type = p.handle_right_type = "AUTO"
        p.radius = v[3] if len(v)>3 else 1
    o = bpy.data.objects.new(mat.name,c)
    s.collection.objects.link(o)
    o.parent = parent
    c.materials.append(mat)
    return o

def light(loc, power, color, size):
    bpy.ops.object.light_add(type="POINT",location=loc)
    o = bpy.context.object
    o.data.energy, o.data.color, o.data.shadow_soft_size = power,color,size
    return o

def aim(target):
    cam.rotation_euler = (Vector(target)-cam.location).to_track_quat("-Z","Y").to_euler()

def save(kind,i):
    s.render.filepath = str(Path.cwd()/kind/(str(i)+(".jpg" if kind=="artery" else ".png")))
    bpy.ops.render.render(write_still=True)

red = material("Aorta",(.75,.027,.025))
blue = material("Pulmonary artery",(.02,.16,.38))
pink = material("Lungs",(.78,.23,.21),.51)
air = material("Airway",(.94,.71,.55))
muscle = material("Myocardium",(.46,.024,.039))
coral = material("Coronary",(.98,.185,.095))
s.render.film_transparent = True
s.render.resolution_x = s.render.resolution_y = 2048
cam.data.type = "ORTHO"
cam.data.ortho_scale = 7.6
light((-4,-5,5),1300,(1,.84,.75),3)
light((4,-4,1),850,(.74,.86,1),3)
light((2,2,4),1400,(1,.55,.42),2)
lungs = []
for sign in [-1,1]:
    lung = ball((1.75*sign,.4,0),(1.36,.88,2.44),pink)
    lungs.append(lung)
    # Oblique fissures and the additional horizontal fissure on the right lung.
    for v in lung.data.vertices:
        x,y,z=v.co
        groove=.035*max(0,1-abs(z+.32-.24*sign*x)/.06)
        if sign<0: groove+=.025*max(0,1-abs(z-.16)/.05)
        v.co.y*=1-groove
        if sign>0 and x<0: v.co.x+=.24*x*x*max(0,1-abs(z+.25))
    for v in lung.data.vertices:
        x,y,z = v.co
        v.co.x = x*(1-.28*z) - sign*.12*z
        if z<-.5: v.co.z = -.5+(z+.5)*.64
    tube([(0,-.28,2.95),(0,-.28,1.25),(sign*.94,-.48,.55,.72),(sign*1.7,-.56,-.76,.23)],.16,air)
    for j in range(6):
        a = .74-j*.24
        x = 1.05+j*.12
        b = a + (.7 if j%2==0 else -.36)
        tube([(sign*x,-.53,a),(sign*(x+.43),-.56,b),(sign*(x+.84),-.47,b+.14,.22)],.055,air)
        for k in [-1,1]:
            tube([(sign*(x+.43),-.56,b),(sign*(x+.66),-.53,b+.24*k,.2)],.028,air)
    for j,mat in enumerate([blue,red]):
        z = .04-.44*j
        tube([(0,-.85,z),(sign*1.35,-.67,z),(sign*2.1,-.56,z+.18,.32)],.115,mat)
        for k in range(5):
            end = -1.24+k*.61
            tube([(sign*1.35,-.67,z),(sign*1.98,-.61,.65*end+z*.45),(sign*2.63,-.45,end,.12)],.052,mat)

for i in range(10):
    tube([(-.16,-.33,1.34+i*.16),(0,-.45,1.34+i*.16),(.16,-.33,1.34+i*.16)],.026,air)
pump = bpy.data.objects.new("Heartbeat",None)
s.collection.objects.link(pump)
heart = ball((.16,-1.04,-.88),(1.06,.76,1.32),muscle,pump)
for v in heart.data.vertices:
    x,y,z = v.co
    v.co.x = x*(1+.33*z)-.35*z
    v.co.y *= 1+.23*z
atria=[]
for sign in [-1,1]:
    atria.append(ball((.61*sign,-1.02,.015),(.49,.51,.51),muscle,pump))
tube([(.31,-1.16,0),(.03,-1.07,.86),(.39,-1.04,1.16),(.82,-.87,.96),(.83,-.68,-.66)],.205,red,pump)
for j in range(3):
    x=.14+j*.2
    tube([(x,-1.04,1.02),(x+.02,-1,1.35),(x+.12,-.95,1.65,.8)],.071,red,pump)
tube([(-.69,-1,.06),(-.82,-.89,.73),(-.89,-.84,1.53)],.155,blue,pump)
tube([(-.31,-1.52,-.38),(-.04,-1.46,.43),(.49,-1.4,.68),(1.43,-.71,.53,.65)],.185,blue,pump)
tube([(-.1,-1.44,.31),(-.64,-1.42,.49),(-1.43,-.72,.53,.7)],.13,blue,pump)
for j in range(2):
    x=.16+j*.09
    tube([(x,-1.67,-.22),(x-.06,-1.84,-.9),(x+.22,-1.62,-1.64),(x+.31,-1.35,-2,.25)],.039,coral if j==0 else blue,pump)
for j in range(5):
    z=-.39-.27*j
    for k in [-1,1]:
        tube([(.17,-1.8,z),(.23+.37*k,-1.76,z-.11),(.31+.65*k,-1.49,z-.29,.18)],.027,coral,pump)
# Paired pulmonary veins, inferior vena cava and tapering coronary branches.
tube([(-.66,-.82,.02),(-.8,-.65,-.9),(-.76,-.54,-1.83)],.14,blue,pump)
for sign in (-1,1):
    for z in (-.18,-.44):
        tube([(.38,-.73,.04),(sign*.93,-.61,z),(sign*1.75,-.59,z+.1,.6)],.088,red,pump)
    for n in range(6):
        z=-.43-.215*n
        tube([(.2,-1.79,z),(.2+sign*.33,-1.76,z-.16,.7),(.19+sign*.47,-1.66,z-.35,.15)],.019,coral,pump)
heart.shape_key_add(name="Rest")
squeeze=heart.shape_key_add(name="Ventricular systole")
for v in squeeze.data:
    x,y,z=v.co
    w=max(0,min(1,.75-.6*z))
    v.co.x=x*(1-.072*w)-y*.07*w
    v.co.y=y*(1-.09*w)+x*.07*w
    v.co.z=z+.065*w
cam.location=(0,-14,1.54)
aim((0,0,.24))
bpy.ops.wm.save_as_mainfile(filepath=str(Path.cwd()/"anatomy.blend"))
for i in range(192):
    a=2*pi*i/192
    pulse=max(0,sin(4*a))**2
    squeeze.value=pulse
    for atrium in atria:
        atrium.scale.z=.51*(1-.14*max(0,sin(4*a+1.68))**3)
    pump.scale=(1-.094*pulse,1-.07*pulse,1-.072*pulse)
    for lung in lungs: lung.scale.x=1.36+.038*sin(a)
    cam.location=(1.45*sin(a),-14,1+.54*cos(a))
    aim((0,0,.24))
    save("organs",i)

for obj in list(s.objects):
    if obj!=cam: bpy.data.objects.remove(obj,do_unlink=True)
s.render.film_transparent=False
s.render.resolution_x,s.render.resolution_y=3840,2160
s.render.image_settings.file_format="JPEG"
s.render.image_settings.quality=99
cam.data.type="PERSP"
cam.data.lens=22
wall=material("Vessel wall",(.42,.018,.029),.55)
bpy.ops.mesh.primitive_cylinder_add(vertices=128,radius=3,depth=100,end_fill_type="NOTHING",location=(0,0,-14))
o=bpy.context.object
o.data.materials.append(wall)
bpy.ops.object.shade_smooth()
nodes=wall.node_tree.nodes
links=wall.node_tree.links
noise=nodes.new("ShaderNodeTexNoise")
noise.inputs["Scale"].default_value=4
links.new(nodes.new("ShaderNodeTexCoord").outputs["Object"],noise.inputs["Vector"])
bump=nodes.new("ShaderNodeBump")
bump.inputs["Strength"].default_value=.24
links.new(noise.outputs["Fac"],bump.inputs["Height"])
links.new(bump.outputs[0],nodes["Principled BSDF"].inputs["Normal"])
# A low-density scattering medium softens the tunnel in the distance.
bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=2.99,depth=96,location=(0,0,-29))
mist=bpy.data.materials.new("Plasma haze")
mist.use_nodes=True
mist.node_tree.nodes.remove(mist.node_tree.nodes["Principled BSDF"])
scatter=mist.node_tree.nodes.new("ShaderNodeVolumeScatter")
scatter.inputs["Density"].default_value=.009
scatter.inputs["Color"].default_value=(1,.28,.19,1)
mist.node_tree.links.new(scatter.outputs[0],mist.node_tree.nodes["Material Output"].inputs["Volume"])
bpy.context.object.data.materials.append(mist)
cells=[]
for j in range(65):
    a=random.random()*2*pi
    r=random.uniform(1.08,2.46)
    cell=ball((r*cos(a),r*sin(a),0),(.43,)*3,red)
    for v in cell.data.vertices:
        v.co.z *= .11+.65*(v.co.x**2+v.co.y**2)
    cells.append((cell,random.uniform(-23,1),a))
hero=ball((0,0,0),(.67,)*3,red)
for v in hero.data.vertices:
    v.co.z *= .11+.65*(v.co.x**2+v.co.y**2)
lights=[light((0,0,0),p,c,1.35) for p,c in [(400,(1,.66,.51)),(700,(1,.26,.13)),(900,(1,.44,.22))]]
for i in range(480):
    a=i*pi/240
    z=-i/12
    cam.location=(.29*sin(a),.27*cos(a),z)
    aim((.35*cos(a),0,z-6))
    hero.location=(1.10+.38*cos(a),.39*sin(2*a),z-3.05+.57*sin(a))
    hero.rotation_euler=(.68+.41*cos(a),.49*sin(a),a)
    for cell,offset,angle in cells:
        cell.location.z=z+(offset+i/10+23)%24-23
        cell.rotation_euler=(2*a+angle,.9*cos(2*a+angle),angle)
    for j,l in enumerate(lights): l.location=(.54*(-1)**j,1-j,z-.5-5*j)
    save("artery",i)
