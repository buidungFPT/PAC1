"""Blender 5.x: prepare the 6 CC0 mechas for Unreal (run: blender -b --python prepare_mechs.py [-- Id ...]).

Per mecha: bones renamed to the runtime names, +X forward / Z up, 540 cm tall, feet on Z=0,
SK_<Id>.fbx (mesh + armature), PBR textures as PNG, and one animation FBX per role built from
own clips or ATLAS-09 clips retargeted by bone name (world-space rest-relative rotation deltas).
Outputs: Scripts/Generated/Mechs/<Id>/..., clips.json, report.json (see docs/jaeger-mocap/context.md).
"""
import json
import os
import re
import sys
import importlib
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import numpy as np
from mathutils import Matrix, Vector, Quaternion
import mech_common as mc
import recolor as recolor_mod
importlib.reload(mc)

# role -> source. Melee entries are (clip owner, clip, strike index). Hit/Death: (owner, clip).
ATLAS_PUNCH = [('Atlas09', 'PunchCombo', k) for k in range(3)]
MELEE = {
    'Atlas09': ATLAS_PUNCH,
    'Aether02': [('Aether02', 'PunchCombo', k) for k in range(3)],
    'Seraph03': ATLAS_PUNCH,
    'Ronin04': [('Ronin04', 'SwordCombo', 0), ('Ronin04', 'SwordCombo', 1)],
    'Scorpio05': [('Scorpio05', 'ClawSlash', 0), ('Scorpio05', 'StingerStrike', 0), ('Scorpio05', 'ClawSlash', 1)],
    'Titan06': [('Titan06', 'RocketPunch', 0)],
}
HIT = {'Atlas09': 'Atlas09', 'Aether02': 'Aether02', 'Seraph03': 'Seraph03', 'Ronin04': 'Ronin04',
       'Scorpio05': 'Atlas09', 'Titan06': 'Atlas09'}
DEATH = {'Atlas09': 'Atlas09', 'Aether02': 'Aether02'}   # others: ATLAS-09 Collapse
# Locomotion loops. Only ATLAS-09 and AETHER-02 ship a Walk; the others borrow ATLAS-09's (user choice).
WALK = {'Aether02': 'Aether02'}   # others: ATLAS-09 Walk
LOOPS = (('Walk', lambda tid: WALK.get(tid, 'Atlas09')), ('Run', lambda tid: tid))
DETECT_HI = {}
# SwordCombo is a continuous flourish (reach never drops between the swings): strikes picked by hand.
# (f15 is a crouching draw, not a strike, so Ronin has two melee clips: the f30 and f47 slashes.)
MANUAL = {('Ronin04', 'SwordCombo'): [dict(impact=30, lo=24, hi=41), dict(impact=47, lo=40, hi=110)]}
MAX_MELEE_FRAMES = 30


def needed_clips():
    need = {}
    for target in mc.MECHS:
        tid = target[0]
        for owner, clip, _ in MELEE[tid]:
            need.setdefault(owner, set()).add(clip)
        need.setdefault(HIT[tid], set()).update(['HitChest', 'HitHead'])
        need.setdefault(DEATH.get(tid, 'Atlas09'), set()).add('Collapse')
        for clip, owner in LOOPS:
            need.setdefault(owner(tid), set()).add(clip)
    return need


def sample_sources(only=None):
    cache = {}
    stems = dict(mc.MECHS)
    for owner, clips in needed_clips().items():
        arm, _ = mc.import_glb(stems[owner])
        for clip in sorted(clips):
            cache[(owner, clip)] = mc.sample_action(arm, bpy.data.actions[clip])
    return cache


# ------------------------------------------------------------------ materials / textures
def extract_materials(armor, target, Id=None):
    images = {}

    def save(im, recolor=False):
        if im.name not in images:
            if recolor and Id in recolor_mod.RECIPES:
                recolor_mod.recolor_image(Id, im)
            fn = re.sub('[^A-Za-z0-9_]', '_', im.name.rsplit('.', 1)[0]) + '.png'
            im.filepath_raw = str(target / fn)
            im.file_format = 'PNG'
            im.save()
            if recolor and Id in recolor_mod.RECIPES:
                # the glTF image is packed: drop the stale pack, reload from the recoloured PNG, re-pack
                if im.packed_file:
                    im.unpack(method='REMOVE')
                im.reload()
                im.pack()
            images[im.name] = fn
        return images[im.name]

    def tex_of(socket):
        """image node feeding a socket (through normal-map / separate-color nodes)."""
        if not socket.links:
            return None
        node = socket.links[0].from_node
        while node.type in ('NORMAL_MAP', 'SEPARATE_COLOR'):
            inp = node.inputs.get('Color')
            if not inp or not inp.links:
                return None
            node = inp.links[0].from_node
        return node.image if node.type == 'TEX_IMAGE' and node.image else None

    specs = []
    for slot in armor.material_slots:
        mat = slot.material
        bs = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
        tex = {}
        for key, sock in [('base_color', 'Base Color'), ('normal', 'Normal'), ('emissive', 'Emission Color')]:
            im = tex_of(bs.inputs[sock])
            if im:
                tex[key] = save(im, recolor=(key == 'base_color'))
        orm = tex_of(bs.inputs['Metallic']) or tex_of(bs.inputs['Roughness'])
        if orm:
            tex['orm'] = save(orm)
        spec = {'name': mat.name, 'ue_name': re.sub('[^A-Za-z0-9_]', '_', mat.name),
                'color': list(bs.inputs['Base Color'].default_value)[:3],
                'metallic': bs.inputs['Metallic'].default_value,
                'roughness': bs.inputs['Roughness'].default_value,
                'emissive_color': list(bs.inputs['Emission Color'].default_value)[:3],
                'emissive_strength': bs.inputs['Emission Strength'].default_value,
                'textures': tex}
        spec.update(recolor_mod.SPEC_OVERRIDES.get(Id, {}).get(spec['ue_name'], {}))
        specs.append(spec)
    return specs


# ------------------------------------------------------------------ baking
def bake_action(arm, name, order, rest_t, plan):
    """plan: list of (entry, source_frame). Returns (action, expected world quats for checks)."""
    act = bpy.data.actions.new(name)
    ad = arm.animation_data or arm.animation_data_create()
    ad.action = act
    prev = {}
    expect = []
    ratio_cache = {}
    moving = set()
    rows = []
    for entry, f in plan:
        ratio = rest_t['pelvis'][3].z / entry['pelvis_z']
        pose = {}
        row = {}
        exp = {}
        for n in order:
            par, qrest, qrel, head = rest_t[n]
            base = (pose[par] if par else Quaternion()) @ qrel
            if n in entry['data']:
                qs, vs = mc.interp(entry, n, f)
                qs0 = entry['rest'][n][1]
                d = mc.RZQ @ (qs @ qs0.inverted()) @ mc.RZQ.inverted()
                qd = d @ qrest
                ql = base.inverted() @ qd
                loc = base.inverted() @ ((mc.RZ @ vs) * ratio)
            else:
                qd, ql, loc = base.copy(), Quaternion(), Vector()
            if n in prev and prev[n].dot(ql) < 0:
                ql = -ql
            prev[n] = ql
            pose[n] = qd
            exp[n] = qd
            row[n] = (ql, loc)
            if loc.length > 1e-3:
                moving.add(n)
        rows.append(row)
        expect.append(exp)
    moving.add('root')
    for j, row in enumerate(rows):
        for n, (ql, loc) in row.items():
            pb = arm.pose.bones[n]
            pb.rotation_mode = 'QUATERNION'
            pb.rotation_quaternion = ql
            pb.location = loc
            pb.keyframe_insert('rotation_quaternion', frame=j)
            if n in moving:
                pb.keyframe_insert('location', frame=j)
    return act, expect


def foot_vertices(armor):
    idx = {g.name: g.index for g in armor.vertex_groups}
    out = {}
    for side in ('foot_l', 'foot_r'):
        gi = idx.get(side)
        out[side] = [v.index for v in armor.data.vertices for g in v.groups if g.group == gi and g.weight > 0.5]
    return out


def skin_influences(armor):
    names = {g.index: g.name for g in armor.vertex_groups}
    vi, bn, w = [], [], []
    for v in armor.data.vertices:
        for g in v.groups:
            if g.weight > 1e-4:
                vi.append(v.index)
                bn.append(names[g.group])
                w.append(g.weight)
    return np.array(vi), np.array(bn), np.array(w)


def posed_min_z(arm, rest_co, infl, ids=None):
    vi, bn, w = infl
    out = np.zeros_like(rest_co)
    for name in set(bn.tolist()):
        sel = bn == name
        m = arm.pose.bones[name].matrix @ arm.data.bones[name].matrix_local.inverted()
        pts = rest_co[vi[sel]]
        np.add.at(out, vi[sel], (pts @ np.array(m.to_3x3()).T + np.array(m.translation)) * w[sel][:, None])
    return out[:, 2].min()


def measure(arm, armor, act, nframes, expect, foot_idx, rest_co, infl=None, lift=True, max_allowed=60.0):
    """min foot-vertex height, pose self-check error, tip reach (forward = +X)."""
    mc.set_action(arm, act)
    min_z, err, reach = 1e9, 0.0, []
    bones = arm.data.bones
    max_lift = 0.0
    root_q = bones['root'].matrix_local.to_quaternion()
    for j in range(nframes):
        mc.pose_at(arm, j)
        if lift:
            # keep the whole skinned mesh above the floor: raise the root where retargeting sank it
            lz = min(-posed_min_z(arm, rest_co, infl), max_allowed)   # cap: Scorpio's tail would lift the whole body
            if lz > 0.05:
                rb = arm.pose.bones['root']
                rb.location = rb.location + root_q.inverted() @ Vector((0, 0, lz))
                rb.keyframe_insert('location', frame=j)
                max_lift = max(max_lift, lz)
                mc.pose_at(arm, j)
        for side, ids in foot_idx.items():
            if not ids:
                continue
            m = arm.pose.bones[side].matrix @ bones[side].matrix_local.inverted()
            pts = rest_co[ids]
            z = (pts @ np.array(m.to_3x3()).T + np.array(m.translation))[:, 2].min()
            min_z = min(min_z, z)
        for n, q in expect[j].items():
            err = max(err, 2 * np.arccos(min(1.0, abs(arm.pose.bones[n].matrix.to_quaternion().normalized().dot(q)))))
        pel = arm.pose.bones['pelvis'].head
        reach.append(max(arm.pose.bones[t].tail.x - pel.x for t in mc.TIPS_NEW if t in arm.pose.bones))
    return float(min_z), float(np.degrees(err)), reach, max_lift


def first_near_max(r, tol=0.04):
    base = min(r[0], r[-1])
    m = max(r)
    return next(i for i, x in enumerate(r) if x >= m - tol * (m - base)), m


# ------------------------------------------------------------------ main per mecha
def export_fbx(path, objs, active, anim):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = active
    kw = dict(filepath=str(path), use_selection=True, object_types={o.type for o in objs},
              axis_forward='X', axis_up='Z', add_leaf_bones=False, apply_scale_options='FBX_SCALE_UNITS',
              use_mesh_modifiers=False, mesh_smooth_type='FACE', path_mode='STRIP', embed_textures=False,
              bake_anim=anim)
    if anim:
        kw.update(bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                  bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, bake_anim_step=1.0)
    bpy.ops.export_scene.fbx(**kw)


def build(Id, stem, cache):
    arm, armor = mc.import_glb(stem)
    out = mc.OUT / Id
    (out / 'Anims').mkdir(parents=True, exist_ok=True)
    # drop imported actions; the sources are already sampled
    mc.set_action(arm, None)
    for a in list(bpy.data.actions):
        bpy.data.actions.remove(a)
    # runtime bone names (also renames vertex groups)
    for b in list(arm.data.bones):
        new = mc.rename_bone(b.name)
        if new != b.name:
            b.name = new
    # +X forward, Z up, 540 cm, feet at Z=0 (x/y origin stays on the root bone)
    co = np.array([tuple(v.co) for v in armor.data.vertices])
    assert armor.matrix_world == Matrix.Identity(4), 'mesh world matrix must be identity'
    h_src = co[:, 2].max() - co[:, 2].min()
    k = mc.HEIGHT_CM / h_src
    xf = Matrix.Rotation(1.5707963267948966, 4, 'Z') @ Matrix.Scale(k, 4) @ Matrix.Translation((0, 0, -co[:, 2].min()))
    armor.data.transform(xf)
    arm.data.transform(xf)
    arm.name = 'Armature'
    armor.name = f'SK_{Id}_Mesh'
    bpy.context.view_layer.update()
    rest_co = np.array([tuple(v.co) for v in armor.data.vertices])
    height = float(rest_co[:, 2].max() - rest_co[:, 2].min())
    zmin = float(rest_co[:, 2].min())
    # facing check: toe end of the foot bone must be in front (+X) of the ankle
    fl = arm.data.bones['foot_l']
    forward = float(fl.tail_local.x - fl.head_local.x)
    assert forward > 0 and abs(height - 540) < 0.5, (Id, forward, height)
    materials = extract_materials(armor, out, Id)
    order = [b.name for b in mc.hierarchy(arm)]
    rest_t = mc.rest_info(arm)
    foot_idx = foot_vertices(armor)
    infl = skin_influences(armor)

    roles = {}
    clips = {}
    expect_all = {}
    plans = {}
    # melee
    for role, (owner, clip, si) in zip(['Melee_A', 'Melee_B', 'Melee_C'], MELEE[Id]):
        entry = cache[(owner, clip)]
        strikes = MANUAL.get((owner, clip)) or mc.detect_strikes(entry, hi=DETECT_HI.get(owner, 0.6))
        s = strikes[si]
        start, m = mc.strike_window(s, max_frames=MAX_MELEE_FRAMES)
        plans[role] = ([(entry, start + j) for j in range(m + 1)], f'{owner}:{clip}[{si}]@{start:.2f}+{m}f (impact src f{s["impact"]})', m, 0.35 * m / mc.FPS)
    for role, clip in (('HitChest', 'HitChest'), ('HitHead', 'HitHead')):
        entry = cache[(HIT[Id], clip)]
        n = entry['f1'] - entry['f0']
        plans[role] = ([(entry, entry['f0'] + j) for j in range(n + 1)], f'{HIT[Id]}:{clip}', n, None)
    dentry = cache[(DEATH.get(Id, 'Atlas09'), 'Collapse')]
    n = dentry['f1'] - dentry['f0']
    plans['Death'] = ([(dentry, dentry['f0'] + j) for j in range(n + 1)], f'{DEATH.get(Id, "Atlas09")}:Collapse', n, None)
    # In-place loops (last frame == first). Rotate so frame 0 is the left foot furthest forward:
    # Walk and Run then share a phase and the runtime can blend them at the same normalized time.
    for clip, owner in LOOPS:
        entry = cache[(owner(Id), clip)]
        n = entry['f1'] - entry['f0']
        start = max(range(n), key=lambda j: entry['foot_fwd'][j])
        plans[clip] = ([(entry, entry['f0'] + (start + j) % n) for j in range(n + 1)],
                       f'{owner(Id)}:{clip} loop from f{start}', n, None)

    actions = {}
    for role, (plan, label, m, impact) in plans.items():
        act, expect = bake_action(arm, f'A_{Id}_{role}', order, rest_t, plan)
        min_z, err, reach, max_lift = measure(arm, armor, act, len(plan), expect, foot_idx, rest_co, infl)
        actions[role] = act
        act.use_fake_user = True
        rec = {'source': label, 'frames': len(plan), 'fps': mc.FPS, 'duration': m / mc.FPS,
               'min_foot_z_cm': round(min_z, 2), 'ground_lift_cm': round(max_lift, 2), 'pose_check_error_deg': round(err, 4)}
        ci, rmax = first_near_max(reach)
        rec['target_peak_reach_cm'] = round(rmax, 1)
        rec['target_peak_reach_ratio'] = round(ci / m, 3)
        if impact is not None:
            rec['impact'] = impact
        roles[role] = rec
        if os.environ.get('MECH_DEBUG') and role == 'Melee_A':
            e = plan[0][0]
            print('DBG src', [round(e['reach'][int(f) - e['f0']], 1) for _, f in plan])
            print('DBG tgt', [round(x / k, 1) for x in reach])
        clips[role] = {'source': label, 'duration': round(m / mc.FPS, 6), 'impact': round(impact, 6) if impact is not None else None}
        if role in ('Walk', 'Run'):
            clips[role]['loop'] = True
    bpy.context.preferences.filepaths.save_version = 0   # no .blend1 backups
    # working file for the render checks (rest pose + all role actions)
    mc.set_action(arm, None)
    for pb in arm.pose.bones:
        pb.location, pb.rotation_quaternion, pb.scale = (0, 0, 0), (1, 0, 0, 0), (1, 1, 1)
    bpy.ops.wm.save_as_mainfile(filepath=str(out / f'{Id}_work.blend'), copy=True, compress=True)
    # export: mesh + armature (no animation) ...
    mc.set_action(arm, None)
    arm.animation_data_clear()
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.scene.unit_settings.scale_length = 0.01
    export_fbx(out / f'SK_{Id}.fbx', [arm, armor], arm, anim=False)
    # ... and one armature-only FBX per role
    for role, act in actions.items():
        mc.set_action(arm, act)
        n = roles[role]['frames'] - 1
        bpy.context.scene.frame_start, bpy.context.scene.frame_end = 0, n
        export_fbx(out / 'Anims' / f'A_{Id}_{role}.fbx', [arm], arm, anim=True)
    report = {'id': Id, 'glb': f'{stem}.glb', 'scale': k, 'height_cm': round(height, 3), 'min_z_cm': round(zmin, 4),
              'forward_check_cm': round(forward, 2), 'bones': [b.name for b in arm.data.bones],
              'bone_parents': {b.name: (b.parent.name if b.parent else None) for b in arm.data.bones},
              'verts': len(armor.data.vertices), 'faces': len(armor.data.polygons),
              'materials': [m['name'] for m in materials], 'material_specs': materials, 'roles': roles}
    (out / 'metadata.json').write_text(json.dumps(report, indent=1))
    print('MECH_PREPARED', Id, report['height_cm'], len(report['bones']), {r: v['frames'] for r, v in roles.items()})
    return report, clips


def main():
    only = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [m[0] for m in mc.MECHS]
    mc.OUT.mkdir(parents=True, exist_ok=True)
    cache = sample_sources()
    reports, all_clips = {}, {}
    for Id, stem in mc.MECHS:
        if Id in only:
            reports[Id], all_clips[Id] = build(Id, stem, cache)
    cj, rj = mc.OUT / 'clips.json', mc.OUT / 'report.json'
    if len(only) != len(mc.MECHS):   # partial run: merge with existing
        if cj.exists():
            all_clips = {**json.loads(cj.read_text()), **all_clips}
        if rj.exists():
            reports = {**json.loads(rj.read_text()), **reports}
    cj.write_text(json.dumps(all_clips, indent=1))
    rj.write_text(json.dumps(reports, indent=1))


main()
