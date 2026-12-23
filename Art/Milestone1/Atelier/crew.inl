// People for the Forge. A body that can be put into a pose and taken out of it again, so that gloves, sleeves and coats are made in the
// pose in which they will be seen; and finished guns as guests in the pictures. Include after forge.inl, `using namespace forge`.
#pragma once
#include <memory>
struct Lin { V x = V(1, 0, 0), y = V(0, 1, 0), z = V(0, 0, 1), t; V at(V p) const { return x * p.x + y * p.y + z * p.z + t; } V dir(V p) const { return x * p.x + y * p.y + z * p.z; } };   // columns
inline Lin carry(const Pose& from, const Pose& to) { Lin l; auto c = [&](V e) { return to.dir(V(dot(from.m[0], e), dot(from.m[1], e), dot(from.m[2], e))); }; l.x = c(V(1, 0, 0)); l.y = c(V(0, 1, 0)); l.z = c(V(0, 0, 1)); l.t = to.out(from.in(V())); return l; }  // takes what hangs on `from` along to `to`
struct Held { int b[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0}; };                                 // what a point hangs on
struct Stance { vector<Pose> f; vector<Lin> m; Pose gun; bool armed = false; };                       // every joint in one pose, and what takes a point there from the pose of rest
struct Person {
    Body b; Stance rest;
    bool load(const string& path) { if (!b.load(path)) return false; { double v = 0; for (auto& t : b.m.t) v += dot(b.m.p[t[0]], cross(b.m.p[t[2]], b.m.p[t[1]])); if (v < 0) { for (auto& t : b.m.t) std::swap(t[1], t[2]); b.m.face_normals(); b.tree.build(b.m.p, b.m.t); } } for (auto& q : b.bones) { Pose p; p.m[0] = q.x; p.m[1] = q.y; p.m[2] = q.z; p.t = q.p; rest.f.push_back(p); rest.m.push_back(Lin()); } return true; }
    int id(const char* n) const { return b.bone(n); }
    bool stance(const string& path, Stance& s) const {                                                // written by Bench/tests/pose.cpp
        FILE* f = fopen(path.c_str(), "rb"); if (!f) { printf("missing %s\n", path.c_str()); return false; } int k[2]; fread(k, 4, 2, f); s = rest;
        for (int i = 0; i < k[1]; i++) { char n[33] = {}; float q[7]; fread(n, 1, 32, f); fread(q, 4, 7, f); float X = q[0], Y = q[1], Z = q[2], W = q[3]; Pose p; p.m[0] = {1 - 2 * (Y * Y + Z * Z), 2 * (X * Y + W * Z), 2 * (X * Z - W * Y)}; p.m[1] = {2 * (X * Y - W * Z), 1 - 2 * (X * X + Z * Z), 2 * (Y * Z + W * X)}; p.m[2] = {2 * (X * Z + W * Y), 2 * (Y * Z - W * X), 1 - 2 * (X * X + Y * Y)}; p.t = V(q[4], q[5], q[6]); if (!strcmp(n, "gun")) { s.gun = p; s.armed = true; continue; } for (size_t j = 0; j < b.bones.size(); j++) if (!strcmp(b.bones[j].name, n)) s.f[j] = p; }
        fclose(f); refresh(s); return true;
    }
    void refresh(Stance& s) const { s.m.resize(s.f.size()); for (size_t j = 0; j < s.f.size(); j++) s.m[j] = carry(rest.f[j], s.f[j]); }
    bool under(int i, int root) const { while (i > root) i = b.bones[i].parent; return i == root; }
    void bow(Stance& s, int root, V axis, float deg) const {                                          // turns a bone and all it carries about its own joint
        axis = unit(axis); float a = deg * PI / 180, c = std::cos(a), n = std::sin(a); V o = s.f[root].t; auto R = [&](V v) { return v * c + cross(axis, v) * n + axis * (dot(axis, v) * (1 - c)); };
        for (int i = root; i < int(s.f.size()); i++) if (under(i, root)) { s.f[i].t = o + R(s.f[i].t - o); for (V& m : s.f[i].m) m = R(m); }
    }
    static Lin blend(const Stance& s, const Held& h) { Lin l; l.x = l.y = l.z = l.t = V(); for (int k = 0; k < 4; k++) if (h.w[k] > 0) { auto& m = s.m[h.b[k]]; l.x += m.x * h.w[k]; l.y += m.y * h.w[k]; l.z += m.z * h.w[k]; l.t += m.t * h.w[k]; } return l; }
    static Lin undo(const Lin& l) { V a = cross(l.y, l.z), b = cross(l.z, l.x), c = cross(l.x, l.y); float d = 1 / dot(l.x, a); a = a * d; b = b * d; c = c * d; Lin r; r.x = V(a.x, b.x, c.x); r.y = V(a.y, b.y, c.y); r.z = V(a.z, b.z, c.z); r.t = -r.dir(l.t); return r; }
    Mesh posed(const Stance& s) const {
        Mesh m; m.t = b.m.t; m.p.resize(b.m.p.size());
#pragma omp parallel for
        for (int i = 0; i < int(m.p.size()); i++) { V p; for (int k = 0; k < 8; k++) if (b.bw[i][k] > 0) p += s.m[b.bi[i][k]].at(b.m.p[i]) * b.bw[i][k]; m.p[i] = p; } m.face_normals(); return m;
    }
    static Held four(const std::map<int, float>& sum) { vector<std::pair<float, int>> o; for (auto& s : sum) o.push_back({s.second, s.first}); std::sort(o.rbegin(), o.rend()); Held h; float t = 0; for (int k = 0; k < 4; k++) { h.b[k] = k < int(o.size()) ? o[k].second : 0; h.w[k] = k < int(o.size()) ? o[k].first : 0; t += h.w[k]; } for (float& w : h.w) w /= max(t, 1e-9f); return h; }
    void grip(const Tree& skin, V p, std::map<int, float>& sum, float much = 1) const { float w[3], far = 40; int f = skin.close(p, far, w); if (f < 0) return; for (int k = 0; k < 3; k++) { int v = b.m.t[f][k]; for (int q = 0; q < 8; q++) if (b.bw[v][q] > 0) sum[b.bi[v][q]] += b.bw[v][q] * w[k] * much; } }
    bool arm(int i, int side) const { string n = b.bones[i].name, e = side ? "_l" : "_r"; if (n.size() < 3 || n.substr(n.size() - 2) != e) return false; for (const char* k : {"upperarm", "lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky"}) if (n.rfind(k, 0) == 0) return true; return false; }
    Mesh limbs(const Mesh& m) const { Mesh o = m; o.t.clear(); for (auto& t : m.t) { int in = 0; for (int k : t) in += arm(b.bi[k][0], 0) || arm(b.bi[k][0], 1); if (in == 3) o.t.push_back(t); } o.tidy(); return o; }
};

// A finished asset of the Forge as a guest: Saved/Forge/<set>, standing at `at` (the asset's own space to the picture's).
inline bool guest(Room& r, const string& set, const Pose& at, int level = 0, const char* only = nullptr) {
    string dir = "Saved/Forge/" + set + "/", js; { FILE* f = fopen((dir + "info.json").c_str(), "rb"); if (!f) { printf("no %s\n", dir.c_str()); return false; } char b[4096]; size_t n; while ((n = fread(b, 1, 4096, f)) > 0) js.append(b, n); fclose(f); }
    Room::Extra e; e.maps = std::make_shared<Maps>(); for (int s : {2048, 1024}) { FILE* g = fopen((dir + "work/maps_" + std::to_string(s) + ".bin").c_str(), "rb"); if (!g) continue; bool ok = true; for (auto* m : {&e.maps->bc, &e.maps->n, &e.maps->orm, &e.maps->e}) ok = ok && get(g, *m); fclose(g); if (ok) { e.maps->W = s; break; } } if (!e.maps->W) { printf("no maps for %s\n", set.c_str()); return false; }
    { size_t k = js.find("\"flame\": ["); if (k != string::npos) sscanf(js.c_str() + k, "\"flame\": [%f, %f, %f]", &e.flame.x, &e.flame.y, &e.flame.z); }
    size_t q = js.find("\"parts\""), end = js.find("\n  }", q); while (q < end) {
        size_t a = js.find("    \"", q); if (a == string::npos || a > end) break; size_t b = js.find('"', a + 5); string part = js.substr(a + 5, b - a - 5); size_t line = js.find('\n', b), s = js.find("\"seats\"", b); q = line; int v[4]; if (only && part != only) continue; string path = dir + part + "_" + std::to_string(level) + ".fmd"; FILE* f = fopen(path.c_str(), "rb"); if (!f || fread(v, 4, 4, f) != 4) { if (f) fclose(f); continue; } vector<array<float, 16>> V_(v[1]); vector<array<int, 4>> T(v[2]); fread(V_.data(), 64, V_.size(), f); fread(T.data(), 16, T.size(), f); fclose(f);
        while ((s = js.find("{\"at\"", s + 1)) != string::npos && s < line) {
            Pose p; if (sscanf(js.c_str() + s, "{\"at\": [%f, %f, %f], \"x\": [%f, %f, %f], \"y\": [%f, %f, %f], \"z\": [%f, %f, %f]", &p.t.x, &p.t.y, &p.t.z, &p.m[0].x, &p.m[0].y, &p.m[0].z, &p.m[1].x, &p.m[1].y, &p.m[1].z, &p.m[2].x, &p.m[2].y, &p.m[2].z) != 12) break; int base = int(e.p.size());
            for (auto& x : V_) e.p.push_back(at.out(p.out(V(x[0], x[1], x[2])))); auto dir_ = [&](float a, float b, float c) { return at.dir(p.dir(V(a, b, c))); }; bool flip = dot(cross(at.m[0], at.m[1]), at.m[2]) < 0;
            for (auto& t : T) { array<Room::Corner, 3> k; Tri i; for (int j = 0; j < 3; j++) { auto& x = V_[t[j]]; i[j] = t[j] + base; k[j] = {dir_(x[3], x[4], x[5]), dir_(x[6], x[7], x[8]), flip ? -x[9] : x[9], {x[10], x[11]}}; } if (flip) { std::swap(i[1], i[2]); std::swap(k[1], k[2]); } e.t.push_back(i); e.c.push_back(k); e.slot.push_back(uint8_t(t[3])); }
        }
    }
    r.extras.push_back(std::move(e)); return true;
}

// ------------------------------------------------------------------------------------------------ cloth, sewn as a tube and worn on an arm
// The tube is a grid: `around` threads across, `rows` along, row 0 at the cuff. The arm starts stretched out and bends into its pose while
// the cloth follows, so that the folds are those of a sleeve that somebody has bent. Canvas hardly stretches: many small steps, one round each.
struct Limb3 { V a, b, c; };                                                                          // shoulder, elbow, wrist
struct Sleeve {
    int nu = 136, nv = 208; float length = 60; function<float(float)> girth;                          // cloth: circumference at a place along it (cm from the cuff)
    Limb3 from, to; function<float(float)> upper, lower;                                              // radius of the arm: along the upper arm, along the forearm (cm from the elbow)
    function<float(float)> press;                                                                     // greatest distance from the forearm's middle, at cm from the elbow (a bracer), 0 for none
    float cuffAt = 1.2f, cuffR = 3.6f, topAt = 6, topR = 7.4f, bend = .0f; float stiff = 1; int seed = 1; V seam = V(0, 0, -1);
    vector<V> x, n; vector<float> w;
    int at(int i, int j) const { return j * nu + (i % nu + nu) % nu; }
    float cloth(int j) const { return length * j / (nv - 1); }
    static float seg(V p, V a, V b, float& t) { V d = b - a, q = p - a; float l = len2(d); t = sat(dot(q, d) / l); return len(q - d * t); }
    float skin(V p, const Limb3& L, V& out) const {                                                    // distance to the arm
        float t, s; float dl = seg(p, L.b, L.c, t) - lower(t * len(L.c - L.b)), du = seg(p, L.b, L.a, s) - upper(s * len(L.a - L.b)); V q = dl < du ? mix(L.b, L.c, t) : mix(L.b, L.a, s); out = unit(p - q); return min(dl, du);
    }
    void run(float seconds = 2.6f) {
        const int N = nu * nv; x.assign(N, V()); vector<V> v(N), old(N); std::mt19937 g(seed); std::uniform_real_distribution<float> U(-1, 1); vector<float> rest(nv); for (int j = 0; j < nv; j++) rest[j] = girth(cloth(j)) / nu; const float dv = length / (nv - 1);
        auto frame = [&](const Limb3& L, V& ax, V& s, V& t) { ax = unit(L.b - L.c); s = seam - ax * dot(seam, ax); s = unit(s); t = cross(ax, s); };
        // laid round the stretched arm, gathered evenly between cuff and shoulder
        { V ax, s, t; frame(from, ax, s, t); float lf = len(from.b - from.c), lu = len(from.a - from.b); for (int j = 0; j < nv; j++) { float h = float(j) / (nv - 1) * (lf - cuffAt + lu - topAt) + cuffAt; V c = h < lf ? mix(from.c, from.b, h / lf) : mix(from.b, from.a, (h - lf) / lu); float r = max(rest[j] * nu / (2 * PI) * .96f, (h < lf ? lower(lf - h) : upper(h - lf)) + .15f); if (press && h < lf && press(lf - h) > 0) r = min(r, press(lf - h)); for (int i = 0; i < nu; i++) { float a = 2 * PI * i / nu; x[at(i, j)] = c + (s * std::cos(a) + t * std::sin(a)) * (r + .10f * U(g)); } } }
        const float frameT = 1 / 60.f; const int sub = 18, frames = int(seconds * 60); const float h = frameT / sub; float bendK = .10f * stiff, bend4 = .035f * stiff;
        auto link = [&](int di, int dj, float k, bool onlyPush, auto&& restOf, int step) {             // step: how many neighbours in a colour before the pattern repeats
            for (int c = 0; c < 2; c++) {
                if (dj == 0) {
#pragma omp parallel for schedule(static)
                    for (int j = 0; j < nv; j++) { float r = restOf(j); for (int i = 0; i < nu; i++) { if ((i / step) % 2 != c) continue; V &a = x[at(i, j)], &b = x[at(i + di, j)]; float wa = w[at(i, j)], wb = w[at(i + di, j)]; if (wa + wb <= 0) continue; V d = b - a; float l = len(d); if (l < 1e-6f || (onlyPush && l > r)) continue; V m = d * (k * (l - r) / (l * (wa + wb))); a += m * wa; b -= m * wb; } }
                } else {
#pragma omp parallel for schedule(static)
                    for (int block = 0; block < nv; block += step) { if ((block / step) % 2 != c) continue; for (int j = block; j < min(block + step, nv - dj); j++) { float r = restOf(j); for (int i = 0; i < nu; i++) { V &a = x[at(i, j)], &b = x[at(i + di, j + dj)]; float wa = w[at(i, j)], wb = w[at(i + di, j + dj)]; if (wa + wb <= 0) continue; V d = b - a; float l = len(d); if (l < 1e-6f || (onlyPush && l > r)) continue; V m = d * (k * (l - r) / (l * (wa + wb))); a += m * wa; b -= m * wb; } } }
                }
            } };
        w.assign(N, 1); for (int i = 0; i < nu; i++) { for (int j = 0; j < 2; j++) w[at(i, j)] = 0; w[at(i, nv - 1)] = 0; }
        for (int f = 0; f < frames; f++) {
            float s = ease(0, frames * .55f, float(f)); Limb3 L; { L.a = mix(from.a, to.a, s); V u0 = unit(from.b - from.a), u1 = unit(to.b - to.a), l0 = unit(from.c - from.b), l1 = unit(to.c - to.b); L.b = L.a + unit(mix(u0, u1, s)) * len(to.b - to.a); L.c = L.b + unit(mix(l0, l1, s)) * len(to.c - to.b); }
            V ax, S, T; frame(L, ax, S, T); V top = unit(L.a - L.b), S2 = unit(S - top * dot(S, top)), T2 = cross(top, S2); float drag = f > frames * .8f ? .86f : .985f;
            for (int q = 0; q < sub; q++) {
#pragma omp parallel for schedule(static)
                for (int i = 0; i < N; i++) { old[i] = x[i]; if (w[i] <= 0) continue; v[i] = v[i] * std::pow(drag, 1.f / 3) + V(0, 0, -900) * h; float sp = len(v[i]); if (sp > 300) v[i] *= 300 / sp; x[i] += v[i] * h; }
                for (int i = 0; i < nu; i++) { float a = 2 * PI * i / nu; V d = S * std::cos(a) + T * std::sin(a), e = S2 * std::cos(a) + T2 * std::sin(a); for (int j = 0; j < 2; j++) x[at(i, j)] = L.c + ax * (cuffAt + j * dv) + d * (cuffR + j * .02f); x[at(i, nv - 1)] = L.a - top * topAt + e * topR; }
                link(0, 1, 1, false, [&](int) { return dv; }, 1); link(1, 0, 1, false, [&](int j) { return rest[j]; }, 1); link(1, 1, .45f, false, [&](int j) { return len(rest[j], dv); }, 1); link(-1, 1, .45f, false, [&](int j) { return len(rest[j], dv); }, 1);
                link(0, 2, bendK, true, [&](int) { return 2 * dv; }, 2); link(2, 0, bendK, true, [&](int j) { return 2 * rest[j]; }, 2); link(0, 4, bend4, true, [&](int) { return 4 * dv; }, 4); link(4, 0, bend4, true, [&](int j) { return 4 * rest[j]; }, 4);
                if (q % 6 == 5) apart(dv);
#pragma omp parallel for schedule(static)
                for (int i = 0; i < N; i++) { if (w[i] <= 0) continue; V out; float d = skin(x[i], L, out); if (d < .12f) { x[i] += out * (.12f - d); V slip = x[i] - old[i]; slip -= out * dot(slip, out); x[i] -= slip * .35f; }
                    if (press) { float t; V c = L.c - L.b; float l = len(c), r = seg(x[i], L.b, L.c, t), m = press(t * l); if (m > 0 && t < 1 && r > m) { V p = mix(L.b, L.c, t), o = (x[i] - p) / r; x[i] = p + o * m; V slip = x[i] - old[i]; slip -= o * dot(slip, o); x[i] -= slip * .5f; } }
                    v[i] = (x[i] - old[i]) / h; }
            }
        }
        shade_();
    }
    void apart(float dv) {                                                                             // two folds do not go through each other
        const float r = .30f, c = r; const int N = int(x.size()); V lo(1e9f), hi(-1e9f); for (V& p : x) { lo = mn(lo, p); hi = mx(hi, p); } int n[3]; for (int k = 0; k < 3; k++) n[k] = min(int((hi[k] - lo[k]) / c) + 1, 1000); auto K = [&](V p, int* q) { for (int k = 0; k < 3; k++) q[k] = clampf(int((p[k] - lo[k]) / c), 0, n[k] - 1); return (size_t(q[2]) * n[1] + q[1]) * n[0] + q[0]; };
        static vector<int> head, next; head.assign(size_t(n[0]) * n[1] * n[2], -1); next.assign(N, -1); int q[3]; for (int i = 0; i < N; i++) { size_t k = K(x[i], q); next[i] = head[k]; head[k] = i; } static vector<V> push; push.assign(N, V()); int near_ = int(r / dv) + 2;
#pragma omp parallel for schedule(static, 512)
        for (int i = 0; i < N; i++) { int c3[3]; K(x[i], c3); V o; int cnt = 0; int iu = i % nu, iv = i / nu; for (int z = max(0, c3[2] - 1); z <= min(n[2] - 1, c3[2] + 1); z++) for (int y = max(0, c3[1] - 1); y <= min(n[1] - 1, c3[1] + 1); y++) for (int X_ = max(0, c3[0] - 1); X_ <= min(n[0] - 1, c3[0] + 1); X_++) for (int j = head[(size_t(z) * n[1] + y) * n[0] + X_]; j >= 0; j = next[j]) { int du = std::abs(j % nu - iu); du = min(du, nu - du); if (du <= near_ && std::abs(j / nu - iv) <= near_) continue; V d = x[i] - x[j]; float l = len2(d); if (l > r * r || l < 1e-10f) continue; l = std::sqrt(l); o += d * ((r - l) * .5f / l); cnt++; } if (cnt) push[i] = o / float(cnt); }
        for (int i = 0; i < N; i++) x[i] += push[i] * w[i];
    }
    void shade_() { n.assign(x.size(), V()); for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { V a = x[at(i + 1, j)] - x[at(i - 1, j)], b = x[at(i, min(j + 1, nv - 1))] - x[at(i, max(j - 1, 0))]; n[at(i, j)] = unit(cross(b, a)); } }
    // the same cloth with twice the threads, on smooth curves between them
    Sleeve finer() const {
        Sleeve o = *this; o.nu = nu * 2; o.nv = nv * 2 - 1; o.x.resize(size_t(o.nu) * o.nv); auto cr = [](V a, V b, V c, V d) { return (b + c) * .5625f - (a + d) * .0625f; };
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { o.x[o.at(i * 2, j * 2)] = x[at(i, j)]; o.x[o.at(i * 2 + 1, j * 2)] = cr(x[at(i - 1, j)], x[at(i, j)], x[at(i + 1, j)], x[at(i + 2, j)]); }
        for (int j = 0; j + 1 < nv; j++) for (int i = 0; i < o.nu; i++) { auto r = [&](int k) { return o.x[o.at(i, clamp_(k, nv) * 2)]; }; o.x[o.at(i, j * 2 + 1)] = cr(r(j - 1), r(j), r(j + 1), r(j + 2)); } o.shade_(); return o;
    }
    static int clamp_(int v, int n) { return v < 0 ? 0 : v >= n ? n - 1 : v; }
    void calm(int times) { for (int k = 0; k < times; k++) { vector<V> o = x; for (int j = 1; j + 1 < nv; j++) for (int i = 0; i < nu; i++) o[at(i, j)] = x[at(i, j)] * .5f + (x[at(i + 1, j)] + x[at(i - 1, j)] + x[at(i, j + 1)] + x[at(i, j - 1)]) * .125f; x.swap(o); } shade_(); }
    Mesh mesh(int j0 = 0, int j1 = 1 << 20) const { Mesh m; m.p = x; m.n = n; for (int j = max(j0, 0); j + 1 < min(j1, nv); j++) for (int i = 0; i < nu; i++) { int a = at(i, j), b = at(i + 1, j), c = at(i, j + 1), d = at(i + 1, j + 1); m.t.push_back({a, c, b}); m.t.push_back({b, c, d}); } if (dot(out(m, m.t[0]), n[m.t[0][0]]) < 0) for (auto& f : m.t) std::swap(f[1], f[2]); return m; }
    bool save(const string& path, uint64_t key) const { FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; fwrite(&key, 8, 1, f); fwrite(x.data(), sizeof(V), x.size(), f); fclose(f); return true; }
    bool load(const string& path, uint64_t key) { FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; uint64_t k = 0; x.resize(size_t(nu) * nv); bool ok = fread(&k, 8, 1, f) == 1 && k == key && fread(x.data(), sizeof(V), x.size(), f) == x.size(); fclose(f); if (ok) shade_(); return ok; }
};
