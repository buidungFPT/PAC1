"""Blender 5.x: render lineup + pose-check PNGs from the exported FBX files (round trip).
blender -b --python render_checks.py [-- impact|lineup|<Role>]
Outputs Scripts/Generated/Mechs/lineup.png, pose_<Role>.png (each mecha at the impact/mid frame, side view, +X to the right)."""
import json
import os
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
import mech_common as mc

ROLES_CHECK = ['Melee_A', 'Melee_B', 'Melee_C', 'HitChest', 'HitHead', 'Death']


def setup_render(w, h):
    sc = bpy.context.scene
    sc.render.engine = 'BLENDER_EEVEE'   # PBR (metallic) materials render black in Workbench
    sc.render.resolution_x, sc.render.resolution_y = w, h
    sc.display.shading.light = 'STUDIO'
    sc.display.shading.color_type = 'TEXTURE'
    sc.display.shading.show_cavity = False
    sc.render.film_transparent = False
    world = bpy.data.worlds.new('w')
    world.color = (0.55, 0.6, 0.65)
    world.use_nodes = True
    bg = world.node_tree.nodes['Background']
    bg.inputs[0].default_value, bg.inputs[1].default_value = (0.8, 0.85, 0.9, 1), 1.5
    sc.world = world
    sun = bpy.data.lights.new('sun', 'SUN')
    sun.energy = 4
    so = bpy.data.objects.new('sun', sun)
    sc.collection.objects.link(so)
    so.rotation_euler = (0.8, 0.3, 0.6)
    sc.display_settings.display_device = 'sRGB'


def add_floor(width):
    bpy.ops.mesh.primitive_plane_add(size=1, location=(0, 0, -0.5))
    f = bpy.context.object
    f.scale = (width, width, 1)
    m = bpy.data.materials.new('floor')
    m.diffuse_color = (0.25, 0.27, 0.3, 1)
    f.data.materials.append(m)


def camera(loc, target, ortho_scale):
    cam = bpy.data.cameras.new('c')
    cam.type = 'ORTHO'
    cam.ortho_scale = ortho_scale
    cam.clip_start, cam.clip_end = 10, 100000
    co = bpy.data.objects.new('c', cam)
    bpy.context.scene.collection.objects.link(co)
    co.location = loc
    d = Vector(target) - Vector(loc)
    co.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = co


def import_mech(Id, offset, role=None, frame=None, tint=None):
    """Append the mecha from its work .blend (identical data to the exported FBX), pose it."""
    path = str(mc.OUT / Id / f'{Id}_work.blend')
    with bpy.data.libraries.load(path) as (src, dst):
        dst.objects = list(src.objects)
        dst.actions = [a for a in src.actions if role and a.startswith(f'A_{Id}_{role}')]
    objs = [o for o in dst.objects if o]
    for o in objs:
        bpy.context.scene.collection.objects.link(o)
    arm = next(o for o in objs if o.type == 'ARMATURE')
    if role:
        mc.set_action(arm, dst.actions[0])
        bpy.context.scene.frame_set(int(frame), subframe=frame - int(frame))
    arm.location += Vector(offset)
    return arm, objs


def main():
    mode = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else ['lineup'] + ROLES_CHECK
    clips = json.loads((mc.OUT / 'clips.json').read_text())
    for what in mode:
        mc.clear()
        sc = bpy.context.scene
        sc.render.fps = mc.FPS
        n = len(mc.MECHS)
        spacing = 900
        if what.startswith('seq:'):
            _, Id, role = what.split(':')
            c = clips[Id][role]
            n = 7
            for i in range(n):
                t = c['duration'] * i / (n - 1)
                arm, _ = import_mech(Id, (0, 0, 0), role, t * mc.FPS)
                arm.location.x += (i - (n - 1) / 2) * 800
                # the single imported action is evaluated per object: bake the pose by copying
                mc.pose_at(arm, t * mc.FPS)
                mc.set_action(arm, None)   # keep the evaluated pose as static values
            setup_render(2048, 512)
            add_floor(20000)
            camera((0, -4000, 300), (0, 0, 300), 5600)
            sc.render.filepath = str(mc.OUT / f'seq_{Id}_{role}.png')
            bpy.ops.render.render(write_still=True)
            print('RENDERED', sc.render.filepath)
            continue
        only = os.environ.get('MECH_ONLY')
        for i, (Id, _) in enumerate(mc.MECHS):
            if only and Id != only:
                continue
            role = None if what == 'lineup' else what
            if role and role not in clips[Id]:
                continue
            frame = 0
            if role:
                c = clips[Id][role]
                frame = (c['impact'] if c['impact'] is not None else c['duration'] * 0.5) * mc.FPS
            import_mech(Id, (0, (i - (n - 1) / 2) * spacing if what == 'lineup' else 0, 0), role, frame)
            if what != 'lineup':
                for o in bpy.data.objects:
                    if o.type in ('MESH', 'ARMATURE'):
                        pass
        # side-by-side along X for pose images, along Y for the lineup
        if what != 'lineup':
            placed = [o for o in bpy.data.objects if o.parent is None and o.type == 'ARMATURE']
            for i, o in enumerate(placed):
                o.location.x += (i - (len(placed) - 1) / 2) * 1200
        setup_render(2048, 512)
        add_floor(20000)
        if what == 'lineup':
            # three-quarter view from the front-left of the line: characters face +X, so look from +X
            camera((4000, 0, 300), (0, 0, 300), 6600)
        elif what == 'Death':
            # bodies lie on the floor: look down from above-side so they are not edge-on
            camera((0, -3200, 2600), (0, 0, 100), 8400 if not only else 1400 * 4)
        else:
            camera((0, -4000, 300), (0, 0, 300), 8400 if not only else 1400 * 4)
        sc.render.filepath = str(mc.OUT / ('lineup.png' if what == 'lineup' else f'pose_{what}.png'))
        bpy.ops.render.render(write_still=True)
        print('RENDERED', sc.render.filepath)


if __name__ == '__main__':
    main()
