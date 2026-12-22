// h_windows.cpp: the steel windows of 1931 and their tiled sills.
//   kit.sh h_windows [only=ward] [spp=8] [nolook] [tell]
// Origin in the middle of the opening's bottom edge on the room's wall face, x into the room. The glass stands 30 back, in the middle of a wall 60 thick.
#include "h_common.inl"

static const float SET = -30;  // the glass
static const Ring TEE = {{-1.1f, .75f}, {-1.1f, .3f}, {-.25f, .3f}, {-.25f, -2.0f}, {.25f, -2.0f}, {.25f, .3f}, {1.1f, .3f}, {1.1f, .75f}}, FRAME = {{0, -2.4f}, {2.0f, -2.4f}, {2.0f, -2.0f}, {.5f, -2.0f}, {.5f, .3f}, {2.6f, .3f}, {2.6f, .8f}, {0, .8f}}, SASH = {{0, -1.4f}, {.5f, -1.4f}, {.5f, .3f}, {2.4f, .3f}, {2.4f, .8f}, {-.9f, .8f}, {-.9f, .3f}, {0, .3f}};
static void tee(Kit& k, V a, V b, float s = 1) { Ring t = TEE; for (auto& p : t) p.x *= s; if (k.level == 2) t = {{-1.1f * s, .75f}, {-1.1f * s, -.6f}, {1.1f * s, -.6f}, {1.1f * s, .75f}}; k.bar(t, a, b, k.level ? 0 : .07f, Z, 0); }

// One light of glass with its putty. Every pane leans a hair, so a row of them never mirrors as one sheet. state: 0 sound, 1 cracked, 2 knocked out, 3 a sheet of punched zinc instead
static void light_(Kit& k, float x0, float y0, float x1, float y1, int seed, int state) {
    if (k.level == 2) return; float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, w = (x1 - x0) / 2, g = (y1 - y0) / 2; auto h = k.into(at(cx, cy, 0) * spin(V(), Y, vary(0, .45f, seed, 1)) * spin(V(), X, vary(0, .45f, seed, 2))); size_t n = k.v.size(); k.use(GLASS, 0, .4f);
    if (state == 0) pane(k, -w - .3f, -g - .3f, w + .3f, g + .3f, .3f);
    else if (state == 3) { k.use(STEEL, 0, .75f).box(V(-w - .2f, -g - .2f, -.1f), V(w + .2f, g + .2f, .1f), .03f); k.use(RUBBER); for (int i = 0; i < 9 && k.fine(); i++) for (int j = 0; j < 9; j++) if (len(i - 4.f, j - 4.f) < 4.6f) hole(k, V((i - 4) * 2.1f, (j - 4) * 2.1f, .1f), .62f); return; }
    else { P2 hit{vary(0, w * .45f, seed, 3), vary(0, g * .45f, seed, 4)}; if (state == 2) shards(k, -w - .2f, -g - .2f, w + .2f, g + .2f, hit, k.level ? 6 : 9, .05f, seed, .35f + .3f * dice(seed, 9)); else splinters(k, -w - .2f, -g - .2f, w + .2f, g + .2f, hit, k.level ? 6 : 8, .035f, seed, nullptr); }
    float old = dice(seed, 8); for (size_t i = n; i < k.v.size(); i++) { V p = k.here.in(k.v[i].p); k.v[i].c[2] = sat(.34f + .3f * old + .38f * ease(.2f, -1, p.y / g) + .12f * ease(.5f, 1, std::fabs(p.x) / w)); }
    if (k.fine()) { k.use(STONE, 0, .5f); for (int e = 0; e < 4; e++) { if (dice(seed, e, 12) < .13f) continue; P2 c[4] = {{-w, -g}, {w, -g}, {w, g}, {-w, g}}; P2 a = c[e], b = c[(e + 1) % 4]; auto in = [&](P2 p) { return V(p.x - (p.x > 0 ? .95f : -.95f), p.y - (p.y > 0 ? .95f : -.95f), -.17f); }; k.face(V(b.x, b.y, -1.7f), V(a.x, a.y, -1.7f), in(a), in(b)); } }
}

static void ward(Kit& k, bool boarded) {
    const int L = k.level, C = 5, R = 8; const float W = 75, H = 260, pw = 2 * W / C, ph = H / R; auto room = k.into(axes(V(SET, 0, 0), Y, Z, X)); auto X_ = [&](int c) { return -W + c * pw; }; auto Y_ = [&](int r) { return r * ph; };
    k.use(PAINT, BOTTLE, .55f); { size_t t = k.t.size(); k.sweep(L == 2 ? Ring{{0, -1}, {2.4f, -1}, {2.4f, .8f}, {0, .8f}} : FRAME, {V(-W, 0, 0), V(W, 0, 0), V(W, H, 0), V(-W, H, 0)}, true, .08f, Z); if (k.fine()) subdivide(k, 45, t); }
    for (int c = 1; c < C; c++) tee(k, V(X_(c), .5f, 0), V(X_(c), c == 1 || c == 4 ? H - .5f : Y_(6), 0), c == 1 || c == 4 ? 1.15f : 1); for (int r = 1; r < R; r++) { if (r == 7) { tee(k, V(-W + .5f, Y_(r), 0), V(X_(1), Y_(r), 0)); tee(k, V(X_(4), Y_(r), 0), V(W - .5f, Y_(r), 0)); } else tee(k, V(-W + .5f, Y_(r), 0), V(W - .5f, Y_(r), 0), r == 6 ? 1.5f : 1); }
    if (L == 2) { k.use(GLASS, 0, .5f); pane(k, -W + 1, 1, W - 1, H - 1, .5f); }
    auto state = [&](int c, int r) { if (boarded) return (c == 1 && r == 2) || (c == 2 && r == 2) || (c == 2 && r == 1) || (c == 3 && r == 4) ? 2 : (c == 0 && r == 3) || (c == 4 && r == 5) ? 1 : 0; return (c == 3 && r == 2) || (c == 0 && r == 5) ? 2 : (c == 1 && r == 4) ? 1 : c == 4 && r == 6 ? 3 : 0; };
    for (int c = 0; c < C; c++) for (int r = 0; r < R; r++) if (!(r > 5 && c > 0 && c < 4)) light_(k, X_(c) + (c ? .3f : .6f), Y_(r) + (r ? .3f : .6f), X_(c + 1) - (c + 1 < C ? .3f : .6f), Y_(r + 1) - (r + 1 < R ? .3f : .6f), c * 17 + r + boarded * 200, state(c, r));
    // hopper: three lights by two, hung below, dropped into the room between two cheeks
    { const float x0 = X_(1) + .9f, x1 = X_(4) - .9f, y0 = Y_(6) + .9f, y1 = H - 1.2f, lean = boarded ? 4.f : 15.f; auto h = k.into(at(0, y0, .8f) * spin(V(), X, lean) * at(0, -y0, 0)); k.use(PAINT, BOTTLE, .5f).sweep(L == 2 ? Ring{{-.9f, -.6f}, {2.4f, -.6f}, {2.4f, .8f}, {-.9f, .8f}} : SASH, {V(x0, y0, 0), V(x1, y0, 0), V(x1, y1, 0), V(x0, y1, 0)}, true, .07f, Z);
      for (int c = 2; c < 4; c++) tee(k, V(X_(c), y0 + .4f, 0), V(X_(c), y1 - .4f, 0)); tee(k, V(x0 + .4f, Y_(7), 0), V(x1 - .4f, Y_(7), 0)); if (L < 2) for (int c = 1; c < 4; c++) for (int r = 6; r < 8; r++) light_(k, c == 1 ? x0 + .5f : X_(c) + .3f, r == 6 ? y0 + .5f : Y_(r) + .3f, c == 3 ? x1 - .5f : X_(c + 1) - .3f, r == 7 ? y1 - .5f : Y_(r + 1) - .3f, c * 31 + r + boarded * 90, c == 2 && r == 7 && boarded ? 1 : 0); else { k.use(GLASS, 0, .5f); pane(k, x0, y0, x1, y1, .5f); }
      if (L < 2) { k.use(BRASS, 0, .55f).box(V(-2.2f, y1 - 1.9f, .8f), V(2.2f, y1 + .3f, 1.2f), .06f); auto g = k.into(at(0, y1 - .8f, 1.2f)); k.lathe({{.8f, 0}, {.8f, .6f}, {0, .6f}}, 10, .1f); k.tube(bend({V(-1.4f, 0, .3f), V(-1.6f, -3.2f, .6f), V(1.6f, -3.2f, .6f), V(1.4f, 0, .3f)}, 1.2f, k.steps(6)), .24f, 6); } }
    if (L < 2) for (int s : {-1, 1}) {  // cheeks: a quarter of sheet steel each side, with a slot the stay runs in
        const float x = s * (X_(4) + .6f), y0 = Y_(6) + 1, r = 58; Ring q = {{.6f, y0}}; for (int i = 0; i <= (L ? 3 : 6); i++) { float a = mix(3.f, 19.f, i / (L ? 3.f : 6.f)) * PI / 180; q.push_back({.8f + r * std::sin(a), y0 + r * std::cos(a)}); } q.push_back({.8f, y0 + r}); auto h = k.into(axes(V(x, 0, 0), Z, Y, X)); k.use(PAINT, BOTTLE, .6f).prism(q, -.12f, .12f, .04f); }
    if (L < 2) for (int i = 0; i < 6; i++) { k.use(STEEL, 0, .7f); slotted(k, V(-62 + i * 24.8f, 1.4f, .8f), Z, .42f, .12f); }
    if (!boarded) return;
    // planks across the reveal, nailed to the wall face; one has let go at its right end
    auto wall = k.into(at(0, 0, -SET)); struct Plank { float y, tilt, w, l, x; }; const Plank set[6] = {{16, 1.2f, 17, 172, 1}, {38, -1.6f, 19, 178, -2}, {62.5f, .8f, 15.5f, 169, 3}, {92, -2.4f, 18, 176, 0}, {131, 15.5f, 16, 181, 4}, {162, -.9f, 19, 171, -3}};
    for (int i = 0; i < 6; i++) {
        const Plank& p = set[i]; const float t = 2.3f, w = p.w / 2, l = p.l / 2; auto h = k.into(at(p.x, p.y, i == 4 ? 2.5f : .1f) * spin(V(), Z, p.tilt)); size_t n = k.v.size(), tr = k.t.size(); k.use(PINE, 0, .3f + .55f * dice(i, 40)); Ring o; const int S = L ? 1 : 4; for (int e = 0; e <= S; e++) o.push_back({l + (e % 2 ? -3.2f * dice(i, e) : 1.2f * dice(i, e, 2)), -w + 2 * w * e / S}); for (int e = 0; e <= S; e++) o.push_back({-l - (e % 2 ? -2.4f * dice(i, e, 3) : 1.0f * dice(i, e, 4)), w - 2 * w * e / S}); k.prism(o, 0, t, .14f); if (k.fine()) subdivide(k, 30, tr);
        if (L < 2) k.warp([=](V q) { V z = X; float u = dot(q - room.k.here.t, Y); return q + z * (.7f * std::sin(u * .017f + i) + .2f * std::sin(u * .05f + i * 2)); }, n);
        for (int s : {-1, 1}) for (int j : {-1, 1}) { if (i == 4 && s > 0) { hole(k, V(s * (l - 7), j * w * .5f, t + .4f), .28f); continue; } if (i == 1 && s < 0 && j > 0) continue; k.use(IRON, 0, .8f); float x = s * (l - vary(7, 1.4f, i, s + j * 2)); rivet(k, V(x, j * w * .5f, t + .25f), Z, .5f, .22f, 6); }
    }
}

// ------------------------------------------------------------------------------------------------ the court window: two casements, a transom, a flat arch
static const float RISE = 35, SPRING = 235, CW = 85; static const float RAD = (CW * CW + RISE * RISE) / (2 * RISE);
static float arch(float x, float in = 0) { return SPRING + std::sqrt((RAD - in) * (RAD - in) - x * x) - (RAD - RISE); }
static void court(Kit& k) {
    const int L = k.level; auto room = k.into(axes(V(SET, 0, 0), Y, Z, X)); const float half = std::asin(CW / RAD) * 180 / PI, T = 178; const int A = L == 0 ? 18 : L == 1 ? 8 : 6;
    vector<V> path = {V(-CW, 0, 0), V(CW, 0, 0), V(CW, SPRING, 0)}; for (int i = 1; i < A; i++) { float a = (half - 2 * half * i / A) * PI / 180; path.push_back(V(RAD * std::sin(a), SPRING - RAD + RISE + RAD * std::cos(a), 0)); } path.push_back(V(-CW, SPRING, 0));
    k.use(PAINT, BOTTLE, .5f); { size_t t = k.t.size(); Ring f = FRAME; for (auto& p : f) p.x *= 1.35f; k.sweep(L == 2 ? Ring{{0, -1}, {3.2f, -1}, {3.2f, .8f}, {0, .8f}} : f, path, true, .08f, Z); if (k.fine()) subdivide(k, 45, t); }
    if (L < 2) k.box(V(-CW + .5f, T - 3.2f, -2.2f), V(CW - .5f, T + 3.2f, 1.2f), .25f); else k.box(V(-CW, T - 3.2f, -1), V(CW, T + 3.2f, 1.2f), 0); if (L == 0) for (int s : {-1, 1}) k.box(V(-CW + .5f, T + s * 2.1f - .45f, 1.1f), V(CW - .5f, T + s * 2.1f + .45f, 1.6f), .12f);
    // casements: heavier stiles, three lights by five
    const float pw = CW / 3; const int R = 5; const float y0 = 1.2f, y1 = T - 3.6f, ph = (y1 - y0) / R;
    for (int s : {-1, 1}) {
        const float a = s < 0 ? -CW + 1.4f : .5f, b = s < 0 ? -.5f : CW - 1.4f; Ring q = SASH; for (auto& p : q) p.x *= 1.3f; k.use(PAINT, BOTTLE, .5f).sweep(L == 2 ? Ring{{-.9f, -.6f}, {3, -.6f}, {3, 1}, {-.9f, 1}} : q, {V(a, y0, .15f), V(b, y0, .15f), V(b, y1, .15f), V(a, y1, .15f)}, true, .07f, Z);
        for (int c = 1; c < 3; c++) { float x = a + (b - a) * c / 3; tee(k, V(x, y0 + .4f, .1f), V(x, y1 - .4f, .1f)); } for (int r = 1; r < R; r++) tee(k, V(a + .4f, y0 + r * ph, .1f), V(b - .4f, y0 + r * ph, .1f));
        for (int c = 0; c < 3; c++) for (int r = 0; r < R; r++) { float x0 = a + (b - a) * c / 3 + (c ? .3f : .6f), x1 = a + (b - a) * (c + 1) / 3 - (c < 2 ? .3f : .6f); light_(k, x0, y0 + r * ph + (r ? .3f : .6f), x1, y0 + (r + 1) * ph - (r + 1 < R ? .3f : .6f), (s + 2) * 41 + c * 7 + r, s < 0 && c == 1 && r == 3 ? 2 : s > 0 && c == 2 && r == 1 ? 1 : 0); }
        if (L == 2) { k.use(GLASS, 0, .5f); pane(k, a, y0, b, y1, .5f); }
        if (L < 2) for (float y : {22.f, 88.f, 154.f}) { auto h = k.into(axes(V(s * (CW - 1.6f), y, 1.4f), X, Z, Y)); k.use(STEEL, 0, .6f).lathe({{0, 0}, {.7f, 0}, {.7f, 7}, {0, 7}}, 10, .1f); }
    }
    // over the transom: bars up to the arch, one across
    for (int c = 1; c < 6; c++) { float x = -CW + c * pw; k.use(PAINT, BOTTLE, .5f); tee(k, V(x, T + 3, 0), V(x, arch(x, .5f), 0), c == 3 ? 1.6f : 1); } const float M = 212; tee(k, V(-CW + .6f, M, 0), V(CW - .6f, M, 0));
    if (L == 2) { k.use(GLASS, 0, .5f); Ring g = {{-CW + 1, T}, {CW - 1, T}}; for (int i = 0; i <= 6; i++) { float x = (CW - 1) * (1 - i / 3.f); g.push_back({x, arch(x, 1)}); } k.prism(g, -.2f, .2f, 0); }
    else for (int c = 0; c < 6; c++) {
        float x0 = -CW + c * pw + (c ? .3f : .7f), x1 = x0 + pw - (c == 0 || c == 5 ? 1.0f : .6f); light_(k, x0, T + 3.4f, x1, M - .3f, 300 + c, c == 4 ? 2 : 0);
        k.use(GLASS, 0, .5f); size_t n = k.v.size(); auto h = k.into(spin(V(0, 0, 0), Y, vary(0, .25f, c, 77))); Ring g = {{x0, M + .3f}, {x1, M + .3f}}; for (int i = 0; i <= 3; i++) { float x = mix(x1, x0, i / 3.f); g.push_back({x, arch(x, .8f)}); } if (c != 1) k.prism(g, -.15f, .15f, 0); for (size_t i = n; i < k.v.size(); i++) k.v[i].c[2] = .4f + .3f * dice(c, 5);
    }
    // cremone bolt on the meeting stiles: a turned knob in a case, half-round rods up and down, guides, keepers
    if (L < 2) {
        auto h = k.into(at(0, 0, 1.15f)); k.use(PAINT, BOTTLE, .5f).box(V(-2.1f, y0 + .4f, -.2f), V(2.1f, y1 - .4f, .25f), .08f); k.use(BRASS, 0, .55f); Ring d; arc(d, {0, .2f}, .72f, 0, 180, L ? 3 : 6); { auto g = k.into(axes(V(0, y0 + 2, 0), X, Z, Y)); k.prism(d, 0, 92, .05f); k.prism(d, 101, y1 - y0 - 4, .05f); }
        k.prism(rounded(4.6f, 15.5f, 2.2f, 4, {0, 98}), 0, 1.5f, .3f); { auto g = k.into(at(0, 98, 1.5f)); k.lathe({{1.7f, 0}, {1.2f, .4f}, {.85f, 1.2f}, {.85f, 2.6f}, {1.5f, 3.2f}, {2.5f, 3.9f}, {2.8f, 4.9f}, {2.4f, 5.9f}, {1.2f, 6.5f}, {0, 6.6f}}, 18); }
        for (float y : {8.f, 52.f, 134.f, 168.f}) { k.box(V(-1.5f, y - 1.3f, .1f), V(1.5f, y + 1.3f, 1.15f), .25f); for (int s : {-1, 1}) slotted(k, V(s * 1.75f, y, .25f), Z, .28f, .08f); }
    }
}

// ------------------------------------------------------------------------------------------------ the sill: bullnosed glazed tiles on a cement bed, never quite level
static void sill(Kit& k, float width) {
    const int n = int(width / 15 + .5f); const float w = width / n; Ring q = {{-29.5f, 2.55f}}; if (k.level == 2) q.insert(q.end(), {{4, 2.1f}, {4, -2}}); else { arc(q, {2.2f, .35f}, 1.8f, 90, 0, k.level ? 2 : 5); q.push_back({4.0f, -2.2f}); } q.push_back({2.6f, -2.2f}); q.push_back({2.6f, .25f}); q.push_back({-29.5f, .25f});
    k.use(STONE, 0, .7f).box(V(-29.6f, -width / 2, 0), V(3.0f, width / 2, 1.9f), .1f); if (k.level == 2) { auto h = k.into(axes(V(), X, Z, Y)); k.use(ENAMEL, GREEN, .5f).prism(q, -width / 2, width / 2, 0); return; }
    for (int i = 0; i < n; i++) {
        if (i == n - 3) { k.use(STONE, 0, .9f); for (int j = 0; j < 4 && k.fine(); j++) k.box(V(-26 + j * 7.f, -width / 2 + i * w + 1 + 5 * dice(i, j), 1.8f), V(-22 + j * 7.f, -width / 2 + i * w + 6 + 7 * dice(i, j, 2), 2.05f + .2f * dice(j)), .08f); continue; }  // one tile gone, its bed ridged
        float y = -width / 2 + (i + .5f) * w; auto h = k.into(axes(V(0, y, vary(0, .07f, i, 3)), X, Z, Y) * at(-10, 0, 0) * spin(V(), Z, vary(0, .35f, i, 4)) * at(10, 0, 0)); k.use(ENAMEL, GREEN, .35f + .25f * dice(i, 6));
        if (i != 2 || k.level) { k.prism(q, -w / 2 + .12f, w / 2 - .12f, .09f); continue; }
        k.prism(q, -w / 2 + .12f, -.6f, .09f); { auto g = k.into(at(.3f, -.35f, 0) * spin(V(), Y, 1.6f)); k.prism(q, -.25f, w / 2 - .3f, .09f); }  // cracked through and slipped
    }
}

int main(int argc, char** argv) {
    Shop shop(argc, argv); const string how = "origin in the middle of the opening's bottom edge on the room's wall face, x into the room; glass 30 back"; auto wet = [](V p, V) { return .35f * ease(35, 0, p.z); }; auto damp = [](V p, V) { return .55f * ease(60, 4, p.z) * (.5f + .5f * Noise(p * .09f)); };
    shop.piece("h_window_ward", [](Kit& k) { ward(k, false); }, "steel window 150 x 260, hopper hanging open, two panes out; " + how, "", 12, wet, damp);
    shop.piece("h_window_ward_b", [](Kit& k) { ward(k, true); }, "the same boarded up from inside, planks 175 wide on the wall face; " + how, "", 12, wet, damp);
    shop.piece("h_window_court", court, "steel window 170 x 270 with a flat arch, springing at 235; " + how, "", 12, wet, damp);
    shop.piece("h_sill", [](Kit& k) { sill(k, 150); }, "tiled sill for h_window_ward, same origin", "", 12);
    shop.piece("h_sill_court", [](Kit& k) { sill(k, 170); }, "tiled sill for h_window_court, same origin", "", 12);
    auto hole_ = [](float w, float z, float h) { return Ring{{-w / 2, z}, {w / 2, z}, {w / 2, z + h}, {-w / 2, z + h}}; };
    if (shop.has("h_window_ward") && shop.has("h_window_ward_b")) {
        Stage s; s.ground().wall_y(0, 60, -330, 330, 420, {}, {shifted(hole_(150, 95, 260), -120, 0), shifted(hole_(150, 95, 260), 120, 0)}); for (int i : {-1, 1}) { s.put_in(shop.made[i < 0 ? "h_window_ward" : "h_window_ward_b"], at(0, i * 120.f, 95)); s.put_in(shop.made["h_sill"], at(0, i * 120.f, 95)); } s.someone(V(80, -10, 0), 90);
        shop.photo("windows_1", s, {{V(430, -20, 165), V(0, 0, 190), 58}}, 1300, 900, 1);
        shop.photo("windows_2", s, {{V(120, -160, 160), V(-30, -125, 175), 55}, {V(110, -40, 165), V(-20, -120, 315), 40}, {V(75, 60, 150), V(-10, 125, 135), 58}, {V(-190, -150, 170), V(-30, -115, 190), 55}}, 760, 640);
    }
    if (shop.has("h_window_court")) {
        Ring o = {{-85, 60}, {85, 60}}; for (int i = 0; i <= 16; i++) { float x = 85 - 170 * i / 16.f; o.push_back({x, 60 + arch(x)}); }
        Stage s; s.ground().wall_y(0, 60, -250, 250, 420, {}, {o}); s.put_in(shop.made["h_window_court"], at(0, 0, 60)); s.put_in(shop.made["h_sill_court"], at(0, 0, 60)); s.someone(V(70, -140, 0), 90);
        shop.photo("windows_3", s, {{V(330, 40, 165), V(0, 0, 180), 62}, {V(75, 20, 170), V(-25, -5, 160), 48}, {V(85, 60, 120), V(-15, 40, 65), 50}, {V(-210, -60, 170), V(-30, 0, 190), 62}}, 760, 760);
    }
    return 0;
}
