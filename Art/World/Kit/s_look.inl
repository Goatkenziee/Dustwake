// s_look.inl: pictures of the pieces in believable light. Perspective, many copies of a piece, sun through glass and grating, jars that light
// what stands beside them, dust in the air. Only for judging the pieces; the game has its own light.
// The picture uses the engine's hands: looking along x, y is to the right.
#pragma once
#include "s_common.inl"
#include <immintrin.h>
extern "C" __declspec(dllimport) int __stdcall MoveFileExA(const char*, const char*, unsigned long);

struct Bvh {
    struct alignas(16) Node { float b[2][2][4]; };  // for each child: low corner and first, high corner and count (0: another node)
    vector<Node> node; vector<int> order; const vector<V>*L = nullptr, *H = nullptr; int most = 4;
    static int& whole(float& f) { return reinterpret_cast<int&>(f); }
    static float area(V d) { return d.x * d.y + d.y * d.z + d.z * d.x; }
    void build(const vector<V>& lo, const vector<V>& hi, int leaf) { L = &lo; H = &hi; most = leaf; order.resize(lo.size()); for (size_t i = 0; i < order.size(); i++) order[i] = int(i); node.assign(1, {}); fill(0, 0, int(order.size())); }
    int part(int a, int b) {  // the best of twelve cuts along each axis
        const int N = 12; V cl(1e9f), ch(-1e9f); for (int i = a; i < b; i++) { V c = (*L)[order[i]] + (*H)[order[i]]; cl = mn(cl, c); ch = mx(ch, c); } float best = 1e30f; int ax = -1, at = 0;
        for (int k = 0; k < 3; k++) {
            float w = ch[k] - cl[k]; if (w < 1e-6f) continue; V lo[N], hi[N]; int n[N] = {}; for (int i = 0; i < N; i++) lo[i] = V(1e9f), hi[i] = V(-1e9f);
            for (int i = a; i < b; i++) { int o = order[i], q = min(N - 1, int(((*L)[o][k] + (*H)[o][k] - cl[k]) / w * N)); n[q]++; lo[q] = mn(lo[q], (*L)[o]); hi[q] = mx(hi[q], (*H)[o]); }
            float right[N] = {}; V l(1e9f), h(-1e9f); int c = 0; for (int i = N - 1; i > 0; i--) { l = mn(l, lo[i]); h = mx(h, hi[i]); c += n[i]; right[i] = c ? area(h - l) * c : 0; }
            l = V(1e9f); h = V(-1e9f); c = 0; for (int i = 0; i < N - 1; i++) { l = mn(l, lo[i]); h = mx(h, hi[i]); c += n[i]; float s = (c ? area(h - l) * c : 0) + right[i + 1]; if (c && c < b - a && s < best) best = s, ax = k, at = i; }
        }
        if (ax < 0) return (a + b) / 2; float w = ch[ax] - cl[ax]; int r = int(std::partition(order.begin() + a, order.begin() + b, [&](int o) { return min(N - 1, int(((*L)[o][ax] + (*H)[o][ax] - cl[ax]) / w * N)) <= at; }) - order.begin()); return r == a || r == b ? (a + b) / 2 : r;
    }
    void fill(int id, int a, int b) {
        int r[3] = {a, b - a <= most ? b : part(a, b), b}; for (int c = 0; c < 2; c++) {
            V lo(1e9f), hi(-1e9f); for (int i = r[c]; i < r[c + 1]; i++) lo = mn(lo, (*L)[order[i]]), hi = mx(hi, (*H)[order[i]]); int n = r[c + 1] - r[c], first = r[c]; if (n > most) { first = int(node.size()); node.push_back({}); fill(first, r[c], r[c + 1]); n = 0; } else if (!n) n = 1;
            auto& q = node[id].b[c]; for (int k = 0; k < 3; k++) q[0][k] = lo[k], q[1][k] = hi[k]; whole(q[0][3]) = first; whole(q[1][3]) = n;
        }
    }
    template <class F> bool walk(V o, V d, float& far, const F& leaf) const {  // leaf(first, count, far) says true to stop
        auto inv = [](float v) { return 1 / (std::fabs(v) < 1e-8f ? 1e-8f : v); }; __m128 O = _mm_setr_ps(o.x, o.y, o.z, 0), R = _mm_setr_ps(inv(d.x), inv(d.y), inv(d.z), 0); struct S { float t; int i, n; } st[96]; int n = 0; st[n++] = {0, 0, 0};
        while (n) {
            S s = st[--n]; if (s.t > far) continue; if (s.n) { if (leaf(s.i, s.n, far)) return true; continue; } const Node& N = node[s.i]; S e[2];
            for (int c = 0; c < 2; c++) { __m128 lo = _mm_load_ps(N.b[c][0]), hi = _mm_load_ps(N.b[c][1]), a = _mm_mul_ps(_mm_sub_ps(lo, O), R), b = _mm_mul_ps(_mm_sub_ps(hi, O), R), l = _mm_min_ps(a, b), h = _mm_max_ps(a, b); l = _mm_shuffle_ps(l, l, _MM_SHUFFLE(2, 2, 1, 0)); h = _mm_shuffle_ps(h, h, _MM_SHUFFLE(2, 2, 1, 0)); l = _mm_max_ps(l, _mm_movehl_ps(l, l)); h = _mm_min_ps(h, _mm_movehl_ps(h, h)); float t0 = max(_mm_cvtss_f32(_mm_max_ss(l, _mm_shuffle_ps(l, l, 1))), 0.f), t1 = min(_mm_cvtss_f32(_mm_min_ss(h, _mm_shuffle_ps(h, h, 1))), far); e[c] = {t0 <= t1 ? t0 : 1e30f, whole(const_cast<float&>(N.b[c][0][3])), whole(const_cast<float&>(N.b[c][1][3]))}; }
            int near = e[1].t < e[0].t; if (e[!near].t < 1e29f) st[n++] = e[!near]; if (e[near].t < 1e29f) st[n++] = e[near];
        }
        return false;
    }
};

struct Rand { uint32_t s; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.f; } };
struct Eye { V from, to; float wide = 50; };  // wide: horizontal angle of view
struct Mood { V sun = unit(V(-.62f, -.45f, .78f)), beam = V(6.2f, 5.6f, 4.8f); float soft = .03f; V top = V(.95f, 1.05f, 1.2f), side = V(.50f, .52f, .56f), below = V(.22f, .21f, .20f); float dust = 0; float jars = 1, spill = 1, expose = 1;  // spill: how much more the jars give to their surroundings than to the eye
    V air = V(.9f, .95f, 1.05f); };
struct Portal { V at, a, b, light; };  // a window: light arrives through the patch at, at + a, at + b

struct Scene {
    struct Leaf { V a, e, f; int id, slot; };
    struct Form { Kit kit; Bvh tree; vector<Leaf> leaf; V lo, hi; vector<array<float, 4>> glow; };
    struct Item { int form; Pose p; };
    struct Shine { V p, i; float r; };
    struct Hit { int item = -1, tri = -1; float u = 0, v = 0, far = 1e9f; };
    struct Surf { V p, n, g, col, glow; float rough = .5f, metal = 0; int slot = 0; };
    vector<Form> forms; vector<Item> items; Bvh top; vector<Portal> windows; Mood mood; vector<Shine> lamps; vector<vector<float>> pick; V cell0; int cells[3] = {1, 1, 1}; float cell = 1e9f, grain = 14;  // grain: glowing faces closer together than this make one lamp

    int form(const Kit& k) {
        forms.emplace_back(); Form& f = forms.back(); f.kit = k; vector<V> lo, hi; f.lo = V(1e9f); f.hi = V(-1e9f); std::map<array<int, 3>, array<float, 4>> glow;
        for (auto& t : k.t) {
            V a = k.v[t[0]].p, b = k.v[t[1]].p, c = k.v[t[2]].p, l = mn(a, mn(b, c)), h = mx(a, mx(b, c)); lo.push_back(l - V(1e-3f)); hi.push_back(h + V(1e-3f)); f.lo = mn(f.lo, l); f.hi = mx(f.hi, h);
            if (t[3] == JAR || t[3] == BULB) { V m = (a + b + c) / 3; float s = len(cross(b - a, c - a)) * .5f; auto& g = glow[{int(std::floor(m.x / grain)), int(std::floor(m.y / grain)), int(std::floor(m.z / (2 * grain)))}]; g[0] += m.x * s; g[1] += m.y * s; g[2] += m.z * s; g[3] += t[3] == JAR ? s : -s; }
        }
        for (auto& g : glow) { float s = std::fabs(g.second[3]); if (s > 4) f.glow.push_back({g.second[0] / s, g.second[1] / s, g.second[2] / s, g.second[3]}); }
        f.tree.build(lo, hi, 4); for (int o : f.tree.order) { auto& t = k.t[o]; V a = k.v[t[0]].p; f.leaf.push_back({a, k.v[t[1]].p - a, k.v[t[2]].p - a, o, t[3]}); } return int(forms.size()) - 1;
    }
    void put(int f, const Pose& p) { items.push_back({f, p}); }
    void ready() {
        vector<V> lo, hi; V a(1e9f), b(-1e9f); lamps.clear(); for (auto& i : items) { auto& f = forms[i.form]; V l(1e9f), h(-1e9f); for (int c = 0; c < 8; c++) { V q = i.p.out(V(c & 1 ? f.hi.x : f.lo.x, c & 2 ? f.hi.y : f.lo.y, c & 4 ? f.hi.z : f.lo.z)); l = mn(l, q); h = mx(h, q); } lo.push_back(l - V(.01f)); hi.push_back(h + V(.01f)); a = mn(a, l); b = mx(b, h); for (auto& g : f.glow) lamps.push_back({i.p.out(V(g[0], g[1], g[2])), (g[3] > 0 ? V(1, .47f, .12f) * (mood.jars * mood.spill * 2.2f) : V(.9f, 1.f, .92f) * 6) * std::fabs(g[3] * .25f), std::sqrt(std::fabs(g[3]) / 25)}); }
        top.build(lo, hi, 1); pick.clear(); if (lamps.empty()) return; V d = b - a; cell = max(160.f, max(d.x / 24, max(d.y / 24, d.z / 12))); cell0 = a; for (int k = 0; k < 3; k++) cells[k] = int(d[k] / cell) + 1; pick.resize(size_t(cells[0]) * cells[1] * cells[2]);
#pragma omp parallel for schedule(dynamic, 8)
        for (int c = 0; c < int(pick.size()); c++) { V m = a + V(c % cells[0] + .5f, c / cells[0] % cells[1] + .5f, c / cells[0] / cells[1] + .5f) * cell; auto& p = pick[c]; p.resize(lamps.size()); float s = 0; for (size_t i = 0; i < p.size(); i++) { s += lamps[i].i.x / (len2(lamps[i].p - m) + cell * cell * .3f); p[i] = s; } }
    }
    const Shine* lamp(V p, float r, float& pdf) const { if (lamps.empty()) return nullptr; int q[3]; for (int k = 0; k < 3; k++) q[k] = int(clampf((p[k] - cell0[k]) / cell, 0, float(cells[k] - 1))); auto& c = pick[(size_t(q[2]) * cells[1] + q[1]) * cells[0] + q[0]]; float s = c.back(); size_t i = std::lower_bound(c.begin(), c.end(), r * s) - c.begin(); i = min(i, c.size() - 1); pdf = (c[i] - (i ? c[i - 1] : 0)) / s; return &lamps[i]; }

    template <bool SHADE> float trace(V o, V d, Hit& h) const {  // SHADE: how much light gets through; otherwise the nearest face
        float pass = 1; top.walk(o, d, h.far, [&](int first, int count, float& far) {
            for (int i = first; i < first + count && i < int(top.order.size()); i++) {
                int it = top.order[i]; const Item& q = items[it]; const Form& f = forms[q.form]; V O = q.p.in(o), D(dot(q.p.m[0], d), dot(q.p.m[1], d), dot(q.p.m[2], d));
                if (f.tree.walk(O, D, far, [&](int a, int n, float& far) {
                    for (int j = a; j < a + n && j < int(f.leaf.size()); j++) {
                        const Leaf& t = f.leaf[j]; V P = cross(D, t.f); float det = dot(t.e, P); if (std::fabs(det) < 1e-9f) continue; float w = 1 / det; V T = O - t.a; float u = dot(T, P) * w; if (u < 0 || u > 1) continue; V Q = cross(T, t.e); float v = dot(D, Q) * w; if (v < 0 || u + v > 1) continue; float z = dot(t.f, Q) * w; if (z < .02f || z >= far) continue;
                        if (t.slot == MESH) { auto& k = f.kit.t[t.id]; auto &A = f.kit.v[k[0]], &B = f.kit.v[k[1]], &C = f.kit.v[k[2]]; float a0 = (A.u * (1 - u - v) + B.u * u + C.u * v) * 100, b0 = (A.v * (1 - u - v) + B.v * u + C.v * v) * 100; a0 -= std::floor(a0 / 10) * 10; b0 -= std::floor(b0 / 3.4f) * 3.4f; if (a0 > .7f && b0 > .5f) continue; }
                        if (SHADE) { if (t.slot == GLASS) { pass *= .88f; continue; } pass = 0; return true; } h.item = it; h.tri = t.id; h.u = u; h.v = v; far = z; h.far = z;
                    } return false; })) return true;
            } return false; });
        return pass;
    }
    float clear(V a, V b, float stop = 0) const { V d = b - a; float l = len(d); if (l < 1e-3f) return 1; Hit h; h.far = l - stop; return h.far <= 0 ? 1 : trace<true>(a, d / l, h); }

    static float fine(V p) { return Noise(p) * .6f + Noise(p * 2.3f + V(7.1f, 3.3f, 1.7f)) * .3f + Noise(p * 5.1f) * .15f; }
    Surf surf(const Hit& h, V o, V d) const {
        static const V pal[16] = {V(.50f, .45f, .33f), V(.15f, .22f, .15f), V(.20f, .215f, .22f), V(.022f, .022f, .024f), V(.27f, .032f, .024f), V(.40f, .24f, .05f), V(.035f, .055f, .10f), V(.55f, .55f, .52f), V(.15f, .058f, .038f), V(.26f, .34f, .39f), V(.115f, .12f, .062f), V(.030f, .070f, .050f), V(.40f, .15f, .035f), V(.42f, .38f, .29f), V(.060f, .064f, .067f), V(.06f, .17f, .18f)};
        struct S { V c; float r, m; }; static const S s[SLOTS + 1] = {{V(1.f), .48f, 0}, {V(.34f, .33f, .315f), .42f, 1}, {V(.60f, .59f, .56f), .18f, 1}, {V(.085f, .08f, .076f), .6f, .7f}, {V(.52f, .36f, .14f), .33f, 1}, {V(.55f, .26f, .15f), .35f, 1}, {V(1.f), .13f, 0}, {V(.028f, .027f, .026f), .66f, 0}, {V(.48f, .45f, .38f), .92f, 0}, {V(.12f, .055f, .035f), .5f, 0}, {V(.17f, .082f, .036f), .38f, 0}, {V(.34f, .235f, .135f), .85f, 0}, {V(.9f), .03f, 0}, {V(.55f, .28f, .06f), .08f, 0}, {V(.9f), .5f, 0}, {V(.40f, .385f, .355f), .85f, 0}, {V(.56f, .49f, .35f), .9f, 0}, {V(.16f, .155f, .15f), .5f, 1}, {V(.17f, .165f, .16f), .8f, 0}};  // the last one is the floor of the studio
        const Item& it = items[h.item]; const Kit& k = forms[it.form].kit; auto& t = k.t[h.tri]; auto &A = k.v[t[0]], &B = k.v[t[1]], &C = k.v[t[2]]; float w = 1 - h.u - h.v; Surf r; r.slot = t[3]; r.p = o + d * h.far; r.n = it.p.dir(unit(A.n * w + B.n * h.u + C.n * h.v)); r.g = unit(it.p.dir(cross(C.p - A.p, B.p - A.p))); if (dot(r.g, d) > 0) r.g = -r.g; if (dot(r.n, r.g) < 0) r.n = -r.n; if (dot(r.n, d) > -.02f) r.n = unit(r.n - d * (dot(r.n, d) + .02f));
        float open = A.c[0] * w + B.c[0] * h.u + C.c[0] * h.v, worn = A.c[1] * w + B.c[1] * h.u + C.c[1] * h.v, grime = A.c[2] * w + B.c[2] * h.u + C.c[2] * h.v, tu = (A.u * w + B.u * h.u + C.u * h.v) * 100, tv = (A.v * w + B.v * h.u + C.v * h.v) * 100; int tint = int(A.c[3] * 15 + .5f) & 15;
        const S& m = s[r.slot]; r.col = m.c * (r.slot == PAINT || r.slot == ENAMEL ? pal[tint] : V(1.f)); r.rough = m.r; r.metal = m.m; float big = fine(r.p * .011f), mid = fine(r.p * .06f + V(3.f)), small = Noise(V(tu, tv, 4) * 1.3f), streak = fine(V(tu * .02f, tv * .35f, 1)); const V rust(.105f, .046f, .022f), dust(.20f, .18f, .15f);
        if (r.slot == PAINT) { float c = sat((worn * .9f + mid * .8f + small * .35f + grime * .5f - .86f) * 4); r.col = mix(r.col * (1 + .16f * big), rust * (1 + .5f * small), c); r.rough = mix(r.rough + .12f * mid, .8f, c); }
        else if (r.slot == STEEL || r.slot == IRON || r.slot == MESH) { float c = sat(grime * 1.15f + big * .5f + mid * .5f - worn * .8f - .22f); r.col = mix(r.col * (1 + .1f * small), rust * (1.1f + .5f * small), c); r.metal *= 1 - c * .9f; r.rough = mix(r.rough, .82f, c); }
        else if (r.slot == BRASS || r.slot == COPPER || r.slot == CHROME) { float c = sat(grime * .9f + mid * .45f + big * .3f - worn * .8f - .05f); r.col = mix(r.col, V(.085f, .06f, .032f), c * .8f); r.rough = mix(r.rough, .6f, c); }
        else if (r.slot == ENAMEL) { float c = sat((worn * .8f + mid * .5f + small * .3f - .8f) * 6); r.col = mix(r.col, rust * .7f, c); r.rough = mix(r.rough, .8f, c); }
        else if (r.slot == PINE || r.slot == OAK) { r.col = r.col * (1 + .42f * streak + .2f * big); r.col = mix(r.col, V(.14f, .125f, .105f), sat(grime * .7f + mid * .3f)); } else if (r.slot == PAPER) r.col = r.col * (1 + .15f * mid + .1f * small);
        if (r.slot != GLASS && r.slot != JAR && r.slot != BULB) { float dirt = sat(grime * (.55f + .5f * mid) + (1 - open) * .6f); r.col = r.col * (1 - .55f * dirt); float up = sat(r.n.z * 1.6f - .7f) * sat(.55f + .5f * big) * (r.slot == ENAMEL || r.slot == STONE ? .3f : .62f); r.col = mix(r.col, dust, up); r.rough = mix(r.rough, .95f, up); r.metal *= 1 - up; }
        if (r.slot == JAR) { float f = sat(-dot(r.n, d)); r.glow = V(3.5f, 1.45f, .28f) * ((.28f + .95f * f * f) * (1 + .5f * fine(r.p * .16f)) * mood.jars); } if (r.slot == BULB) r.glow = V(9, 10, 9.2f); return r;
    }
    V sky(V d) const { return d.z > 0 ? mix(mood.side, mood.top, std::sqrt(d.z)) : mix(mood.side, mood.below, min(1.f, -d.z * 3)); }
    static V around(V n, Rand& r, float grip = 1) { float a = 2 * PI * r(), u = r(), c = std::pow(1 - u, 1 / (grip + 1)), s = std::sqrt(max(0.f, 1 - c * c)); V x = unit(cross(n, std::fabs(n.z) < .9f ? EZ : EX)), y = cross(n, x); return x * (s * std::cos(a)) + y * (s * std::sin(a)) + n * c; }
    static V shine(const Surf& s, V v, V l) { float nl = dot(s.n, l), nv = max(dot(s.n, v), .02f); if (nl <= 0) return V(); V h = unit(v + l); float nh = max(dot(s.n, h), 0.f), a = max(s.rough * s.rough, .02f), q = nh * nh * (a * a - 1) + 1, D = a * a / (PI * q * q), k = a / 2, G = 1 / ((nl * (1 - k) + k) * (nv * (1 - k) + k) * 4), fr = std::pow(1 - max(dot(h, v), 0.f), 5.f); V f0 = mix(V(.04f), s.col, s.metal); return (s.col * ((1 - s.metal) / PI) + (f0 + (V(1.f) - f0) * fr) * min(D * G, 30.f)) * nl; }
    V direct(const Surf& s, V v, Rand& r) const {
        V o = s.p + s.g * .05f, e; V l = unit(mood.sun + around(EZ, r) * mood.soft); if (mood.beam.x > 0 && dot(s.n, l) > 0 && dot(s.g, l) > 0) { V b = shine(s, v, l); if (b.x + b.y + b.z > 1e-4f) { Hit h; h.far = 9000; e += b * mood.beam * trace<true>(o, l, h); } }
        float pdf; if (auto* q = lamp(s.p, r(), pdf)) { V to = q->p + around(unit(s.p - q->p), r) * (q->r * .5f) - s.p; float g = len2(to), len_ = std::sqrt(g); l = to / len_; if (dot(s.n, l) > 0 && dot(s.g, l) > 0) { V b = shine(s, v, l) * q->i / (max(g, q->r * q->r) * pdf); if (b.x > 1e-4f) e += b * clear(o, s.p + to, q->r * 1.35f); } }
        if (!windows.empty()) { auto& w = windows[min(int(r() * windows.size()), int(windows.size()) - 1)]; V to = w.at + w.a * r() + w.b * r() - s.p, n = cross(w.a, w.b); float g = len2(to), a = len(n); l = to / std::sqrt(g); if (dot(s.n, l) > 0) { V b = shine(s, v, l) * w.light * (std::fabs(dot(n, l)) / g * windows.size()); if (b.x > 1e-4f) e += b * clear(o, s.p + to); } } return e;
    }
    // One look into the scene: light that arrives, split into what the first surface reflects (its colour taken out) and what comes straight at us.
    void look(V o, V d, Rand& r, V& light, V& base, V& air, V& n0, float& z0) const {
        V T(1.f); bool first = true, mirror = true; light = air = V(); base = V(1.f); n0 = -d; z0 = 9000; float gone = 0; int turns = 0;
        for (int step = 0; step < 12 && turns < 4; step++) {
            Hit h; trace<false>(o, d, h); float l = h.item < 0 ? 6000.f : h.far;
            if (first && mood.dust > 0) { const int N = 3; for (int i = 0; i < N; i++) { float t = l * (i + r()) / N; V p = o + d * t; float w = mood.dust * l / N * std::exp(-mood.dust * (gone + t)); Hit q; q.far = 9000; float g = .55f, c = dot(d, mood.sun), hg = (1 - g * g) / (4 * PI * std::pow(1 + g * g - 2 * g * c, 1.5f)); air += T * mood.air * mood.beam * (w * hg * trace<true>(p, mood.sun, q)); float pdf; if (auto* s = lamp(p, r(), pdf)) { float e = max(len2(s->p - p), 900.f); air += T * s->i * (w / (4 * PI) / (e * pdf) * clear(p, s->p, s->r * 1.35f)); } if (!windows.empty()) { auto& s = windows[min(int(r() * windows.size()), int(windows.size()) - 1)]; V to = s.at + s.a * r() + s.b * r() - p; float e = max(len2(to), 2500.f); air += T * s.light * (w / (4 * PI) * std::fabs(dot(cross(s.a, s.b), unit(to))) / e * windows.size() * clear(p, p + to)); } } T *= std::exp(-mood.dust * l); gone += l; }
            if (h.item < 0) { if (mirror || windows.empty()) (first ? air : light) += T * sky(d); break; }
            Surf s = surf(h, o, d); V v = -d; if (first) { n0 = s.n; z0 = gone > 0 ? gone : l; }
            if (s.slot == GLASS) { float c = sat(dot(s.n, v)), f = .04f + .96f * std::pow(1 - c, 5.f); if (first) z0 = l; if (r() < f + .02f) { d = unit(d + s.n * (2 * c)); o = s.p + s.g * .05f; if (first) first = false, base = V(1.f); } else { T = T * V(.90f, .93f, .90f); o = s.p + d * .05f; } continue; }
            if (s.glow.x > 0 && mirror) (first ? air : light) += T * s.glow; if (s.slot == BULB) break;
            V tone = mix(s.col * (1 - s.metal) + V(.04f), s.col + V(.02f), s.metal); if (first) { base = tone; first = false; T = T / tone; } light += mn(T * direct(s, v, r), V(24.f)); turns++;
            float gloss = s.metal > .5f ? .9f : (.04f + .96f * std::pow(1 - sat(dot(s.n, v)), 5.f)) * (1 - s.rough) + .05f; if (r() < gloss) { V m = around(s.n, r, 2 / max(std::pow(s.rough, 4.f), 1e-4f)), q = d - m * (2 * dot(d, m)); if (dot(q, s.g) <= 0) break; d = unit(q); T = T * (s.metal > .5f ? s.col : V(1.f)) * ((s.metal > .5f ? 1.f : .04f + .96f * std::pow(1 - sat(dot(m, v)), 5.f)) / gloss); mirror = s.rough < .35f; } else { d = around(s.n, r); if (dot(d, s.g) <= 0) break; T = T * s.col * ((1 - s.metal) / (1 - gloss)); mirror = false; }
            o = s.p + s.g * .05f; float keep = min(1.f, max(T.x, max(T.y, T.z)) * 1.2f + .1f); if (r() > keep) break; T = T / keep;
        }
        if (first) light = V();
    }

    // Smooths light along surfaces but never across an edge, in growing steps.
    static void calm(vector<V>& c, const vector<V>& n, const vector<float>& z, int W, int H, int rounds, float grip) {
        vector<V> o(c.size()); const float w5[3] = {.375f, .25f, .0625f}; for (int q = 0; q < rounds; q++) { int s = 1 << q;
#pragma omp parallel for schedule(dynamic, 8)
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x; V sum; float all = 0, l0 = c[i].x + c[i].y + c[i].z; for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { int X = x + a * s, Y = y + b * s; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; int j = Y * W + X; float nn = max(dot(n[i], n[j]), 0.f); nn *= nn; nn *= nn; nn *= nn; nn *= nn; float dz = std::fabs(z[i] - z[j]) / (z[i] * .012f * s + .5f), dl = std::fabs(c[j].x + c[j].y + c[j].z - l0) / (l0 * grip + .02f); float w = w5[std::abs(a)] * w5[std::abs(b)] * nn * std::exp(-dz - dl); sum += c[j] * w; all += w; } o[i] = all > 0 ? sum / all : c[i]; } c.swap(o); }
    }
    struct Sum { vector<V> light, base, air, n; vector<float> z; int n_ = 0; };
    void gather(Sum& f, const Eye& e, int W, int H, float seconds, int most) const {
        size_t N = size_t(W) * H; if (f.light.size() != N) { f.light.assign(N, V()); f.base = f.air = f.n = f.light; f.z.assign(N, 0); f.n_ = 0; } V fw = unit(e.to - e.from), rt = unit(cross(EZ, fw)), up = cross(fw, rt); float px = 2 * std::tan(e.wide * PI / 360) / W; double t0 = omp_get_wtime();
        for (int pass = 0; pass < most && (pass < 1 || omp_get_wtime() - t0 < seconds); pass++, f.n_++) {
#pragma omp parallel for schedule(dynamic, 4)
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; Rand r{uint32_t(i * 7919u + f.n_ * 104729u) * 2654435761u | 1u}; for (int k = 0; k < 3; k++) r(); float a = std::fmod(f.n_ * .7548777f + r() * .4f, 1.f), b = std::fmod(f.n_ * .5698403f + r() * .4f, 1.f); V d = unit(fw + rt * ((x + a - W * .5f) * px) + up * ((H * .5f - y - b) * px)), l, c, q, n; float z; look(e.from, d, r, l, c, q, n, z); auto ok = [](V v) { return v.x == v.x && v.y == v.y && v.z == v.z && v.x < 1e6f; }; if (!ok(l) || !ok(q)) continue; f.light[i] += l; f.base[i] += c; f.air[i] += q; f.n[i] += n; f.z[i] += min(z, 9000.f); }
        }
    }
    void save(const Sum& f, int W, int H, const string& name, bool raw = false) const {
        size_t N = size_t(W) * H; vector<V> l = f.light, a = f.air, n = f.n; vector<float> z = f.z; float k = 1.f / f.n_; for (size_t i = 0; i < N; i++) { l[i] *= k; a[i] *= k; n[i] = unit(n[i]); z[i] *= k; } if (!raw) { calm(l, n, z, W, H, f.n_ > 20 ? 3 : f.n_ > 8 ? 4 : 5, f.n_ > 20 ? .35f : .7f); if (mood.dust > 0) calm(a, n, z, W, H, f.n_ > 20 ? 2 : 3, .5f); }
        vector<V> c(N); for (size_t i = 0; i < N; i++) c[i] = (l[i] * f.base[i] * k + a[i]) * mood.expose; int w = W / 4, h = H / 4; vector<V> g(size_t(w) * h), o; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { V s; for (int b = 0; b < 4; b++) for (int q = 0; q < 4; q++) s += mn(c[size_t(y * 4 + b) * W + x * 4 + q], V(12.f)); s = s / 16; g[size_t(y) * w + x] = mx(s - V(.7f), V(0.f)); }
        for (int pass = 0; pass < 6; pass++) { o = g; int st = pass % 2 ? w : 1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { V s; float t = 0; int R = 3 << (pass / 2); for (int q = -R; q <= R; q++) { int X = pass % 2 ? x : x + q, Y = pass % 2 ? y + q : y; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; float e = std::exp(-3.f * q * q / (R * R)); s += o[size_t(Y) * w + X] * e; t += e; } g[size_t(y) * w + x] = s / t; } (void)st; }
        vector<uint8_t> img(N * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float X = clampf(x / 4.f - .5f, 0, w - 1.01f), Y = clampf(y / 4.f - .5f, 0, h - 1.01f); int i = int(X), j = int(Y); float u = X - i, v = Y - j; V b = mix(mix(g[size_t(j) * w + i], g[size_t(j) * w + i + 1], u), mix(g[size_t(j + 1) * w + i], g[size_t(j + 1) * w + i + 1], u), v), e = c[size_t(y) * W + x] + b * .32f; for (int q = 0; q < 3; q++) { float t = max(e[q], 0.f) * .8f; t = t * (2.51f * t + .03f) / (t * (2.43f * t + .59f) + .14f); img[(size_t(y) * W + x) * 3 + q] = uint8_t(clampf(std::pow(sat(t), 1 / 2.2f) * 255 + .5f, 0, 255)); } }
        string p = "Saved/Kit/look/" + name; FILE* q = fopen((p + ".part").c_str(), "wb"); if (!q) return; fprintf(q, "P6\n%d %d\n255\n", W, H); fwrite(img.data(), 1, img.size(), q); fclose(q); MoveFileExA((p + ".part").c_str(), (p + ".ppm").c_str(), 1);
    }
    void shoot(const string& name, const Eye& e, int W = 900, int H = 640, float seconds = 6, int most = 64) { Sum f; gather(f, e, W, H, seconds, most); save(f, W, H, name); printf("    %s: %d rays a dot\n", name.c_str(), f.n_); fflush(stdout); }
};

// Somebody 180 cm tall, to compare with.
inline Kit figure() {
    Kit k(0); k.use(LINEN, 0, .3f); auto limb = [&](const vector<V>& c, const vector<float>& r, float flat = 1) { vector<V> p = Spline(c, 5); loft(k, p, [&r, flat](float t) { float x = t * (r.size() - 1); int i = min(int(x), int(r.size()) - 2); float q = mix(r[i], r[i + 1], x - i); return P2{q, q * flat}; }, 16, EX); };
    for (float s : {-1.f, 1.f}) { limb({V(-1, s * 9, 94), V(1, s * 10, 72), V(2, s * 10, 50), V(-1, s * 10, 28), V(-3, s * 10, 7)}, {9, 8.5f, 6, 6, 4}); limb({V(-9, s * 10, 4), V(-2, s * 10.5f, 5.5f), V(8, s * 11, 4), V(18, s * 12, 2.6f)}, {2.5f, 5, 4.6f, 2.4f}, .8f); limb({V(-2, s * 17, 146), V(-3, s * 23, 134), V(-3, s * 26, 116), V(3, s * 26, 96), V(8, s * 24, 78)}, {4, 5.6f, 4.8f, 4, 3}); }
    limb({V(-1, 0, 88), V(0, 0, 100), V(-1, 0, 118), V(-2, 0, 136), V(-2, 0, 149), V(-1, 0, 154)}, {14, 16, 14.5f, 18.5f, 15, 6}, .62f); limb({V(-1, 0, 150), V(1, 0, 158), V(1, 0, 163)}, {6, 5.4f, 6});
    for (float y : {-1.f, 1.f}) { auto h = k.into(at(-2, y * 17.5f, 145)); Ring o; arc(o, {0, 0}, 5.6f, -90, 90, 7); k.lathe(o, 14); } { auto h = k.into(at(2, 0, 167.5f)); Ring o; for (int i = 0; i <= 12; i++) { float a = (i * 15 - 90) * PI / 180; o.push_back({(7.8f + .7f * std::sin(a)) * std::cos(a), 12.6f * std::sin(a)}); } k.lathe(o, 18); } return k;
}
inline Kit ground(float x0, float y0, float x1, float y1, float z = 0) { Kit k; k.use(SLOTS, 0, .4f); k.face(V(x0, y0, z), V(x1, y0, z), V(x1, y1, z), V(x0, y1, z)); if (k.v[0].n.z < 0) for (auto& p : k.v) p.n = -p.n; for (auto& t : k.t) { V g = cross(k.v[t[2]].p - k.v[t[0]].p, k.v[t[1]].p - k.v[t[0]].p); if (g.z < 0) std::swap(t[1], t[2]); } return k; }

// The piece on a floor with somebody beside it. Views are given in piece space; from below there is no floor in the way.
struct View { Eye e; int w = 900, h = 640; bool man = true; V stand = V(0, 0, 0); };
inline void pose(const Kit& k, const string& name, const vector<View>& views, float seconds = 5, float day = 1) {  // day: 1 a bright yard, .1 a dark hall
    V a, b; k.bounds(a, b); Scene s; if (day < 1) { Mood& m = s.mood; m.beam *= day; m.top *= day; m.side *= day; m.below *= day; m.jars = .45f; } s.put(s.form(k), Pose()); auto bare = s.items; int floor = s.form(ground(a.x - 4000, a.y - 4000, b.x + 4000, b.y + 4000, a.z - .02f)), man = s.form(figure()), i = 0;
    for (auto& v : views) { s.items = bare; if (v.e.from.z > a.z) s.put(floor, Pose()); if (v.man) { V d = v.e.from - v.stand; s.put(man, turn(v.stand, std::atan2(d.y, d.x) * 180 / PI + 25)); } s.ready(); s.shoot(name + (views.size() > 1 ? "_" + std::to_string(i++) : ""), v.e, v.w, v.h, seconds); }
}
// A piece from disk.
inline bool fetch(const string& name, int level, Kit& k) {
    FILE* f = fopen(("Saved/Kit/" + name + "_" + std::to_string(level) + ".kit").c_str(), "rb"); if (!f) return false; int h[4]; k = Kit(level); bool ok = fread(h, 4, 4, f) == 4 && h[0] == 0x3154494B; if (ok) { k.v.resize(h[1]); k.t.resize(h[2]); ok = fread(k.v.data(), sizeof(Kit::Point), h[1], f) == size_t(h[1]) && fread(k.t.data(), 16, h[2], f) == size_t(h[2]); } fclose(f); return ok;
}
// The same main for every group. GROUP writes all its pieces, GROUP look NAME.. writes some and takes their pictures, GROUP build NAME.. only writes them.
struct Bench {
    string how; vector<string> only; double t0; Bench(int n, char** a) : t0(omp_get_wtime()) { polite(2); if (n > 1) how = a[1]; for (int i = 2; i < n; i++) only.push_back(a[i]); }
    void operator()(const string& name, const function<void(Kit&)>& build, const string& note, const vector<View>& views = {}, float day = 1, const string& joint = "") const { if (only.size() && std::find(only.begin(), only.end(), name) == only.end()) return; Kit k = finish(name, build, note, joint); fflush(stdout); if (how == "look" && views.size()) pose(k, name, views, 5, day); }
    ~Bench() { printf("%.1fs\n", omp_get_wtime() - t0); }
};
