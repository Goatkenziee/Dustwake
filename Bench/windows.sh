#!/bin/bash
# The game's code read the way Windows sees it: 32-bit long, 16-bit letters.   bash Bench/windows.sh     (needs clang and the package g++-mingw-w64-x86-64-posix)
# It is still not Microsoft's compiler, only the closest thing that runs on Linux.
cd "$(dirname "$0")/.."
OUT=Saved/Bench; mkdir -p $OUT/win
F="--target=x86_64-w64-mingw32 -fms-extensions -std=c++20 -IBench -I$OUT/include -ISource/Dustwake -DUE_BUILD_SHIPPING=0 -DWITH_EDITORONLY_DATA=0 -ferror-limit=30 -fno-char8_t -Dwcscasecmp=_wcsicmp"
rm -f $OUT/win/*.log $OUT/win/*.pch
one(){ f=$1; clang++ $F -Wno-everything -Werror=shadow -Wc++11-narrowing -Wshorten-64-to-32 -DWITH_EDITOR=$2 -include-pch $OUT/win/k$2.pch -fsyntax-only "$f" > $OUT/win/$(basename $f).$2.log 2>&1; }
export -f one; export F OUT
for k in 0 1; do clang++ $F -w -DWITH_EDITOR=$k -x c++-header Bench/ue/Actors.h -o $OUT/win/k$k.pch 2>&1 | head -20 & done; wait
ls Source/Dustwake/*.cpp | xargs -P4 -I{} bash -c 'one {} 0; one {} 1'
cat $OUT/win/*.log | grep -E "error|warning" | grep -v "generated" | sed -E 's/^([^:]*:[0-9]+):[0-9]+: /\1 /' | sort -u | head -${1:-40} | cut -c1-260
echo "logs $(ls $OUT/win/*.log | wc -l), with errors $(grep -l ' error' $OUT/win/*.log | wc -l)"
