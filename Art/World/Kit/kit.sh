#!/bin/bash
# kit.sh NAME [args]   compiles NAME.cpp from this folder, runs it from the project root and turns its pictures into jpg
cd "$(dirname "$0")"; . ../../env.sh; O=$R/Saved/Kit/bin; mkdir -p $O $R/Saved/Kit/look; N=$1; shift
[ -f $R/Saved/Atelier/env.sh ] || { echo "run Art/Milestone1/Atelier/build.sh once first"; exit 1; }
. $R/Saved/Atelier/env.sh
if [ ! -f $O/$N.exe ] || [ $N.cpp -nt $O/$N.exe ] || [ ../../Milestone1/Atelier/atelier.h -nt $O/$N.exe ] || [ -n "$(find . -name '*.inl' -newer $O/$N.exe)" ]; then
  if [ $HOST = unix ]; then gxx $O/$N.exe $N.cpp || exit 1; else "$CL_EXE" //nologo //O2 //openmp //fp:fast //arch:AVX2 //std:c++17 //EHsc //utf-8 //wd4244 //wd4267 //wd4305 "$N.cpp" "//Fo$(cygpath -w $O)\\$N.obj" "//Fe$(cygpath -w $O)\\$N.exe" 2>&1 | grep -E "error|fatal" | head -20 | cut -c1-260; [ ${PIPESTATUS[0]} -eq 0 ] || exit 1; fi
fi
cd $R && "$O/$N.exe" "$@" || exit 1
python - <<'PY'
from pathlib import Path
from PIL import Image
for p in Path('Saved/Kit/look').glob('*.ppm'):
    Image.open(p).save(p.with_suffix('.jpg'), quality=90); p.unlink()
PY
