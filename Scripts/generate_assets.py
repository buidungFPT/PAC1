"""Original, deterministic mech audio synthesis; no third-party recordings.

Run with Python 3. Unreal's create_content.py invokes main before importing.
"""
import hashlib
import json
import math
from pathlib import Path
import random
import struct
import wave

SAMPLE_RATE = 44100
OUTPUT = Path(__file__).resolve().parent / 'Generated'
TAU = math.tau


def synthesize(name, duration, seed):
    rng = random.Random(seed)
    samples = []
    low_noise = 0.0
    for index in range(round(duration * SAMPLE_RATE)):
        time = index / SAMPLE_RATE
        noise = rng.uniform(-1.0, 1.0)
        low_noise += 0.045 * (noise - low_noise)
        if name == 'Step':
            # Massive ground impact: descending bass, chassis resonance and a
            # sustained filtered rubble tail. No white-noise transient/click.
            body = math.sin(TAU * (38 * time + 34 * .065 * (1 - math.exp(-time / .065))))
            weight = math.sin(TAU * 57 * time) + .45 * math.sin(TAU * 91 * time)
            chassis = math.sin(TAU * 128 * time) + .3 * math.sin(TAU * 173 * time)
            value = .95 * body * math.exp(-time * 4.2)
            value += .38 * weight * math.exp(-time * 3.4)
            value += .16 * chassis * math.exp(-time * 6.0)
            value += 1.1 * low_noise * math.exp(-time * 3.5)
            value *= 1 - math.exp(-time / .012)
        elif name == 'Servo':
            # Integer cycles and modulation per second ensure a seamless loop.
            value = (.42 * math.sin(TAU * 95 * time) + .18 * math.sin(TAU * 190 * time)
                     + .11 * math.sin(TAU * 380 * time) + .05 * math.sin(TAU * 760 * time))
            value *= .85 + .15 * math.cos(TAU * 3 * time)
        elif name == 'Shot':
            thump = math.sin(TAU * (73 * time + 100 * .014 * (1 - math.exp(-time / .014))))
            value = .65 * noise * math.exp(-time * 32) + .72 * thump * math.exp(-time * 23)
            value += .18 * math.sin(TAU * 1180 * time) * math.exp(-time * 75)
        elif name == 'Impact':
            value = .6 * noise * math.exp(-time * 68)
            for frequency, gain in ((347, .35), (619, .24), (1031, .12)):
                value += gain * math.sin(TAU * frequency * time) * math.exp(-time * 19)
        elif name == 'Explosion':
            body = math.sin(TAU * (31 * time + 45 * .035 * (1 - math.exp(-time / .035))))
            value = .7 * body * math.exp(-time * 4.8) + 2.8 * low_noise * math.exp(-time * 3.8)
            value += .6 * noise * math.exp(-time * 17)
        else:
            raise ValueError(name)
        if name != 'Servo':
            value *= min(1.0, time / .002) * min(1.0, (duration - time) / .035)
        samples.append(value)
    peak = max(abs(value) for value in samples)
    gain = (.55 if name == 'Servo' else .88) / peak
    return [round(value * gain * 32767) for value in samples]


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    manifest = {'sample_rate': SAMPLE_RATE, 'channels': 1, 'bits_per_sample': 16,
                'provenance': 'Original procedural synthesis; no external recordings or samples.', 'sounds': {}}
    for name, duration, seed in (('Step', 1.6, 821), ('Servo', 1.0, 822), ('Shot', .24, 823),
                                 ('Impact', .34, 824), ('Explosion', 1.4, 825)):
        samples = synthesize(name, duration, seed)
        path = OUTPUT / (name + '.wav')
        with wave.open(str(path), 'wb') as output:
            output.setnchannels(1)
            output.setsampwidth(2)
            output.setframerate(SAMPLE_RATE)
            output.writeframes(struct.pack('<{}h'.format(len(samples)), *samples))
        manifest['sounds'][name] = {'duration_seconds': duration, 'seed': seed,
                                   'looping': name == 'Servo',
                                   'sha256': hashlib.sha256(path.read_bytes()).hexdigest()}
    (OUTPUT / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print('Generated 5 original WAV files in {}'.format(OUTPUT))


if __name__ == '__main__':
    main()
