import importlib.util
import math
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location('audio', Path(__file__).resolve().parents[1] / 'Scripts/generate_assets.py')
audio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(audio)


class StepAudioTest(unittest.TestCase):
    def test_impact_has_audible_ground_rumble_without_sharp_click(self):
        samples = audio.synthesize('Step', 1.6, 821)
        rms = lambda values: math.sqrt(sum(x*x for x in values) / len(values))
        rate = audio.SAMPLE_RATE
        onset = samples[:int(.2 * rate)]
        tail = samples[int(.3 * rate):int(.7 * rate)]
        self.assertGreater(rms(tail) / rms(onset), .15, 'Ground rumble dies too quickly')
        differences = [b-a for a, b in zip(onset, onset[1:])]
        self.assertLess(rms(differences) / rms(onset), .06, 'Sharp broadband click dominates onset')
        self.assertLessEqual(max(abs(x) for x in samples), 30000)
        self.assertLess(abs(samples[-1]), 10)


if __name__ == '__main__':
    unittest.main()
