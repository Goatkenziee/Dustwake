// Forge, part 1: from a distance field to a clean game mesh.
// The surface is cut with cells that are large on flat ground and small at every edge, then thinned as long as each new
// face stays within a given distance of the field. Chamfers survive as real geometry and flat faces stay perfectly flat.

inline void eigen3(float a[3][3], V e[3], float w[3]) {  // axes of a symmetric matrix, a few Jacobi turns
    e[0] = V(1, 0, 0); e[1] = V(0, 1, 0); e[2] = V(0, 0, 1);
    for (int s = 0; s < 6; s++) for (int p = 0; p < 2; p++) for (int q = p + 1; q < 3; q++) {
        if (std::fabs(a[p][q]) < 1e-8f) continue;
        float th = (a[q][q] - a[p][p]) / (2 * a[p][q]), t = (th >= 0 ? 1.f : -1.f) / (std::fabs(th) + std::sqrt(th * th + 1)), c = 1 / std::sqrt(t * t + 1), n = t * c;
        for (int k = 0; k < 3; k++) { float x = a[k][p], y = a[k][q]; a[k][p] = c * x - n * y; a[k][q] = n * x + c * y; }
        for (int k = 0; k < 3; k++) { float x = a[p][k], y = a[q][k]; a[p][k] = c * x - n * y; a[q][k] = n * x + c * y; }
        V x = e[p], y = e[q]; e[p] = x * c - y * n; e[q] = x * n + y * c;
    }
    for (int k = 0; k < 3; k++) w[k] = a[k][k];
}
const float NUDGE = 1.f / 512;  // step for measuring directions; a power of two keeps it exact

// Dual contouring on an octree. h: smallest cell. A cell stays large while the field inside it is a plane within `flat` cm.
inline Mesh mill(const Fn& f, V lo, V hi, float h, float flat = .0011f, float lip = 1.35f) {
    const float S = 8 * h; int nb[3]; for (int a = 0; a < 3; a++) nb[a] = int(std::ceil((hi[a] - lo[a]) / S)) + 1;
    struct Leaf { V x; uint8_t i, j, k, s, in; };                       // corner in cells, size, inside bits of the eight corners
    struct Block { int o[3]; int first = 0; vector<Leaf> leaf; uint16_t id[512]; };
    int total = nb[0] * nb[1] * nb[2]; vector<int> slot(total, -1); vector<Block> live;
    { vector<uint8_t> on(total);
#pragma omp parallel for schedule(dynamic, 256)
      for (int b = 0; b < total; b++) on[b] = std::fabs(f(V(lo.x + (b % nb[0] + .5f) * S, lo.y + (b / nb[0] % nb[1] + .5f) * S, lo.z + (b / nb[0] / nb[1] + .5f) * S))) < .8661f * S * lip;
      int n = 0; for (int b = 0; b < total; b++) if (on[b]) slot[b] = n++; live.resize(n); for (int b = 0; b < total; b++) if (on[b]) { int* o = live[slot[b]].o; o[0] = b % nb[0] * 8; o[1] = b / nb[0] % nb[1] * 8; o[2] = b / nb[0] / nb[1] * 8; } }
#pragma omp parallel for schedule(dynamic, 16)
    for (int bi = 0; bi < int(live.size()); bi++) {
        Block& B = live[bi]; float g[729]; for (float& x : g) x = 1e30f; memset(B.id, 0, sizeof B.id);
        auto P = [&](int i, int j, int k) { return V(lo.x + (B.o[0] + i) * h, lo.y + (B.o[1] + j) * h, lo.z + (B.o[2] + k) * h); };
        auto at = [&](int i, int j, int k) { float& x = g[(k * 9 + j) * 9 + i]; if (x > 1e29f) { x = f(P(i, j, k)); if (x == 0) x = 1e-7f; } return x; };
        auto keep = [&](V x, int i, int j, int k, int s, int in) { B.leaf.push_back({x, uint8_t(i), uint8_t(j), uint8_t(k), uint8_t(s), uint8_t(in)}); uint16_t n = uint16_t(B.leaf.size()); for (int c = k; c < k + s; c++) for (int b = j; b < j + s; b++) for (int a = i; a < i + s; a++) B.id[(c * 8 + b) * 8 + a] = n; };
        struct Job { int i, j, k, s; } st[64]; int n = 0; st[n++] = {0, 0, 0, 8};
        while (n) {
            Job q = st[--n]; int s = q.s, m = s / 2; if (s > 1 && std::fabs(at(q.i + m, q.j + m, q.k + m)) > .8661f * s * h * lip) continue;
            float c[8]; int in = 0; bool split = s > 1 && s * h > .11f;
            if (!split) for (int b = 0; b < 8; b++) { c[b] = at(q.i + (b & 1) * s, q.j + (b >> 1 & 1) * s, q.k + (b >> 2) * s); in |= (c[b] < 0) << b; }
            if (!split && s > 1) {
                float f0 = 0; V d; for (int b = 0; b < 8; b++) { f0 += c[b]; d += V(b & 1 ? c[b] : -c[b], b >> 1 & 1 ? c[b] : -c[b], b >> 2 ? c[b] : -c[b]); } f0 *= .125f; d = d / (4.f * s);
                for (int b = 0; b < 27 && !split; b++) { int x = b % 3, y = b / 3 % 3, z = b / 9; split = std::fabs(at(q.i + x * m, q.j + y * m, q.k + z * m) - f0 - ((x - 1) * d.x + (y - 1) * d.y + (z - 1) * d.z) * m) > flat; }
                if (!split) {
                    if (in == 0 || in == 255) continue; V mid; int cuts = 0; d = d / h;
                    for (int a = 0; a < 3; a++) for (int e = 0; e < 8; e++) if (!(e >> a & 1)) { int o = e | 1 << a; if ((c[e] < 0) == (c[o] < 0)) continue; float t = c[e] / (c[e] - c[o]); V A = P(q.i + (e & 1) * s, q.j + (e >> 1 & 1) * s, q.k + (e >> 2) * s); A[a] += t * s * h; mid += A; cuts++; }
                    mid = mid / float(cuts); mid -= d * (f(mid) / max(dot(d, d), .1f)); keep(mid, q.i, q.j, q.k, s, in); continue;
                }
            }
            if (split) { for (int b = 0; b < 8; b++) st[n++] = {q.i + (b & 1) * m, q.j + (b >> 1 & 1) * m, q.k + (b >> 2) * m, m}; continue; }
            if (in == 0 || in == 255) continue;
            V cut[12], nor[12], mid; int cuts = 0;
            for (int a = 0; a < 3; a++) for (int e = 0; e < 8; e++) if (!(e >> a & 1)) {
                int o = e | 1 << a; float p = c[e], r = c[o]; if ((p < 0) == (r < 0)) continue; bool side = p < 0; V A = P(q.i + (e & 1), q.j + (e >> 1 & 1), q.k + (e >> 2)), E = A; E[a] += h; float t = p / (p - r);
                for (int it = 0; it < 3; it++) { V x = mix(A, E, t); float d = f(x); if (std::fabs(d) < 1e-6f) break; if ((d < 0) == side) { A = x; p = d; } else { E = x; r = d; } t = p / (p - r); }
                cut[cuts] = mix(A, E, t); mid += cut[cuts++];
            }
            mid = mid / float(cuts); float M[3][3] = {}, w[3]; V r, e[3];
            for (int i = 0; i < cuts; i++) { V N = unit(Grad(f, cut[i], NUDGE)); nor[i] = N; float d = dot(N, cut[i] - mid); for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) M[a][b] += N[a] * N[b]; r += N * d; }
            eigen3(M, e, w); V x; for (int k = 0; k < 3; k++) if (w[k] > .022f * cuts) x += e[k] * (dot(e[k], r) / w[k]);
            V L = P(q.i, q.j, q.k); x = mx(mn(mid + x, L + V(1.05f * h)), L - V(.05f * h)); keep(x, q.i, q.j, q.k, 1, in);
        }
    }
    Mesh m; int nv = 0; for (auto& B : live) { B.first = nv; nv += int(B.leaf.size()); } m.p.reserve(nv); m.t.reserve(nv * 2); for (auto& B : live) for (auto& l : B.leaf) m.p.push_back(l.x);
    auto find = [&](const int* c, int& size) { for (int a = 0; a < 3; a++) if (c[a] < 0 || c[a] >= nb[a] * 8) return -1; int b = slot[(size_t(c[2] >> 3) * nb[1] + (c[1] >> 3)) * nb[0] + (c[0] >> 3)]; if (b < 0) return -1; int n = live[b].id[((c[2] & 7) * 8 + (c[1] & 7)) * 8 + (c[0] & 7)]; if (!n) return -1; size = live[b].leaf[n - 1].s; return live[b].first + n - 1; };
    for (auto& B : live) for (size_t li = 0; li < B.leaf.size(); li++) {
        const Leaf& l = B.leaf[li]; int O[3] = {B.o[0] + l.i, B.o[1] + l.j, B.o[2] + l.k}, s = l.s, me = B.first + int(li);
        for (int a = 0; a < 3; a++) for (int e = 0; e < 4; e++) {
            int u = (a + 1) % 3, w = (a + 2) % 3, q0 = (e & 1) << u | (e >> 1) << w; bool p = l.in >> q0 & 1; if (p == bool(l.in >> (q0 | 1 << a) & 1)) continue;
            int E[3]; E[a] = O[a]; E[u] = O[u] + (e & 1) * s; E[w] = O[w] + (e >> 1) * s; static const int du[4] = {-1, 0, 0, -1}, dw[4] = {-1, -1, 0, 0}; int id[4], k = 0; bool mine = true, first = true;
            for (int q = 0; q < 4 && mine; q++) {
                int c[3], size = 0, got = -1; c[u] = E[u] + du[q]; c[w] = E[w] + dw[q]; for (int z = 0; z < s && got < 0; z++) { c[a] = E[a] + z; got = find(c, size); }
                if (got < 0) continue; if (size < s) mine = false; if (size == s && first) { first = false; if (got != me) mine = false; } if (!k || (id[k - 1] != got && id[0] != got)) id[k++] = got;
            }
            if (!mine || k < 3) continue; if (p) std::reverse(id, id + k);
            if (k == 3) { m.t.push_back({id[0], id[1], id[2]}); continue; }
            auto bend = [&](int a, int b, int c, int d) { return dot(unit(out(m, Tri{a, b, c})), unit(out(m, Tri{a, c, d}))); }; float x = bend(id[0], id[1], id[2], id[3]), y = bend(id[1], id[2], id[3], id[0]);
            if (std::fabs(x - y) < 1e-3f ? len2(m.p[id[0]] - m.p[id[2]]) < len2(m.p[id[1]] - m.p[id[3]]) : x > y) { m.t.push_back({id[0], id[1], id[2]}); m.t.push_back({id[0], id[2], id[3]}); } else { m.t.push_back({id[1], id[2], id[3]}); m.t.push_back({id[1], id[3], id[0]}); }
        }
    }
    return m;
}

// Collapses edges, cheapest first, while every new face stays within `limit` of the field and points the way the field does.
// Open borders (where a part dives into its neighbour) may slide by `rim`.
inline Mesh slim(const Mesh& in, const Fn& f, float limit, float rim = .05f) {
    int nv = int(in.p.size()), nt = int(in.t.size()); if (!nt) return in; vector<V> p = in.p; vector<Tri> t = in.t; V o = p[0]; for (auto& v : p) v = v - o; vector<uint8_t> dead(nt), kind(nv); vector<int> head(nv, -1), next(nt * 3, -1), stamp(nv); vector<float> slid(nv); vector<Quad10> Q(nv);
    auto nor = [&](const Tri& q) { return cross(p[q[2]] - p[q[0]], p[q[1]] - p[q[0]]); };
    for (int i = 0; i < nt; i++) { V n = nor(t[i]); float a = len(n); if (a < 1e-12f) { dead[i] = 1; continue; } n = n / a; double d = -dot(n, p[t[i][0]]); for (int k = 0; k < 3; k++) { int v = t[i][k]; Q[v].plane(n.x, n.y, n.z, d, a); next[i * 3 + k] = head[v]; head[v] = i * 3 + k; } }
    vector<uint64_t> key; key.reserve(nt * 3); for (int i = 0; i < nt; i++) if (!dead[i]) for (int k = 0; k < 3; k++) { uint32_t a = t[i][k], b = t[i][(k + 1) % 3]; key.push_back(a < b ? uint64_t(a) << 32 | b : uint64_t(b) << 32 | a); } std::sort(key.begin(), key.end());
    struct E { float c; int a, b, s; bool operator<(const E& o) const { return c > o.c; } }; vector<E> store; store.reserve(key.size() / 2 + 16);
    for (size_t i = 0; i < key.size();) { size_t j = i; while (j < key.size() && key[j] == key[i]) j++; int a = int(key[i] >> 32), b = int(key[i] & 0xffffffff); if (j - i == 1) kind[a] = max<uint8_t>(kind[a], 1), kind[b] = max<uint8_t>(kind[b], 1); if (j - i > 2) kind[a] = kind[b] = 2; i = j; }
    auto each = [&](int v, auto&& go) { for (int c = head[v]; c >= 0; c = next[c]) if (!dead[c / 3]) go(c / 3, c % 3); };
    auto place = [&](int a, int b, V& x) { Quad10 q = Q[a]; q.add(Q[b]); double best = 1e30; auto tryp = [&](V y) { double c = q.at(y.x, y.y, y.z); if (c < best) { best = c; x = y; } }; if (kind[a] <= kind[b]) tryp(p[b]); if (kind[b] <= kind[a]) tryp(p[a]); if (kind[a] == kind[b] && !kind[a]) { V m = (p[a] + p[b]) * .5f, y; tryp(m); if (q.best(y) && len2(y - m) < 4 * len2(p[a] - p[b])) tryp(y); } return float(max(best, 0.) + 1e-8 * len2(p[a] - p[b])); };
    auto edge = [&](int a, int b) { if (kind[a] == 2 && kind[b] == 2) return; V x; store.push_back({place(a, b, x), a, b, stamp[a] + stamp[b]}); };
    for (size_t i = 0; i < key.size(); i++) if (!i || key[i] != key[i - 1]) edge(int(key[i] >> 32), int(key[i] & 0xffffffff)); vector<uint64_t>().swap(key); std::make_heap(store.begin(), store.end());
    vector<int> na, nb; auto ring = [&](int v, vector<int>& r) { r.clear(); each(v, [&](int i, int k) { r.push_back(t[i][(k + 1) % 3]); r.push_back(t[i][(k + 2) % 3]); }); std::sort(r.begin(), r.end()); r.erase(std::unique(r.begin(), r.end()), r.end()); };
    auto fits = [&](int a, int b, V x) {
        bool ok = true, moved = false;
        for (int s = 0; s < 2 && ok; s++) { int v = s ? b : a, u = s ? a : b; each(v, [&](int i, int k) {
            int B = t[i][(k + 1) % 3], C = t[i][(k + 2) % 3]; if (!ok || B == u || C == u) return; V n0 = nor(t[i]), n = cross(p[C] - x, p[B] - x); float l0 = len(n0), l = len(n), c = dot(n0, n); if (l < 1e-9f || c < .3f * l0 * l) { ok = false; return; }
            if (c > .999998f * l0 * l && std::fabs(dot(n0, x - p[v])) < 6e-5f * l0) return; if (!moved) { moved = true; if (std::fabs(f(x + o)) > limit * .6f) { ok = false; return; } }
            V M = (p[B] + p[C]) * .5f; float far = std::sqrt(max(len2(p[B] - x), len2(p[C] - x))), tall = l / max(far, len(p[B] - p[C])); int steps = 1 + min(6, int(far / .3f));
            for (int j = 0; j < steps && ok; j++) { float q = (j + .6f) / steps; if (std::fabs(f(mix(x, M, q) + o)) > limit || std::fabs(f(mix(x, p[B], q) + o)) > limit || std::fabs(f(mix(x, p[C], q) + o)) > limit) ok = false; }
            if (ok && tall > limit * 1.5f) { V g = Grad(f, (x + p[B] + p[C]) / 3 + o, NUDGE * 2); if (dot(g, n) < .93f * l * len(g)) ok = false; } }); }
        return ok;
    };
    while (!store.empty()) {
        std::pop_heap(store.begin(), store.end()); E e = store.back(); store.pop_back(); int a = e.a, b = e.b; if (head[a] < 0 || head[b] < 0 || e.s != stamp[a] + stamp[b]) continue; if (kind[a] < kind[b]) std::swap(a, b);
        ring(a, na); ring(b, nb); int common = 0, shared = 0; { size_t i = 0, j = 0; while (i < na.size() && j < nb.size()) { if (na[i] == nb[j]) { common++; i++; j++; } else if (na[i] < nb[j]) i++; else j++; } } each(b, [&](int i, int) { shared += t[i][0] == a || t[i][1] == a || t[i][2] == a; }); if (!shared || common != shared) continue;
        V x; place(a, b, x); float drift = 0;
        if (kind[a] == 1 && kind[b] == 1) {  // along a border one point goes; the border may move by no more than `rim`
            if (shared != 1) continue; int gone = len2(x - p[a]) < len2(x - p[b]) ? b : a, kept = gone == a ? b : a, far = -1; nb.clear(); each(gone, [&](int i, int k) { nb.push_back(t[i][(k + 1) % 3]); nb.push_back(t[i][(k + 2) % 3]); }); std::sort(nb.begin(), nb.end());
            for (size_t i = 0; i < nb.size(); i++) if ((!i || nb[i - 1] != nb[i]) && (i + 1 == nb.size() || nb[i + 1] != nb[i]) && nb[i] != kept) far = nb[i]; if (far < 0) continue;
            V d = p[far] - p[kept], q = p[gone] - p[kept]; drift = max(slid[a], slid[b]) + len(q - d * sat(dot(q, d) / max(len2(d), 1e-12f))); if (drift > rim) continue;
        }
        if (!fits(a, b, x)) continue;
        p[a] = x; Q[a].add(Q[b]); slid[a] = max(slid[a], drift); stamp[a]++; int last = -1, c = head[a], first = -1;
        for (; c >= 0; c = next[c]) if (!dead[c / 3]) { Tri& q = t[c / 3]; if (q[0] == b || q[1] == b || q[2] == b) { dead[c / 3] = 1; continue; } if (last < 0) first = c; else next[last] = c; last = c; }
        for (c = head[b]; c >= 0; c = next[c]) if (!dead[c / 3]) { t[c / 3][c % 3] = a; if (last < 0) first = c; else next[last] = c; last = c; }
        if (last >= 0) next[last] = -1; head[a] = first; head[b] = -1; if (first < 0) continue; ring(a, na); for (int v : na) if (head[v] >= 0) { size_t n = store.size(); edge(a, v); if (store.size() > n) std::push_heap(store.begin(), store.end()); }
    }
    Mesh r; for (auto& v : p) v = v + o; r.p = std::move(p); for (int i = 0; i < nt; i++) if (!dead[i]) r.t.push_back(t[i]); r.tidy(); return r;
}

typedef array<float, 2> UV; typedef array<float, 4> Q4;
inline int clamp_int(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
// A round part, cut on a lathe. The outline is followed in one half plane through the axis a-b (the one toward `from`), thinned to
// `limit` and turned in equal steps. Where the field has a flat, points move along `shave` until they lie on it.
// covered(p): a neighbour hides this point. What is hidden all the way is left out.
inline Mesh spin(const Fn& f, V a, V b, V from, V shave, V lo, V hi, float h, float limit, const function<bool(V)>& covered, size_t& raw) {
    V T = unit(b - a), U = unit(from - T * dot(from, T)), W = cross(T, U); float x0 = 1e9f, x1 = -1e9f, R = 0; for (int i = 0; i < 8; i++) { V q = V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z) - a; float x = dot(q, T); x0 = min(x0, x); x1 = max(x1, x); R = max(R, len(q - T * x)); }
    int nx = int((x1 - x0) / h) + 2, nr = int(R / h) + 2; vector<float> g(size_t(nx + 1) * (nr + 1)); auto at = [&](int i, int j) -> float& { return g[size_t(j) * (nx + 1) + i]; }; auto pos = [&](float x, float r) { return a + T * x + U * r; }; auto F = [&](UV q) { return f(pos(q[0], q[1])); };
    for (int j = 0; j <= nr; j++) for (int i = 0; i <= nx; i++) { float d = f(pos(x0 + i * h, j * h)); at(i, j) = d == 0 ? 1e-7f : d; if (std::fabs(d) > 3 * h) { int skip = int(std::fabs(d) / h) - 2; for (int k = 1; k <= skip && i < nx; k++) at(++i, j) = d; } }
    vector<UV> v; vector<array<int, 2>> link; vector<int> id(size_t(nx) * nr, -1); auto cross_ = [&](UV p, UV q) { float d0 = F(p); for (int k = 0; k < 14; k++) { UV m = {(p[0] + q[0]) * .5f, (p[1] + q[1]) * .5f}; if ((F(m) < 0) == (d0 < 0)) p = m; else q = m; } return UV{(p[0] + q[0]) * .5f, (p[1] + q[1]) * .5f}; };
    auto cell = [&](int i, int j) {  // the point of one cell: where the lines through its crossings meet
        int& k = id[size_t(j) * nx + i]; if (k >= 0) return k; UV c[4] = {{x0 + i * h, j * h}, {x0 + (i + 1) * h, j * h}, {x0 + (i + 1) * h, (j + 1) * h}, {x0 + i * h, (j + 1) * h}}, mid = {}, cut[4]; float d[4] = {at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}; int n = 0; for (int e = 0; e < 4; e++) if ((d[e] < 0) != (d[(e + 1) % 4] < 0)) { cut[n] = cross_(c[e], c[(e + 1) % 4]); mid[0] += cut[n][0]; mid[1] += cut[n++][1]; } mid[0] /= n; mid[1] /= n;
        float A = 0, B = 0, C = 0, p = 0, q = 0; for (int e = 0; e < n; e++) { UV u = cut[e]; float nX = F({u[0] + NUDGE, u[1]}) - F({u[0] - NUDGE, u[1]}), nR = F({u[0], u[1] + NUDGE}) - F({u[0], u[1] - NUDGE}), l = max(len(nX, nR), 1e-9f); nX /= l; nR /= l; float k2 = nX * (u[0] - mid[0]) + nR * (u[1] - mid[1]); A += nX * nX; B += nX * nR; C += nR * nR; p += nX * k2; q += nR * k2; }
        float m = (A + C) * .5f, s = std::sqrt((A - C) * (A - C) * .25f + B * B), th = .5f * std::atan2(2 * B, A - C); UV e1 = {std::cos(th), std::sin(th)}, e2 = {-e1[1], e1[0]}, x = mid; for (int e = 0; e < 2; e++) { float w = e ? m - s : m + s; UV y = e ? e2 : e1; if (w > .022f * n) { float k2 = (y[0] * p + y[1] * q) / w; x[0] += y[0] * k2; x[1] += y[1] * k2; } }
        x[0] = clampf(x[0], c[0][0], c[2][0]); x[1] = clampf(x[1], c[0][1], c[2][1]); k = int(v.size()); v.push_back(x); return k; };
    for (int j = 0; j <= nr; j++) for (int i = 0; i <= nx; i++) { bool in = at(i, j) < 0; if (i < nx && in != (at(i + 1, j) < 0)) { if (!j) { UV q = cross_({x0 + i * h, 0}, {x0 + (i + 1) * h, 0}); q[1] = 0; int c = cell(i, 0); v.push_back(q); link.push_back({c, int(v.size()) - 1}); } else if (j < nr) { int c = cell(i, j - 1), d = cell(i, j); link.push_back({c, d}); } } if (j < nr && i && i < nx && in != (at(i, j + 1) < 0)) { int c = cell(i - 1, j), d = cell(i, j); link.push_back({c, d}); } }
    Mesh o; raw = v.size(); if (v.empty()) return o; vector<vector<int>> nb(v.size()); for (auto& l : link) { nb[l[0]].push_back(l[1]); nb[l[1]].push_back(l[0]); }
    auto ring = [&](UV q, int k, int n) { float t = 2 * PI * k / n; return a + T * q[0] + (U * std::cos(t) + W * std::sin(t)) * q[1]; }; vector<uint8_t> gone(v.size()); float big = .01f; for (size_t i = 0; i < v.size(); i++) { gone[i] = 1; for (int k = 0; k < 24 && gone[i]; k++) gone[i] = covered(ring(v[i], k, 24)); if (!gone[i]) big = max(big, v[i][1]); }
    int N = clamp_int(int(std::ceil(PI / std::acos(1 - min(limit / big, .5f)) / 4)) * 4, 12, 72); vector<uint8_t> used(v.size()); vector<vector<int>> chains;
    for (int pass = 0; pass < 2; pass++) for (size_t s = 0; s < v.size(); s++) { if (used[s] || gone[s]) continue; int live = 0; for (int k : nb[s]) live += !gone[k]; if (!pass && live == 2 && nb[s].size() == 2) continue; vector<int> c = {int(s)}; used[s] = 1; while (true) { int next = -1; for (int k : nb[c.back()]) if (!gone[k] && !used[k]) { next = k; break; } if (next < 0) break; used[next] = 1; c.push_back(next); } bool closed = false; if (c.size() > 2) for (int k : nb[c.back()]) closed |= k == int(s); if (closed) c.push_back(int(s)); if (c.size() > 1) chains.push_back(c); }
    for (auto& c : chains) {
        int n = int(c.size()); if (c[0] == c[n - 1]) { int m = n - 1, w = 0; float best = 2; for (int i = 0; i < m; i++) { UV P = v[c[i]], A = v[c[(i + m - 3) % m]], B = v[c[(i + 3) % m]]; float x = P[0] - A[0], y = P[1] - A[1], z = B[0] - P[0], u = B[1] - P[1], d = (x * z + y * u) / max(len(x, y) * len(z, u), 1e-9f); if (d < best) { best = d; w = i; } } c.pop_back(); std::rotate(c.begin(), c.begin() + w, c.end()); c.push_back(c[0]); }  // a closed outline starts at its sharpest corner
        vector<uint8_t> keep(n); keep[0] = keep[n - 1] = 1; vector<array<int, 2>> st; if (c[0] == c[n - 1]) { int far = 1; float d = 0; for (int i = 1; i < n - 1; i++) { float e = len(v[c[i]][0] - v[c[0]][0], v[c[i]][1] - v[c[0]][1]); if (e > d) { d = e; far = i; } } keep[far] = 1; st = {{0, far}, {far, n - 1}}; } else st = {{0, n - 1}};
        while (st.size()) { auto q = st.back(); st.pop_back(); UV A = v[c[q[0]]], B = v[c[q[1]]]; float l = max(len(B[0] - A[0], B[1] - A[1]), 1e-9f), worst = limit * .5f; int w = -1; for (int i = q[0] + 1; i < q[1]; i++) { UV P = v[c[i]]; float d = std::fabs((P[0] - A[0]) * (B[1] - A[1]) - (P[1] - A[1]) * (B[0] - A[0])) / l; if (d > worst) { worst = d; w = i; } } if (w >= 0) { keep[w] = 1; st.push_back({q[0], w}); st.push_back({w, q[1]}); } }
        vector<int> k; for (int i = 0; i < n; i++) if (keep[i]) k.push_back(i); vector<vector<uint8_t>> hid(n, vector<uint8_t>(N)); for (int i = 0; i < n; i++) for (int j = 0; j < N; j++) hid[i][j] = covered(ring(v[c[i]], j, N)); vector<int> first(k.size());
        for (size_t i = 0; i < k.size(); i++) { UV q = v[c[k[i]]]; if (i && i + 1 == k.size() && c[0] == c[n - 1]) { first[i] = first[0]; continue; } first[i] = int(o.p.size()); int m = q[1] < 1e-4f ? 1 : N; for (int j = 0; j < m; j++) { V p = ring(q, j, N); if (len2(shave) > .5f) for (int z = 0; z < 60; z++) { float d = f(p); if (d < 4e-4f) break; p -= shave * d; } o.p.push_back(p); } }
        for (size_t i = 0; i + 1 < k.size(); i++) { UV A = v[c[k[i]]], B = v[c[k[i + 1]]], M = {(A[0] + B[0]) * .5f, (A[1] + B[1]) * .5f}; float gx = F({M[0] + NUDGE, M[1]}) - F({M[0] - NUDGE, M[1]}), gr = F({M[0], M[1] + NUDGE}) - F({M[0], M[1] - NUDGE}); bool turn_ = gx * (B[1] - A[1]) - gr * (B[0] - A[0]) < 0, pa = A[1] < 1e-4f, pb = B[1] < 1e-4f; if (pa && pb) continue;
            for (int j = 0; j < N; j++) { int j2 = (j + 1) % N; bool dark = true; for (int z = k[i]; z <= k[i + 1] && dark; z++) dark = hid[z][j] && hid[z][j2]; if (dark) continue; int p = first[i] + (pa ? 0 : j), q = first[i] + (pa ? 0 : j2), r = first[i + 1] + (pb ? 0 : j), s = first[i + 1] + (pb ? 0 : j2); auto tri = [&](int x, int y, int z) { if (turn_) std::swap(y, z); o.t.push_back({x, y, z}); }; if (!pa) tri(p, q, pb ? r : s); if (!pb) tri(p, s, r); } }
    }
    o.tidy(); return o;
}

// A game mesh whose corners carry their own normal and texture place.
struct Hull {
    vector<V> p; vector<Tri> t; vector<V> n; vector<Tri> tn; vector<UV> uv; vector<Tri> tu; vector<int> piece, chart; vector<array<Q4, 3>> tan;
    size_t faces() const { return t.size(); }
    void add(const Hull& o) {
        int a = int(p.size()), b = int(n.size()), c = int(uv.size()), d = 0; for (int k : chart) d = max(d, k + 1); auto up = [](Tri q, int s) { return Tri{q[0] + s, q[1] + s, q[2] + s}; };
        p.insert(p.end(), o.p.begin(), o.p.end()); n.insert(n.end(), o.n.begin(), o.n.end()); uv.insert(uv.end(), o.uv.begin(), o.uv.end()); for (auto& q : o.t) t.push_back(up(q, a)); for (auto& q : o.tn) tn.push_back(up(q, b)); for (auto& q : o.tu) tu.push_back(up(q, c)); piece.insert(piece.end(), o.piece.begin(), o.piece.end()); for (int k : o.chart) chart.push_back(k + d); tan.insert(tan.end(), o.tan.begin(), o.tan.end());
    }
};
inline uint64_t pair(int a, int b) { return a < b ? uint64_t(a) << 32 | uint32_t(b) : uint64_t(b) << 32 | uint32_t(a); }
struct Edges {  // the two faces at every edge, -1 for none, -2 for more than two
    std::unordered_map<uint64_t, array<int, 2>> m;
    Edges(const vector<Tri>& t) { m.reserve(t.size() * 2); for (int i = 0; i < int(t.size()); i++) for (int k = 0; k < 3; k++) { auto it = m.find(pair(t[i][k], t[i][(k + 1) % 3])); if (it == m.end()) m[pair(t[i][k], t[i][(k + 1) % 3])] = {i, -1}; else it->second[1] = it->second[1] == -1 ? i : -2; } }
    int across(const Tri& q, int k, int me) const { auto& e = m.find(pair(q[k], q[(k + 1) % 3]))->second; return e[1] < 0 ? -1 : e[0] == me ? e[1] : e[0]; }
};
// Needles, whose middle point lies on their longest side, are folded into the face across that side.
inline void unneedle(Mesh& m) {
    for (int pass = 0; pass < 5; pass++) {
        Edges e(m.t); int nt = int(m.t.size()), done = 0; vector<uint8_t> hold(nt);
        for (int i = 0; i < nt; i++) {
            Tri q = m.t[i]; int k = 0; float l = 0; for (int j = 0; j < 3; j++) { float d = len2(m.p[q[j]] - m.p[q[(j + 1) % 3]]); if (d > l) { l = d; k = j; } } if (hold[i] || len(out(m, q)) > 6e-4f * std::sqrt(l)) continue;
            int o = e.across(q, k, i), a = q[k], b = q[(k + 1) % 3], c = q[(k + 2) % 3], d = -1; if (o < 0 || hold[o]) continue; for (int j : m.t[o]) if (j != a && j != b) d = j; if (d < 0 || d == c || e.m.count(pair(c, d))) continue; V n = out(m, m.t[o]); Tri x = {a, d, c}, y = {d, b, c}; if (dot(out(m, x), n) < 0 || dot(out(m, y), n) < 0) continue;
            for (int f : {i, o}) for (int j = 0; j < 3; j++) { int g = e.across(m.t[f], j, f); if (g >= 0) hold[g] = 1; } hold[i] = hold[o] = 1; m.t[i] = x; m.t[o] = y; done++;
        }
        if (!done) break;
    }
    size_t w = 0; for (auto& q : m.t) if (len(out(m, q)) > 1e-8f) m.t[w++] = q; m.t.resize(w); m.tidy();
}
struct Sets { vector<int> up; Sets(size_t n) : up(n) { for (size_t i = 0; i < n; i++) up[i] = int(i); } int root(int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; } void join(int a, int b) { up[root(a)] = root(b); } };

// Normals where the large face wins, so bevels carry the whole highlight. Edges sharper than `hard` degrees get a split.
inline void shade(Hull& m, const Edges& e, float hard = 54) {
    size_t nt = m.t.size(); vector<V> fn(nt); vector<float> area(nt); Sets flat(nt); float cs = std::cos(hard * PI / 180); vector<vector<int>> at(m.p.size());
    for (size_t i = 0; i < nt; i++) { V n = cross(m.p[m.t[i][2]] - m.p[m.t[i][0]], m.p[m.t[i][1]] - m.p[m.t[i][0]]); area[i] = len(n); fn[i] = unit(n); for (int k : m.t[i]) at[k].push_back(int(i)); }
    for (size_t i = 0; i < nt; i++) for (int k = 0; k < 3; k++) { int o = e.across(m.t[i], k, int(i)); if (o >= 0 && dot(fn[i], fn[o]) > .9986f) flat.join(int(i), o); }
    vector<float> big(nt); for (size_t i = 0; i < nt; i++) big[flat.root(int(i))] += area[i]; m.tn.assign(nt, Tri{-1, -1, -1}); m.n.clear();
    for (size_t v = 0; v < m.p.size(); v++) {
        auto& L = at[v]; int n = int(L.size()); vector<int> g(n); for (int i = 0; i < n; i++) g[i] = i; auto root = [&](int a) { while (g[a] != a) a = g[a]; return a; };
        for (int i = 0; i < n; i++) for (int k = 0; k < 3; k++) { auto& q = m.t[L[i]]; if (q[k] != int(v) && q[(k + 1) % 3] != int(v)) continue; int o = e.across(q, k, L[i]); if (o < 0 || dot(fn[L[i]], fn[o]) < cs) continue; for (int j = 0; j < n; j++) if (L[j] == o) g[root(i)] = root(j); }
        for (int r = 0; r < n; r++) { if (root(r) != r) continue; V s; std::map<int, bool> seen; for (int i = 0; i < n; i++) if (root(i) == r) { int b = flat.root(L[i]); if (seen.count(b)) continue; seen[b] = true; s += fn[L[i]] * (big[b] * big[b]); } int id = int(m.n.size()); m.n.push_back(unit(s)); for (int i = 0; i < n; i++) if (root(i) == r) for (int k = 0; k < 3; k++) if (m.t[L[i]][k] == int(v)) m.tn[L[i]][k] = id; }
    }
}
