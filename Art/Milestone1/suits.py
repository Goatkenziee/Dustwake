"""Builds the character, gun and machine materials.   make.sh script suits"""
from pathlib import Path

import unreal as u

exec((Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve() / 'Art' / 'Milestone1' / 'materials.py').read_text('utf-8').split('def main')[0])

# name: (texture, tint, under, tarnish, grain, kind, finish)
IRON, RUST, VERD, NONE = (.105, .095, .085), (.16, .070, .030), (.075, .150, .125, .75), (0, 0, 0, 0)
SUITS = {
    'S_Canvas': ('T_Twill', (.074, .122, .132), IRON, NONE, (7.0, .55, .75, 0), (1.0, 0, 0, 1), (.80, .10, .75, .60)),
    'S_Trouser': ('T_Twill', (.108, .094, .078), IRON, NONE, (5.4, .60, .80, 0), (.9, 0, 0, 1), (.88, .08, .80, .75)),
    'S_Enamel': ('T_Enamel', (.105, .112, .078), IRON, NONE, (36, .85, .30, 0), (0, 1.0, 0, 1), (.34, .26, .85, .50)),
    'S_Paint': ('T_Twill', (.050, .092, .104), IRON, NONE, (6.0, .45, .55, 0), (.9, 0, 0, 1), (.62, .16, .70, .45)),
    'S_Brass': ('T_Enamel', (.23, .175, .105), IRON, VERD, (17, .60, .10, 0), (0, 0, 1, 1), (.33, .30, .80, .35)),
    'S_Web': ('T_Webbing', (.115, .090, .052), IRON, NONE, (5.0, .70, .75, 0), (.7, 0, 0, 1), (.78, .10, .80, .50)),
    'S_Leather': ('T_Hide', (.128, .062, .031), IRON, NONE, (11, .50, .55, 0), (1.1, 0, 0, 1), (.56, .22, .80, .60)),
    'S_Glove': ('T_Hide', (.050, .043, .037), IRON, NONE, (6.5, .55, .55, 0), (1.2, 0, 0, 1), (.60, .20, .70, .40)),
    'S_Rubber': ('T_Hide', (.028, .027, .026), IRON, NONE, (3.6, .22, .30, 0), (.8, 0, 0, 1), (.66, .16, .70, .60)),
    'S_Visor': ('T_Enamel', (.022, .009, .003), (.02, .01, .005), NONE, (30, .18, 0, 0), (0, 0, 0, 0), (.07, .10, .35, .22)),
    'S_Steel': ('T_Enamel', (.135, .132, .130), IRON, (.10, .055, .032, .7), (19, .70, .20, 0), (0, 0, 1, 1), (.40, .28, .80, .40)),
    # the taken, and the machines that take them
    'S_Rag': ('T_Twill', (.155, .138, .112), IRON, NONE, (8.5, .75, .85, 0), (1.1, 0, 0, 1), (.90, .06, 1.0, .85)),
    'S_Bone': ('T_Enamel', (.70, .615, .465), RUST, NONE, (40, .60, .15, 0), (0, 1.25, 0, 0), (.30, .28, 1.0, .35)),
    'S_Oxide': ('T_Enamel', (.150, .040, .024), IRON, NONE, (34, .60, .20, 0), (0, 1.1, 0, 0), (.42, .26, 1.0, .40)),
    'S_Gunmetal': ('T_Enamel', (.088, .090, .096), IRON, (.055, .036, .026, .5), (15, .45, .10, 0), (0, 0, 1, 0), (.36, .22, .55, .10)),
    'S_Walnut': ('T_Hide', (.150, .066, .028), IRON, NONE, (9, .18, .25, 0), (.8, 0, 0, 0), (.42, .22, .60, .10)),
}
GLOWS = {'S_Lamp': ((1.0, .52, .16), (.9, .24, .04), (1.2, 0, 9)), 'S_Jar': ((.20, .92, .78), (.010, .055, .050), (1.6, 1, 3.2)), 'S_Ember': ((1.0, .30, .06), (.55, .035, .008), (1.1, .5, 14))}


def rest(g, kind):
    n = g.node(kind, -1500)
    v = g.node('VertexInterpolator', -1000)
    g.link(n, '', v, '')
    return v, ''


def main():
    P = {k: picture(k, True) for k in ('T_Twill', 'T_Webbing', 'T_Hide', 'T_Enamel', 'T_Wear')}
    g = Graph('M_Suit', tangent_space_normal=False)
    rp, rn = rest(g, 'PreSkinnedPosition'), rest(g, 'PreSkinnedNormal')
    n = g.code('suit.hlsl', {
        'RP': rp, 'RN': rn, 'WP': g.place(), 'VN': g.facing(), 'Bake': (g.node('VertexColor'), ''), 'Skin': g.image('Skin', P['T_Twill'], True), 'Wear': g.image('Wear', P['T_Wear'], True),
        'Tint': g.vector('Tint', (.3, .3, .3)), 'Under': g.vector('Under', IRON), 'Tarnish': g.vector('Tarnish', (0, 0, 0, 0), True), 'Dust': g.vector('Dust', (.30, .235, .165)),
        'Grain': g.vector('Grain', (7, .5, .7, 0), True), 'Kind': g.vector('Kind', (1, 0, 0, 1), True), 'Finish': g.vector('Finish', (.8, .1, .7, .6), True)}, 3,
        [('NormalW', 3), ('Metal', 1), ('Rough', 1), ('Occ', 1)])
    g.out(n, 'return', 'COLOR')
    for a, b in (('NormalW', 'NORMAL'), ('Rough', 'ROUGH'), ('Metal', 'METAL'), ('Occ', 'OCC')):
        g.out(n, a, b)
    if light_pictures():
        g.out(*g.daylight(True, (n, 'return'), (n, 'NormalW'), (n, 'Rough'), (n, 'Metal'), (n, 'Occ'), dark=0.), 'GLOW')
    suit = g.finish('SKELETAL_MESH', 'INSTANCED_STATIC_MESHES')
    for k, (tex, tint, under, tarn, grain, kind, fin) in SUITS.items():
        look = {'Tint': tint, 'Under': under, 'Tarnish': tarn, 'Grain': grain, 'Kind': kind, 'Finish': fin}
        variant(k, suit, {'Skin': P[tex]}, look)
        # Guns and machine parts turn about their own joints, so "near the ground" means nothing to them.
        variant(k + '_N', suit, {'Skin': P[tex]}, {**look, 'Kind': (*kind[:3], 0), 'Finish': (*fin[:3], fin[3] * .45)})
    g = Graph('M_Glow')
    n = g.code('glow.hlsl', {'RP': rest(g, 'PreSkinnedPosition'), 'VN': g.facing(), 'Cam': (g.node('CameraVectorWS'), ''), 'Time': (g.node('Time'), ''), 'Core': g.vector('Core', (1, .5, .2)), 'Rim': g.vector('Rim', (.3, .05, .01)),
                             'Shape': g.vector('Shape', (1.2, 0, 8)), 'Power': g.scalar('Power', 1.)}, 3, [('Fuel', 3), ('Rough', 1)])
    g.out(n, 'return', 'COLOR')
    g.out(n, 'Fuel', 'GLOW')
    g.out(n, 'Rough', 'ROUGH')
    glow = g.finish('SKELETAL_MESH', 'INSTANCED_STATIC_MESHES')
    for k, (core, rim, shape) in GLOWS.items():
        variant(k, glow, {}, {'Core': core, 'Rim': rim, 'Shape': shape})
    print('WORLD complete')


try:
    main()
except Exception:
    print('WORLD failed ' + traceback.format_exc().replace('\n', ' | '))
