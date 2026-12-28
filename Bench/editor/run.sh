#!/bin/bash
# Runs an import script of the editor against the stand-in:  bash Bench/editor/run.sh Art/Milestone1/forge.py     (SETS=timmy ... as usual)
# The shader code in it goes through Microsoft's two compilers, both fetched once into Saved/Bench:
#   dxc  github.com/microsoft/DirectXShaderCompiler   the new one
#   fxc  package microsoft.windows.sdk.cpp on nuget.org, run by Wine (apt-get install wine64): the one Unreal uses for D3D11, SM5, which is what this game runs on
cd "$(dirname "$0")/../.."; D=$PWD/Saved/Bench/dxc F=$PWD/Saved/Bench/fxc
if [ ! -x "$D/bin/dxc" ]; then mkdir -p "$D" && curl -sSfL "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.8.2505.1/linux_dxc_2025_07_14.x86_64.tar.gz" | tar xz -C "$D" || echo "no dxc, its checks are left out"; fi
if [ ! -f "$F/fxc.exe" ]; then mkdir -p "$F" && curl -sSfL -o "$F/sdk.zip" "https://api.nuget.org/v3-flatcontainer/microsoft.windows.sdk.cpp/10.0.22000.196/microsoft.windows.sdk.cpp.10.0.22000.196.nupkg" &&
  python3 -I -c "import zipfile,sys;z=zipfile.ZipFile(sys.argv[1]+'/sdk.zip');[open(sys.argv[1]+'/'+n,'wb').write(z.read('c/bin/10.0.22000.0/x64/'+n)) for n in ('fxc.exe','d3dcompiler_47.dll')]" "$F" && rm "$F/sdk.zip" || echo "no fxc, its checks are left out"; fi
[ -x "$D/bin/dxc" ] && export DXC="$D/bin/dxc" LD_LIBRARY_PATH="$D/lib"
[ -f "$F/fxc.exe" ] && [ -x /usr/lib/wine/wine64 ] && export FXC="$F"
export FRESH=${FRESH:-1}; python3 -I Bench/editor/unreal.py "$1"
