// s_ways.cpp: the porters' own way out through the floor, and the wireless on which the distress calls run.
//   kit.sh s_ways             writes both pieces
//   kit.sh s_ways look NAME   writes one piece and takes its pictures
#include "s_look.inl"

static void ringlet(Kit& k, V c, float R, float r, V n = EZ) {  // a ring of round iron, lying in the plane across n
    vector<V> p; Pose f = facing(c, n, std::fabs(n.z) > .9f ? EX : EZ); const int m = k.sides(20); for (int i = 0; i < m; i++) { float a = 2 * PI * i / m; p.push_back(f.out(V(R * std::cos(a), R * std::sin(a), 0))); } k.tube(p, r, k.sides(8), true, 0);
}
static void chequer(Kit& k, V lo, V hi, float z, float step) {  // raised lozenges, as on every plate one walks on
    if (!k.fine()) return; int nx = int((hi.x - lo.x) / step), ny = int((hi.y - lo.y) / step); for (int i = 0; i <= nx; i++) for (int j = 0; j <= ny; j++) { float x = lo.x + (hi.x - lo.x) * (i + .5f) / (nx + 1), y = lo.y + (hi.y - lo.y) * (j + .5f) / (ny + 1); V a = (i + j) & 1 ? V(1.7f, 1.7f, 0) : V(1.7f, -1.7f, 0), s = V(-a.y, a.x, 0) * .3f;
        int b = k.put(V(x, y, z + .05f) - a, EZ, .8f, 0, 0); k.put(V(x, y, z + .4f) + s, EZ, 1, 0, 0); k.put(V(x, y, z + .05f) + a, EZ, .8f, 0, 0); k.put(V(x, y, z + .4f) - s, EZ, 1, 0, 0); k.quad(b, b + 1, b + 2, b + 3); }
}
// Two leaves of cast iron in a frame, flush enough to walk over. The post with the sign stands at -x, whoever opens it kneels at +x.
// One half of the hatch. Its hinge lies at 0, so that it only has to be turned: s = 1 is the right one and carries the lock.
static void leaf(Kit& k, float s) {
    Dice d(43); auto home = k.into(at(-s * 60, 0, -5));
    { Slip slip(k, V(s, 0, 0)); float a = s > 0 ? .9f : -59.4f, b = s > 0 ? 59.4f : -.9f; k.use(STEEL, 0, .9f).box(V(a, -56.4f, .6f), V(b, 56.4f, 3.4f), .5f); chequer(k, V(a + 5, -51, 0), V(b - 5, 51, 0), 3.4f, 6.4f); k.use(IRON, 0, .8f); for (float y : {-38.f, 38.f}) { k.box(V(s * 46, y - 6, 3.3f), V(s * 60, y + 6, 4.6f), .4f); k.rod(V(s * 60, y - 9, 5.0f), V(s * 60, y + 9, 5.0f), 1.9f, k.sides(12), .3f); if (k.fine()) for (float x : {49.f, 54.f}) for (float t : {-3.4f, 3.4f}) stud(k, V(s * x, y + t, 4.6f), EZ, .9f); }
        k.use(PAINT, BLACK, .9f).box(V(s * 30 - 8, -48, 3.2f), V(s * 30 + 8, -32, 3.55f), .1f); k.use(STEEL, 0, .5f); ringlet(k, V(s * 30, -40, 4.5f), 5.6f, .95f); k.box(V(s * 30 - 7.4f, -41.8f, 3.4f), V(s * 30 - 4.2f, -38.2f, 5.6f), .5f); }
    if (s > 0) {
    // the lock over the joint
    k.use(IRON, 0, .7f).box(V(-7.5f, 30, 3.2f), V(7.5f, 45, 6.2f), .7f); if (k.fine()) for (float x : {-5.4f, 5.4f}) for (float y : {32.4f, 42.6f}) stud(k, V(x, y, 6.2f), EZ, .9f); { auto h = k.into(at(0, 37.5f, 6.2f)); k.use(BRASS, 0, .35f).lathe({{0, .5f}, {3.2f, .5f}, {3.5f, 0}}, k.sides(20), .1f); k.use(PAINT, BLACK, .4f); k.lathe({{0, .62f}, {.85f, .62f}, {.85f, .4f}}, k.sides(12)); k.box(V(-.36f, -2.1f, .4f), V(.36f, 0, .62f), 0); }
    }
    k.use(PAINT, BONE, .75f); words(k, s > 0 ? "PORTERS" : "ONLY", facing(V(s > 0 ? 32.f : -33.f, 3, 3.75f), EZ, -EX), 8.5f, 1, 0, true); (void)d;
    k.use(IRON, 0, .85f); for (float y : {-30.f, 30.f}) k.box(V(s * 30 - 26, y - 2.4f, -1.6f), V(s * 30 + 26, y + 2.4f, .6f), .3f);          // ribs, seen when it stands open
}
static void leaf_a(Kit& k) { leaf(k, 1); }
static void leaf_b(Kit& k) { leaf(k, -1); }
static void hatch(Kit& k) {
    Dice d(41); k.use(IRON, 0, .85f); for (float s : {-1.f, 1.f}) { k.box(V(-66, s * 57 - (s > 0 ? 0 : 6), -3), V(66, s * 57 + (s > 0 ? 6 : 0), 4.6f), .8f); k.box(V(s * 60 - (s > 0 ? 0 : 6), -57, -3), V(s * 60 + (s > 0 ? 6 : 0), 57, 4.6f), .8f); }
    if (k.fine()) for (float x : {-52.f, -18.f, 18.f, 52.f}) for (float s : {-1.f, 1.f}) hex(k, V(x, s * 60, 4.6f), EZ, 2.8f, 1.5f, 1.8f);
    k.use(PAINT, BLACK, 1).box(V(-60, -57, -3), V(60, 57, .35f), 0);                                     // the dark below, and the ladder that comes up out of it
    k.use(IRON, 0, .8f); for (float s : {-1.f, 1.f}) k.box(V(s * 21 - 2, 47, .3f), V(s * 21 + 2, 50, 3.2f), .3f); k.rod(V(-20, 48.5f, 1.7f), V(20, 48.5f, 1.7f), 1.1f, 8, 0, 0);
    k.use(PAINT, OCHRE, .85f); for (int i = 0; i < 9; i++) for (float s : {-1.f, 1.f}) { float y = -54 + i * 12.6f; if (d.odds(.15f)) continue; paint(k, s > 0 ? Ring{{61, y}, {65.4f, y + 4}, {65.4f, y + 9.6f}, {61, y + 5.6f}} : Ring{{-65.4f, y + 4}, {-61, y}, {-61, y + 5.6f}, {-65.4f, y + 9.6f}}, 4.7f); }
    // the post
    k.use(IRON, 0, .8f).box(V(-88, -11, -2), V(-68, 11, 1.6f), .4f); if (k.fine()) for (float x : {-85.f, -71.f}) for (float y : {-8.f, 8.f}) hex(k, V(x, y, 1.6f), EZ, 2.4f, 1.3f, 1.8f); k.use(PAINT, BOTTLE, .8f).box(V(-81, -3, 1.6f), V(-75, 3, 142), .6f);
    sign(k, facing(V(-74.4f, 0, 116), EX), 47, 27, WHITE, RED, {"PORTERS WAY", "KEY ONLY"}, 5.4f, 1, .5f); k.use(IRON, 0, .7f); for (float z : {106.f, 126.f}) k.box(V(-82, -5, z - 1), V(-74, 5, z + 1), .3f);
    { auto h = k.into(at(-78, 0, 142)); k.use(IRON, 0, .7f).lathe({{0, 0}, {6.2f, 0}, {6.2f, 2.2f}, {5.2f, 3.0f}, {0, 3.0f}}, k.sides(20), .3f); k.use(BULB, RED, .1f).lathe({{4.0f, 3.0f}, {4.4f, 6}, {3.8f, 10}, {2.0f, 12.2f}, {0, 12.8f}}, k.sides(20), .4f); k.use(IRON, 0, .7f); if (k.level < 2) { for (int i = 0; i < 4; i++) { float a = PI / 4 + i * PI / 2; V o(std::cos(a), std::sin(a), 0); k.tube({o * 5.4f + EZ * 2.6f, o * 5.4f + EZ * 9.0f, o * 3.6f + EZ * 13.4f, EZ * 14.6f}, .42f, 6, false, 0); } ringlet(k, EZ * 6.4f, 5.4f, .4f); } }
    k.use(RUBBER, 0, .6f); k.tube({V(-80.5f, 3.4f, 141), V(-80.8f, 4.0f, 80), V(-80.5f, 3.8f, 20), V(-84, 8, 2.6f), V(-96, 16, 1.2f)}, .8f, 8, false, 1);
}
// A wireless in an oak cabinet, its aerial, and a handset somebody left hanging. Front towards +x.
static void relay(Kit& k) {
    Dice d(77); k.use(IRON, 0, .7f); for (float x : {-19.f, 19.f}) for (float y : {-34.f, 34.f}) { k.box(V(x - 2, y - 2, 0), V(x + 2, y + 2, 62), .3f); k.box(V(x - 4, y - 4, 0), V(x + 4, y + 4, 1.2f), .3f); } for (float z : {14.f, 58.f}) { for (float x : {-19.f, 19.f}) k.box(V(x - 1.5f, -34, z - 1.5f), V(x + 1.5f, 34, z + 1.5f), .3f); for (float y : {-34.f, 34.f}) k.box(V(-19, y - 1.5f, z - 1.5f), V(19, y + 1.5f, z + 1.5f), .3f); }
    k.use(PINE, 0, .9f).box(V(-20, -35, 15.6f), V(20, 35, 17.8f), .3f);
    // accumulators below: they are what keeps it alive
    for (int i = 0; i < 3; i++) { float y = -22 + i * 22.f; Slip s(k, V(0, y, 0)); k.use(RUBBER, 0, .8f).box(V(-13, y - 9, 17.8f), V(13, y + 9, 38), .8f); k.use(BRASS, 0, .5f); for (float t : {-5.f, 5.f}) { auto h = k.into(at(6, y + t, 38)); k.lathe({{0, 3.4f}, {1.3f, 3.4f}, {1.5f, 0}}, k.sides(12), .2f); } k.use(PAINT, OCHRE, .8f); if (k.level < 2) paint(k, Ring{{-9, y - 7}, {-4, y - 7}, {-4, y + 7}, {-9, y + 7}}, 38.1f); }
    k.use(RUBBER, 0, .6f); k.tube({V(6, -27, 41), V(8, -30, 50), V(2, -31, 60), V(-10, -30, 66)}, .8f, 8, false, 1); k.tube({V(6, 27, 41), V(9, 31, 52), V(0, 30, 62), V(-10, 26, 66)}, .8f, 8, false, 1); for (float y : {-11.f, 11.f}) k.tube({V(6, y - 6, 41), V(7, y, 43.4f), V(6, y + 6, 41)}, .8f, 8, false, 1);
    // the cabinet
    k.use(OAK, 0, .6f).box(V(-22, -40, 62), V(22, 40, 65), .7f); k.box(V(-20, -38, 65), V(-17, 38, 126), .4f); for (float s : {-1.f, 1.f}) k.prism({{-20, 65}, {21, 65}, {21, 92}, {13, 126}, {-20, 126}}, 0, 0, 0); for (float s : {-1.f, 1.f}) { auto h = k.into(axes(V(0, s * 38 - (s > 0 ? 3 : 0), 0), EX, EZ, -EY)); k.prism({{-20, 65}, {21, 65}, {21, 92}, {13, 126}, {-20, 126}}, -3, 0, .4f); } k.box(V(-21, -39.4f, 126), V(15, 39.4f, 129), .7f);
    const V u = unit(V(-8, 0, 34)), n = cross(EY, u) * (cross(EY, u).x > 0 ? 1.f : -1.f); auto on = [&](float y, float t) { return V(20.4f, y, 92) + u * t; };    // the sloping face: t runs up along it
    { Pose f; f.m[0] = EY; f.m[1] = u; f.m[2] = cross(EY, u); f.t = on(0, 0); if (f.m[2].x < 0) { f.m[0] = -EY; f.m[2] = cross(f.m[0], u); } auto h = k.into(f); k.use(PAINT, BLACK, .5f).box(V(-35, 0, -1.4f), V(35, 34.6f, 0), .3f);
      k.use(LINEN, 0, .7f); k.lathe({{0, .3f}, {.1f, .3f}}, 3); { auto g = k.into(at(-19, 17.4f, 0)); k.use(LINEN, 0, .8f).lathe({{0, .5f}, {11, .5f}, {11.4f, 0}}, k.sides(28), .2f); k.use(BRASS, 0, .55f); k.lathe({{11.2f, 0}, {11.2f, 1.3f}, {13.2f, 1.3f}, {13.6f, 0}}, k.sides(32), .2f); if (k.level < 2) for (int i = -2; i <= 2; i++) { float x = i * 4.2f, l = std::sqrt(11.2f * 11.2f - x * x); k.box(V(x - .5f, -l, .5f), V(x + .5f, l, 1.2f), .1f); } if (k.fine()) for (int i = 0; i < 6; i++) { float a = i * PI / 3 + .3f; stud(k, V(12.4f * std::cos(a), 12.4f * std::sin(a), 1.3f), EZ, .5f); } }
      // the dial, lit from behind
      k.use(BULB, ORANGE, .1f).box(V(1, 17, .1f), V(33, 30, .35f), 0); k.use(BRASS, 0, .4f); for (float y : {16.f, 30.6f}) k.box(V(0, y - .6f, 0), V(34, y + .6f, 1.2f), .2f); for (float x : {.4f, 33.6f}) k.box(V(x - .6f, 16, 0), V(x + .6f, 31, 1.2f), .2f); k.use(PAINT, BLACK, .2f); if (k.level < 2) for (int i = 0; i < 25; i++) { float x = 3 + i * 1.17f, l = i % 5 ? 1.6f : 3.4f; k.box(V(x - .09f, 28.4f - l, .36f), V(x + .09f, 28.4f, .42f), 0); } k.use(PAINT, RED, .1f).box(V(12.2f, 17.6f, .42f), V(12.6f, 29.4f, .5f), 0);
      for (int i = 0; i < 4; i++) { auto g = k.into(at(5 + i * 8.2f, 8, 0)); float r = i == 1 ? 3.3f : 2.3f; k.use(RUBBER, 0, .4f).lathe({{0, 3.2f}, {r * .8f, 3.2f}, {r, 2.4f}, {r * 1.04f, .6f}, {r * 1.2f, 0}}, k.sides(24), .2f); k.use(PAINT, BONE, .3f); if (k.level < 2) { float a = d(-2, 2); V o(std::cos(a), std::sin(a), 0), s(-o.y, o.x, 0); int b = k.put(o * .5f - s * .16f + EZ * 3.25f, EZ, 0, 0, 0); k.put(o * .5f + s * .16f + EZ * 3.25f, EZ, 0, 0, 0); k.put(o * r * .76f + s * .16f + EZ * 3.25f, EZ, 0, 0, 0); k.put(o * r * .76f - s * .16f + EZ * 3.25f, EZ, 0, 0, 0); k.quad(b, b + 3, b + 2, b + 1); } } }
    k.use(OAK, 0, .6f).box(V(17.6f, -35, 65), V(20.4f, 35, 91), .4f); sign(k, facing(V(20.6f, 0, 78), EX), 40, 13, CREAM, NAVY, {"WIRE ROOM", "DISTRESS ONLY"}, 3.4f, 1, .35f); (void)n;
    // the handset on its hook, left hanging
    k.use(BRASS, 0, .5f); k.tube({V(6, 38, 100), V(6, 43, 100), V(6, 44.5f, 103)}, .8f, 8, false, 1); k.tube({V(-2, 38, 100), V(-2, 43, 100), V(-2, 44.5f, 103)}, .8f, 8, false, 1); k.use(RUBBER, 0, .5f); { vector<V> c; for (int i = 0; i <= 90; i++) { float t = i / 90.f, a = t * 40; V b(4 + 3 * std::sin(t * 3), 43 + 4 * t, 98 - 52 * t); c.push_back(k.level < 2 ? b + V(std::cos(a), std::sin(a), 0) * 1.0f : b); if (k.level && i % 3 && i < 90) c.pop_back(); } k.tube(c, .34f, 6, false, 0); V a(7, 47, 46), b(9, 48, 28); k.tube({a, mix(a, b, .5f) + V(1.6f, .6f, 0), b}, 1.4f, k.sides(12), false, 1); for (V p : {a, b}) { auto h = k.into(aim(p, unit(V(-1, .1f, 0)), EZ)); k.lathe({{0, -2}, {2.6f, -2}, {3.2f, -.6f}, {3.4f, 2.4f}, {2.6f, 3.2f}, {0, 2.2f}}, k.sides(20), .3f); } }
    // the aerial: a frame of oak with copper wire round it, turned towards somebody who does not answer any more
    { auto h = k.into(at(-6, -8, 129) * turn(V(0, 0, 0), 24)); k.use(BRASS, 0, .5f).lathe({{0, 3}, {4.5f, 3}, {6, 1.6f}, {6, 0}}, k.sides(20), .3f); k.use(OAK, 0, .5f); k.rod(V(0, 0, 2), V(0, 0, 66), 1.3f, k.sides(10), .2f); k.box(V(-1, -29, 35), V(1, 29, 38), .3f); k.use(COPPER, 0, .35f); const int loops = k.level == 0 ? 7 : k.level == 1 ? 4 : 2; for (int i = 0; i < loops; i++) { float x = -2.4f + 4.8f * (loops > 1 ? float(i) / (loops - 1) : .5f), r = 28.5f; k.tube({V(x, 0, 36.5f + r), V(x, r, 36.5f), V(x, 0, 36.5f - r), V(x, -r, 36.5f)}, .22f, 6, true, 0); } k.use(RUBBER, 0, .4f); for (V p : {V(0, 0, 65), V(0, 28.5f, 36.5f), V(0, 0, 8), V(0, -28.5f, 36.5f)}) k.box(p - V(3.4f, 1.2f, 1.2f), p + V(3.4f, 1.2f, 1.2f), .3f); }
}

int main(int argc, char** argv) {
    Bench make_(argc, argv);
    make_("s_hatch", hatch, "floor hatch of the porters, 132 by 126, sign and red lamp at -x", {{{V(210, -150, 170), V(-20, 0, 40), 62}, 1000, 800, false}, {{V(70, 60, 78), V(-4, 6, 0), 60}, 900, 700, false}});
    make_("s_hatchleaf_a", leaf_a, "right half of the porters' hatch with the lock, hinge at 0, lies towards -x", {{{V(-150, -120, 120), V(-30, 0, 0), 50}, 800, 700, false}});
    make_("s_hatchleaf_b", leaf_b, "left half of the porters' hatch, hinge at 0, lies towards +x", {});
    make_("s_relay", relay, "wireless on a stand, front towards +x, 200 high with its aerial", {{{V(210, -120, 170), V(0, 0, 92), 58}, 900, 1000, false}, {{V(90, 20, 132), V(6, 4, 104), 52}, 900, 700, false}});
}
