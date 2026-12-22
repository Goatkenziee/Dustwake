// h_ward.cpp: trolleys, drip stand, ward screen, cubicle curtains on their rail.
//   kit.sh h_ward [only=curtain+rail] [spp=8] [nolook] [tell]
#include "h_common.inl"

// ------------------------------------------------------------------------------------------------ the trolley
// Head towards +x, 200 long, 58 wide, pad at 82. Origin on the floor in the middle.
static float sq(float a) { return a * a; }
static float litter(V p) { float d = Box(p - V(-32, 0, 77.1f - 1.4f * sat(1 - sq((p.x + 32) / 64)) * sat(1 - sq(p.y / 26))), V(66, 26.5f, 4.4f), 2.5f); V q = p - V(35, 0, 74); float a = 17 * PI / 180; V r(q.x * std::cos(a) + q.z * std::sin(a), q.y, -q.x * std::sin(a) + q.z * std::cos(a)); d = min(d, Box(r - V(30, 0, 3.5f - 1.1f * sat(1 - sq((r.x - 30) / 29)) * sat(1 - sq(p.y / 26))), V(30, 26.5f, 4.4f), 2.5f)); for (int s : {-1, 1}) d = min(d, Cap(p, V(-98, s * 28.2f, 71.5f), V(98, s * 28.2f, 71.5f), 1.7f)); return min(d, p.z); }
static void side_rail(Kit& k) {  // hangs or stands on the x axis, 124 long
    k.use(CHROME, 0, .45f).tube(bend({V(-60, 0, 0), V(-60, 0, 29), V(60, 0, 29), V(60, 0, 0)}, 7, k.steps(4)), 1.1f, 10); k.rod(V(-60, 0, 14.5f), V(60, 0, 14.5f), .7f, 8, 0, 0); for (float x : {-36.f, -12.f, 12.f, 36.f}) k.rod(V(x, 0, 14.5f), V(x, 0, 28.6f), .6f, 7, 0, 0); k.use(IRON, 0, .5f); for (float x : {-60.f, 60.f}) { auto h = k.into(axes(V(x, 0, 0), Y, Z, X)); k.lathe({{0, -2.2f}, {2, -2.2f}, {2, 2.2f}, {0, 2.2f}}, 14, .15f); }
}
static void gurney(Kit& k, bool wrecked, const Drape* sheet) {
    const int L = k.level; auto cream = [&](float g = .55f) { k.use(PAINT, wrecked ? GREY : CREAM, g); };
    for (int x : {-1, 1}) for (int y : {-1, 1}) { { auto h = k.into(at(x * 76.f, y * 20.f, 0)); castor(k, 7.6f, 3.0f, 21, x * 70.f + y * 38.f + (wrecked && x > 0 ? 95.f : 0)); } cream(); k.tube(bend({V(x * 76.f, y * 20.f, 19), V(x * 76.f, y * 20.f, 31), V(x * 82.f, y * 24.f, 52), V(x * 82.f, y * 24.f, 68)}, 9, k.steps(4)), 1.6f, 11); { auto h = k.into(at(x * 76.f, y * 20.f, 19)); k.lathe({{0, -1}, {2.4f, -1}, {2.4f, 2}, {1.6f, 2.6f}}, 14, .15f); } }
    cream(); k.tube(bend({V(0, -20, 28), V(76, -20, 28), V(76, 20, 28), V(-76, 20, 28), V(-76, -20, 28), V(0, -20, 28)}, 5, k.steps(4)), 1.3f, 9); for (float x : {-38.f, 0.f, 38.f}) k.rod(V(x, -20, 28), V(x, 20, 28), .9f, 8, 0, 0); { k.use(MESH, 0, .7f); auto h = k.into(at(0, 0, 28.4f)); k.face(V(-75, -19.4f, 0), V(75, -19.4f, 0), V(75, 19.4f, 0), V(-75, 19.4f, 0), true); }
    cream(); k.tube(bend({V(0, -24, 68), V(84, -24, 68), V(84, 24, 68), V(-84, 24, 68), V(-84, -24, 68), V(0, -24, 68)}, 6, k.steps(4)), 1.5f, 10); k.use(STEEL, 0, .6f); for (int s : {-1, 1}) { k.rod(V(-80, s * 23.f, 34), V(80, s * 23.f, 65), .55f, 6, 0, 0); k.rod(V(80, s * 23.f, 34), V(-80, s * 23.f, 65), .55f, 6, 0, 0); k.bolt(V(0, s * 23.6f, 49.5f), Y * float(s), 1.5f, .6f); }
    // litter: two poles with rubber grips, a steel pan, the pad in two parts with the head end up on its strut
    for (int s : {-1, 1}) { k.use(CHROME, 0, .5f).rod(V(-99, s * 28.2f, 71.5f), V(99, s * 28.2f, 71.5f), 1.5f, 11, 0, 0); k.use(RUBBER, 0, .6f); for (int e : {-1, 1}) { auto h = k.into(axes(V(e * 96.f, s * 28.2f, 71.5f), Z, Y * float(-e), X * float(e))); Ring g = {{1.5f, 0}, {2.2f, .3f}}; if (!L) for (int i = 0; i < 5; i++) { g.push_back({2.2f, 1.2f + i * 2.2f}); g.push_back({1.9f, 1.6f + i * 2.2f}); g.push_back({1.9f, 2.1f + i * 2.2f}); g.push_back({2.2f, 2.5f + i * 2.2f}); } g.insert(g.end(), {{2.2f, 12.4f}, {1.8f, 13.2f}, {0, 13.4f}}); k.lathe(g, 9); } }
    k.use(STEEL, 0, .55f); for (float x : {-92.f, -50.f, -6.f, 33.f, 92.f}) k.box(V(x - 1.8f, -28, 70), V(x + 1.8f, 28, 71.2f), .1f); { auto h = k.into(at(-32, 0, 72.2f)); pad(k, rounded(131, 53, 5, L ? 1 : 4), 9, wrecked ? 12 : 11, 1.6f, wrecked ? RUBBER : LINEN, .5f); }
    { auto h = k.into(at(35, 0, 72.6f) * spin(V(), Y, -17)); pad(k, rounded(60, 53, 5, L ? 1 : 4, {30.5f, 0}), 8.4f, 13, 1.4f, wrecked ? RUBBER : LINEN, .6f); k.use(STEEL, 0, .6f); for (int s : {-1, 1}) k.box(V(1, s * 24.f - 1, -1.8f), V(58, s * 24.f + 1, -.4f), .1f); } k.use(CHROME, 0, .5f); for (int s : {-1, 1}) k.rod(V(80, s * 21.f, 70), V(74, s * 21.f, 83), .8f, 8, 0, 0); k.rod(V(74, -21, 83), V(74, 21, 83), .8f, 8, 0, 0);
    // rails, straps, cylinder
    for (int s : {-1, 1}) { const bool up = !(wrecked && s > 0); auto h = k.into(at(-20, s * 31.4f, 73) * spin(V(), X, up ? (s > 0 ? -3.f : 2.f) : 176.f)); side_rail(k); } k.use(IRON, 0, .6f); for (int s : {-1, 1}) for (float x : {-80.f, 40.f}) k.box(V(x - 2, s * 29.4f - 1.4f, 69.8f), V(x + 2, s * 29.4f + 1.4f, 73.2f), .2f);
    if (!wrecked) { for (float x : {-48.f, 18.f}) { k.use(LEATHER, 0, .5f); const float z = 81.4f; strap(k, {V(x, -30.6f, 71), V(x, -28.6f, 77), V(x + .3f, -24.6f, z), V(x + .6f, -10, z - .7f), V(x + .3f, 8, z - .7f), V(x, 24.6f, z), V(x, 28.6f, 77), V(x, 30.6f, 71)}, 5, .4f, Z, 4); auto h = k.into(at(x + .5f, 4, z - .1f) * spin(V(), Z, 90)); k.use(CHROME, 0, .5f); buckle(k, 5); } { auto h = k.into(axes(V(-62, -7, 35), Y, -Z, X)); bottle_gas(k, 5.6f, 66, BLACK, WHITE); } }
    else { k.use(LEATHER, 0, .6f); strap(k, {V(18, 24, 80.6f), V(18, 28.8f, 78), V(18.4f, 31, 68), V(19, 31, 52), V(20, 32.4f, 38)}, 5, .4f, Y, 4); strap(k, {V(18, -24, 80.6f), V(18, -28.6f, 77), V(18.4f, -30.6f, 66), V(19, -30.8f, 50)}, 5, .4f, -Y, 4); { auto h = k.into(axes(V(19, -31, 51), Z, X, -Y)); k.use(CHROME, 0, .5f); buckle(k, 5); } }
    if (sheet) { k.use(LINEN, 0, .35f); cloth_in(k, *sheet, 2900); }
}

// ------------------------------------------------------------------------------------------------ the drip stand
static void drip(Kit& k) {
    const int L = k.level; k.use(PAINT, BONE, .6f); for (int i = 0; i < 4; i++) { auto h = k.into(turn(V(), i * 90.f + 20)); vector<Hoop> q; for (P2 p : {P2{2, 13.4f}, P2{7, 12.2f}, P2{16, 9.4f}, P2{23, 8.2f}, P2{26, 8.0f}}) q.push_back({V(p.x, 0, p.y), V(0, 1.7f - p.x * .022f, 0), V(0, 0, 1.9f - p.x * .03f)}); loft(k, q, 10, 2); auto g = k.into(at(24.5f, 0, 0)); castor(k, 2.8f, 1.6f, 8, 200 + i * 77.f); k.use(PAINT, BONE, .6f); } k.lathe({{0, 11}, {3.8f, 11}, {4.4f, 12}, {4.2f, 14.5f}, {2.6f, 17}, {2.2f, 21}, {1.6f, 21.6f}}, 20, .15f);
    k.use(CHROME, 0, .45f).rod(V(0, 0, 16), V(0, 0, 112), 1.4f, 13); k.rod(V(0, 0, 110), V(0, 0, 196), .95f, 11); { auto h = k.into(at(0, 0, 108)); k.lathe({{1.4f, 0}, {2.2f, .4f}, {2.2f, 5.4f}, {.95f, 6}}, 16, .12f); k.rod(V(0, 1.6f, 3), V(0, 4.4f, 3), .5f, 7); auto g = k.into(axes(V(0, 4.2f, 3), X, -Z, Y)); k.use(PAINT, BLACK, .4f).lathe({{0, 0}, {1.4f, 0}, {1.7f, .5f}, {1.4f, 1.5f}, {0, 1.7f}}, 12, .1f); }
    k.use(CHROME, 0, .45f); { auto h = k.into(at(0, 0, 195)); k.lathe({{0, -1}, {1.5f, -1}, {1.5f, 1.6f}, {0, 2.2f}}, 14, .15f); for (int s : {-1, 1}) k.tube(Spline({V(0, 0, .6f), V(s * 5.f, 0, 1.6f), V(s * 9.f, 0, .4f), V(s * 11.4f, 0, -2.6f), V(s * 13.4f, 0, -2.4f), V(s * 14.2f, 0, .4f)}, k.steps(4)), .42f, 7); }
    // bottle in its wire cradle, neck down; chamber, tube, roller clamp
    { auto h = k.into(at(12, 0, 168)); k.use(GLASS, 0, .35f).lathe({{0, 21}, {3.6f, 21}, {4.3f, 20.2f}, {4.4f, 7}, {3.9f, 5}, {1.9f, 3}, {1.7f, .4f}}, 20); k.use(PAPER, 0, .5f).lathe({{4.45f, 9}, {4.45f, 17}}, 20, 0, 30, 210); k.use(RUBBER, 0, .4f).lathe({{0, -1}, {1.4f, -1}, {1.9f, -.4f}, {1.9f, 1.4f}, {0, 1.6f}}, 14, .1f); k.use(CHROME, 0, .5f); for (float z : {6.8f, 18.4f}) { vector<V> r; const int N = L ? 10 : 18; for (int i = 0; i < N; i++) { float a = 2 * PI * i / N; r.push_back(V(4.65f * std::cos(a), 4.65f * std::sin(a), z)); } k.tube(r, .22f, 5, true); } for (int s : {-1, 1}) k.tube(bend({V(0, s * 4.65f, 6.8f), V(0, s * 4.65f, 20), V(0, 0, 25.4f)}, 3, k.steps(3)), .22f, 5);
      k.use(GLASS, 0, .3f).lathe({{.3f, -9}, {.9f, -8.4f}, {.9f, -3.4f}, {.3f, -2.8f}}, 12); k.use(RUBBER, 0, .3f).rod(V(0, 0, -3), V(0, 0, -.8f), .3f, 6); }
    k.use(RUBBER, 0, .4f).tube(Spline({V(12, 0, 159.2f), V(12.2f, .6f, 145), V(11, 3, 120), V(9, 6.6f, 96), V(10, 9.4f, 78), V(15, 8, 70), V(18.4f, 4, 76), V(15, 1, 88), V(7, 1, 94), V(2.4f, 2.4f, 88), V(2, 3.4f, 70), V(4, 5, 50), V(6.6f, 6, 36)}, k.steps(5)), .32f, 6); k.use(CHROME, 0, .4f); { auto h = k.into(at(9.6f, 5.6f, 103)); k.box(V(-.8f, -1, -2), V(.8f, .5f, 2), .2f); } k.rod(V(6.6f, 6, 36.4f), V(7.2f, 6.2f, 32), .16f, 5);
    k.use(LINEN, 0, .6f); if (L < 2) { auto h = k.into(at(0, 0, 91)); k.lathe({{1.5f, 0}, {1.85f, .3f}, {1.85f, 4.6f}, {1.5f, 5}}, 12); }  // somebody mended it with tape
}

// ------------------------------------------------------------------------------------------------ the ward screen
// Three frames 60 wide, 168 high, folded at an angle. Origin on the floor in the middle of the middle frame, which runs along x.
static const float FOLD[2] = {38, 52};
static Drape frame_cloth(int seed, bool torn) {
    const float W = 94, H = 149, half = 4.7f, step = 56.f / (W / half); return hang(W, H, {1.35f, 4.4f}, [=](P2 q) { float s = q.x / half; return V(-28 + s * step, 1.75f * std::sin(PI * s) + .3f * Noise(V(q.x * .1f, q.y * .03f, seed)), 159.4f - q.y * (145.6f / H)); },
        [=](P2 q, V& t) { float s = q.x / half; const bool top = q.y < 1, foot = q.y > H - 1; if (!top && !foot) return 0.f; if (foot && torn && q.x < 52) return 0.f; if (top && torn && q.x > 24 && q.x < 31) return 0.f; float i = std::round(s); if (std::fabs(s - i) > .16f) return 0.f; t = V(-28 + i * step, 0, top ? 159.4f : 13.8f); return 1.f; }, nullptr, 170, .12f, 1.0f, [=](P2 q) { return torn && std::fabs(q.x - 41 - 7 * Noise(V(q.y * .045f, 2, seed))) < .05f * (q.y - 62) && q.y > 62; });
}
static void screen(Kit& k, const Drape* d) {
    const int L = k.level; const Pose pose[3] = {at(-30.8f, 0, 0) * spin(V(), Z, -FOLD[0]) * at(-30.8f, 0, 0), Pose(), at(30.8f, 0, 0) * spin(V(), Z, -FOLD[1]) * at(30.8f, 0, 0)};
    for (int f = 0; f < 3; f++) {
        auto h = k.into(pose[f]); k.use(PAINT, WHITE, .55f).tube(bend({V(-29.4f, 0, 8), V(-29.4f, 0, 168), V(29.4f, 0, 168), V(29.4f, 0, 8)}, 6, k.steps(5)), 1.15f, 10); k.rod(V(-29.4f, 0, 11), V(29.4f, 0, 11), .9f, 9, 0, 0); k.use(CHROME, 0, .5f); for (float z : {159.4f, 13.8f}) k.rod(V(-29, 0, z), V(29, 0, z), .22f, 5, 0, 0);
        for (int s : {-1, 1}) if ((f == 0 && s < 0) || (f == 2 && s > 0) || (f == 1)) { auto g = k.into(at(s * 29.4f, 0, 0)); castor(k, 2.6f, 1.6f, 9, f * 90.f + s * 50.f); }  // hinged edges share a wheel
        if (L < 2 && f != 1) { const float s = f == 0 ? 1.f : -1.f; k.use(STEEL, 0, .6f); for (float z : {30.f, 88.f, 146.f}) { auto g = k.into(at(s * 30.8f, 0, z)); k.lathe({{0, -3}, {1.0f, -3}, {1.0f, 3}, {0, 3}}, 10, .1f); k.box(V(-s * 2.6f, -.2f, -2.2f), V(0, .2f, 2.2f), .06f); } }
        k.use(LINEN, 0, .35f); cloth_in(k, d[f], 1150);
    }
}

// ------------------------------------------------------------------------------------------------ curtains
// The rail's axis is z = 0 and runs along +x from the origin; the cloth hangs from it to 190 below. Hang the rail 220 above the floor.
static const float RING = 4.4f;
struct Curtain { float w, high, pitch; vector<float> at; vector<int> off; function<bool(P2)> gone; Drape d; };  // pitch: cloth between hooks; at: where each ring sits on the rail; off: hooks torn out
static void sew(Curtain& c, int seed, float cell = 2.5f) {
    int n = int(c.at.size()); auto X_ = [&](float s) { int i = min(max(int(s), 0), n - 2); return mix(c.at[i], c.at[i + 1], s - i); }; auto off = [&](int i) { return std::find(c.off.begin(), c.off.end(), i) != c.off.end(); };
    c.d = hang(c.w, c.high, {cell * .8f, cell * 1.3f}, [&](P2 q) { float s = min(q.x / c.pitch, n - 1.001f); int i = int(s); float gap = c.at[i + 1] - c.at[i], A = .47f * std::sqrt(max(1.f, c.pitch * c.pitch - gap * gap)); float drop = 1; return V(X_(s) + .8f * Noise(V(q.x * .06f, q.y * .02f, seed)), A * std::sin(PI * s) * drop + 1.2f * Noise(V(q.x * .04f, q.y * .015f, seed + 7.f)), -RING - q.y); },
        [&](P2 q, V& t) { float s = q.x / c.pitch, i = std::round(s); if (q.y > .1f || std::fabs(s - i) * c.pitch > cell * .42f || off(int(i))) return 0.f; t = V(c.at[min(int(i), n - 1)], 0, -RING); return 1.f; }, nullptr, 300, .16f, 1.5f, c.gone);
}
static void curtain(Kit& k, const Curtain& c, int budget) {
    k.use(LINEN, 0, .3f); cloth_in(k, c.d, budget); if (k.level == 2) return; for (size_t i = 0; i < c.at.size(); i++) { auto h = k.into(at(c.at[i], 0, -.75f) * spin(V(), Y, vary(0, 7, int(i), 5)) * spin(V(), Z, vary(0, 9, int(i), 6))); k.use(BRASS, 0, .6f); vector<V> r; const int N = k.level ? 7 : 10; for (int j = 0; j < N; j++) { float a = 2 * PI * j / N; r.push_back(V(0, 2.1f * std::cos(a), 2.1f * std::sin(a))); } k.tube(r, .2f, 5, true); if (k.fine()) k.tube({V(0, 0, -2.0f), V(0, .5f, -2.8f), V(0, 0, -3.8f), V(0, -.4f, -3.1f)}, .13f, 4); }
}
static void curtain_rail(Kit& k) {
    k.use(CHROME, 0, .55f).rod(V(0, 0, 0), V(200, 0, 0), 1.25f, 12, 0, 0); { auto h = k.into(axes(V(200, 0, 0), Z, Y, -X)); k.lathe({{1.25f, -2.6f}, {1.7f, -2.4f}, {1.7f, 2.4f}, {1.25f, 2.6f}}, 14, .1f); }
    auto h = k.into(at(100, 0, 0)); { auto g = k.into(axes(V(-2, 0, 0), Z, -Y, X)); k.lathe({{1.25f, 0}, {1.9f, .2f}, {1.9f, 3.8f}, {1.25f, 4}}, 14, .1f); } k.rod(V(0, 0, 1.4f), V(0, 0, 199), .8f, 9, 0, 0); k.use(PAINT, WHITE, .6f).lathe({{.8f, 196.2f}, {1.6f, 196.6f}, {4.6f, 198.6f}, {5, 200}, {0, 200}}, 18, .1f); k.use(STEEL, 0, .6f); for (int i = 0; i < 3; i++) { float a = i * 2.0944f; slotted(k, V(3.4f * std::cos(a), 3.4f * std::sin(a), 197.7f), unit(V(std::cos(a) * .55f, std::sin(a) * .55f, -.84f)), .4f, .1f); }
}

int main(int argc, char** argv) {
    Shop shop(argc, argv); auto low = [](V p, V n) { return .35f * ease(28, 0, p.z); }; auto stain = [](V p, V n) { float a = Noise(p * .035f + V(3, 9, 1)), b = Noise(p * .09f); return .35f * ease(28, 0, p.z) + (p.z > 74 ? .75f * ease(.12f, .5f, a + .35f * b) : 0); };
    const string at_floor = "head towards +x, origin on the floor in the middle";
    if (shop.wants("h_gurney")) shop.piece("h_gurney", [](Kit& k) { gurney(k, false, nullptr); }, "hospital trolley, rails up, strapped; " + at_floor, "", 18, stain);
    if (shop.wants("h_gurney_b")) {
        Drape s = hang(142, 186, {2.7f, 2.7f}, [](P2 q) { float a = q.x * .045f, b = q.y * .045f; return V(q.y * .80f - 92 + .16f * q.x + 5 * Noise(V(a, b, 9)), q.x * .86f - 92 - .13f * q.y + 5 * Noise(V(a, b, 19)), 93 + 7 * Noise(V(a * 1.3f, b * 1.6f, 4)) + ease(105, 175, q.y) * 19); }, [](P2 q, V& t) { return 0.f; }, litter, 380, .06f, 1.6f);
        shop.piece("h_gurney_b", [&](Kit& k) { gurney(k, true, &s); }, "the same trolley, one rail down, a sheet dragged half off; for one lying on its side turn it 90 about x; " + at_floor, "", 18, stain);
    }
    shop.piece("h_drip", drip, "drip stand 197 high with its bottle, origin on the floor under the pole", "", 14, low);
    if (shop.wants("h_screen")) { Drape d[3] = {frame_cloth(1, false), frame_cloth(2, true), frame_cloth(3, false)}; shop.piece("h_screen", [&](Kit& k) { screen(k, d); }, "ward screen, three frames 60 wide and 168 high, folded; origin on the floor under the middle frame, which runs along x", "", 16, [](V p, V n) { return .3f * ease(40, 8, p.z) + .3f * ease(.1f, .5f, Noise(p * .05f)); }); }
    shop.piece("h_curtain_rail", curtain_rail, "curtain rail, 200 long from the origin along +x, repeats every 200. Hang it 220 above the floor: the drop rod is 200 for a ceiling at 420", "", 12);
    auto dirt = [](V p, V n) { return .45f * ease(-150, -192, p.z) + .35f * ease(.05f, .5f, Noise(V(p.x * .05f, p.y * .02f, p.z * .025f))); }; const string how = "; origin on the rail's axis at its start, hangs to 190 below, comes with its rings. Fits h_curtain_rail";
    if (shop.wants("h_curtain_a")) { Curtain c; c.w = 216; c.high = 184; c.pitch = 12; float x = 3; for (int i = 0; i < 19; i++) { c.at.push_back(x); x += 2.2f + 1.1f * dice(i, 4); } sew(c, 1, 2.6f); shop.piece("h_curtain_a", [&](Kit& k) { curtain(k, c, 4200); }, "cubicle curtain pushed open, 52 along the rail" + how, "", 14, dirt); }
    if (shop.wants("h_curtain_b")) { Curtain c; c.w = 216; c.high = 184; c.pitch = 12; float x = 3; for (int i = 0; i < 19; i++) { c.at.push_back(x); x += i < 6 ? 3.2f + dice(i, 5) : 8.4f + 2.6f * dice(i, 6); } sew(c, 2, 2.6f); shop.piece("h_curtain_b", [&](Kit& k) { curtain(k, c, 4000); }, "cubicle curtain half drawn, 142 along the rail" + how, "", 14, dirt); }
    if (shop.wants("h_curtain_c")) { Curtain c; c.w = 216; c.high = 184; c.pitch = 12; float x = 4; for (int i = 0; i < 19; i++) { c.at.push_back(x); x += i > 13 ? 4.f : 9.2f + 1.8f * dice(i, 7); } c.off = {4, 5, 6, 7, 11, 12}; c.gone = [](P2 q) { float edge = 5 * Noise(V(q.x * .11f, q.y * .05f, 3)) + 2 * Noise(V(q.x * .5f, q.y * .3f, 9)); return std::fabs(q.x - 118 - 9 * Noise(V(q.y * .035f, 1, 1))) < .075f * (q.y - 58) + .2f * edge || q.y > 128 + 1.15f * q.x + edge || (q.y > 164 + edge && q.x > 118 && q.x < 178); }; sew(c, 3, 2.6f); shop.piece("h_curtain_c", [&](Kit& k) { curtain(k, c, 4000); }, "cubicle curtain torn and half off its hooks, 175 along the rail" + how, "", 14, dirt); }
    if (shop.has("h_gurney") && shop.has("h_gurney_b")) { Stage s; s.ground().put_in(shop.made["h_gurney"], turn(V(0, -60, 0), 8)).put_in(shop.made["h_gurney_b"], turn(V(20, 75, 0), 172)); if (shop.has("h_drip")) s.put_in(shop.made["h_drip"], at(118, -78, 0)); s.someone(V(-150, -60, 0), 0); shop.photo("ward_1", s, {{V(60, 330, 175), V(5, 10, 72), 52}, {V(-190, 170, 150), V(-10, 60, 68), 46}, {V(150, 165, 135), V(40, 75, 72), 46}, {V(70, 60, 150), V(10, -60, 72), 60}}, 760, 640); }
    if (shop.has("h_drip") && shop.has("h_screen")) { Stage s; s.ground().put_in(shop.made["h_screen"], turn(V(-60, 0, 0), 0)).put_in(shop.made["h_drip"], at(70, 10, 0)).someone(V(110, -30, 0), 180); shop.photo("ward_2", s, {{V(20, 330, 160), V(-10, 0, 92), 48}, {V(-70, 135, 95), V(-62, 0, 62), 50}, {V(88, 80, 172), V(76, 8, 160), 50}, {V(120, 95, 60), V(70, 10, 26), 50}}, 760, 760); }
    if (shop.has("h_curtain_a") && shop.has("h_curtain_b") && shop.has("h_curtain_c") && shop.has("h_curtain_rail")) { Stage s; s.ground(); for (int i = 0; i < 3; i++) s.put_in(shop.made["h_curtain_rail"], at(-300 + i * 200.f, 0, 220)); s.put_in(shop.made["h_curtain_a"], at(-296, 0, 220)).put_in(shop.made["h_curtain_b"], at(-190, 0, 220)).put_in(shop.made["h_curtain_c"], at(40, 0, 220)).someone(V(0, 60, 0), 200); shop.photo("ward_3", s, {{V(-40, 520, 165), V(-30, 0, 135), 62}}, 1400, 900, 1); shop.photo("ward_4", s, {{V(-150, 190, 170), V(-200, 0, 160), 52}, {V(120, 190, 150), V(120, 0, 140), 54}, {V(-110, 90, 200), V(-130, 0, 205), 50}, {V(170, -170, 160), V(110, 0, 120), 54}}, 760, 640); }
    return 0;
}
