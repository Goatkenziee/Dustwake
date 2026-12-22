#!/bin/bash
# build.sh [args]                compiles what changed into Saved/Sound/work and runs the foundry from the project root
# PROGRAM=name build.sh [args]   the same for tool_name.cpp
cd "$(dirname "$0")"; . ../../env.sh; A="$R/Saved/Atelier"; O="$R/Saved/Sound/work"; mkdir -p "$O" "$A" "$R/Saved/Sound/wav" "$R/Saved/Sound/sheets"
[ $HOST = unix ] && : > "$A/env.sh"
if [ ! -f "$A/env.sh" ]; then
  VC='C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'; printf '@call "%s" >nul\r\n@echo I=%%INCLUDE%%\r\n@echo L=%%LIB%%\r\n@where cl\r\n' "$VC" > "$A/env.bat"
  cmd //c "$(cygpath -w "$A/env.bat")" | tr -d '\r' > "$A/env.txt"; { echo "export INCLUDE='$(sed -n 's/^I=//p' "$A/env.txt")'"; echo "export LIB='$(sed -n 's/^L=//p' "$A/env.txt")'"; echo "CL_EXE='$(grep -i 'Hostx64.*cl.exe' "$A/env.txt" | head -1)'"; } > "$A/env.sh"
fi
. "$A/env.sh"
P=${PROGRAM:-foundry}; if [ $P = foundry ]; then S=$(ls *.cpp | grep -v '^tool_'); else S="tool_$P.cpp"; fi; Fresh=0; Objects=()
for F in $S; do B="$O/${F%.cpp}.obj"; Objects+=("$(cygpath -w "$B")")
  if [ ! -f "$B" ] || [ "$F" -nt "$B" ] || [ -n "$(find . -name '*.h' -newer "$B")" ]; then Fresh=1
    if [ $HOST = unix ]; then rm -f "$B"; (gxx "$B" -c "$F" || touch "$O/failed") & while [ $(jobs -r | wc -l) -ge ${JOBS:-4} ]; do wait -n; done; continue; fi
    "$CL_EXE" //nologo //c //O2 //openmp //fp:fast //arch:AVX2 //std:c++17 //EHsc //utf-8 //wd4244 //wd4267 //wd4305 "$F" "//Fo$(cygpath -w "$B")" 2>&1 | grep -E "error|fatal" | head -20 | cut -c1-260
    [ ${PIPESTATUS[0]} -eq 0 ] || { rm -f "$B"; exit 1; }
  fi
done
if [ $HOST = unix ]; then wait; if [ -f "$O/failed" ]; then rm -f "$O/failed"; exit 1; fi; if [ $Fresh = 1 ] || [ ! -f "$O/$P.exe" ]; then gxx "$O/$P.exe" "${Objects[@]}" || exit 1; fi
elif [ $Fresh = 1 ] || [ ! -f "$O/$P.exe" ]; then "$CL_EXE" //nologo //openmp "${Objects[@]}" "//Fe$(cygpath -w "$O")\\$P.exe" 2>&1 | grep -E "error|fatal" | head; [ ${PIPESTATUS[0]} -eq 0 ] || exit 1; fi
cd "$R" && "$O/$P.exe" "$@"
