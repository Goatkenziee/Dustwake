#!/bin/bash
# view.sh NAME [args]   builds, runs, and puts the preview where it can be looked at
. "$(dirname "$0")/../../env.sh"; S="$R/Saved/Look"; mkdir -p "$S"; bash "$(dirname "$0")/build.sh" "$@" || exit 1
cd "$R" && python -c "
from PIL import Image
import sys
im=Image.open('Saved/Atelier/$1.ppm'); im.save(r'$(cygpath -m $S)/$1.jpg',quality=88); print(im.size)"
