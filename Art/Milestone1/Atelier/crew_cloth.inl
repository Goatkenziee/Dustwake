// Clothes for a whole body. Cloth is cut from a smooth surface round the body at rest, hung on it while the body moves into the stance in which it is
// seen most, and then taken back to rest, where the Forge works. Every point still knows where on the smooth surface it lay before it fell: seams, pockets
// and the weave are drawn there, so they stay straight on the cloth however it hangs. Include after crew_wear.inl.
#pragma once

// A body between two stances, k from 0 to 1: every joint turns in its own socket.
struct Turned { float x = 0, y = 0, z = 0, w = 1; Turned operator*(const Turned& b) const { return {w * b.x + x * b.w + y * b.z - z * b.y, w * b.y - x * b.z + y * b.w + z * b.x, w * b.z + x * b.y - y * b.x + z * b.w, w * b.w - x * b.x - y * b.y - z * b.z}; } Turned back() const { return {-x, -y, -z, w}; } V operator()(V v) const { V u(x, y, z), c = cross(u, v) * 2.f; return v + c * w + cross(u, c); } };
inline Turned turned(const Pose& p) {
    const V &a = p.m[0], &b = p.m[1], &c = p.m[2]; float t = a.x + b.y + c.z; Turned q; if (t > 0) { float s = std::sqrt(t + 1) * 2; q = {(b.z - c.y) / s, (c.x - a.z) / s, (a.y - b.x) / s, s / 4}; } else if (a.x > b.y && a.x > c.z) { float s = std::sqrt(1 + a.x - b.y - c.z) * 2; q = {s / 4, (b.x + a.y) / s, (c.x + a.z) / s, (b.z - c.y) / s}; }
    else if (b.y > c.z) { float s = std::sqrt(1 + b.y - a.x - c.z) * 2; q = {(b.x + a.y) / s, s / 4, (c.y + b.z) / s, (c.x - a.z) / s}; } else { float s = std::sqrt(1 + c.z - a.x - b.y) * 2; q = {(c.x + a.z) / s, (c.y + b.z) / s, s / 4, (a.y - b.x) / s}; } float l = 1 / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return {q.x * l, q.y * l, q.z * l, q.w * l};
}
inline Turned halfway(Turned a, Turned b, float k) { float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; if (d < 0) { b = {-b.x, -b.y, -b.z, -b.w}; d = -d; } float u = 1 - k, v = k; if (d < .9995f) { float o = std::acos(d), s = std::sin(o); u = std::sin((1 - k) * o) / s; v = std::sin(k * o) / s; } Turned q{a.x * u + b.x * v, a.y * u + b.y * v, a.z * u + b.z * v, a.w * u + b.w * v}; float l = 1 / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w); return {q.x * l, q.y * l, q.z * l, q.w * l}; }
inline Stance between(const Person& P, const Stance& a, const Stance& b, float k) {
    Stance s = a; int n = int(a.f.size()); vector<Turned> q(n); for (int i = 0; i < n; i++) {
        int p = P.b.bones[i].parent; Turned A = turned(a.f[i]), B = turned(b.f[i]); V t; if (p < 0) { q[i] = halfway(A, B, k); t = mix(a.f[i].t, b.f[i].t, k); }
        else { Turned Ap = turned(a.f[p]).back(), Bp = turned(b.f[p]).back(); q[i] = q[p] * halfway(Ap * A, Bp * B, k); t = s.f[p].t + q[p](mix(Ap(a.f[i].t - a.f[p].t), Bp(b.f[i].t - b.f[p].t), k)); } s.f[i].t = t; s.f[i].m[0] = q[i](V(1, 0, 0)); s.f[i].m[1] = q[i](V(0, 1, 0)); s.f[i].m[2] = q[i](V(0, 0, 1)); }
    P.refresh(s); return s;
}

// The thin space around cloth: how far a place is from it, and where on the smooth surface the cloth there lay. Only the bricks near it are kept.
struct Veil {
    static constexpr int B = 8, C = B + 1; V lo; float h = .2f, band = .55f; int n[3] = {}; vector<int> at; vector<array<float, 4>> v;
    void build(const vector<V>& p, const vector<V>& nn, const vector<V>& ref, const vector<Tri>& t) {
        V a(1e9f), b(-1e9f); for (V q : p) { a = mn(a, q); b = mx(b, q); } lo = a - V(band + h * 2); const float S = B * h; for (int k = 0; k < 3; k++) n[k] = int((b[k] + band + h * 2 - lo[k]) / S) + 1; at.assign(size_t(n[0]) * n[1] * n[2], -1); int used = 0; vector<vector<int>> who;
        for (int i = 0; i < int(t.size()); i++) { V l = mn(p[t[i][0]], mn(p[t[i][1]], p[t[i][2]])) - V(band), g = mx(p[t[i][0]], mx(p[t[i][1]], p[t[i][2]])) + V(band); int x0[3], x1[3]; for (int k = 0; k < 3; k++) { x0[k] = max(0, int((l[k] - lo[k]) / S)); x1[k] = min(n[k] - 1, int((g[k] - lo[k]) / S)); } for (int z = x0[2]; z <= x1[2]; z++) for (int y = x0[1]; y <= x1[1]; y++) for (int x = x0[0]; x <= x1[0]; x++) { int& s = at[(size_t(z) * n[1] + y) * n[0] + x]; if (s < 0) { s = used++; who.push_back({}); } who[s].push_back(i); } }
        v.assign(size_t(used) * C * C * C, {band, 0, 0, 0}); vector<array<int, 3>> place(used); for (int z = 0; z < n[2]; z++) for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) { int s = at[(size_t(z) * n[1] + y) * n[0] + x]; if (s >= 0) place[s] = {x, y, z}; }
#pragma omp parallel for schedule(dynamic, 16)
        for (int s = 0; s < used; s++) {
            V o = lo + V(float(place[s][0]), float(place[s][1]), float(place[s][2])) * S; auto* q = &v[size_t(s) * C * C * C]; float best[C * C * C]; for (float& f : best) f = band * band;
            for (int i : who[s]) { V A = p[t[i][0]], D = p[t[i][1]], E = p[t[i][2]], l = mn(A, mn(D, E)) - V(band) - o, g = mx(A, mx(D, E)) + V(band) - o; int x0[3], x1[3]; for (int k = 0; k < 3; k++) { x0[k] = max(0, int(std::ceil(l[k] / h))); x1[k] = min(B, int(std::floor(g[k] / h))); }
                for (int z = x0[2]; z <= x1[2]; z++) for (int y = x0[1]; y <= x1[1]; y++) for (int x = x0[0]; x <= x1[0]; x++) { V c = o + V(float(x), float(y), float(z)) * h; float w[3]; V m = Tree::nearest(c, A, D, E, w), d = c - m; float l2 = len2(d); int j = (z * C + y) * C + x; if (l2 >= best[j]) continue; best[j] = l2; V N = nn[t[i][0]] * w[0] + nn[t[i][1]] * w[1] + nn[t[i][2]] * w[2], r = ref[t[i][0]] * w[0] + ref[t[i][1]] * w[1] + ref[t[i][2]] * w[2]; float f = std::sqrt(l2); q[j] = {dot(d, N) < 0 ? -f : f, r.x, r.y, r.z}; } }
        }
    }
    // Distance; r: the place on the smooth surface. Far away it is `band`.
    float look(V p, V* r = nullptr) const {
        V q = (p - lo) / h; int c[3]; for (int k = 0; k < 3; k++) { if (q[k] < 0) return band; c[k] = int(q[k] / B); if (c[k] >= n[k]) return band; } int s = at[(size_t(c[2]) * n[1] + c[1]) * n[0] + c[0]]; if (s < 0) return band; const auto* b = &v[size_t(s) * C * C * C]; int i[3]; float f[3]; for (int k = 0; k < 3; k++) { float e = q[k] - c[k] * B; i[k] = min(int(e), B - 1); f[k] = e - i[k]; }
        float d = 0, w0 = 0; V R; for (int k = 0; k < 8; k++) { float w = (k & 1 ? f[0] : 1 - f[0]) * (k >> 1 & 1 ? f[1] : 1 - f[1]) * (k >> 2 ? f[2] : 1 - f[2]); auto& e = b[((i[2] + (k >> 2)) * C + i[1] + (k >> 1 & 1)) * C + i[0] + (k & 1)]; d += e[0] * w; if (e[0] < band) { R += V(e[1], e[2], e[3]) * w; w0 += w; } } if (r) *r = w0 > 0 ? R / w0 : V(); return d;
    }
};

struct Pattern {                                                                                            // how a garment is cut
    Fn under; V lo, hi; float cell = 1.9f;                                                             // the smooth surface it is cut from, and how far apart its threads are at first
    Fn cut;                                                                                            // below 0 is cloth
    function<float(V, V)> extra;                                                                       // how long a span is in the cloth: its middle and itself on the surface
    Fn pin, least, most;                                                                               // how firmly a place is held where it lies; least and greatest distance from the body
    function<void(V, std::map<int, float>&)> weigh;                                                    // which bones it hangs on, if not simply those of the skin beneath
    float gravity = 600, bend = .22f; int stages = 5, steps = 45, last = 130, even = 24; uint64_t salt = 0;
};
struct Robe {
    vector<V> x, ref, n; vector<Tri> t; vector<Held> held; Tree tree; vector<V> X, R, N; vector<Tri> T; Veil veil; uint64_t key = 0;       // small letters: the mesh for the game. Large ones: twice as fine, for the pictures
    static vector<V> normals(const vector<V>& p, const vector<Tri>& t) { vector<V> n(p.size()); for (auto& f : t) { V c = cross(p[f[2]] - p[f[0]], p[f[1]] - p[f[0]]); for (int k : f) n[k] += c; } for (V& q : n) q = unit(q); return n; }
    static vector<uint8_t> rim(const vector<Tri>& t, size_t n) { std::unordered_map<int64_t, int> e; for (auto& f : t) for (int k = 0; k < 3; k++) { int a = f[k], b = f[(k + 1) % 3]; if (a > b) std::swap(a, b); e[int64_t(a) << 32 | uint32_t(b)]++; } vector<uint8_t> r(n); for (auto& q : e) if (q.second == 1) r[q.first >> 32] = r[q.first & 0xffffffff] = 1; return r; }
    bool load(const string& file) { FILE* f = fopen(file.c_str(), "rb"); if (!f) return false; uint64_t k = 0; bool ok = fread(&k, 8, 1, f) == 1 && k == key && get(f, x) && get(f, ref) && get(f, t) && get(f, held); fclose(f); return ok; }
    void save(const string& file) const { FILE* f = fopen(file.c_str(), "wb"); fwrite(&key, 8, 1, f); put(f, x); put(f, ref); put(f, t); put(f, held); fclose(f); }
    void sew(const Person& P, const Stance& to, const Pattern& c, const string& tag, bool fresh = false) {
        double t0 = omp_get_wtime(); key = 12 + c.salt * 1000003; auto eat = [&](float v) { uint32_t b; memcpy(&b, &v, 4); key = (key ^ b) * 1099511628211ull; }; eat(c.cell); eat(c.gravity); eat(c.bend); eat(float(c.stages * 10000 + c.steps * 100 + c.last)); for (auto& q : to.f) { eat(q.t.x); eat(q.t.y); eat(q.t.z); }
        for (float z = c.lo.z; z < c.hi.z; z += 4.7f) for (float y = c.lo.y; y < c.hi.y; y += 4.7f) for (float x_ = c.lo.x; x_ < c.hi.x; x_ += 4.7f) { V p(x_, y, z); eat(c.under(p)); eat(c.cut(p)); eat(c.pin(p)); eat(c.least(p)); eat(c.most ? c.most(p) : 0); eat(c.extra(p, V(1, 0, 0))); eat(c.extra(p, V(0, 0, 1))); }
        string file = "Saved/Crew/robe_" + tag + ".cloth"; if (fresh || !load(file)) { make(P, to, c, tag); save(file); printf("  %-9s %zu points, %.1fs\n", tag.c_str(), x.size(), omp_get_wtime() - t0); }
        scraps(); n = normals(x, t); tree.build(x, t); X = x; R = ref; T = t; loop(T, {&X, &R}); N = normals(X, T); veil.build(X, N, R, T);
    }
    // Where the cut grazes something else (a forearm beside the coat) a scrap of cloth is left over that belongs to nothing. Only the garment itself stays.
    void scraps() {
        const int M = int(x.size()); vector<int> up(M), many(M), to(M, -1); for (int i = 0; i < M; i++) up[i] = i; auto root = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; }; for (auto& f : t) { up[root(f[0])] = root(f[1]); up[root(f[1])] = root(f[2]); } for (auto& f : t) many[root(f[0])]++;
        const int big = int(std::max_element(many.begin(), many.end()) - many.begin()); vector<Tri> T_; for (auto& f : t) if (root(f[0]) == big) T_.push_back(f); if (T_.size() == t.size()) return; printf("  %zu triangles of loose scraps taken away\n", t.size() - T_.size()); t.swap(T_); int k = 0;
        for (int i = 0; i < M; i++) if (root(i) == big) { to[i] = k; x[k] = x[i]; ref[k] = ref[i]; held[k] = held[i]; k++; } x.resize(k); ref.resize(k); held.resize(k); for (auto& f : t) for (int& q : f) q = to[q]; key ^= 0x5c4a;
    }
    // Where cloth was crushed, under a belt for instance, it lies in jags finer than its own threads. Those are pressed flat; the folds stay.
    static void iron(vector<V>& x, const vector<vector<int>>& ring, const vector<Tri>& t, const vector<uint8_t>& rim, const Field& body, const vector<float>& low) {
        const int M = int(x.size()); for (int r = 0; r < 18; r++) {
            vector<V> n = normals(x, t), o = x; vector<float> w(M), u; for (auto& f : t) { V N = unit(cross(x[f[2]] - x[f[0]], x[f[1]] - x[f[0]])); for (int k : f) w[k] = max(w[k], ramp(.82f, .40f, dot(N, n[k]))); } u = w; for (int i = 0; i < M; i++) for (int j : ring[i]) u[i] = max(u[i], .7f * w[j]);
#pragma omp parallel for schedule(static)
            for (int i = 0; i < M; i++) { if (rim[i] || u[i] < .02f || ring[i].empty()) continue; V m; for (int j : ring[i]) m += o[j]; V p = mix(o[i], m / float(ring[i].size()), .55f * u[i]); float d = body(p); if (d < low[i]) p += unit(body.grad(p)) * (low[i] - d); x[i] = p; }
        }
    }
    void make(const Person& P, const Stance& to, const Pattern& c, const string& tag) {
        Mesh b = carve(c.under, c.lo, c.hi, c.cell); b.face_normals(); { vector<float> k(b.p.size()); for (size_t i = 0; i < k.size(); i++) k[i] = c.cut(b.p[i]); Mesh m; m.p = b.p; m.n = b.n; for (auto& f : b.t) if (k[f[0]] < .25f * c.cell && k[f[1]] < .25f * c.cell && k[f[2]] < .25f * c.cell) m.t.push_back(f); m.tidy(); b = m; }
        { auto e = rim(b.t, b.p.size()); for (size_t i = 0; i < b.p.size(); i++) if (e[i]) for (int k = 0; k < 4; k++) { V d = Grad(c.cut, b.p[i], .1f); b.p[i] -= d * (c.cut(b.p[i]) / max(len2(d), .2f)); V g = Grad(c.under, b.p[i], .1f); b.p[i] -= g * (c.under(b.p[i]) / max(len2(g), .2f)); } }
        // evened out on the surface, then twice as many threads
        t = b.t; ref = b.p; auto e0 = rim(t, ref.size()); { vector<vector<int>> ring(ref.size()); for (auto& f : t) for (int k = 0; k < 3; k++) ring[f[k]].push_back(f[(k + 1) % 3]); for (int r = 0; r < 12; r++) { vector<V> o = ref; for (size_t i = 0; i < ref.size(); i++) { if (e0[i] || ring[i].empty()) continue; V m; for (int j : ring[i]) m += o[j]; ref[i] = mix(o[i], m / float(ring[i].size()), .5f); V g = Grad(c.under, ref[i], .1f); ref[i] -= g * (c.under(ref[i]) / max(len2(g), .2f)); } } }
        loop(t, {&ref}); for (V& p : ref) { V g = Grad(c.under, p, .1f); p -= g * (c.under(p) / max(len2(g), .2f)); } const int M = int(ref.size());
        // bones: those of the skin beneath, evened out along the cloth
        vector<std::map<int, float>> a(M);
#pragma omp parallel for schedule(dynamic, 128)
        for (int i = 0; i < M; i++) { P.grip(P.b.tree, ref[i], a[i]); if (c.weigh) c.weigh(ref[i], a[i]); }
        vector<vector<int>> ring(M); for (auto& f : t) for (int k = 0; k < 3; k++) ring[f[k]].push_back(f[(k + 1) % 3]);
        for (int r = 0; r < c.even; r++) { auto o = a;
#pragma omp parallel for schedule(dynamic, 128)
            for (int i = 0; i < M; i++) { std::map<int, float> g; for (auto& q : o[i]) g[q.first] += q.second * .4f; for (int j : ring[i]) for (auto& q : o[j]) g[q.first] += q.second * .6f / float(ring[i].size()); a[i].swap(g); } }
        held.resize(M); for (int i = 0; i < M; i++) held[i] = Person::four(a[i]);
        // hung on the body, which moves into its stance a little at a time
        Cloth k; k.x = ref; k.ref = ref; k.t = t; k.hold.resize(M); auto e = rim(t, M); vector<float> low(M), top(M); for (int i = 0; i < M; i++) { k.hold[i] = c.pin(ref[i]); (void)e; low[i] = c.least(ref[i]); top[i] = c.most ? c.most(ref[i]) : 1e9f; } k.rule.bend = c.bend; k.rule.gravity = c.gravity; k.rule.iters = 14; k.rule.self_r = c.cell * .30f; k.least = [&](int i) { return low[i]; }; k.press = [&](int i) { return top[i]; }; k.wire(c.extra);
        Stance was = P.rest; P.refresh(was); V blo = c.lo - V(14), bhi = c.hi + V(14);
        for (int s = 0; s <= c.stages; s++) {
            Stance now = between(P, P.rest, to, float(s) / max(c.stages, 1)); if (s) {
#pragma omp parallel for schedule(static)
                for (int i = 0; i < M; i++) k.x[i] = Person::blend(now, held[i]).at(Person::undo(Person::blend(was, held[i])).at(k.x[i])); }
            k.pin.resize(M); for (int i = 0; i < M; i++) k.pin[i] = Person::blend(now, held[i]).at(ref[i]);
            Mesh body = P.posed(now); Field f; f.wrap(body, .8f, 5, .4f, blo, bhi); k.solid = [&](V p) { return f(p); }; k.solid_n = [&](V p) { return f.grad(p); }; k.rule.steps = s == c.stages ? c.last : c.steps; k.run(); if (s == c.stages) iron(k.x, ring, t, e, f, low); was = now; printf("  %s %d/%d\n", tag.c_str(), s, c.stages); fflush(stdout);
        }
        x.resize(M);
#pragma omp parallel for schedule(static)
        for (int i = 0; i < M; i++) x[i] = Person::undo(Person::blend(was, held[i])).at(k.x[i]);
    }
    Held on(V p) const { float w[3], far = 60; int f = tree.close(p, far, w); std::map<int, float> g; if (f >= 0) for (int k = 0; k < 3; k++) { const Held& h = held[t[f][k]]; for (int q = 0; q < 4; q++) if (h.w[q] > 0) g[h.b[q]] += h.w[q] * w[k]; } return Person::four(g); }
    V flat(V p) const { V r; return veil.look(p, &r) < veil.band ? r : flat_(p); }                    // where on the smooth surface a place on the cloth lay
    V flat_(V p) const { float w[3], far = 9; int f = tree.close(p, far, w); return f < 0 ? p : ref[t[f][0]] * w[0] + ref[t[f][1]] * w[1] + ref[t[f][2]] * w[2]; }
    // The mesh for the game with its flat pattern: cut into panels on the smooth surface, where nothing is folded yet.
    void cut(Hull& h, const function<int(V)>& panel) const {
        Hull s; s.p = ref; s.t = t; Edges ed(s.t); shade(s, ed); s.tu.assign(t.size(), Tri{}); s.chart.assign(t.size(), -1); std::map<int, vector<int>> by; for (size_t i = 0; i < t.size(); i++) by[panel((ref[t[i][0]] + ref[t[i][1]] + ref[t[i][2]]) / 3)].push_back(int(i)); for (auto& q : by) cut_open(s, q.second);
        h.p = x; h.t = t; h.uv = s.uv; h.tu = s.tu; h.chart = s.chart;
    }
};
