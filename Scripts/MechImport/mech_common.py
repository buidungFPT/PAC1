"""Shared helpers for the CC0 mecha import (Blender 5.x, run with blender -b --python)."""
import re
from pathlib import Path
import bpy
from mathutils import Matrix, Vector, Quaternion

ROOT = Path(__file__).resolve().parents[2]
SRC = ROOT / 'AssetSources/Mechs/models'
OUT = ROOT / 'Scripts/Generated/Mechs'
HEIGHT_CM = 540.0
FPS = 24

# slot order = model index used by the runtime
MECHS = [
    ('Atlas09', 'atlas-09'), ('Aether02', 'aether-02'), ('Seraph03', 'seraph-03'),
    ('Ronin04', 'ronin-04'), ('Scorpio05', 'scorpio-05'), ('Titan06', 'titan-06'),
]
ROLES = ['Melee_A', 'Melee_B', 'Melee_C', 'HitChest', 'HitHead', 'Death', 'Walk', 'Run']

_FIXED = {'chest': 'spine', 'upper_arm': 'upperarm', 'forearm': 'lowerarm', 'hand': 'hand',
          'thigh': 'thigh', 'shin': 'calf', 'foot': 'foot', 'shoulder': 'clavicle'}


def rename_bone(name):
    """Source bone name -> runtime bone name (asset contract)."""
    m = re.fullmatch(r'([a-z_]+)\.([LR])', name)
    if m and m.group(1) in _FIXED:
        return f'{_FIXED[m.group(1)]}_{m.group(2).lower()}'
    if name == 'chest':
        return 'spine'
    return name.lower().replace('.', '_')


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.render.fps = FPS


def import_glb(glb_stem):
    """Import a mecha GLB. Returns (armature, armor_mesh). Drops the stray Icosphere helper."""
    clear()
    bpy.ops.import_scene.gltf(filepath=str(SRC / f'{glb_stem}.glb'))
    arm = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    armor = max(meshes, key=lambda o: len(o.data.vertices))
    for o in meshes:
        if o is not armor:
            bpy.data.objects.remove(o)
    return arm, armor


def action_fcurves(action):
    out = []
    for layer in action.layers:
        for strip in layer.strips:
            for cb in strip.channelbags:
                out.extend(cb.fcurves)
    return out


def set_action(arm, action):
    ad = arm.animation_data or arm.animation_data_create()
    ad.action = action
    if action is not None and action.slots:
        ad.action_slot = action.slots[0]


def rest_rot(bone):
    return bone.matrix_local.to_3x3()


def pose_at(arm, frame):
    bpy.context.scene.frame_set(int(frame), subframe=float(frame) - int(frame))
    bpy.context.view_layer.update()


# ---------------------------------------------------------------- animation sampling
RZ = Matrix.Rotation(1.5707963267948966, 3, 'Z')   # source faces -Y, runtime faces +X
RZQ = RZ.to_quaternion()
TIPS = ['hand.L', 'hand.R', 'sword.R', 'stinger']
IMPACT_RATIO = 0.35


def hierarchy(arm):
    order = []
    def walk(b):
        order.append(b)
        for c in b.children:
            walk(c)
    for b in arm.data.bones:
        if b.parent is None:
            walk(b)
    return order


def rest_info(arm, renamed=True):
    """name -> (parent_name, Q_rest(armature space), Q_rel(rest rel. to parent), head)."""
    info = {}
    for b in hierarchy(arm):
        q = b.matrix_local.to_quaternion()
        if b.parent is None:
            qrel = q.copy()
        else:
            qrel = (b.parent.matrix_local.inverted() @ b.matrix_local).to_quaternion()
        info[b.name] = (b.parent.name if b.parent else None, q, qrel, b.head_local.copy())
    return info


def sample_action(arm, action, f0=None, f1=None):
    """Sample every integer frame. Bone names are runtime names (rename_bone) when
    `rename` was applied by the caller through the action keys; here raw names are mapped."""
    set_action(arm, action)
    if f0 is None:
        f0, f1 = int(round(action.frame_range[0])), int(round(action.frame_range[1]))
    info = rest_info(arm)
    frames = list(range(f0, f1 + 1))
    data = {rename_bone(n): [] for n in info}
    reach = []
    foot_fwd = []   # forward (source -Y) position of foot.L per frame, for loop phase alignment
    names = {n: rename_bone(n) for n in info}
    for f in frames:
        pose_at(arm, f)
        for n in info:
            pb = arm.pose.bones[n]
            par = info[n][0]
            qp = arm.pose.bones[par].matrix.to_quaternion() if par else Quaternion()
            qrel = info[n][2]
            v = (qp @ qrel) @ pb.location
            data[names[n]].append((pb.matrix.to_quaternion().normalized(), Vector(v)))
        pel = arm.pose.bones['pelvis'].head
        r = [-(arm.pose.bones[t].tail.y - pel.y) for t in TIPS if t in arm.pose.bones]
        reach.append(max(r))
        if 'foot.L' in arm.pose.bones:
            foot_fwd.append(-(arm.matrix_world @ arm.pose.bones['foot.L'].head).y)
    rest = {names[n]: (names[i[0]] if i[0] else None, i[1].copy(), i[2].copy(), i[3].copy()) for n, i in info.items()}
    return {'f0': f0, 'f1': f1, 'data': data, 'reach': reach, 'foot_fwd': foot_fwd, 'rest': rest,
            'pelvis_z': rest['pelvis'][3].z}


def interp(entry, bone, f):
    arr = entry['data'][bone]
    x = min(max(f, entry['f0']), entry['f1']) - entry['f0']
    i = int(x)
    j = min(i + 1, len(arr) - 1)
    t = x - i
    q0, v0 = arr[i]
    q1, v1 = arr[j]
    if q0.dot(q1) < 0:
        q1 = -q1
    return q0.slerp(q1, t), v0.lerp(v1, t)


def detect_strikes(entry, hi=0.6, tol=0.04):
    """Strikes = runs where hand/weapon forward reach is >= base + hi*(peak-base).
    Returns [{impact, lo, hi, peak}] in source frames; lo/hi = retraction troughs."""
    r = entry['reach']
    f0 = entry['f0']
    base = min(r[0], r[-1])
    peak = max(r)
    thr = base + hi * (peak - base)
    runs, cur = [], None
    for i, x in enumerate(r):
        if x >= thr:
            cur = cur or [i, i]
            cur[1] = i
        elif cur:
            runs.append(cur)
            cur = None
    if cur:
        runs.append(cur)
    # merge runs separated by < 4 frames
    merged = []
    for a in runs:
        if merged and a[0] - merged[-1][1] < 4:
            merged[-1][1] = a[1]
        else:
            merged.append(a)
    out = []
    for a, b in merged:
        rm = max(r[a:b + 1])
        imp = next(i for i in range(a, b + 1) if r[i] >= rm - tol * (rm - base))
        out.append({'impact': f0 + imp, 'peak': rm, 'run': (f0 + a, f0 + b)})
    for k, s in enumerate(out):
        lo = f0 if k == 0 else f0 + min(range(out[k - 1]['run'][1] - f0, s['run'][0] - f0 + 1), key=lambda i: r[i])
        hi_ = f0 + len(r) - 1 if k == len(out) - 1 else f0 + min(range(s['run'][1] - f0, out[k + 1]['run'][0] - f0 + 1), key=lambda i: r[i])
        s['lo'], s['hi'] = lo, hi_
    return out


def strike_window(s, max_frames=36, min_frames=14):
    """Window (start_frame (float), M frames) with impact at exactly 35% of M."""
    i, lo, hi_ = s['impact'], s['lo'], s['hi']
    m = int(min(max_frames, (i - lo) / IMPACT_RATIO, (hi_ - i) / (1 - IMPACT_RATIO)))
    m = max(m, min_frames)
    return i - IMPACT_RATIO * m, m

TIPS_NEW = ['hand_l', 'hand_r', 'sword_r', 'stinger']
