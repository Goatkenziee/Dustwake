"""Writes real animation frames for the offline workshop, so guns are sculpted in the courier's actual hands.
  make.sh script pose 40      ->  Saved/Crew/NAME.pose : <2i> 'POSE', bones | bones x (32-byte name, 4f quat, 3f place) in component space
"""
import struct
import traceback
from pathlib import Path

import unreal as u

OUT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Saved/Crew'
A = '/Game/Characters/Mannequins/Anims/'
CLIPS = {'aim': ('Rifle/MF_Rifle_Idle_ADS', 0), 'run': ('Rifle/Jog/MF_Rifle_Jog_Fwd', .3), 'walk': ('Rifle/Walk/MF_Rifle_Walk_Fwd', .25)}
CLIPS.update({f'reload{i:02d}': ('Rifle/MM_Rifle_Reload', i / 15) for i in range(16)})
CLIPS.update({f'jog{i}': ('Rifle/Jog/MF_Rifle_Jog_Fwd', i / 4) for i in range(4)})


def write(name, get, bones):
    with open(OUT / f'{name}.pose', 'wb') as f:
        f.write(struct.pack('<2i', 0x45534F50, len(bones)))
        for b in bones:
            t = get(b)
            q, p = t.rotation, t.translation
            f.write(str(b).encode()[:31].ljust(32, b'\0') + struct.pack('<7f', q.x, q.y, q.z, q.w, p.x, p.y, p.z))


try:
    X, S = u.AnimPoseExtensions, u.AnimPoseSpaces.WORLD
    lib = u.EditorAssetLibrary
    done = False
    for name, (clip, at) in CLIPS.items():
        path = A + clip
        if not lib.does_asset_exist(path):
            print('WORLD no clip ' + path)
            continue
        seq = lib.load_asset(path)
        o = u.AnimPoseEvaluationOptions()
        o.set_editor_property('optional_skeletal_mesh', lib.load_asset('/Game/World/Cast/SK_Courier'))
        pose = X.get_anim_pose_at_time(seq, seq.get_play_length() * at, o)
        bones = X.get_bone_names(pose)
        write(name, lambda b: X.get_bone_pose(pose, b, S), bones)
        if not done:
            write('rest', lambda b: X.get_ref_bone_pose(pose, b, S), bones)
            done = True
        print(f'WORLD pose {name} length {seq.get_play_length():.3f} bones {len(bones)}')
    print('WORLD complete')
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
