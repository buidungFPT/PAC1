"""Asset contract checks for the 6 CC0 mechas (docs/jaeger-mocap/context.md)."""
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
GEN = ROOT / 'Scripts/Generated/Mechs'
CONTENT = ROOT / 'Content/Mechs'
IDS = ['Atlas09', 'Aether02', 'Seraph03', 'Ronin04', 'Scorpio05', 'Titan06']
REQUIRED_ROLES = ['Melee_A', 'HitChest', 'HitHead', 'Death']
BONES = ['pelvis', 'spine', 'head'] + [f'{b}_{s}' for b in ('upperarm', 'lowerarm', 'hand', 'thigh', 'calf', 'foot') for s in 'lr']


def load(name):
    return json.loads((GEN / name).read_text())


class MechAssetTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = load('report.json')
        cls.clips = load('clips.json')
        cls.imported = {r['id']: r for r in load('import-report.json')}

    def test_all_mechas_present(self):
        for i in IDS:
            self.assertIn(i, self.report)
            self.assertIn(i, self.clips)
            self.assertIn(i, self.imported)

    def test_required_bones_and_runtime_names(self):
        for i in IDS:
            bones = set(self.report[i]['bones'])
            self.assertLessEqual(set(BONES), bones, i)
            self.assertFalse([b for b in bones if '.' in b or b != b.lower()], f'{i}: non-runtime bone names')

    def test_height_540_and_grounded(self):
        for i in IDS:
            self.assertAlmostEqual(self.report[i]['height_cm'], 540, delta=1, msg=i)
            self.assertAlmostEqual(self.report[i]['min_z_cm'], 0, delta=0.5, msg=i)
            self.assertGreater(self.report[i]['forward_check_cm'], 0, f'{i}: foot must point to +X')
            self.assertAlmostEqual(self.imported[i]['height_cm'], 540, delta=1, msg=f'{i} in Unreal')

    def test_uassets_exist(self):
        for i in IDS:
            for rel in (f'SK_{i}.uasset', f'SK_{i}_Skeleton.uasset'):
                self.assertTrue((CONTENT / i / rel).exists(), f'{i}/{rel}')
            for role in REQUIRED_ROLES:
                self.assertTrue((CONTENT / i / 'Anims' / f'A_{i}_{role}.uasset').exists(), f'{i} {role}')
            for role in self.clips[i]:
                self.assertTrue((CONTENT / i / 'Anims' / f'A_{i}_{role}.uasset').exists(), f'{i} {role}')

    def test_required_roles_in_clips_json(self):
        for i in IDS:
            self.assertLessEqual(set(REQUIRED_ROLES), set(self.clips[i]), i)

    def test_melee_impact_ratio(self):
        for i in IDS:
            for role, c in self.clips[i].items():
                if role.startswith('Melee_'):
                    self.assertAlmostEqual(c['impact'] / c['duration'], 0.35, places=3, msg=f'{i} {role}')
                else:
                    self.assertIsNone(c['impact'], f'{i} {role}')
                self.assertGreater(c['duration'], 0.3)

    def test_unreal_lengths_match_clips_json(self):
        for i in IDS:
            for role, c in self.clips[i].items():
                a = self.imported[i]['anims'][role]
                self.assertAlmostEqual(a['length_s'], c['duration'], delta=0.02, msg=f'{i} {role}')
                self.assertTrue(a['skeleton'].endswith(f'SK_{i}_Skeleton'), f'{i} {role}')

    def test_melee_strikes_forward_in_unreal(self):
        for i in IDS:
            for role in self.clips[i]:
                if role.startswith('Melee_'):
                    self.assertGreater(self.imported[i]['anims'][role]['impact_forward_reach_cm'], 100, f'{i} {role}')

    def test_feet_not_below_floor(self):
        for i in IDS:
            for role, r in self.report[i]['roles'].items():
                self.assertGreater(r['min_foot_z_cm'], -1.0, f'{i} {role}')


if __name__ == '__main__':
    unittest.main()
