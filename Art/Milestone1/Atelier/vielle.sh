#!/bin/bash
# vielle.sh OUT [args]   builds and runs vielle.cpp, then keeps the picture as Saved/Atelier/vielle_OUT.jpg
O=$1; shift; bash "$(dirname "$0")/build.sh" vielle "$@" || exit 1
. "$(dirname "$0")/../../env.sh"; cd "$R" && [ -f Saved/Atelier/vielle.ppm ] && python -c "
from PIL import Image
im=Image.open('Saved/Atelier/vielle.ppm'); im.save('Saved/Atelier/vielle_$O.jpg',quality=92); print(im.size)" && rm -f Saved/Atelier/vielle.ppm
