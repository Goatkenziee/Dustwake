// Forge, part 2: the unwrap. Tubes are rolled flat, everything else is cut by xatlas (MIT, see xatlas.h), one packer lays it all
// out with even gaps. Tangents come from MikkTSpace, the same way Unreal computes them. Lower levels keep the layout.

struct Sheet { vector<int> f; float lo[2], hi[2], px = 1; };  // one chart: its faces, extent in cm, wanted density

inline void split_smooth(const Hull& m, const Edges& e, Sets& s, const function<bool(int, int)>& same) {  // joins faces across soft edges
    for (int i = 0; i < int(m.t.size()); i++) for (int k = 0; k < 3; k++) {
        int o = e.across(m.t[i], k, i); if (o < i) continue; int a = m.t[i][k], b = m.t[i][(k + 1) % 3], hit = 0; for (int j = 0; j < 3; j++) hit += (m.t[o][j] == a && m.tn[o][j] == m.tn[i][k]) + (m.t[o][j] == b && m.tn[o][j] == m.tn[i][(k + 1) % 3]);
        if (hit == 2 && same(i, o)) s.join(i, o);
    }
}
inline int hush(const char*, ...) { return 0; }  // xatlas talks a lot
// Cuts the given faces with xatlas and adds their charts to the hull.
inline void cut_open(Hull& m, const vector<int>& some) {
    if (some.empty()) return; std::map<array<int, 2>, int> id; vector<V> P, N; vector<uint32_t> I; V o = m.p[m.t[some[0]][0]]; for (int i : some) for (int k = 0; k < 3; k++) { auto it = id.emplace(array<int, 2>{m.t[i][k], m.tn[i][k]}, int(P.size())); if (it.second) { P.push_back(m.p[m.t[i][k]] - o); N.push_back(m.n[m.tn[i][k]]); } I.push_back(it.first->second); }
    auto* a = xatlas::Create(); xatlas::SetPrint(hush, false); xatlas::MeshDecl d; d.vertexPositionData = P.data(); d.vertexNormalData = N.data(); d.vertexPositionStride = d.vertexNormalStride = sizeof(V); d.vertexCount = uint32_t(P.size()); d.indexData = I.data(); d.indexCount = uint32_t(I.size()); d.indexFormat = xatlas::IndexFormat::UInt32;
    xatlas::AddMesh(a, d); xatlas::ChartOptions c; c.normalSeamWeight = 4; c.maxIterations = 4; c.maxCost = 8; c.normalDeviationWeight = 1.2f; c.straightnessWeight = 3; xatlas::ComputeCharts(a, c); xatlas::PackOptions q; q.texelsPerUnit = 64; q.rotateChartsToAxis = false; q.rotateCharts = false; q.bilinear = false; xatlas::PackCharts(a, q);
    auto& M = a->meshes[0]; int base = int(m.uv.size()), first = 0; for (int c : m.chart) first = max(first, c + 1); for (uint32_t i = 0; i < M.vertexCount; i++) m.uv.push_back({M.vertexArray[i].uv[0] / 64, M.vertexArray[i].uv[1] / 64}); for (size_t i = 0; i < some.size(); i++) { for (int k = 0; k < 3; k++) m.tu[some[i]][k] = base + M.indexArray[i * 3 + k]; m.chart[some[i]] = first + max(M.vertexArray[M.indexArray[i * 3]].chartIndex, 0); }
    xatlas::Destroy(a);
}
inline void cut_open(Hull& m) { vector<int> all(m.t.size()); for (size_t i = 0; i < all.size(); i++) all[i] = int(i); m.uv.clear(); m.tu.assign(m.t.size(), Tri{}); m.chart.assign(m.t.size(), -1); cut_open(m, all); }
// Rolls a tube flat along its middle line c. Faces looking sideways become strips, faces looking along it become discs. The seam lies
// toward `cut`. Whatever would fold or stretch goes to xatlas instead.
inline void roll(Hull& m, const Edges& e, const vector<V>& c, V cut, float longest) {
    int n = int(c.size()), nt = int(m.t.size()); vector<V> T(n), U_(n); vector<float> L(n); for (int i = 0; i < n; i++) { T[i] = unit(c[min(i + 1, n - 1)] - c[max(i - 1, 0)]); if (i) L[i] = L[i - 1] + len(c[i] - c[i - 1]); }
    V u = -cut; for (int i = 0; i < n; i++) { u = u - T[i] * dot(u, T[i]); if (len2(u) < 1e-6f) u = cross(T[i], std::fabs(T[i].z) < .9f ? V(0, 0, 1) : V(1, 0, 0)); u = unit(u); U_[i] = u; }
    auto local = [&](V p, V& dir) { float best = 1e18f; V o; for (int i = 0; i + 1 < n; i++) { V d = c[i + 1] - c[i], q = p - c[i]; float h = dot(q, d) / max(len2(d), 1e-12f); h = clampf(h, i ? 0.f : -1e6f, i + 2 < n ? 1.f : 1e6f); V r = q - d * h; float g = len2(r); if (g >= best) continue; best = g; dir = unit(mix(T[i], T[i + 1], sat(h))); V x = unit(mix(U_[i], U_[i + 1], sat(h))); o = V(std::atan2(dot(r, cross(dir, x)), dot(r, x)), std::sqrt(g), L[i] + h * (L[i + 1] - L[i])); } return o; };
    vector<V> at(m.p.size()), dir(m.p.size()); for (size_t i = 0; i < m.p.size(); i++) at[i] = local(m.p[i], dir[i]);
    vector<V> mid(nt), fd(nt), fn(nt); vector<int> kind(nt); vector<float> area(nt); for (int i = 0; i < nt; i++) { auto& q = m.t[i]; V N = cross(m.p[q[2]] - m.p[q[0]], m.p[q[1]] - m.p[q[0]]); area[i] = len(N); fn[i] = unit(N); mid[i] = local((m.p[q[0]] + m.p[q[1]] + m.p[q[2]]) / 3, fd[i]); kind[i] = std::fabs(dot(fn[i], fd[i])) > .75f ? -1 : int(std::floor(mid[i].z / longest)); }
    for (int pass = 0; pass < 6; pass++) {  // crumbs join the neighbour they touch most
        Sets s(nt); split_smooth(m, e, s, [&](int a, int b) { return kind[a] == kind[b]; }); std::unordered_map<int, float> A; for (int i = 0; i < nt; i++) A[s.root(i)] += area[i]; std::unordered_map<int, std::map<int, array<float, 2>>> touch;
        for (int i = 0; i < nt; i++) { int r = s.root(i); if (A[r] > .10f) continue; for (int k = 0; k < 3; k++) { int o = e.across(m.t[i], k, i); if (o < 0) continue; int q = s.root(o); if (q == r || A[q] < A[r]) continue; bool soft = dot(fn[i], fn[o]) > .55f; auto& z = touch[r][q]; z[0] += len(m.p[m.t[i][k]] - m.p[m.t[i][(k + 1) % 3]]) * (soft ? 1.f : .01f); z[1] = float(kind[o]); } }
        if (touch.empty()) break; std::unordered_map<int, int> to; for (auto& t : touch) { float b = 0; for (auto& q : t.second) if (q.second[0] > b) { b = q.second[0]; to[t.first] = int(q.second[1]); } } int moved = 0; for (int i = 0; i < nt; i++) { auto it = to.find(s.root(i)); if (it != to.end() && kind[i] != it->second) { kind[i] = it->second; moved++; } } if (!moved) break;
    }
    Sets s(nt); split_smooth(m, e, s, [&](int a, int b) { return kind[a] == kind[b]; }); struct Strip { double ra = 0, a = 0; V face; vector<int> f; float lo = 1e9f, hi = -1e9f; vector<float> len_; int id = 0; }; std::map<int, Strip> S; for (int i = 0; i < nt; i++) { auto& q = S[s.root(i)]; q.ra += mid[i].y * area[i]; q.a += area[i]; q.face += fd[i]; q.f.push_back(i); for (int v : m.t[i]) { q.lo = min(q.lo, at[v].z); q.hi = max(q.hi, at[v].z); } }
    m.uv.clear(); m.tu.assign(nt, Tri{}); m.chart.assign(nt, -1); vector<int> rest; int charts = 0;
    for (auto& kv : S) {
        Strip& q = kv.second; bool disc = kind[q.f[0]] == -1; float R = float(q.ra / max(q.a, 1e-12)); V ax = unit(q.face), X = unit(cross(ax, std::fabs(ax.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))), Y = cross(ax, X); const float step = .02f; vector<float> run;
        if (!disc) { int k = int((q.hi - q.lo) / step) + 2; vector<float> r(k), w(k); for (int i : q.f) for (int v : m.t[i]) { int b = int((at[v].z - q.lo) / step); r[b] += at[v].y; w[b]++; } int last = -1; for (int b = 0; b < k; b++) if (w[b] > 0) { r[b] /= w[b]; for (int j = last + 1; j < b; j++) r[j] = last < 0 ? r[b] : mix(r[last], r[b], float(j - last) / (b - last)); last = b; } for (int j = last + 1; j < k; j++) r[j] = last < 0 ? R : r[last]; run.assign(k + 1, 0); for (int b = 1; b <= k; b++) run[b] = run[b - 1] + (b < k ? min(len(step, r[b] - r[b - 1]), 4 * step) : step); }
        auto far = [&](float z) { float x = clampf((z - q.lo) / step, 0, float(run.size()) - 1.001f); int b = int(x); return mix(run[b], run[b + 1], x - b); };
        std::map<array<int, 3>, int> seen; size_t u0 = m.uv.size(); vector<Tri> tu(q.f.size()); double plus = 0, minus = 0, wild = 0;
        for (size_t j = 0; j < q.f.size(); j++) { int i = q.f[j]; for (int k = 0; k < 3; k++) { int v = m.t[i][k], turns = 0; UV w; if (disc) w = {dot(m.p[v], X), dot(m.p[v], Y)}; else { float a = at[v].x; while (a - mid[i].x > PI) { a -= 2 * PI; turns--; } while (a - mid[i].x < -PI) { a += 2 * PI; turns++; } w = {a * R, far(at[v].z)}; } auto it = seen.emplace(array<int, 3>{v, m.tn[i][k], turns}, int(m.uv.size())); if (it.second) m.uv.push_back(w); tu[j][k] = it.first->second; }
            UV A = m.uv[tu[j][0]], B = m.uv[tu[j][1]], C = m.uv[tu[j][2]]; double g = double(B[0] - A[0]) * (C[1] - A[1]) - double(B[1] - A[1]) * (C[0] - A[0]); (g > 0 ? plus : minus) += area[i]; if (std::fabs(g) < .25 * area[i] || std::fabs(g) > 4 * area[i]) wild += area[i]; }
        if (min(plus, minus) > .004 * q.a || wild > .06 * q.a) { m.uv.resize(u0); rest.insert(rest.end(), q.f.begin(), q.f.end()); continue; }
        for (size_t j = 0; j < q.f.size(); j++) { m.tu[q.f[j]] = tu[j]; m.chart[q.f[j]] = charts; } charts++;
    }
    cut_open(m, rest);
}

// Lays charts back against their neighbours wherever the common edge fits and nothing overlaps: a bevel stays on its face, the walls of
// a slot become one strip. Fewer seams, fewer points, fuller map. Every chart must own its points and face up.
inline void stitch(Hull& m, float largest = 5) {
    const float cell = .02f, snug = .006f; int nc = 0; for (int c : m.chart) nc = max(nc, c + 1); struct Seam { int f, k, g, j; float l; }; struct Grid { int x = 0, y = 0, w = 0, h = 0; vector<uint8_t> b; bool at(int X, int Y) const { X -= x; Y -= y; return X >= 0 && Y >= 0 && X < w && Y < h && b[size_t(Y) * w + X]; } };
    vector<vector<int>> faces(nc); vector<vector<Seam>> seams(nc); vector<float> area(nc); vector<int> stamp(nc); vector<Grid> grid(nc); struct Move { float c = 1, s = 0, x = 0, y = 0; UV operator()(UV p) const { return {p[0] * c - p[1] * s + x, p[0] * s + p[1] * c + y}; } };
    { Edges e(m.t); for (int i = 0; i < int(m.t.size()); i++) { int c = m.chart[i]; faces[c].push_back(i); UV A = m.uv[m.tu[i][0]], B = m.uv[m.tu[i][1]], C = m.uv[m.tu[i][2]]; area[c] += .5f * std::fabs((B[0] - A[0]) * (C[1] - A[1]) - (B[1] - A[1]) * (C[0] - A[0])); for (int k = 0; k < 3; k++) { int o = e.across(m.t[i], k, i); if (o < 0 || m.chart[o] == c) continue; for (int j = 0; j < 3; j++) if (m.t[o][j] == m.t[i][(k + 1) % 3] && m.t[o][(j + 1) % 3] == m.t[i][k]) seams[c].push_back({i, k, o, j, len(m.p[m.t[i][k]] - m.p[m.t[i][(k + 1) % 3]])}); } } }
    auto cells = [&](int f, const Move& v, auto&& go) { UV q[3]; for (int k = 0; k < 3; k++) { q[k] = v(m.uv[m.tu[f][k]]); q[k] = {q[k][0] / cell - .5f, q[k][1] / cell - .5f}; } float A[3], B[3], C[3]; for (int k = 0; k < 3; k++) { UV a = q[k], b = q[(k + 1) % 3]; A[k] = a[1] - b[1]; B[k] = b[0] - a[0]; C[k] = -(A[k] * a[0] + B[k] * a[1]) - 1e-4f; } int x0 = int(std::ceil(min(q[0][0], min(q[1][0], q[2][0])))), x1 = int(std::floor(max(q[0][0], max(q[1][0], q[2][0])))), y0 = int(std::ceil(min(q[0][1], min(q[1][1], q[2][1])))), y1 = int(std::floor(max(q[0][1], max(q[1][1], q[2][1])))); for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (A[0] * x + B[0] * y + C[0] > 0 && A[1] * x + B[1] * y + C[1] > 0 && A[2] * x + B[2] * y + C[2] > 0) go(x, y); };
    auto fill = [&](int c, const vector<int>& fs) {  // draws faces into the grid of chart c, which grows as needed
        Grid& g = grid[c]; int x0 = 1 << 28, y0 = 1 << 28, x1 = -x0, y1 = -y0; for (int f : fs) for (int q : m.tu[f]) { int X = int(std::floor(m.uv[q][0] / cell)), Y = int(std::floor(m.uv[q][1] / cell)); x0 = min(x0, X); y0 = min(y0, Y); x1 = max(x1, X + 1); y1 = max(y1, Y + 1); }
        if (!g.w || x0 < g.x || y0 < g.y || x1 >= g.x + g.w || y1 >= g.y + g.h) { Grid n; if (g.w) { x0 = min(x0, g.x); y0 = min(y0, g.y); x1 = max(x1, g.x + g.w); y1 = max(y1, g.y + g.h); } n.x = x0 - 16; n.y = y0 - 16; n.w = x1 - x0 + 33; n.h = y1 - y0 + 33; n.b.assign(size_t(n.w) * n.h, 0); for (int y = 0; y < g.h; y++) memcpy(&n.b[size_t(y + g.y - n.y) * n.w + g.x - n.x], &g.b[size_t(y) * g.w], g.w); g = std::move(n); }
        for (int f : fs) cells(f, Move(), [&](int x, int y) { g.b[size_t(y - g.y) * g.w + x - g.x] = 1; }); };
    struct Next { float a; int c, s; bool operator<(const Next& o) const { return a > o.a; } }; std::priority_queue<Next> heap; for (int c = 0; c < nc; c++) if (faces[c].size()) heap.push({area[c], c, 0});
    while (!heap.empty()) {
        Next n = heap.top(); heap.pop(); int s = n.c; if (n.s != stamp[s] || faces[s].empty()) continue; if (n.a > largest) break; std::map<int, vector<Seam>> by; std::map<int, float> sum; for (auto& q : seams[s]) { int t = m.chart[q.g]; if (t == s) continue; by[t].push_back(q); sum[t] += q.l; }
        vector<std::pair<float, int>> order; for (auto& q : sum) order.push_back({-q.second, q.first}); std::sort(order.begin(), order.end()); bool done = false;
        for (size_t o = 0; o < order.size() && o < 6 && !done; o++) {
            int t = order[o].second; auto& L = by[t]; std::sort(L.begin(), L.end(), [](const Seam& a, const Seam& b) { return a.l > b.l; }); Move best; float most = 0;
            for (size_t b = 0; b < L.size() && b < 5; b++) {
                auto& q = L[b]; UV a0 = m.uv[m.tu[q.f][q.k]], a1 = m.uv[m.tu[q.f][(q.k + 1) % 3]], b0 = m.uv[m.tu[q.g][(q.j + 1) % 3]], b1 = m.uv[m.tu[q.g][q.j]]; float ax = a1[0] - a0[0], ay = a1[1] - a0[1], bx = b1[0] - b0[0], by_ = b1[1] - b0[1], la = len(ax, ay), lb = len(bx, by_); if (la < 1e-4f || lb < 1e-4f || std::fabs(la - lb) > .03f * la + .003f) continue;
                Move v; v.c = (ax * bx + ay * by_) / (la * lb); v.s = (ax * by_ - ay * bx) / (la * lb); v.x = (b0[0] + b1[0]) * .5f - ((a0[0] + a1[0]) * v.c - (a0[1] + a1[1]) * v.s) * .5f; v.y = (b0[1] + b1[1]) * .5f - ((a0[0] + a1[0]) * v.s + (a0[1] + a1[1]) * v.c) * .5f;
                float fit = 0; for (auto& w : L) { UV c0 = v(m.uv[m.tu[w.f][w.k]]), c1 = v(m.uv[m.tu[w.f][(w.k + 1) % 3]]), d0 = m.uv[m.tu[w.g][(w.j + 1) % 3]], d1 = m.uv[m.tu[w.g][w.j]]; if (len(c0[0] - d0[0], c0[1] - d0[1]) < snug && len(c1[0] - d1[0], c1[1] - d1[1]) < snug) fit += w.l; } if (fit > most) { most = fit; best = v; }
            }
            if (most * most < .05f * area[s]) continue; if (!grid[t].w) fill(t, faces[t]); int over = 0, all = 0; for (int f : faces[s]) cells(f, best, [&](int x, int y) { all++; over += grid[t].at(x, y); }); if (over > all / 100) continue;
            std::map<int, int> weld; for (auto& w : L) for (int e = 0; e < 2; e++) { int a = m.tu[w.f][(w.k + e) % 3], b = m.tu[w.g][(w.j + 1 - e) % 3]; UV c = best(m.uv[a]), d = m.uv[b]; if (len(c[0] - d[0], c[1] - d[1]) < snug) weld.emplace(a, b); }
            std::map<int, bool> moved; for (int f : faces[s]) for (int& q : m.tu[f]) { auto it = weld.find(q); if (it != weld.end()) { q = it->second; continue; } if (!moved[q]) { moved[q] = true; m.uv[q] = best(m.uv[q]); } } for (int f : faces[s]) m.chart[f] = t; fill(t, faces[s]);
            faces[t].insert(faces[t].end(), faces[s].begin(), faces[s].end()); seams[t].insert(seams[t].end(), seams[s].begin(), seams[s].end()); area[t] += area[s]; faces[s].clear(); seams[s].clear(); grid[s] = Grid(); heap.push({area[t], t, ++stamp[t]}); done = true;
        }
    }
    std::map<int, int> id; for (int& c : m.chart) c = id.emplace(c, int(id.size())).first->second; vector<int> to(m.uv.size(), -1); vector<UV> uv; for (auto& q : m.tu) for (int& k : q) { if (to[k] < 0) { to[k] = int(uv.size()); uv.push_back(m.uv[k]); } k = to[k]; } m.uv.swap(uv);
}

// ---- packing. One bit per cell of 4 x 4 texels (at 4096); charts keep two free cells between them.
struct Bits {
    int w = 0, h = 0, n = 0; vector<uint64_t> b; void size(int W, int H) { w = W; h = H; n = (W + 63) / 64 + 1; b.assign(size_t(n) * H, 0); }
    void set(int x, int y) { b[size_t(y) * n + (x >> 6)] |= 1ull << (x & 63); } bool get(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h && (b[size_t(y) * n + (x >> 6)] >> (x & 63) & 1); }
    Bits grown(int r) const { Bits o; o.size(w + 2 * r, h + 2 * r); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (get(x, y)) for (int j = 0; j <= 2 * r; j++) for (int i = 0; i <= 2 * r; i++) if ((i - r) * (i - r) + (j - r) * (j - r) <= r * r + 1) o.set(x + i, y + j); return o; }
};
struct Laid { float x = 0, y = 0; int turn = 0; };
struct Packer {
    int N; const Hull& m; const vector<Sheet>& s; vector<array<float, 2>> axis; vector<Laid> at;
    Packer(int N, const Hull& m, const vector<Sheet>& s) : N(N), m(m), s(s) {
        axis.resize(s.size());
#pragma omp parallel for schedule(dynamic, 8)
        for (int i = 0; i < int(s.size()); i++) { float best = 1e18f; for (int k = 0; k < 45; k++) { float a = k * PI / 90, c = std::cos(a), n = std::sin(a), x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int f : s[i].f) for (int q : m.tu[f]) { float x = m.uv[q][0] * c - m.uv[q][1] * n, y = m.uv[q][0] * n + m.uv[q][1] * c; x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); } float g = (x1 - x0) * (y1 - y0) + 1e-3f * (x1 - x0 + y1 - y0); if (g < best * .999f) { best = g; axis[i] = {c, n}; } } }
    }
    UV put(int i, UV q, float px, int turn) const { float x = (q[0] * axis[i][0] - q[1] * axis[i][1]) * px, y = (q[0] * axis[i][1] + q[1] * axis[i][0]) * px; for (int k = 0; k < turn; k++) { float t = x; x = -y; y = t; } return {x, y}; }
    Bits draw(int i, float px, int turn, float* lo) const {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int f : s[i].f) for (int q : m.tu[f]) { UV w = put(i, m.uv[q], px, turn); x0 = min(x0, w[0]); x1 = max(x1, w[0]); y0 = min(y0, w[1]); y1 = max(y1, w[1]); } lo[0] = x0 - .05f; lo[1] = y0 - .05f; Bits o; o.size(int(x1 - lo[0]) + 1, int(y1 - lo[1]) + 1);
        for (int f : s[i].f) {
            UV c[3]; for (int k = 0; k < 3; k++) { c[k] = put(i, m.uv[m.tu[f][k]], px, turn); c[k][0] -= lo[0]; c[k][1] -= lo[1]; } float ar = (c[1][0] - c[0][0]) * (c[2][1] - c[0][1]) - (c[1][1] - c[0][1]) * (c[2][0] - c[0][0]); if (ar < 0) std::swap(c[1], c[2]);
            int X0 = max(int(min(c[0][0], min(c[1][0], c[2][0]))), 0), X1 = min(int(max(c[0][0], max(c[1][0], c[2][0]))), o.w - 1), Y0 = max(int(min(c[0][1], min(c[1][1], c[2][1]))), 0), Y1 = min(int(max(c[0][1], max(c[1][1], c[2][1]))), o.h - 1);
            float A[3], B[3], C[3]; for (int k = 0; k < 3; k++) { auto &p = c[k], &q = c[(k + 1) % 3]; A[k] = p[1] - q[1]; B[k] = q[0] - p[0]; C[k] = -(A[k] * p[0] + B[k] * p[1]) + max(A[k], 0.f) + max(B[k], 0.f) + 1e-4f; }
            for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) if (A[0] * x + B[0] * y + C[0] >= 0 && A[1] * x + B[1] * y + C[1] >= 0 && A[2] * x + B[2] * y + C[2] >= 0) o.set(x, y);
        }
        return o;
    }
    bool pack(float px) {  // cells per cm at density 1
        struct Ready { Bits b[4], g[4]; float lo[4][2]; float size; }; vector<Ready> r(s.size()); Bits page; page.size(N, N); at.assign(s.size(), Laid()); vector<int> order(s.size()), room(N, N), from(64 * 64, 0);
#pragma omp parallel for schedule(dynamic, 8)
        for (int i = 0; i < int(s.size()); i++) { order[i] = i; for (int k = 0; k < 4; k++) { r[i].b[k] = draw(i, px * s[i].px, k, r[i].lo[k]); r[i].g[k] = r[i].b[k].grown(2); } r[i].size = max(r[i].b[0].w, r[i].b[0].h) + .2f * min(r[i].b[0].w, r[i].b[0].h); }
        std::sort(order.begin(), order.end(), [&](int a, int b) { return r[a].size > r[b].size; });
        for (int i : order) {
            int bx = -1, by = 0, bt = 0, top = N + 1;
            for (int k = 0; k < 4; k++) {
                const Bits& g = r[i].g[k]; if (g.w > N || g.h > N) continue; vector<int> rows; for (int y = 0; y < g.h; y++) rows.push_back(y); vector<int> fill(g.h); for (int y = 0; y < g.h; y++) { int c = 0; for (int w = 0; w < g.n; w++) c += int(_mm_popcnt_u64(g.b[size_t(y) * g.n + w])); fill[y] = c; } std::sort(rows.begin(), rows.end(), [&](int a, int b) { return fill[a] > fill[b]; });
                int* mem = g.w < 64 && g.h < 64 ? &from[g.h * 64 + g.w] : nullptr, y = mem ? *mem : 0;  // rows that had no room for the last chart of this size have none now
                for (; y + g.h <= N && y + g.h < top; y++) {
                    if (room[y + rows[0]] < fill[rows[0]] - 4) continue; int x = 0; bool ok = false;
                    while (x + g.w <= N) {
                        int skip = 0; for (int q : rows) {
                            const uint64_t *G = &g.b[size_t(q) * g.n], *A = &page.b[size_t(y + q) * page.n]; int w0 = x >> 6, sh = x & 63; uint64_t carry = 0;
                            for (int w = 0; w < g.n && w0 + w < page.n; w++) { uint64_t v = G[w] << sh | carry; carry = sh ? G[w] >> (64 - sh) : 0; uint64_t c = v & A[w0 + w]; if (c) { unsigned long z; _BitScanForward64(&z, c); int from = (w0 + w) * 64 + int(z), to = from; while (to < N && page.get(to, y + q)) to++; skip = to - from; break; } } if (skip) break;
                        }
                        if (!skip) { ok = true; break; } x += skip;
                    }
                    if (ok) { top = y + g.h; bx = x; by = y; bt = k; break; }
                }
                if (mem) *mem = y;
            }
            if (bx < 0) return false; at[i] = {bx + 2 - r[i].lo[bt][0], by + 2 - r[i].lo[bt][1], bt}; const Bits& b = r[i].b[bt]; for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) if (b.get(x, y)) { page.set(bx + 2 + x, by + 2 + y); room[by + 2 + y]--; }
        }
        return true;
    }
};
// Lays out all charts of m (its uv are in cm) in the unit square. want(face) is the wanted density. Returns texels per cm at density 1 for a 4096 map.
inline float lay_out(Hull& m, const function<float(int)>& want) {
    int nc = 0; for (int c : m.chart) nc = max(nc, c + 1); vector<Sheet> s(nc); vector<double> a(nc), w(nc); double sum = 0;
    for (size_t i = 0; i < m.t.size(); i++) { int c = m.chart[i]; s[c].f.push_back(int(i)); UV *p = &m.uv[m.tu[i][0]], *q = &m.uv[m.tu[i][1]], *r = &m.uv[m.tu[i][2]]; double g = std::fabs(((*q)[0] - (*p)[0]) * ((*r)[1] - (*p)[1]) - ((*q)[1] - (*p)[1]) * ((*r)[0] - (*p)[0])) * .5 + 1e-9; a[c] += g; w[c] += g * want(int(i)); }
    vector<int> id(nc, -1); vector<Sheet> k; for (int c = 0; c < nc; c++) if (s[c].f.size()) { s[c].px = float(w[c] / a[c]); sum += a[c] * s[c].px * s[c].px; id[c] = int(k.size()); k.push_back(s[c]); } for (int& c : m.chart) c = id[c];
    { std::unordered_map<uint64_t, int> open; for (auto& q : m.tu) for (int e = 0; e < 3; e++) open[pair(q[e], q[(e + 1) % 3])]++; vector<double> re(nc), im(nc); vector<uint8_t> done(m.uv.size());  // long straight borders run along the texel rows
      for (size_t i = 0; i < m.t.size(); i++) for (int e = 0; e < 3; e++) { int x = m.tu[i][e], y = m.tu[i][(e + 1) % 3]; if (open[pair(x, y)] != 1) continue; double dx = m.uv[y][0] - m.uv[x][0], dy = m.uv[y][1] - m.uv[x][1], l = dx * dx + dy * dy, a4 = 4 * std::atan2(dy, dx); re[m.chart[i]] += l * std::cos(a4); im[m.chart[i]] += l * std::sin(a4); }
      for (size_t i = 0; i < m.t.size(); i++) for (int q : m.tu[i]) if (!done[q]) { done[q] = 1; double t = -std::atan2(im[m.chart[i]], re[m.chart[i]]) / 4, c = std::cos(t), s_ = std::sin(t); UV w = m.uv[q]; m.uv[q] = {float(w[0] * c - w[1] * s_), float(w[0] * s_ + w[1] * c)}; } }
    const int N = 1024; Packer P(N, m, k); const float full = float(N / std::sqrt(sum)); float lo = 0, hi = 0, x = full * .82f; vector<Laid> best; for (int i = 0; i < 6 || lo == 0; i++) { if (P.pack(x)) { lo = x; best = P.at; } else hi = x; x = !lo ? x * .92f : !hi ? x * 1.04f : (lo + hi) * .5f; if (lo && hi && hi - lo < .006f * full) break; }
    vector<uint8_t> done(m.uv.size()); for (size_t i = 0; i < m.t.size(); i++) for (int q : m.tu[i]) if (!done[q]) { done[q] = 1; int c = m.chart[i]; UV z = P.put(c, m.uv[q], lo * k[c].px, best[c].turn); m.uv[q] = {1 - (z[0] + best[c].x) / N, (z[1] + best[c].y) / N}; }  // mirrored, so that lettering reads the right way round in the map
    printf("  layout: %d charts, %.0f cm2, %.1f texels per cm at density 1, %.0f%% of the map used\n", int(k.size()), [&] { double t = 0; for (double x : a) t += x; return t; }(), lo * 4, 100 * sum * lo * lo / N / N); return lo * 4;
}

// Tangents exactly as Unreal's own build makes them (bitangent = cross(n, t) * w).
inline void tangents(Hull& m) {
    m.tan.assign(m.t.size(), {}); SMikkTSpaceInterface I = {}; SMikkTSpaceContext c = {}; c.m_pInterface = &I; c.m_pUserData = &m;
    I.m_getNumFaces = [](const SMikkTSpaceContext* c) { return int(((Hull*)c->m_pUserData)->t.size()); }; I.m_getNumVerticesOfFace = [](const SMikkTSpaceContext*, int) { return 3; };
    I.m_getPosition = [](const SMikkTSpaceContext* c, float* o, int f, int k) { auto* m = (Hull*)c->m_pUserData; memcpy(o, &m->p[m->t[f][k]], 12); }; I.m_getNormal = [](const SMikkTSpaceContext* c, float* o, int f, int k) { auto* m = (Hull*)c->m_pUserData; memcpy(o, &m->n[m->tn[f][k]], 12); };
    I.m_getTexCoord = [](const SMikkTSpaceContext* c, float* o, int f, int k) { auto* m = (Hull*)c->m_pUserData; memcpy(o, &m->uv[m->tu[f][k]], 8); }; I.m_setTSpaceBasic = [](const SMikkTSpaceContext* c, const float* t, float s, int f, int k) { ((Hull*)c->m_pUserData)->tan[f][k] = {t[0], t[1], t[2], -s}; };
    genTangSpaceDefault(&c);
}

// The next level: drops points one by one, cheapest first. The price is how far the picture on the surface would move, in cm.
inline Hull thin(const Hull& in, size_t goal, float px_cm) {
    Hull m = in; int nv = int(m.p.size()), nt = int(m.t.size()), left = nt; vector<vector<int>> at(nv); vector<uint8_t> dead(nt), lock(nv), rim(nv); vector<float> err(nv); vector<int> stamp(nv); for (int i = 0; i < nt; i++) for (int k : m.t[i]) at[k].push_back(i);
    { Edges e(m.t); for (auto& q : e.m) { int a = int(q.first >> 32), b = int(q.first & 0xffffffff); if (q.second[1] == -1) rim[a] = rim[b] = 1; if (q.second[1] == -2) lock[a] = lock[b] = 1; } }
    auto slot = [&](int f, int v) { for (int k = 0; k < 3; k++) if (m.t[f][k] == v) return k; return -1; }; auto nor = [&](V a, V b, V c) { return cross(c - a, b - a); };
    struct E { float c; int a, b, s; bool operator<(const E& o) const { return c > o.c; } }; std::priority_queue<E> heap; const float cm = 4096.f / px_cm;  // one unit of uv in cm
    auto price = [&](int u, int v) -> float {  // u goes, v stays
        if (lock[u] || (rim[u] && !rim[v])) return -1; int wu[2], wv[2], n = 0, shared = 0; for (int f : at[u]) { int k = slot(f, v); if (k < 0) continue; shared++; int a = m.tu[f][slot(f, u)], b = m.tu[f][k]; bool old = false; for (int i = 0; i < n; i++) if (wu[i] == a) { old = true; if (wv[i] != b) return -1; } if (!old) { if (n == 2) return -1; wu[n] = a; wv[n++] = b; } }
        if (!shared || (rim[u] && shared != 1)) return -1; for (int f : at[u]) { int a = m.tu[f][slot(f, u)]; bool ok = false; for (int i = 0; i < n; i++) ok |= wu[i] == a; if (!ok) return -1; }
        vector<int> x, y; for (int f : at[u]) for (int k : m.t[f]) if (k != u) x.push_back(k); for (int f : at[v]) for (int k : m.t[f]) if (k != v) y.push_back(k); std::sort(x.begin(), x.end()); x.erase(std::unique(x.begin(), x.end()), x.end()); std::sort(y.begin(), y.end()); int common = 0; for (int k : x) common += std::binary_search(y.begin(), y.end(), k); if (common != shared) return -1;
        float worst = 0;
        for (int i = 0; i < n; i++) {
            UV T = m.uv[wu[i]]; float best = 1e9f;
            for (int f : at[u]) {
                int k = slot(f, u); if (m.tu[f][k] != wu[i] || slot(f, v) >= 0) continue; int b = (k + 1) % 3, c = (k + 2) % 3; V A = m.p[v], B = m.p[m.t[f][b]], C = m.p[m.t[f][c]], n0 = nor(m.p[u], B, C), n1 = nor(A, B, C); if (dot(n0, n1) < .35f * len(n0) * len(n1) || len(n1) < 1e-8f) return -1;
                UV a = m.uv[wv[i]], q = m.uv[m.tu[f][b]], r = m.uv[m.tu[f][c]]; double o = double(q[0] - T[0]) * (r[1] - T[1]) - double(q[1] - T[1]) * (r[0] - T[0]), d = double(q[0] - a[0]) * (r[1] - a[1]) - double(q[1] - a[1]) * (r[0] - a[0]); if (o * d <= 0 || std::fabs(d) < 1e-13) return -1;
                float w[3]; V Q((T[0]) * cm, (T[1]) * cm, 0), c0 = Tree::nearest(Q, V(a[0] * cm, a[1] * cm, 0), V(q[0] * cm, q[1] * cm, 0), V(r[0] * cm, r[1] * cm, 0), w); best = min(best, len(c0 - Q) + len(A * w[0] + B * w[1] + C * w[2] - m.p[u]));
            }
            if (best > 1e8f) best = len(m.p[u] - m.p[v]); worst = max(worst, best);
        }
        return worst + err[u] + 4e-4f * len(m.p[u] - m.p[v]);
    };
    auto push = [&](int a, int b) { float c = price(a, b); if (c >= 0) heap.push({c, a, b, stamp[a] + stamp[b]}); }; { std::map<uint64_t, bool> seen; for (auto& q : m.t) for (int k = 0; k < 3; k++) if (seen.emplace(pair(q[k], q[(k + 1) % 3]), true).second) { push(q[k], q[(k + 1) % 3]); push(q[(k + 1) % 3], q[k]); } }
    while (left > int(goal) && !heap.empty()) {
        E e = heap.top(); heap.pop(); int u = e.a, v = e.b; if (at[u].empty() || at[v].empty() || e.s != stamp[u] + stamp[v]) continue; float c = price(u, v); if (c < 0) continue;
        std::map<int, int> to; for (int f : at[u]) { int k = slot(f, v); if (k >= 0) to[m.tu[f][slot(f, u)]] = m.tu[f][k]; } for (int f : at[u]) { int k = slot(f, u); if (slot(f, v) >= 0) { dead[f] = 1; left--; continue; } m.tu[f][k] = to[m.tu[f][k]]; m.t[f][k] = v; at[v].push_back(f); }
        at[u].clear(); vector<int> r; for (int f : at[v]) if (!dead[f]) for (int k : m.t[f]) if (k != v) r.push_back(k); std::sort(r.begin(), r.end()); r.erase(std::unique(r.begin(), r.end()), r.end()); r.push_back(v);
        for (int k : r) { auto& L = at[k]; L.erase(std::remove_if(L.begin(), L.end(), [&](int f) { return dead[f]; }), L.end()); } err[v] = max(err[v], c); stamp[v]++; for (int k : r) if (k != v) { push(v, k); push(k, v); }
    }
    Hull o; vector<int> pi(nv, -1), ui(m.uv.size(), -1); for (int i = 0; i < nt; i++) if (!dead[i]) { Tri a, b; for (int k = 0; k < 3; k++) { int& p = pi[m.t[i][k]]; if (p < 0) { p = int(o.p.size()); o.p.push_back(m.p[m.t[i][k]]); } a[k] = p; int& u = ui[m.tu[i][k]]; if (u < 0) { u = int(o.uv.size()); o.uv.push_back(m.uv[m.tu[i][k]]); } b[k] = u; } o.t.push_back(a); o.tu.push_back(b); o.piece.push_back(m.piece[i]); o.chart.push_back(m.chart[i]); }
    return o;
}
