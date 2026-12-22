"""Puts the words on the pictures: every NAME.ppm with a NAME.txt beside it becomes NAME.png."""
import glob, os, sys
from PIL import Image, ImageDraw, ImageFont
if os.name == 'nt':
    import ctypes; ctypes.windll.kernel32.SetPriorityClass(-1, 0x4000)
work, out = (sys.argv + ['Saved/Sound/work', 'Saved/Sound/sheets'][len(sys.argv) - 1:])[1:3]
def font(names, size):
    for n in names:
        try: return ImageFont.truetype(n, size)
        except OSError: pass
    return ImageFont.load_default(size)
bold = font(('C:/Windows/Fonts/segoeuib.ttf', 'DejaVuSans-Bold.ttf', 'LiberationSans-Bold.ttf'), 14); thin = font(('C:/Windows/Fonts/consola.ttf', 'DejaVuSansMono.ttf', 'LiberationMono-Regular.ttf'), 11)
for path in sorted(glob.glob(work + '/*.ppm')):
    words = path[:-4] + '.txt'
    if not os.path.exists(words): continue
    picture = Image.open(path).convert('RGB'); pen = ImageDraw.Draw(picture)
    for line in open(words, encoding='utf-8'):
        x, y, name, note, seconds, wide = line.rstrip('\n').split('\t'); x, y, wide = int(x), int(y), int(wide)
        pen.text((x, y - 3), name, font=bold, fill=(240, 232, 214)); pen.text((x + 1, y + 15), note, font=thin, fill=(158, 164, 170))
        pen.text((x + wide - 4, y + 1), f'{float(seconds):.2f} s', font=thin, fill=(158, 164, 170), anchor='ra')
    picture.save(f'{out}/{os.path.basename(path)[:-4]}.png', optimize=False, compress_level=4)
    os.remove(path); os.remove(words)
