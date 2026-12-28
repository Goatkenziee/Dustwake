// bake.inl: the finished light of the building: a light map per room, a grid of probes in each room, what a mirror ball in each room would show,
// and which room sees which. The same lamps, sun and surfaces as in the pictures of scout.inl.
//   bake   coarse maps for the browser (Bench/web)      light   fine maps, probes and mirrors for the game (Art/World/light.py packs them)
#pragma once
struct Baker {
    const Scene& S; vector<size_t> ends;  // ends: where the walls of each room stop in the list of triangles
    vector<vector<Light>> near_; vector<int16_t> cell; V lo, hi; int nx, ny, nz; Sky sky;
    explicit Baker(const Scene& s) : S(s) {
        lo = V(1e9f); hi = V(-1e9f); for (auto& r : rooms) lo = mn(lo, r.lo - V(100)), hi = mx(hi, r.hi + V(100)); nx = int((hi.x - lo.x) / 50) + 1; ny = int((hi.y - lo.y) / 50) + 1; nz = int((hi.z - lo.z) / 50) + 1; cell.assign(size_t(nx) * ny * nz, -1);
#pragma omp parallel for
        for (int z = 0; z < nz; z++) for (int y = 0; y < ny; y++) for (int x = 0; x < nx; x++) cell[(size_t(z) * ny + y) * nx + x] = int16_t(room_at(lo + V(x + .5f, y + .5f, z + .5f) * 50.f));
        for (auto& r : rooms) { vector<Light> l; for (auto& a : lights) if (!a.moving && len(mx(r.lo, mn(r.hi, a.at)) - a.at) < a.reach) l.push_back(a); near_.push_back(l); } near_.push_back({}); for (auto& a : lights) if (!a.moving) near_.back().push_back(a);  // lamps that flicker are real lamps in the game
    }
    int room(V p) const { int x = int((p.x - lo.x) / 50), y = int((p.y - lo.y) / 50), z = int((p.z - lo.z) / 50); return x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz ? -1 : cell[(size_t(z) * ny + y) * nx + x]; }
    // One lamp out of several candidates. e: what it would give a surface that faces it.
    bool lamp(V at, const V* n, int r, Dice& q, V& e, V& to) const {
        auto& L_ = near_[r < 0 ? rooms.size() : r]; if (L_.empty()) return false; const int M = 12; float sum = 0, wy = 0, dl = 0; for (int m = 0; m < M; m++) { const Light& L = L_[min<size_t>(L_.size() - 1, size_t(q() * L_.size()))]; V p = L.at + L.x * (2 * q() - 1) + L.y * (2 * q() - 1), t = p - at; float l2 = max(len2(t), 25.f), l = std::sqrt(l2); t = t / l; float c1 = n ? dot(*n, t) : 1, c2 = len2(L.n) < .5f ? 1 : -dot(L.n, t); if (c1 <= 0 || c2 <= 0 || l > L.reach) continue; V c = L.power * (c2 / (l2 * 1e-4f)); float w = (c.x + c.y + c.z) * c1; if (w <= 0) continue; sum += w; if (q() * sum < w) { wy = w; e = c; to = t; dl = l; } }
        if (wy <= 0) return false; float far = dl - .5f; if (S.tree.hit(at, to, far, nullptr, nullptr, true) >= 0) return false; e = e * (sum / wy * L_.size() / M); return true;
    }
    V direct(V at, V n, int r, Dice& q) const { V s; float c = dot(n, sun_at); if (c > 0) { float far = 60000; if (S.tree.hit(at, sun_at, far, nullptr, nullptr, true) < 0) s += sun_power * (c / PI); } V e, t; if (lamp(at, &n, r, q, e, t)) s += e * (dot(n, t) / PI); return s; }
    // What arrives at o from direction d. behind: the first thing hit was the back of a face, so o lies inside something.
    V along(V o, V d, Dice& q, bool& behind, float& first) const {
        V th(1.f), got; for (int b = 0; b < 4; b++) { Scene::Hit h; float dist = 0; if (!S.look(o, d, 60000, h, &dist)) { got += th * sky(d); if (!b) first = 60000; break; } if (h.see > 0 && q() < h.see) { o = h.p + d * .05f; th = th * .93f; b--; if (th.x < .4f) break; continue; }
            if (!b) { first = dist; float far = 60000; int k = S.tree.hit(o, d, far); if (k >= 0) { const Tri& f = S.t[S.solid[k]]; behind = dot(cross(S.p[f[2]] - S.p[f[0]], S.p[f[1]] - S.p[f[0]]), d) > 0; } }
            got += th * h.glow; V at = h.p + h.g * .1f, alb = h.col * (1 - .5f * h.metal); th = th * alb; got += th * direct(at, h.n, room(at), q); float e1 = q() * 2 * PI, e2 = q(), sr = std::sqrt(e2); V T = unit(cross(h.n, std::fabs(h.n.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))), B = cross(h.n, T); d = unit(T * (std::cos(e1) * sr) + B * (std::sin(e1) * sr) + h.n * std::sqrt(1 - e2)); o = at; if (max(th.x, max(th.y, th.z)) < .02f) break; }
        float top = max(got.x, max(got.y, got.z)); return top > 40 ? got * (40 / top) : got;
    }
    static uint8_t code(float v) { return uint8_t(clampf(std::log2(1 + max(v, 0.f) * 50) / std::log2(1501.f) * 255 + .5f, 0, 255)); }
    static uint16_t fine(float v) { return uint16_t(clampf(std::log2(1 + max(v, 0.f) * 50) / std::log2(1501.f) * 65535 + .5f, 0, 65535)); }
    void map(const Shell& M, int r, int part, int spp, bool deep = false) const {
        int W = max(16, M.size / part); size_t N = size_t(W) * W; vector<V> P(N), Q(N), D(N); vector<char> on(N, 0);
        for (auto& f : M.t) { const Corner &a = M.v[f[0]], &b = M.v[f[1]], &c = M.v[f[2]]; P2 u{a.s * W, a.t * W}, v{b.s * W, b.t * W}, w{c.s * W, c.t * W}; float A = (v.x - u.x) * (w.y - u.y) - (v.y - u.y) * (w.x - u.x); if (std::fabs(A) < 1e-6f) continue; int x0 = max(0, int(min(u.x, min(v.x, w.x)) - 1)), x1 = min(W - 1, int(max(u.x, max(v.x, w.x)) + 1)), y0 = max(0, int(min(u.y, min(v.y, w.y)) - 1)), y1 = min(W - 1, int(max(u.y, max(v.y, w.y)) + 1));
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float px = x + .5f, py = y + .5f, k1 = ((px - u.x) * (w.y - u.y) - (py - u.y) * (w.x - u.x)) / A, k2 = ((v.x - u.x) * (py - u.y) - (v.y - u.y) * (px - u.x)) / A, k0 = 1 - k1 - k2; bool in = k0 >= -1e-4f && k1 >= -1e-4f && k2 >= -1e-4f; size_t i = size_t(y) * W + x; if (!in) { if (on[i]) continue; k0 = max(k0, 0.f); k1 = max(k1, 0.f); k2 = max(k2, 0.f); float s = k0 + k1 + k2; k0 /= s; k1 /= s; k2 /= s; float qx = u.x * k0 + v.x * k1 + w.x * k2, qy = u.y * k0 + v.y * k1 + w.y * k2; if ((qx - px) * (qx - px) + (qy - py) * (qy - py) > 1.f) continue; } P[i] = a.p * k0 + b.p * k1 + c.p * k2; V mid = (a.p + b.p + c.p) / 3 - P[i]; float ml = len(mid); if (ml > .01f) P[i] = P[i] + mid * (min(2.f, ml * .35f) / ml);  // a little away from the corners, or the ray starts behind the next wall
                Q[i] = unit(a.n * k0 + b.n * k1 + c.n * k2); on[i] = in ? 2 : 1; } }
#pragma omp parallel for schedule(dynamic, 2)
        for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; if (!on[i]) continue; Dice q{uint32_t(i * 7919 + r * 104729 + 1237) | 1}; for (int k = 0; k < 5; k++) q(); V n = Q[i], T = unit(cross(n, std::fabs(n.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))), B = cross(n, T), sum; int back = 0; float cm = M.texel * part * .8f; for (int s = 0; s < spp; s++) { V at = P[i] + n * .6f; if (!(s & 1)) { V j = T * ((q() - .5f) * cm) + B * ((q() - .5f) * cm); float l = len(j), far = l + 1; if (l > .05f && S.tree.hit(at, j / l, far, nullptr, nullptr, true) < 0) at = at + j; } sum += direct(at, n, r, q); float e1 = q() * 2 * PI, e2 = (s + q()) / spp, sr = std::sqrt(e2), first = 0; bool behind = false; sum += along(at, unit(T * (std::cos(e1) * sr) + B * (std::sin(e1) * sr) + n * std::sqrt(1 - e2)), q, behind, first); back += behind && first < 250; } D[i] = sum / float(spp); if (back * 4 > spp) on[i] = -1; }
        vector<V> O(N); for (int it = 0; it < (deep ? 4 : 3); it++) { int st = 1 << it;
#pragma omp parallel for schedule(dynamic, 8)
            for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; if (on[i] <= 0) { O[i] = D[i]; continue; } V s; float ws = 0, l0 = D[i].x + D[i].y + D[i].z; static const float K[3] = {.375f, .25f, .0625f}; for (int b = -2; b <= 2; b++) for (int a = -2; a <= 2; a++) { int X = x + a * st, Y = y + b * st; if (X < 0 || Y < 0 || X >= W || Y >= W) continue; size_t j = size_t(Y) * W + X; if (on[j] <= 0 || dot(Q[i], Q[j]) < .8f || len(P[i] - P[j]) > M.texel * part * st * 4.5f) continue; float l1 = D[j].x + D[j].y + D[j].z, g = K[std::abs(a)] * K[std::abs(b)] * std::exp(-std::fabs(l0 - l1) / (.9f * (l0 + l1) / (1 << it) + .01f)); s += D[j] * g; ws += g; } O[i] = ws > 0 ? s / ws : D[i]; } D.swap(O); }
        for (int it = 0; it < 24; it++) { vector<char> o2 = on; bool any = false; for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; if (on[i] > 0) continue; V s; int c = 0; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int X = x + a, Y = y + b; if (X < 0 || Y < 0 || X >= W || Y >= W) continue; size_t j = size_t(Y) * W + X; if (on[j] > 0) s += D[j], c++; } if (c) D[i] = s / float(c), o2[i] = 1, any = true; } on.swap(o2); if (!any) break; }
        if (deep) { vector<uint16_t> big(N * 3); for (size_t i = 0; i < N; i++) for (int k = 0; k < 3; k++) big[i * 3 + k] = fine(D[i][k]); string to = "Saved/World/light/" + rooms[r].name; FILE* f = fopen((to + ".tmp").c_str(), "wb"); int h[2] = {0x3631474C, W}; fwrite(h, 4, 2, f); fwrite(big.data(), 2, big.size(), f); fclose(f); rename((to + ".tmp").c_str(), (to + ".l16").c_str()); return; }
        vector<uint8_t> img(N * 3); for (size_t i = 0; i < N; i++) for (int k = 0; k < 3; k++) img[i * 3 + k] = code(D[i][k]); FILE* f = fopen(("Saved/World/web/" + rooms[r].name + ".ppm").c_str(), "wb"); fprintf(f, "P6\n%d %d\n255\n", W, W); fwrite(img.data(), 1, img.size(), f); fclose(f);
    }
    void probes(FILE* f, int r, int spp, float step) const {
        const Room& R = rooms[r]; V d = R.hi - R.lo, in = V(25); int n[3]; for (int k = 0; k < 3; k++) n[k] = max(2, int((d[k] - 50) / step + .5f) + 1); size_t N = size_t(n[0]) * n[1] * n[2]; vector<array<V, 4>> A(N); vector<char> ok(N, 1);
#pragma omp parallel for schedule(dynamic, 8)
        for (int i = 0; i < int(N); i++) { int x = int(i % n[0]), y = int(i / n[0] % n[1]), z = int(i / n[0] / n[1]); V at = R.lo + in + V((d.x - 50) * x / (n[0] - 1), (d.y - 50) * y / (n[1] - 1), (d.z - 50) * z / (n[2] - 1)); Dice q{uint32_t(i * 6151 + r * 15485863 + 77) | 1}; for (int k = 0; k < 5; k++) q(); array<V, 4> s; int back = 0; float g = q();
            for (int k = 0; k < spp; k++) { float c = 1 - 2 * (k + .5f) / spp, si = std::sqrt(max(0.f, 1 - c * c)), a = 2 * PI * std::fmod(k * .61803399f + g, 1.f), first = 0; V w(std::cos(a) * si, std::sin(a) * si, c); bool behind = false; V L = along(at, w, q, behind, first); back += behind && first < 250; s[0] += L; for (int j = 0; j < 3; j++) s[j + 1] += L * (2 * w[j]); V e, t; if (lamp(at, nullptr, r, q, e, t)) { s[0] += e / (4 * PI); for (int j = 0; j < 3; j++) s[j + 1] += e * (t[j] / (2 * PI)); } }
            float far = 60000; for (auto& v : s) v = v / float(spp); if (S.tree.hit(at, sun_at, far, nullptr, nullptr, true) < 0) { s[0] += sun_power / (4 * PI); for (int j = 0; j < 3; j++) s[j + 1] += sun_power * (sun_at[j] / (2 * PI)); } A[i] = s; ok[i] = back * 4 < spp; }
        for (int it = 0; it < 40; it++) { auto o = ok; bool any = false; for (size_t i = 0; i < N; i++) { if (ok[i]) continue; int x = int(i % n[0]), y = int(i / n[0] % n[1]), z = int(i / n[0] / n[1]), c = 0; array<V, 4> s; auto see = [&](int X, int Y, int Z) { if (X < 0 || Y < 0 || Z < 0 || X >= n[0] || Y >= n[1] || Z >= n[2]) return; size_t j = (size_t(Z) * n[1] + Y) * n[0] + X; if (!ok[j]) return; c++; for (int k = 0; k < 4; k++) s[k] += A[j][k]; }; see(x - 1, y, z); see(x + 1, y, z); see(x, y - 1, z); see(x, y + 1, z); see(x, y, z - 1); see(x, y, z + 1); if (c) { for (int k = 0; k < 4; k++) A[i][k] = s[k] / float(c); o[i] = 1; any = true; } } ok.swap(o); if (!any) break; }
        float box[6] = {R.lo.x + 25, R.lo.y + 25, R.lo.z + 25, R.hi.x - 25, R.hi.y - 25, R.hi.z - 25}; fwrite(n, 4, 3, f); fwrite(box, 4, 6, f); fwrite(A.data(), 48, N, f);
    }
    // What a mirror ball would show: all directions folded onto a square (an octahedron laid flat), N x N. Long rooms have several, one behind the other.
    static V fold(float u, float v) { V d(u * 2 - 1, v * 2 - 1, 0); d.z = 1 - std::fabs(d.x) - std::fabs(d.y); if (d.z < 0) { float x = d.x, y = d.y; d.x = (1 - std::fabs(y)) * (x >= 0 ? 1 : -1); d.y = (1 - std::fabs(x)) * (y >= 0 ? 1 : -1); } return unit(d); }
    static int balls(const Room& R) { V d = R.hi - R.lo; return std::clamp(int(max(d.x, d.y) / 1300 + .5f), 1, 8); }
    V open_place(V c, V cell) const {  // the place near c from which one sees farthest: not inside a cupboard
        V best = c; float top = -1e9f; Dice q{uint32_t(int(c.x * 7) ^ int(c.y * 13)) | 1}; for (int i = 0; i < 90; i++) { V p = c; if (i) p = c + V((q() - .5f) * cell.x * .6f, (q() - .5f) * cell.y * .6f, (q() - .5f) * 60); float s = 0, near = 1e9f; bool in = false; for (int k = 0; k < 64 && !in; k++) { float z = 1 - 2 * (k + .5f) / 64, a = k * 2.39996f, w = std::sqrt(1 - z * z), far = 60000; V d(std::cos(a) * w, std::sin(a) * w, z); int h = S.tree.hit(p, d, far); if (h >= 0) { const Tri& f = S.t[S.solid[h]]; in = dot(cross(S.p[f[2]] - S.p[f[0]], S.p[f[1]] - S.p[f[0]]), d) > 0 && far < 200; } near = min(near, far); s += std::sqrt(min(far, 900.f)); }
            s = s / 64 + min(near, 60.f) * .12f - len(p - c) * .012f - (in ? 1000 : 0); if (s > top) top = s, best = p; } return best;
    }
    void mirrors(FILE* f, int r, int N, int spp) const {
        const Room& R = rooms[r]; V d = R.hi - R.lo; int n = balls(R), ax = d.x >= d.y ? 0 : 1; fwrite(&n, 4, 1, f); fwrite(&ax, 4, 1, f);
        for (int i = 0; i < n; i++) { V c = (R.lo + R.hi) * .5f, cell = d; (ax ? c.y : c.x) = (ax ? R.lo.y : R.lo.x) + (ax ? d.y : d.x) * (i + .5f) / n; (ax ? cell.y : cell.x) /= n; c.z = R.lo.z + min(200.f, d.z * .5f); V eye = open_place(c, cell); vector<V> D(size_t(N) * N), O; vector<float> Z(D.size());
#pragma omp parallel for schedule(dynamic, 4)
            for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { size_t k = size_t(y) * N + x; Dice q{uint32_t(k * 7919 + r * 104729 + i * 3571 + 91) | 1}; for (int j = 0; j < 5; j++) q(); V sum; float z = 0; for (int s = 0; s < spp; s++) { bool behind = false; float first = 0; sum += along(eye, fold((x + q()) / N, (y + q()) / N), q, behind, first); z += first; } D[k] = sum / float(spp); Z[k] = z / spp; }
            O = D; for (int it = 0; it < 2; it++) { int st = 1 << it; for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { size_t k = size_t(y) * N + x; V s; float ws = 0, l0 = D[k].x + D[k].y + D[k].z; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) { int X = x + a * st, Y = y + b * st; if (X < 0 || Y < 0 || X >= N || Y >= N) continue; size_t j = size_t(Y) * N + X; float l1 = D[j].x + D[j].y + D[j].z, g = std::exp(-std::fabs(l0 - l1) / (.35f * (l0 + l1) / (1 << it) + .01f) - std::fabs(Z[k] - Z[j]) / (.12f * (Z[k] + Z[j]) + 5)); s += D[j] * g; ws += g; } O[k] = s / ws; } D = O; }
            fwrite(&eye, 4, 3, f); fwrite(D.data(), 12, D.size(), f); }
    }
    // How much of the sun reaches each place in the air, one byte per cube of `step`: the page draws the beams in the dust from it.
    void beams(const char* path, float step) const {
        V a(1e9f), b(-1e9f); for (auto& r : rooms) a = mn(a, r.lo), b = mx(b, r.hi); int n[3]; for (int k = 0; k < 3; k++) n[k] = int(std::ceil((b[k] - a[k]) / step)); vector<uint8_t> o(size_t(n[0]) * n[1] * n[2]);
#pragma omp parallel for schedule(dynamic, 1)
        for (int z = 0; z < n[2]; z++) { Dice q{uint32_t(z * 7919 + 5) | 1}; for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) { int c = 0, m = 6; for (int s = 0; s < m; s++) { V at = a + V(x + q(), y + q(), z + (s + q()) / m) * step; if (room(at) < 0) continue; float far = 60000; c += S.tree.hit(at, sun_at, far, nullptr, nullptr, true) < 0; } o[(size_t(z) * n[1] + y) * n[0] + x] = uint8_t(c * 255 / m); } }
        FILE* f = fopen(path, "wb"); float box[6] = {a.x, a.y, a.z, a.x + n[0] * step, a.y + n[1] * step, a.z + n[2] * step}; fwrite(n, 4, 3, f); fwrite(box, 4, 6, f); fwrite(o.data(), 1, o.size(), f); fclose(f); printf("  beams %d x %d x %d\n", n[0], n[1], n[2]);
    }
    void sees(FILE* f, int r, int rays) const {  // rooms a ray from this room passes through before it hits something
        const Room& R = rooms[r]; vector<int> n(rooms.size(), 0);
#pragma omp parallel
        { vector<int> m(rooms.size(), 0);
#pragma omp for schedule(dynamic, 64)
            for (int i = 0; i < rays; i++) { Dice q{uint32_t(i * 7919 + r * 7907 + 3) | 1}; for (int k = 0; k < 5; k++) q(); V o = R.lo + V(q(), q(), q()) * (R.hi - R.lo), d; float c = (2 * q() - 1) * (i & 1 ? .25f : 1.f), a = q() * 2 * PI, s = std::sqrt(1 - c * c); d = V(std::cos(a) * s, std::sin(a) * s, c); float far = 26000; int hit = S.tree.hit(o, d, far), last = -1; for (float t = 0; t < far; t += 40) { int k = room(o + d * t); if (k >= 0 && k != last) m[k]++, last = k; }
                if (hit >= 0) for (size_t k = 0; k < ends.size(); k++) if (S.solid[hit] < int(ends[k])) { if (int(k) != last) m[k]++; break; } }  // the outside of a house belongs to it as well
#pragma omp critical
            for (size_t k = 0; k < m.size(); k++) n[k] += m[k]; }
        for (size_t k = 0; k < n.size(); k++) if (n[k] > rays / 40000 || int(k) == r) fprintf(f, "%zu ", k); fprintf(f, "\n");
    }
};
// Everything that stands in the way of light: the walls, our own pieces, and the scanned ones in a simple version (Bench/web/scans.py cuts them; without it in full).
inline void set_scene(Scene& S, const vector<Shell>& shells, vector<size_t>& ends) {
    S.ready(); S.book(); for (auto& s : shells) S.add(s), ends.push_back(S.t.size()); std::map<string, Kit> have; int n = 0, m = 0, none = 0;
    for (auto& s : spots) { bool scan = S.scanbook.count(s.piece) > 0; auto it = have.find(s.piece); if (it == have.end()) { it = have.emplace(s.piece, Kit(1)).first; vector<string> from; if (scan) from = {"Saved/Web/slim/" + s.piece + "_1.kit", "Saved/World/scan/" + s.piece + ".kit"}; else for (int l : {1, 2, 0}) from.push_back("Saved/Kit/" + s.piece + "_" + std::to_string(l) + ".kit"); for (auto& f : from) if (Scene::load(f, it->second)) break; }
        if (it->second.v.empty()) { none++; continue; } if (scan) S.add_scan(s.piece, it->second, s.at), m++; else S.add(it->second, s.at, false), n++; }
    printf("  %d pieces and %d scanned ones cast shadows, %d are not there yet\n", n, m, none); S.close();
}
inline void bake(const vector<Shell>& shells, int part, int spp, int pspp, float step, bool only) {
    double t0 = omp_get_wtime(); Scene S; vector<size_t> ends; set_scene(S, shells, ends); Baker B(S); B.ends = ends; printf("  ready %.0fs\n", omp_get_wtime() - t0); fflush(stdout);
    B.beams("Saved/World/web/beams.bin", 60); if (only) return;
    if (const char* names = getenv("ROOMS")) {  // after a small change: only the light maps of these rooms, e.g. ROOMS=Terrace,Chapel
        string all = string(",") + names + ","; for (size_t r = 0; r < rooms.size(); r++) if (all.find("," + rooms[r].name + ",") != string::npos) { B.map(shells[r], int(r), part, spp); printf("  %s %d %.0fs\n", rooms[r].name.c_str(), shells[r].size / part, omp_get_wtime() - t0); fflush(stdout); } return; }
    FILE* f = fopen("Saved/World/web/sees.txt", "wb"); for (size_t r = 0; r < rooms.size(); r++) B.sees(f, int(r), 160000); fclose(f); printf("  who sees whom %.0fs\n", omp_get_wtime() - t0); fflush(stdout);
    f = fopen("Saved/World/web/probes.tmp", "wb"); int h[2] = {0x424F5250, int(rooms.size())}; fwrite(h, 4, 2, f); for (size_t r = 0; r < rooms.size(); r++) B.probes(f, int(r), pspp, step); fclose(f); rename("Saved/World/web/probes.tmp", "Saved/World/web/probes.bin"); printf("  probes %.0fs\n", omp_get_wtime() - t0); fflush(stdout);
    for (size_t r = 0; r < rooms.size(); r++) { B.map(shells[r], int(r), part, spp); printf("  %s %d %.0fs\n", rooms[r].name.c_str(), shells[r].size / part, omp_get_wtime() - t0); fflush(stdout); }
}
// The fine light for the game. Whatever is there already stays (delete Saved/World/light after a change of the level): a long run can be stopped and started again.
inline void light(const vector<Shell>& shells, int spp, int pspp, float step, int mspp) {
    double t0 = omp_get_wtime(); Scene S; vector<size_t> ends; set_scene(S, shells, ends); Baker B(S); B.ends = ends; const string to = "Saved/World/light/"; auto there = [&](const string& n) { FILE* f = fopen((to + n).c_str(), "rb"); if (f) fclose(f); return f != nullptr; }; auto say = [&](const string& n) { printf("  %s %.0fs\n", n.c_str(), omp_get_wtime() - t0); fflush(stdout); }; say("ready");
    const char* names = getenv("ROOMS"); string all = names ? string(",") + names + "," : ""; auto want = [&](size_t r) { return !names || all.find("," + rooms[r].name + ",") != string::npos; }; const int N = 128;
    for (size_t r = 0; r < rooms.size(); r++) if (want(r) && !there(rooms[r].name + ".air")) { FILE* f = fopen((to + "t.tmp").c_str(), "wb"); B.probes(f, int(r), pspp, step); fclose(f); rename((to + "t.tmp").c_str(), (to + rooms[r].name + ".air").c_str()); } say("probes");
    for (size_t r = 0; r < rooms.size(); r++) if (want(r) && !there(rooms[r].name + ".ball")) { FILE* f = fopen((to + "t.tmp").c_str(), "wb"); fwrite(&N, 4, 1, f); B.mirrors(f, int(r), N, mspp); fclose(f); rename((to + "t.tmp").c_str(), (to + rooms[r].name + ".ball").c_str()); } say("mirrors");
    for (size_t r = 0; r < rooms.size(); r++) if (want(r) && !there(rooms[r].name + ".l16")) { B.map(shells[r], int(r), 1, spp, true); say(rooms[r].name + " " + std::to_string(shells[r].size)); }
}
// Which faces of the walls look the wrong way? Whoever stands in a room must only ever see the fronts of faces: an engine shows nothing
// of a face that looks away, and a light map calculated for it is the light behind the wall. The eyes are those of a person standing on the floor, room by room.
inline int faces(const vector<Shell>& shells) {
    Scene S; S.ready(); S.book(); vector<array<int, 2>> who; for (size_t r = 0; r < shells.size(); r++) { size_t n = S.t.size(); S.add(shells[r]); for (size_t k = n; k < S.t.size(); k++) who.push_back({int(r), int(k - n)}); } S.close(); int bad = 0;
    for (size_t r = 0; r < shells.size(); r++) { const Room& R = rooms[r]; const int N = 3600, M = 24; std::map<array<int, 2>, array<float, 5>> by; int seen = 0;
#pragma omp parallel for schedule(dynamic, 64)
        for (int i = 0; i < N; i++) { Dice q{uint32_t(i * 7919 + r * 104729 + 11) | 1}; for (int k = 0; k < 5; k++) q(); V o = R.lo + V(q(), q(), 0) * (R.hi - R.lo) + V(0, 0, 150); { float far = 400; int n = S.tree.hit(o, V(0, 0, -1), far); if (n < 0) continue; const Tri& t = S.t[S.solid[n]]; if (cross(S.p[t[2]] - S.p[t[0]], S.p[t[1]] - S.p[t[0]]).z <= 0) continue; o.z -= far - 5; float up = 165; if (S.tree.hit(o, V(0, 0, 1), up) >= 0) continue; o.z += 160; bool tight = false; for (int k = 0; k < 8 && !tight; k++) { float near_ = 24; tight = S.tree.hit(o, V(std::cos(k * PI / 4), std::sin(k * PI / 4), 0), near_) >= 0; } if (tight) continue; }  // inside a pillar nobody looks out
            array<int, 2> hit[M]; V at[M]; float far_[M]; int back = 0, all = 0;
            for (int k = 0; k < M; k++) { float z = 2 * q() - 1, a = 2 * PI * q(), s = std::sqrt(1 - z * z); V d(std::cos(a) * s, std::sin(a) * s, z); float far = 60000; int n = S.tree.hit(o, d, far); hit[k] = {-1, -1}; if (n < 0) continue; const Tri& t = S.t[S.solid[n]]; all++; if (dot(cross(S.p[t[2]] - S.p[t[0]], S.p[t[1]] - S.p[t[0]]), d) <= 0) continue; back++; auto w = who[S.solid[n]]; hit[k] = {w[0], shells[w[0]].t[w[1]][3]}; at[k] = o + d * far; far_[k] = far; }
            if (back * 5 > all * 4) continue;  // inside a wall
#pragma omp critical
            { seen += all; for (int k = 0; k < M; k++) if (hit[k][0] >= 0) { auto& b = by[hit[k]]; b[0]++; b[1] = at[k].x; b[2] = at[k].y; b[3] = at[k].z; b[4] = far_[k]; } } }
        for (auto& [w, b] : by) if (b[0] * 20000 > seen) { bad++; printf("  from %-12s %-12s of %-12s %6.3f%% of the view, one at %.0f %.0f %.0f\n", R.name.c_str(), SURF[w[1]].name, rooms[w[0]].name.c_str(), b[0] * 100 / max(1, seen), b[1], b[2], b[3]); } }
    printf("%d kinds of faces look the wrong way\n", bad); return bad > 0;
}
