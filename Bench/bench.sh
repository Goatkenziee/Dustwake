#!/bin/bash
# Bench: checks the game without Unreal. Needs clang, make and python3, nothing from Epic.
#   bash Bench/bench.sh check         compile every file of Source/Dustwake against the stand-in, both as a game and as the editor
#   bash Bench/bench.sh build         the same as a program that can run
#   bash Bench/bench.sh run [name]    build, then run the tests in Bench/tests (all of them, or those whose name holds the text)
#   bash Bench/bench.sh all           both, side by side
set -u
cd "$(dirname "$0")/.." || exit 1
OUT=Saved/Bench; INC=$OUT/include; mkdir -p "$INC" $OUT/game $OUT/editor $OUT/run
JOBS=${JOBS:-$(nproc)}; MAKE="make -s -f Bench/Makefile -j$JOBS"; FAIL=0
python3 Bench/heads.py "$INC" && python3 Bench/uht.py Source/Dustwake "$INC" || exit 1
told(){ local kind=$1 e n; n=$(ls Source/Dustwake/*.cpp | wc -l); local L=(); for f in Source/Dustwake/*.cpp; do L+=("$OUT/$kind/$(basename "$f" .cpp).log"); done
  e=$(cat "${L[@]}" | grep -c "error:"); echo "$kind: $n files, $e errors, $(cat "${L[@]}" | grep -c 'warning:') warnings"; cat "${L[@]}" | grep -E "warning:" | head -10; [ "$e" = 0 ] || { FAIL=1; cat "${L[@]}" | grep -E -A3 "error:" | head -"${SHOW:-60}"; }; }
check(){ $MAKE game editor || exit 1; told game; told editor; python3 Bench/includes.py Source/Dustwake || FAIL=1; }
build(){ $MAKE all || { echo "did not build"; exit 1; }; }
# Every test is its own raid, so they run side by side, one program per processor.
run(){ if [ $# -gt 0 ]; then "$OUT/dustwake" "$@"; return; fi; "$OUT/dustwake" -list | xargs -P "$JOBS" -I{} sh -c "$OUT/dustwake -only {} > $OUT/run/{}.txt 2>&1; echo \$? >> $OUT/run/{}.txt"
  local bad=0 good=0 t; for t in $("$OUT/dustwake" -list); do if [ "$(tail -1 "$OUT/run/$t.txt")" = 0 ]; then good=$((good+1)); else bad=$((bad+1)); fi; head -n -2 "$OUT/run/$t.txt"; done; echo "$good passed, $bad failed"; [ $bad = 0 ]; }
case "${1:-check}" in
  check) check;;
  build) build;;
  run) build; shift; run "$@" || FAIL=1;;
  all) $MAKE game editor all || true; check; run || FAIL=1;;
  *) echo "check, build, run or all"; exit 1;;
esac
exit $FAIL
