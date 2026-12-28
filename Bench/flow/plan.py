"""The layout sheet of the map: both floors, gates, ways out, loot, posts and the rounds of the machines, straight out of the tables the game reads.
  python3 Bench/flow/plan.py [OUT.jpg]        default Docs/plan.jpg
The walls are the collision (Bench/flow/clay.cpp looks straight down on it), everything else is Source/Dustwake/CeciliaMarks.inl."""
import math, pathlib, re, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parents[2]
flow = root / 'Saved/Flow'
PX = 8.8 / 100
INK, PAPER, WALL = (24, 25, 26), (226, 224, 216), (62, 66, 68)
RANK = {1: (150, 150, 146), 2: (96, 170, 120), 3: (78, 140, 214), 4: (232, 172, 56), 5: (214, 60, 44)}
NICE = {'NorthWay': 'North corridor', 'SouthWay': 'South corridor', 'NorthUp': 'North gallery', 'SouthUp': 'South gallery', 'MiddleUp': 'Bridge', 'Sorting': 'Sorting Hall', 'Stacks': 'The Stacks', 'Boiler': 'Boiler House',
        'CoalYard': 'Coal Yard', 'DayRoom': 'Day Room', 'QuietRoom': 'Quiet Room', 'Bay': 'Ambulance Bay', 'Porters': 'Porters\' Lodge', 'Dock': 'Loading Dock', 'LiftLobby': 'Lifts', 'NightOffice': 'Night Office', 'XRay': 'X-ray', 'Ward1': 'Ward 1', 'Ward2': 'Ward 2', 'Ward3': 'Ward 3'}
WAYS = ['Coal hoist', 'Ropeway', 'Paternoster', 'Goods lift', 'Lodge hatch', 'Stacks hatch']
GATES = ['Bay', 'Ramp', 'Ward 3', 'Chapel', 'Dock', 'Coal Yard']


def font(name, size, _c={}):
    if (name, size) not in _c:
        _c[name, size] = ImageFont.truetype(str(root / f'Content/Type/BarlowCondensed-{name}.ttf'), size)
    return _c[name, size]


def marks():
    text = (root / 'Source/Dustwake/CeciliaMarks.inl').read_text()
    out = {}
    for m in re.finditer(r'inline const FMark (\w+)\[\]=\{(.*?)\};', text, re.S):
        out[m[1]] = [tuple(map(float, q.split(','))) for q in re.findall(r'\{([-\d.,\s]+)\}', m[2])]
    m = re.search(r'inline const FRoom Rooms\[\]=\{(.*?)\};', text, re.S)
    out['Rooms'] = [(n, *map(float, v.split(',')[:6])) for n, v in re.findall(r'TEXT\("(\w+)"\),([-\d.,]+)', m[1])]
    return out


class Floor:
    def __init__(s, name, low, cut, x0, y0, x1, y1):
        s.low, s.cut, s.x0, s.y1 = low, cut, x0, y1
        s.y0 = y0
        subprocess.run([str(flow / 'clay'), str(root / 'Saved/Bench/cecilia.soup'), str(flow / name), str(low), str(cut), str(x0), str(y0), str(x1), str(y1), '8.8', '90'], check=True, capture_output=True)
        s.im = Image.open(flow / f'{name}.ppm').convert('RGB')

    def at(s, x, y):
        return (x - s.x0) * PX, (y - s.y0) * PX

    def has(s, z):
        return s.low - 20 <= z < s.cut


def label(d, x, y, text, f, fill=INK, back=None):
    w = d.textlength(text, font=f)
    if back:
        x = min(max(x, w / 2 + 8), d.im.size[0] - w / 2 - 8)
        d.rounded_rectangle((x - w / 2 - 6, y - f.size * .58, x + w / 2 + 6, y + f.size * .62), 3, fill=back)
        d.text((x, y), text, font=f, fill=fill, anchor='mm')
    else:
        d.text((x, y), text, font=f, fill=fill, anchor='mm', stroke_width=2, stroke_fill=(232, 231, 225))


def draw(F, M):
    d = ImageDraw.Draw(F.im, 'RGBA')
    big = 'Stacks', 'Sorting'
    for n, a, b, c, x, y, z in M['Rooms']:
        if not F.has(c + 30) and not (n in ('Chapel', 'Terrace') and F.has(560)):
            continue
        u, v = F.at((a + x) / 2, (b + y) / 2)
        w = (x - a) * PX
        text = NICE.get(n, n)
        if re.match(r'Cell\d+$', n):
            text = n[4:]
        f = font('Medium', 26 if n in big else 17 if w > 60 else 14)
        if n in ('RingN', 'RingS', 'PassN', 'PassS', 'LinkN', 'LinkS', 'StairNW', 'StairNE', 'StairSE'):
            continue
        label(d, u, v + (-18 if n in ('Ward3', 'Bay', 'Chapel', 'CoalYard') else 0), text, f)
    for x, y, z, yaw, rank, kind in M['Caches']:
        if F.has(z):
            u, v = F.at(x, y)
            r = 3.2 + rank * .5
            d.rectangle((u - r, v - r, u + r, v + r), fill=RANK[int(rank)] + (255,), outline=INK + (255,))
    for x, y, z, yaw, grade, _ in M['Guards']:
        if F.has(z):
            u, v = F.at(x, y)
            r = 6 + 2.6 * grade
            d.polygon(((u, v - r), (u + r, v), (u, v + r), (u - r, v)), fill=(170, 40, 34, 235), outline=INK + (255,))
    for p, q in zip(M['Rounds'][::2], M['Rounds'][1::2]):
        if F.has(p[2]):
            a, b = F.at(*p[:2]), F.at(*q[:2])
            n = max(1, int(math.dist(a, b) / 9))
            for i in range(0, n, 2):
                e = [a[k] + (b[k] - a[k]) * i / n for k in (0, 1)] + [a[k] + (b[k] - a[k]) * min(1, (i + 1) / n) for k in (0, 1)]
                d.line(e, fill=(196, 92, 24, 255), width=2)
            for u, v in (a, b):
                d.ellipse((u - 5, v - 5, u + 5, v + 5), outline=(196, 92, 24, 255), width=2)
    for x, y, z, yaw, _, _ in M['Perches']:
        if F.has(z):
            u, v = F.at(x, y)
            a = math.radians(yaw)
            t = lambda k, l: (u + math.cos(a + k) * l, v + math.sin(a + k) * l)
            d.polygon((t(0, 0), t(-.17, 120), t(.17, 120)), fill=(255, 200, 60, 70))
            d.ellipse((u - 8, v - 8, u + 8, v + 8), fill=(250, 190, 40, 255), outline=INK + (255,), width=2)
    for x, y, z, yaw, _, _ in M['Tales']:
        if F.has(z):
            u, v = F.at(x, y)
            d.rectangle((u - 7, v - 5, u + 7, v + 5), fill=(250, 248, 240, 255), outline=INK + (255,), width=1)
            d.line((u - 7, v - 5, u, v + 1, u + 7, v - 5), fill=INK + (255,), width=1)
    if F.has(480):
        u, v = F.at(-3990, -3240)
        d.ellipse((u - 13, v - 13, u + 13, v + 13), outline=(150, 20, 20, 255), width=4)
        label(d, u + 4, v + 26, 'the Vielle sleeps here', font('SemiBold', 16), (140, 16, 16))
    for i, (x, y, z, *_) in enumerate(M['Ways'] + M['Hatches']):
        if F.has(z):
            u, v = F.at(x, y)
            r = 22 if i < 4 else 11
            d.ellipse((u - r, v - r, u + r, v + r), outline=(12, 120, 92, 255), width=4)
            label(d, u, v + r + 14, WAYS[i] + (' (7:00 or 13:00)' if i < 4 else ' (key)'), font('SemiBold', 18), (240, 250, 244), (12, 96, 74))
    for g in range(6):
        s = [m for m in M['Starts'] if int(m[4]) == g]
        x, y, z = (sum(m[k] for m in s) / len(s) for k in range(3))
        if F.has(z):
            u, v = F.at(x, y)
            d.polygon(((u, v - 15), (u + 14, v + 10), (u - 14, v + 10)), fill=(24, 25, 26, 255))
            d.text((u, v + 2), str(g + 1), font=font('Bold' if (root / 'Content/Type/BarlowCondensed-Bold.ttf').exists() else 'SemiBold', 18), fill=(255, 255, 255), anchor='mm')
            label(d, u, v + 24, 'Gate ' + GATES[g], font('SemiBold', 17), (255, 255, 255), INK)
    return F.im


def main():
    M = marks()
    down = draw(Floor('plan0', -60, 215, -10700, -4950, 10800, 4460), M)
    up = draw(Floor('plan1', 440, 790, -10700, -4000, -300, 5750), M)
    W, pad = down.width, 34
    sheet = Image.new('RGB', (W + 2 * pad, 86 + down.height + 60 + up.height + pad), PAPER)
    d = ImageDraw.Draw(sheet, 'RGBA')
    d.text((pad, 20), 'SAINT CECILIA', font=font('SemiBold', 46), fill=INK)
    d.text((pad + 280, 38), f'{len(M["Rooms"])} rooms, 215 by 98 metres. North is up. Drawn by Bench/flow/plan.py from the tables of the game', font=font('Medium', 22), fill=(80, 82, 82))
    sheet.paste(down, (pad, 86))
    y = 86 + down.height + 14
    d.text((pad, y), 'UPPER FLOOR', font=font('SemiBold', 30), fill=INK)
    sheet.paste(up, (pad, y + 46))
    x = pad + up.width + 60
    y += 46
    d.text((x, y), 'WHAT THE SIGNS MEAN', font=font('SemiBold', 30), fill=INK)
    y += 60
    row = lambda text: d.text((x + 64, y), text, font=font('Medium', 24), fill=INK, anchor='lm')
    d.polygon(((x + 24, y - 16), (x + 40, y + 11), (x + 8, y + 11)), fill=INK)
    row('Six gates, one crew at each. No gate sees another')
    y += 46
    d.ellipse((x + 6, y - 18, x + 42, y + 18), outline=(12, 120, 92), width=4)
    row('Four loud ways out: 1 and 3 wake together, 2 and 4 wake together. Which pair is first is luck')
    y += 46
    d.ellipse((x + 14, y - 10, x + 34, y + 10), outline=(12, 120, 92), width=4)
    row('Two quiet hatches, open all the time for whoever has a porter\'s key')
    y += 46
    for i, n in enumerate(('little', 'something', 'good', 'very good', 'the best')):
        q = x + 64 + i * 170
        r = 3.2 + (i + 1) * 1.4
        d.rectangle((q - 24 - r, y - r, q - 24 + r, y + r), fill=RANK[i + 1], outline=INK)
        d.text((q, y), n, font=font('Medium', 24), fill=INK, anchor='lm')
    y += 40
    counts = [sum(1 for c in M['Caches'] if int(c[4]) == k) for k in range(1, 6)]
    row(f'{len(M["Caches"])} places to search: ' + ', '.join(map(str, counts)) + ' of each rank')
    y += 46
    d.polygon(((x + 24, y - 9), (x + 33, y), (x + 24, y + 9), (x + 15, y)), fill=(170, 40, 34), outline=INK)
    row(f'{len(M["Guards"])} posts of the Choir. The bigger the sign, the bigger the machine')
    y += 46
    d.ellipse((x + 16, y - 8, x + 32, y + 8), fill=(250, 190, 40), outline=INK, width=2)
    row('Where a DIAPASON can stand, and which way it looks. Two of the four are taken in each raid')
    y += 46
    for i in range(0, 5, 2):
        d.line((x + 4 + i * 9, y, x + 13 + i * 9, y), fill=(196, 92, 24), width=3)
    row('Rounds of the KETTLE, from minute 5 on')
    y += 46
    d.rectangle((x + 15, y - 7, x + 33, y + 7), fill=(250, 248, 240), outline=INK)
    d.line((x + 15, y - 7, x + 24, y + 2, x + 33, y - 7), fill=INK, width=1)
    row('Letters and other places of the story')
    y += 70
    m = 20 * 100 * PX
    d.line((x + 4, y, x + 4 + m, y), fill=INK, width=5)
    d.text((x + 16 + m, y), '20 metres', font=font('Medium', 24), fill=INK, anchor='lm')
    out = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'Docs/plan.jpg'
    sheet.save(out, quality=86)
    print(out, sheet.size, out.stat().st_size >> 10, 'kB')


if __name__ == '__main__':
    main()
