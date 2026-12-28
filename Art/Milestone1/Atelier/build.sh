#!/bin/bash
# build.sh NAME [args]   compiles NAME.cpp into Saved/Atelier and runs it. Uses the Visual Studio build tools that Unreal needs anyway.
cd "$(dirname "$0")"; . ../../env.sh; O=$R/Saved/Atelier; mkdir -p $O; N=$1; shift
[ $HOST = unix ] && : > $O/env.sh
if [ ! -f $O/env.sh ]; then
  VC='C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'; printf '@call "%s" >nul\r\n@echo I=%%INCLUDE%%\r\n@echo L=%%LIB%%\r\n@where cl\r\n' "$VC" > $O/env.bat
  cmd //c "$(cygpath -w $O/env.bat)" | tr -d '\r' > $O/env.txt; { echo "export INCLUDE='$(sed -n 's/^I=//p' $O/env.txt)'"; echo "export LIB='$(sed -n 's/^L=//p' $O/env.txt)'"; echo "CL_EXE='$(grep -i 'Hostx64.*cl.exe' $O/env.txt | head -1)'"; } > $O/env.sh
fi
. $O/env.sh
if [ ! -f $O/$N.exe ] || [ $N.cpp -nt $O/$N.exe ] || [ atelier.h -nt $O/$N.exe ] || [ -n "$(find . -name '*.inl' -newer $O/$N.exe)" ]; then
  if [ $HOST = unix ]; then gxx $O/$N.exe $N.cpp || exit 1; else "$CL_EXE" //nologo //O2 //openmp //fp:fast //arch:AVX2 //std:c++17 //EHsc //utf-8 //wd4244 //wd4267 //wd4305 "$N.cpp" "//Fo$(cygpath -w $O)\\$N.obj" "//Fe$(cygpath -w $O)\\$N.exe" 2>&1 | grep -E "error|fatal" | head -20 | cut -c1-260; [ ${PIPESTATUS[0]} -eq 0 ] || exit 1; fi
fi
cd $R && "$O/$N.exe" "$@"
