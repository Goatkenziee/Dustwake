#!/usr/bin/env python3
"""Bench: makes one small file for every engine header in headers.txt, all leading to the stand-in. A wrong path in an include stays an error."""
import sys,pathlib
here,out=pathlib.Path(__file__).parent,pathlib.Path(sys.argv[1])
for l in (here/'headers.txt').read_text().splitlines():
    l=l.split('#')[0].strip()
    if not l:continue
    f=out/l.split('=')[0].strip();f.parent.mkdir(parents=True,exist_ok=True)
    if not f.exists():f.write_text('#pragma once\n#include "ue/Actors.h"\n')
