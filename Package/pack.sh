#!/usr/bin/env bash
# Makes the zip for the PC out of the commits that are not on GitHub yet, the sound bank and the painted gun sets.
#   bash Package/pack.sh            everything, about a minute
#   bash Package/pack.sh light      without repacking the gun sets and the hospital
#   TWO=1 bash Package/pack.sh      the hospital in a zip of its own ("Dustwake hospital.zip"), if one file gets too large to send
# Needs Saved/Forge (the finished gun sets), Content/FieldTakes/Foundry.dwr, Saved/World with the finished light, Saved/Kit and Content/Light/Cecilia.dwl. Writes "Saved/Show/Dustwake PC.zip".
set -e
cd "$(dirname "$0")/.."
BASE=4f694606fea0cea0f254b27da4d4538d36948982 BRANCH=claude/hospital-chain-crews OUT=Saved/Show/pc
[ -z "$(git status --porcelain)" ] || { echo "commit first: the package only carries commits"; exit 1; }
mkdir -p "$OUT/files"
[ "$1" = light ] || { python3 Art/Milestone1/pack_forge.py "$OUT/files/Forge"; python3 Art/World/pack_world.py "$OUT/files/Hospital"; }
mkdir -p "$OUT/files/Hospital/Light"; cp Content/Light/Cecilia.dwl "$OUT/files/Hospital/Light/"
cp Content/FieldTakes/Foundry.dwr "$OUT/files/Foundry.dwr"
git bundle create "$OUT/files/dustwake-new.bundle" "$BASE..$BRANCH" 2>/dev/null
rm -f "$OUT"/*.cmd "$OUT"/*.txt
cp Package/PLAY.cmd "Package/READ ME FIRST.txt" "Package/FOR CLAUDE.txt" "$OUT/"; cp Package/play_new.ps1 "$OUT/files/"
python3 - "$OUT" "Saved/Show/Dustwake PC.zip" "$TWO" <<'P'
import sys,os,zipfile
src,out,two=sys.argv[1:4];house=os.path.join(src,'files','Hospital')
def pack(out,root,top,skip=None):
    if os.path.exists(out):os.remove(out)
    with zipfile.ZipFile(out,'w') as z:
        for d,_,fs in os.walk(root):
            if skip and (d+os.sep).startswith(skip+os.sep):continue
            for f in sorted(fs):
                p=os.path.join(d,f);kept=f.rsplit('.',1)[-1] in ('dwr','jpg','bundle','png')
                z.write(p,top+os.path.relpath(p,root),zipfile.ZIP_STORED if kept else zipfile.ZIP_DEFLATED)
    print(out,'%.1f MB'%(os.path.getsize(out)/1e6),'%d files'%len(zipfile.ZipFile(out).namelist()))
pack(out,src,'Dustwake PC/',house if two else None)
if two:pack(os.path.join(os.path.dirname(out),'Dustwake hospital.zip'),house,'')
P
git log --oneline -1
