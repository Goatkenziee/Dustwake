// o_yard.cpp: what closes the open sides of the building: the iron fence of the graveyard, its piers and its gate.
//   kit.sh o_yard            writes every piece
//   kit.sh o_yard look NAME  writes one piece and takes its pictures
#include "s_look.inl"

static void spear(Kit& k, V p, float r) {  // cast point on a bar
    if (k.level == 2) return; auto h = k.into(at(p.x, p.y, p.z)); k.lathe({{r, 0}, {r * 2, 1.2f}, {r * 1.2f, 2.4f}}, 8, 0); if (k.level) { k.lathe({{r * 1.2f, 2.4f}, {r * 2.6f, 7}, {0, 17}}, 4, 0); return; }
    k.prism({{-r * 1.1f, 0}, {r * 1.1f, 0}, {r * 1.1f, .01f}, {-r * 1.1f, .01f}}, 2.4f, 2.6f, 0); { auto g = k.into(axes(V(), EY, EZ, EX)); k.prism({{-.8f, 2.4f}, {.8f, 2.4f}, {2.9f, 6.4f}, {2.1f, 9.4f}, {0, 18}, {-2.1f, 9.4f}, {-2.9f, 6.4f}}, -.55f, .55f, .3f); }
}
static void snow_on(Kit& k, V a, V b, float w, float t, int seed) {  // a loaf of snow along a rail or a ledge
    if (k.level == 2) return; Dice d(seed); int was = k.slot, tint = k.tint; k.use(STONE, WHITE, 0); int n = max(2, k.steps(int(len(b - a) / 9))); V x = unit(b - a), s = unit(cross(EZ, x)); int i0 = int(k.v.size()); for (int i = 0; i <= n; i++) { float e = i == 0 || i == n ? .15f : d(.55f, 1.15f); V c = mix(a, b, float(i) / n); for (int j = 0; j < 5; j++) { float q = PI * j / 4; k.put(c + s * (std::cos(q) * w) + EZ * (std::sin(q) * t * e), unit(s * std::cos(q) + EZ * (std::sin(q) + .3f)), 0, len(c - a), j * w * .7f); } } for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) { int q = i0 + i * 5 + j; k.quad(q, q + 5, q + 6, q + 1); } k.use(was, tint);
}
// 370 along +x from the origin, 196 high, on a stone kerb.
static void fence(Kit& k) {
    Dice d(5); k.use(STONE, 0, .85f); for (int i = 0; i < 3; i++) k.box(V(i * 123.4f + .4f, -17, -6), V((i + 1) * 123.4f - .4f, 17, 34 + d(-.6f, .6f)), 1.4f); k.use(PAINT, DARK, .85f); for (float z : {44.f, 166.f}) k.box(V(0, -2.2f, z - 1.2f), V(370, 2.2f, z + 1.2f), .25f);
    for (int i = 0; i < 27; i++) { float x = 5 + i * 13.85f; bool lost = i == 11, bent = i == 18 || i == 19; if (lost) { k.rod(V(x, 0, 34), V(x, 0, 62), .95f, 7, 0, 2); continue; } if (bent) { float s = i == 18 ? -1.f : 1.f; k.tube(Spline({V(x, 0, 34), V(x, 0, 60), V(x + s * 5.4f, 3, 104), V(x + s * 1.4f, 0, 160), V(x, 0, 180)}, k.steps(4)), .95f, 7, false, 0); } else k.rod(V(x, 0, 34), V(x, 0, 180), .95f, k.level ? 5 : 7, 0, 0); spear(k, V(x, 0, 180), .95f); }
    for (float x : {123.4f, 246.8f}) { k.box(V(x - 2, -2, 34), V(x + 2, 2, 186), .3f); k.bar(rect(2.6f, 2.6f), V(x, 3, 120), V(x, 46, 0), .2f, EX); auto h = k.into(at(x, 0, 186)); k.lathe({{0, 0}, {2.2f, 0}, {4.2f, 4}, {2.4f, 8}, {0, 10}}, 12, .2f); } snow_on(k, V(3, 2, 34), V(368, 2, 34), 13, 6, 3); snow_on(k, V(0, 0, 167), V(370, 0, 167), 2.4f, 3.2f, 8);
}
// A pier of dressed stone, 66 square, 262 high.
static void pier(Kit& k) {
    Dice d(9); k.use(STONE, 0, .8f); k.box(V(-37, -37, -6), V(37, 37, 26), 1.6f); for (int r = 0; r < 7; r++) { float z = 26 + r * 28.f, s = 32 + d(-.5f, .5f); if (r & 1) { k.box(V(-s, -s, z + .3f), V(-1 + d(-4, 4), s, z + 27.7f), 1.1f); k.box(V(1, -s, z + .3f), V(s, s, z + 27.7f), 1.1f); } else { k.box(V(-s, -s, z + .3f), V(s, -.4f, z + 27.7f), 1.1f); k.box(V(-s, .4f, z + .3f), V(s, s, z + 27.7f), 1.1f); } }
    k.box(V(-38, -38, 222), V(38, 38, 230), 1.4f); { Ring o = {{-34, -34}, {34, -34}, {34, 34}, {-34, 34}}; auto h = k.into(at(0, 0, 230)); k.prism(o, 0, 6, 1); k.lathe({{0, 30}, {7, 28}, {13, 22}, {15, 14}, {13, 8}, {9, 5}, {12, 0}}, 20, .3f); } k.use(STONE, WHITE, 0); if (k.level < 2) { auto h = k.into(at(0, 0, 230)); k.lathe({{33, 5}, {30, 9.5f}, {20, 11.5f}, {12, 12}}, 16, 0); k.lathe({{14.4f, 18}, {13.6f, 24}, {8, 31.4f}, {0, 33.4f}}, 14, 0); }
    k.use(IRON, 0, .8f); for (float z : {60.f, 190.f}) for (float s : {-1.f, 1.f}) k.box(V(-4, s * 32 - 3, z - 4), V(4, s * 32 + 3, z + 4), .5f);
}
// The gate between two piers: 400 clear along y, x = 0. One wing hangs a little open on its chain. Over it the name of the house, to be read from inside.
static void gate(Kit& k) {
    for (float s : {-1.f, 1.f}) { auto h = k.into(turn(V(0, s * 196, 0), s > 0 ? -90 + 0.f : 90 - 7.f)); const float L = 190; k.use(PAINT, DARK, .8f); auto top = [&](float x) { return 196 + 44 * std::sin(x / L * PI * .5f); }; for (float x : {1.6f, L - 1.6f}) k.box(V(x - 1.8f, -1.8f, 8), V(x + 1.8f, 1.8f, top(x) + 6), .3f); for (float z : {12.f, 92.f, 104.f}) k.box(V(0, -1.6f, z - 1.6f), V(L, 1.6f, z + 1.6f), .25f); vector<V> arc_; for (int i = 0; i <= k.steps(10); i++) { float x = L * i / k.steps(10); arc_.push_back(V(x, 0, top(x))); } k.sweep(rect(3.2f, 3.2f), arc_, false, .25f, EY);
        for (int i = 1; i < 14; i++) { float x = L * i / 14; k.rod(V(x, 0, 104), V(x, 0, top(x)), .95f, k.level ? 5 : 7, 0, 0); spear(k, V(x, 0, top(x) + 1), .95f); if (i & 1) k.rod(V(x, 0, 12), V(x, 0, 92), .95f, k.level ? 5 : 7, 0, 0); } if (k.level < 2) for (int i = 0; i < 7; i++) { float x = L * (i + .5f) / 7; for (float e : {-1.f, 1.f}) { vector<V> q; for (int j = 0; j <= k.steps(9); j++) { float t = float(j) / k.steps(9), a = t * 5.2f, r = 10.5f * (1 - .72f * t); q.push_back(V(x + e * (11.5f - r * std::cos(a)) * (t < 1 ? 1.f : 1.f) * .5f + e * .0f, 0, 52 + e * (r * std::sin(a) + 14))); } k.tube(q, .8f, 6, false, 0); } }
        for (float z : {40.f, 180.f}) { auto g = k.into(at(-1.5f, 0, z)); k.lathe({{0, -5}, {3, -5}, {3, 5}, {0, 5}}, 12, .3f); } snow_on(k, V(4, 0, 105.4f), V(L - 4, 0, 105.4f), 2.2f, 2.8f, int(12 + s)); }
    k.use(IRON, 0, .8f); { V a(2, -3, 100), b(-1, 9, 99); chain(k, a, V(4, 3, 74), 4.6f, .62f, 5); chain(k, V(4, 3, 74), b, 4.6f, .62f, 5); k.box(V(2, 0, 62), V(6, 7, 71), 1); auto h = k.into(axes(V(4, 3.5f, 71), EY, EZ, EX)); vector<V> q; for (int i = 0; i <= 6; i++) { float a_ = PI * i / 6; q.push_back(V(2.4f * std::cos(a_), 3.6f * std::sin(a_), 0)); } k.tube(q, .5f, 6, false, 0); }
    // the arch
    k.use(PAINT, DARK, .8f); auto high = [](float y, float r) { return 262 + r + 58 * std::cos(y / 232 * PI * .5f); }; for (float r : {0.f, 38.f}) { vector<V> q; const int n = k.steps(22); for (int i = 0; i <= n; i++) { float y = -232 + 464.f * i / n; q.push_back(V(0, y, high(y, r))); } k.sweep(rect(3, 3), q, false, .25f, EX); } for (float s : {-1.f, 1.f}) k.box(V(-1.5f, s * 232 - 1.5f, 250), V(1.5f, s * 232 + 1.5f, 302), .2f);
    const string t = "SAINT CECILIA"; float w = 0; for (char c : t) w += letter_step(c); const float g = 27 / 6.f; float run = -(w - 1.7f) * g / 2;  // to the right for whoever looks out: towards -y
    for (char c : t) { float half = letter_step(c) * g / 2, m = -(run + half), lean = std::atan(58 * PI / 464 * std::sin(m / 232 * PI * .5f)) * 180 / PI; k.use(PAINT, BONE, .75f); words(k, string(1, c), facing(V(1.6f, m, high(m, 5.5f)), EX) * turn(V(), lean), 27, 1.5f, 0, false, .3f); run += letter_step(c) * g; }
    if (k.level < 2) { k.use(PAINT, DARK, .8f); for (int i = 1; i < 8; i++) { float q = -232 + 464.f * i / 8; if (std::fabs(q) > 190 || i == 4) k.rod(V(0, q, high(q, 0)), V(0, q, high(q, 38)), .7f, 5, 0, 0); } }
}

int main(int argc, char** argv) {
    Bench make_(argc, argv);
    make_("o_fence", fence, "iron fence, 370 along x from the origin, 196 high, stone kerb 34 high", {{{V(150, -420, 170), V(180, 0, 100), 64}, 1100, 700, true, V(330, -120, 0)}});
    make_("o_pier", pier, "stone pier 66 square, 262 high", {{{V(260, -210, 170), V(0, 0, 120), 60}, 700, 900, true, V(-90, -90, 0)}});
    make_("o_gate", gate, "gate of the graveyard, 400 clear along y at x 0, 370 high at the crown, its letters read from +x", {{{V(560, -190, 170), V(0, 0, 170), 64}, 1200, 900, true, V(110, 90, 0)}});
    return 0;
}
