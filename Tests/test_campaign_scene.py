"""Scene layout invariants; no Unreal installation required."""
import hashlib
import json
import sys
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Scripts'))
from campaign_scene import MAP_IDS, MATERIALS, scene


class CampaignSceneTests(unittest.TestCase):
    def test_all_maps_distinct_with_mission_route(self):
        fingerprints = set()
        for name in MAP_IDS:
            data = scene(name)
            self.assertEqual(set(data['markers']), {'CP_Approach', 'CP_Gate', 'CP_Escape'})
            self.assertEqual(data['start'], (-1000, 0, 320))
            labels = [item['label'] for item in data['meshes']]
            self.assertEqual(len(labels), len(set(labels)))
            self.assertGreater(len(labels), 30)
            fingerprints.add(tuple((p['label'], p['location'], p['material']) for p in data['meshes']))
            for item in data['meshes']:
                if item['collision'] and item['location'][2] + item['size'][2] / 2 > 50:
                    # Corridor remains clear along the whole objective route.
                    x, y, _ = item['location']
                    sx, sy, _ = item['size']
                    if x + sx / 2 >= -1500 and x - sx / 2 <= 12000:
                        self.assertGreaterEqual(abs(y) - sy / 2, 900, item['label'])
        self.assertEqual(len(fingerprints), len(MAP_IDS))

    def test_underwater_landmarks(self):
        tidegate = scene('TidegateTrench')
        undervault = scene('Undervault')
        self.assertTrue(tidegate['underwater'])
        self.assertTrue(undervault['underwater'])
        self.assertTrue(any('Fissure' in p['label'] for p in tidegate['meshes']))
        self.assertTrue(any('Rib' in p['label'] for p in undervault['meshes']))
        self.assertNotEqual(tidegate['fog_color'], undervault['fog_color'])

    def test_navigation_and_lighting(self):
        self.assertIn('Creature', MATERIALS)
        self.assertLess(scene('SingaporeCity')['key_intensity'], scene('LagosStreets')['key_intensity'])
        for name in MAP_IDS:
            data = scene(name)
            for label, pos in data['markers'].items():
                beacon = next(p for p in data['meshes'] if p['label'] == label + '_Beacon')
                self.assertEqual(beacon['location'], pos)
                self.assertFalse(beacon['collision'])
            if data['underwater']:
                particles = [p for p in data['meshes'] if p['label'].startswith('SuspendedSilt_')]
                self.assertGreater(len(particles), 30)
                self.assertTrue(all(not p['collision'] for p in particles))

    def test_original_collision_and_underwater_scenes_preserved(self):
        # Baseline before the color refresh: materials may change, blockers may not.
        # Hashes for LisbonBridge, ValparaisoBarrier and the two underwater maps were re-baselined
        # for the IP rename (landmark labels and the Tide material name only; geometry is unchanged).
        collision_hashes = (
            '1de877a2303878e28670019b52a7edcc3808ed3e32fe62cd8d51a7b154bc0822',
            '607cba1aed0cc7e8457ee8e58f85093e7426cd4eb5edaa193f2afa61aeae9294',
            '8f2e17d0991602036f148c01ba200831799df50884a39bf1b4311b49059ea9c8',
            '750708c09a9716b457c6f4495e8b3bf6c99986145816eee5ee7c26c8664ee486',
            'ec7b732d89a103ef7fbfe49beb2c468296f082c80f077e14c9d7a5f13640c166',
            '8cdfbb9b3c37598ed0169c8716b479a4989d74e639eb162e79b0e647adf98140',
            '32c08ad14951d5a0c4bd0f439b9ec5a447b0b24d2e213034e335bcc484f54d36',
            '840700df3cc0225f2b4759e3dbee8e844fcd48d77d7c08ffc82befa090771220',
            '04fbdc3a086214e2b4790a7caa95969ee1648bfeff98b6ceea655b9d1b85134a')
        def digest(value):
            return hashlib.sha256(json.dumps(value, sort_keys=True).encode()).hexdigest()
        for name, expected in zip(MAP_IDS, collision_hashes):
            data = scene(name)
            blockers = [{k: v for k, v in part.items() if k != 'material'}
                        for part in data['meshes'] if part['collision']]
            self.assertEqual(digest(blockers), expected, name)
            self.assertEqual(data, scene(name), name)
        for name, expected in (
                ('TidegateTrench', 'dc562154dba3de680f4ad04e364a0bcbe2e07d66095c3404c88fa2ae995b8074'),
                ('Undervault', '1187e4a7def21498647e8a047f3d9a10c6f4cad3f9620940aa89a6de308fabb4')):
            self.assertEqual(digest(scene(name)), expected, name)

    def test_city_facades_are_colorful_and_decorations_nonblocking(self):
        for name in MAP_IDS[:-2]:
            parts = scene(name)['meshes']
            facades = {p['material'] for p in parts if p['label'].startswith('DistrictTower_')}
            self.assertGreaterEqual(len(facades), 4, name)
            details = [p for p in parts if p['label'].startswith('City')]
            self.assertTrue(details, name)
            self.assertTrue(all(not p['collision'] for p in details), name)
            windows = [p for p in details if p['label'].startswith('CityWindow_')]
            self.assertTrue(any(MATERIALS[p['material']][3] > 0 for p in windows), name)

    def test_unknown_map_rejected(self):
        with self.assertRaises(ValueError):
            scene('Unknown')


if __name__ == '__main__':
    unittest.main()
