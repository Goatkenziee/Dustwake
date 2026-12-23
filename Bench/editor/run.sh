#!/bin/bash
# Runs an import script of the editor against the stand-in:  bash Bench/editor/run.sh Art/Milestone1/forge.py     (SETS=timmy ... as usual)
# The shader code in it goes through Microsoft's compiler (github.com/microsoft/DirectXShaderCompiler), fetched once into Saved/Bench/dxc.
cd "$(dirname "$0")/../.."; D=$PWD/Saved/Bench/dxc
if [ ! -x "$D/bin/dxc" ]; then mkdir -p "$D" && curl -sSfL "https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.8.2505.1/linux_dxc_2025_07_14.x86_64.tar.gz" | tar xz -C "$D" || echo "no shader compiler, its checks are left out"; fi
[ -x "$D/bin/dxc" ] && export DXC="$D/bin/dxc" LD_LIBRARY_PATH="$D/lib"
export FRESH=${FRESH:-1}; python3 -I Bench/editor/unreal.py "$1"
