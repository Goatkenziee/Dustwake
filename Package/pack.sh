#!/usr/bin/env bash
# Makes the zip for the PC out of the commits that are not on GitHub yet, the sound bank and the painted gun sets.
#   bash Package/pack.sh            everything, about a minute
#   bash Package/pack.sh light      without repacking the gun sets
# Needs Saved/Forge (the finished gun sets) and Content/FieldTakes/Foundry.dwr. Writes "Saved/Show/Dustwake PC.zip".
set -e
cd "$(dirname "$0")/.."
BASE=4f694606fea0cea0f254b27da4d4538d36948982 BRANCH=claude/hospital-chain-crews OUT=Saved/Show/pc
[ -z "$(git status --porcelain)" ] || { echo "commit first: the package only carries commits"; exit 1; }
mkdir -p "$OUT/files"
[ "$1" = light ] || python3 Art/Milestone1/pack_forge.py "$OUT/files/Forge"
cp Content/FieldTakes/Foundry.dwr "$OUT/files/Foundry.dwr"
git bundle create "$OUT/files/dustwake-new.bundle" "$BASE..$BRANCH" 2>/dev/null
rm -f "$OUT"/*.cmd "$OUT"/*.txt
cp Package/PLAY.cmd "Package/READ ME FIRST.txt" "Package/FOR CLAUDE.txt" "$OUT/"; cp Package/play_new.ps1 "$OUT/files/"
python3 - "$OUT" "Saved/Show/Dustwake PC.zip" <<'P'
import sys,os,zipfile
src,out=sys.argv[1:3]
if os.path.exists(out):os.remove(out)
with zipfile.ZipFile(out,'w') as z:
    for d,_,fs in os.walk(src):
        for f in sorted(fs):
            p=os.path.join(d,f);kept=f.rsplit('.',1)[-1] in ('dwr','jpg','bundle','png')
            z.write(p,'Dustwake PC/'+os.path.relpath(p,src),zipfile.ZIP_STORED if kept else zipfile.ZIP_DEFLATED)
print(out,'%.1f MB'%(os.path.getsize(out)/1e6),'%d files'%len(zipfile.ZipFile(out).namelist()))
P
git log --oneline -1
