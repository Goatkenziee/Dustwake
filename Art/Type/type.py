"""Writes Source/Dustwake/PressWidths.inl: how wide every letter of the game's typefaces is, so that screens can be laid out without asking the engine.
    python3 Art/Type/type.py
Barlow Condensed is the voice of the signs, Courier Prime the voice of whoever typed something. Both come under the SIL Open Font License."""
import os, sys
from PIL import ImageFont
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
FACES = ['BarlowCondensed-Regular', 'BarlowCondensed-Medium', 'BarlowCondensed-SemiBold', 'BarlowCondensed-Bold', 'CourierPrime-Regular', 'CourierPrime-Bold']
out = ['// Written by Art/Type/type.py out of Content/Type. Do not edit.', '// Per face: file, name in the family, top of the line to the foot of the letters, height of a capital, then the widths of the characters 32 to 126. Thousandths of the size.',
       'struct FCut{const TCHAR* File;const TCHAR* Name;int16 Foot,Cap;int16 Wide[95];};', 'static const FCut Cuts[]={']
for f in FACES:
    F = ImageFont.truetype(os.path.join(ROOT, 'Content', 'Type', f + '.ttf'), 1000)
    up, down = F.getmetrics()
    box = F.getbbox('H', anchor='ls')
    wide = [round(F.getlength(chr(c))) for c in range(32, 127)]
    out.append('    {TEXT("%s.ttf"),TEXT("%s"),%d,%d,{%s}},' % (f, f.split('-')[1] if f.startswith('B') else 'Typed' + f.split('-')[1], up, -box[1], ','.join(map(str, wide))))
    print(f, 'foot', up, 'below', down, 'capital', -box[1])
out[-1] = out[-1][:-1] + '};'
open(os.path.join(ROOT, 'Source', 'Dustwake', 'PressWidths.inl'), 'w', newline='\n').write('\n'.join(out) + '\n')
