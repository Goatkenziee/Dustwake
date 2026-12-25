"""Cuts the downloaded recordings into single contacts for the foundry: python3 Art/Milestone1/Sound/shelf.py [Group/Layer ...]

takes.py fetches them to Supply/sound, this writes Saved/Sound/source/<Group>/<Layer>/NAME_n.wav (48 kHz, 24 bit, stereo),
and the foundry lays one of them inside every take it makes (real.h says where and how loud). Needs ffmpeg and numpy.
Each line of SHELF: where it goes, the pack, the files, and how: 'events' = every contact in the file on its own,
'one' = the file from its first contact on, 'whole' = as it is, or a list of (from, to) in seconds. Then the longest piece in
seconds and, where the recording hums, the pitch below which it is cut away.
"""
import concurrent.futures as cf, fnmatch, pathlib, shutil, struct, subprocess, sys
import numpy as np

BASE = pathlib.Path(__file__).resolve().parents[3]
SUPPLY, OUT, RATE = BASE / 'Supply' / 'sound', BASE / 'Saved' / 'Sound' / 'source', 48000
MW, BF = '100-cc0-metal-and-wood-sfx', '75-cc0-breaking-falling-hit-sfx'

SHELF = [
    # the live chain: every click of a real chain winch, dull steel on steel, things of metal coming down
    ('Chain/Link', 'chain-winch-sounds', ['winch - Marker #2.wav', 'winch - Marker #5.wav', 'winch - Marker #6.wav', 'winch - Marker #7.wav',
                                          'winch - Marker #8.wav', 'winch - Marker #9.wav', 'winch - Marker 2.wav'], 'events', .24),
    ('Chain/Clang', '27-metal-audio-samples-sfx', ['dull_metal_collision_0[45678]*.wav', 'dull_metal_collision_11*.wav'], 'one', .8),
    ('Chain/Clang', MW, ['hammer_01.ogg', 'metal_hit_02.ogg', 'metal_hit_04.ogg', 'metal_slam_01.ogg'], 'one', .6),
    ('Chain/Clang', BF, ['bfh1_metal_hit_0[2345].ogg'], 'one', .6),
    ('Chain/Rattle', '27-metal-audio-samples-sfx', ['rapid_clangs_01*.wav'], 'one', 1.5),
    ('Chain/Rattle', MW, ['metal_falling_0[12].ogg'], 'one', 1.2),
    ('Chain/Rattle', BF, ['bfh1_metal_falling_0[1245].ogg'], 'one', 1.2),
    ('Chain/Rock', 'breaking-rock', ['rock_break_0.ogg'], 'one', .5),
    ('Chain/Rock', BF, ['bfh1_rock_breaking_0[123].ogg', 'bfh1_breaking_02.ogg'], 'one', .8),
    # three guns that were machines before: the needle bar of a sewing machine, the escapement of a tower clock, the ratchet under a drum
    ('Stitch/Real', 'typewriter-sounds', ['typewriter*.wav'], 'events', .085, 240),
    # the letters of the story: single keys, the sheet that is unfolded, the bell at the end of a line
    ('Type/Run', 'typewriter-sounds', ['typewriter[345678].wav'], 'whole', .7, 90),
    ('Type/Sheet', 'various-paper-sound-effects', ['Paper Sound - [1234].wav'], 'one', .8, 160),
    ('Type/Sheet', '10-book-page-flips', ['book_flip.[2468].ogg'], 'one', .7, 160),
    ('Type/Bell', 'rotating-bicycle-bell', ['bicycle-1.wav'], 'one', 1.1, 700),
    # the porters' hatch: a key that turns, iron on its frame, a hinge nobody oils; and the bell of a bicycle
    ('Hatch/Key', 'door-lock-sounds', ['UnlockDoor.wav', 'DoorLock.wav'], 'whole', .57, 60),
    ('Hatch/Iron', 'iron-door', ['iron_door_0.ogg'], 'one', .83, 34),
    ('Hatch/Hinge', 'creaky-door-hinge-spooky', ['creaky_door_hinge.wav'], [(.24, 1.45), (1.30, 2.55), (2.0, 3.0)], 0, 90),
    # the ropeway and the paternoster: a struck bell, a long hanger that swings, a motor, a heavy sliding door
    ('Rope/Bell', 'bell-dingschimes', ['bell_ding[1234].wav'], 'one', 2.3, 120),
    ('Rope/Hang', '4-metal-dingsrings', ['ding.[123].ogg'], 'one', 2.4, 50),
    ('Rope/Motor', 'motor-sound-effect', ['motor_looping_0.mp3'], 'whole', 1.02, 60),
    ('Pater/Gate', 'elevatordoor', ['elevator_door.wav'], 'whole', 3.6, 45),
    ('Pater/Slam', 'old-elevator-door', ['old_elevator_door.mp3'], [(1.55, 3.15)], 0, 45),
    ('Pater/Wood', 'wood-wobbling-rattling', ['qubodup-wobble[12].wav'], 'one', .88, 70),
    ('Bell/Cycle', 'rotating-bicycle-bell', ['bicycle-1.wav'], 'whole', 1.0, 500),
    ('Clockwork/Real', 'ticking-clock', ['ticking clock - tick*.wav'], 'one', .15),
    ('Clockwork/Real', 'chain-winch-sounds', ['winch - Marker #7.wav'], [(.180, .285), (.580, .740), (1.100, 1.260)], 0),
    ('Ratchet/Real', 'chain-winch-sounds', ['winch - Marker #5.wav'], [(.360, .560), (.625, .840)], 0, 120),
    ('Ratchet/Real', 'chain-winch-sounds', ['winch - Marker #6.wav'], [(.605, .800), (.785, .990)], 0, 120),
    ('Ratchet/Real', 'clock-wind-sounds', ['multiwind2.wav'], [(.190, .420), (.480, .700)], 0, 120),
    # what the chain tears out and somebody hurls: boards, sheet iron, hollow steel, glass, a bottle that goes up
    ('Loose/WoodLow', MW, ['wood_slam_0[134].ogg', 'wood_close_0[12].ogg'], 'one', .5),
    ('Loose/WoodLow', BF, ['bfh1_wood_hit_0[123].ogg'], 'one', .5),
    ('Loose/WoodLow', 'impact', ['qubodupImpactWood.flac'], 'one', .5),
    ('Loose/WoodHigh', MW, ['wood_falling_0[1-6].ogg'], 'one', .7),
    ('Loose/WoodHigh', BF, ['bfh1_wood_falling_0[12].ogg'], 'one', .7),
    ('Loose/Crack', MW, ['wood_breaking_0[12].ogg', 'wood_cracking_0[1-4].ogg'], 'one', .5),
    ('Loose/Crack', BF, ['bfh1_wood_breaking_0[1-4].ogg'], 'one', .5),
    ('Loose/Crack', '35-wooden-crackshitsdestructions', ['crack0[1-9].mp3.flac'], 'one', .5),
    ('Loose/Squeal', MW, ['wood_squeak_0[12].ogg', 'metal_open_01.ogg', 'door_open_01.ogg'], 'one', .6),
    ('Loose/SteelLow', MW, ['metal_slam_01.ogg', 'metal_hit_03.ogg'], 'one', .6),
    ('Loose/SteelLow', BF, ['bfh1_metal_hit_0[2456].ogg'], 'one', .6),
    ('Loose/SteelLow', 'impact', ['qubodupImpactMetal.flac'], 'one', .5),
    ('Loose/SteelHigh', MW, ['metal_falling_0[12].ogg', 'metal_sheet_0[1-6].ogg'], 'one', 1.3),
    ('Loose/SteelHigh', BF, ['bfh1_metal_falling_0[1-5].ogg'], 'one', 1.2),
    ('Loose/Hollow', 'metal-impact-sounds', ['thud[23].wav', 'bong1.wav'], 'one', 1.4),
    ('Loose/Hollow', MW, ['metal_sheet_0[45].ogg'], 'one', .5),
    ('Loose/Soft', BF, ['bfh1_hit_0[23678].ogg'], 'one', .6),
    ('Loose/Soft', 'impact', ['qubodupImpactMeat0[12].flac'], 'one', .5),
    ('Loose/Glass', BF, ['bfh1_glass_breaking_0[1-6].ogg'], 'one', .9),
    ('Loose/Shards', BF, ['bfh1_glass_falling_0[1-4].ogg'], 'one', .8),
    ('Loose/Debris', BF, ['bfh1_falling_0[1-7].ogg', 'bfh1_breaking_0[123].ogg'], 'one', 1.4),
    ('Loose/Rubble', BF, ['bfh1_rock_falling_0[1-9].ogg'], 'one', 1.2),
    ('Loose/Boom', 'chunky-explosion', ['Chunky Explosion.mp3'], 'one', 3.4),
    ('Loose/Boom', 'explosion-0', ['explosion.wav'], 'one', 1),
    ('Loose/Boom', 'explosion-8', ['explosion_1.wav'], 'one', .8),
    ('Loose/BoomLow', 'dull-explosion', ['explosion_dull.flac'], 'one', .2),
    ('Loose/BoomFar', 'muffled-distant-explosion', ['*Muffled Distant Explosion.wav'], 'one', 4.4),
    ('Loose/Gas', 'compressed-gas-leak-sfx', ['Compressed Gas Leak.ogg'], 'whole', 2),
    ('Loose/Swish', 'swishes-sound-pack', ['swish-[1-9].wav'], 'one', .6),
    ('Loose/Roll', 'bowling-ball-rolling', ['qubodup-bowling_roll.ogg'], 'whole', 4.1),
    # the Kettle: single strokes out of a loop of war drums, where one stands alone for a fifth of a second, and a long stretch of it
    ('Kettle/Stroke', 'horde-war-drums-loop', ['*.wav'], [(.005, .225), (2.475, 2.715), (3.115, 3.325), (3.435, 3.625), (4.365, 4.565), (5.105, 5.285), (5.975, 6.185), (7.715, 7.945), (11.025, 11.275), (11.595, 11.855), (12.505, 12.695), (14.305, 14.585)], 0, 40),
    ('Kettle/Horde', 'horde-war-drums-loop', ['*.wav'], 'whole', 14.7, 40),
    # what the hands do, one gesture per file, cut by eye in the spectrogram
    ('MagOut/Real', 'gun-reload-sounds', ['assaultriflereload1_0.wav'], [(.105, .40)], 0, 260),
    ('MagOut/Real', 'gun-reload-sounds', ['gunreload1.wav'], [(.03, .34), (.64, .84)], 0, 260),
    ('MagOut/Real', 'handgun-reload-sound-effect', ['reload.wav'], [(.06, .205)], 0, 200),
    ('MagIn/Real', 'gun-reload-sounds', ['assaultriflereload1_0.wav'], [(1.165, 1.56)], 0, 150),
    ('MagIn/Real', 'gun-reload-sounds', ['gunreload1.wav'], [(1.205, 1.56)], 0, 90),
    ('MagIn/Real', 'handgun-reload-sound-effect', ['reload.wav'], [(.555, .82)], 0, 150),
    ('MagIn/Real', 'gun-reload-sound-effects', ['clipload1.wav', 'clipload2.wav'], 'whole', .25),
    ('MagTap/Real', 'gun-reload-sounds', ['gunreload1.wav'], [(1.245, 1.52)], 0, 90),
    ('MagTap/Real', 'gun-reload-sounds', ['assaultriflereload1_0.wav'], [(1.24, 1.48)], 0, 150),
    ('BoltBack/Real', 'handgun-reload-sound-effect', ['reload.wav'], [(.995, 1.155)], 0, 90),
    ('BoltBack/Real', 'shotgun-reload-sound-effects', ['Rack.mp3'], [(.575, .775)], 0, 90),
    ('BoltBack/Real', '2-gun-reloads', ['gun_reload.1.ogg'], [(.17, .50)], 0, 90),
    ('BoltHome/Real', 'handgun-reload-sound-effect', ['reload.wav'], [(1.165, 1.42)], 0, 90),
    ('BoltHome/Real', 'shotgun-reload-sound-effects', ['Shell in Chamber.mp3'], [(1.09, 1.38)], 0, 90),
    ('BoltHome/Real', 'shotgun-reload-sound-effects', ['Rack.mp3'], [(.795, 1.08)], 0, 90),
    ('PumpBack/Real', 'gun-reload-sounds', ['shotguncock_0.wav'], [(.01, .185)], 0, 60),
    ('PumpBack/Real', 'shotgun-reload-sound-effects', ['Rack.mp3'], [(.575, .775)], 0, 60),
    ('PumpBack/Real', 'shotgun-reload-sound-effects', ['4 Shell Reload.mp3'], [(4.45, 4.62)], 0, 60),
    ('PumpHome/Real', 'gun-reload-sounds', ['shotguncock_0.wav'], [(.19, .50)], 0, 60),
    ('PumpHome/Real', 'shotgun-reload-sound-effects', ['Rack.mp3'], [(.79, 1.10)], 0, 60),
    ('PumpHome/Real', 'shotgun-reload-sound-effects', ['4 Shell Reload.mp3'], [(4.625, 4.97)], 0, 60),
    ('ShellIn/Real', 'shotgun-reload-sound-effects', ['4 Shell Reload.mp3'], [(1.32, 1.78), (2.38, 2.86), (3.44, 3.91), (.16, .58)], 0, 120),
    ('ShellIn/Real', 'shotgun-reload-sound-effects', ['First Shell.mp3'], [(.46, .90)], 0, 120),
    ('DryClick/Real', 'toy-double-barrel-shotgun-sounds', ['*trigger*.wav'], 'one', .16, 200),
    ('DryClick/Real', '10-clicks-and-switches', ['click.[34578].ogg'], 'one', .10, 300),
    # brass on the floor: coins are the same weight and the same metal
    ('CaseStone/Real', 'coin-sounds-1', ['Coin*.mp3'], 'whole', .8, 900),
    ('CaseStone/Real', 'coin-drop', ['coin_drop.wav'], 'one', .8, 700),
    # bullets arriving
    ('HitStone/Real', BF, ['bfh1_rock_hit_01.ogg', 'bfh1_rock_breaking_0[13].ogg', 'bfh1_hit_08.ogg'], 'one', .5),
    ('HitStone/Real', 'impact', ['qubodupImpactStone.flac'], 'one', .5),
    ('HitStone/Real', 'breaking-rock', ['rock_break_0.ogg'], 'one', .42),
    ('HitStone/Rain', BF, ['bfh1_rock_falling_0[1-9].ogg', 'bfh1_rock_breaking_02.ogg'], 'one', .9),
    ('HitMetal/Real', MW, ['metal_hit_0[1245].ogg', 'hammer_0[1-4].ogg'], 'one', .7),
    ('HitMetal/Real', BF, ['bfh1_metal_hit_0[1-6].ogg'], 'one', .55),
    ('HitMetal/Real', 'wood-and-metal-sound-effects-volume-2', ['metal[1-8].aif'], 'one', .6),
    ('HitSheet/Real', MW, ['metal_sheet_0[12456].ogg', 'metal_slam_01.ogg'], 'one', .8),
    ('HitWood/Real', MW, ['wood_hit_0[1-8].ogg', 'wood_breaking_0[12].ogg'], 'one', .6),
    ('HitWood/Real', BF, ['bfh1_wood_breaking_0[1-4].ogg', 'bfh1_wood_hit_0[13].ogg'], 'one', .5),
    ('HitGlass/Real', BF, ['bfh1_glass_breaking_0[1-6].ogg'], 'one', .9),
    ('HitGlass/Real', 'glass-break', ['glass_breaking.wav'], 'one', 1.3),
    ('HitGlass/Rain', BF, ['bfh1_glass_falling_0[1-4].ogg'], 'one', .8),
    ('HitCloth/Real', 'impact', ['qubodupImpactMeat0[12].flac'], 'one', .4),
    ('HitCloth/Real', BF, ['bfh1_hit_0[357].ogg', 'bfh1_wood_hit_02.ogg'], 'one', .35),
    ('HitMachine/Real', '27-metal-audio-samples-sfx', ['dull_metal_collision_0[1234569]*.wav'], 'one', .45),
    ('HitMachine/Real', 'hit-sounds', ['Metal Hit 6.wav', 'Hammer Hit.wav', 'Hits.wav'], 'events', .30),
    # feet
    ('StepSnow/Real', '42-snow-and-gravel-footsteps', ['*_0*.flac', '*_1*.flac'], 'one', .55),
    ('StepSnow/Real', '4-dry-snow-steps', ['snow_step_dry-0[123].flac'], 'one', .5),
    ('StepSand/Real', '42-snow-and-gravel-footsteps', ['*_2*.flac', '*_3*.flac'], 'one', .45),
    ('StepGlass/Real', BF, ['bfh1_glass_falling_0[1-4].ogg', 'bfh1_glass_hit_0[12].ogg', 'bfh1_glass_breaking_0[235].ogg'], 'one', .45),
    ('StepGrate/Real', 'metal-footsteps-on-concrete', ['metal_steps_*.wav'], 'one', .20),
    # bones, throats, timber
    ('Bone/Crack', 'fleshy-bone-breaksnap-sfx', ['Wet Break *.wav'], 'one', .95),
    ('Growl/Long', 'monster-snarls', ['monster-snarl-5.ogg'], [(.28, 1.62), (1.98, 3.45), (3.95, 5.40)], 0),
    ('Growl/Long', 'monster-snarls', ['monsters-snarls-3_0.ogg'], [(.10, 2.2), (2.90, 4.60)], 0),
    ('Hurt/Real', '5-hit-sounds-dying', ['hit[1-5].ogg', 'die1.ogg'], 'one', .6),
    ('Timber/Crack', '35-wooden-crackshitsdestructions', ['crack0[1-9].mp3.flac', 'crack10.mp3.flac'], 'one', 1.2),
    ('Timber/Snap', '35-wooden-crackshitsdestructions', ['crack0[68].mp3.flac', 'crack10.mp3.flac'], 'events', .22),
    ('Timber/Snap', BF, ['bfh1_wood_hit_0[123].ogg', 'bfh1_wood_breaking_0[124].ogg'], 'one', .25),
    # doors, iron, the big machine
    ('DoorSwing/Real', 'creaky-door-hinge-spooky', ['creaky_door_hinge.wav'], [(.18, 1.30), (1.25, 2.35), (2.30, 3.20)], 0, 160),
    ('DoorSwing/Shut', 'door-open-door-close', ['door-0[1-9].flac'], 'one', .7),
    ('Creak/Real', 'tree-creaking', ['tree_creak.flac'], [(.10, 2.20), (2.90, 4.00), (3.80, 5.30)], 0, 200),
    ('Creak/Real', 'old-elevator-door', ['old_elevator_door.mp3'], [(.05, 1.80), (1.60, 3.05)], 0, 60),
    ('Iron/Deep', 'metal-clang-sounds', ['clang - Marker #[1569].wav', 'clang - Marker #10.wav'], 'one', 1.8),
    ('Iron/Fall', BF, ['bfh1_falling_0[45].ogg', 'bfh1_metal_falling_0[12].ogg'], 'one', 1.4),
    ('Weight/Drop', '35-wooden-crackshitsdestructions', ['impactwood0[79].mp3.flac', 'impactwood1[24].mp3.flac', 'impactwood23.mp3.flac'], 'one', 1.4),
    # things picked up
    ('Loot/Paper', '10-book-page-flips', ['book_flip.*.ogg'], 'one', .7, 150),
    ('Loot/Metal', 'metal-interactions', ['metal_interaction[12].wav', 'metal_button_press1.wav'], 'one', .5),
    ('Loot/Zip', 'zipper', ['zipper-1.wav'], 'whole', .8, 200),
    ('Coin/Real', '12-coin-sound-effects', ['coin.[123578].ogg', 'coin.1[01].ogg'], 'one', .4, 600),
    # the satchel: its zip, foil packs, cloth round an arm, a can with a ball in it, a cap that comes off, gas, and a real flare being struck
    ('Med/Foil', 'chips-bag-sounds', ['digging1_0.wav'], [(1.24, 1.66), (1.72, 2.12), (2.30, 2.72)], 0, 620),
    ('Med/Foil', 'chips-bag-sounds', ['grabbing[13]_0.wav'], 'one', .5, 620),
    ('Med/Tear', 'various-paper-sound-effects', ['Paper Ripped - 1.wav'], 'whole', .5, 130),
    ('Med/Tear', 'chips-bag-sounds', ['opening_0.wav'], [(1.42, 1.98)], 0, 620),
    ('Med/Cloth', 'fabric-rustling', ['rustling.ogg'], 'events', .46, 420),
    ('Med/Cloth', 'footsteps-leather-cloth-armor', ['step_cloth[1234].ogg'], 'whole', .25, 200),
    ('Med/Paper', 'various-paper-sound-effects', ['Paper Sound - [123].wav', 'Paper Crushed - [12].wav'], 'one', .55, 200),
    # what makes one gun different from the next: an anvil, thunder, a cannon, a steam engine, a breaker, springs, scissors, ice, fireworks
    ('Anvil/Real', 'hammer-on-anvil', ['forger_0.ogg'], [(.055, .640), (.655, 2.0)], 0, 90),
    ('Anvil/Real', 'blacksmiths-hammer', ['blacksmithhammer.wav'], 'one', .5, 90),
    ('Thunder/Real', 'rain-long-thunder', ['rain-thunder.ogg'], [(22.44, 25.2), (26.0, 28.6), (28.96, 31.8)], 0, 28),
    ('Cannon/Real', 'cannon-fire', ['cannon_fire_0.ogg'], 'one', 1.8, 28),
    ('Steam/Chuff', 'steamboat-engine-sound', ['steamboat_engine.wav'], 'whole', 7, 60),
    ('Steam/Whistle', 'steam-whistle', ['*.wav'], 'whole', 2.2, 200),
    ('Breaker/Real', 'sfx-circuit-breaker', ['*.wav'], 'one', .3, 120),
    ('Spring/Door', 'spring-sounds', ['*.wav'], 'one', .9, 160),
    ('Snip/Real', 'scissors', ['scissors_0.ogg'], [(.125, .28), (.41, .56), (.735, .95)], 0, 500),
    ('Ice/Real', 'ice-breakingshattering', ['*.ogg'], 'one', .7, 200),
    ('Bang/Real', '25-cc0-bang-firework-sfx', ['bang_0[1468].ogg'], 'one', .9, 40),
    ('Ember/Run', 'fire-crackling', ['*.wav'], 'whole', 2.8, 700),
    ('Bolt/Long', 'spaceship-shoting', ['Longshot.wav'], 'one', .5, 60),
    ('Bolt/Doom', 'doomsday-laser-cannon-sound-effect', ['doomsday_laser_cannon_short.wav'], [(1.98, 2.9)], 0, 40),
    ('Med/Gas', 'compressed-gas-leak-sfx', ['Compressed Gas Leak.ogg'], 'whole', 2, 420),
    ('Med/Ball', 'scorchers-foley-sounds', ['shaking_cup_short.wav'], [(.02, .30), (.16, .46), (.30, .60)], 0, 500),
    ('Med/Cap', 'glass-bottle-open-close', ['glass_bottle_open_0.mp3', 'glass_bottle_close.mp3'], 'one', .22, 160),
    ('Med/Cap', 'small-metal-clasp-open-close-switching', ['small_metal_clasp.mp3'], 'one', .2, 200),
    ('Med/Heart', 'heartbeat-single-sound', ['heartbeat.mp3_.flac'], 'one', .5, 30),
    ('Flare/Strike', 'flare-ignition', ['ignition.flac'], 'whole', 1.17, 60),
    ('Flare/Burn', 'fire-crackling', ['fire-1.wav'], 'whole', 2.8, 90),
    # current that has nowhere to go, and the glass it lives in: the PRISM
    ('Arc/Real', 'electricity-game-sound-pack', ['hit.wav', 'shieldhit.wav', 'groundhit.wav'], 'one', .6, 300),
    ('Arc/Real', 'electricity-sound-effects-0', ['spark.wav'], 'one', .5, 300),
    ('Arc/Run', 'electricity-game-sound-pack', ['snaploop.wav'], [(.2, 2.6), (2.3, 4.8)], 0, 180),
    ('Arc/Run', 'electric-buzz', ['buzz_0.ogg'], 'whole', 2.5, 60),
    # what goes on and on
    ('Wind/Real', 'windy-ambient-noise', ['windy_ambiance_0.ogg'], [(6, 17.5), (44, 55.5), (97, 108.5)], 0, 45),
    ('Radio/Burst', 'radio-noise-1', ['radio_noise_loop.wav'], [(k * 3.1 + 1, k * 3.1 + 1.22) for k in range(7)], 0),
    ('Radio/Long', 'radio-noise-1', ['radio_noise_loop.wav'], [(20, 24), (31, 35)], 0),
    ('LiftRun/Real', 'steam-boiler-sound-loop', ['generator_loop.wav'], [(2, 8), (9, 15)], 0),
]


def load(path):
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', str(path), '-f', 'f32le', '-ac', '2', '-ar', str(RATE), '-'], capture_output=True).stdout
    return np.frombuffer(raw, np.float32).reshape(-1, 2).astype(np.float64)


def events(x, drop=26, apart=.05):
    """Where something begins: the level of 2 ms jumps by 9 dB and is within `drop` dB of the loudest."""
    h = RATE // 500
    m = np.abs(x).max(1)
    n = len(m) // h
    db = 20 * np.log10(m[:n * h].reshape(n, h).max(1) + 1e-6)
    top, found = db.max(), []
    for i in range(n):
        before = db[max(0, i - 6):i].min() if i else -120
        if db[i] > top - drop and db[i] - before > 9 and (not found or i - found[-1][0] > apart * 500):
            peak = db[i:i + 10].max()
            start = i
            while start > 0 and i - start < 4 and db[start - 1] > peak - 34:
                start -= 1
            found.append((i, start * h))
    return [s for _, s in found]


def save(path, x):
    path.parent.mkdir(parents=True, exist_ok=True)
    pcm = (np.clip(x, -1, .9999999) * 8388607).astype('<i4')
    body = np.frombuffer(pcm.tobytes(), np.uint8).reshape(-1, 4)[:, :3].tobytes()
    head = b'RIFF' + struct.pack('<I', 36 + len(body)) + b'WAVEfmt ' + struct.pack('<IHHIIHH', 16, 1, 2, RATE, RATE * 6, 6, 24) + b'data' + struct.pack('<I', len(body))
    path.write_bytes(head + body)


def cut(job):
    place, path, how, long, low = job
    x = load(path)
    if len(x) < 200:
        return 0
    x -= x.mean(0)
    if low:
        n = len(x) + RATE // 4
        f = np.fft.rfftfreq(n, 1 / RATE)[:, None]
        x = np.fft.irfft(np.fft.rfft(x, n, axis=0) / (1 + (low / np.maximum(f, 1)) ** 6), n, axis=0)[:len(x)]
    if how == 'whole':
        spans = [(0, min(len(x), int(long * RATE)))]
    elif isinstance(how, list):
        spans = [(int(a * RATE), min(len(x), int(b * RATE))) for a, b in how]
    else:
        starts = events(x) or [0]
        if how == 'one':
            starts = starts[:1]
        ends = starts[1:] + [len(x)]
        spans = [(a, min(b - 48, a + int(long * RATE))) for a, b in zip(starts, ends)]
    name = ''.join(c if c.isalnum() else '_' for c in path.stem)
    made = 0
    for k, (a, b) in enumerate(spans):
        if b - a < .03 * RATE:
            continue
        y = x[max(0, a - 24):b].copy()
        fade = min(len(y) // 3, int(.012 * RATE) if how != 'whole' else int(.02 * RATE))
        y[:24] *= np.linspace(0, 1, 24)[:, None]
        y[-fade:] *= (np.cos(np.linspace(0, np.pi, fade)) * .5 + .5)[:, None]
        top = np.abs(y).max()
        if top < 1e-4:
            continue
        save(OUT / place / f'{name}_{k}.wav', y * .89 / top)
        made += 1
    return made


def main():
    want = set(sys.argv[1:])
    rows = [r for r in SHELF if not want or r[0] in want]
    for place in {r[0] for r in rows}:
        shutil.rmtree(OUT / place, ignore_errors=True)
    jobs = []
    for place, pack, files, how, long, *low in rows:
        have = sorted(p for p in (SUPPLY / pack).iterdir() if any(fnmatch.fnmatch(p.name, f) or p.name == f for f in files))
        if not have:
            print('nothing for', place, 'in', pack)
        jobs += [(place, p, how, long, low[0] if low else 0) for p in have]
    with cf.ThreadPoolExecutor(4) as pool:
        made = list(pool.map(cut, jobs))
    count = {}
    for (place, *_), n in zip(jobs, made):
        count[place] = count.get(place, 0) + n
    print(', '.join(f'{p} {n}' for p, n in sorted(count.items())))


if __name__ == '__main__':
    main()
