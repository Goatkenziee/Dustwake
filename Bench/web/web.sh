#!/usr/bin/env bash
# The playable page: bash Bench/web/web.sh [code|data|walk|page|all]
# code: the game to WebAssembly.  data: rooms, pieces, models, light and sounds.  walk: the walk map, measured once in the page itself.  page: the files beside them.
# Needs Emscripten (EMSDK=folder), Node with Playwright, Python with numpy and Pillow, ffmpeg, and the finished work of Art/World and the Atelier in Saved.
set -e; cd "$(dirname "$0")/../.."; what=${1:-all}; out=Saved/Web/page; mkdir -p $out/data
want(){ [ "$what" = all ] || [ "$what" = "$1" ]; }
if want code; then [ -n "$EMSDK" ] && . "$EMSDK/emsdk_env.sh" >/dev/null 2>&1; make -s -k -f Bench/web/Makefile -j"${JOBS:-4}" all; fi
if want data; then python3 Bench/web/pack.py; [ -f $out/data/sounds.json ] || python3 Bench/web/sounds.py; fi
want page || want walk || want data || want code && { cp Bench/web/page/* $out/; git ls-files Content | grep -v '\.dwpcm$\|\.dws$' > $out/data/content.txt; cp Bench/later.txt $out/data/; cp CREDITS.txt $out/data/credits.txt; }
if want walk; then node Bench/web/walk.js; fi
rm -f $out/data/*.bin $out/data/world.json
# What has to be there before the game starts. The sharp pictures follow while it already runs.
bytes=$(cd $out && ls game.wasm data/*.txt data/*.webp data/*.mp3 | grep -v 'data/pic_\|data/skin_\|data/forge_.*[cs]\(1024\|2048\)\|data/forge_.*_m.txt' | xargs cat | wc -c); sed -i "s/data-bytes=\"[0-9]*\"/data-bytes=\"$bytes\"/" $out/index.html
echo "$(find $out -type f | wc -l) files, $((bytes/1000000)) MB"
