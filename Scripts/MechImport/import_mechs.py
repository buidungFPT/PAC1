"""UnrealEditor-Cmd Python: import the prepared CC0 mechas (Scripts/Generated/Mechs/<Id>).
Creates /Game/Mechs/<Id>/{SK_<Id>, SK_<Id>_Skeleton, Materials, Textures, Anims/A_<Id>_<Role>}.
Run through Scripts/MechImport/import_mechs.sh (editor lock). Env MECH_ONLY=Id[,Id] limits the run; MECH_TEXTURES_ONLY=1 refreshes only textures + materials."""
from pathlib import Path
import json
import os
import re
import unreal

ROOT = Path(__file__).resolve().parents[2]
GEN = ROOT / 'Scripts/Generated/Mechs'
DEST = '/Game/Mechs'
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDIT = unreal.MaterialEditingLibrary
EAL = unreal.EditorAssetLibrary
MP = unreal.MaterialProperty


def safe(name):
    return re.sub('[^A-Za-z0-9_]', '_', name)


def task(filename, path, name, options=None):
    t = unreal.AssetImportTask()
    for k, v in dict(filename=str(filename), destination_path=path, destination_name=name,
                     automated=True, replace_existing=True, save=True).items():
        t.set_editor_property(k, v)
    if options:
        t.set_editor_property('options', options)
    return t


def make_material(spec, path, tex):
    name = 'M_' + spec['ue_name']
    mat = unreal.load_asset(f'{path}/{name}') if EAL.does_asset_exist(f'{path}/{name}') else \
        TOOLS.create_asset(name, path, unreal.Material, unreal.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided', True)
    EDIT.set_material_usage(mat, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    t = spec['textures']

    def sample(key, x, y, kind):
        n = EDIT.create_material_expression(mat, unreal.MaterialExpressionTextureSample, x, y)
        n.set_editor_property('texture', tex[t[key]])
        n.set_editor_property('sampler_type', kind)
        return n

    def const(v, x, y):
        n = EDIT.create_material_expression(mat, unreal.MaterialExpressionConstant, x, y)
        n.set_editor_property('r', float(v))
        return n

    def color(c, x, y):
        n = EDIT.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, x, y)
        n.set_editor_property('constant', unreal.LinearColor(c[0], c[1], c[2], 1))
        return n

    S = unreal.MaterialSamplerType
    if 'base_color' in t:
        EDIT.connect_material_property(sample('base_color', -500, 0, S.SAMPLERTYPE_COLOR), 'RGB', MP.MP_BASE_COLOR)
    else:
        EDIT.connect_material_property(color(spec['color'], -500, 0), '', MP.MP_BASE_COLOR)
    if 'normal' in t:
        EDIT.connect_material_property(sample('normal', -500, 250, S.SAMPLERTYPE_NORMAL), 'RGB', MP.MP_NORMAL)
    if 'orm' in t:
        orm = sample('orm', -500, 500, S.SAMPLERTYPE_LINEAR_COLOR)
        EDIT.connect_material_property(orm, 'G', MP.MP_ROUGHNESS)
        EDIT.connect_material_property(orm, 'B', MP.MP_METALLIC)
        EDIT.connect_material_property(orm, 'R', MP.MP_AMBIENT_OCCLUSION)
    else:
        EDIT.connect_material_property(const(spec['roughness'], -500, 500), '', MP.MP_ROUGHNESS)
        EDIT.connect_material_property(const(spec['metallic'], -500, 600), '', MP.MP_METALLIC)
    strength = min(float(spec['emissive_strength']), 4.0)
    if strength > 0:
        if 'emissive' in t:
            src, out = sample('emissive', -700, 800, S.SAMPLERTYPE_COLOR), 'RGB'
        else:
            src, out = color(spec['emissive_color'], -700, 800), ''
        mul = EDIT.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 800)
        EDIT.connect_material_expressions(src, out, mul, 'A')
        EDIT.connect_material_expressions(const(strength, -700, 950), '', mul, 'B')
        EDIT.connect_material_property(mul, '', MP.MP_EMISSIVE_COLOR)
    EDIT.recompile_material(mat)
    EAL.save_loaded_asset(mat, False)
    return mat


def import_textures(meta, folder, path):
    textures = {}
    wanted = {}
    for spec in meta['material_specs']:
        for key, fn in spec['textures'].items():
            wanted.setdefault(fn, set()).add(key)
    for fn, keys in sorted(wanted.items()):
        name = 'T_' + safe(Path(fn).stem)
        TOOLS.import_asset_tasks([task(folder / fn, path + '/Textures', name)])
        tx = unreal.load_asset(f'{path}/Textures/{name}')
        if not tx:
            raise RuntimeError('texture import failed ' + fn)
        if 'normal' in keys:
            tx.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP)
            tx.set_editor_property('flip_green_channel', True)   # glTF normals are +Y, Unreal wants -Y
            tx.set_editor_property('srgb', False)
        elif 'orm' in keys:
            tx.set_editor_property('srgb', False)
        else:
            tx.set_editor_property('srgb', True)
        EAL.save_loaded_asset(tx, False)
        textures[fn] = tx
    return textures


def import_mesh(Id, folder, path):
    o = unreal.FbxImportUI()
    for k, v in dict(import_mesh=True, import_as_skeletal=True, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH,
                     automated_import_should_detect_type=False, import_animations=False, import_materials=False,
                     import_textures=False, create_physics_asset=False).items():
        o.set_editor_property(k, v)
    d = o.get_editor_property('skeletal_mesh_import_data')
    for k, v in dict(import_morph_targets=False, convert_scene=True, force_front_x_axis=False,
                     import_uniform_scale=1.0, use_t0_as_ref_pose=False).items():
        d.set_editor_property(k, v)
    name = f'SK_{Id}'
    t = task(folder / f'{name}.fbx', path, name, o)
    TOOLS.import_asset_tasks([t])
    mesh = unreal.load_asset(f'{path}/{name}')
    if not isinstance(mesh, unreal.SkeletalMesh):
        raise RuntimeError(f'skeletal import failed {Id}: {t.imported_object_paths}')
    return mesh


def import_anim(Id, role, folder, path, skeleton):
    o = unreal.FbxImportUI()
    for k, v in dict(import_mesh=False, import_as_skeletal=True, mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION,
                     automated_import_should_detect_type=False, import_animations=True, import_materials=False,
                     import_textures=False, skeleton=skeleton).items():
        o.set_editor_property(k, v)
    ad = o.get_editor_property('anim_sequence_import_data')
    ad.set_editor_property('animation_length', unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    ad.set_editor_property('use_default_sample_rate', False)
    ad.set_editor_property('custom_sample_rate', 24)
    ad.set_editor_property('import_uniform_scale', 1.0)
    ad.set_editor_property('convert_scene', True)
    name = f'A_{Id}_{role}'
    t = task(folder / 'Anims' / f'{name}.fbx', path + '/Anims', name, o)
    TOOLS.import_asset_tasks([t])
    seq = unreal.load_asset(f'{path}/Anims/{name}')
    if not isinstance(seq, unreal.AnimSequence):
        raise RuntimeError(f'anim import failed {Id}/{role}: {t.imported_object_paths}')
    return seq


def forward_check(seq, meta, role_rec):
    """global +X of the strongest tip vs pelvis at the impact time, from the imported sequence."""
    lib = unreal.AnimationLibrary
    parents = meta['bone_parents']

    def glob(bone, time):
        chain, b = [], bone
        while b:
            chain.append(b)
            b = parents[b]
        m = unreal.Transform()
        for n in reversed(chain):
            local = lib.get_bone_pose_for_time(seq, n, time, False)
            m = local * m
        return m.translation
    t = role_rec.get('impact') or role_rec['duration'] * 0.5
    tips = [b for b in ('hand_l', 'hand_r', 'sword_r', 'stinger') if b in parents]
    pelvis = glob('pelvis', t)
    return round(max(glob(b, t).x - pelvis.x for b in tips), 1)


def main():
    only = [x for x in os.environ.get('MECH_ONLY', '').split(',') if x]   # comma-separated ids
    report = []
    if only and (GEN / 'import-report.json').exists():
        report = [r for r in json.loads((GEN / 'import-report.json').read_text()) if r['id'] not in only]
    clips = json.loads((GEN / 'clips.json').read_text())
    for Id in [m for m in clips if not only or m in only]:
        folder = GEN / Id
        meta = json.loads((folder / 'metadata.json').read_text())
        path = f'{DEST}/{Id}'
        tex = import_textures(meta, folder, path)
        mats = {s['ue_name']: make_material(s, path + '/Materials', tex) for s in meta['material_specs']}
        if os.environ.get('MECH_TEXTURES_ONLY'):   # recolour pass: refresh textures + materials, keep mesh/anims
            EAL.save_directory(path, False, True)
            unreal.log('MECH_RETEXTURED ' + Id)
            continue
        mesh = import_mesh(Id, folder, path)
        skeleton = mesh.get_editor_property('skeleton')
        if not skeleton:
            raise RuntimeError('missing skeleton ' + Id)
        slots = list(mesh.get_editor_property('materials'))
        names = []
        for i, slot in enumerate(slots):
            sn = str(slot.get_editor_property('imported_material_slot_name'))
            names.append(sn)
            found = mats.get(safe(sn)) or mats.get(sn) or next((v for k, v in mats.items() if safe(k) == safe(sn)), None)
            if not found:   # FBX keeps the Blender slot order
                found = list(mats.values())[i]
                unreal.log_warning(f'MECH_SLOT_BY_INDEX {Id} {sn}')
            slot.set_editor_property('material_interface', found)
        mesh.set_editor_property('materials', slots)
        EAL.save_loaded_asset(mesh, False)
        EAL.save_loaded_asset(skeleton, False)
        anims = {}
        for role in clips[Id]:
            seq = import_anim(Id, role, folder, path, skeleton)
            rec = {'asset': seq.get_path_name(), 'length_s': round(seq.get_editor_property('sequence_length'), 4),
                   'expected_s': clips[Id][role]['duration'],
                   'skeleton': seq.get_editor_property('skeleton').get_path_name()}
            try:
                rec['impact_forward_reach_cm'] = forward_check(seq, meta, {**clips[Id][role]})
            except Exception as e:   # diagnostics only
                rec['forward_check_error'] = str(e)[:120]
            EAL.save_loaded_asset(seq, False)
            anims[role] = rec
        EAL.save_directory(path, False, True)
        b = mesh.get_bounds()
        report.append({'id': Id, 'mesh': mesh.get_path_name(), 'skeleton': skeleton.get_path_name(),
                       'materials': names, 'bounds_origin': str(b.origin), 'bounds_extent': str(b.box_extent),
                       'height_cm': round(b.box_extent.z * 2, 2), 'anims': anims})
        unreal.log('MECH_IMPORTED ' + Id + ' ' + str(b.box_extent))
    if not os.environ.get('MECH_TEXTURES_ONLY'):
        (GEN / 'import-report.json').write_text(json.dumps(report, indent=2))
    unreal.log(f'MECH_IMPORT_COMPLETE {len(report)}')


main()
