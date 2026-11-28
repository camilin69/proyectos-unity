"""Nubes cumulo volumetricas para el cielo del juego (impostores).

Se ejecuta DENTRO de Blender (runpy desde el MCP). Globales opcionales: VARIANTS (lista de indices, por defecto
0..7), RES (lado en px, 1024), SAMPLES (Cycles, 96).

Cada nube: un racimo de esferas (base plana, coliflor arriba) -> Mesh to Volume -> Volume Displace con ruido
(bordes deshilachados como niebla) -> Principled Volume blanco. Sol alto y algo de cielo azul de relleno, camara
ortografica de costado, fondo transparente. Sale RGBA en
TallerFinal/Assets/_Project/Art/Textures/Generadas/Nubes/T_Nube_<i>.png
"""
import math
import os
import random

import bpy
from mathutils import Vector

OUT = "C:/Users/HP/Documents/GitHub/proyectos-unity/TallerFinal/Assets/_Project/Art/Textures/Generadas/Nubes"
os.makedirs(OUT, exist_ok=True)
VARIANTS = globals().get("VARIANTS", list(range(8)))
RES = globals().get("RES", 1024)
SAMPLES = globals().get("SAMPLES", 96)


def scene():
    sc = bpy.data.scenes.get("NUBES_VOL") or bpy.data.scenes.new("NUBES_VOL")
    if bpy.context.window:                                # sin ventana (blender -b) no hay que activarla
        bpy.context.window.scene = sc
    for o in list(sc.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = SAMPLES
    sc.cycles.use_denoising = True
    sc.cycles.volume_bounces = 4
    sc.cycles.volume_step_rate = 1.0
    sc.render.film_transparent = True
    sc.render.resolution_x = RES
    sc.render.resolution_y = RES
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    try:
        sc.view_settings.view_transform = 'AgX'
    except TypeError:
        pass
    if sc.world is None:
        sc.world = bpy.data.worlds.new("Cielo_Nubes")
    w = sc.world
    w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND')
    bg.inputs[0].default_value = (0.35, 0.55, 1.0, 1.0)   # luz de cielo azul que rellena las sombras
    bg.inputs[1].default_value = 0.55
    sun = bpy.data.objects.new("Sol", bpy.data.lights.new("Sol", 'SUN'))
    sc.collection.objects.link(sun)
    sun.data.energy = 9.0
    sun.data.angle = math.radians(1.5)
    sun.rotation_euler = (math.radians(28), math.radians(-12), math.radians(20))
    cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam"))
    sc.collection.objects.link(cam)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = 24
    cam.location = (0, -40, 4.2)
    cam.rotation_euler = (math.radians(90), 0, 0)
    sc.camera = cam
    return sc


def cloud_mesh(sc, seed):
    rng = random.Random(seed)
    w, d = rng.uniform(6.5, 9.0), rng.uniform(3.0, 4.2)
    pieces = []
    blobs = []
    for _ in range(14):                                   # nucleo en domo
        x, y = rng.uniform(-w, w) * 0.75, rng.uniform(-d, d) * 0.7
        dome = max(0.0, 1 - (x / w) ** 2 - (y / d) ** 2)
        blobs.append((Vector((x, y, dome * rng.uniform(2.5, 7.5))), 1.8 + 2.0 * dome))
    for _ in range(26):                                   # coliflor encima
        c, r = blobs[rng.randrange(len(blobs))]
        dirv = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(0.1, 1))).normalized()
        blobs.append((c + dirv * r * rng.uniform(0.6, 0.85), r * rng.uniform(0.35, 0.6)))
    # todas las esferas en una sola malla con bmesh (sin operadores: funciona tambien sin ventana)
    import bmesh
    bm = bmesh.new()
    for (c, r) in blobs:
        geo = bmesh.ops.create_icosphere(bm, subdivisions=3, radius=r)
        bmesh.ops.translate(bm, vec=c, verts=geo["verts"])
    me = bpy.data.meshes.new(f"Nube_{seed}")
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(f"Nube_{seed}", me)
    sc.collection.objects.link(ob)
    ob.name = f"Nube_{seed}"
    for v in ob.data.vertices:                            # base plana
        if v.co.z < 0:
            v.co.z *= 0.15
    return ob


def volume_from(sc, mesh_ob, seed):
    vol = bpy.data.volumes.new(f"Vol_{seed}")
    vo = bpy.data.objects.new(f"VolNube_{seed}", vol)
    sc.collection.objects.link(vo)
    m2v = vo.modifiers.new("A_volumen", 'MESH_TO_VOLUME')
    m2v.object = mesh_ob
    m2v.resolution_mode = 'VOXEL_SIZE'
    m2v.voxel_size = 0.09
    m2v.interior_band_width = 0.6
    m2v.density = 1.0
    tex = bpy.data.textures.new(f"Ruido_{seed}", 'CLOUDS')
    tex.noise_scale = 1.1
    tex.noise_depth = 4
    disp = vo.modifiers.new("Deshilachar", 'VOLUME_DISPLACE')
    disp.texture = tex
    disp.strength = 1.1
    disp.texture_mid_level = (0.5, 0.5, 0.5)
    mesh_ob.hide_render = True
    mesh_ob.hide_viewport = True
    mat = bpy.data.materials.get("Volumen_Nube") or bpy.data.materials.new("Volumen_Nube")
    mat.use_nodes = True
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    pv = nt.nodes.new('ShaderNodeVolumePrincipled')
    pv.inputs["Color"].default_value = (1, 1, 1, 1)
    pv.inputs["Density"].default_value = 6.0
    pv.inputs["Anisotropy"].default_value = 0.35
    nt.links.new(pv.outputs[0], out.inputs["Volume"])
    vol.materials.append(mat)
    return vo


def render(variant):
    sc = scene()
    mesh_ob = cloud_mesh(sc, 300 + variant)
    volume_from(sc, mesh_ob, 300 + variant)
    sc.render.filepath = f"{OUT}/T_Nube_{variant}.png"
    if bpy.context.window:
        with bpy.context.temp_override(scene=sc):
            bpy.ops.render.render(write_still=True, scene=sc.name)
    else:
        bpy.context.window_manager  # noqa
        bpy.ops.render.render(write_still=True, scene=sc.name)
    return sc.render.filepath


DONE = [render(v) for v in VARIANTS]
print("nubes", DONE)
