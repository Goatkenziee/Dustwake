# DUSTWAKE: art direction

Dystopian, heavy, believable, and ours. The feel to match is ARC Raiders (weight, distance, machines you hear before you see). Nothing is copied from it: no shapes, names, sounds or marks.

## The world in one breath

The hospital of Saint Cecilia took people's voices out, kept them in glass and sent them through brass tubes into a warehouse the size of a cathedral. When the staff left, the voices taught themselves to sing: that was the Choir, machines built from instruments and hospital equipment. The minds of the people they took still sit there in jars. Couriers of a dead postal service go in, bring minds home, and take whatever else still works.

The place itself is a real building first and a nightmare second: glazed tile, peeling cream paint, chequered floors, iron beds, snow light through tall windows, one tube lamp in three still working. The full plan is in `LEVEL_SAINT_CECILIA.md`.

So every made thing belongs to one of two families.

| | The couriers | The Choir |
|---|---|---|
| Built from | Guns, rail and post office iron: milled steel, cast bronze, enamel, copper, glass, leather, wire | Musical instruments: bells, organ pipes, strings, reeds, bellows, black lacquer, ivory keys |
| Made to | Be repaired with a spanner in the rain | Perform |
| Light | Amber glass, green copper fire, red chain voltage | Cold white faces, ember throats |
| Moves | Heavy, human, tired | In time. Always slightly too exact |

Colours: black iron, dusty bone, brick, dead olive. Accents are small and mean something: **amber** = friendly light and powder, **verdigris green** = the copper guns, **red** = chain voltage and danger, **cold white** = the Choir is looking. Nothing else is saturated.

## What separates this from a toy

1. Silhouette first. Readable at 64 pixels, no two alike.
2. Real proportions. Rifle receiver 6 to 7 cm tall, barrel 1.7 to 2.2 cm, magazine 2.3 cm wide, grip 3 x 5 x 10 cm raked 17 to 25 degrees.
3. Every piece has a job. Where does the bolt go, what pushes it, where is the catch, which pin comes out first? If you cannot answer, remove it or finish it.
4. Edges have a maker. Machined 0.3 to 0.5 mm chamfers, castings 1.5 to 3 mm radii with a parting line, pressed sheet with bend radii and spot welds. Never one soft bevel everywhere.
5. Value before colour: 70 % dark, 25 % middle, 5 % bright. Large glossy or saturated areas read as plastic.
6. Surfaces are layered: tool marks, then coating, then wear where hands and metal really touch, then dirt where nothing reaches, then one repair. Roughness is never even.
7. Small truth: roll marks, serials, proof stamps, selector letters with paint left in them, stencils, scratched tallies, tape, wire, ration seals.
8. The player looks at the back and the top of the gun all day. That is where the most work goes.

## Signature: the light in the glass

Every courier gun carries a **witness**: a finger-thick glass tube set in the receiver, facing the shooter. It holds light. It drains with every shot, and fills when a fresh magazine seats. No number on screen is needed to know what is left. Amber in the powder guns, green in the copper ones.

## The seven guns

| Gun | Role | The one thing people remember |
|---|---|---|
| **CINDER** | Three-round burst rifle | The *firebox*: a louvred steel jacket round the chamber. It ticks, glows through the slots and vents after each burst. Heat-blued and straw-coloured steel around it |
| **VESPERS** | Pump shotgun | One wide *organ pipe* over two magazine tubes, cut mouth and lip at the muzzle. Side saddle of brass shells. The pump is wrapped in tram-strap leather. Slab-sided receiver with an open carrier: you see the next shell |
| **KNELL** | Bolt-action sniper | A *tuning fork* muzzle brake, two long steel tines that ring after the shot. Fluted barrel, straight-pull bolt with a turned handle, a proper scope with depth, folding bipod |
| **TIMMY II** | The house gun, drum-fed carbine | Finned barrel, front grip, *glass-faced drum* with the rounds visible inside. Under the barrel a bank of copper coils clips on: then it fires green |
| **WREN** | Light carbine everyone starts with | Slim, quick, folding wire stock, a *bird-bone* skeleton handguard. Postal enamel on one side plate only, chipped to steel |
| **RUSH-9** | Very fast submachine gun | *Helical glass magazine* lying on top of the receiver. The brass spirals toward you as it empties. Sight sits on a raised bridge over it |
| **OXIDE** | Heavy green-blast gun | The *verdigris chamber*: a glass cylinder between two eaten copper electrodes, wound with coil. Copper burns green. The shot leaves a green line in the air that hangs for half a second. After it, six copper vents snap open and breathe out |

Family marks: cast bronze trigger guards, one enamel plate, round-headed slotted screws with paint witness lines, serials beginning P-. No scroll work, no cartoon badges, no oversized ornaments.

## The chain

The courier's hook is a **live chain**. A cast bronze winch the size of a fist sits on the left forearm. Its mouth holds a folded three-claw grapnel with copper teeth. The chain is blackened steel, 6 mm wire in 42 mm links, with bare copper braid woven through. When it runs, **red voltage** crawls along it: thin branching arcs that jump from link to link and to anything close, brightest where the claw bites. A red glass fuse on the winch shows when it is ready.

Sound: a flat bang, the chain screaming off the drum, a wet electric snap as it bites, the ratchet winding you in with a rising hum, claws letting go.

## The Vielle

The building's hunter. A vielle is a hurdy-gurdy: a wheel that rubs strings until they scream.

- About 1.5 m at the shoulder, 2.4 m long, narrow. A cracked black-lacquered sound box, waisted like a cello and carried low, between four long backward-bending legs that end in steel spikes.
- Standing in the open chest: a steel **wheel** 90 cm across, edge set with hooked saw teeth, white with rosin dust. Six piano wires run over it, up a long neck with tuning pegs for vertebrae.
- The head is a cracked porcelain doll face, too small, slightly turned. One red filament behind one eye.
- Two thin, almost human arms fold back to a **crank** on its flank. *It winds itself.* Slowly while it looks for you. Frantically when it has found you.
- It plays a nursery tune. When it notices something, the tune stops in the middle. Nothing. Then the wheel starts to climb.
- It kills up close by driving the wheel into you, and spits a fan of teeth at short range.
- Every string you cut takes one voice out of the scream and some speed out of the legs. The crank hub is the real weak spot, open only while it winds.

## Badges

A community is a Post, and its badge is who you are: a die-struck enamel badge, 5 cm, worn on the left shoulder plate and the pack flap, shown on the name tag. Shape, symbol, two enamel colours, a rim motto. A fallen courier drops theirs. Bring it back to their Post, or keep it.

## How things are made

Sculpt as a signed distance field in `Art/Milestone1/Atelier`. Reduce to a game mesh, unwrap, bake the sculpt into 4K maps (normal, occlusion, roughness, metal), paint in layers, import as ordinary Unreal meshes, textures and materials. Scanned CC0 material may be used as a base. Every source is listed in `ASSET_MANIFEST.md`.

Budgets on the target PC (4 GB card, 1080p): gun in first person 70k triangles and one 4K set, same gun on someone else 18k / 5k, Vielle 60k / 18k / 6k, chain link 180.
