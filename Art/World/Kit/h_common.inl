// h_common.inl: what the hospital pieces share: dented sheet, screws, hinges, lettering, weathering, and the shop that builds and photographs them.
#pragma once
#include "h_look.inl"

inline float dice(int a, int b = 0, int c = 0) { return Hash(a + 11, b + 7, c + 3); }  // 0..1, the same every time
inline float vary(float v, float by, int a, int b = 0) { return v + by * (2 * dice(a, b, 91) - 1); }
inline Pose facing(V t, V x, V y) { return axes(t, x, y, cross(x, y)); }  // local z looks out of the drawing
inline Pose spin(V t, V axis, float deg) {  // turned about any axis
    float a = deg * PI / 180, c = std::cos(a), s = std::sin(a); axis = unit(axis); Pose p; p.t = t; V e[3] = {X, Y, Z}; for (int i = 0; i < 3; i++) p.m[i] = e[i] * c + cross(axis, e[i]) * s + axis * (dot(axis, e[i]) * (1 - c)); return p;
}
inline Pose about(V p, V axis, float deg) { return at(p.x, p.y, p.z) * spin(V(), axis, deg) * at(-p.x, -p.y, -p.z); }  // turned about an axis through p
inline V outward(V n) { return std::fabs(n.z) < .9f ? Z : X; }

inline bool mirrored(const Kit& k) { return dot(cross(k.here.m[0], k.here.m[1]), k.here.m[2]) < 0; }

// Splits every edge longer than `longest`, both neighbours at once, so that dirt and dents have corners to sit on.
inline void refine(Mesh& m, float longest) {
    for (int pass = 0; pass < 12; pass++) {
        std::map<array<int, 2>, int> cut; auto key = [](int a, int b) { return array<int, 2>{min(a, b), max(a, b)}; };
        for (auto& f : m.t) { int w = 0; float l = 0; for (int e = 0; e < 3; e++) { float g = len(m.p[f[e]] - m.p[f[(e + 1) % 3]]); if (g > l) l = g, w = e; } if (l > longest) cut.emplace(key(f[w], f[(w + 1) % 3]), -1); }
        if (cut.empty()) return; for (auto& c : cut) { c.second = int(m.p.size()); m.p.push_back((m.p[c.first[0]] + m.p[c.first[1]]) * .5f); }
        vector<Tri> o; for (auto& f : m.t) {
            int q[3], n = 0; for (int e = 0; e < 3; e++) { auto it = cut.find(key(f[e], f[(e + 1) % 3])); q[e] = it == cut.end() ? -1 : it->second; n += q[e] >= 0; }
            if (!n) o.push_back(f); else if (n == 3) { o.push_back({f[0], q[0], q[2]}); o.push_back({q[0], f[1], q[1]}); o.push_back({q[2], q[1], f[2]}); o.push_back({q[0], q[1], q[2]}); }
            else if (n == 1) { int e = q[0] >= 0 ? 0 : q[1] >= 0 ? 1 : 2; o.push_back({f[e], q[e], f[(e + 2) % 3]}); o.push_back({q[e], f[(e + 1) % 3], f[(e + 2) % 3]}); }
            else { int e = q[0] < 0 ? 0 : q[1] < 0 ? 1 : 2, a = f[e], b = f[(e + 1) % 3], c = f[(e + 2) % 3], bc = q[(e + 1) % 3], ca = q[(e + 2) % 3]; o.push_back({ca, bc, c}); if (len2(m.p[a] - m.p[bc]) < len2(m.p[b] - m.p[ca])) { o.push_back({a, b, bc}); o.push_back({a, bc, ca}); } else { o.push_back({a, b, ca}); o.push_back({b, bc, ca}); } }
        }
        m.t = o;
    }
}

// ---- sheet metal with a story: a rectangle in local x,y whose height along z is high(x, y). gone(x, y) cuts it away. Flat parts cost next to nothing. feel: how far apart the slope is measured, wide for soft things.
inline void relief(Kit& k, float x0, float y0, float x1, float y1, float cell, int budget, const function<float(float, float)>& high, const function<bool(float, float)>& gone = nullptr, bool both = false, bool upright = false, float longest = 1e9f, float feel = 0) {
    int nx = max(1, int((x1 - x0) / cell + .5f)), ny = max(1, int((y1 - y0) / cell + .5f)); Mesh m; vector<V> flat;
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { float x = mix(x0, x1, float(i) / nx), y = mix(y0, y1, float(j) / ny); m.p.push_back(V(x, y, high(x, y))); }
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
        int a = j * (nx + 1) + i, b = a + 1, c = a + nx + 2, d = a + nx + 1; auto off = [&](int q, int r, int s) { V g = (m.p[q] + m.p[r] + m.p[s]) / 3; return gone && gone(g.x, g.y); };
        if ((i + j) & 1) { if (!off(a, b, c)) m.t.push_back({a, c, b}); if (!off(a, c, d)) m.t.push_back({a, d, c}); } else { if (!off(a, b, d)) m.t.push_back({a, d, b}); if (!off(b, c, d)) m.t.push_back({b, d, c}); }
    }
    m.tidy(); m = reduce(m, max(2, int(budget * (k.level == 0 ? 1.f : k.level == 1 ? .34f : .07f)))); if (longest < 1e8f && k.level < 2) { size_t n = m.p.size(); refine(m, longest * (k.level ? 2.2f : 1)); for (size_t i = n; i < m.p.size(); i++) m.p[i].z = high(m.p[i].x, m.p[i].y); } float e = feel > 0 ? feel : max(.05f, cell * .3f);
    for (int s = 0; s < (both ? 2 : 1); s++) {
        int base = int(k.v.size()); float g = s ? -1.f : 1.f;
        for (auto& p : m.p) { float l = high(p.x - e, p.y), r = high(p.x + e, p.y), d = high(p.x, p.y - e), u = high(p.x, p.y + e); k.put(V(p.x, p.y, p.z - s * .05f), V(-(r - l) / (2 * e), -(u - d) / (2 * e), 1) * g, sat((4 * p.z - l - r - d - u) / (e * e) * .9f * g - .08f), upright ? p.y : p.x, upright ? p.x : p.y); }
        for (auto& f : m.t) k.tri(base + f[0], base + f[1], base + f[2]);
    }
}
inline float dent(float x, float y, float cx, float cy, float rx, float ry, float deep, float deg = 0) {  // a knock with a low burr round it
    float a = deg * PI / 180, u = ((x - cx) * std::cos(a) + (y - cy) * std::sin(a)) / rx, v = (-(x - cx) * std::sin(a) + (y - cy) * std::cos(a)) / ry, q = u * u + v * v; return q > 9 ? 0 : deep * (-std::exp(-q * 1.4f) + .22f * std::exp(-(std::sqrt(q) - 1.25f) * (std::sqrt(q) - 1.25f) * 7));
}

inline void ribbon(Kit& k, V a, V b, float w, V n) { V s = unit(cross(b - a, n)) * (w / 2); for (int f = 0; f < 2; f++) { V m = f ? -n : n; int i = k.put(a - s, m, .2f, 0, 0); k.put(b - s, m, .2f, len(b - a), 0); k.put(b + s, m, .2f, len(b - a), w); k.put(a + s, m, .2f, 0, w); k.quad(i, i + 1, i + 2, i + 3); } }

// ---- small heads. They vanish from level 1 on unless they are big.
inline void rivet(Kit& k, V p, V out, float r = .7f, float high = .45f, int n = 7) {
    if (k.level == 2 || (k.level == 1 && r < 1.1f)) return; if (k.level) n = 5; auto h = k.into(aim(p, out, outward(out))); int c = k.put(V(0, 0, high), Z, .7f, 0, 0);
    for (int i = 0; i < n; i++) { float a = 2 * PI * (i + .5f) / n, x = std::cos(a), y = std::sin(a); k.put(V(x * r * .68f, y * r * .68f, high * .74f), V(x, y, 1.1f), .55f, x * r, y * r); k.put(V(x * r, y * r, 0), V(x, y, .12f), .1f, x * r * 1.4f, y * r * 1.4f); }
    for (int i = 0; i < n; i++) { int a = c + 1 + 2 * i, b = c + 1 + 2 * ((i + 1) % n); k.tri(c, a, b); k.quad(a, a + 1, b + 1, b); }
}
inline void slotted(Kit& k, V p, V out, float r = .42f, float high = .16f, float deg = 999) {  // flat slotted screw, the slot turned any way it likes
    if (!k.fine()) return; if (deg > 990) deg = 360 * dice(int(p.x * 7), int(p.y * 7), int(p.z * 7)); auto h = k.into(aim(p, out, outward(out)) * spin(V(), Z, deg)); k.lathe({{r, 0}, {r * .84f, high}, {0, high}}, 8);
    int was = k.slot, tint = k.tint; k.use(RUBBER); int a = k.put(V(-r * .8f, -r * .13f, high + .012f), Z, 0, 0, 0); k.put(V(r * .8f, -r * .13f, high + .012f), Z, 0, 1, 0); k.put(V(r * .8f, r * .13f, high + .012f), Z, 0, 1, .2f); k.put(V(-r * .8f, r * .13f, high + .012f), Z, 0, 0, .2f); k.quad(a, a + 1, a + 2, a + 3); k.use(was, tint);
}
inline void hexhead(Kit& k, V p, V out, float across, float high) { if (k.level == 2 || (k.level == 1 && across < 2.4f)) return; auto h = k.into(aim(p, out, outward(out))); k.prism(circle(across / std::sqrt(3.f), 6), -.1f, high, high * .12f, {}, 2); }  // a plain nut, for places nobody gets close to
inline void hole(Kit& k, V p, float r = .3f, V out = Z) { if (!k.fine()) return; int was = k.slot, tint = k.tint; auto h = k.into(aim(p, out, outward(out))); k.use(RUBBER).lathe({{r, .012f}, {0, .012f}}, 7); k.use(was, tint); }  // an empty screw hole
inline void row(V a, V b, int n, const function<void(V, int)>& f) { for (int i = 0; i < n; i++) f(n > 1 ? mix(a, b, float(i) / (n - 1)) : mix(a, b, .5f), i); }
// Screws round the edge of a rectangle in local x,y.
inline void round_edge(float x0, float y0, float x1, float y1, float step, const function<void(V)>& f) { int nx = max(1, int((x1 - x0) / step + .5f)), ny = max(1, int((y1 - y0) / step + .5f)); for (int i = 0; i <= nx; i++) { float x = mix(x0, x1, float(i) / nx); f(V(x, y0, 0)); f(V(x, y1, 0)); } for (int j = 1; j < ny; j++) { float y = mix(y0, y1, float(j) / ny); f(V(x0, y, 0)); f(V(x1, y, 0)); } }

// Splits long triangles of a finished kit from corner `from` on. Works by place, not by corner number, so neighbouring faces split together and nothing opens up.
inline void subdivide(Kit& k, float longest, size_t first_tri = 0) {
    auto id = [&](V p) { return array<int, 3>{int(std::lround(p.x * 50)), int(std::lround(p.y * 50)), int(std::lround(p.z * 50))}; }; typedef array<array<int, 3>, 2> Key; auto key = [&](int a, int b) { auto p = id(k.v[a].p), q = id(k.v[b].p); return p < q ? Key{p, q} : Key{q, p}; };
    for (int pass = 0; pass < 9; pass++) {
        std::map<Key, int> cut; for (size_t i = first_tri; i < k.t.size(); i++) { auto& f = k.t[i]; int w = 0; float l = 0; for (int e = 0; e < 3; e++) { float g = len(k.v[f[e]].p - k.v[f[(e + 1) % 3]].p); if (g > l) l = g, w = e; } if (l > longest) cut[key(f[w], f[(w + 1) % 3])] = 1; } if (cut.empty()) return;
        std::map<array<int, 2>, int> made; auto half = [&](int a, int b) { array<int, 2> q{min(a, b), max(a, b)}; auto it = made.find(q); if (it != made.end()) return it->second; Kit::Point x = k.v[a], y = k.v[b]; x.p = (x.p + y.p) * .5f; x.n = unit(x.n + y.n); for (int c = 0; c < 3; c++) x.c[c] = (x.c[c] + y.c[c]) * .5f; x.u = (x.u + y.u) * .5f; x.v = (x.v + y.v) * .5f; k.v.push_back(x); return made[q] = int(k.v.size()) - 1; };
        vector<array<int, 4>> o(k.t.begin(), k.t.begin() + first_tri); for (size_t i = first_tri; i < k.t.size(); i++) {
            auto f = k.t[i]; int q[3], n = 0, s = f[3]; for (int e = 0; e < 3; e++) { q[e] = cut.count(key(f[e], f[(e + 1) % 3])) ? half(f[e], f[(e + 1) % 3]) : -1; n += q[e] >= 0; }
            if (!n) o.push_back(f); else if (n == 3) { o.push_back({f[0], q[0], q[2], s}); o.push_back({q[0], f[1], q[1], s}); o.push_back({q[2], q[1], f[2], s}); o.push_back({q[0], q[1], q[2], s}); }
            else if (n == 1) { int e = q[0] >= 0 ? 0 : q[1] >= 0 ? 1 : 2; o.push_back({f[e], q[e], f[(e + 2) % 3], s}); o.push_back({q[e], f[(e + 1) % 3], f[(e + 2) % 3], s}); }
            else { int e = q[0] < 0 ? 0 : q[1] < 0 ? 1 : 2, a = f[e], b = f[(e + 1) % 3], c = f[(e + 2) % 3], bc = q[(e + 1) % 3], ca = q[(e + 2) % 3]; o.push_back({ca, bc, c, s}); if (len2(k.v[a].p - k.v[bc].p) < len2(k.v[b].p - k.v[ca].p)) { o.push_back({a, b, bc, s}); o.push_back({a, bc, ca, s}); } else { o.push_back({a, b, ca, s}); o.push_back({b, bc, ca, s}); } }
        } k.t = o;
    }
}

// ---- hinges, handles, wood
// A butt hinge whose pin is the origin's z axis. half: 1 belongs to the leaf (which starts at x = gap), 2 to the frame, 3 both. The plates sit on the edges, deep towards -y.
inline void butt_hinge(Kit& k, float z, float high, float deep, float r, int half, float gap) {
    auto h = k.into(at(0, 0, z)); if (k.level == 2) return; if (k.level == 1) { if (half & 2) k.rod(V(0, 0, 0), V(0, 0, high), r, 10); return; }
    const int N = 5; float step = high / N; for (int i = 0; i < N; i++) if (half & (i % 2 ? 1 : 2)) k.lathe({{0, i * step + .03f}, {r, i * step + .03f}, {r, (i + 1) * step - .03f}, {0, (i + 1) * step - .03f}}, 12, .06f);
    if (half & 2 && k.level < 2) for (int s : {-1, 1}) { auto g = k.into(axes(V(0, 0, s > 0 ? high : 0), X, Y * float(s), Z * float(s))); k.lathe({{r * .9f, 0}, {r * .9f, .15f}, {r * .45f, .3f}, {r * .62f, .6f}, {r * .4f, .9f}, {0, 1.0f}}, 10); }
    for (int s : {1, 2}) if (half & s) { float x = s == 1 ? gap : 0, d = s == 1 ? -1.f : 1.f; k.box(V(x - d * .1f, -deep, .05f), V(x + d * .06f, -.1f, high - .05f), .04f); if (k.fine()) for (int i = 0; i < 4; i++) slotted(k, V(x + d * .06f, -deep * (i % 2 ? .78f : .45f), high * (.14f + .24f * i)), X * d, .38f, .04f); }
}
// A lever handle in local axes: z out of the door, x the way the lever points, y up. droop: a tired spring.
inline void lever_handle(Kit& k, float droop, float reach = 11.5f) {
    auto h = k.into(spin(V(), Z, -droop)); if (k.level == 2) { k.box(V(-1, -1, 0), V(reach, 1, 5.5f), 0); return; } if (k.level == 1) { k.lathe({{2.1f, 0}, {1.7f, .8f}, {1, 1.2f}, {1, 4.6f}}, 12); k.sweep(oval(.62f, .92f, 6), {V(-.6f, 0, 5.2f), V(reach * .6f, .2f, 5.4f), V(reach, -.3f, 4.2f)}, false, 0, Y); return; }
    k.lathe({{2.1f, 0}, {2.1f, .3f}, {1.7f, .75f}, {1.15f, 1.0f}, {1.0f, 1.5f}, {1.0f, 4.0f}, {0, 4.0f}}, 18, .1f); vector<V> p = bend({V(0, 0, 3.6f), V(0, 0, 5.4f), V(reach * .55f, .25f, 5.5f), V(reach * .92f, -.1f, 5.1f), V(reach, -.35f, 4.0f)}, 1.5f, k.steps(6)); k.sweep(oval(.62f, .92f, k.sides(12)), p, false, 0, Y); { auto g = k.into(at(reach, -.35f, 3.7f)); k.lathe({{0, -.75f}, {.5f, -.6f}, {.85f, 0}, {.6f, .55f}, {0, .7f}}, 12); }
}
inline void keyhole(Kit& k, float s = 1) { if (!k.fine()) return; int was = k.slot, tint = k.tint; k.use(RUBBER).lathe({{.42f * s, .012f}, {0, .012f}}, 9); k.prism(Ring{{.17f * s, 0}, {.3f * s, -1.4f * s}, {-.3f * s, -1.4f * s}, {-.17f * s, 0}}, -.05f, .012f, 0, {}, 2); k.use(was, tint); }
// A raised and fielded panel in local x,y, grain along y: groove, slope, flat field.
inline void fielded(Kit& k, float x0, float y0, float x1, float y1, float slope, float low, float high) {
    auto P = [&](float x, float y, float z, V n, float w = 0) { return k.put(V(x, y, z), n, w, y, x); }; float r = high - low; V n[4] = {unit(V(0, -r, slope)), unit(V(r, 0, slope)), unit(V(0, r, slope)), unit(V(-r, 0, slope))}; P2 o[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, i[4] = {{x0 + slope, y0 + slope}, {x1 - slope, y0 + slope}, {x1 - slope, y1 - slope}, {x0 + slope, y1 - slope}};
    for (int e = 0; e < 4; e++) { int f = (e + 1) % 4, a = P(o[e].x, o[e].y, low, n[e]); P(o[f].x, o[f].y, low, n[e]); P(i[f].x, i[f].y, high - .12f, n[e], .4f); P(i[e].x, i[e].y, high - .12f, n[e], .4f); k.quad(a, a + 1, a + 2, a + 3); int b = P(i[e].x, i[e].y, high - .12f, n[e], .4f); P(i[f].x, i[f].y, high - .12f, n[e], .4f); P(i[f].x, i[f].y, high, n[e], .4f); P(i[e].x, i[e].y, high, n[e], .4f); if (k.fine()) k.quad(b, b + 1, b + 2, b + 3); }
    float t = k.fine() ? high : high - .12f; int a = P(i[0].x, i[0].y, t, Z); P(i[1].x, i[1].y, t, Z); P(i[2].x, i[2].y, t, Z); P(i[3].x, i[3].y, t, Z); k.quad(a, a + 1, a + 2, a + 3);
}
// Coarse hair or straw sticking out of a tear: thin bent blades from round p, leaning along n.
inline void tuft(Kit& k, V p, V n, float r, float high, int blades, int seed, float w = .12f) { if (!k.fine()) return; V u = unit(cross(outward(n), n)), v = cross(n, u); for (int i = 0; i < blades; i++) { float a = 6.283f * dice(seed, i), q = r * std::sqrt(dice(seed, i, 2)); V d = u * std::cos(a) + v * std::sin(a), f = p + d * q, m = f + n * (high * (.5f + .3f * dice(seed, i, 3))) + d * (high * .3f), e = m + n * (high * (.5f * dice(seed, i, 4) - .15f)) + d * (high * (.3f + .5f * dice(seed, i, 5))); ribbon(k, f, m, w, cross(n, d)); ribbon(k, m, e, w * .7f, cross(n, d)); } }
// A torn sliver of wood from a to the point b.
inline void splinter(Kit& k, V a, V b, float w, float t) { auto h = k.into(lay(a, b)); float l = len(b - a); Ring q = {{-w / 2, -t / 2}, {w / 2, -t / 2}, {w * .45f, t / 2}, {-w * .4f, t / 2}}; P2 tip{w * .2f, -t * .1f}; for (int i = 0; i < 4; i++) { P2 p = q[i], r = q[(i + 1) % 4]; V n = unit(cross(V(r.x - p.x, r.y - p.y, 0), Z)); int c = k.put(V(p.x, p.y, 0), n, .2f, 0, p.x); k.put(V(r.x, r.y, 0), n, .2f, 0, r.x); k.put(V(r.x * .8f, r.y * .7f, l * .6f), n, .3f, l * .6f, r.x); k.put(V(p.x * .8f, p.y * .7f, l * .6f), n, .3f, l * .6f, p.x); k.put(V(tip.x, tip.y, l), n, .6f, l, tip.x); k.quad(c, c + 1, c + 2, c + 3); k.tri(c + 3, c + 2, c + 4); } }

// ---- lettering cut from strokes, in the manner of an old enamel sign. Height 1, baseline at y = 0.
struct Letter { float wide; vector<Ring> strokes; };
inline Letter letter(char c) {
    auto A = [](float x, float y, float a, float b, float d0, float d1, int n) { Ring o; for (int i = 0; i <= n; i++) { float t = (d0 + (d1 - d0) * i / n) * PI / 180; o.push_back({x + a * std::cos(t), y + b * std::sin(t)}); } return o; };
    auto J = [](Ring a, const Ring& b) { a.insert(a.end(), b.begin(), b.end()); return a; }; const float h = .07f, t = 1 - h;  // strokes run through the middle of the bar
    switch (c) {
    case 'A': return {.72f, {{{h, 0}, {.36f, t}, {.65f, 0}}, {{.16f, .28f}, {.56f, .28f}}}};
    case 'B': return {.62f, {J({{h, 0}, {h, t}, {.32f, t}}, J(A(.32f, .745f, .19f, .185f, 90, -90, 6), Ring{{h, .56f}})), J({{.30f, .53f}}, J(A(.33f, .30f, .22f, .23f, 90, -90, 7), Ring{{h, h}}))}};
    case 'C': return {.66f, {A(.36f, .5f, .29f, .43f, 48, 312, 14)}};
    case 'D': return {.68f, {J({{h, h}}, J({{h, t}, {.27f, t}}, J(A(.27f, .5f, .34f, .43f, 90, -90, 10), Ring{{h, h}})))}};
    case 'E': return {.55f, {{{.52f, t}, {h, t}, {h, h}, {.52f, h}}, {{h, .52f}, {.45f, .52f}}}};
    case 'F': return {.53f, {{{.52f, t}, {h, t}, {h, 0}}, {{h, .50f}, {.44f, .50f}}}};
    case 'G': return {.70f, {J(A(.36f, .5f, .29f, .43f, 48, 332, 14), Ring{{.62f, .46f}, {.40f, .46f}})}};
    case 'H': return {.68f, {{{h, 0}, {h, 1}}, {{.61f, 0}, {.61f, 1}}, {{h, .52f}, {.61f, .52f}}}};
    case 'I': return {.14f, {{{h, 0}, {h, 1}}}};
    case 'J': return {.46f, {J({{.39f, 1}}, A(.21f, .25f, .18f, .18f, 0, -165, 8))}};
    case 'K': return {.64f, {{{h, 0}, {h, 1}}, {{.60f, 1}, {h, .40f}}, {{.22f, .55f}, {.62f, 0}}}};
    case 'L': return {.51f, {{{h, 1}, {h, h}, {.50f, h}}}};
    case 'M': return {.80f, {{{h, 0}, {h, t}, {.40f, .22f}, {.73f, t}, {.73f, 0}}}};
    case 'N': return {.68f, {{{h, 0}, {h, t}, {.61f, h}, {.61f, 1}}}};
    case 'O': return {.72f, {J(A(.36f, .5f, .29f, .43f, 0, 360, 20), Ring{})}};
    case 'P': return {.60f, {J({{h, 0}, {h, t}, {.32f, t}}, J(A(.32f, .70f, .21f, .23f, 90, -90, 7), Ring{{h, .47f}}))}};
    case 'Q': return {.72f, {A(.36f, .5f, .29f, .43f, 0, 360, 20), {{.40f, .28f}, {.70f, -.04f}}}};
    case 'R': return {.64f, {J({{h, 0}, {h, t}, {.32f, t}}, J(A(.32f, .72f, .21f, .21f, 90, -90, 7), Ring{{h, .51f}})), {{.33f, .50f}, {.60f, 0}}}};
    case 'S': return {.60f, {J(A(.30f, .725f, .22f, .205f, 28, 262, 9), A(.30f, .285f, .23f, .215f, 82, -152, 9))}};
    case 'T': return {.60f, {{{.02f, t}, {.58f, t}}, {{.30f, t}, {.30f, 0}}}};
    case 'U': return {.68f, {J({{h, 1}}, J(A(.34f, .34f, .27f, .27f, 180, 360, 10), Ring{{.61f, 1}}))}};
    case 'V': return {.68f, {{{h, 1}, {.34f, h}, {.61f, 1}}}};
    case 'W': return {.96f, {{{h, 1}, {.27f, h}, {.48f, .80f}, {.69f, h}, {.89f, 1}}}};
    case 'X': return {.66f, {{{h, 0}, {.59f, 1}}, {{h, 1}, {.59f, 0}}}};
    case 'Y': return {.66f, {{{h, 1}, {.33f, .46f}, {.59f, 1}}, {{.33f, .46f}, {.33f, 0}}}};
    case 'Z': return {.60f, {{{.05f, t}, {.53f, t}, {.07f, h}, {.55f, h}}}};
    case '0': return {.60f, {A(.30f, .5f, .23f, .43f, 0, 360, 18)}};
    case '1': return {.36f, {{{.04f, .74f}, {.25f, .93f}, {.25f, 0}}}};
    case '2': return {.58f, {J(A(.29f, .69f, .22f, .24f, 160, -28, 9), Ring{{.08f, h}, {.55f, h}})}};
    case '3': return {.58f, {J(A(.28f, .72f, .21f, .21f, 150, -84, 8), A(.28f, .29f, .23f, .22f, 84, -150, 9))}};
    case '4': return {.62f, {{{.44f, 0}, {.44f, t}, {.05f, .27f}, {.60f, .27f}}}};
    case '5': return {.58f, {J({{.52f, t}, {.13f, t}, {.10f, .54f}}, A(.28f, .33f, .23f, .26f, 122, -150, 10))}};
    case '6': return {.60f, {A(.30f, .30f, .23f, .23f, 0, 360, 16), J({{.46f, t}}, Ring{{.24f, .68f}, {.085f, .38f}})}};
    case '7': return {.56f, {{{.04f, t}, {.50f, t}, {.18f, 0}}}};
    case '8': return {.60f, {A(.30f, .73f, .19f, .20f, 0, 360, 14), A(.30f, .29f, .23f, .22f, 0, 360, 16)}};
    case '9': return {.60f, {A(.30f, .70f, .23f, .23f, 0, 360, 16), J({{.14f, h}}, Ring{{.36f, .32f}, {.515f, .62f}})}};
    case '-': return {.40f, {{{.04f, .48f}, {.36f, .48f}}}};
    case '.': return {.16f, {{{.08f, 0}, {.08f, .14f}}}};
    case '&': return {.72f, {J({{.68f, 0}, {.20f, .60f}}, J(A(.32f, .76f, .15f, .17f, 200, -40, 8), J(A(.28f, .27f, .21f, .20f, 110, 330, 9), Ring{{.62f, .44f}})))}};
    case '>': return {1.05f, {{{.02f, .5f}, {.95f, .5f}}, {{.62f, .86f}, {.98f, .5f}, {.62f, .14f}}}};
    case '<': return {1.05f, {{{1.03f, .5f}, {.10f, .5f}}, {{.43f, .86f}, {.07f, .5f}, {.43f, .14f}}}};
    }
    return {.34f, {}};
}
inline float writing_width(const string& s, float high, float gap = .15f) { float w = 0; for (char c : s) w += letter(c).wide + gap; return (w - gap) * high; }
// Raised thin letters in local x,y, centred on the origin's x, baseline on y = 0, readable in the engine's left-handed world whichever way the pose is turned. bar is the stroke as a part of the height.
inline void writing(Kit& k, const string& s, float high, float bar = .14f, float raise = .05f, float gap = .15f) {
    if (k.level == 2) return; auto h = k.into(mirrored(k) ? Pose() : axes(V(), -X, Y, Z)); float x = -writing_width(s, high, gap) / 2;
    for (char c : s) {
        Letter l = letter(c); for (auto& q : l.strokes) {
            Ring o, in; int n = int(q.size()); bool loop = n > 3 && len(q[0] - q[n - 1]) < 1e-3f; if (loop) { n--; float turn_ = 0; for (int i = 0; i < n; i++) turn_ += q[i].x * q[i + 1].y - q[i + 1].x * q[i].y; if (turn_ < 0) std::reverse(q.begin(), q.end()); } if (k.level == 1 && n > 7) { Ring z; for (int i = 0; i < n; i += 2) z.push_back(q[i]); if (!loop && (n & 1) == 0) z.push_back(q[n - 1]); q = z; n = int(q.size()); }
            for (int i = 0; i < n; i++) { P2 a = q[loop ? (i + n - 1) % n : max(i - 1, 0)], b = q[i], d = q[loop ? (i + 1) % n : min(i + 1, n - 1)]; P2 u = unit(b - a), v = unit(d - b); if (len(u) < .5f) u = v; if (len(v) < .5f) v = u; P2 m = unit(P2{-u.y - v.y, u.x + v.x}); float w = bar * .5f / max(.45f, m.x * -u.y + m.y * u.x); o.push_back(b + m * w); in.push_back(b - m * w); }
            auto put = [&](Ring r) { for (auto& p : r) p = {x + p.x * high, p.y * high}; return r; };
            if (loop) k.prism(put(in), 0, raise, 0, {put(o)}, 2); else { std::reverse(in.begin(), in.end()); o.insert(o.end(), in.begin(), in.end()); k.prism(put(o), 0, raise, 0, {}, 2); }
        }
        x += (l.wide + gap) * high;
    }
}

// ---- cracked glass: a pane broken into flat splinters that each lean a little, so every one mirrors something else. miss(x, y) leaves splinters out.
inline void splinters(Kit& k, float x0, float y0, float x1, float y1, P2 hit, int rays, float lean, int seed, const function<bool(P2)>& miss, float round = 0) {  // round: the pane is a disc of this radius about 0,0
    auto edge = [&](float a) { P2 d{std::cos(a), std::sin(a)}; float t = 1e9f; if (round > 0) { float b = dot(hit, d); return -b + std::sqrt(max(0.f, b * b - dot(hit, hit) + round * round)); } if (d.x > 1e-5f) t = min(t, (x1 - hit.x) / d.x); if (d.x < -1e-5f) t = min(t, (x0 - hit.x) / d.x); if (d.y > 1e-5f) t = min(t, (y1 - hit.y) / d.y); if (d.y < -1e-5f) t = min(t, (y0 - hit.y) / d.y); return t; };
    vector<float> a; for (int i = 0; i < rays; i++) a.push_back(2 * PI * (i + .7f * dice(seed, i)) / rays); if (round <= 0) for (P2 c : {P2{x0, y0}, P2{x1, y0}, P2{x1, y1}, P2{x0, y1}}) { float g = std::atan2(c.y - hit.y, c.x - hit.x); a.push_back(g < 0 ? g + 2 * PI : g); } std::sort(a.begin(), a.end());
    int n = int(a.size()); vector<vector<float>> cut(n); for (int i = 0; i < n; i++) { float e = edge(a[i]); cut[i] = {0, e * (.10f + .10f * dice(seed, i, 1)), e * (.34f + .22f * dice(seed, i, 2)), e}; }
    for (int i = 0; i < n; i++) for (int r = 0; r < 3; r++) {
        int j = (i + 1) % n; float da = a[j] - a[i]; if (da < 0) da += 2 * PI; if (da < .02f) continue; auto P = [&](int s, int q) { return P2{hit.x + std::cos(a[s]) * cut[s][q], hit.y + std::sin(a[s]) * cut[s][q]}; }; P2 c[4] = {P(i, r), P(i, r + 1), P(j, r + 1), P(j, r)}, m = (c[0] + c[1] + c[2] + c[3]) * .25f; if (miss && miss(m)) continue;
        float tx = lean * (dice(seed, i * 3 + r, 5) - .5f), ty = lean * (dice(seed, i * 3 + r, 6) - .5f); V nn = unit(V(-tx, -ty, 1)); int f[2];
        for (int s = 0; s < 2; s++) { f[s] = int(k.v.size()); for (int q = 0; q < 4; q++) { P2 p = c[q] + (m - c[q]) * .012f; k.put(V(p.x, p.y, (p.x - m.x) * tx + (p.y - m.y) * ty + (s ? -.12f : .12f)), s ? -nn : nn, 0, p.x, p.y); } if (r == 0) k.tri(f[s], f[s] + 1, f[s] + 2); else k.quad(f[s], f[s] + 1, f[s] + 2, f[s] + 3); }
    }
}
// A pane knocked out: pointed pieces still stand in the putty, their tips towards the blow. left: how much of the rim still holds glass.
inline void shards(Kit& k, float x0, float y0, float x1, float y1, P2 hit, int rays, float lean, int seed, float left = .8f) {
    vector<float> a; for (int i = 0; i < rays; i++) a.push_back(2 * PI * (i + .75f * dice(seed, i)) / rays); for (P2 c : {P2{x0, y0}, P2{x1, y0}, P2{x1, y1}, P2{x0, y1}}) { float g = std::atan2(c.y - hit.y, c.x - hit.x); a.push_back(g < 0 ? g + 2 * PI : g); } std::sort(a.begin(), a.end());
    auto rim = [&](float g) { P2 d{std::cos(g), std::sin(g)}; float t = 1e9f; if (d.x > 1e-5f) t = min(t, (x1 - hit.x) / d.x); if (d.x < -1e-5f) t = min(t, (x0 - hit.x) / d.x); if (d.y > 1e-5f) t = min(t, (y1 - hit.y) / d.y); if (d.y < -1e-5f) t = min(t, (y0 - hit.y) / d.y); return hit + d * t; }; int n = int(a.size());
    for (int i = 0; i < n; i++) {
        float b = a[(i + 1) % n]; if (b < a[i]) b += 2 * PI; if (b - a[i] < .03f) continue; P2 p = rim(a[i]), q = rim(b), tip = rim(mix(a[i], b, .15f + .7f * dice(seed, i, 2))); float how = dice(seed, i, 3); Ring o = {p, q};
        if (how > left) o.push_back(hit + (tip - hit) * (.86f + .09f * dice(seed, i, 4))); else if (how > left * .45f) o.push_back(hit + (tip - hit) * (.12f + .5f * dice(seed, i, 4))); else { o.push_back(hit + (q - hit) * (.3f + .5f * dice(seed, i, 4))); o.push_back(hit + (p - hit) * (.25f + .6f * dice(seed, i, 5))); }
        P2 m = (p + q) * .5f; float tx = lean * (dice(seed, i, 6) - .5f), ty = lean * (dice(seed, i, 7) - .5f); V nn = unit(V(-tx, -ty, 1)); for (int s = 0; s < 2; s++) { int c = int(k.v.size()); for (P2 v : o) k.put(V(v.x, v.y, (v.x - m.x) * tx + (v.y - m.y) * ty + (s ? -.12f : .12f)), s ? -nn : nn, 0, v.x, v.y); if (o.size() == 3) k.tri(c, c + 1, c + 2); else k.quad(c, c + 1, c + 2, c + 3); }
    }
}
inline void pane(Kit& k, float x0, float y0, float x1, float y1, float thick = .4f) { for (int s : {1, -1}) { int a = k.put(V(x0, y0, s * thick / 2), Z * float(s), 0, x0, y0); k.put(V(x1, y0, s * thick / 2), Z * float(s), 0, x1, y0); k.put(V(x1, y1, s * thick / 2), Z * float(s), 0, x1, y1); k.put(V(x0, y1, s * thick / 2), Z * float(s), 0, x0, y1); k.quad(a, a + 1, a + 2, a + 3); } }

// A skin over a row of hoops. x and y are the hoop's half axes; e below 1 squares it off, above 1 pinches it. ends: 1 closes the first, 2 the last.
struct Hoop { V c, x, y; float e = 1; };
inline void loft(Kit& k, vector<Hoop> h, int n, int ends = 0, float from = 0, float to = 360, bool inside = false) {  // inside: the surface is seen from within, like a bowl
    if (k.level == 2 && h.size() > 4) { vector<Hoop> q; for (size_t i = 0; i < h.size(); i++) if (i % 2 == 0 || i + 1 == h.size()) q.push_back(h[i]); h = q; } n = max(4, k.sides(n)); int m = int(h.size()); auto pw = [](float v, float e) { return (v < 0 ? -1.f : 1.f) * std::pow(std::fabs(v), e); };
    auto P = [&](int i, float j) { const Hoop& a = h[i]; float t = (from + (to - from) * j / n) * PI / 180; return a.c + a.x * pw(std::cos(t), a.e) + a.y * pw(std::sin(t), a.e); }; int base = int(k.v.size()); vector<float> run(m, 0); for (int i = 1; i < m; i++) run[i] = run[i - 1] + len(P(i, n * .3f) - P(i - 1, n * .3f)); V mid; for (auto& a : h) mid += a.c / float(m);
    float side = 0; for (int i = 0; i < m; i++) for (int j = 0; j <= n; j++) { V p = P(i, float(j)), d = P(i, j + .3f) - P(i, j - .3f), l = P(min(i + 1, m - 1), float(j)) - P(max(i - 1, 0), float(j)); V q = cross(d, l); if (len2(q) < 1e-9f) q = p - h[i].c; side += dot(unit(q), p - h[i].c); k.put(p, q, 0, run[i], len(h[i].x) * 6.28f * j / n); }
    if ((side < 0) != inside) for (int i = base; i < int(k.v.size()); i++) k.v[i].n = -k.v[i].n; for (int i = 0; i + 1 < m; i++) for (int j = 0; j < n; j++) { int a = base + i * (n + 1) + j; k.quad(a, a + 1, a + n + 2, a + n + 1); }
    for (int s = 0; s < 2; s++) if (ends & (1 << s)) { const Hoop& a = h[s ? m - 1 : 0]; V o = unit(cross(a.x, a.y)); if (dot(o, a.c - h[s ? max(0, m - 2) : min(1, m - 1)].c) < 0) o = -o; if (inside) o = -o; int c = k.put(a.c, o, 0, 0, 0); for (int j = 0; j <= n; j++) { V p = P(s ? m - 1 : 0, float(j)); k.put(p, o, .2f, dot(p - a.c, unit(a.x)), dot(p - a.c, unit(a.y))); } for (int j = 0; j < n; j++) k.tri(c, c + 1 + j, c + 2 + j); }
}
// Like a lathe, but round any outline. profile.x: how far out from the outline, profile.y: height; list it like a lathe's. cap: 1 closes the first ring, 2 the last.
inline void mould(Kit& k, const Ring& outline, const Ring& profile, float b = 0, int cap = 0) {
    auto o = Kit::rim(outline, 0, true, 40), r = Kit::rim(profile, k.soft(b), false); int n = int(o.size()); vector<P2> way(n); for (int j = 0; j < n; j++) { P2 a = o[(j + n - 1) % n].e, c = o[j].e; way[j] = (a + c) * (1 / max(1 + dot(a, c), .3f)); } float full = Kit::around(o);
    auto P = [&](int j, P2 q) { P2 p = o[j].p + way[j] * q.x; return V(p.x, p.y, q.y); };
    for (size_t i = 0; i + 1 < r.size(); i++) { bool flat = std::fabs(r[i].e.y) > .8f; float w = r[i].cut ? 1.f : 0.f; for (int j = 0; j < n; j++) { int l = (j + 1) % n; auto N = [&](P2 e, P2 f) { return V(e.x * f.x, e.y * f.x, f.y); }; V p[4] = {P(j, r[i].p), P(l, r[i].p), P(l, r[i + 1].p), P(j, r[i + 1].p)}, m[4] = {N(o[j].b, r[i].b), N(o[l].a, r[i].b), N(o[l].a, r[i + 1].a), N(o[j].b, r[i + 1].a)}; float s0 = o[j].s, s1 = l ? o[l].s : full; int a = int(k.v.size()); for (int c = 0; c < 4; c++) if (flat) k.put(p[c], m[c], w, p[c].x, p[c].y); else k.put(p[c], m[c], w, c == 1 || c == 2 ? s1 : s0, r[c > 1 ? i + 1 : i].s); k.quad(a, a + 1, a + 2, a + 3); } }
    for (int e = 0; e < 2; e++) if (cap & (1 << e)) { auto& q = e ? r.back() : r[0]; Ring c; vector<int> id; for (int j = 0; j < n; j++) { V p = P(j, q.p); c.push_back({p.x, p.y}); id.push_back(j); } V m(0, 0, (e ? r[r.size() - 1].a : r[0].b).y < -.01f ? -1.f : 1.f); if (!e) m = -m; if (e == 0 && profile.size() > 1) m = V(0, 0, profile[1].y >= profile[0].y ? -1.f : 1.f); int a = int(k.v.size()); for (auto& p : c) k.put(V(p.x, p.y, q.p.y), m, 0, p.x, p.y); for (auto& f : Kit::ears(c, {id})) k.tri(a + f[0], a + f[1], a + f[2]); }
}
// A castor standing on z = 0 under the origin; its stem ends at z = high.
inline void castor(Kit& k, float r, float w, float high, float yaw) {
    auto h = k.into(turn(V(), yaw)); const float t = r * .5f, y = w / 2 + .3f, c = r < 4 ? 0 : .05f; const bool big = r >= 4; { auto g = k.into(axes(V(-t, 0, r), X, Z, -Y)); k.use(RUBBER, 0, .7f).lathe({{r * .6f, -w * .46f}, {r * .88f, -w * .5f}, {r, -w * .28f}, {r, w * .28f}, {r * .88f, w * .5f}, {r * .6f, w * .46f}}, big ? 18 : 13); k.use(STEEL, 0, .6f); if (k.level < 2) for (int s : {-1, 1}) { auto f = k.into(axes(V(), X, Y, Z * float(s))); if (big) k.lathe({{r * .62f, w * .4f}, {r * .32f, w * .34f}, {r * .26f, w * .56f}, {0, w * .56f}}, 12); else k.lathe({{r * .62f, w * .4f}, {0, w * .5f}}, 9); } }
    if (k.level < 2) { Ring o; arc(o, {-t, r}, r * .24f, 180, 340, k.steps(5)); o.insert(o.end(), {{r * .42f, r * 2 + .7f}, {-r * .42f, r * 2 + .7f}}); k.use(CHROME, 0, .6f); for (int s : {-1, 1}) { auto g = k.into(axes(V(0, s * y, 0), X, Z, Y)); k.prism(o, -.14f, .14f, c); if (big) k.bolt(V(-t, r, s * .14f), Z * float(s), 1.1f, .45f); } k.box(V(-r * .42f, -y - .14f, r * 2 + .4f), V(r * .42f, y + .14f, r * 2 + .75f), c * 1.6f); k.lathe({{r * .4f, r * 2 + .7f}, {r * .4f, r * 2 + 1.3f}, {r * .26f, r * 2 + 1.7f}}, big ? 14 : 9, c * 2); }
    k.use(CHROME, 0, .5f).rod(V(0, 0, r * 2 + .5f), V(0, 0, high), min(.8f, r * .2f), 8);
}
// A strap along a line of points; up is its outer face. Then its buckle, lying in local x,y, x along the strap.
inline void strap(Kit& k, const vector<V>& line, float w, float t = .35f, V up = Z, int steps = 5) { vector<V> p = line.size() > 2 ? Spline(line, k.steps(steps)) : line; k.sweep(rect(w, t), p, false, .06f, up); }
inline void buckle(Kit& k, float w) { if (k.level == 2) return; k.tube(bend({V(-1.3f, -w / 2 - .5f, 0), V(1.3f, -w / 2 - .5f, 0), V(1.3f, w / 2 + .5f, 0), V(-1.3f, w / 2 + .5f, 0), V(-1.3f, -w / 2 - .5f, 0)}, .5f, 2), .24f, 6); k.rod(V(-1.3f, 0, .15f), V(1.5f, 0, .3f), .17f, 5); }
// Corrugated hose.
inline void hose(Kit& k, const vector<V>& line, float r, float pitch = 1.3f, int n = 9) {
    vector<V> p = Spline(line, 12); float l = 0; vector<float> at_(1, 0); for (size_t i = 1; i < p.size(); i++) at_.push_back(l += len(p[i] - p[i - 1])); auto P = [&](float d) { size_t i = 1; while (i + 1 < p.size() && at_[i] < d) i++; return mix(p[i - 1], p[i], sat((d - at_[i - 1]) / max(1e-4f, at_[i] - at_[i - 1]))); };
    int m = k.level == 0 ? 2 * int(l / pitch) : max(4, int(l / (k.level == 1 ? 4 : 9))); vector<Hoop> h; V side = unit(cross(outward(unit(p[1] - p[0])), p[1] - p[0])); for (int i = 0; i <= m; i++) { float d = l * i / m; V a = P(max(0.f, d - .4f)), b = P(min(l, d + .4f)), z = unit(b - a); side = unit(side - z * dot(side, z)); float q = r * (k.level == 0 ? (i % 2 ? 1.f : .82f) : .93f); h.push_back({P(d), side * q, cross(z, side) * q}); } if (k.level == 2) { k.tube({P(0), P(l * .25f), P(l * .5f), P(l * .75f), P(l)}, r * .93f, 9); return; } loft(k, h, n);
}
// A gauge in local x,y, looking along z.
inline void dial(Kit& k, float r, float angle, const char* word = nullptr) {
    k.use(CHROME, 0, .35f).lathe({{r * .7f, -2.4f}, {r * .98f, -2.2f}, {r, .3f}, {r * 1.08f, .5f}, {r * 1.06f, 1.1f}, {r * .92f, 1.2f}, {r * .9f, .6f}}, 24, .07f); k.use(PAPER, 0, .35f).lathe({{r * .92f, .6f}, {0, .6f}}, 24); if (k.level == 2) return; k.use(PAINT, BLACK, .2f); if (k.fine()) for (int i = 0; i <= 10; i++) { auto h = k.into(spin(V(0, 0, .62f), Z, 135 - i * 27.f)); k.box(V(-r * .015f, r * .62f, 0), V(r * .015f, r * (i % 5 ? .76f : .82f), .02f), 0); } if (word && k.fine()) { auto h = k.into(at(0, -r * .5f, .61f)); writing(k, word, r * .17f, .16f, .02f); }
    { auto h = k.into(spin(V(0, 0, .75f), Z, angle)); k.prism({{-r * .05f, -r * .2f}, {r * .05f, -r * .2f}, {r * .015f, r * .7f}, {-r * .015f, r * .7f}}, 0, .06f, 0); k.lathe({{r * .1f, 0}, {r * .1f, .16f}, {0, .18f}}, 9); } k.use(GLASS, 0, .35f).lathe({{r * .92f, 1.0f}, {0, 1.05f}}, 24);
}
// Sculpts f between lo and hi in cells of h and takes it in with the field's own normals. budget: triangles at level 0.
inline void sculpt(Kit& k, const Fn& f, V lo, V hi, float h, int budget, float angle = 50) { Mesh m = reduce(carve(f, lo, hi, k.level == 2 ? h * 1.6f : h), max(8, int(budget * (k.level == 0 ? 1.f : k.level == 1 ? .35f : .08f)))); Model o; append(o, m, k.slot, angle, &f, h * .5f, 0, [](Vert&) {}); light(o, 10, 12); k.take(o); }

// More corners along the straight sides of an outline, so that dirt has somewhere to sit.
inline Ring split(const Ring& o, float step) { Ring d; for (size_t i = 0; i < o.size(); i++) { P2 a = o[i], b = o[(i + 1) % o.size()]; int m = max(1, int(len(b - a) / step + .5f)); for (int j = 0; j < m; j++) d.push_back(a + (b - a) * (float(j) / m)); } return d; }
// A flat field of quads in local x,y; high(x, y) lifts it.
inline void field_(Kit& k, float x0, float y0, float x1, float y1, float step, const function<float(float, float)>& high = nullptr) {
    int nx = max(1, int((x1 - x0) / step + .5f)), ny = max(1, int((y1 - y0) / step + .5f)), b = int(k.v.size()); if (k.level == 2) nx = ny = 1; auto h = [&](float x, float y) { return high && k.level < 2 ? high(x, y) : 0.f; };
    for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { float x = mix(x0, x1, float(i) / nx), y = mix(y0, y1, float(j) / ny); k.put(V(x, y, h(x, y)), unit(V(h(x - .5f, y) - h(x + .5f, y), h(x, y - .5f) - h(x, y + .5f), 1)), 0, x, y); } for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { int a = b + j * (nx + 1) + i; k.quad(a, a + 1, a + nx + 2, a + nx + 1); }
}
// Oval links from point to point.
inline void chain(Kit& k, const vector<V>& line, float pitch = 2.1f, float r = .15f) {
    vector<V> p = line.size() > 2 ? Spline(line, 6) : line; if (k.level) { k.tube(p, r * 1.4f, 4); return; } float run = 0; for (size_t i = 1; i < p.size(); i++) run += len(p[i] - p[i - 1]); int n = max(1, int(run / pitch + .5f)); auto P = [&](float d) { for (size_t i = 1; i < p.size(); i++) { float l = len(p[i] - p[i - 1]); if (d <= l) return mix(p[i - 1], p[i], d / max(l, 1e-4f)); d -= l; } return p.back(); };
    for (int i = 0; i < n; i++) { V a = P(run * i / n), b = P(run * (i + 1) / n), d = unit(b - a), s = unit(cross(outward(d), d)); if (i & 1) s = cross(d, s); V m = (a + b) * .5f; float h = len(b - a) * .5f + r; vector<V> o; for (int j = 0; j < 6; j++) { float g = j * PI / 3; o.push_back(m + d * (std::cos(g) * h) + s * (std::sin(g) * pitch * .27f)); } k.tube(o, r, 4, true); }
}
// A stitched pad over horsehair on a steel plate; the outline lies in local x,y, the plate's top at z = 0.
inline void pad(Kit& k, const Ring& o, float t, int seed, float sag = .7f, int slot = LEATHER, float dirt = .4f) {
    const int L = k.level; k.use(STEEL, 0, .6f).prism(o, -.35f, 0, .08f); size_t n = k.v.size(); k.use(slot, 0, dirt); const Ring d = split(o, L == 2 ? 1e9f : L ? 24 : 11);
    const float in = L == 2 ? -1.4f : L ? -1.8f : -3; mould(k, d, L == 2 ? Ring{{-.4f, 0}, {-.2f, t * .8f}, {in, t}} : L ? Ring{{-.6f, 0}, {.1f, t * .4f}, {-.3f, t * .86f}, {in, t}} : Ring{{-.8f, 0}, {-.05f, t * .16f}, {.15f, t * .45f}, {-.05f, t * .72f}, {-.55f, t * .9f}, {-1.6f, t * .985f}, {in, t}}, 0, L == 2 ? 2 : 0); if (L == 2) return;
    { auto r = Kit::rim(d, 0, true, 40); int m = int(r.size()); Ring q; P2 c; for (int j = 0; j < m; j++) { P2 a = r[(j + m - 1) % m].e, b = r[j].e; q.push_back(r[j].p + (a + b) * (in / max(1 + dot(a, b), .3f))); c = c + q.back() * (1.f / m); } const vector<float> ring = L ? vector<float>{1, .5f} : vector<float>{1, .82f, .58f, .3f}; int base = int(k.v.size()); for (float g : ring) for (P2 p : q) { P2 w = c + (p - c) * g; k.put(V(w.x, w.y, t), Z, 0, w.x, w.y); } int mid = k.put(V(c.x, c.y, t), Z, 0, c.x, c.y), R = int(ring.size()); for (int g = 0; g + 1 < R; g++) for (int j = 0; j < m; j++) { int a = base + g * m + j, b = base + g * m + (j + 1) % m; k.quad(a, b, b + m, a + m); } for (int j = 0; j < m; j++) k.tri(base + (R - 1) * m + j, base + (R - 1) * m + (j + 1) % m, mid); }  // rings towards the middle
    P2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}; for (P2 p : o) lo = {min(lo.x, p.x), min(lo.y, p.y)}, hi = {max(hi.x, p.x), max(hi.y, p.y)}; P2 c = (lo + hi) * .5f, s = (hi - lo) * .5f; const Pose here = k.here; k.warp([=](V w) { V p = here.in(w); float u = (p.x - c.x) / s.x, v = (p.y - c.y) / s.y, top = ease(t * .5f, t, p.z), bowl = sat(1 - u * u) * sat(1 - v * v); p.z -= top * (sag * bowl + .22f * Noise(V(p.x * .12f, p.y * .15f, seed)) + .12f * Noise(V(p.x * .3f, p.y * .5f, seed + 5.f))); return here.out(p); }, n);
    if (!L) { k.use(slot, 0, .75f); vector<V> p; auto r = Kit::rim(d, 0, true, 40); for (size_t j = 0; j < r.size(); j++) { P2 a = r[(j + r.size() - 1) % r.size()].e, b = r[j].e, w = (a + b) * (1 / max(1 + dot(a, b), .3f)); P2 q = r[j].p + w * -.35f; p.push_back(V(q.x, q.y, t * .87f)); } k.sweep(circle(.3f, 4), p, true, 0, Z); }  // piping
}
// A gas cylinder with its valve, origin at the foot.
inline void bottle_gas(Kit& k, float r, float l, int body, int shoulder) {
    k.use(PAINT, body, .6f).lathe({{0, .5f}, {r * .6f, 0}, {r * .93f, .5f}, {r, 2}, {r, l * .78f}}, 20); k.use(PAINT, shoulder, .55f).lathe({{r, l * .78f}, {r * .96f, l * .84f}, {r * .78f, l * .92f}, {r * .45f, l * .97f}, {r * .34f, l}}, 20); k.use(BRASS, 0, .6f).lathe({{r * .34f, l - .3f}, {r * .34f, l + 1}, {0, l + 1}}, 12, .1f); k.box(V(-1.3f, -1.5f, l + .8f), V(1.3f, 1.5f, l + 6.4f), .2f); k.rod(V(0, 0, l + 6.2f), V(0, 0, l + 7.4f), .5f, 8); k.box(V(-.4f, -.4f, l + 7.3f), V(.4f, .4f, l + 8.2f), .05f);
    if (k.fine()) { k.use(PAPER, 0, .6f).lathe({{r + .04f, l * .42f}, {r + .04f, l * .62f}}, 20, 0, 40, 150); }
}

// ---- cloth, simulated once and thinned for each level
struct Drape {
    Mesh m; vector<P2> lies;  // lies: where each corner is on the flat cloth
    V on(P2 q, V* n = nullptr) const { int b = 0; float d = 1e9f; for (size_t i = 0; i < lies.size(); i++) { P2 e = lies[i] - q; float l = dot(e, e); if (l < d) d = l, b = int(i); } if (n) *n = m.n[b]; return m.p[b]; }  // where a point of the flat cloth ended up
};
// w by h of cloth in cells of `cell`. start: where a point of the flat cloth begins. pin(q, to): how firmly it is held (0..1) and where. solid: distance to what it falls on. gone: cut away.
inline Drape hang(float w, float h, P2 cell, const function<V(P2)>& start, const function<float(P2, V&)>& pin, const function<float(V)>& solid = nullptr, int steps = 260, float bend_ = .2f, float self = 1.4f, const function<bool(P2)>& gone = nullptr) {
    int nx = int(w / cell.x + .5f), ny = int(h / cell.y + .5f); Cloth c; for (int j = 0; j <= ny; j++) for (int i = 0; i <= nx; i++) { P2 q{w * i / nx, h * j / ny}; V p = start(q), t = p; float g = pin ? pin(q, t) : 0; c.ref.push_back(V(q.x, q.y, 0)); c.x.push_back(p); c.pin.push_back(t); c.hold.push_back(g); }
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) { int a = j * (nx + 1) + i, b = a + 1, d = a + nx + 1, e = d + 1; bool s = (i + j) & 1; Tri t[2] = {s ? Tri{a, b, e} : Tri{a, b, d}, s ? Tri{a, e, d} : Tri{b, e, d}}; for (auto& f : t) { V m = (c.ref[f[0]] + c.ref[f[1]] + c.ref[f[2]]) / 3; if (!gone || !gone({m.x, m.y})) c.t.push_back(f); } }
    c.solid = solid ? solid : [](V) { return 1e6f; }; c.solid_n = [&](V p) { return solid ? Grad(solid, p, .2f) : Z; }; c.rule.steps = steps; c.rule.bend = bend_; c.rule.self_r = self; c.rule.thick = .5f; c.wire([](V, V s) { return len(s); }); c.run(); vector<V> x = c.x, r = c.ref; vector<Tri> t = c.t; loop(t, {&x, &r});
    Drape d; vector<int> id(x.size(), -1); for (auto f : t) { for (int& q : f) { if (id[q] < 0) { id[q] = int(d.m.p.size()); d.m.p.push_back(x[q]); d.lies.push_back({r[q].x, r[q].y}); } q = id[q]; } d.m.t.push_back(f); } d.m.face_normals(); return d;
}
// A part of a cloth as a cloth of its own: a face needs more triangles than a hem, and thinned together the smooth face would go first.
inline Drape share(const Drape& d, const function<bool(V)>& mine) {
    Drape o; vector<int> to(d.m.p.size(), -1); for (auto& f : d.m.t) { if (!mine((d.m.p[f[0]] + d.m.p[f[1]] + d.m.p[f[2]]) / 3.f)) continue; auto g = f; for (int e = 0; e < 3; e++) { int& q = to[f[e]]; if (q < 0) { q = int(o.m.p.size()); o.m.p.push_back(d.m.p[f[e]]); o.m.n.push_back(d.m.n[f[e]]); o.lies.push_back(d.lies[f[e]]); } g[e] = q; } o.m.t.push_back(g); } return o;
}
inline void cloth_in(Kit& k, const Drape& d, int budget, float thick = .16f, float inner = 1) {  // both faces; budget: triangles of one face at level 0; inner: the share of it for the face one hardly sees
    if (inner < 1) { cloth_in(k, d, budget, thick, 2); cloth_in(k, d, int(budget * inner), thick, 3); return; }
    Mesh m = reduce(d.m, max(24, int(budget * (k.level == 0 ? 1.f : k.level == 1 ? .33f : .08f)))); vector<V> n(m.p.size()); vector<P2> q(m.p.size()); Tree tree; tree.build(d.m.p, d.m.t); for (size_t i = 0; i < m.p.size(); i++) { float w[3] = {1, 0, 0}, g = 30; int f = tree.close(m.p[i], g, w); if (f < 0) { n[i] = X; continue; } auto& t = d.m.t[f]; n[i] = unit(d.m.n[t[0]] * w[0] + d.m.n[t[1]] * w[1] + d.m.n[t[2]] * w[2]); q[i] = d.lies[t[0]] * w[0] + d.lies[t[1]] * w[1] + d.lies[t[2]] * w[2]; }
    for (int s : {1, -1}) { if (inner == 2 && s < 0) continue; if (inner == 3 && s > 0) continue; int b = int(k.v.size()); for (size_t i = 0; i < m.p.size(); i++) k.put(m.p[i] + n[i] * (s * thick * .5f), n[i] * float(s), 0, q[i].y, q[i].x); for (auto& f : m.t) { int a = b + f[0], c = b + f[1], e = b + f[2]; V g = cross(m.p[f[2]] - m.p[f[0]], m.p[f[1]] - m.p[f[0]]); if (len2(g) < 1e-9f) continue; if (s < 0) std::swap(c, e); k.t.push_back({a, c, e, k.slot}); } }
}

// ---- openness from real rays, and dirt that settles where neither hands nor mops reach. Long faces keep a clean middle.
inline void weather(Kit& k, float reach = 22, const function<float(V, V)>& more = nullptr, const function<float(V, V)>& rub = nullptr, int rays = 20) {
    if (k.t.empty()) return; Model m = k.model(); light(m, rays, reach); vector<float> span(k.v.size(), 0); for (auto& t : k.t) for (int e = 0; e < 3; e++) { float l = len(k.v[t[e]].p - k.v[t[(e + 1) % 3]].p); span[t[e]] = max(span[t[e]], l); span[t[(e + 1) % 3]] = max(span[t[(e + 1) % 3]], l); }
    for (size_t i = 0; i < k.v.size(); i++) { auto& x = k.v[i]; float o = mix(m.v[i].c[0], 1.f, .85f * ease(reach * .3f, reach * 1.8f, span[i])); x.c[0] = o; if (rub) x.c[1] = sat(x.c[1] + rub(x.p, x.n)); x.c[2] = sat(x.c[2] + (1 - o) * .45f + (more ? more(x.p, x.n) : 0) - x.c[1] * .15f); }
}

// Drops loose parts too small to matter from afar: screws, knobs, needles.
inline void prune(Kit& k) {
    if (!k.level) return; V lo, hi; k.bounds(lo, hi); float all = len(hi - lo), small = k.level == 1 ? min(2.4f, all * .02f) : min(9.f, all * .06f); std::map<array<int, 3>, int> id; vector<int> up, where(k.v.size()); auto root = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
    for (size_t i = 0; i < k.v.size(); i++) { V p = k.v[i].p; auto e = id.emplace(array<int, 3>{int(std::lround(p.x * 50)), int(std::lround(p.y * 50)), int(std::lround(p.z * 50))}, int(up.size())); if (e.second) up.push_back(int(up.size())); where[i] = e.first->second; } for (auto& t : k.t) { int a = root(where[t[0]]); up[root(where[t[1]])] = a; up[root(where[t[2]])] = a; }
    vector<V> a(up.size(), V(1e9f)), b(up.size(), V(-1e9f)); for (size_t i = 0; i < k.v.size(); i++) { int r = root(where[i]); a[r] = mn(a[r], k.v[i].p); b[r] = mx(b[r], k.v[i].p); } vector<array<int, 4>> o; for (auto& t : k.t) { int r = root(where[t[0]]); if (len(b[r] - a[r]) >= small || t[3] == BULB || t[3] == JAR) o.push_back(t); }
    vector<int> to(k.v.size(), -1); vector<Kit::Point> v; for (auto& t : o) for (int e = 0; e < 3; e++) { int& q = to[t[e]]; if (q < 0) { q = int(v.size()); v.push_back(k.v[t[e]]); } t[e] = q; } k.v = v; k.t = o;
}

// ---- the shop: builds, weathers, saves and photographs. Arguments: only=PART_OF_A_NAME   spp=8   nolook   tell
struct Shop {
    string only; bool pictures = true, tell = false; Film film; double t0 = omp_get_wtime(); std::map<string, Kit> made; std::map<string, array<Kit, 3>> all;
    Shop(int argc, char** argv) { polite(2); for (int i = 1; i < argc; i++) { string a = argv[i]; if (a.rfind("only=", 0) == 0) only = a.substr(5); else if (a.rfind("spp=", 0) == 0) film.spp = atoi(a.c_str() + 4); else if (a == "nolook") pictures = false; else if (a == "tell") tell = true; } }
    ~Shop() { printf("  %.1fs\n", omp_get_wtime() - t0); }
    bool wants(const string& name) const { if (only.empty()) return true; size_t a = 0; while (a <= only.size()) { size_t b = only.find('+', a); if (b == string::npos) b = only.size(); if (b > a && name.find(only.substr(a, b - a)) != string::npos) return true; a = b + 1; } return false; }
    const Kit& piece(const string& name, const function<void(Kit&)>& build, const string& note, const string& joint = "", float reach = 22, const function<float(V, V)>& more = nullptr, const function<float(V, V)>& rub = nullptr) {
        if (!wants(name)) return made[name]; int l = 0; made[name] = finish(name, [&](Kit& k) { build(k); prune(k); weather(k, reach, more, rub); all[name][l++] = k; }, note, joint); if (tell) count(name); fflush(stdout); return made[name];
    }
    void count(const string& name) { static const char* N[] = {"paint", "steel", "chrome", "iron", "brass", "copper", "enamel", "rubber", "linen", "leather", "oak", "pine", "glass", "jar", "bulb", "stone", "paper", "mesh"}; for (auto& k : all[name]) { int n[SLOTS] = {}; for (auto& t : k.t) n[t[3]]++; printf("    %d:", k.level); for (int i = 0; i < SLOTS; i++) if (n[i]) printf(" %s %d", N[i], n[i]); printf("\n"); } }
    bool has(const string& name) const { auto i = made.find(name); return i != made.end() && i->second.t.size(); }
    void photo(const string& name, const Kit& k, const vector<Eye>& eyes, int w = 760, int h = 760, int cols = 2, Film* f = nullptr) { if (pictures && k.t.size()) shoot(k, "h_" + name, eyes, w, h, cols, f ? *f : film); }
};
