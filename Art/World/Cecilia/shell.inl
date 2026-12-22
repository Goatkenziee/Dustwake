// shell.inl: walls, floors and vaults. Every surface is a panel: a grid laid over two directions, with convex shapes cut out of it.
// Each panel gets its own place in the room's light map, so the bake has no stretched or shared corners.
#pragma once
#include <unordered_map>
struct Corner { V p, n; float c[4], u, v, s, t; };  // colour: wear, grime, wet, shade. u,v metres. s,t place in the light map
typedef vector<P2> Poly;
inline float area(const Poly& p) { float a = 0; for (size_t i = 0; i < p.size(); i++) a += turnof(p[i], p[(i + 1) % p.size()]); return a * .5f; }
inline Poly clip(const Poly& p, P2 a, P2 b) {  // keeps what lies left of a > b
    Poly o; size_t n = p.size(); for (size_t i = 0; i < n; i++) { P2 q = p[i], r = p[(i + 1) % n]; float d = turnof(b - a, q - a), e = turnof(b - a, r - a); if (d >= 0) o.push_back(q); if ((d > 0 && e < 0) || (d < 0 && e > 0)) o.push_back(q + (r - q) * (d / (d - e))); } return o;
}
inline vector<Poly> without(const Poly& cell, const Poly& hole) {  // hole convex, anticlockwise
    P2 l{1e9f, 1e9f}, h{-1e9f, -1e9f}, L = l, H = h; for (auto& q : cell) l = {min(l.x, q.x), min(l.y, q.y)}, h = {max(h.x, q.x), max(h.y, q.y)}; for (auto& q : hole) L = {min(L.x, q.x), min(L.y, q.y)}, H = {max(H.x, q.x), max(H.y, q.y)};
    if (h.x <= L.x + .01f || h.y <= L.y + .01f || l.x >= H.x - .01f || l.y >= H.y - .01f) return {cell}; vector<Poly> o; Poly rest = cell; bool cut = false;
    for (size_t i = 0; i < hole.size() && rest.size() > 2; i++) { P2 a = hole[i], b = hole[(i + 1) % hole.size()]; Poly q = clip(rest, b, a); if (q.size() > 2 && area(q) > .02f) o.push_back(q); rest = clip(rest, a, b); if (rest.size() > 2 && area(rest) < .02f) rest.clear(); cut = true; }
    if (rest.size() < 3 && cut) { float s = 0; for (auto& q : o) s += area(q); if (s > area(cell) * .999f) return {cell}; } return o;
}
inline Poly within(Poly p, const Poly& hole) { for (size_t i = 0; i < hole.size() && p.size() > 2; i++) p = clip(p, hole[i], hole[(i + 1) % hole.size()]); return p.size() > 2 && area(p) > .02f ? p : Poly(); }
inline float fbm(V p) { return Noise(p) * .55f + Noise(p * 2.07f + V(17, 5, 9)) * .29f + Noise(p * 4.3f + V(3, 31, 7)) * .16f; }  // about -0.6..0.6

struct Shell {
    string name; float texel; vector<Corner> v; vector<array<int, 4>> t; vector<P2> chart, home; vector<char> spun; vector<int> of; std::unordered_map<uint64_t, int> seen; int size = 0, layer = 0;
    Shell(string n, float texel_cm) : name(n), texel(texel_cm) {}
    int sheet(float w, float h) { chart.push_back({w, h}); return int(chart.size()) - 1; }
    int put(int slot, int ch, V p, V n, const float* c, float u, float w, float s, float q) {
        uint64_t k = uint64_t(ch) << 50 ^ uint64_t(slot) << 44 ^ uint64_t(layer & 63) << 38 ^ uint64_t(int(s * 5 + 40.5f) & 0x7ffff) << 19 ^ uint64_t(int(q * 5 + 40.5f) & 0x7ffff); auto it = seen.find(k);
        if (it != seen.end() && len2(v[it->second].p - p) < .01f && dot(v[it->second].n, n) > .98f) return it->second;
        Corner x; x.p = p; x.n = n; for (int i = 0; i < 4; i++) x.c[i] = sat(c[i]); x.u = u * .01f; x.v = w * .01f; x.s = s; x.t = q; v.push_back(x); of.push_back(ch); return seen[k] = int(v.size()) - 1;
    }
    void tri(int a, int b, int c, int slot) { V g = cross(v[c].p - v[a].p, v[b].p - v[a].p); if (len2(g) < 1e-4f) return; if (dot(g, v[a].n + v[b].n + v[c].n) < 0) std::swap(b, c); t.push_back({a, b, c, slot}); }
    void quad(int a, int b, int c, int d, int slot) { if (len2(v[a].p - v[c].p) <= len2(v[b].p - v[d].p)) { tri(a, b, c, slot); tri(a, c, d, slot); } else { tri(a, b, d, slot); tri(b, c, d, slot); } }

    typedef function<void(float, float, V&, V&)> Place; typedef function<int(float, float)> Which; typedef function<void(V, V, float*)> Stain; typedef function<P2(float, float)> Map;
    static vector<float> lines(vector<float> must, float step) { std::sort(must.begin(), must.end()); vector<float> o; for (size_t i = 0; i < must.size(); i++) { if (o.size() && must[i] - o.back() < .5f) continue; if (o.size()) { float a = o.back(), l = must[i] - a; int n = max(1, int(std::ceil(l / step - .15f))); for (int k = 1; k < n; k++) o.push_back(a + l * k / n); } o.push_back(must[i]); } return o; }
    void panel(int ch, const vector<float>& U, const vector<float>& W, const vector<Poly>& holes, const Place& place, const Which& slot, const Stain& stain, const Map& uv, const Poly* only = nullptr) {
        for (size_t i = 0; i + 1 < U.size(); i++) for (size_t j = 0; j + 1 < W.size(); j++) {
            float a = U[i], b = U[i + 1], c = W[j], d = W[j + 1]; int s = slot((a + b) / 2, (c + d) / 2); if (s < 0) continue; vector<Poly> parts = {{{a, c}, {b, c}, {b, d}, {a, d}}};
            for (auto& h : holes) { vector<Poly> n; for (auto& p : parts) for (auto& q : without(p, h)) n.push_back(q); parts = n; }
            if (only) { vector<Poly> n; for (auto& p : parts) { Poly q = within(p, *only); if (q.size()) n.push_back(q); } parts = n; }
            for (auto& p : parts) { vector<int> id; for (auto& q : p) { V P, N; place(q.x, q.y, P, N); float col[4] = {0, 0, 0, 0}; stain(P, N, col); P2 m = uv(q.x, q.y); id.push_back(put(s, ch, P, N, col, m.x, m.y, q.x - U[0], q.y - W[0])); } if (id.size() == 4) quad(id[0], id[1], id[2], id[3], s); else for (size_t k = 1; k + 1 < id.size(); k++) tri(id[0], id[k], id[k + 1], s); }
        }
    }
    // A moulding from a to b on a wall. profile: distance from the wall, height; normals are smoothed where it turns gently.
    void strip(int slot, V a, V b, V out, const vector<P2>& profile, const Stain& stain, float s0, float t0, int ch, float step = 100) {
        V along = unit(b - a), up(0, 0, 1); float L = len(b - a); if (L < 1) return; int n = max(1, int(L / step + .5f)); vector<float> run = {0}; for (size_t i = 1; i < profile.size(); i++) run.push_back(run.back() + len(profile[i] - profile[i - 1])); layer++;
        auto N = [&](size_t i) { P2 d = unit(profile[i + 1] - profile[i]); return P2{-d.y, d.x}; };
        for (size_t i = 0; i + 1 < profile.size(); i++) { P2 m = N(i), p0 = m, p1 = m; if (i && dot(N(i - 1), m) > .6f) p0 = unit(m + N(i - 1)); if (i + 2 < profile.size() && dot(N(i + 1), m) > .6f) p1 = unit(m + N(i + 1));
            for (int k = 0; k < n; k++) { int id[4]; for (int c = 0; c < 4; c++) { bool e = c == 1 || c == 2, f = c > 1; float x = L * (k + e) / n; P2 q = profile[i + f], w = f ? p1 : p0; V P = a + along * x + out * q.x + up * q.y, M = out * w.x + up * w.y; float col[4] = {0, 0, 0, 0}; stain(P, M, col); Corner z; z.p = P; z.n = M; for (int g = 0; g < 4; g++) z.c[g] = sat(col[g]); z.u = x * .01f; z.v = run[i + f] * .01f; z.s = s0 + x; z.t = t0 + q.y; id[c] = int(v.size()); v.push_back(z); of.push_back(ch); } quad(id[0], id[1], id[2], id[3], slot); } }
        for (int e = 0; e < 2; e++) { V o = e ? b : a, M = e ? along : -along; int k = int(v.size()); for (size_t i = 0; i < profile.size(); i++) { float col[4] = {0, .3f, 0, 0}; Corner z; z.p = o + out * profile[i].x + up * profile[i].y; z.n = M; for (int g = 0; g < 4; g++) z.c[g] = col[g]; z.u = profile[i].x * .01f; z.v = profile[i].y * .01f; z.s = s0 + (e ? L : 0); z.t = t0 + profile[i].y; v.push_back(z); of.push_back(ch); } for (size_t i = 1; i + 1 < profile.size(); i++) tri(k, k + int(i), k + int(i) + 1, slot); }
    }
    // Everything between two outlines of the same length, point by point. For reveals, chamfers, ribs.
    void between(int slot, const vector<V>& a, const vector<V>& b, const vector<V>& na, const vector<V>& nb, const Stain& stain, float wide, bool soft = false) {
        float L = 0; vector<float> run = {0}; for (size_t i = 1; i < a.size(); i++) run.push_back(L += len(a[i] - a[i - 1])); int ch = sheet(L, wide); layer++;
        for (size_t i = 0; i + 1 < a.size(); i++) { if (len(a[i + 1] - a[i]) < .05f) continue; int id[4]; V P[4] = {a[i], a[i + 1], b[i + 1], b[i]}, N[4] = {na[i], soft ? na[i + 1] : na[i], soft ? nb[i + 1] : nb[i], nb[i]}; float S[4] = {run[i], run[i + 1], run[i + 1], run[i]}, Q[4] = {0, 0, wide, wide}; for (int c = 0; c < 4; c++) { float col[4] = {0, 0, 0, 0}; stain(P[c], N[c], col); Corner z; z.p = P[c]; z.n = N[c]; for (int g = 0; g < 4; g++) z.c[g] = sat(col[g]); z.u = S[c] * .01f; z.v = Q[c] * .01f; z.s = S[c]; z.t = Q[c]; id[c] = int(v.size()); v.push_back(z); of.push_back(ch); } quad(id[0], id[1], id[2], id[3], slot); }
    }
    void pack() {  // rectangles on shelves, tallest first, in the smallest square that holds them
        int n = int(chart.size()); vector<int> o(n); home.assign(n, {}); spun.assign(n, 0); vector<int> W(n), H(n); vector<char> turn(n, 0); double sum = 0; for (int i = 0; i < n; i++) { o[i] = i; int a = int(std::ceil(chart[i].x / texel)) + 5, b = int(std::ceil(chart[i].y / texel)) + 5; if (b > a) { std::swap(a, b); turn[i] = 1; } W[i] = a; H[i] = b; sum += double(a) * b; }
        std::sort(o.begin(), o.end(), [&](int a, int b) { return H[a] != H[b] ? H[a] > H[b] : W[a] > W[b]; }); size = max(32, int(std::sqrt(sum) * .98) / 4 * 4);
        for (;; size += max(4, size / 64 * 4)) {
            struct Free { int x, y, w, h; }; vector<Free> f = {{0, 0, size, size}}; bool ok = true;  // guillotine: best short side
            for (int i : o) { int best = -1, bs = 1 << 30; bool flip = false; for (size_t k = 0; k < f.size(); k++) for (int r = 0; r < 2; r++) { int a = r ? H[i] : W[i], b = r ? W[i] : H[i]; if (a > f[k].w || b > f[k].h) continue; int s = min(f[k].w - a, f[k].h - b); if (s < bs) bs = s, best = int(k), flip = r; } if (best < 0) { ok = false; break; }
                Free q = f[best]; f.erase(f.begin() + best); int a = flip ? H[i] : W[i], b = flip ? W[i] : H[i]; home[i] = {q.x + 2.5f, q.y + 2.5f}; spun[i] = turn[i] ^ char(flip); if (q.w - a > q.h - b) { f.push_back({q.x + a, q.y, q.w - a, q.h}); f.push_back({q.x, q.y + b, a, q.h - b}); } else { f.push_back({q.x, q.y + b, q.w, q.h - b}); f.push_back({q.x + a, q.y, q.w - a, b}); } }
            if (ok) break;
        }
        for (size_t i = 0; i < v.size(); i++) { P2 h = home[of[i]]; bool r = spun[of[i]]; float s = clampf(v[i].s, 0, chart[of[i]].x) / texel, q = clampf(v[i].t, 0, chart[of[i]].y) / texel; v[i].s = (h.x + (r ? q : s)) / size; v[i].t = (h.y + (r ? s : q)) / size; }
    }
    void save() {
        pack(); FILE* f = fopen(("Saved/World/shell/" + name + ".room").c_str(), "wb"); int h[4] = {0x4D4F4F52, int(v.size()), int(t.size()), size}; fwrite(h, 4, 4, f); fwrite(v.data(), sizeof(Corner), v.size(), f); fwrite(t.data(), 16, t.size(), f); fclose(f);
    }
};
static_assert(sizeof(Corner) == 56, "the file holds 56 bytes per corner");
