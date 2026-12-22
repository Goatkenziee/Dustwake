// h_doors.cpp: swing doors, ward doors and cell doors of Saint Cecilia.
//   kit.sh h_doors [only=leaf_a+frame] [spp=8] [nolook] [tell]
#include "h_common.inl"

// ------------------------------------------------------------------------------------------------ the swing leaf
// Hung on pivots: the heel is a half round about the origin's z axis, so the leaf swings both ways and never touches the jamb.
// Timber core, steel facing, folded steel channels round the edges. Both faces are alike.
static const float FACE = 2.2f, EDGE = 2.34f, FOOT = .8f, HEAD = 249.6f, TIP = 96.55f; static const P2 PORT = {47.2f, 152}, LOCK = {91.5f, 97};
static Ring heel(float r, float to) { Ring o = {{to, -r}, {to, r}}; arc(o, {0, 0}, r, 90, 270, 10); return o; }
static float torn(float x, float z) { float a = std::atan2(z - LOCK.y, x - LOCK.x); return len((x - LOCK.x) * 1.25f, z - LOCK.y) - 6.4f - 1.5f * std::sin(a * 3 + 1) - 1.1f * std::sin(a * 7 + 4); }  // where a crowbar went for the lock
static float drag(float x) { return 81.5f + .035f * (x - 40); }  // a trolley's edge, dragged along the leaf
static float bent_plate(float x, float z) { float c = sat((x + z * 1.35f - 122) / 26), d = sat((12.4f - x) / 9) * sat((z - 29) / 12); return .19f + 5.5f * c * c + 1.6f * d * d + .05f * Noise(V(x * .07f, z * .07f, 8)) + dent(x, z, 58, 34, 11, 9, .8f, 12) * (1 - c) + dent(x, z, 25, 16, 6, 4, .4f, 30); }
static float leaf_face(int s, bool battered, float x, float z) {
    float h = .045f * Noise(V(x * .05f, z * .035f, s * 9.f)) + .02f * Noise(V(x * .16f, z * .11f, s * 5.f + 40));
    if (!battered) return h + dent(x, z, s > 0 ? 71.f : 22.f, 68, 5, 4, .25f, 20) + dent(x, z, 34, s > 0 ? 88.f : 104.f, 2.4f, 1.6f, .18f);
    if (s > 0) { h += dent(x, z, 58, 61, 13, 8, 1.4f, 12) + dent(x, z, 30, 73, 5, 7, .8f) + dent(x, z, 22, 118, 3, 3, .4f) + dent(x, z, 66, 199, 6, 4, .5f, 40); if (z < 44 && x > 2.5f && x < 94) h = min(h, bent_plate(x, z) - .16f); }
    else h += dent(x, z, 40, 84, 9, 6, 1.0f, -20) + dent(x, z, 71, 57, 6, 10, .9f, 10) + dent(x, z, 14, 176, 4, 3, .4f);
    float g = std::fabs(z - drag(x) - .5f * Noise(V(x * .05f, 3, s))); if (x > 16) h -= .22f * std::exp(-g * g * 1.1f) * ease(16, 26, x) * (.6f + .4f * Noise(V(x * .2f, 1, 1)));
    return h + 1.5f * std::exp(-max(torn(x, z), 0.f) * .55f) * (.55f + .45f * Noise(V(x * .25f, z * .25f, s * 3.f)));
}
static void leaf(Kit& k, bool battered) {
    const int L = k.level; const float K0 = 3.4f, K1 = 93.2f, B0 = 5, B1 = 41;
    auto channel = [&](float z0, float z1) { size_t t = k.t.size(); k.use(PAINT, GREEN, .5f).box(V(94.1f, -EDGE, z0), V(TIP, EDGE, z1), .12f); if (k.fine()) subdivide(k, 18, t); };
    for (int s : {1, -1}) {
        auto side = k.into(axes(V(0, s * FACE, 0), X, Z, Y * float(s))); const bool far = s < 0;
        size_t from = k.v.size(); k.use(PAINT, GREEN, .42f);  // facing
        if (L == 2) k.prism(span(1.5f, 1.8f, 95.2f, 248.6f), -.2f, 0, 0, {circle(19.2f, 10, PORT)}, 2);
        else relief(k, 1.5f, 1.8f, 95.2f, 248.6f, 1.1f, battered ? 1900 : 500, [=](float x, float z) { return leaf_face(s, battered, x, z); }, [&](float x, float z) { return len(x - PORT.x, z - PORT.y) < 18.9f || (battered && torn(x, z) < 0); }, false, true, 26);
        if (battered) for (size_t i = from; i < k.v.size(); i++) { V p = k.v[i].p; float g = p.z - drag(p.x); k.v[i].c[1] = max(k.v[i].c[1], max(p.x > 20 ? .85f * std::exp(-g * g * 1.6f) : 0, .9f * std::exp(-max(torn(p.x, p.z), 0.f) * 1.3f))); }
        { auto h = k.into(at(PORT.x, PORT.y, 0)); Ring p = {{21.9f, -.1f}, {21.9f, .26f}, {19.8f, .42f}}; arc(p, {18.8f, .15f}, 1.0f, 60, 180, L ? 2 : 3); p.push_back({17.8f, -1.75f}); k.use(CHROME, 0, .3f).lathe(p, 32, .07f); k.use(RUBBER).lathe({{17.85f, -1.05f}, {16.9f, -1.35f}, {16.9f, -1.86f}}, 32);  // porthole ring and gasket
          k.use(CHROME, 0, .6f); for (int i = 0; i < 8; i++) { float a = (i * 45 + 22.5f) * PI / 180; V q(20.9f * std::cos(a), 20.9f * std::sin(a), .33f); if (battered && far && (i == 2 || i == 3)) hole(k, q, .28f); else slotted(k, q, Z, .46f, .14f); } }
        // kick plate: sound, bent, or gone with only the first coat of paint and the holes left
        if (!battered) { k.use(STEEL, 0, .5f).box(V(K0, B0, 0), V(K1, B1, .18f), .06f); round_edge(K0 + 1.8f, B0 + 1.8f, K1 - 1.8f, B1 - 1.8f, 17, [&](V p) { slotted(k, p + V(0, 0, .18f), Z, .4f, .07f); }); }
        else if (!far) { k.use(STEEL, 0, .6f); relief(k, K0, B0, K1, B1, 1.1f, 640, bent_plate, nullptr, true); round_edge(K0 + 1.8f, B0 + 1.8f, K1 - 1.8f, B1 - 1.8f, 17, [&](V p) { if (p.x + p.y * 1.35f < 120 && (p.x > 8 || p.y < 24)) slotted(k, V(p.x, p.y, bent_plate(p.x, p.y)), Z, .4f, .07f); }); }
        else { size_t t = k.t.size(); k.use(PAINT, CREAM, .85f).prism(span(K0, B0, K1, B1), .05f, .085f, 0, {}, 2); if (L < 2) subdivide(k, 24, t); round_edge(K0 + 1.8f, B0 + 1.8f, K1 - 1.8f, B1 - 1.8f, 17, [&](V p) { p.z = .085f; if (p.x > 60 && p.x < 80) k.use(STEEL, 0, .9f), slotted(k, p, Z, .4f, .12f); else hole(k, p); }); }
        // push plate; on the wrecked side it hangs from one screw
        { const bool loose = battered && far; auto h = k.into(loose ? at(84, 135, 0) * spin(V(), Z, -19) * at(3.2f, -14, .35f) : at(87.2f, battered ? 126.f : 118.f, 0)); k.use(CHROME, 0, .35f).prism(rounded(9.4f, 32, 1.1f, 3), 0, .22f, .08f);
          for (int x : {-1, 1}) for (int y : {-1, 1}) { V p(x * 3.2f, y * 14.f, .22f); if (!loose || (x < 0 && y > 0)) slotted(k, p, Z, .42f, .08f); else hole(k, p); }
          k.use(RUBBER); auto g = k.into(at(0, 9.4f, .2f)); writing(k, "PUSH", 1.7f, .15f, .035f); }
        if (!battered) { auto h = k.into(at(91.6f, 90, 0)); k.use(BRASS, 0, .5f).prism(oval(1.7f, 3.1f, k.sides(18)), 0, .3f, .12f); { auto g = k.into(at(0, .5f, .3f)); keyhole(k); } for (int y : {-1, 1}) slotted(k, V(0, y * 2.35f, .3f), Z, .28f, .05f); }
    }
    // glass and its wire
    { auto h = k.into(axes(V(PORT.x, 0, PORT.y), X, Z, -Y)); const float R = 17.3f; const P2 HIT = {-5.2f, 3.4f}; k.use(GLASS, 0, .5f);
      if (battered && L < 2) splinters(k, -R, -R, R, R, HIT, L ? 7 : 13, .11f, 4, [&](P2 p) { return len(p - HIT) < 6.6f; }, R + .3f);
      else for (int s : {1, -1}) { auto g = k.into(axes(V(0, 0, s * .35f), X, Y, Z * float(s))); k.lathe({{R + .3f, 0}, {0, 0}}, 32); }
      if (L < 2) { k.use(STEEL, 0, .3f); const float step = L ? 2.54f : 1.27f, w = .06f * step; for (int i = -13; i <= 13; i++) for (int t : {0, 1}) {
          float c = i * step, off = std::fabs(c - (t ? HIT.x : HIT.y)); if (std::fabs(c) > R - .3f) continue; float r = std::sqrt(R * R - c * c); auto P = [&](float a) { return t ? V(c, a, .02f) : V(a, c, -.02f); };
          if (!battered || off > 4.4f) { ribbon(k, P(-r), P(r), w, Z); continue; }
          float g = std::sqrt(20 - off * off) * vary(1, .25f, i, t), o = t ? HIT.y : HIT.x; ribbon(k, P(-r), P(o - g), w, Z); ribbon(k, P(o + g), P(r), w, Z); ribbon(k, P(o + g), P(o + g * .35f) + V(0, 0, vary(0, 1.6f, i, t + 5)), w, Z); } } }
    // channels, heel and shoes
    { size_t t = k.t.size(); k.use(PAINT, GREEN, .5f).prism(heel(EDGE, 2.6f), FOOT, HEAD, .12f); if (k.fine()) subdivide(k, 40, t); } k.box(V(2.6f, -EDGE, FOOT), V(94.1f, EDGE, 3.1f), .12f); k.box(V(2.6f, -EDGE, HEAD - 2.4f), V(94.1f, EDGE, HEAD), .12f);
    if (!battered) { channel(FOOT, HEAD); k.use(BRASS, 0, .4f).box(V(TIP - .05f, -1.2f, 82), V(TIP + .1f, 1.2f, 98), .04f); k.box(V(TIP, -.8f, 88.6f), V(TIP + .13f, .8f, 91.4f), .1f); }
    else {
        channel(FOOT, 88); channel(107.5f, HEAD); if (L < 2) { size_t n = k.v.size(); k.use(PAINT, GREEN, .6f); for (int s : {1, -1}) k.box(V(94.3f, s * 2.05f, 88), V(TIP - .1f, s * EDGE, 95.5f), .05f); k.warp([](V p) { float t = sat((p.z - 88) / 7.5f); return p + V(2.6f * t * t, (p.y > 0 ? 1.f : -1.f) * 1.1f * t * t, -.8f * t * t); }, n); }
        k.use(PINE, 0, .3f).box(V(70, -1.75f, 80), V(95.2f, 1.75f, 86.5f), .1f); k.box(V(70, -1.75f, 107), V(95, 1.75f, 114), .1f); k.box(V(70, -1.75f, 86.4f), V(81.5f, 1.75f, 107.1f), .1f);  // the core, split where the lock was
        if (L < 2) for (int i = 0; i < 26; i += L + 1) { float a = dice(i, 1), y = vary(0, 1.3f, i, 3); if (i < 12) splinter(k, V(82 + 13 * a, y, 85.5f), V(82.4f + 13.5f * a, y + vary(0, .9f, i, 5), 90 + 12 * dice(i, 6) * (1.2f - a)), vary(1.5f, .7f, i, 7), vary(.8f, .3f, i, 8)); else if (i < 20) splinter(k, V(82 + 12 * a, y, 108), V(82 + 13 * a, y + vary(0, .9f, i, 5), 105.5f - 8 * dice(i, 6) * (1.2f - a)), vary(1.4f, .6f, i, 7), vary(.8f, .3f, i, 8)); else splinter(k, V(80.8f, y, 88 + 17 * a), V(83.5f + 4 * dice(i, 6), y * .8f, 88.5f + 17 * a), vary(2, .6f, i, 7), .7f); }
    }
    k.use(RUBBER, 0, .5f); auto seal = [&](float a, float b) { k.box(V(TIP, -.9f, a), V(TIP + .4f, .9f, b), .1f); }; if (battered) seal(3, 71), seal(112, HEAD - 1); else seal(3, 80), seal(100, HEAD - 1);
    k.use(STEEL, 0, .6f).prism(heel(EDGE + .28f, 13), FOOT - .1f, 4.4f, .1f); k.prism(heel(EDGE + .28f, 10), HEAD - 3.6f, HEAD + .1f, .1f); k.rod(V(0, 0, 0), V(0, 0, FOOT), 1.15f, 10, 0, 1); k.rod(V(0, 0, HEAD), V(0, 0, 250.4f), 1.0f, 10, 0, 2);
    for (int s : {1, -1}) { for (float x : {4.5f, 7.8f, 11.1f}) slotted(k, V(x, s * (EDGE + .28f), 2.4f), Y * float(s), .45f, .06f); for (float x : {4.5f, 8.f}) slotted(k, V(x, s * (EDGE + .28f), HEAD - 1.8f), Y * float(s), .45f, .06f); }
    if (battered) k.warp([](V p) { float t = sat(p.x / 97); return p + V(0, 1.5f * t * t * (p.z / 250 - .35f), -.35f * t); });  // twisted, and dropped at the tip
}

// ------------------------------------------------------------------------------------------------ the frame for a pair of them
// Folded steel round the end of a wall 40 thick, a transom, three panes over it, spring boxes in the floor.
static void frame_double(Kit& k) {
    const int L = k.level; Ring s = {{-6, 20}, {-6, 21.4f}, {.35f, 21.4f}, {.35f, -2.7f}, {1.9f, -2.7f}, {1.9f, -5.7f}, {.35f, -5.7f}, {.35f, -21.4f}, {-6, -21.4f}, {-6, -20}, {0, -20}, {0, 20}};
    size_t first = k.t.size(); k.use(PAINT, BOTTLE, .4f).sweep(s, {V(-100, 0, 0), V(-100, 0, 310), V(100, 0, 310), V(100, 0, 0)}, false, .28f, Y); if (k.fine()) subdivide(k, 44, first);
    k.box(V(-99.7f, -6.5f, 250.4f), V(99.7f, 6.5f, 257), .28f); k.box(V(-98.1f, -5.7f, 248.8f), V(98.1f, -2.7f, 250.6f), .2f);  // transom and head stop
    for (float x : {-33.2f, 33.2f}) k.box(V(x - 1.6f, -4, 257), V(x + 1.6f, 4, 309.7f), .2f);
    const float bay[3][2] = {{-99.7f, -34.8f}, {-31.6f, 31.6f}, {34.8f, 99.7f}};
    for (int i = 0; i < 3; i++) {
        float a = bay[i][0], b = bay[i][1], c = 257, d = 309.7f, w = (b - a) / 2, g = (d - c) / 2;
        for (int q : {1, -1}) { auto h = k.into(axes(V((a + b) / 2, 0, (c + d) / 2), X, Z, Y * float(q))); k.use(PAINT, BOTTLE, .55f).sweep({{0, .45f}, {1.5f, .45f}, {1.5f, 1.0f}, {.5f, 1.9f}, {0, 1.9f}}, {V(-w, -g, 0), V(w, -g, 0), V(w, g, 0), V(-w, g, 0)}, true, .1f, Z); k.use(STEEL, 0, .6f); round_edge(-w + .75f, -g + .75f, w - .75f, g - .75f, 31, [&](V p) { slotted(k, p + V(0, 0, 1.55f), Z, .3f, .06f); }); }
        auto h = k.into(axes(V(), X, Z, -Y)); k.use(GLASS, 0, .6f); if (i == 2 && L < 2) splinters(k, a + 1, c + 1, b - 1, d - 1, {b - 15, d - 12}, L ? 6 : 10, .06f, 9, [&](P2 p) { return p.x > b - 24 && p.y > d - 14; }); else pane(k, a + 1, c + 1, b - 1, d - 1, .6f);
    }
    k.use(STEEL, 0, .5f); for (int x : {-1, 1}) for (int y : {-1, 1}) {  // corner guards against trolleys, knocked about
        size_t n = k.v.size(); auto h = k.into(axes(V(x * 99.6f, y * 21.45f, .6f), X * float(-x), Y * float(-y), Z)); const Ring g = {{-4.4f, -.16f}, {.18f, -.16f}, {.18f, 4.6f}, {0, 4.6f}, {0, 0}, {-4.4f, 0}}; const int S = L == 0 ? 6 : L == 1 ? 3 : 1; for (int r = 0; r < S; r++) k.prism(g, r * 120.f / S, (r + 1) * 120.f / S, 0, {}, (r == 0 ? 1 : 0) | (r == S - 1 ? 2 : 0));
        for (int i = 0; i < 4; i++) slotted(k, V(-2.6f, -.16f, 9 + i * 34.f), -Y, .42f, .07f), slotted(k, V(.18f, 2.7f, 9 + i * 34.f), X, .42f, .07f);
        if (L < 2) k.warp([=](V p) { float d = dice(x + 3, y + 5) * 30 + 48, q = (p.z - d) / 15; return p + V(x * .7f, y * -.5f, 0) * (std::exp(-q * q) * .55f); }, n); }
    k.use(BRASS, 0, .6f).prism(rect(196, 8.8f), 0, .5f, .25f, {}, 2);  // threshold, spring boxes, top centres
    for (int x : {-1, 1}) { auto h = k.into(axes(V(x * 97.15f, 0, 0), X * float(-x), Y * float(-x), Z)); k.use(STEEL, 0, .55f).prism(rounded(33, 12.5f, 1.2f, 3, {14, 0}), .1f, .72f, .12f, {circle(1.6f, k.sides(12))}, 2); for (float a : {1.2f, 28.5f}) for (float b : {-4.7f, 4.7f}) slotted(k, V(a, b, .72f), Z, .5f, .06f); k.use(STEEL).box(V(-2, -2.4f, 250.1f), V(9, 2.4f, 250.5f), .1f); }
}

// ------------------------------------------------------------------------------------------------ the ward door of 1931
// Framed oak, two raised panels, six panes, brass. Hung on butts: the pin is the origin's z axis, the leaf lies behind it (y -5 to -0.5) and opens towards +y.
static const float WA = .35f, WB = 104.1f, WZ = 1.1f, WH = 226.8f, WY = -2.75f;
static void ward_leaf(Kit& k) {
    const int L = k.level; const float st = 12, top = 214.8f, lock1 = 109, lock0 = 88, bot = 27; auto oak = [&](V a, V b) { k.use(OAK, 0, .4f).box(a, b, .14f); };
    oak(V(WA, WY - 2.25f, WZ), V(WA + st, WY + 2.25f, WH)); oak(V(WB - st, WY - 2.25f, WZ), V(WB, WY + 2.25f, WH));  // stiles run through, rails and muntin between them, a hair thinner
    for (auto z : {P2{WZ, bot}, P2{lock0, lock1}, P2{top, WH}}) oak(V(WA + st, WY - 2.2f, z.x), V(WB - st, WY + 2.2f, z.y)); const float mid = (WA + WB) / 2, in0 = WA + st, in1 = WB - st; oak(V(mid - 5, WY - 2.2f, bot), V(mid + 5, WY + 2.2f, lock0));
    const int cols = 2, rows = 3; const float pw = (in1 - in0) / cols, ph = (top - lock1) / rows;
    for (int c = 1; c < cols; c++) k.box(V(in0 + c * pw - 1.1f, WY - 1.7f, lock1), V(in0 + c * pw + 1.1f, WY + 1.7f, top), .3f); for (int r = 1; r < rows; r++) k.box(V(in0, WY - 1.65f, lock1 + r * ph - 1.1f), V(in1, WY + 1.65f, lock1 + r * ph + 1.1f), .3f);
    for (int s : {1, -1}) {
        auto side = k.into(axes(V(0, WY, 0), X, Z, Y * float(s)));
        auto stick = [&](float x0, float y0, float x1, float y1, float z) { if (L == 2) return; auto h = k.into(at((x0 + x1) / 2, (y0 + y1) / 2, 0)); float w = (x1 - x0) / 2, g = (y1 - y0) / 2; Ring q = {{0, .35f}, {1.35f, .35f}}; if (!L) arc(q, {1.35f, z}, z - .75f, -90, -180, 3); q.push_back({.45f, z}); q.push_back({0, z}); k.use(OAK, 0, .6f).sweep(q, {V(-w, -g, 0), V(w, -g, 0), V(w, g, 0), V(-w, g, 0)}, true, .06f, Z); };  // ovolo moulding round a hole
        for (int i = 0; i < 2; i++) { float a = i ? mid + 5 : in0, b = i ? in1 : mid - 5; k.use(OAK, 0, .45f); fielded(k, a + .9f, bot + .9f, b - .9f, lock0 - .9f, 4.2f, .55f, 1.55f); stick(a, bot, b, lock0, 2.1f); }
        for (int c = 0; c < cols; c++) for (int r = 0; r < rows; r++) stick(in0 + c * pw + (c ? 1.05f : 0), lock1 + r * ph + (r ? 1.05f : 0), in0 + (c + 1) * pw - (c + 1 < cols ? 1.05f : 0), lock1 + (r + 1) * ph - (r + 1 < rows ? 1.05f : 0), 1.62f);
        // brass: kick plate, back plate, lever, keyhole
        { auto h = k.into(at(0, 0, 2.2f)); k.use(BRASS, 0, .55f).box(V(4, 4, 0), V(WB - 3.6f, 22, .2f), .06f); round_edge(5.6f, 5.6f, WB - 5.2f, 20.4f, 15, [&](V p) { slotted(k, p + V(0, 0, .2f), Z, .38f, .06f); }); }
        { auto h = k.into(at(WB - 6, 98.5f, 2.25f)); Ring o; arc(o, {0, 11.4f}, 2.9f, 0, 180, L ? 4 : 8); arc(o, {0, -11.4f}, 2.9f, 180, 360, L ? 4 : 8); k.use(BRASS, 0, .4f).prism(o, 0, .32f, .12f); for (int y : {-1, 1}) slotted(k, V(0, y * 12.4f, .32f), Z, .36f, .05f);
          { auto g = k.into(axes(V(0, 5.5f, .3f), -X, Y, Z)); lever_handle(k, s > 0 ? 9.f : 1.5f); } { auto g = k.into(at(0, -5.2f, .32f)); if (!L) k.use(BRASS, 0, .5f).lathe({{1.15f, 0}, {1.15f, .16f}, {.55f, .16f}, {.55f, 0}}, 16, .05f); keyhole(k, .8f); if (L == 0 && s > 0) { k.use(BRASS); auto c = k.into(spin(V(0, 1.7f, .18f), Z, 34)); k.prism({{-.75f, -2.4f}, {.75f, -2.4f}, {.95f, -1.2f}, {.35f, .5f}, {-.35f, .5f}, {-.95f, -1.2f}}, 0, .14f, .05f); slotted(k, V(0, 0, .14f), Z, .22f, .1f); } } }
    }
    { auto h = k.into(axes(V(0, WY, 0), X, Z, -Y)); k.use(GLASS, 0, .45f); for (int c = 0; c < cols; c++) for (int r = 0; r < rows; r++) { float x0 = in0 + c * pw + .3f, x1 = x0 + pw - .6f, y0 = lock1 + r * ph + .3f, y1 = y0 + ph - .6f; if (c == 1 && r == 1 && L < 2) splinters(k, x0, y0, x1, y1, {x0 + 11, y0 + 9}, L ? 6 : 9, .07f, 21, [&](P2 p) { return p.x < x0 + 17 && p.y < y0 + 12 && p.y > y0 + 3; }); else pane(k, x0, y0, x1, y1, .4f); } }
    if (L < 2) k.use(BRASS, 0, .4f).box(V(WB - .05f, WY - 1.15f, 88), V(WB + .08f, WY + 1.15f, 109), .03f); k.box(V(WB, WY - .55f, 102.6f), V(WB + .75f, WY + .55f, 105.4f), .25f); for (float z : {90.f, 107.f}) slotted(k, V(WB + .08f, WY, z), X, .36f, .04f);
    k.use(BRASS, 0, .5f); for (float z : {17.f, 112.f, 199.f}) butt_hinge(k, z, 10.5f, 4.2f, .68f, 1, WA);
}
static void ward_frame(Kit& k) {
    const int L = k.level; const float in = 52.4f, head = 227.4f; auto oak = [&](V a, V b, float c = .15f) { k.use(OAK, 0, .4f).box(a, b, c); };  // hole 110 x 230
    for (int x : {-1, 1}) oak(V(x * in, -20.6f, .1f), V(x * 55.f, 20.6f, 230)); oak(V(-in, -20.6f, head), V(in, 20.6f, 230)); for (int x : {-1, 1}) oak(V(x * (in - 1.4f), 11.3f, .7f), V(x * (in + .1f), 15.1f, head)); oak(V(-in + 1.4f, 11.3f, head - 1.4f), V(in - 1.4f, 15.1f, head + .1f));
    for (int s : {1, -1}) {  // moulded architrave and plinth blocks on both walls
        auto h = k.into(axes(V(), X * float(s), Y * float(s), Z)); const float a = 53.5f, y = 20; Ring q = {{0, y}, {0, y + 1.2f}, {-.35f, y + 1.55f}, {-4.6f, y + 1.55f}}; if (L == 0) arc(q, {-5.6f, y + 1.7f}, .9f, 0, 90, 2), q.push_back({-7.4f, y + 2.6f}); else q.push_back({-5.6f, y + 2.6f}); q.insert(q.end(), {{-8.4f, y + 2.6f}, {-8.8f, y + 2.2f}, {-8.8f, y}});
        size_t t = k.t.size(); k.use(OAK, 0, .4f).sweep(q, {V(-a, 0, 19), V(-a, 0, head + 1.1f), V(a, 0, head + 1.1f), V(a, 0, 19)}, false, .08f, Y); if (k.fine()) subdivide(k, 60, t); for (int x : {-1, 1}) oak(V(x * (a - .4f), y, 0), V(x * (a + 9.4f), y + 3.2f, 19.2f), .35f); }
    k.use(STONE, 0, .6f).prism(rect(2 * in, 41.2f), 0, .75f, .3f, {}, 2);
    k.use(BRASS, 0, .5f); { auto h = k.into(at(-in, 20.5f, 0)); for (float z : {17.f, 112.f, 199.f}) butt_hinge(k, z, 10.5f, 4.2f, .68f, 2, 0); }
    k.box(V(in - .1f, 16, 98), V(in + .1f, 19.4f, 110), .03f); k.use(RUBBER).box(V(in - .13f, 16.9f, 101.8f), V(in + .1f, 18.5f, 106.2f), .02f); k.use(BRASS); for (float z : {99.3f, 108.7f}) slotted(k, V(in - .1f, 17.7f, z), -X, .36f, .04f);
}

// ------------------------------------------------------------------------------------------------ the cell door
// 6 mm plate and flat bar, riveted. Corridor side: spy slot with a slide, serving hatch, three bolts, box lock. Cell side: buttoned canvas.
// Pin on the origin's z axis, face of the plate at y = -1, opens towards +y (into the corridor).
static const float CA = .7f, CB = 92.8f, CZ = 1, CH = 206.4f, CF = -1, CK = -6.5f; static const P2 SPY = {46, 158}, HATCH = {46, 108};
static float quilt(float x, float z, int seed) {  // canvas buttoned over horsehair on a diamond grid
    const float s = 15.5f; float a = (x + z) / s, b = (x - z) / s, u = a - std::floor(a), v = b - std::floor(b); float puff = std::sqrt(max(0.f, std::sin(PI * u) * std::sin(PI * v))), sag = .78f + .34f * dice(int(std::floor(a)), int(std::floor(b)), seed); return 3.7f * std::pow(puff, .85f) * sag + .22f * Noise(V(x * .23f, z * .19f, seed));
}
static float gash(float x, float z) { V a(58, 52, 0), b(70, 33, 0); return Taper(V(x + 1.2f * Noise(V(z * .3f, 2, 2)), z, 0), a, b, 3.1f, 1.0f); }
static void cell_leaf(Kit& k) {
    const int L = k.level; const float sw = 22, sh = 5.6f, hw = 36, hh = 24; const Ring spy = rect(sw, sh, SPY), hatch = rect(hw, hh, HATCH);
    { auto out_ = k.into(axes(V(0, CF, 0), X, Z, Y));
      size_t t = k.t.size(); k.use(PAINT, GREY, .5f).prism(span(CA, CZ, CB, CH), -5.5f, 0, .1f, {spy, hatch}, 2); if (k.fine()) subdivide(k, 30, t);
      auto strap = [&](float x0, float z0, float x1, float z1) { size_t q = k.t.size(); k.use(PAINT, GREY, .5f).box(V(x0, z0, 0), V(x1, z1, .8f), .12f); if (k.fine()) subdivide(k, 40, q); }; strap(CA, CZ, CA + 7, CH); strap(CB - 7, CZ, CB, CH); for (float z : {CZ, 74.f, 130.f, CH - 7}) strap(CA + 7, z, CB - 7, z + 7);
      k.use(PAINT, GREY, .65f); for (int s : {0, 1}) for (int i = 0; i < 23; i++) { float x = s ? CB - 3.5f : CA + 3.5f; if (!(s == 0 && (i == 3 || i == 20 || i == 12))) rivet(k, V(x, CZ + 3.5f + i * 9.02f, .8f), Z, .85f, .5f); } for (float z : {CZ + 3.5f, 77.5f, 133.5f, CH - 3.5f}) for (int i = 1; i < 9; i++) if (i != 6 || z > 80) rivet(k, V(CA + 3.5f + i * 9.46f, z, .8f), Z, .85f, .5f);
      // strap hinges: spear-pointed straps rolled round the pin
      for (float z : {28.f, 111.f, 183.f}) { float r = z == 111 ? 24.f : 56.f; Ring o = {{1, -3}, {r - 9, -2.4f}, {r - 6, -3.3f}, {r, 0}, {r - 6, 3.3f}, {r - 9, 2.4f}, {1, 3}}; auto h = k.into(at(0, z, .8f)); k.use(IRON, 0, .5f).prism(o, 0, .8f, .14f); for (float x = 5; x < r - 8; x += 11) rivet(k, V(x, 0, .8f), Z, 1.0f, .6f); }
      // spy slot: two rails, a slide pushed half open, thick glass behind
      k.use(PAINT, GREY, .6f); for (int s : {-1, 1}) { float z = SPY.y + s * 5.1f; k.box(V(31, z - .9f, 0), V(83, z + .9f, .55f), .08f); k.box(V(31, z - .9f - s * .25f, .55f), V(83, z + .9f - s * .25f, .95f), .1f); for (int i = 0; i < 5; i++) rivet(k, V(34 + i * 11.5f, z, .95f), Z, .5f, .3f, 6); } k.use(STEEL, 0, .4f).box(V(48, SPY.y - 4.4f, .1f), V(75, SPY.y + 4.4f, .5f), .06f); { auto h = k.into(at(71.5f, SPY.y, .5f)); k.lathe({{1.3f, 0}, {.7f, .5f}, {.7f, 1.4f}, {1.5f, 2.0f}, {1.5f, 2.7f}, {.9f, 3.1f}, {0, 3.1f}}, 14, .1f); }
      // hatch: flap on a long hinge below, two turn buttons, a grip; it has dropped open a little
      { k.use(PAINT, GREY, .6f); auto h = k.into(at(HATCH.x, HATCH.y - hh / 2 - 1.6f, .35f) * spin(V(), X, 5.5f)); size_t q = k.t.size(); k.prism(rounded(hw + 5, hh + 4.2f, .8f, 2, {0, hh / 2 + 2.1f}), 0, .5f, .1f); if (k.fine()) subdivide(k, 16, q); k.use(STEEL, 0, .6f); for (int i = 0; i < 7; i++) k.rod(V(-20.3f + i * 5.8f, 0, .1f), V(-14.6f + i * 5.8f, 0, .1f), .55f, 8); k.use(PAINT, GREY, .6f); round_edge(-hw / 2 - .6f, 2, hw / 2 + .6f, hh + 2.4f, 9.5f, [&](V p) { rivet(k, p + V(0, 0, .5f), Z, .5f, .3f, 6); }); k.use(STEEL, 0, .3f).tube(bend({V(-5, hh - 4, .4f), V(-5, hh - 4, 3.4f), V(5, hh - 4, 3.4f), V(5, hh - 4, .4f)}, 1.2f, k.steps(4)), .55f, 8); }
      for (int s : {-1, 1}) { auto h = k.into(at(HATCH.x + s * 14.f, HATCH.y + hh / 2 + 3.6f, 0) * spin(V(), Z, s > 0 ? 78.f : 22.f)); k.use(IRON, 0, .5f).lathe({{1.2f, 0}, {1.2f, .9f}, {0, .9f}}, 12, .1f); k.prism(rounded(1.7f, 5.4f, .8f, 3, {0, -1.6f}), .9f, 1.4f, .1f); k.bolt(V(0, 0, 1.4f), Z, 1.3f, .5f); }
      // three bolts, drawn back; bare where hands work them
      for (float z : {42.f, 144.f, 190.f}) { auto h = k.into(at(0, z, 0)); const float b = z == 144 ? 62.f : 57.f; k.use(PAINT, GREY, .6f).box(V(b, -3.4f, 0), V(85.6f, 3.4f, .5f), .08f); for (float x : {b + 1.8f, 83.4f}) for (int y : {-1, 1}) rivet(k, V(x, y * 2.3f, .5f), Z, .6f, .35f, 6); for (float x : {b + 6, 77.f}) { k.use(IRON, 0, .5f); auto g = k.into(axes(V(x, 0, .4f), Y, Z, X)); Ring u; u.push_back({2.6f, 0}); u.push_back({2.6f, .45f}); u.push_back({1.75f, .45f}); arc(u, {0, 1.9f}, 1.75f, 0, 180, L ? 3 : 6); u.insert(u.end(), {{-1.75f, .45f}, {-2.6f, .45f}, {-2.6f, 0}}); k.prism(u, -1.1f, 1.1f, .1f); }
        k.use(STEEL, 0, .25f).rod(V(b - 3, 0, 2.3f), V(CB - .3f, 0, 2.3f), 1.2f, 12, .15f); k.rod(V(b + 11.5f, 0, 2.3f), V(b + 11.5f, 0, 5.2f), .75f, 10); { auto g = k.into(at(b + 11.5f, 0, 4.7f) * spin(V(), Z, z == 144 ? -24.f : 6.f)); k.prism(rounded(2.4f, 9, 1.1f, 3, {0, -3.4f}), 0, .6f, .12f, {circle(.55f, k.sides(8), {0, -6.4f})}); } }
      // lock and pull
      { auto h = k.into(at(80.6f, 121.5f, 0)); k.use(IRON, 0, .45f).prism(rounded(17, 14, .8f, 2), 0, 3.6f, .28f); for (int x : {-1, 1}) for (int y : {-1, 1}) k.bolt(V(x * 6.7f, y * 5.2f, 3.6f), Z, 1.4f, .5f); k.use(BRASS, 0, .4f); auto g = k.into(at(1.5f, 0, 3.6f)); k.lathe({{2, 0}, {2, .22f}, {0, .22f}}, 16, .08f); auto e = k.into(at(0, .5f, .22f)); keyhole(k, 1.5f); }
      { k.use(STEEL, 0, .3f); auto h = k.into(at(77.5f, 97.5f, 0)); k.tube(bend({V(0, -9, 0), V(0, -9, 5), V(0, 9, 5), V(0, 9, 0)}, 2, k.steps(5)), 1.0f, 10); for (int y : {-1, 1}) { auto g = k.into(at(0, y * 9.f, 0)); k.lathe({{2.4f, 0}, {2.4f, .35f}, {1.0f, .6f}}, 14, .1f); } } }
    { auto h = k.into(axes(V(0, CF - 3, 0), X, Z, -Y)); k.use(GLASS, 0, .7f); pane(k, SPY.x - sw / 2, SPY.y - sh / 2, SPY.x + sw / 2, SPY.y + sh / 2, 1.2f); }
    // cell side
    { auto in = k.into(axes(V(0, CK, 0), X, Z, -Y)); k.use(PAINT, GREY, .6f).prism(span(CA, CZ, CB, CH), -.2f, 0, .1f, {spy, hatch}, 2);
      const float x0 = CA + 5, x1 = CB - 5, seam[4] = {CZ + 5, 74, 136, CH - 5}; auto batten = [&](V a, V b) { k.use(OAK, 0, .7f).box(a, b, .2f); };
      for (int p = 0; p < 3; p++) {
          auto hole_ = [&](float x, float z) { return p == 1 ? Box2(x - HATCH.x, z - HATCH.y, hw / 2 + 2, hh / 2 + 2, 1) : p == 2 ? Box2(x - SPY.x, z - SPY.y, sw / 2 + 2, sh / 2 + 2, 1) : 99.f; };
          auto high = [&](float x, float z) { float e = min(min(x - x0, x1 - x), min(z - seam[p], seam[p + 1] - z)), f = min(e, hole_(x, z)); float h = quilt(x + p * 3.1f, z, p) * sat(f / 3.2f) + .15f; if (p == 0) { float g = gash(x, z); h += 1.1f * std::exp(-max(g, 0.f) * .9f) - (g < 0 ? 0 : .3f * std::exp(-g * .3f)); } return h; };
          k.use(LINEN, 0, .55f); relief(k, x0, seam[p], x1, seam[p + 1], .8f, 1700, high, [&](float x, float z) { return hole_(x, z) < 0 || (p == 0 && gash(x, z) < 0); }, false, true, 1e9f, .85f); }
      if (L < 2) { k.use(LEATHER, 0, .8f); relief(k, 53, 28, 77, 58, 1.0f, 260, [](float x, float z) { return 1.1f + .9f * fbm(V(x * .45f, z * .45f, 2)) + .5f * std::sin(x * 3 + 2 * Noise(V(z, x, 1)))* .3f - .06f * std::fabs(x - 64); }, [](float x, float z) { return gash(x, z) > 1.4f; }); for (int i = 0; i < 7; i++) tuft(k, V(58.5f + i * 1.8f, 50.5f - i * 2.7f, 1), Z, 2.2f, vary(3.4f, 1.2f, i), 7, i); }  // horsehair in the gash
      k.use(LEATHER, 0, .5f); if (L < 2) for (int i = 0; i < 14; i++) for (int j = 0; j < 27; j++) if ((i + j) % 2 == 0) { float s = 15.5f / 2, x = i * s, z = j * s; for (int p = 0; p < 3; p++) { float X_ = x - p * 3.1f; if (X_ > x0 + 3 && X_ < x1 - 3 && z > seam[p] + 3 && z < seam[p + 1] - 3 && !(p == 1 && std::fabs(X_ - HATCH.x) < 21 && std::fabs(z - HATCH.y) < 15) && !(p == 2 && std::fabs(X_ - SPY.x) < 14 && std::fabs(z - SPY.y) < 6) && !(p == 0 && gash(X_, z) < 2) && dice(i, j, 5) > .06f && k.fine()) rivet(k, V(X_, z, .2f), Z, .95f, .5f, 6); } }
      for (float z : {CZ + 1.6f, seam[1] - 1.7f, seam[2] - 1.7f, CH - 5.2f}) batten(V(x0 - 3.4f, z, 0), V(x1 + 3.4f, z + 3.5f, 1.3f)); for (float x : {x0 - 3.4f, x1 - .1f}) batten(V(x, CZ + 5, .02f), V(x + 3.5f, CH - 5.1f, 1.28f));
      k.use(STEEL, 0, .7f); for (float z : {CZ + 3.4f, seam[1], seam[2], CH - 3.4f}) for (int i = 0; i < 6; i++) slotted(k, V(x0 + 6 + i * 14.f, z, 1.3f), Z, .45f, .08f); for (float x : {x0 - 1.6f, x1 + 1.6f}) for (int i = 0; i < 12; i++) slotted(k, V(x, 16 + i * 15.8f, 1.28f), Z, .45f, .08f);
      auto trim = [&](P2 c, float w, float h) { auto g = k.into(at(c.x, c.y, 0)); k.use(PAINT, GREY, .7f).prism(rect(w + 4.4f, h + 4.4f), 0, 2.4f, .2f, {rect(w, h)}, 2); if (k.fine()) for (int x : {-1, 1}) for (int y : {-1, 1}) rivet(k, V(x * (w / 2 + 1.1f), y * (h / 2 + 1.1f), 2.4f), Z, .5f, .3f, 6); }; trim(SPY, sw, sh); trim(HATCH, hw, hh); }
    k.use(IRON, 0, .5f); for (float z : {28.f, 111.f, 183.f}) k.rod(V(0, 0, z - 2.9f), V(0, 0, z + 2.9f), 1.35f, 14, .12f);
}
static void cell_frame(Kit& k) {  // hole 95 x 210
    const int L = k.level; const float in = 46.6f, head = 207.4f; k.use(PAINT, GREY, .5f); size_t t = k.t.size();
    k.sweep({{-8, 20}, {-8, 20.8f}, {.9f, 20.8f}, {.9f, 14.1f}, {2.9f, 14.1f}, {2.9f, 9.6f}, {.9f, 9.6f}, {.9f, -20.8f}, {-8, -20.8f}, {-8, -20}, {0, -20}, {0, 20}}, {V(-47.5f, 0, 0), V(-47.5f, 0, head + .9f), V(47.5f, 0, head + .9f), V(47.5f, 0, 0)}, false, .14f, Y); if (k.fine()) subdivide(k, 44, t);
    for (int s : {1, -1}) { for (int x : {-1, 1}) for (int i = 0; i < 14; i++) if (!(s > 0 && x < 0 && (i == 1 || i == 2 || i == 7 || i == 12))) rivet(k, V(x * 52.2f, s * 20.8f, 8 + i * 15.f), Y * float(s), .85f, .5f); for (int i = 0; i < 7; i++) rivet(k, V(-42 + i * 14.f, s * 20.8f, head + 5.2f), Y * float(s), .85f, .5f); }
    { auto h = k.into(axes(V(-46.9f, 21, 0), X, Z, Y)); for (float z : {28.f, 111.f, 183.f}) { k.use(IRON, 0, .5f).prism({{-9.5f, z - 6}, {-1.0f, z - 6}, {-1.0f, z + 6}, {-9.5f, z + 6}}, -.2f, .7f, .15f); for (int i : {-1, 1}) { k.bolt(V(-6.8f, z + i * 3.4f, .7f), Z, 1.9f, .8f); auto g = k.into(axes(V(0, z + i * 4.6f, 0), X, Z, Y * float(i))); k.lathe({{0, -1.6f}, {1.35f, -1.6f}, {1.35f, 1.4f}, {.9f, 1.9f}, {0, 2.05f}}, 14, .1f); k.box(V(-2, -.2f, -1.5f), V(0, .7f, 1.4f), .05f); } } }
    for (float z : {42.f, 144.f, 190.f}) { k.use(IRON, 0, .5f); auto h = k.into(axes(V(50.4f, 20.8f, z), Z, Y, -X)); Ring u = {{3, 0}, {3, .6f}, {1.9f, .6f}}; arc(u, {0, 1.6f}, 1.9f, 0, 180, L ? 3 : 6); u.insert(u.end(), {{-1.9f, .6f}, {-3, .6f}, {-3, 0}}); k.prism(u, -1.8f, 1.8f, .12f, {circle(1.3f, k.sides(12), {0, 1.5f})}); }  // keeps
    k.use(IRON, 0, .5f).box(V(46.8f, 20.8f, 115), V(52.2f, 23.6f, 128), .25f); for (float z : {117.1f, 125.9f}) k.bolt(V(50, 23.6f, z), Y, 1.4f, .5f);
    k.use(STEEL, 0, .6f).prism(rect(2 * in, 41.6f), 0, .6f, .2f, {}, 2); for (int x = 0; x < 6; x++) for (int y : {-1, 1}) slotted(k, V(-40 + x * 16.f, y * 18.6f, .6f), Z, .6f, .06f);
}

int main(int argc, char** argv) {
    Shop shop(argc, argv); const string turns = "turns on z at the origin, both ways, 0 to 100 degrees";
    auto low = [](V p, V) { return .35f * ease(60, 0, p.z) - .05f; }; auto hands = [](V p, V) { return p.x > 82 ? .45f * std::exp(-std::pow((p.z - 112) / 24, 2.f)) + .35f * ease(60, 10, p.z) : .2f * ease(40, 5, p.z); };
    shop.piece("h_leaf_a", [](Kit& k) { leaf(k, false); }, "steel-faced swing leaf, good. Pair: left at x -97.15 turned 0, right at x 97.15 turned 180, both in h_frame_double", turns, 20, low, hands);
    shop.piece("h_leaf_b", [](Kit& k) { leaf(k, true); }, "the same leaf after a crowbar and fifteen years", turns, 20, low, hands);
    shop.piece("h_frame_double", frame_double, "steel frame for a hole 200 x 310 in a wall 40 thick. x along the wall, y through it, origin on the floor in the middle", "", 20, [](V p, V) { return .3f * ease(40, 0, p.z); }, [](V p, V) { return .25f * ease(130, 60, p.z); });
    const string butts = "turns on z at the origin (the hinge pin), 0 to 110 degrees, towards +y"; auto palm = [](V p, V) { return .4f * ease(16, 4, len(p.x - 98, p.z - 100)); };
    shop.piece("h_ward_leaf", ward_leaf, "oak ward door. Stands at x -52.4, y 20.5 in h_ward_frame", butts, 14, [](V p, V) { return .3f * ease(40, 0, p.z); }, palm);
    shop.piece("h_ward_frame", ward_frame, "oak lining and architraves for a hole 110 x 230 in a wall 40 thick. x along the wall, the door on the +y side", "", 16, [](V p, V) { return .3f * ease(30, 0, p.z); }, [](V p, V) { return p.x > 45 ? .4f * std::exp(-std::pow((p.z - 105) / 20, 2.f)) : 0; });
    shop.piece("h_cell_leaf", cell_leaf, "riveted cell door, canvas inside. Stands at x -46.9, y 21 in h_cell_frame", butts, 14, [](V p, V) { return .3f * ease(50, 0, p.z); });
    shop.piece("h_cell_frame", cell_frame, "steel lining for a hole 95 x 210 in a wall 40 thick. x along the wall, corridor on the +y side", "", 16, [](V p, V) { return .3f * ease(40, 0, p.z); });
    if (shop.has("h_leaf_a") && shop.has("h_leaf_b")) {
        Stage s; s.ground().wall_x(20, 40, -330, 330, 420, {{{-100, 0}, {-100, 310}, {100, 310}, {100, 0}}}); if (shop.has("h_frame_double")) s.put_in(shop.made["h_frame_double"]);
        s.put_in(shop.made["h_leaf_a"], at(-97.15f, 0, 0)).put_in(shop.made["h_leaf_b"], turn(V(97.15f, 0, 0), 180 - 16)).someone(V(-165, 78, 0), 200);
        shop.photo("doors_1", s, {{V(-60, 390, 165), V(0, 0, 150), 52}, {V(60, -330, 165), V(5, 0, 140), 52}}, 760, 900);
        shop.photo("doors_2", s, {{V(-20, 135, 160), V(-52, 0, 135), 46}, {V(62, 92, 120), V(28, 0, 82), 46}, {V(95, 110, 60), V(55, 0, 36), 46}, {V(40, -85, 75), V(35, 0, 60), 50}}, 760, 640);
    }
    if (shop.has("h_ward_leaf")) {
        Stage s; s.ground().wall_x(20, 40, -230, 230, 360, {{{-55, 0}, {-55, 230}, {55, 230}, {55, 0}}}); if (shop.has("h_ward_frame")) s.put_in(shop.made["h_ward_frame"]); s.put_in(shop.made["h_ward_leaf"], turn(V(-52.4f, 20.5f, 0), 24)).someone(V(-120, 70, 0), 200);
        shop.photo("doors_3", s, {{V(70, 300, 165), V(-10, 0, 120), 50}, {V(30, 130, 150), V(20, 40, 105), 50}, {V(-20, 120, 50), V(-10, 30, 40), 55}, {V(-60, -190, 160), V(0, 0, 120), 55}}, 760, 760);
    }
    if (shop.has("h_cell_leaf")) {
        Stage s; s.ground().wall_x(20, 40, -230, 230, 360, {{{-47.5f, 0}, {-47.5f, 210}, {47.5f, 210}, {47.5f, 0}}}); if (shop.has("h_cell_frame")) s.put_in(shop.made["h_cell_frame"]); s.put_in(shop.made["h_cell_leaf"], at(-46.9f, 21, 0)).someone(V(-115, 70, 0), 200);
        Stage o; o.ground().wall_x(20, 40, -230, 230, 360, {{{-47.5f, 0}, {-47.5f, 210}, {47.5f, 210}, {47.5f, 0}}}); if (shop.has("h_cell_frame")) o.put_in(shop.made["h_cell_frame"]); o.put_in(shop.made["h_cell_leaf"], turn(V(-46.9f, 21, 0), 104));
        shop.photo("doors_4", s, {{V(60, 300, 165), V(-8, 0, 112), 48}, {V(40, 115, 150), V(15, 20, 130), 50}, {V(-50, 110, 60), V(-15, 20, 50), 50}}, 760, 760, 3); shop.photo("doors_5", o, {{V(130, 210, 160), V(-40, 60, 105), 52}, {V(60, 100, 120), V(-48, 70, 85), 60}, {V(30, 80, 70), V(-50, 75, 45), 45}}, 760, 760, 3);
    }
    return 0;
}
