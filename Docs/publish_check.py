"""Refuses to let private or foreign things into the repository. Looks at what Git would publish.

  python Docs/publish_check.py          list what must not go out
  python Docs/publish_check.py --fix    also blank the user name in the folder paths that Unreal, Blender and FBX write into binary files
"""
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEXT = {'.py', '.sh', '.ps1', '.cmd', '.md', '.txt', '.ini', '.in', '.uproject', '.h', '.cpp', '.inl', '.cs', '.hlsl', '.json', '.csv', '.cjs', '.html', '.log'}
RULES = {
    'e-mail address': re.compile(rb'(?i)\b[\w.+-]+@(?!users\.noreply\.github\.com)[\w-]+\.(?:com|net|org|de|io|me)\b'),
    'token or key': re.compile(rb'(?i)(?:security_?token|api_?key|secret|password|authorization)\s*[=:]\s*["\']?[a-z0-9+/_-]{16,}|\b(?-i:ghp|gho|ghs|github_pat|sk|xox[abp])[_-][a-z0-9_-]{16,}'),      # keys begin in small letters; SK_Something is the name of a model
}
EPIC = {line.split('|')[1] for line in (ROOT / 'Config/EpicFiles.txt').read_text('utf-8').splitlines() if '|' in line and line[0] != '#'}
OLD = re.compile(r'^(Content/Relay/Foundry/(SK_Transit|SM_Gauntlet|SK_Line|SK_Sparrow)|Content/Wardrobe/(?!Depot|Station|Kitbag\.dwm$)|Art/Foundry/(Transit|Fitted|Gauntlet|Hands)\.fbx|Art/Handling/fingers\.npz|Art/Shift/gaunt\.npz)')

# Authors' addresses in licence notices that have to stay as they are.
NOTICES = {'Art/Milestone1/Atelier/xatlas.h', 'Art/Milestone1/Atelier/xatlas.cpp'}
HOME = re.compile(rb'(?i)((?:[a-z]:[\\/]+|/[a-z]/)users[\\/]+)(?!public\b|x+\b)([\w.-]+)')
RULES['home folder'] = HOME
# Unreal also writes where a picture was imported from, seen from the asset: ../../Users/<name>/
AWAY = re.compile(rb'(?i)((?:\.\.[\\/]+)+users[\\/]+)(?!public\b|x+\b)([\w.-]+)')
RULES['way into a home folder'] = AWAY
FIX = '--fix' in sys.argv
# What has been on GitHub before cannot be called back by refusing it now. It is counted and named, and --fix blanks it when the file is changed anyway.
NEW = subprocess.run(['git', 'diff', '--name-only', '-z', 'origin/main'], cwd=ROOT, capture_output=True)
NEW = set(NEW.stdout.decode('utf-8').split('\0')) if NEW.returncode == 0 else None
KNOWN = []


def look(name):
    path = ROOT / name
    if name in EPIC or name.startswith(('Content/Characters/', 'Content/Variant_Combat/')):
        return f'{name}: belongs to Epic Games'
    if OLD.match(name):
        return f'{name}: contains mannequin geometry or is an unused costume file'
    if not path.exists():
        return None
    data = path.read_bytes()
    if path.suffix.lower() in TEXT:
        for kind, rule in RULES.items():
            hit = rule.search(data)
            if hit and not (kind == 'e-mail address' and name in NOTICES):
                return f'{name}:{data[:hit.start()].count(10) + 1}: {kind}'
    elif b'Users' in data or b'users' in data or b'USERS' in data:
        if HOME.search(data):
            if not FIX:
                return f'{name}: home folder inside a binary file, use --fix'
            # Same length, so every offset in the file stays valid.
            path.write_bytes(HOME.sub(lambda m: m[1] + b'x' * len(m[2]), data))
            return None
        if AWAY.search(data):
            if FIX:
                path.write_bytes(AWAY.sub(lambda m: m[1] + b'x' * len(m[2]), data))
            elif NEW is None or name in NEW:
                return f'{name}: way into a home folder inside a binary file, use --fix'
            else:
                KNOWN.append(name)
            return None
    return None


files = [n for n in subprocess.run(['git', 'ls-files', '-z'], cwd=ROOT, capture_output=True, check=True).stdout.decode('utf-8').split('\0') if n]
with ThreadPoolExecutor(6) as pool:
    found = [line for line in pool.map(look, files) if line]
print('\n'.join(found) or f'clean: {len(files)} files')
if KNOWN:
    print(f'{len(KNOWN)} files that were public before name a home folder, for example {sorted(KNOWN)[0]}. --fix blanks them; each one is then stored again')
sys.exit(bool(found))
