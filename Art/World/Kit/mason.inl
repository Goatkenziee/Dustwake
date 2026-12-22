// mason.inl: building with straight stock. Profiles, plates, boxes, turned parts, tubes, bolts and welds, every hard edge with a real chamfer.
// A flat face keeps its flat normal. A chamfer borrows the normals of the faces beside it, so it catches light the way a worn edge does.
// Centimetres in, texture metres out. Build each piece three times, with level 0, 1 and 2: the shapes thin themselves out.
// See Art/World/KIT.md for the file, the slots and the palette.
#pragma once
#include "../../Milestone1/Atelier/atelier.h"
extern "C" __declspec(dllimport) int __stdcall SetPriorityClass(void*, unsigned long);
extern "C" __declspec(dllimport) void* __stdcall GetCurrentProcess();
inline void polite(int threads = 2) { SetPriorityClass(GetCurrentProcess(), 0x4000); omp_set_num_threads(threads); }

enum { PAINT, STEEL, CHROME, IRON, BRASS, COPPER, ENAMEL, RUBBER, LINEN, LEATHER, OAK, PINE, GLASS, JAR, BULB, STONE, PAPER, MESH, SLOTS };
enum { CREAM, GREEN, GREY, BLACK, RED, OCHRE, NAVY, WHITE, PRIMER, SKY, OLIVE, BOTTLE, ORANGE, BONE, DARK, TEAL };

struct P2 { float x = 0, y = 0; };
inline P2 operator+(P2 a, P2 b) { return {a.x + b.x, a.y + b.y}; }
inline P2 operator-(P2 a, P2 b) { return {a.x - b.x, a.y - b.y}; }
inline P2 operator*(P2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(P2 a, P2 b) { return a.x * b.x + a.y * b.y; }
inline float turnof(P2 a, P2 b) { return a.x * b.y - a.y * b.x; }
inline float len(P2 a) { return std::sqrt(a.x * a.x + a.y * a.y); }
inline P2 unit(P2 a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : P2{0, 0}; }
typedef vector<P2> Ring;

// Outlines, centred on 0,0 unless they say otherwise.
inline Ring rect(float w, float h, P2 c = {}) { return {{c.x - w / 2, c.y - h / 2}, {c.x + w / 2, c.y - h / 2}, {c.x + w / 2, c.y + h / 2}, {c.x - w / 2, c.y + h / 2}}; }
inline Ring span(float x0, float y0, float x1, float y1) { return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}; }
inline Ring circle(float r, int n, P2 c = {}) { Ring o; for (int i = 0; i < n; i++) o.push_back({c.x + r * std::cos(2 * PI * i / n), c.y + r * std::sin(2 * PI * i / n)}); return o; }
inline Ring oval(float a, float b, int n, P2 c = {}) { Ring o; for (int i = 0; i < n; i++) o.push_back({c.x + a * std::cos(2 * PI * i / n), c.y + b * std::sin(2 * PI * i / n)}); return o; }
inline void arc(Ring& o, P2 c, float r, float a0, float a1, int n) { for (int i = 0; i <= n; i++) { float a = (a0 + (a1 - a0) * i / n) * PI / 180; o.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)}); } }
inline Ring rounded(float w, float h, float r, int n = 4, P2 c = {}) { Ring o; float x = w / 2 - r, y = h / 2 - r; arc(o, {c.x + x, c.y - y}, r, -90, 0, n); arc(o, {c.x + x, c.y + y}, r, 0, 90, n); arc(o, {c.x - x, c.y + y}, r, 90, 180, n); arc(o, {c.x - x, c.y - y}, r, 180, 270, n); return o; }
inline Ring angle_iron(float a, float b, float t) { return {{0, 0}, {a, 0}, {a, t}, {t, t}, {t, b}, {0, b}}; }  // corner on 0,0
inline Ring channel(float h, float b, float t) { float y = h / 2; return {{0, -y}, {b, -y}, {b, -y + t}, {t, -y + t}, {t, y - t}, {b, y - t}, {b, y}, {0, y}}; }  // back on x = 0
inline Ring ibeam(float h, float b, float web, float t) { float x = b / 2, y = h / 2, w = web / 2; return {{-x, -y}, {x, -y}, {x, -y + t}, {w, -y + t}, {w, y - t}, {x, y - t}, {x, y}, {-x, y}, {-x, y - t}, {-w, y - t}, {-w, -y + t}, {-x, -y + t}}; }
inline Ring shifted(Ring o, float x, float y) { for (auto& p : o) p.x += x, p.y += y; return o; }

inline Pose operator*(const Pose& a, const Pose& b) { Pose r; for (int i = 0; i < 3; i++) r.m[i] = a.dir(b.m[i]); r.t = a.out(b.t); return r; }  // b placed inside a
inline Pose at(float x, float y, float z) { Pose p; p.t = V(x, y, z); return p; }
inline Pose axes(V t, V x, V y, V z) { Pose p; p.t = t; p.m[0] = x; p.m[1] = y; p.m[2] = z; return p; }
inline Pose lay(V a, V b, V up = V(0, 0, 1)) { V z = unit(b - a); if (std::fabs(dot(z, up)) > .98f) up = std::fabs(z.x) < .9f ? V(1, 0, 0) : V(0, 1, 0); V x = unit(cross(up, z)); return axes(a, x, cross(z, x), z); }  // z runs from a to b, y is as near up as it can be

// A path with its corners rounded to radius r.
inline vector<V> bend(const vector<V>& c, float r, int n = 5) {
    if (c.size() < 3 || n < 1) return c; vector<V> o = {c[0]};
    for (size_t i = 1; i + 1 < c.size(); i++) {
        V a = unit(c[i - 1] - c[i]), b = unit(c[i + 1] - c[i]); float half = std::acos(clampf(dot(a, b), -1, 1)) / 2; if (half > 1.55f) { o.push_back(c[i]); continue; }
        float d = min(r / std::tan(half), .48f * min(len(c[i - 1] - c[i]), len(c[i + 1] - c[i]))), R = d * std::tan(half); V m = c[i] + unit(a + b) * (R / std::sin(half)), s = unit(c[i] + a * d - m), e = unit(c[i] + b * d - m); float w = std::acos(clampf(dot(s, e), -1, 1));
        for (int k = 0; k <= n; k++) { float t = float(k) / n; o.push_back(m + (w < 1e-3f ? s : (s * std::sin((1 - t) * w) + e * std::sin(t * w)) / std::sin(w)) * R); }
    }
    o.push_back(c.back()); return o;
}

struct Kit {
    struct Point { V p, n; float c[4], u, v; };
    struct Lamp { V at, aim; string kind; float length; };
    vector<Point> v; vector<array<int, 4>> t; vector<Lamp> lamps;
    int level = 0, slot = PAINT, tint = 0; float grime = .4f, open = 1; Pose here;
    explicit Kit(int l = 0) : level(l) {}

    // ---- state
    Kit& use(int s, int colour = 0, float dirt = -1) { slot = s; tint = colour; if (dirt >= 0) grime = dirt; return *this; }
    struct Hold { Kit& k; Pose was; ~Hold() { k.here = was; } };
    Hold into(const Pose& p) { Pose was = here; here = here * p; return {*this, was}; }  // auto h = k.into(at(0, 0, 90));  lasts until h goes out of scope
    int sides(int n) const { return level == 0 ? n : max(level == 1 ? 6 : 5, int(n * (level == 1 ? .6f : .34f) + .5f)); }
    int steps(int n) const { return level == 0 ? n : max(1, n / (level == 1 ? 2 : 4)); }
    float soft(float b) const { return level == 2 ? 0 : b; }
    bool fine() const { return level == 0; }

    // ---- raw faces; corners carry the normals and the winding follows them
    int put(V p, V n, float wear, float u, float w) { Point x; x.p = here.out(p); x.n = unit(here.dir(n)); x.c[0] = open; x.c[1] = wear; x.c[2] = grime; x.c[3] = tint / 15.f; x.u = u * .01f; x.v = w * .01f; v.push_back(x); return int(v.size()) - 1; }
    void tri(int a, int b, int c) { V g = cross(v[c].p - v[a].p, v[b].p - v[a].p); if (len2(g) < 1e-10f) return; if (dot(g, v[a].n + v[b].n + v[c].n) < 0) std::swap(b, c); t.push_back({a, b, c, slot}); }
    void quad(int a, int b, int c, int d) { if (len2(v[a].p - v[c].p) <= len2(v[b].p - v[d].p)) { tri(a, b, c); tri(a, c, d); } else { tri(a, b, d); tri(b, c, d); } }
    void face(V a, V b, V c, V d, bool both = false) {  // one flat face, u along a-b; the side it shows is the one from which a b c d runs anticlockwise in a right-handed drawing
        V n = unit(cross(b - a, d - a)); float w = len(b - a), h = len(d - a); for (int s = 0; s < (both ? 2 : 1); s++, n = -n) { int i = put(a, n, 0, 0, 0); put(b, n, 0, w, 0); put(c, n, 0, w, h); put(d, n, 0, 0, h); quad(i, i + 1, i + 2, i + 3); }
    }

    // ---- outlines made ready: hard corners cut to chamfers, soft ones smoothed
    struct Rim { P2 p, a, b, e; bool cut; float s; };  // a and b: normals towards the edge before and after, e: true normal of the edge after, cut: that edge is a chamfer
    static vector<Rim> rim(Ring o, float b, bool closed = true, float sharp = 30) {
        Ring q; for (auto& p : o) if (q.empty() || len(p - q.back()) > 1e-4f) q.push_back(p); if (closed && q.size() > 1 && len(q[0] - q.back()) < 1e-4f) q.pop_back(); o = q; int n = int(o.size()); vector<Rim> r;
        if (closed) { float A = 0; for (int i = 0; i < n; i++) A += turnof(o[i], o[(i + 1) % n]); if (A < 0) std::reverse(o.begin(), o.end()); }
        auto N = [&](int i) { P2 d = unit(o[(i + 1) % n] - o[i]); return P2{d.y, -d.x}; }; auto L = [&](int i) { return len(o[(i + 1) % n] - o[i]); }; float cs = std::cos(sharp * PI / 180);
        for (int i = 0; i < n; i++) {
            bool first = !closed && i == 0, last = !closed && i == n - 1; int j = (i + n - 1) % n; P2 A = first ? N(i) : N(j), B = last ? N(j) : N(i);
            if (first || last) r.push_back({o[i], A, B, B, false, 0}); else if (dot(A, B) > cs) { P2 m = unit(A + B); r.push_back({o[i], m, m, B, false, 0}); } else if (b <= 0) r.push_back({o[i], A, B, B, false, 0});
            else { float d = min(b, .42f * min(L(j), L(i))); P2 da = unit(o[i] - o[j]), db = unit(o[(i + 1) % n] - o[i]); r.push_back({o[i] - da * d, A, A, unit(A + B), true, 0}); r.push_back({o[i] + db * d, B, B, B, false, 0}); }
        }
        float s = 0; for (size_t i = 0; i < r.size(); i++) { r[i].s = s; if (i + 1 < r.size()) s += len(r[i + 1].p - r[i].p); }
        return r;
    }
    static float around(const vector<Rim>& r) { return r.back().s + len(r[0].p - r.back().p); }

    // Ears of a polygon with holes. Loops hold indices into p; the first is the outline.
    static vector<Tri> ears(const Ring& p, vector<vector<int>> loops) {
        auto area = [&](const vector<int>& l) { float a = 0; for (size_t i = 0; i < l.size(); i++) a += turnof(p[l[i]], p[l[(i + 1) % l.size()]]); return a; };
        for (size_t i = 0; i < loops.size(); i++) if ((area(loops[i]) < 0) == (i == 0)) std::reverse(loops[i].begin(), loops[i].end());
        std::sort(loops.begin() + 1, loops.end(), [&](const vector<int>& a, const vector<int>& b) { float x = -1e9f, y = -1e9f; for (int i : a) x = max(x, p[i].x); for (int i : b) y = max(y, p[i].x); return x > y; });
        vector<int> o = loops[0];
        for (size_t h = 1; h < loops.size(); h++) {
            auto& l = loops[h]; float best = 1e18f; size_t bi = 0, bj = 0;
            for (size_t j = 0; j < l.size(); j++) for (size_t i = 0; i < o.size(); i++) {
                P2 a = p[l[j]], b = p[o[i]]; float d = dot(b - a, b - a); if (d >= best) continue; bool ok = true;
                auto hit = [&](const vector<int>& q) { for (size_t k = 0; k < q.size() && ok; k++) { int s = q[k], e = q[(k + 1) % q.size()]; if (s == l[j] || e == l[j] || s == o[i] || e == o[i]) continue; P2 c = p[s], f = p[e]; if (turnof(b - a, c - a) * turnof(b - a, f - a) < 0 && turnof(f - c, a - c) * turnof(f - c, b - c) < 0) ok = false; } };
                hit(o); for (size_t m = h; m < loops.size(); m++) hit(loops[m]); if (ok) best = d, bi = i, bj = j;
            }
            vector<int> n(o.begin(), o.begin() + bi + 1); for (size_t k = 0; k <= l.size(); k++) n.push_back(l[(bj + k) % l.size()]); n.insert(n.end(), o.begin() + bi, o.end()); o = n;
        }
        vector<Tri> r; int stuck = 0; size_t i = 0;
        while (o.size() > 3 && stuck < int(o.size()) * 2) {
            size_t n = o.size(); int a = o[(i + n - 1) % n], b = o[i % n], c = o[(i + 1) % n]; float k = turnof(p[b] - p[a], p[c] - p[b]); bool ear = k > 1e-9f;
            for (size_t q = 0; ear && q < n; q++) { int d = o[q]; if (d == a || d == b || d == c || len(p[d] - p[a]) < 1e-6f || len(p[d] - p[b]) < 1e-6f || len(p[d] - p[c]) < 1e-6f) continue; if (turnof(p[b] - p[a], p[d] - p[a]) >= 0 && turnof(p[c] - p[b], p[d] - p[b]) >= 0 && turnof(p[a] - p[c], p[d] - p[c]) >= 0) ear = false; }
            if (ear || std::fabs(k) <= 1e-9f) { if (ear) r.push_back({a, b, c}); o.erase(o.begin() + i % n); stuck = 0; i = i % n ? i % n - 1 : 0; } else { i = (i + 1) % n; stuck++; }
        }
        if (o.size() == 3) r.push_back({o[0], o[1], o[2]}); return r;
    }

    // ---- solids
    // An outline pushed along z from z0 to z1. ends: 1 the low cap, 2 the high cap, 3 both. The grain follows the longer way.
    void prism(const Ring& outline, float z0, float z1, float b = .15f, const vector<Ring>& holes = {}, int ends = 3) {
        if (z1 < z0) std::swap(z0, z1); b = min(soft(b), (z1 - z0) * .3f); P2 lo = {1e9f, 1e9f}, hi = {-1e9f, -1e9f}; for (auto& p : outline) lo = {min(lo.x, p.x), min(lo.y, p.y)}, hi = {max(hi.x, p.x), max(hi.y, p.y)}; bool bar = z1 - z0 > max(hi.x - lo.x, hi.y - lo.y);
        float A = z0 + (ends & 1 ? b : 0), B = z1 - (ends & 2 ? b : 0); Ring cap; vector<vector<int>> loops;
        for (size_t h = 0; h <= holes.size(); h++) {
            auto r = rim(h ? holes[h - 1] : outline, b); int n = int(r.size()); float sg = h ? -1.f : 1.f, full = around(r); vector<P2> in(n); vector<int> loop;
            for (int i = 0; i < n; i++) { P2 e0 = r[(i + n - 1) % n].e, e1 = r[i].e; float k = max(1 + dot(e0, e1), .3f); in[i] = r[i].p - (e0 + e1) * (sg * b / k); loop.push_back(int(cap.size())); cap.push_back(in[i]); }
            loops.push_back(loop);
            for (int i = 0; i < n; i++) {
                int j = (i + 1) % n; float s0 = r[i].s, s1 = j ? r[j].s : full, w = r[i].cut ? 1.f : 0.f; V na(r[i].b.x * sg, r[i].b.y * sg, 0), nb(r[j].a.x * sg, r[j].a.y * sg, 0); P2 p = r[i].p, q = r[j].p;
                auto P = [&](P2 c, float z, V m, float wear, float s) { return bar ? put(V(c.x, c.y, z), m, wear, z, s) : put(V(c.x, c.y, z), m, wear, s, z); };
                int k = P(p, A, na, w, s0); P(q, A, nb, w, s1); P(q, B, nb, w, s1); P(p, B, na, w, s0); quad(k, k + 1, k + 2, k + 3);
                if (b > 0) for (int e = 0; e < 2; e++) if (ends & (1 << e)) { float z = e ? B : A, Z = e ? z1 : z0; V up(0, 0, e ? 1.f : -1.f); int m = P(p, z, na, 1, s0); P(q, z, nb, 1, s1); P(in[j], Z, up, 1, s1); P(in[i], Z, up, 1, s0); quad(m, m + 1, m + 2, m + 3); }
            }
        }
        auto f = ears(cap, loops); for (int e = 0; e < 2; e++) if (ends & (1 << e)) { int k = int(v.size()); for (auto& p : cap) put(V(p.x, p.y, e ? z1 : z0), V(0, 0, e ? 1.f : -1.f), 0, p.x, p.y); for (auto& q : f) tri(k + q[0], k + q[1], k + q[2]); }
    }
    void box(V lo, V hi, float b = .15f) {
        V a = mn(lo, hi), c = mx(lo, hi), d = c - a; int k = d.x >= d.y && d.x >= d.z ? 0 : d.y >= d.z ? 1 : 2; const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
        auto h = into(k == 0 ? axes(V(), Y, Z, X) : k == 1 ? axes(V(), Z, X, Y) : axes(V(), X, Y, Z)); prism(k == 0 ? span(a.y, a.z, c.y, c.z) : k == 1 ? span(a.z, a.x, c.z, c.x) : span(a.x, a.y, c.x, c.y), a[k], c[k], b);
    }
    // A bar of any section from a to b; up is where the section's y points.
    void bar(const Ring& section, V a, V b, float bevel = .1f, V up = V(0, 0, 1), int ends = 3) { auto h = into(lay(a, b, up)); prism(section, 0, len(b - a), bevel, {}, ends); }
    void rod(V a, V b, float r, int n = 10, float bevel = 0, int ends = 3) { bar(circle(r, sides(n)), a, b, bevel, V(0, 0, 1), ends); }

    // Turned about z. Profile points are x = radius, y = height, listed so that the outside lies to the right of the way you walk (upwards on the outside).
    void lathe(const Ring& profile, int n, float b = 0, float a0 = 0, float a1 = 360) {
        auto r = rim(profile, soft(b), false); n = max(3, int(sides(n) * (std::fabs(a1 - a0) / 360) + .99f)); float R = 0; for (auto& p : profile) R = max(R, p.x);
        for (size_t i = 0; i + 1 < r.size(); i++) {
            P2 p = r[i].p, q = r[i + 1].p, na = r[i].b, nb = r[i + 1].a; bool flat = std::fabs(r[i].e.y) > .8f; float w = r[i].cut ? 1.f : 0.f; int k = int(v.size());
            for (int j = 0; j <= n; j++) { float a = (a0 + (a1 - a0) * j / n) * PI / 180, c = std::cos(a), s = std::sin(a); if (flat) { put(V(p.x * c, p.x * s, p.y), V(na.x * c, na.x * s, na.y), w, p.x * c, p.x * s); put(V(q.x * c, q.x * s, q.y), V(nb.x * c, nb.x * s, nb.y), w, q.x * c, q.x * s); } else { put(V(p.x * c, p.x * s, p.y), V(na.x * c, na.x * s, na.y), w, a * R, r[i].s); put(V(q.x * c, q.x * s, q.y), V(nb.x * c, nb.x * s, nb.y), w, a * R, r[i + 1].s); } }
            for (int j = 0; j < n; j++) quad(k + 2 * j, k + 2 * j + 2, k + 2 * j + 3, k + 2 * j + 1);
        }
    }
    // A closed section carried along a path with true mitres. Gentle bends stay smooth.
    void sweep(const Ring& section, vector<V> path, bool loop = false, float b = 0, V up = V(0, 0, 1), int ends = 3) {
        vector<V> c; for (auto& p : path) if (c.empty() || len(p - c.back()) > 1e-3f) c.push_back(p); if (loop && len(c[0] - c.back()) < 1e-3f) c.pop_back(); int n = int(c.size()), m = loop ? n : n - 1; if (m < 1) return; auto r = rim(section, soft(b)); int k = int(r.size()); float full = around(r);
        vector<Pose> f(m); for (int i = 0; i < m; i++) { V d = unit(c[(i + 1) % n] - c[i]); if (!i) { f[0] = lay(c[0], c[1 % n], up); continue; } Pose q = f[i - 1]; V o = q.m[2], x = cross(o, d); float s = len(x), g = dot(o, d); if (s > 1e-6f) { x = x / s; auto R = [&](V w) { return w * g + cross(x, w) * s + x * (dot(x, w) * (1 - g)); }; q.m[0] = unit(R(q.m[0])); q.m[1] = unit(R(q.m[1])); } q.m[2] = d; q.t = c[i]; f[i] = q; }
        auto corner = [&](int seg, int pt, P2 p) { V o = f[seg].m[0] * p.x + f[seg].m[1] * p.y; int a = pt - 1, z = pt; if (loop) a = (a + n) % n, z = z % n; if (!loop && (pt == 0 || pt == n - 1)) return c[pt % n] + o; V N = f[a % m].m[2] + f[z % m].m[2]; return c[pt % n] + o - f[seg].m[2] * (dot(o, N) / max(dot(f[seg].m[2], N), .2f)); };
        float along = 0; for (int i = 0; i < m; i++) {
            float l = len(c[(i + 1) % n] - c[i]); auto turnN = [&](int o, P2 q) { V me = f[i].m[0] * q.x + f[i].m[1] * q.y; if (o < 0 || o >= m) { if (!loop) return me; o = (o + m) % m; } return dot(f[o].m[2], f[i].m[2]) > .8f ? unit(me + f[o].m[0] * q.x + f[o].m[1] * q.y) : me; };
            for (int j = 0; j < k; j++) { int j2 = (j + 1) % k; float s0 = r[j].s, s1 = j2 ? r[j2].s : full, w = r[j].cut ? 1.f : 0.f; int a = put(corner(i, i, r[j].p), turnN(i - 1, r[j].b), w, along, s0); put(corner(i, i + 1, r[j].p), turnN(i + 1, r[j].b), w, along + l, s0); put(corner(i, i + 1, r[j2].p), turnN(i + 1, r[j2].a), w, along + l, s1); put(corner(i, i, r[j2].p), turnN(i - 1, r[j2].a), w, along, s1); quad(a, a + 1, a + 2, a + 3); }
            along += l;
        }
        if (!loop) { Ring q; vector<int> id; for (auto& x : r) { id.push_back(int(q.size())); q.push_back(x.p); } auto e = ears(q, {id}); for (int s = 0; s < 2; s++) if (ends & (1 << s)) { const Pose& g = s ? f[m - 1] : f[0]; V o = s ? c[n - 1] : c[0], N = s ? g.m[2] : -g.m[2]; int a = int(v.size()); for (auto& p : q) put(o + g.m[0] * p.x + g.m[1] * p.y, N, 0, p.x, p.y); for (auto& x : e) tri(a + x[0], a + x[1], a + x[2]); } }
    }
    void tube(const vector<V>& path, float r, int n = 10, bool loop = false, int ends = 3) { sweep(circle(r, sides(n)), path, loop, 0, V(0, 0, 1), ends); }
    // Thin sheet: an open line pushed along z, seen from both sides. For corrugated iron, curtains, spring steel.
    void sheet(const Ring& line, float z0, float z1, float sharp = 30, int rows = 1, float thick = .12f) {
        auto r = rim(line, 0, false, sharp); for (int s = 0; s < 2; s++) { float g = s ? -1.f : 1.f; for (size_t i = 0; i + 1 < r.size(); i++) for (int k = 0; k < rows; k++) { float a = mix(z0, z1, float(k) / rows), b = mix(z0, z1, float(k + 1) / rows); P2 p = r[i].p, q = r[i + 1].p; V na(r[i].b.x * g, r[i].b.y * g, 0), nb(r[i + 1].a.x * g, r[i + 1].a.y * g, 0); V A = na * (thick * .5f), B = nb * (thick * .5f); int m = put(V(p.x, p.y, a) + A, na, 0, r[i].s, a); put(V(q.x, q.y, a) + B, nb, 0, r[i + 1].s, a); put(V(q.x, q.y, b) + B, nb, 0, r[i + 1].s, b); put(V(p.x, p.y, b) + A, na, 0, r[i].s, b); quad(m, m + 1, m + 2, m + 3); } }
    }

    // ---- fixings
    void bolt(V p, V out, float across = 1.9f, float high = .8f) {  // hexagon head on a washer
        if (level == 2 || (level == 1 && across < 2.4f)) return; auto h = into(aim(p, out, std::fabs(out.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))); float r = across / std::sqrt(3.f); lathe({{r * 1.42f, 0}, {r * 1.42f, high * .2f}, {0, high * .2f}}, 14, high * .06f); Ring x = circle(r, 6); prism(x, high * .18f, high * 1.15f, high * .12f, {}, 2);
    }
    void rivet(V p, V out, float r = .9f) { if (level == 2) return; auto h = into(aim(p, out, std::fabs(out.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))); lathe({{r, 0}, {r * .88f, r * .34f}, {r * .5f, r * .6f}, {0, r * .68f}}, 9); }
    void screw(V p, V out, float r = .45f) { if (!fine()) return; auto h = into(aim(p, out, std::fabs(out.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))); float g = r * .16f; for (int s : {-1, 1}) { Ring o; arc(o, {0, 0}, r, s > 0 ? 9.f : 189.f, s > 0 ? 171.f : 351.f, 7); for (auto& q : o) if (std::fabs(q.y) < g) q.y = g * s; prism(o, 0, r * .36f, r * .1f, {}, 2); } prism(circle(r * .96f, 12), 0, r * .16f, 0, {}, 2); }
    void weld(const vector<V>& path, float r = .35f) {  // a stack of coins
        if (!fine() || path.size() < 2) return; for (size_t i = 0; i + 1 < path.size(); i++) { float l = len(path[i + 1] - path[i]); int n = max(1, int(l / (r * 1.5f))); vector<V> c; for (int k = 0; k <= n * 2; k++) c.push_back(mix(path[i], path[i + 1], k / (n * 2.f))); auto h = into(lay(path[i], path[i + 1])); int b = int(v.size()); for (int k = 0; k <= n * 2; k++) for (int s = 0; s <= 6; s++) { float a = 2 * PI * s / 6, q = r * (k % 2 ? 1.f : .74f); put(V(q * std::cos(a), q * std::sin(a), l * k / (n * 2.f)), V(std::cos(a), std::sin(a), k % 2 ? .25f : -.25f), .3f, l * k / (n * 2.f), r * a); } for (int k = 0; k < n * 2; k++) for (int s = 0; s < 6; s++) quad(b + k * 7 + s, b + (k + 1) * 7 + s, b + (k + 1) * 7 + s + 1, b + k * 7 + s + 1); }
    }

    // ---- putting together
    void add(const Kit& k, const Pose& p) { int b = int(v.size()); Pose q = here * p; bool flip = dot(cross(q.m[0], q.m[1]), q.m[2]) < 0; for (auto x : k.v) { x.p = q.out(x.p); x.n = q.dir(x.n); v.push_back(x); } for (auto f : k.t) { if (flip) std::swap(f[1], f[2]); t.push_back({f[0] + b, f[1] + b, f[2] + b, f[3]}); } for (auto l : k.lamps) { l.at = q.out(l.at); l.aim = q.dir(l.aim); lamps.push_back(l); } }
    void lamp(const string& kind, V p, V aimed = V(0, 0, -1), float length = 0) { lamps.push_back({here.out(p), here.dir(aimed), kind, length}); }
    // Takes in something sculpted in the Atelier (carve, reduce, drape, make). uv come from the side each face looks at. Slots in the model are kept when keep is true.
    void take(const Model& m, bool keep = false) {
        std::map<array<int, 2>, int> id; int was = slot; for (auto& f : m.t) { V n = ab(cross(m.v[f[2]].p - m.v[f[0]].p, m.v[f[1]].p - m.v[f[0]].p)); int k = n.x > n.y && n.x > n.z ? 0 : n.y > n.z ? 1 : 2, q[3]; if (keep) slot = f[3]; for (int i = 0; i < 3; i++) { auto it = id.find({f[i], k}); if (it == id.end()) { const Vert& x = m.v[f[i]]; int j = put(x.p, x.n, sat((x.c[1] - .56f) * 3.2f), k == 0 ? x.p.y : x.p.x, k == 2 ? x.p.y : x.p.z); v[j].c[0] = x.c[0]; it = id.emplace(array<int, 2>{f[i], k}, j).first; } q[i] = it->second; } tri(q[0], q[1], q[2]); } slot = was;
    }
    void take(const Mesh& m, float angle = 40) { Model o; append(o, m, slot, angle, nullptr, m.n.size() == m.p.size() ? .5f : 0, 0, [](Vert&) {}); light(o, 24, 30); take(o); }
    // Pushes everything through f, normals included. For dents, sag and twist. Needs enough corners to bend.
    void warp(const function<V(V)>& f, size_t from = 0) { for (size_t i = from; i < v.size(); i++) { V p = v[i].p, n = v[i].n, a = f(p); float e = .05f; V dx = f(p + V(e, 0, 0)) - a, dy = f(p + V(0, e, 0)) - a, dz = f(p + V(0, 0, e)) - a; v[i].n = unit(cross(dy, dz) * n.x + cross(dz, dx) * n.y + cross(dx, dy) * n.z); v[i].p = a; } }
    // Real openness for every corner. Worth it when faces are small.
    void shade(int rays = 40, float reach = 40) { Model m = model(); light(m, rays, reach); for (size_t i = 0; i < v.size(); i++) v[i].c[0] = m.v[i].c[0]; }
    void bounds(V& lo, V& hi) const { lo = V(1e9f); hi = V(-1e9f); for (auto& x : v) lo = mn(lo, x.p), hi = mx(hi, x.p); }

    // ---- out
    Model model() const { Model m; for (auto& x : v) { Vert y; y.p = x.p; y.n = x.n; y.c[0] = x.c[0]; y.c[1] = .5f + .4f * x.c[1]; y.c[2] = 0; m.v.push_back(y); } for (auto& f : t) m.t.push_back({f[0], f[1], f[2], f[3] * 16 + int(v[f[0]].c[3] * 15 + .5f)}); return m; }
    void save(const string& name) const {
        FILE* f = fopen(("Saved/Kit/" + name + "_" + std::to_string(level) + ".kit").c_str(), "wb"); if (!f) { printf("cannot write %s\n", name.c_str()); return; } int used = 0; for (auto& q : t) used |= 1 << q[3]; int h[4] = {0x3154494B, int(v.size()), int(t.size()), used}; fwrite(h, 4, 4, f); fwrite(v.data(), sizeof(Point), v.size(), f); fwrite(t.data(), 16, t.size(), f); fclose(f);
    }
};
static_assert(sizeof(Kit::Point) == 48, "the file holds 48 bytes per corner");

// Builds the three levels, writes them and the note beside them, and says what came out.
inline Kit finish(const string& name, const function<void(Kit&)>& build, const string& note = "", const string& joint = "") {
    Kit first; string say; for (int l = 0; l < 3; l++) { Kit k(l); build(k); k.save(name); say += (l ? " / " : "") + std::to_string(k.t.size()); if (!l) first = k; }
    V lo, hi; first.bounds(lo, hi); FILE* f = fopen(("Saved/Kit/" + name + ".json").c_str(), "wb"); fprintf(f, "{\"size\":[%.1f,%.1f,%.1f],\"low\":[%.1f,%.1f,%.1f],\"note\":\"%s\",\"joint\":\"%s\",\"lights\":[", hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, lo.x, lo.y, lo.z, note.c_str(), joint.c_str());
    for (size_t i = 0; i < first.lamps.size(); i++) { auto& l = first.lamps[i]; fprintf(f, "%s{\"at\":[%.1f,%.1f,%.1f],\"kind\":\"%s\",\"aim\":[%.2f,%.2f,%.2f],\"length\":%.0f}", i ? "," : "", l.at.x, l.at.y, l.at.z, l.kind.c_str(), l.aim.x, l.aim.y, l.aim.z, l.length); } fprintf(f, "]}\n"); fclose(f);
    printf("  %-22s %s triangles, %.0f x %.0f x %.0f cm\n", name.c_str(), say.c_str(), hi.x - lo.x, hi.y - lo.y, hi.z - lo.z); return first;
}
inline vector<Paint> inks() {  // stand-in colours for the quick preview
    static const V pal[16] = {V(.62f, .57f, .44f), V(.20f, .30f, .20f), V(.27f, .29f, .30f), V(.03f, .03f, .033f), V(.36f, .04f, .03f), V(.50f, .32f, .07f), V(.05f, .08f, .15f), V(.68f, .68f, .65f), V(.22f, .08f, .05f), V(.36f, .46f, .52f), V(.17f, .18f, .09f), V(.04f, .10f, .07f), V(.55f, .20f, .04f), V(.55f, .50f, .40f), V(.09f, .095f, .10f), V(.08f, .24f, .25f)};
    struct S { V c; float r, m; }; static const S s[SLOTS] = {{V(1.f), .42f, 0}, {V(.46f, .45f, .43f), .38f, 1}, {V(.62f, .61f, .58f), .16f, 1}, {V(.13f, .125f, .12f), .62f, .6f}, {V(.55f, .40f, .17f), .34f, 1}, {V(.60f, .30f, .17f), .36f, 1}, {V(1.f), .14f, 0}, {V(.035f, .034f, .033f), .7f, 0}, {V(.55f, .52f, .45f), .92f, 0}, {V(.16f, .07f, .045f), .5f, 0}, {V(.20f, .10f, .045f), .4f, 0}, {V(.42f, .30f, .18f), .85f, 0}, {V(.10f, .13f, .13f), .06f, 0}, {V(.55f, .28f, .06f), .1f, 0}, {V(.9f), .5f, 0}, {V(.50f, .48f, .44f), .75f, 0}, {V(.60f, .54f, .40f), .9f, 0}, {V(.22f, .22f, .21f), .55f, 1}};
    vector<Paint> o(SLOTS * 16); for (int i = 0; i < SLOTS; i++) for (int j = 0; j < 16; j++) { Paint& p = o[i * 16 + j]; p.col = s[i].c * (i == PAINT || i == ENAMEL ? pal[j] : V(1.f)); p.rough = s[i].r; p.metal = s[i].m; if (i == BULB) p.glow = V(4, 4.6f, 4.0f); if (i == JAR) p.glow = V(1.5f, .62f, .10f); } return o;
}
// Pictures land in Saved/Kit/look/<name>.ppm (kit.sh turns them into .jpg)
inline void show(const Kit& k, const string& name, const vector<Shot>& shots, int w = 640, int h = 640, int cols = 3) { picture(k.model(), inks(), shots, w, h, cols, "Saved/Kit/look/" + name + ".ppm"); }
inline void show(const Kit& k, const string& name) { V a, b; k.bounds(a, b); V c = (a + b) * .5f; float s = len(b - a) * .82f; show(k, name, {{35, 18, c, s}, {90, 6, c, s}, {0, 6, c, s}, {215, 24, c, s}, {35, -20, c, s}, {20, 60, c, s}}); }
