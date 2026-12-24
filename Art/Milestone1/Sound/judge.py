#!/usr/bin/env python3
"""Asks a trained recogniser what it hears: YAMNet, taught on two million clips to name 521 kinds of sound. Whoever builds sounds without ears needs one that
has never seen the names of the files. A gun has to be called gunfire, not a drum.

  judge.py GROUP ...       the finished takes of these groups (Saved/Sound/wav), every one alone
  judge.py FILE.wav ...    any other sound; its loudest second counts
  judge.py --each FILE ... every hard moment in it, at least 1.2 s apart (single shots on the bench: earful_gun_*)

Needs `pip install ai-edge-litert numpy` and the model (Apache-2.0, Google), which it fetches once into Saved/Sound/work.
"""
import glob
import subprocess
import sys
import urllib.request
import zipfile
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[3]
MODEL = ROOT / 'Saved/Sound/work/yamnet.tflite'
PAGE = 'https://storage.googleapis.com/mediapipe-models/audio_classifier/yamnet/float32/1/yamnet.tflite'
GUN = ('Gunshot, gunfire', 'Machine gun', 'Explosion', 'Artillery fire', 'Fusillade')


class Ear:
    def __init__(self):
        from ai_edge_litert.interpreter import Interpreter
        if not MODEL.exists():
            MODEL.parent.mkdir(parents=True, exist_ok=True)
            urllib.request.urlretrieve(PAGE, MODEL)
        self.names = zipfile.ZipFile(MODEL).read('yamnet_label_list.txt').decode().splitlines()
        self.net = Interpreter(str(MODEL), num_threads=1)
        self.net.allocate_tensors()
        self.into, self.out = self.net.get_input_details()[0], self.net.get_output_details()[0]
        self.long = int(np.prod(self.into['shape']))

    def hear(self, x, db=-6.):
        """x: mono, 16 kHz. The second that begins with its first hard moment, played with its peak at db."""
        top = np.abs(x).max() + 1e-9
        a = max(0, int(np.argmax(np.abs(x) > .25 * top)) - 1200)
        w = x[a:a + self.long]
        w = np.pad(w, (0, self.long - len(w))) / top * 10 ** (db / 20)
        self.net.set_tensor(self.into['index'], w.reshape(self.into['shape']).astype(np.float32))
        self.net.invoke()
        return self.net.get_tensor(self.out['index']).reshape(-1)[:521]


def moments(x, gap=1.2, rate=16000):
    """Where something hits: the highest peaks that keep their distance, at least a fifth as high as the highest."""
    y, at = np.abs(x).copy(), []
    top = y.max() + 1e-9
    while len(at) < 40:
        k = int(np.argmax(y))
        if y[k] < .2 * top:
            break
        at.append(k)
        y[max(0, k - int(gap * rate)):k + int(gap * rate)] = 0
    return sorted(at)


def sound(f, a=0., b=None):
    r = subprocess.run(['ffmpeg', '-nostdin', '-v', 'error', '-ss', str(a), *(['-to', str(b)] if b else []), '-i', str(f), '-ac', '1', '-ar', '16000', '-f', 'f32le', '-'], capture_output=True)
    return np.frombuffer(r.stdout, np.float32)


def main(what):
    e, rows = Ear(), []
    each = '--each' in what
    for w in [w for w in what if w != '--each']:
        files = [w] if w.endswith('.wav') else sorted(glob.glob(str(ROOT / f'Saved/Sound/wav/{w}_*.wav')))
        if each:
            x = [sound(f) for f in files]
            s = np.array([e.hear(y[max(0, k - 1600):k + 17600]) for y in x for k in moments(y)])
        else:
            s = np.array([e.hear(sound(f)) for f in files])
        if not len(s):
            continue
        g, m = [e.names.index(k) for k in GUN], s.mean(0)
        top = [i for i in np.argsort(-m) if i not in g][:3]
        rows.append((w.split('/')[-1], s[:, g[0]].min(), m[g[0]]))
        print(f"{w.split('/')[-1][:26]:26s} gunfire {m[g[0]]:.2f} (worst {s[:, g[0]].min():.2f})  machine gun {m[g[1]]:.2f}  explosion {m[g[2]]:.2f} | else: " + ', '.join(f'{e.names[i]} {m[i]:.2f}' for i in top))
    return rows


if __name__ == '__main__':
    main(sys.argv[1:])
