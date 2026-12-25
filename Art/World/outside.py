"""What lies outside the hospital: a photograph of a winter graveyard (Poly Haven, snowy_cemetery, CC0), turned until its sun stands where the sun of the
level stands, greyed and hazed until it belongs to this winter.

  python Art/World/supply.py mirror      fetches the photograph into Supply/sky
  python Art/World/outside.py            writes Saved/World/picture/Outside.png (for Unreal) and Saved/World/web/outside.png (for the browser preview)

Both hold the same: 2048 x 1024, left edge = looking along +x, to the right = turning right, top = straight up. A step of the picture is
log2(1 + 50 v) / log2(1501), the code of the light maps, with v in the unit of the level's light.
"""
import json
import sys
from pathlib import Path

import numpy as np
from PIL import Image

BASE = Path(__file__).resolve().parents[2]
GREY = np.array([.2126, .7152, .0722], np.float32)


def hdr(path):  # Radiance RGBE, run-length coded
    f = open(path, 'rb')
    while f.readline().strip() != b'':
        pass
    a = f.readline().split()
    h, w = int(a[1]), int(a[3])
    o = np.zeros((h, w, 4), np.uint8)
    d = np.frombuffer(f.read(), np.uint8)
    q = 0
    for y in range(h):
        if d[q] == 2 and d[q + 1] == 2:
            q += 4
            for c in range(4):
                x = 0
                while x < w:
                    n = int(d[q])
                    q += 1
                    if n > 128:
                        n -= 128
                        o[y, x:x + n, c] = d[q]
                        q += 1
                    else:
                        o[y, x:x + n, c] = d[q:q + n]
                        q += n
                    x += n
        else:
            o[y] = d[q:q + 4 * w].reshape(w, 4)
            q += 4 * w
    return o[..., :3].astype(np.float32) * np.ldexp(np.float32(1), o[..., 3].astype(int) - 136)[..., None]


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def outside():
    a = hdr(BASE / 'Supply' / 'sky' / 'snowy_cemetery.hdr')
    h, w, _ = a.shape
    l = a @ GREY
    y, x = np.unravel_index(np.argmax(l), l.shape)
    sun_u, sun_e = (x + .5) / w, 90 - 180 * (y + .5) / h
    s = np.array(json.loads((BASE / 'Saved' / 'World' / 'cecilia.json').read_text())['sun'], float)
    s /= np.linalg.norm(s)
    yaw, high = np.degrees(np.arctan2(s[1], s[0])), np.degrees(np.arcsin(s[2]))
    W, H = 2048, 1024
    U, E = np.meshgrid((np.arange(W) + .5) / W * 360, 90 - (np.arange(H) + .5) / H * 180)
    e = np.where(E < 0, E, np.where(E < high, E * sun_e / high, sun_e + (E - high) * (90 - sun_e) / (90 - high)))  # the photo's sun is a little lower than ours: everything above the horizon stretched
    fx, fy = ((sun_u + (U - yaw) / 360) % 1) * w - .5, (90 - e) / 180 * h - .5
    i, j = np.floor(fx).astype(int), np.floor(fy).astype(int)
    u, v = (fx - i)[..., None].astype(np.float32), (fy - j)[..., None].astype(np.float32)
    g = lambda J, I: a[np.clip(J, 0, h - 1), I % w]
    c = (g(j, i) * (1 - u) + g(j, i + 1) * u) * (1 - v) + (g(j + 1, i) * (1 - u) + g(j + 1, i + 1) * u) * v
    # snow in the sun comes to about 3, the shade is lifted a little, colour is halved
    l = np.maximum(c @ GREY, 1e-4)
    snow = np.percentile(l[E < -12], 90)
    to = 3.0 * (l / snow) ** .86
    to = np.where(to > 4.5, 4.5 + 2.2 * np.tanh((to - 4.5) / 6), to)  # the disc itself is drawn by the sky, not by the photograph
    # three houses are too young for this place: they lose their colour and become grey shapes behind the trees
    turn = (U + 180) % 360 - 180
    away = lambda at, half, soft: 1 - smooth(half, half + soft, np.abs((turn - at + 180) % 360 - 180))
    house = np.maximum(np.maximum(away(-48, 12, 14), away(-141.5, 6, 12)) * smooth(-1, 7, E) * smooth(44, 28, E), away(175.5, 15, 12) * smooth(-1, 4, E) * smooth(26, 12, E))
    c = (l[..., None] + (np.clip(c, 0, l[..., None] * 3) - l[..., None]) * (.46 * (1 - house))[..., None]) * (to / l)[..., None]
    c *= np.array([1.02, 1, .965], np.float32)
    air = .21 * smooth(-3, 10, E) + .16 * smooth(24, 70, E) + .06 * smooth(-16, -2, E) * smooth(10, -3, E)
    c = c * (1 - air[..., None]) + np.array([1.50, 1.55, 1.60], np.float32) * air[..., None]
    code = np.log2(1 + 50 * np.maximum(c, 0)) / np.log2(1501)
    noise = np.random.default_rng(7).random(code.shape) - .5
    return c, np.clip(code * 255 + .5 + noise * .8, 0, 255).astype(np.uint8)


if __name__ == '__main__':
    c, p = outside()
    for f in ('picture/Outside.png', 'web/outside.png'):
        q = BASE / 'Saved' / 'World' / f
        q.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(p).save(q)
    l = c @ GREY
    print('outside: sky %.2f, ground %.2f, darkest hundredth %.3f, brightest %.2f' % (np.median(l[:400]), np.median(l[600:]), np.percentile(l, 1), l.max()))
