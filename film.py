import bpy
import math
import os
import random

random.seed(404)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 2
scene.cycles.max_bounces = 0
scene.cycles.use_denoising = False
scene.render.resolution_x, scene.render.resolution_y = 960, 540
scene.render.resolution_percentage = 100
scene.render.filepath = os.environ['FRAMES'] + '/'
scene.frame_end = 144
scene.view_settings.view_transform = 'Standard'

def glow(color):
    mat = bpy.data.materials.new('Light')
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    emit = nodes.new('ShaderNodeEmission')
    emit.inputs[0].default_value = (*color, 1)
    mat.node_tree.links.new(emit.outputs[0], nodes['Material Output'].inputs[0])
    return mat

bpy.ops.object.camera_add(location=(0, 0, 12))
scene.camera = bpy.context.object
camera = scene.camera.data
for frame, lens in [(1, 28), (144, 52)]:
    camera.lens = lens
    camera.keyframe_insert('lens', frame=frame)

ice = glow((0.15, 0.75, 1))
gold = glow((1, 0.36, 0.08))
dark = glow((0.004, 0.009, 0.028))
bpy.ops.mesh.primitive_uv_sphere_add(segments=96, ring_count=64, radius=1.65)
bpy.context.object.data.materials.append(dark)
for i in range(9):
    bpy.ops.mesh.primitive_torus_add(major_radius=1.68+i*0.25,
        minor_radius=0.022 if i%3 == 0 else 0.009, major_segments=160)
    ring = bpy.context.object
    ring.data.materials.append(gold if i%3 == 0 else ice)
    for frame, angle in [(1, -1.5), (144, 1.5)]:
        ring.rotation_euler = (math.sin(i*0.47)*1.2, 0, angle+i*0.19)
        ring.keyframe_insert('rotation_euler', frame=frame)
for i in range(350):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1, radius=random.uniform(.009,.029),
        location=(random.uniform(-12,12),random.uniform(-7,7),random.uniform(-8,-4)))
    bpy.context.object.data.materials.append(ice)
bpy.ops.object.text_add(location=(0,0,1.7))
title = bpy.context.object.data
title.body = '4 0 4'
title.align_x = title.align_y = 'CENTER'
title.materials.append(glow((1,1,1)))
bpy.ops.render.render(animation=True)
