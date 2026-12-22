# s_sheet.py OUT WIDTH COLUMNS PICTURE...   lays pictures from Saved/Kit/look side by side, each with its name. Names may hold * as a wildcard.
import sys, glob, os, ctypes
from PIL import Image, ImageDraw, ImageFont
ctypes.windll.kernel32.SetPriorityClass(-1, 0x4000)
look = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'Saved', 'Kit', 'look', '')
out, width, cols = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
files = [f for n in sys.argv[4:] for f in sorted(glob.glob(look + n + '.jpg'))]
gap, w = 6, (width - 6 * (cols + 1)) // cols
font = ImageFont.truetype('C:/Windows/Fonts/bahnschrift.ttf', max(13, w // 42))
rows, y = [], gap
for i in range(0, len(files), cols):
    row = [Image.open(f).convert('RGB') for f in files[i:i + cols]]
    row = [p.resize((w, round(p.height * w / p.width)), Image.LANCZOS) for p in row]
    rows.append((y, row, files[i:i + cols])); y += max(p.height for p in row) + gap
sheet = Image.new('RGB', (width, y), (16, 16, 17)); d = ImageDraw.Draw(sheet)
for y, row, names in rows:
    for i, (p, n) in enumerate(zip(row, names)):
        x = gap + i * (w + gap); sheet.paste(p, (x, y)); t = os.path.basename(n)[:-4]; b = d.textbbox((x + 8, y + 6), t, font)
        d.rectangle((b[0] - 5, b[1] - 3, b[2] + 5, b[3] + 3), (16, 16, 17)); d.text((x + 8, y + 6), t, (222, 214, 196), font)
sheet.save(look + out + '.jpg', quality=90); print(out, sheet.size, len(files), 'pictures')
