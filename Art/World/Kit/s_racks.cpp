// s_racks.cpp: the shelves of the Stacks. Bays of 400, 240 deep, 1200 high, decks at 30, 230, 430, 630, 830 and 1030.
//   kit.sh s_racks            writes every piece
//   kit.sh s_racks look NAME  writes one piece and takes its pictures
#include "s_look.inl"
const int POST = BOTTLE, BEAM = PRIMER;
const float FACE = 118;   // outer face of the uprights, measured from the middle of the rack
const float REACH = 470;  // below this people come close: hooks, welds, screws. Above it the shapes are plainer

// Punched upright: an open section with two rows of slots towards the aisle. The path lets a damaged one buckle.
static void upright(Kit& k, float side, const vector<V>& path = {V(0, 0, 0), V(0, 0, 1200)}) {
    k.use(PAINT, POST, .55f); vector<V> c; for (V p : path) c.push_back(V(p.x, side * (FACE - 4) + p.y, p.z));
    const Ring open = {{-5, -4}, {5, -4}, {5, 4}, {2.2f, 4}, {2.2f, 3.65f}, {4.65f, 3.65f}, {4.65f, -3.65f}, {-4.65f, -3.65f}, {-4.65f, 3.65f}, {-2.2f, 3.65f}, {-2.2f, 4}, {-5, 4}};
    { Slip s(k, c[0]); k.sweep(k.fine() ? open : rect(10, 8), c, false, k.fine() ? .12f : 0, EY * -side, k.fine() ? 2 : 0); } if (!k.fine()) return;
    auto on = [&](float z) { size_t i = 0; while (i + 2 < c.size() && c[i + 1].z < z) i++; return mix(c[i], c[i + 1], (z - c[i].z) / (c[i + 1].z - c[i].z)); };
    for (float z = 12; z < 1192; z += 10) for (float x : {-2.7f, 2.7f}) {
        auto h = k.into(facing(on(z) + EY * (side * 4), EY * side)); k.open = .15f; k.use(RUBBER, 0, .9f); paint(k, {{x - .55f, -2}, {x + .55f, -2}, {x + .85f, 2}, {x - .85f, 2}}, .05f); k.open = 1;
        if (z < 330) { k.use(PAINT, POST, .3f); V n(0, .8f, .6f); int i = k.put(V(x - .55f, -2, .06f), n, 1, 0, 0); k.put(V(x + .55f, -2, .06f), n, 1, 1.1f, 0); k.put(V(x + .58f, -1.65f, .06f), n, 1, 1.1f, .4f); k.put(V(x - .58f, -1.65f, .06f), n, 1, 0, .4f); k.quad(i, i + 1, i + 2, i + 3); }
    }
}
// The frame across the rack: two uprights, a member under every deck, one diagonal between them.
static void frame(Kit& k, bool buckled = false) {
    const vector<V> bent = {V(0, 0, 0), V(.4f, 0, 58), V(3.5f, 5, 82), V(8, 15.5f, 104), V(5, 9, 128), V(1.6f, 3, 158), V(.8f, 1, 200), V(0, 0, 420), V(0, 0, 1200)}; if (buckled) upright(k, -1, bent); else upright(k, -1); upright(k, 1);
    for (float s : {-1.f, 1.f}) { k.use(PAINT, POST, .8f); if (k.level < 2) k.box(V(-9, s * (FACE - 4) - 8.5f, 0), V(9, s * (FACE - 4) + 8.5f, 1), .15f); k.use(STEEL, 0, .8f); for (float x : {-6.8f, 6.8f}) hex(k, V(x, s * (FACE - 4), 1), EZ, 2.6f, 1.8f, 1.7f, 1.4f); }
    for (int i = 0; i < 6; i++) {
        float z = 30 + i * 200.f, e = FACE - 8, a = z - 12, b = i == 5 ? 1190 : z + 170, s = i % 2 ? 1.f : -1.f; k.use(PAINT, POST, .6f);
        if (k.level < 2) { Slip w(k, V(0, 0, z)); auto h = k.into(axes(V(0, -e, z - 19.5f), EX, EZ, EY)); k.prism(k.fine() ? Ring{{-2.5f, -4}, {2.5f, -4}, {2.5f, -3.5f}, {-2, -3.5f}, {-2, 3.5f}, {2.5f, 3.5f}, {2.5f, 4}, {-2.5f, 4}} : rect(5, 8), 0, 2 * e, 0, {}, 0); }
        V p(2.2f, -s * (e + 3.6f), a), q(2.2f, s * (e + 3.6f), b); if (k.level == 2) strap(k, p, q, EX, 5, .6f); else angle(k, p, q, EZ, EX, 5, .5f, 0, 3);
        if (k.fine()) { k.use(STEEL, 0, .7f); V d = unit(q - p); for (V m : {p + d * 3, q - d * 3}) for (float x : {2.8f, -5.f}) if (m.z < REACH) hex(k, V(x, m.y, m.z + 2.4f), EX * (x > 0 ? 1.f : -1.f), 2.4f, 1.2f); }
    }
    k.use(PAINT, POST, .6f); if (k.level < 2) { auto h = k.into(axes(V(0, -FACE + 8, 1196), EX, EZ, EY)); k.prism(rect(5, 7), 0, 2 * (FACE - 8), 0, {}, 0); }
}
// Beam from upright to upright. Its end plates grip the slots with hooks and a pin; the front carries the number of the deck and old labels.
static void beam(Kit& k, float side, V a, V b, int number, bool hooked = true) {
    Slip s(k, a); k.use(PAINT, BEAM, .55f); V d = unit(b - a), n = EY * side; float l = len(b - a); bool low = max(a.z, b.z) < REACH; { auto h = k.into(lay(a, b)); k.prism(rect(5, 12), 0, l, .35f, {}, 0); } if (k.level == 2) return;
    for (int e = 0; e < 2; e++) {
        V p = e ? b : a, in = e ? -d : d, up = unit(EZ - in * dot(EZ, in)); auto h = k.into(axes(p, in, up, n)); if (k.level) { k.box(V(-.4f, -11, -3.5f), V(0, 8.5f, 3), 0); continue; }
        k.box(V(-.45f, -11, -3), V(0, 8.5f, 2.9f), low ? .1f : 0); k.box(V(-4.2f, -11, 2.5f), V(0, 8.5f, 2.95f), low ? .1f : 0); if (!low) continue;
        if (hooked) for (float y : {-8.6f, 1.4f}) k.box(V(-3.3f, y - .5f, 2.9f), V(-2.1f, y + 1.2f, 3.35f), 0); k.weld({V(.1f, -5.8f, 2.6f), V(.1f, 5.8f, 2.6f)}, .45f); k.use(STEEL, 0, .5f); hex(k, V(-2.7f, 5.8f, 2.95f), EZ, 1.7f, .8f); k.use(PAINT, BEAM, .55f);
    }
    if (!k.fine() || !number) return; V right = dot(d, cross(n, EZ)) > 0 ? d : -d; auto h = k.into(axes((a + b) * .5f + n * 2.5f, right, cross(right, n), n)); Dice r(number * 7 + (side > 0 ? 3 : 0));
    if (low) sign(k, at(-l / 2 + 26, 0, 0), 11, 9, BONE, BLACK, {std::to_string(number)}, 5.6f, 1.2f, .2f); else { k.use(ENAMEL, BONE, .5f); paint(k, shifted(rect(11, 9), -l / 2 + 26, 0), .15f); k.use(ENAMEL, BLACK); words(k, std::to_string(number), at(-l / 2 + 26, -2.8f, 0), 5.6f, 1.2f, 0, false, .2f); }
    for (float x : {-.45f, .02f, .5f}) { if (r.odds(.2f)) continue; float q = r(-9, 9), t = r(-.05f, .05f); auto g = k.into(axes(V(x * l / 2 + q, -.4f, 0), V(std::cos(t), std::sin(t), 0), V(-std::sin(t), std::cos(t), 0), EZ)); k.use(PAPER, 0, r(.4f, .8f)); paint(k, rect(11, 6.8f), .07f); k.use(RUBBER, 0, 0); for (int i = 0; i < 3; i++) { float w = r(3, 8.6f), y = 2.1f - i * 1.9f; paint(k, span(-4.6f, y - .22f, -4.6f + w, y + .22f), .1f); } }
}
// Loose boards across the beams, gaps and all. there(x) says whether the deck still exists at x.
static void deck(Kit& k, float z, Dice& d, const function<bool(float)>& there) {
    k.use(PINE, 0, .72f); if (k.level == 2) { k.box(V(4, -FACE + 1, z - 14), V(396, FACE - 1, z), 0); return; }
    struct Board { float c, w, l, r, up, skew, dirt; }; vector<Board> o;
    for (float x = 6.4f; x < 385;) { float w = min(d(17, 21.5f), 393.6f - x), l = d(-1.4f, 1.6f), r = d(-1.6f, 1.6f), up = d(-.25f, .2f), skew = d(-.5f, .5f), dirt = d(.55f, .85f); if (d.odds(.06f)) l += 6; bool gone = d.odds(.035f); float c = x + w / 2; x += w + d(.35f, 1.7f); if (!gone && there(c)) o.push_back({c, w, l, r, up, skew, dirt}); }
    if (k.level) { vector<Board> p; for (auto& b : o) if (p.size() && p.back().w < 24 && b.c - b.w / 2 - p.back().c - p.back().w / 2 < 3) { float a = p.back().c - p.back().w / 2, e = b.c + b.w / 2; p.back().c = (a + e) / 2; p.back().w = e - a - .6f; } else p.push_back(b); o = p; }
    for (auto& b : o) {
        k.grime = b.dirt; V a(b.c - b.skew, -FACE - b.l, z - 2 + b.up), e(b.c + b.skew, FACE + b.r, z - 2 + b.up); if (k.fine()) { board(k, a, e, EZ, b.w, 4); continue; } V w = EX * (b.w / 2), h = EZ * 2;
        auto four = [&](V n, V p, V q, V r, V s, float u) { int i = k.put(p, n, 0, 0, b.c); k.put(q, n, 0, 0, b.c + b.w); k.put(r, n, 0, u, b.c + b.w); k.put(s, n, 0, u, b.c); k.quad(i, i + 1, i + 2, i + 3); };
        four(EZ, a - w + h, a + w + h, e + w + h, e - w + h, 236); four(-EZ, a - w - h, a + w - h, e + w - h, e - w - h, 236); four(-EY, a - w - h, a + w - h, a + w + h, a - w + h, 4); four(EY, e - w - h, e + w - h, e + w + h, e - w + h, 4);
    }
}
static void bay(Kit& k, int seed, bool broken) {
    frame(k, broken); for (int i = 0; i < 6; i++) {
        float z = 30 + i * 200.f, m = z - 10, y = FACE - 2.6f; Dice d(seed * 31 + i); bool hurt = broken && i == 1;
        if (k.level < 2) { for (float s : {-1.f, 1.f}) if (!(hurt && s < 0)) beam(k, s, V(5.45f + (broken && !i && s < 0 ? .5f : 0), s * y, m), V(394.55f, s * y, m), i + 1); k.use(PAINT, BEAM, .6f); Slip q(k, V(0, 0, z)); auto h = k.into(axes(V(-2, 0, m - .6f), EY, EZ, EX)); k.prism(k.fine() ? channel(9.6f, 5, .7f) : rect(5, 9.6f), 0, 404, 0, {}, 0); }
        deck(k, z, d, [&](float x) { return !hurt || x > 292; });
    }
    if (!broken) return; if (k.level == 2) { k.box(V(8, -FACE - 6, 34), V(20, -FACE + 2, 60), 0); return; }
    beam(k, -1, V(14, -FACE - 9, 40), V(392.6f, -FACE + 1.5f, 216), 2, false); k.use(PINE, 0, .7f); struct Lost { V a, b, up; float w; };  // what the second deck dropped
    for (Lost p : {Lost{V(40, 8, 224), V(58, -134, 37), V(0, -.8f, .6f), 19}, {V(166, 6, 222), V(196, -178, 78), V(0, -.62f, .78f), 18}, {V(120, 88, 32.6f), V(262, -96, 33), EZ, 19.5f}, {V(236, -112, 41), V(108, 70, 37), V(.05f, 0, 1), 20}, {V(60, -148, 2.2f), V(290, -168, 2.2f), EZ, 19}}) board(k, p.a, p.b, p.up, p.w, 4);
    snapped(k, V(104, 117, 228), V(98, -22, 214), EZ, 20.5f, 4, 5); snapped(k, V(214, 118, 228), V(217, 14, 226), EZ, 19, 4, 11); snapped(k, V(152, -60, 36.6f), V(310, -41, 36.8f), EZ, 18.5f, 4, 7); snapped(k, V(196, -198, 2.4f), V(226, -140, 5.5f), V(0, -.05f, 1), 18, 4, 9); snapped(k, V(8, -196, 2.2f), V(-44, -150, 2.2f), EZ, 20, 4, 3);
}

// ---------------------------------------------------------------- end of a row: guard against trucks and the number of the aisle, looking along x
static void guard(Kit& k, const string& number) {
    vector<V> line = bend({V(-3, -128, 0), V(26, -128, 0), V(26, 128, 0), V(-3, 128, 0)}, 11, k.steps(6)); auto rail = [&](float z, float high, float push) {
        vector<V> c; for (size_t i = 0; i + 1 < line.size(); i++) { int n = k.fine() ? max(1, int(len(line[i + 1] - line[i]) / 11)) : 1; for (int j = 0; j < n; j++) c.push_back(mix(line[i], line[i + 1], float(j) / n)); } c.push_back(line.back()); for (auto& p : c) { float q = (p.y + 84) / 44; p.z = z; if (k.fine() && q * q < 1) p.x -= push * (1 - q * q) * (1 - q * q); }
        k.use(PAINT, OCHRE, .7f); k.sweep(rect(1, high), c, false, k.fine() ? .3f : 0, EZ, k.fine() ? 3 : 0); if (k.level == 2) return; k.use(PAINT, BLACK, .75f); float at_ = 0, e = high / 2 - (k.fine() ? .3f : 0);
        for (size_t i = 0; i + 1 < c.size(); i++) { V d = c[i + 1] - c[i]; float l = len(d); d = d / l; V n = unit(cross(EZ, d)); if (dot(n, V(1, c[i].y * .02f, 0)) < 0) n = -n; auto h = k.into(axes(c[i] + n * .5f, d, EZ, n)); for (float s = 14; s < 300; s += 44) { float x = s - at_, t = z * -.42f; Ring o = {{x + t + e * .42f, -e}, {x + 22 + t + e * .42f, -e}, {x + 22 + t - e * .42f, e}, {x + t - e * .42f, e}}; paint(k, cut(cut(o, {1, 0}, -.04f), {-1, 0}, -l - .04f), .08f); } at_ += l; }
    }; if (k.fine()) { rail(8, 11, 2.5f); rail(19, 11, 7); rail(30, 11, 5); } else rail(19, 33, 0);
    for (float y : {-100.f, 0.f, 100.f}) { k.use(PAINT, OCHRE, .8f); if (k.level < 2) { k.box(V(10, y - 6, 0), V(25.4f, y + 6, 1), .12f); auto h = k.into(axes(V(0, y - .4f, 0), EX, EZ, EY)); k.prism({{12, 1}, {25.4f, 1}, {25.4f, 26}, {22.5f, 26}}, 0, .8f, .1f); } k.use(STEEL, 0, .8f); for (float s : {-3.6f, 3.6f}) hex(k, V(15, y + s, 1), EZ, 2.6f, 1.8f, 1.7f, 1); }
    for (float s : {-1.f, 1.f}) {  // two posts, one of them hit before
        auto h = k.into(at(15, s * 117, 0) * (s > 0 && k.fine() ? tilt(V(), EY, 3.2f) : Pose())); for (int i = 0; i < 4; i++) { k.use(PAINT, i % 2 ? BLACK : OCHRE, .7f); float a = i ? 12 + i * 22.f : 0; k.lathe({{6.4f, a}, {6.4f, 34 + i * 22.f}}, 20); }
        k.use(STONE, 0, .5f); k.lathe({{6.4f, 100}, {5.6f, 102.4f}, {3.6f, 104.2f}, {0, 105}}, 20); k.use(PAINT, OCHRE, .8f); if (k.level < 2) k.box(V(-9.5f, -9.5f, 0), V(9.5f, 9.5f, 1.1f), .15f);
    }
    k.use(PAINT, POST, .6f); if (k.level < 2) for (float z : {272.f, 330.f}) { strap(k, V(8, -FACE + 4, z), V(8, FACE - 4, z), EX, 5, .6f); for (float s : {-1.f, 1.f}) k.box(V(5, s * (FACE - 4) - 2.5f, z - 2.5f), V(8, s * (FACE - 4) + 2.5f, z + 2.5f), .1f); }
    sign(k, facing(V(8.6f, 0, 301), EX), 78, 78, BONE, BLACK, {number}, 46, 1.2f, .5f); if (!k.fine()) return;
    k.use(PAINT, POST, .6f); for (float z : {160.f, 176.f}) { strap(k, V(8, -FACE + 4, z), V(8, -FACE + 54, z), EX, 3, .5f); k.box(V(5, -FACE + 2.5f, z - 1.5f), V(8, -FACE + 5.5f, z + 1.5f), .1f); } sign(k, facing(V(8.5f, -FACE + 34, 168), EX), 34, 22, WHITE, RED, {"SAFE LOAD", "800 KG", "PER SHELF"}, 3.6f, .95f, .25f);
}

int main(int argc, char** argv) {
    Bench make_(argc, argv);
    make_("s_rack_bay", [](Kit& k) { bay(k, 1, false); }, "one bay, frame at x 0, aisle on both sides", {{{V(-160, -620, 165), V(210, 0, 330), 72}, 900, 1100, true, V(150, -190, 0)}, {{V(-40, -235, 150), V(60, -100, 130), 62}, 1000, 800, false}, {{V(120, -330, 60), V(200, 0, 420), 80}, 1000, 800, false}, {{V(-34, -160, 236), V(12, -118, 220), 50}, 1000, 800, false}});
    make_("s_rack_bay_c", [](Kit& k) { bay(k, 4, false); }, "the same with other boards", {});
    make_("s_rack_bay_b", [](Kit& k) { bay(k, 2, true); }, "front upright buckled, second deck fallen: no load on level 2", {{{V(60, -520, 165), V(190, 0, 150), 72}, 1100, 850, true, V(330, -260, 0)}, {{V(-90, -250, 130), V(40, -100, 100), 60}, 1100, 850, false}});
    for (int i = 1; i <= 6; i++) { string n = "s_rack_end_" + std::to_string(i); make_(n, [=](Kit& k) { frame(k); guard(k, std::to_string(i)); }, "closes a row: last frame, guard and number, looks along x", i == 1 ? vector<View>{{{V(420, -260, 165), V(0, 0, 170), 62}, 1000, 1000, true, V(90, 60, 0)}, {{V(150, -190, 70), V(15, -90, 40), 60}, 1000, 1000, false}} : vector<View>{}); }
    for (int i = 1; i <= 6; i++) make_("s_rack_start_" + std::to_string(i), [=](Kit& k) { guard(k, std::to_string(i)); }, "guard and number only, for the first frame of a row: turn it by 180", {});
}
