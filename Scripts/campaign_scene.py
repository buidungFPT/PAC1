"""Deterministic scenic blockouts, at prototype mech scale (centimetres).

Original procedural interpretations, not production assets or shot-matched sets.
This module deliberately has no Unreal dependency so route invariants are testable.
"""
import math
import random

MAP_IDS = ('LisbonBridge', 'LagosStreets', 'BusanArchive', 'TromsoCoast',
           'ValparaisoBarrier', 'SingaporePort', 'SingaporeCity', 'TidegateTrench', 'Undervault')
MATERIALS = {
    'Creature': ((.04, .18, .21), .1, .65, .2),
    'Concrete': ((.15, .18, .21), 0, .9, 0),
    'Glass': ((.025, .10, .16), .65, .28, 0),
    'Road': ((.025, .03, .04), 0, .9, 0),
    'Water': ((.008, .055, .08), .5, .23, 0),
    'Steel': ((.09, .12, .14), .75, .5, 0),
    'Bridge': ((.48, .075, .025), .5, .6, 0),
    'Shell': ((.68, .70, .66), .05, .65, 0),
    'Rock': ((.045, .075, .08), 0, .95, 0),
    'Bone': ((.31, .38, .28), .1, .8, 0),
    'Cyan': ((.02, .65, .8), .1, .4, 3),
    'Pink': ((.8, .025, .24), .1, .4, 3),
    'Amber': ((1, .26, .025), .1, .4, 3),
    'Tide': ((.1, .55, .95), 0, .6, 5),
    'Alien': ((.6, .18, .025), .15, .6, 4),
    # Dedicated city materials keep creature and underwater assets unchanged.
    'CityTeal': ((.12, .48, .48), .05, .72, 0),
    'CitySand': ((.65, .51, .34), 0, .85, 0),
    'CityTerracotta': ((.55, .20, .12), 0, .85, 0),
    'CityIvory': ((.73, .72, .61), 0, .8, 0),
    'CityGlass': ((.10, .28, .39), .45, .3, 0),
    'CityWindowWarm': ((1, .58, .20), .1, .4, 1.5),
    'CityWindowCool': ((.20, .70, 1), .1, .4, 1.2),
}


def scene(name):
    if name not in MAP_IDS:
        raise ValueError('Unknown campaign map: ' + name)
    rng = random.Random(MAP_IDS.index(name) + 2013)
    parts = []
    facade_rng = random.Random(MAP_IDS.index(name) + 72013)

    def mesh(label, loc, size, material='Concrete', shape='Cube', rotation=(0, 0, 0), collision=True):
        parts.append(dict(label=label, location=loc, size=size, material=material,
                          shape=shape, rotation=rotation, collision=collision))

    underwater = name in ('TidegateTrench', 'Undervault')
    harbour = name in ('LisbonBridge', 'TromsoCoast', 'ValparaisoBarrier', 'SingaporePort')
    mesh('WalkableSeabed' if underwater else 'WalkableGround', (6000, 0, -100), (24000, 20000, 200), 'Rock' if underwater else 'Road')
    if harbour:
        mesh('HarbourWater', (6000, -5600, 15), (24000, 7000, 25), 'Water', collision=False)
        for i in range(12):
            mesh('QuayBollard_%02d' % i, (i * 1300 - 1500, -1900, 70), (90, 90, 140), 'Steel', 'Cylinder')
    if not underwater:
        # Towers leave a minimum 1800cm clear travel corridor.
        for i in range(34):
            x = -2600 + (i // 2) * 1050
            y = (1 if i % 2 else -1) * rng.uniform(3300, 7300)
            if harbour and y < 0:
                y = rng.uniform(3300, 7300)
            height = rng.uniform(850, 2500)
            if name in ('BusanArchive', 'LagosStreets'):
                height *= .55
            if name == 'TromsoCoast':
                height *= .35
            facade = facade_rng.choice(('CityTeal', 'CitySand', 'CityTerracotta', 'CityIvory', 'CityGlass'))
            mesh('DistrictTower_%02d' % i, (x, y, height / 2), (650, 800, height), facade)
            # All facade details are decorative: original tower/roof collision stays intact.
            for side in (-1, 1):
                face_y = y + side * 412
                for row in range(3):
                    for column in range(2):
                        window = facade_rng.choice(('CityGlass', 'CityWindowWarm', 'CityWindowCool'))
                        mesh('CityWindow_%02d_%d_%d_%d' % (i, side, row, column),
                             (x + column * 280 - 140, face_y, height * (.22 + row * .26)),
                             (185, 18, height * .15), window, collision=False)
                mesh('CityCornice_%02d_%d' % (i, side), (x, face_y, height - 30),
                     (690, 28, 60), 'CityIvory', collision=False)
                mesh('CityStorefront_%02d_%d' % (i, side), (x, face_y, 95),
                     (590, 26, 110), 'CityTeal' if i % 2 else 'CityTerracotta', collision=False)
                mesh('CityTrim_%02d_%d' % (i, side), (x - 305, face_y, height / 2),
                     (28, 28, height), 'CityIvory', collision=False)
            mesh('CityRoofSetback_%02d' % i, (x, y, height + 170),
                 (410, 480, 100), facade, collision=False)
            mesh('RoofPlant_%02d' % i, (x, y, height + 60), (300, 350, 120), 'Steel')
            if name.startswith('Singapore'):
                for j in range(3):
                    mesh('NeonFacade_%02d_%d' % (i, j), (x + j * 140 - 140, y - 410, height * .65), (45, 20, height * .5), ('Cyan', 'Pink', 'Amber')[j], collision=False)
    if name == 'LisbonBridge':
        for i, x in enumerate((1800, 8200)):
            for j, y in enumerate((-4300, -6700)):
                mesh('BridgeTower_%d_%d' % (i, j), (x, y, 2100), (220, 220, 4200), 'Bridge')
            mesh('TowerCrossbar_%d' % i, (x, -5500, 3200), (250, 2600, 180), 'Bridge')
        mesh('BridgeDeck', (5000, -5500, 1250), (14500, 2400, 220), 'Bridge')
        for i in range(28):
            x = -1700 + i * 500
            z = 1800 + 1800 * ((x - 5000) / 7000) ** 2
            for side in (-4300, -6700):
                mesh('Suspender_%d_%d' % (i, side), (x, side, (z + 1350) / 2), (35, 35, z - 1350), 'Steel')
    elif name == 'ValparaisoBarrier':
        mesh('SeaWall', (6500, 7600, 1200), (17000, 600, 2400))
        for i in range(7):
            mesh('PavilionShell_%d' % i, (2000 + i * 430, -5400, 600 + (i % 3) * 180), (700, 1800, 1400), 'Shell', 'Sphere', (0, i * 9, 20), False)
        mesh('PavilionPodium', (3300, -5400, 180), (4200, 2700, 360), 'Concrete')
    elif name in ('SingaporePort', 'SingaporeCity'):
        for i in range(6):
            x = 1000 + i * 1800
            y = -3600 if harbour else 8000
            mesh('CargoCraneMast_%d' % i, (x, y, 1400), (180, 180, 2800), 'Steel')
            mesh('CargoCraneBoom_%d' % i, (x + 500, y, 2700), (1800, 170, 170), 'Amber')
            mesh('CraneCable_%d' % i, (x + 1200, y, 2050), (30, 30, 1200), 'Steel')
        if name == 'SingaporeCity':
            for i in range(9):
                mesh('BoneSlumRib_%d' % i, (1000 + i * 500, 5900, 950), (160, 1400, 1900), 'Bone', 'Sphere', collision=False)
    elif name == 'TromsoCoast':
        for i in range(16):
            mesh('SnowCoast_%d' % i, (-2000 + i * 1100, 8300, 900), (2300, 2200, 2400), 'Shell', 'Sphere')
        mesh('FishingBoatHull', (1500, -4500, 180), (1800, 650, 350), 'Steel', 'Sphere')
        mesh('FishingBoatCabin', (1100, -4500, 480), (500, 500, 450), 'Shell')
        mesh('FishingBoatMast', (1800, -4500, 800), (50, 50, 1450), 'Steel')
    elif name in ('BusanArchive', 'LagosStreets'):
        for i in range(24):
            mesh('StreetRubble_%d' % i, (-1800 + i * 620, (-1 if i % 2 else 1) * 1800, 100), (300, 300, 200), 'Concrete', rotation=(0, i * 17, 0))
        for i in range(10):
            mesh('StreetSign_%d' % i, (i * 1200, 1600, 700), (180, 35, 600), 'Pink' if name == 'BusanArchive' else 'Amber', collision=False)
    if underwater:
        # Lightweight static silt points: no Niagara/volumetrics or collision.
        for i in range(72):
            mesh('SuspendedSilt_%d' % i, (rng.uniform(-2500, 14500), rng.uniform(-6500, 6500), rng.uniform(150, 2800)), (8, 8, 8), 'Cyan' if name == 'TidegateTrench' else 'Amber', 'Sphere', collision=False)
        for i in range(54):
            x = rng.uniform(-3500, 15500)
            y = rng.choice((-1, 1)) * rng.uniform(2400, 8500)
            mesh('SeabedRock_%d' % i, (x, y, 200), (rng.uniform(500, 1200), 1000, rng.uniform(500, 1500)), 'Rock', 'Sphere')
        for i in range(24):
            mesh('FissureGlow_%d' % i, (-1000 + i * 650, 1100 + 120 * math.sin(i), 8), (750, 90, 12), 'Alien' if name == 'Undervault' else 'Tide', collision=False)
        for i in range(20):
            angle = i * math.tau / 20
            mesh('GateRing_%d' % i, (7000, math.cos(angle) * 1400, 1550 + math.sin(angle) * 1400), (180, 420, 420), 'Alien' if name == 'Undervault' else 'Tide', 'Sphere', collision=False)
        if name == 'Undervault':
            for i in range(16):
                mesh('AlienRib_%d' % i, (i * 950 - 1000, 4000, 1600), (250, 1300, 3200), 'Bone', 'Sphere')
                mesh('Incubator_%d' % i, (i * 950 - 1000, -4200, 800), (700, 900, 1600), 'Alien', 'Sphere')
    markers = {'CP_Approach': (1200, 0, 300), 'CP_Gate': (7000, 0, 300), 'CP_Escape': (11000, 0, 300)}
    for label, pos in markers.items():
        mesh(label + '_Beacon', pos, (90, 90, 600), 'Cyan' if label != 'CP_Escape' else 'Amber', 'Cylinder', collision=False)
    night = name in ('SingaporeCity', 'SingaporePort', 'TromsoCoast')
    return dict(name=name, meshes=parts, underwater=underwater,
                key_intensity=2.0 if underwater else (3.0 if night else 10.0),
                fill_intensity=(.2 if night else .7) if underwater else (1.4 if night else 2.5),
                start=(-1000, 0, 320), markers=markers,
                fog_color=(.025, .12, .16) if name == 'TidegateTrench' else ((.2, .065, .015) if name == 'Undervault' else (.11, .15, .2)),
                fog_density=.018 if underwater else .0015)
