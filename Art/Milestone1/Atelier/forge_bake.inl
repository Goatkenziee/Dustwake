// Forge, part 3: rays, and the bake. For every texel a ray runs from the game mesh to the detailed field and measures it:
// direction, depth, curvature at two radii, small hollows, open sky, thickness and the distance to the next part.

// Eight-way ray tree. hit() gives the nearest triangle or -1; u and v weigh the second and third corner.
struct Rays {
    struct alignas(32) Node { float b[6][8]; int kid[8]; }; struct alignas(32) Pack { float v[9][8]; int id[8]; }; vector<Node> node; vector<Pack> pack; vector<Tri> t; const vector<V>* p = nullptr;
    struct Item { V lo, hi, c; int id; };
    void build(const vector<V>& P, const vector<Tri>& T) {
        p = &P; t = T; node.clear(); pack.clear(); vector<Item> a(T.size()); for (size_t i = 0; i < T.size(); i++) { V x = P[T[i][0]], y = P[T[i][1]], z = P[T[i][2]]; a[i] = {mn(x, mn(y, z)), mx(x, mx(y, z)), (x + y + z) / 3, int(i)}; } if (a.size()) make(a, 0, int(a.size()));
    }
    static float area(V d) { return d.x * d.y + d.y * d.z + d.z * d.x; }
    int cut(vector<Item>& a, int f, int l) const {
        V lo(1e9f), hi(-1e9f); for (int i = f; i < l; i++) { lo = mn(lo, a[i].c); hi = mx(hi, a[i].c); } const int B = 12; float best = 1e30f; int bx = -1, bi = 0;
        for (int x = 0; x < 3; x++) { float w = hi[x] - lo[x]; if (w < 1e-6f) continue; V L[B], H[B]; int n[B] = {}; for (int i = 0; i < B; i++) L[i] = V(1e9f), H[i] = V(-1e9f); for (int i = f; i < l; i++) { int b = min(int((a[i].c[x] - lo[x]) / w * B), B - 1); n[b]++; L[b] = mn(L[b], a[i].lo); H[b] = mx(H[b], a[i].hi); }
            float right[B]; V rl(1e9f), rh(-1e9f); int rn = 0; for (int i = B - 1; i > 0; i--) { rl = mn(rl, L[i]); rh = mx(rh, H[i]); rn += n[i]; right[i] = rn ? area(rh - rl) * ((rn + 7) / 8) : 0; } V ll(1e9f), lh(-1e9f); int ln = 0; for (int i = 0; i + 1 < B; i++) { ll = mn(ll, L[i]); lh = mx(lh, H[i]); ln += n[i]; if (!ln || ln == l - f) continue; float c = area(lh - ll) * ((ln + 7) / 8) + right[i + 1]; if (c < best) { best = c; bx = x; bi = i; } } }
        if (bx < 0) return (f + l) / 2; float w = hi[bx] - lo[bx]; return int(std::partition(a.begin() + f, a.begin() + l, [&](const Item& q) { return min(int((q.c[bx] - lo[bx]) / w * B), B - 1) <= bi; }) - a.begin());
    }
    int make(vector<Item>& a, int f, int l) {
        int me = int(node.size()); node.push_back({}); int r[9][2] = {{f, l}}, n = 1; auto size = [&](int i) { V lo(1e9f), hi(-1e9f); for (int k = r[i][0]; k < r[i][1]; k++) { lo = mn(lo, a[k].lo); hi = mx(hi, a[k].hi); } return area(hi - lo); };
        while (n < 8) { int b = -1; float g = -1; for (int i = 0; i < n; i++) if (r[i][1] - r[i][0] > 8) { float s = size(i); if (s > g) { g = s; b = i; } } if (b < 0) break; int m = cut(a, r[b][0], r[b][1]); if (m <= r[b][0] || m >= r[b][1]) m = (r[b][0] + r[b][1]) / 2; r[n][0] = m; r[n][1] = r[b][1]; r[b][1] = m; n++; }
        for (int i = 0; i < 8; i++) {
            V lo(1e9f), hi(-1e9f); int kid = 0; if (i < n) for (int k = r[i][0]; k < r[i][1]; k++) { lo = mn(lo, a[k].lo); hi = mx(hi, a[k].hi); }
            if (i < n) { if (r[i][1] - r[i][0] > 8) kid = make(a, r[i][0], r[i][1]); else { Pack q = {}; for (int k = 0; k < 8; k++) q.id[k] = -1; for (int k = r[i][0]; k < r[i][1]; k++) { const Tri& f3 = t[a[k].id]; V A = (*p)[f3[0]], x = (*p)[f3[1]] - A, y = (*p)[f3[2]] - A; int s = k - r[i][0]; for (int c = 0; c < 3; c++) q.v[c][s] = A[c], q.v[3 + c][s] = x[c], q.v[6 + c][s] = y[c]; q.id[s] = a[k].id; } kid = ~int(pack.size()); pack.push_back(q); } }
            for (int c = 0; c < 3; c++) node[me].b[c][i] = lo[c], node[me].b[3 + c][i] = hi[c]; node[me].kid[i] = kid;
        }
        return me;
    }
    int hit(V o, V d, float& far, float* U_ = nullptr, float* V_ = nullptr, bool any = false) const {
        if (node.empty()) return -1; auto safe = [](float x) { return std::fabs(x) < 1e-9f ? (x < 0 ? -1e-9f : 1e-9f) : x; }; V i(1 / safe(d.x), 1 / safe(d.y), 1 / safe(d.z)); __m256 I[3], O[3], D[3], P[3]; for (int k = 0; k < 3; k++) I[k] = _mm256_set1_ps(i[k]), O[k] = _mm256_set1_ps(o[k] * i[k]), D[k] = _mm256_set1_ps(d[k]), P[k] = _mm256_set1_ps(o[k]);
        int s[3]; for (int k = 0; k < 3; k++) s[k] = i[k] < 0 ? 3 : 0; struct S { int kid; float t; } st[160]; int n = 0, best = -1; st[n++] = {0, 0};
        while (n) {
            S e = st[--n]; if (e.t > far) continue;
            if (e.kid >= 0) {
                const Node& N = node[e.kid]; __m256 a = _mm256_setzero_ps(), b = _mm256_set1_ps(far); for (int k = 0; k < 3; k++) { a = _mm256_max_ps(a, _mm256_fmsub_ps(_mm256_load_ps(N.b[k + s[k]]), I[k], O[k])); b = _mm256_min_ps(b, _mm256_fmsub_ps(_mm256_load_ps(N.b[k + 3 - s[k]]), I[k], O[k])); }
                int m = _mm256_movemask_ps(_mm256_cmp_ps(a, _mm256_mul_ps(b, _mm256_set1_ps(1.000001f)), _CMP_LE_OQ)); alignas(32) float T[8]; _mm256_store_ps(T, a); int from = n;
                while (m) { unsigned long k; _BitScanForward(&k, m); m &= m - 1; S q = {N.kid[k], T[k]}; int j = n++; while (j > from && st[j - 1].t < q.t) { st[j] = st[j - 1]; j--; } st[j] = q; } continue;
            }
            const Pack& K = pack[~e.kid]; __m256 v[9]; for (int k = 0; k < 9; k++) v[k] = _mm256_load_ps(K.v[k]); auto cr = [](__m256 a, __m256 b, __m256 c, __m256 d) { return _mm256_fmsub_ps(a, b, _mm256_mul_ps(c, d)); };
            __m256 px = cr(D[1], v[8], D[2], v[7]), py = cr(D[2], v[6], D[0], v[8]), pz = cr(D[0], v[7], D[1], v[6]), det = _mm256_fmadd_ps(v[3], px, _mm256_fmadd_ps(v[4], py, _mm256_mul_ps(v[5], pz))), inv = _mm256_div_ps(_mm256_set1_ps(1), det), tx = _mm256_sub_ps(P[0], v[0]), ty = _mm256_sub_ps(P[1], v[1]), tz = _mm256_sub_ps(P[2], v[2]);
            __m256 u = _mm256_mul_ps(_mm256_fmadd_ps(tx, px, _mm256_fmadd_ps(ty, py, _mm256_mul_ps(tz, pz))), inv), qx = cr(ty, v[5], tz, v[4]), qy = cr(tz, v[3], tx, v[5]), qz = cr(tx, v[4], ty, v[3]), w = _mm256_mul_ps(_mm256_fmadd_ps(D[0], qx, _mm256_fmadd_ps(D[1], qy, _mm256_mul_ps(D[2], qz))), inv), z = _mm256_mul_ps(_mm256_fmadd_ps(v[6], qx, _mm256_fmadd_ps(v[7], qy, _mm256_mul_ps(v[8], qz))), inv), zero = _mm256_setzero_ps();
            __m256 ok = _mm256_and_ps(_mm256_and_ps(_mm256_cmp_ps(u, zero, _CMP_GE_OQ), _mm256_cmp_ps(w, zero, _CMP_GE_OQ)), _mm256_and_ps(_mm256_cmp_ps(_mm256_add_ps(u, w), _mm256_set1_ps(1), _CMP_LE_OQ), _mm256_and_ps(_mm256_cmp_ps(z, _mm256_set1_ps(1e-4f), _CMP_GT_OQ), _mm256_cmp_ps(z, _mm256_set1_ps(far), _CMP_LT_OQ)))); int m = _mm256_movemask_ps(ok); if (!m) continue;
            alignas(32) float Z[8], X[8], Y[8]; _mm256_store_ps(Z, z); _mm256_store_ps(X, u); _mm256_store_ps(Y, w); while (m) { unsigned long k; _BitScanForward(&k, m); m &= m - 1; if (K.id[k] < 0 || Z[k] >= far) continue; far = Z[k]; best = K.id[k]; if (U_) { *U_ = X[k]; *V_ = Y[k]; } if (any) return best; }
        }
        return best;
    }
};
inline void side(V n, V& a, V& b) { a = unit(cross(n, std::fabs(n.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))); b = cross(n, a); }
inline V bowl(V n, float a, float b) { V x, y; side(n, x, y); float r = std::sqrt(a), f = 2 * PI * b; return x * (r * std::cos(f)) + y * (r * std::sin(f)) + n * std::sqrt(max(0.f, 1 - a)); }  // a direction in the half space over n, more often straight up

// Which triangle owns each texel of rows y0..y1. Texels that only touch an edge belong to that edge.
struct Owners { int W, y0, y1; vector<int> id; int at(int x, int y) const { return x < 0 || y < y0 || x >= W || y >= y1 ? -1 : id[size_t(y - y0) * W + x]; } };
inline void weights(const Hull& m, int f, float x, float y, int W, float* w) {  // corner weights of a texel, held inside the triangle
    const UV &a = m.uv[m.tu[f][0]], &b = m.uv[m.tu[f][1]], &c = m.uv[m.tu[f][2]]; double X = x / W, Y = y / W, d = double(b[0] - a[0]) * (c[1] - a[1]) - double(b[1] - a[1]) * (c[0] - a[0]); if (std::fabs(d) < 1e-14) { w[0] = 1; w[1] = w[2] = 0; return; }
    double u = ((X - a[0]) * (c[1] - a[1]) - (Y - a[1]) * (c[0] - a[0])) / d, v = ((b[0] - a[0]) * (Y - a[1]) - (b[1] - a[1]) * (X - a[0])) / d; w[1] = float(u); w[2] = float(v); w[0] = float(1 - u - v); if (w[0] < 0 || w[1] < 0 || w[2] < 0) Tree::nearest(V(float((X - a[0]) * W), float((Y - a[1]) * W), 0), V(), V((b[0] - a[0]) * W, (b[1] - a[1]) * W, 0), V((c[0] - a[0]) * W, (c[1] - a[1]) * W, 0), w);
}
inline Owners own(const Hull& m, int W, int y0, int y1) {
    Owners o; o.W = W; o.y0 = y0; o.y1 = y1; o.id.assign(size_t(y1 - y0) * W, -1); vector<uint8_t> sure(o.id.size());
    for (int f = 0; f < int(m.t.size()); f++) {
        V c[3]; for (int k = 0; k < 3; k++) c[k] = V(m.uv[m.tu[f][k]][0] * W, m.uv[m.tu[f][k]][1] * W, 0); V lo = mn(c[0], mn(c[1], c[2])), hi = mx(c[0], mx(c[1], c[2])); int Y0 = max(int(lo.y - 1), y0), Y1 = min(int(hi.y + 1), y1 - 1), X0 = max(int(lo.x - 1), 0), X1 = min(int(hi.x + 1), W - 1); if (Y0 > Y1) continue; double d = double(c[1].x - c[0].x) * (c[2].y - c[0].y) - double(c[1].y - c[0].y) * (c[2].x - c[0].x); if (std::fabs(d) < 1e-9) continue;
        for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) { size_t i = size_t(y - y0) * W + x; if (sure[i]) continue; double px = x + .5 - c[0].x, py = y + .5 - c[0].y, u = (px * (c[2].y - c[0].y) - py * (c[2].x - c[0].x)) / d, v = ((c[1].x - c[0].x) * py - (c[1].y - c[0].y) * px) / d; if (u >= -1e-6 && v >= -1e-6 && u + v <= 1 + 1e-6) { sure[i] = 1; o.id[i] = f; continue; } if (o.id[i] >= 0) continue; V q(x + .5f, y + .5f, 0); float w[3]; if (len2(Tree::nearest(q, c[0], c[1], c[2], w) - q) < .56f) o.id[i] = f; }
    }
    return o;
}
template <class T> T blend(const vector<T>& a, const Tri& t, const float* w) { return a[t[0]] * w[0] + a[t[1]] * w[1] + a[t[2]] * w[2]; }

struct Cell { int16_t n[2], deep; uint8_t ao, pit, edge, bend, gap, thick; };  // what one texel remembers, 12 bytes
inline void fold(V n, int16_t* o) { float s = std::fabs(n.x) + std::fabs(n.y) + std::fabs(n.z), x = n.x / s, y = n.y / s; if (n.z < 0) { float a = (1 - std::fabs(y)) * (x < 0 ? -1.f : 1.f), b = (1 - std::fabs(x)) * (y < 0 ? -1.f : 1.f); x = a; y = b; } o[0] = int16_t(std::lround(clampf(x, -1, 1) * 32767)); o[1] = int16_t(std::lround(clampf(y, -1, 1) * 32767)); }
inline V unfold(const int16_t* o) { float x = o[0] / 32767.f, y = o[1] / 32767.f, z = 1 - std::fabs(x) - std::fabs(y); if (z < 0) { float a = (1 - std::fabs(y)) * (x < 0 ? -1.f : 1.f), b = (1 - std::fabs(x)) * (y < 0 ? -1.f : 1.f); x = a; y = b; } return unit(V(x, y, z)); }
inline uint8_t byte(float v) { return uint8_t(std::lround(sat(v) * 255)); }
inline uint8_t bow(float v) { float s = std::sqrt(min(std::fabs(v), 1.f)); return uint8_t(std::lround(128 + 127 * (v < 0 ? -s : s))); }  // finer steps near flat
inline float unbow(uint8_t b) { float s = (b - 128) / 127.f; return s < 0 ? -s * s : s * s; }

// Open sky (R) and thickness (G) for the whole map at a quarter of its size: tree(face) picks what may stand in the way.
inline vector<uint8_t> skylight(const Hull& m, int W, int rays, float reach, const function<const Rays*(int)>& tree, const function<const Rays*(int)>& self) {
    Owners o = own(m, W, 0, W); vector<uint8_t> px(size_t(W) * W * 2, 0), has(size_t(W) * W);
#pragma omp parallel for schedule(dynamic, 8)
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) {
        int f = o.at(x, y); if (f < 0) continue; float w[3]; weights(m, f, x + .5f, y + .5f, W, w); V p = blend(m.p, m.t[f], w), n = unit(blend(m.n, m.tn[f], w)), g = unit(cross(m.p[m.t[f][2]] - m.p[m.t[f][0]], m.p[m.t[f][1]] - m.p[m.t[f][0]])); if (dot(g, n) < .1f) n = g; V q = p + g * .012f; float open = 0, j = Hash(x, y, 1), k = Hash(y, x, 2);
        for (int r = 0; r < rays; r++) { V d = bowl(n, std::fmod((r + .5f) / rays + j / rays, 1.f), std::fmod(r * .61803399f + k, 1.f)); if (dot(d, g) < .01f) { open += .5f; continue; } float far = reach; if (tree(f)->hit(q, d, far) < 0) open += 1; else { float a = far / reach; open += .85f * a * a; } }
        float th = 0; for (int r = 0; r < 4; r++) { float far = 2; V d = bowl(-n, .12f, (r + j) * .25f); self(f)->hit(p - g * .01f, d, far); th += far * .125f; } size_t i = size_t(y) * W + x; px[i * 2] = byte(open / rays); px[i * 2 + 1] = byte(th); has[i] = 1;
    }
    for (int pass = 0; pass < 3; pass++) { vector<uint8_t> h = has, a = px; for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; if (h[i]) continue; int s[2] = {}, n = 0; for (int k = 0; k < 9; k++) { int X = x + k % 3 - 1, Y = y + k / 3 - 1; if (X < 0 || Y < 0 || X >= W || Y >= W) continue; size_t c = size_t(Y) * W + X; if (h[c]) { s[0] += a[c * 2]; s[1] += a[c * 2 + 1]; n++; } } if (n) { px[i * 2] = uint8_t(s[0] / n); px[i * 2 + 1] = uint8_t(s[1] / n); has[i] = 1; } } }
    return px;
}
inline float smooth_read(const vector<uint8_t>& a, int W, int c, float u, float v) { float x = clampf(u * W - .5f, 0, W - 1.001f), y = clampf(v * W - .5f, 0, W - 1.001f); int i = int(x), j = int(y); x -= i; y -= j; auto g = [&](int X, int Y) { return float(a[(size_t(Y) * W + X) * 2 + c]); }; return ((g(i, j) * (1 - x) + g(i + 1, j) * x) * (1 - y) + (g(i, j + 1) * (1 - x) + g(i + 1, j + 1) * x) * y) / 255; }

// One texel: from the game mesh inward to the sculpt.
inline Cell probe(const Fn& f, const Fn* const* near_, int others, V P, V N, float texel, float deep) {
    float t = .05f, d = f(P + N * t); for (int k = 0; k < 4 && d < 0; k++) { t += .04f; d = f(P + N * t); } for (int k = 0; k < 28 && d > 1e-4f; k++) { t -= max(d * .92f, 3e-4f); if (t < -deep) break; d = f(P + N * t); }
    if (t < -deep || d < -.02f) { t = 0; d = f(P); } V p = P + N * t; float e = clampf(texel * .5f, NUDGE * 2, .03f); V n = unit(Grad(f, p, e)); if (!(dot(n, N) > .02f)) n = N; else if (std::fabs(d) < .02f) p -= n * d;
    Cell c; fold(n, c.n); c.deep = int16_t(clampf(dot(p - P, N) / .3f, -1, 1) * 32767); V a, b; side(n, a, b); float s[2] = {}; const float R[2] = {max(.04f, texel), .19f}; for (int r = 0; r < 2; r++) { for (int k = 0; k < 6; k++) { float g = k * PI / 3 + r * .5f; s[r] += f(p + a * (R[r] * std::cos(g)) + b * (R[r] * std::sin(g))); } s[r] /= 6 * R[r]; }
    float open = 0; for (float r : {.05f, .14f, .36f}) open += clampf(f(p + n * r) / r, 0, 1); float gap = .25f; for (int k = 0; k < others; k++) gap = min(gap, max((*near_[k])(p), 0.f)); c.pit = byte(open / 3); c.edge = bow(s[0] * 2); c.bend = bow(s[1] * 2); c.gap = byte(gap * 4); c.ao = c.thick = 255; return c;
}
