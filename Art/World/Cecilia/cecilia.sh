#!/bin/bash
# cecilia.sh build | export | look VIEW.. | map | bake | light | beams      compiles when something changed, runs from the project root, pictures end up in Saved/World/look
cd "$(dirname "$0")"; . ../../env.sh; O=$R/Saved/World/bin; mkdir -p $O $R/Saved/World/look $R/Saved/World/shell $R/Saved/World/web $R/Saved/World/light; . $R/Saved/Atelier/env.sh
if [ ! -f $O/cecilia.exe ] || [ -n "$(find . ../Kit/mason.inl ../../Milestone1/Atelier/atelier.h \( -name '*.inl' -o -name '*.cpp' -o -name '*.h' \) -newer $O/cecilia.exe)" ]; then
  if [ $HOST = unix ]; then gxx $O/cecilia.exe cecilia.cpp || exit 1; else "$CL_EXE" //nologo //O2 //openmp //fp:fast //arch:AVX2 //std:c++17 //EHsc //utf-8 //bigobj //wd4244 //wd4267 //wd4305 cecilia.cpp "//Fo$(cygpath -w $O)\\cecilia.obj" "//Fe$(cygpath -w $O)\\cecilia.exe" 2>&1 | grep -E "error|fatal" | head -20 | cut -c1-300; [ ${PIPESTATUS[0]} -eq 0 ] || exit 1; fi
fi
cd $R && python - <<'PY'
import json
from pathlib import Path
f = Path('Saved/World/scan/pieces.json')
if f.exists():
    d = json.loads(f.read_text('utf-8'))
else:  # no photo scans on this machine: boxes of about the right size stand in for them, good enough to walk through the building
    d = {n: {'low': v[:3], 'high': v[3:], 'materials': []} for n, v in json.loads(Path('Art/World/Cecilia/scan_boxes.json').read_text('utf-8')).items()}
    f.parent.mkdir(parents=True, exist_ok=True)
Path('Saved/World/scan/pieces.txt').write_text('\n'.join(n + ' ' + ' '.join('glass' if m['see'] else Path(m['color']).stem if m['color'] else '-' for m in p['materials']) for n, p in d.items()), 'utf-8')
size = {n: p['low'] + p['high'] for n, p in d.items()}
for f in Path('Saved/Kit').glob('*.json'):
    k = json.loads(f.read_text('utf-8'))
    if 'size' in k and 'low' in k:
        size[f.stem] = k['low'] + [k['low'][i] + k['size'][i] for i in range(3)]
Path('Saved/World/sizes.txt').write_text('\n'.join(n + ' ' + ' '.join(map(str, v)) for n, v in size.items()), 'utf-8')
PY
"$O/cecilia.exe" "$@" || exit 1
python - <<'PY'
from pathlib import Path
from PIL import Image
for p in Path('Saved/World/look').glob('*.ppm'):
    Image.open(p).save(p.with_suffix('.jpg'), quality=90); p.unlink()
PY
