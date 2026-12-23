// rooms.inl: how a room is put up. A room is a box with a style; doors and windows are given once by position and cut both walls they touch.
#pragma once
struct Style { const char* name; int wall, dado, floor, ceil, cap, skirt; float high, wear, dirt, wet; };  // high: height of the tiled part, cm
enum { CORRIDOR, DARKWAY, HALL, OFFICE, WARD, CLINIC, MORGUE, WASHROOM, FURNACE, STAIRS, UPSTAIRS, CELL, NURSERY, QUIET, LAB, CHAPEL, SORTING, STACKS, COURT, BAY, ROOFTOP, PASSAGE, THEATRE, STYLES };
static const Style STYLE[STYLES] = {
    {"Corridor", PAINT_CREAM, TILE_GREEN, CHECK, CEILING, MARBLE, TILE_GREEN, 150, .40f, .40f, .25f}, {"Darkway", PAINT_GREEN, TILE_GREEN, CHECK, CEILING, MARBLE, TILE_GREEN, 150, .50f, .55f, .45f},
    {"Hall", PAINT_CREAM, TILE_GREEN, CHECK, CEILING, MARBLE, TILE_GREEN, 165, .32f, .35f, .30f}, {"Office", PAINT_GREEN, -1, LINO, CEILING, -1, BOARDS, 0, .38f, .40f, .15f},
    {"Ward", PAINT_GREEN, TILE_WHITE, TERRAZZO, CEILING, MARBLE, TILE_WHITE, 135, .42f, .42f, .25f}, {"Clinic", PAINT_CREAM, TILE_WHITE, FLOOR_WHITE, CEILING, MARBLE, TILE_WHITE, 210, .34f, .42f, .25f},
    {"Morgue", TILE_TEAL, TILE_TEAL, QUARRY, CEILING, -1, TILE_TEAL, 0, .30f, .5f, .65f}, {"Washroom", BRICK_WHITE, TILE_WHITE, QUARRY, CONCRETE_WALL, MARBLE, TILE_WHITE, 210, .42f, .5f, .6f},
    {"Furnace", BRICK_RED, -1, SCREED, CONCRETE_WALL, -1, -1, 0, .30f, .7f, .3f}, {"Stairs", PAINT_CREAM, TILE_GREEN, TERRAZZO, CEILING, MARBLE, TILE_GREEN, 150, .42f, .45f, .3f},
    {"Upstairs", PAINT_GREEN, TILE_WHITE, LINO, CEILING, MARBLE, TILE_WHITE, 135, .52f, .5f, .4f}, {"Cell", FOAM, -1, FOAM, CEILING, -1, -1, 0, .25f, .45f, .2f},
    {"Nursery", PAINT_BLUE, -1, LINO, CEILING, -1, BOARDS, 0, .42f, .4f, .25f}, {"Quiet", FOAM, -1, FOAM, FOAM, -1, -1, 0, .1f, .3f, 0},
    {"Lab", PAINT_CREAM, TILE_WHITE, LINO, CEILING, MARBLE, TILE_WHITE, 135, .36f, .4f, .2f}, {"Chapel", PLASTER, -1, MARBLE, CEILING, -1, MARBLE, 0, .34f, .35f, .3f},
    {"Sorting", BRICK_WHITE, BRICK_WORKS, SCREED, CONCRETE_WALL, MARBLE, -1, 240, .40f, .5f, .2f}, {"Stacks", WALL_IRON, CONCRETE_WALL, CONCRETE, -1, MARBLE, -1, 340, .36f, .5f, .25f},
    {"Court", BRICK_RED, MARBLE, SNOW, -1, MARBLE, -1, 70, .26f, .45f, .5f}, {"Bay", BRICK_RED, MARBLE, YARD, CONCRETE_WALL, MARBLE, -1, 70, .28f, .5f, .4f},
    {"Rooftop", BRICK_RED, -1, SNOW, -1, MARBLE, -1, 0, .3f, .5f, .4f}, {"Passage", TILE_WHITE, TILE_WHITE, FLOOR_WHITE, CEILING, -1, -1, 0, .30f, .45f, .2f},
    {"Theatre", PAINT_CREAM, TILE_GREEN, TERRAZZO, CEILING, -1, -1, 0, .30f, .42f, .3f}};

struct Leak { float x, y, r, k; };
struct Room { string name; V lo, hi; int style; float spring = 0, texel = 7; int open = 0; int bare = 0; vector<Leak> leaks; V seed; bool roofless = false; };  // open: bits of sides without a wall; bare: 1 no floor, 2 no ceiling
enum { DOUBLE, SINGLE, CELLDOOR, ARCH, WARDWIN, COURTWIN, GOODS, HIGHWIN, HATCH, GAP };
struct Kind { float w, h, sill, rise; };
static const Kind KIND[] = {{200, 310, 0, 0}, {110, 230, 0, 0}, {95, 210, 0, 0}, {300, 320, 0, 0}, {150, 260, 95, 0}, {170, 270, 60, 35}, {450, 500, 0, 0}, {240, 420, 640, 60}, {220, 120, 105, 0}, {200, 250, 0, 0}};
struct Door { int kind, axis, a, b; float x, y, z, w, h, sill, rise, pa, pb; };  // axis 0: the wall faces x. a: room on the low side, b: on the high side, -1 outside. pa, pb: their wall planes
struct Hole { Poly shape; float z0, z1; };  // cut through every floor and ceiling between these heights
static vector<Room> rooms; static vector<Door> doors; static vector<Hole> holes;

inline int room(const char* n, float x0, float y0, float x1, float y1, float z, float h, int style, float spring = 0) { Room r; r.name = n; r.lo = V(x0, y0, z) * 100.f; r.hi = V(x1, y1, z + h) * 100.f; r.style = style; r.spring = spring * 100; uint32_t s = 7; for (const char* c = n; *c; c++) s = s * 131 + uint8_t(*c); r.seed = V(float(s % 997), float(s / 997 % 991), float(s / 98809 % 977)) * .37f; r.roofless = STYLE[style].ceil < 0; rooms.push_back(r); return int(rooms.size()) - 1; }
inline Room& at(const char* n) { for (auto& r : rooms) if (r.name == n) return r; printf("no room called %s\n", n); exit(1); }
inline Door* door(int kind, float x, float y, float z = 0, float w = 0, float h = 0) {
    Kind k = KIND[kind]; Door d; d.kind = kind; d.x = x * 100; d.y = y * 100; d.z = z * 100; d.w = w ? w * 100 : k.w; d.h = h ? h * 100 : k.h; d.sill = k.sill; d.rise = k.rise; float best = 1e9f; d.a = d.b = -1; d.axis = 0; float mid = d.z + d.sill + 20;
    for (int ax = 0; ax < 2; ax++) { int a = -1, b = -1; float at = ax ? d.y : d.x, other = ax ? d.x : d.y; for (int i = 0; i < int(rooms.size()); i++) { auto& r = rooms[i]; if (mid < r.lo.z || mid > r.hi.z) continue; float l = ax ? r.lo.y : r.lo.x, h_ = ax ? r.hi.y : r.hi.x, m = ax ? r.lo.x : r.lo.y, n = ax ? r.hi.x : r.hi.y; if (other < m || other > n) continue; if (std::fabs(h_ - at) < 135 && (a < 0 || std::fabs(h_ - at) < std::fabs((ax ? rooms[a].hi.y : rooms[a].hi.x) - at))) a = i; if (std::fabs(l - at) < 135 && (b < 0 || std::fabs(l - at) < std::fabs((ax ? rooms[b].lo.y : rooms[b].lo.x) - at))) b = i; }
        if (a < 0 && b < 0) continue; float s = (a < 0 ? 200 : std::fabs((ax ? rooms[a].hi.y : rooms[a].hi.x) - at)) + (b < 0 ? 200 : std::fabs((ax ? rooms[b].lo.y : rooms[b].lo.x) - at)); if (s < best) best = s, d.a = a, d.b = b, d.axis = ax; }
    if (best > 1e8f) { printf("no wall for the opening at %.1f %.1f %.1f\n", x, y, z); return nullptr; }
    d.pa = d.a >= 0 ? (d.axis ? rooms[d.a].hi.y : rooms[d.a].hi.x) : (d.axis ? rooms[d.b].lo.y : rooms[d.b].lo.x) - 55; d.pb = d.b >= 0 ? (d.axis ? rooms[d.b].lo.y : rooms[d.b].lo.x) : d.pa + 55; doors.push_back(d); return &doors.back();
}

const float EDGE = 1.4f;  // plaster is never sharp
struct Side { V o, u, n; float L; };
inline Side side(const Room& r, int s) { if (s == 0) return {r.lo, V(0, 1, 0), V(1, 0, 0), r.hi.y - r.lo.y}; if (s == 1) return {V(r.hi.x, r.lo.y, r.lo.z), V(0, 1, 0), V(-1, 0, 0), r.hi.y - r.lo.y}; if (s == 2) return {r.lo, V(1, 0, 0), V(0, 1, 0), r.hi.x - r.lo.x}; return {V(r.lo.x, r.hi.y, r.lo.z), V(1, 0, 0), V(0, -1, 0), r.hi.x - r.lo.x}; }
// Outline of an opening, centred on 0: left foot, up, over, right foot. grow makes it bigger all round.
inline Poly outline(const Door& d, float grow) { float w = d.w / 2 + grow, top = d.sill + d.h + grow, low = d.sill > 0 ? d.sill - grow : d.sill; Poly o = {{-w, low}}; if (d.rise > 0) { float R = (w * w + d.rise * d.rise) / (2 * d.rise), a = std::asin(w / R); for (int i = 0; i <= 12; i++) { float q = -a + 2 * a * i / 12; o.push_back({R * std::sin(q), top - R + R * std::cos(q)}); } } else { o.push_back({-w, top}); o.push_back({w, top}); } o.push_back({w, low}); return o; }

struct Age { const Room* r; float H; vector<Poly> sills; };
// What fifteen years of water and boots have done at a point: wear, grime, wet, shade.
inline void age(const Room& R, V p, V n, float* c) {
    const Style& S = STYLE[R.style]; float H = R.hi.z - R.lo.z, h = p.z - R.lo.z, big = fbm(p * .0017f + R.seed), mid = fbm(p * .0061f + R.seed * 1.7f), fine = fbm(p * .021f + R.seed * .6f), dx = min(p.x - R.lo.x, R.hi.x - p.x), dy = min(p.y - R.lo.y, R.hi.y - p.y), corner = max(dx, dy), wall = min(dx, dy);
    float wear = S.wear + big * .75f + mid * .34f + fine * .12f, dirt = S.dirt + mid * .35f + fine * .3f, wet = 0;
    for (auto& l : R.leaks) { float d = len(p.x - l.x, p.y - l.y); if (n.z > .5f) wet = max(wet, l.k * std::exp(-d * d / (l.r * l.r * 3.4f)) * (1 + mid * 1.2f)); else if (n.z < -.3f) { float k = l.k * std::exp(-d * d / (l.r * l.r * 1.6f)); wear += k * .55f; wet = max(wet, k); } else { float k = l.k * std::exp(-d * d / (l.r * l.r * .55f)) * (.45f + .55f * h / H); wear += k * .42f; dirt += k * .3f; wet = max(wet, k); } }
    if (std::fabs(n.z) < .5f) { wear += .20f * std::exp(-h / 40) + .16f * std::exp(-(H - h) / 55); dirt += .55f * std::exp(-h / 22) + .22f * std::exp(-corner / 30) + .18f * std::exp(-(H - h) / 40) - .08f; wet += S.wet * .5f * std::exp(-h / 28); }
    else if (n.z > 0) { bool narrow = min(R.hi.x - R.lo.x, R.hi.y - R.lo.y) < 460; float lane = narrow ? std::exp(-std::pow((min(R.hi.x - R.lo.x, R.hi.y - R.lo.y) * .5f - wall) / 95, 2.f)) : 0; dirt += .60f * std::exp(-wall / 38) - .34f * lane; wear += .18f * lane + .10f * std::exp(-wall / 25) - .10f; wet = max(wet, S.wet * sat(mid * 1.9f - .28f)); }
    else { wear += .10f - .05f * std::exp(-wall / 60); dirt += .2f * std::exp(-wall / 45); }
    c[0] = sat(wear); c[1] = sat(dirt); c[2] = sat(wet); c[3] = sat(.5f + big * .8f);
}

inline Shell raise(int id) {
    const Room& R = rooms[id]; const Style& S = STYLE[R.style]; Shell M(R.name, R.texel); V D = R.hi - R.lo; float H = D.z, step = R.texel > 11 ? 120.f : 55.f; bool vault = R.spring > 0, alongx = D.x > D.y; float span_ = alongx ? D.y : D.x, rise = H - R.spring, rad = vault ? (span_ * span_ / 4 + rise * rise) / (2 * rise) : 1;
    auto dirty = [&R](V p, V n, float* c) { age(R, p, n, c); }; auto arch = [&](float t) { t -= span_ / 2; return H - rad + std::sqrt(max(rad * rad - t * t, 0.f)); };
    vector<Poly> up, down; for (auto& h : holes) { Poly q; for (auto& p : h.shape) q.push_back({p.x - R.lo.x, p.y - R.lo.y}); if (R.lo.z > h.z0 && R.lo.z < h.z1) down.push_back(q); if (R.hi.z > h.z0 && R.hi.z < h.z1) up.push_back(q); }
    auto edges = [&](float L, bool y, const vector<Poly>& hs) { vector<float> m = {0, L}; for (auto& h : hs) { float a = 1e9f, b = -1e9f; for (auto& p : h) a = min(a, y ? p.y : p.x), b = max(b, y ? p.y : p.x); if (a > 1 && a < L - 1) m.push_back(a); if (b > 1 && b < L - 1) m.push_back(b); } return m; };
    // floor
    if (!(R.bare & 1)) { int f = S.floor; M.panel(M.sheet(D.x, D.y), Shell::lines(edges(D.x, false, down), step * 1.2f), Shell::lines(edges(D.y, true, down), step * 1.2f), down, [&](float u, float v, V& p, V& n) { p = R.lo + V(u, v, 0); n = V(0, 0, 1); }, [f](float, float) { return f; }, dirty, [&](float u, float v) { return P2{R.lo.x + u, R.lo.y + v}; }); }
    // ceiling
    if (S.ceil >= 0 && !(R.bare & 2)) {
        int f = S.ceil; vector<float> A, B; if (vault) { float a = std::asin(span_ / 2 / rad); vector<float> t; for (int i = 0; i <= 14; i++) t.push_back(span_ / 2 + rad * std::sin(-a + 2 * a * i / 14)); t[0] = 0; t[14] = span_; if (alongx) { A = Shell::lines(edges(D.x, false, up), step); B = t; } else { A = t; B = Shell::lines(edges(D.y, true, up), step); } } else { A = Shell::lines(edges(D.x, false, up), step * 1.2f); B = Shell::lines(edges(D.y, true, up), step * 1.2f); }
        M.panel(M.sheet(D.x, D.y), A, B, up, [&](float u, float v, V& p, V& n) { p = R.lo + V(u, v, H); n = V(0, 0, -1); if (vault) { float t = alongx ? v : u, z = arch(t), s = (t - span_ / 2) / rad, c = std::sqrt(max(1 - s * s, 0.f)); p.z = R.lo.z + z; n = alongx ? V(0, -s, -c) : V(-s, 0, -c); } }, [f](float, float) { return f; }, dirty, [&](float u, float v) { float t = alongx ? v : u, k = vault ? rad * std::asin(clampf((t - span_ / 2) / rad, -1, 1)) : t; return alongx ? P2{R.lo.x + u, k} : P2{k, R.lo.y + v}; });
    }
    // walls
    for (int s = 0; s < 4; s++) {
        if (R.open >> s & 1) continue; Side W = side(R, s); bool end = vault && (alongx ? s < 2 : s > 1); float top = vault ? R.spring : H; vector<Poly> cuts; vector<float> mu = {0, W.L}, mv = {0, top}; float tile = S.dado >= 0 && S.high > 0 ? S.high : 0; if (tile) mv.push_back(tile); vector<std::array<float, 4>> gaps;
        for (auto& d : doors) { bool a = d.a == id && (d.axis ? s == 3 : s == 1), b = d.b == id && (d.axis ? s == 2 : s == 0); if (!a && !b) continue; float u = d.axis ? d.x - R.lo.x : d.y - R.lo.y, z = d.z - R.lo.z; Poly q = outline(d, EDGE); float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (auto& p : q) { p.x += u; p.y += z; x0 = min(x0, p.x); x1 = max(x1, p.x); y0 = min(y0, p.y); y1 = max(y1, p.y); } if (area(q) < 0) std::reverse(q.begin(), q.end()); cuts.push_back(q); gaps.push_back({x0, x1, y0, y1}); for (float m : {x0, x1}) if (m > .5f && m < W.L - .5f) mu.push_back(m); for (float m : {y0, y1, y1 - d.rise - EDGE}) if (m > .5f && m < top - .5f) mv.push_back(m); }
        int wall = S.wall, dado = S.dado, ch = M.sheet(W.L, H + 2); auto spot = [&](float u, float v, V& p, V& n) { p = W.o + W.u * u + V(0, 0, v); n = W.n; };
        auto dirtier = [&](V p, V n, float* c) { age(R, p, n, c); float u = dot(p - W.o, W.u), v = p.z - R.lo.z; for (auto& g : gaps) if (g[2] > 20) { float in = min(u - g[0], g[1] - u); if (in > -25 && v < g[2]) { float k = ease(-25, 12, in) * std::exp(-(g[2] - v) / 85); c[1] = sat(c[1] + .45f * k); c[0] = sat(c[0] + .28f * k); c[2] = max(c[2], .5f * k); } } else { float d = min(std::fabs(u - g[0]), std::fabs(u - g[1])); if (v < 210) c[1] = sat(c[1] + .30f * std::exp(-d / 22) * std::exp(-std::fabs(v - 110) / 60)); } };
        M.panel(ch, Shell::lines(mu, step), Shell::lines(mv, step), cuts, spot, [&](float, float v) { return v < tile ? dado : wall; }, dirtier, [&](float u, float v) { return P2{(W.u.x > .5f ? R.lo.x : R.lo.y) + u, -v}; });
        if (end) { vector<float> u = Shell::lines({0, W.L}, W.L / 14); M.layer++; M.panel(ch, u, {0, .5f, 1}, {}, [&](float a, float q, V& p, V& n) { p = W.o + W.u * a + V(0, 0, R.spring + q * (arch(a) - R.spring)); n = W.n; }, [&](float, float) { return wall; }, dirty, [&](float a, float q) { return P2{a, -(R.spring + q * (arch(a) - R.spring))}; }); }
        // mouldings run from opening to opening
        auto runs = [&](float z) { vector<P2> o = {{0, W.L}}; for (auto& g : gaps) if (g[2] < z + 1 && g[3] > z - 1) { vector<P2> n; for (auto& r : o) { if (g[1] <= r.x || g[0] >= r.y) { n.push_back(r); continue; } if (g[0] - r.x > 3) n.push_back({r.x, g[0]}); if (r.y - g[1] > 3) n.push_back({g[1], r.y}); } o = n; } return o; };
        if (tile && S.cap >= 0) for (auto& r : runs(tile)) M.strip(S.cap, W.o + W.u * r.x, W.o + W.u * r.y, W.n, {{0, tile + 6.5f}, {1.4f, tile + 5.6f}, {2.5f, tile + 4.4f}, {3.0f, tile + 2.8f}, {2.6f, tile + 1.2f}, {1.4f, tile + .3f}, {0, tile}}, dirtier, r.x, 0, ch);
        if (S.skirt >= 0) for (auto& r : runs(4)) M.strip(S.skirt, W.o + W.u * r.x, W.o + W.u * r.y, W.n, {{0, 15}, {.9f, 14.4f}, {1.5f, 13.2f}, {1.6f, 5}, {2.4f, 2.4f}, {4.4f, .5f}, {6.5f, 0}}, dirtier, r.x, 0, ch);
    }
    // ribs of the vault
    if (vault) { float L = alongx ? D.x : D.y, x0 = alongx ? R.lo.x : R.lo.y; for (int i = -8; i < 20; i++) { float x = -6640 + 405.333f * i - x0; if (x < -5 || x > L + 5) continue; x = clampf(x, 16, L - 16); bool blocked = false; for (auto& d : doors) if ((d.a == id || d.b == id) && d.axis == int(alongx) && std::fabs((alongx ? d.x - R.lo.x : d.y - R.lo.y) - x) < d.w / 2 + 24) blocked = true; if (blocked) continue;
            const float w = 15, deep = 8, e = 1.2f; auto path = [&](float off, vector<V>& P, vector<V>& N) { float a = std::asin(span_ / 2 / rad), r = rad - off; auto add = [&](float t, float z, float nt, float nz) { P.push_back(alongx ? V(0, t, z) : V(t, 0, z)); N.push_back(alongx ? V(0, nt, nz) : V(nt, 0, nz)); }; add(off, 0, 1, 0); add(off, R.spring - 30, 1, 0); for (int k = 0; k <= 12; k++) { float q = -a + 2 * a * k / 12, t = span_ / 2 + r * std::sin(q); t = clampf(t, off, span_ - off); add(t, H - rad + r * std::cos(q), -std::sin(q), -std::cos(q)); } add(span_ - off, R.spring - 30, -1, 0); add(span_ - off, 0, -1, 0); };
            vector<V> a, b, c, na, nb, nc; path(0, a, na); path(deep - e, b, nb); path(deep, c, nc); V X = alongx ? V(1, 0, 0) : V(0, 1, 0), O = R.lo + X * x; auto at_ = [&](const vector<V>& q, float k) { vector<V> o; for (auto& p : q) o.push_back(O + p + X * k); return o; }; auto all = [&](V v) { return vector<V>(a.size(), v); };
            for (float g : {-1.f, 1.f}) { M.between(S.wall, at_(a, g * w), at_(b, g * w), all(X * g), all(X * g), dirty, deep); vector<V> m; for (auto& q : nc) m.push_back(unit(q + X * g)); M.between(S.wall, at_(b, g * w), at_(c, g * (w - e)), all(X * g), nc, dirty, 2, true); } M.between(S.wall, at_(c, -(w - e)), at_(c, w - e), nc, nc, dirty, w * 2, true); if (up.size()) { vector<V> top; for (auto& q : na) top.push_back(-q); M.between(S.wall, at_(a, -w), at_(a, w), top, top, dirty, w * 2, true); } } }  // under a broken floor the ribs are seen from above as well
    // reveals belong to the room on the low side
    for (auto& d : doors) { if (!(d.a == id || (d.a < 0 && d.b == id))) continue; V U = d.axis ? V(1, 0, 0) : V(0, 1, 0), N = d.axis ? V(0, 1, 0) : V(1, 0, 0), O = d.axis ? V(d.x, 0, d.z) : V(0, d.y, d.z); Poly in = outline(d, 0), ex = outline(d, EDGE); vector<V> A, B, a, b, nn, na, nb;
        for (size_t i = 0; i + 1 < in.size(); i++) { P2 t = unit(in[i + 1] - in[i]); V n = U * t.y - V(0, 0, 1) * t.x; for (int k = 0; k < 2; k++) { P2 p = in[i + k], q = ex[i + k]; A.push_back(O + U * q.x + V(0, 0, q.y) + N * d.pa); a.push_back(O + U * p.x + V(0, 0, p.y) + N * (d.pa + EDGE)); b.push_back(O + U * p.x + V(0, 0, p.y) + N * (d.pb - EDGE)); B.push_back(O + U * q.x + V(0, 0, q.y) + N * d.pb); nn.push_back(n); } }
        vector<V> fa(nn.size(), N * -1.f), fb(nn.size(), N); int m = S.wall; bool tiled = S.dado == TILE_WHITE && S.high > 200; if (tiled) m = S.dado; M.between(m, A, a, fa, nn, dirty, 2); M.between(m, a, b, nn, nn, dirty, d.pb - d.pa); M.between(m, b, B, nn, fb, dirty, 2);
        float w = d.w / 2 + EDGE; bool sill = d.sill > 0; int fl = sill ? MARBLE : S.floor >= 0 ? S.floor : MARBLE; float z = sill ? d.sill : 0; vector<V> p = {O + U * -w + V(0, 0, z) + N * d.pa, O + U * w + V(0, 0, z) + N * d.pa}, q = {p[0] + N * (d.pb - d.pa), p[1] + N * (d.pb - d.pa)}, z1(2, V(0, 0, 1)); M.between(fl, p, q, z1, z1, dirty, d.pb - d.pa); if (sill) { V down(0, 0, -EDGE * 2); M.between(fl, {p[0] + down, p[1] + down}, p, fa, fa, dirty, 3); M.between(fl, {q[0] + down, q[1] + down}, q, fb, fb, dirty, 3); } }
    return M;
}
