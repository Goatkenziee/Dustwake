# Changelog

## In work: "Saint Cecilia" (branch `claude/hospital-chain-crews`)

Written and tested on our own bench (`Bench/`), **not yet compiled or played in Unreal**.

**The run**
- Hospital and warehouse as a playable map: 60 furnished rooms, light calculated by our own tool, six gates, four loud ways out that wake in two pairs (coal hoist, ropeway, paternoster, goods lift), a winter graveyard outside.
- A raid lasts 26 minutes: own corner first, two ways out after seven minutes, the other two after thirteen, bells after eighteen.
- Six crews of three. The computer's couriers walk, loot, share, fight, heal each other, run when they are losing, and leave.
- Two new machines: the KETTLE, a drum in a cage of hoops that rolls over people, and the DIAPASON, an organ pipe on three legs that shoots one note at where somebody is going to be. A calm start: the crew lines up in front of its gate, everybody says ready, then it begins.
- Twelve typed letters tell the story of Cecilia, each one is the task of a raid. Contracts of the street stay.
- Things have names, worth and weight; furniture is searched; the fallen leave their bag.
- Health, plate and breath are three separate things. Seven kinds of medicine with visible hands, going down, stopping the blood, getting up.

- A quiet way out: two hatches in the floor, a porter's key, four seconds, nobody comes. One small thing is sewn into the coat and survives.
- A bell on the wrist says "no harm". Crews may ring back and keep the peace, and some lie.

**Guns**
- Six new ones: RIPSAW-9, TOCSIN, LITANY, PRISM, VIGIL (lever rifle), HARROW (steam machine gun). All thirteen painted at 4096, each with moving parts.
- Real flying rounds, checked against the picture the shooter saw. Damage works at every distance inside a gun's reach.
- Accuracy that tells the truth: the crosshair is exactly the cone. Recoil, spread and visible kick are three separate systems.
- Every gun has its own recordings, its own speed and its own weight in the hand. The copper guns burn green.
- Armoury with twelve parts, shooting range.

**The live chain**
- Bites whatever it hits within 22 metres: walls, ceilings, floors, ledges, guards, friends, strangers, boxes and 439 pieces of loose furniture. The winch lifts its owner over beds and belts.
- Torn out things can be held as a shield or hurled. Gas bottles explode.
- X held: one hangs there, with a free hand for the gun. Space leaps off.

**Movement**
- Slide, vault, climb, leap out of a slide, roll, gun on the back. Breath, weight, falls, noise. Nobody brakes in mid-air.

**Machines**
- The Vielle, a hunter with her own body, gait and voice. Guards do not know at once what they see. Flinching, limping, falling.

**Sound**
- New player with places, walls, doors and rooms; 764 takes made from real recordings.

**Fixed**
- Eight of the nine open defects of the audit at `8816032`, see `DEVELOPMENT_ROADMAP.md`.
- After six minutes the screen called the lifts SHUT although they worked.

**Tools**
- `Bench/`: compile, test and rehearse the import without Unreal. `Package/`: two downloads and one double-click for the owner's PC. A browser preview.

## M3, 22 December 2026
- First-person gun sits further from the eye.

## M2, 22 December 2026
- New courier, Hosts, Stokers, two walking bells, seven guns and first-person arms, sculpted with our own tools.
- Gun table with recoil, spread, falloff, zoom and reload times. CINDER fires three-round bursts.
- Carillon: three-stroke peal, ground shockwave to jump over, weak spots at mouth and lamp.
- Fixed: guns without spread or falloff, quiet rescues counted as kills.

## M1, 22 December 2026
- New ground, wall and sky materials, sun, fog, perimeter wall and ruined skyline for the street.
- `check.ps1` runs the scripted tests side by side and verifies the picture size.

## Before
Milestones up to Reclaim (`8816032`) are described in `Docs/History`.
