// surfaces.inl: what the building is made of. Layer a is the skin (tile, paint), layer b is what shows where it has come off.
// Sizes are the real width of one texture in metres. A tint is the average colour the layer should end up with (linear);
// keep says how much of the scan's own colour stays. The same table feeds the preview and the Unreal materials.
#pragma once
struct Surface { const char* name; const char* a; float sa; V ta; float ka; int turn; const char* b; float sb; V tb; float kb; float gloss; };
enum { TILE_GREEN, TILE_WHITE, TILE_TEAL, PAINT_CREAM, PAINT_GREEN, PAINT_BLUE, PLASTER, BRICK_WHITE, BRICK_RED, BRICK_WORKS, CHECK, TERRAZZO, LINO, QUARRY, FLOOR_WHITE, CONCRETE, SCREED, CEILING, ROOF_IRON, WALL_IRON, CONCRETE_WALL, MARBLE, SNOW, FOAM, BOARDS, YARD, SURFACES };
static const Surface SURF[SURFACES] = {
    {"TileGreen", "long_white_tiles", 1.45f, V(.070f, .150f, .098f), .06f, 1, "worn_plaster_wall", 1.8f, V(.27f, .25f, .21f), 1, 1.f},
    {"TileWhite", "long_white_tiles", 1.45f, V(.54f, .54f, .47f), .5f, 1, "worn_plaster_wall", 1.8f, V(.30f, .28f, .24f), 1, 1.f},
    {"TileTeal", "rounded_square_tiled_wall", 2.0f, V(.115f, .235f, .235f), .15f, 0, "grey_plaster_03", 1.2f, V(.24f, .23f, .20f), .6f, 1.1f},
    {"PaintCream", "peeling_painted_wall", 1.8f, V(.46f, .39f, .255f), .12f, 0, "damaged_plaster", 1.85f, V(.37f, .31f, .25f), .9f, 1.f},
    {"PaintGreen", "peeling_painted_wall", 1.8f, V(.235f, .315f, .225f), .12f, 0, "worn_plaster_wall", 1.8f, V(.33f, .31f, .26f), 1, 1.f},
    {"PaintBlue", "peeling_painted_wall", 1.8f, V(.27f, .37f, .40f), .12f, 0, "damaged_plaster", 1.85f, V(.38f, .33f, .27f), .9f, 1.f},
    {"Plaster", "grey_plaster_03", 1.6f, V(.40f, .37f, .31f), .6f, 0, "damaged_plaster", 1.85f, V(.35f, .28f, .22f), 1, 1.f},
    {"BrickWhite", "painted_brick", 1.8f, V(.47f, .45f, .38f), .08f, 0, "large_red_bricks", 2.0f, V(.26f, .13f, .085f), 1, 1.f},
    {"BrickRed", "large_red_bricks", 2.0f, V(.20f, .098f, .066f), .85f, 0, "worn_plaster_wall", 1.8f, V(.22f, .19f, .16f), 1, 1.f},
    {"BrickWorks", "factory_brick", 1.5f, V(.19f, .135f, .10f), .9f, 0, "worn_plaster_wall", 1.8f, V(.24f, .22f, .19f), 1, 1.f},
    {"Check", "floor_tiles_06", 1.75f, V(.20f, .185f, .165f), .75f, 0, "damaged_concrete_floor", 2.6f, V(.105f, .092f, .075f), .8f, .72f},
    {"Terrazzo", "terrazzo_tiles", 2.0f, V(.26f, .225f, .185f), .4f, 0, "damaged_concrete_floor", 2.6f, V(.12f, .105f, .085f), .8f, .8f},
    {"Lino", "old_linoleum_flooring_01", 2.0f, V(.115f, .085f, .05f), .7f, 0, "damaged_concrete_floor", 2.6f, V(.12f, .10f, .08f), .8f, .8f},
    {"Quarry", "dirty_tiles", 2.26f, V(.115f, .045f, .028f), 1, 0, "damaged_concrete_floor", 2.6f, V(.11f, .095f, .08f), .8f, .8f},
    {"FloorWhite", "interior_tiles", 1.5f, V(.36f, .345f, .30f), .5f, 0, "damaged_concrete_floor", 2.6f, V(.13f, .115f, .095f), .8f, .8f},
    {"Concrete", "hangar_concrete_floor", 3.0f, V(.115f, .108f, .098f), .5f, 0, "garage_floor", 1.9f, V(.17f, .15f, .125f), 1, .9f},
    {"Screed", "concrete_floor_painted", 3.0f, V(.12f, .112f, .095f), .8f, 0, "damaged_concrete_floor", 2.6f, V(.12f, .10f, .08f), .8f, .9f},
    {"Ceiling", "painted_plaster_wall", 2.0f, V(.44f, .40f, .32f), .3f, 0, "worn_plaster_wall", 1.8f, V(.28f, .25f, .21f), 1, 1.f},
    {"RoofIron", "worn_corrugated_iron", 1.8f, V(.145f, .132f, .122f), 1, 0, "rusty_metal_04", 2.0f, V(.13f, .06f, .035f), 1, 1.f},
    {"WallIron", "factory_wall", 3.0f, V(.13f, .165f, .115f), .75f, 0, "rusty_metal_04", 2.0f, V(.14f, .065f, .04f), 1, 1.f},
    {"ConcreteWall", "concrete_wall_008", 2.7f, V(.235f, .22f, .185f), .7f, 0, "rebar_reinforced_concrete", 2.0f, V(.16f, .14f, .12f), .15f, 1.f},
    {"Marble", "painted_plaster_wall", 2.4f, V(.34f, .32f, .275f), .3f, 0, "damaged_concrete_floor", 2.6f, V(.15f, .135f, .115f), .6f, .5f},
    {"Snow", "grey_plaster_03", 2.4f, V(.74f, .78f, .84f), .05f, 0, "damaged_concrete_floor", 2.6f, V(.11f, .10f, .09f), .8f, 1.f},
    {"Foam", "linoleum_brown", 1.2f, V(.055f, .052f, .05f), .1f, 0, "damaged_plaster", 1.85f, V(.2f, .17f, .14f), 1, 1.f},
    {"Boards", "rusty_metal_sheet", 2.0f, V(.12f, .075f, .042f), .3f, 0, "damaged_concrete_floor", 2.6f, V(.10f, .08f, .06f), .8f, 1.f},
    {"Yard", "damaged_concrete_floor", 3.0f, V(.12f, .11f, .10f), .8f, 0, "grey_plaster_03", 2.4f, V(.74f, .78f, .84f), .05f, 1.f},
};
