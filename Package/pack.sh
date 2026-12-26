#!/usr/bin/env bash
# Makes the zip for the PC out of the commits that are not on GitHub yet, the sound bank and the painted gun sets.
#   bash Package/pack.sh            everything, about a minute, in one file (more than 850 MB)
#   bash Package/pack.sh light      without repacking the gun sets and the hospital
#   TWO=1 bash Package/pack.sh      two files that each fit through the chat (400 MiB a file since 26 December, 500 before): the hospital with its guards and machines goes into "Dustwake hospital.zip"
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
git rev-parse --short=10 HEAD | tee "$OUT/files/version.txt" > "$OUT/files/Hospital/version.txt"   # the two files only work as a pair
rm -rf "$OUT/files/Hospital/Forge"; if [ -n "$TWO" ]; then mkdir -p "$OUT/files/Hospital/Forge"; for s in host stoker vielle kettle diapason; do mv "$OUT/files/Forge/$s" "$OUT/files/Hospital/Forge/"; done; fi
# A bundle carries only what stands in Git itself. Large files (Git LFS) that are not on GitHub yet have to go along by hand, otherwise they arrive as empty placeholders.
rm -rf "$OUT/files/lfs"; mkdir -p "$OUT/files/lfs"; there=$(mktemp); git lfs ls-files -l "$BASE" | cut -d' ' -f1 | sort -u > "$there"
git lfs ls-files -l "$BRANCH" | cut -d' ' -f1 | sort -u | comm -23 - "$there" | while read -r o; do d=objects/${o:0:2}/${o:2:2}; mkdir -p "$OUT/files/lfs/$d"; cp ".git/lfs/$d/$o" "$OUT/files/lfs/$d/"; done
echo "large files that are not on GitHub yet: $(find "$OUT/files/lfs" -type f | wc -l)"; rm "$there"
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
    size=os.path.getsize(out);print(out,'%.1f MB'%(size/1e6),'%d files'%len(zipfile.ZipFile(out).namelist()),'TOO LARGE for the chat' if size>400*2**20 else '')
pack(out,src,'Dustwake PC/',house if two else None)
if two:pack(os.path.join(os.path.dirname(out),'Dustwake hospital.zip'),house,'')
P
git log --oneline -1
