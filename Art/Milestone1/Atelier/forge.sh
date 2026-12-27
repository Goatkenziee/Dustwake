#!/bin/bash
# forge.sh NAME [words]   compiles NAME.cpp with the forge and runs it from the project root, giving way to everything else on the PC.
cd "$(dirname "$0")" || exit 1; . ../../env.sh; B=$R/Saved/Forge/bin; mkdir -p "$B"; N=$1; shift
T=$UE/Source/ThirdParty; M=$T/MikkTSpace; Z=$T/zlib/1.3; [ -f "$R/Saved/Atelier/env.sh" ] || bash ./build.sh bones > /dev/null; . "$R/Saved/Atelier/env.sh"
C="//nologo //O2 //openmp //fp:fast //arch:AVX2 //std:c++20 //EHsc //utf-8 //DNDEBUG //wd4244 //wd4267 //wd4305"
start_low(){ [ $HOST = unix ] && return; powershell -NoProfile -Command "(Get-Process -Id $(cat /proc/$$/winpid)).PriorityClass='BelowNormal'" 2>/dev/null; }
if [ $HOST = unix ]; then
  [ "$B/xatlas.obj" -nt xatlas.cpp ] || g++ -O2 -DNDEBUG -w -std=c++17 -c xatlas.cpp -o "$B/xatlas.obj" || exit 1
  [ "$B/mikktspace.obj" -nt mikktspace.c ] || gcc -O2 -w -c mikktspace.c -o "$B/mikktspace.obj" || exit 1
  if [ ! -f "$B/$N.exe" ] || [ $N.cpp -nt "$B/$N.exe" ] || [ atelier.h -nt "$B/$N.exe" ] || [ -n "$(find . -name '*.inl' -newer "$B/$N.exe")" ]; then gxx "$B/$N.exe" -DNDEBUG $N.cpp "$B/xatlas.obj" "$B/mikktspace.obj" -lz || exit 1; fi
else
if [ ! -f "$B/xatlas.obj" ] || [ xatlas.cpp -nt "$B/xatlas.obj" ]; then start_low; "$CL_EXE" $C //fp:precise //c xatlas.cpp "//Fo$(cygpath -w "$B")\\xatlas.obj" 2>&1 | grep -E "error|fatal"; fi
if [ ! -f "$B/$N.exe" ] || [ $N.cpp -nt "$B/$N.exe" ] || [ atelier.h -nt "$B/$N.exe" ] || [ "$B/xatlas.obj" -nt "$B/$N.exe" ] || [ -n "$(find . -name 'forge*.inl' -newer "$B/$N.exe")" ]; then
  start_low; "$CL_EXE" $C "//I$(cygpath -w "$M/inc")" "//I$(cygpath -w "$Z/include")" "$N.cpp" "//Fo$(cygpath -w "$B")\\$N.obj" "//Fe$(cygpath -w "$B")\\$N.exe" //link "$(cygpath -w "$B/xatlas.obj")" "$(cygpath -w "$M/lib/Win64/VS2017/MikkTSpace.lib")" "$(cygpath -w "$Z/lib/Win64/Release/zlibstatic.lib")" 2>&1 | grep -E "error|fatal" | head -20 | cut -c1-260; [ ${PIPESTATUS[0]} -eq 0 ] || exit 1
fi
fi
cd "$R" && "$B/$N.exe" "$@"; S=$?; while [ $S -eq 3 ]; do "$B/$N.exe" "$@" resume; S=$?; done; exit $S
