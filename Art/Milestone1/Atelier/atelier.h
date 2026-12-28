// Atelier: the offline modelling workshop behind DUSTWAKE's characters, guns and machines.
// Hard parts are sculpted as distance fields (every edge is genuinely rounded), clothing is draped with a real cloth
// solver, and both are reduced to game meshes that keep the sculpt's own normals. No engine code, no third-party code.
// Space: Unreal component space in centimetres. +X is the character's left, +Y is forward, +Z is up.
#pragma once
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <omp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <queue>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
using std::array; using std::function; using std::max; using std::min; using std::string; using std::vector;

// ------------------------------------------------------------------------------------------------ vectors
struct V {
    float x = 0, y = 0, z = 0;
    V() {}
    explicit V(float a) : x(a), y(a), z(a) {}
    V(float a, float b, float c) : x(a), y(b), z(c) {}
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
};
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator-(V a) { return {-a.x, -a.y, -a.z}; }
inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V operator*(float s, V a) { return a * s; }
inline V operator/(V a, float s) { return a * (1.f / s); }
inline V operator/(V a, V b) { return {a.x / b.x, a.y / b.y, a.z / b.z}; }
inline V& operator+=(V& a, V b) { a = a + b; return a; }
inline V& operator-=(V& a, V b) { a = a - b; return a; }
inline V& operator*=(V& a, float s) { a = a * s; return a; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len2(V a) { return dot(a, a); }
inline float len(V a) { return std::sqrt(dot(a, a)); }
inline float len(float a, float b) { return std::sqrt(a * a + b * b); }
inline V unit(V a) { float l = len(a); return l > 1e-12f ? a / l : V(0, 0, 1); }
inline V mn(V a, V b) { return {min(a.x, b.x), min(a.y, b.y), min(a.z, b.z)}; }
inline V mx(V a, V b) { return {max(a.x, b.x), max(a.y, b.y), max(a.z, b.z)}; }
inline V ab(V a) { return {std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)}; }
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float sat(float v) { return clampf(v, 0, 1); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline V mix(V a, V b, float t) { return a + (b - a) * t; }
inline float ease(float a, float b, float v) { float t = sat((v - a) / (b - a)); return t * t * (3 - 2 * t); }
const float PI = 3.14159265f;
struct Pose {  // rows of m are the local axes
    V m[3] = {V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)}, t;
    V in(V p) const { p = p - t; return {dot(m[0], p), dot(m[1], p), dot(m[2], p)}; }
    V out(V q) const { return m[0] * q.x + m[1] * q.y + m[2] * q.z + t; }
    V dir(V q) const { return m[0] * q.x + m[1] * q.y + m[2] * q.z; }
};
inline Pose aim(V at, V z, V x) {  // local z along z, local x as near x as possible
    Pose r; r.t = at; r.m[2] = unit(z); r.m[1] = unit(cross(r.m[2], x)); r.m[0] = cross(r.m[1], r.m[2]); return r;
}
inline Pose turn(V at, float yaw, float pitch = 0, float roll = 0) {  // degrees; yaw about z, pitch about local x, roll about local y
    float a = yaw * PI / 180, b = pitch * PI / 180, c = roll * PI / 180;
    V X(std::cos(a), std::sin(a), 0), Y(-std::sin(a), std::cos(a), 0), Z(0, 0, 1);
    V Y2 = Y * std::cos(b) + Z * std::sin(b), Z2 = Z * std::cos(b) - Y * std::sin(b);
    Pose r; r.t = at; r.m[1] = Y2; r.m[0] = X * std::cos(c) - Z2 * std::sin(c); r.m[2] = Z2 * std::cos(c) + X * std::sin(c); return r;
}

// ------------------------------------------------------------------------------------------------ distance fields
inline float Sph(V p, float r) { return len(p) - r; }
inline float Ell(V p, V r) { float a = len(p / r), b = len(p / (r * r)); return b > 1e-7f ? a * (a - 1) / b : -min(r.x, min(r.y, r.z)); }
inline float Box(V p, V b, float r) { V q = ab(p) - b + V(r); return len(mx(q, V(0.f))) + min(max(q.x, max(q.y, q.z)), 0.f) - r; }
inline float Box2(float x, float y, float bx, float by, float r) { x = std::fabs(x) - bx + r; y = std::fabs(y) - by + r; return len(max(x, 0.f), max(y, 0.f)) + min(max(x, y), 0.f) - r; }
inline float Ext(float d2, float z, float h, float r) { float a = d2 + r, b = std::fabs(z) - h + r; return min(max(a, b), 0.f) + len(max(a, 0.f), max(b, 0.f)) - r; }
inline float Cyl(V p, float h, float r, float e) { return Ext(len(p.x, p.y) - r, p.z, h, e); }  // axis z
inline float Tor(V p, float R, float r) { return len(len(p.x, p.y) - R, p.z) - r; }
inline float Cap(V p, V a, V b, float r) { V q = p - a, d = b - a; return len(q - d * sat(dot(q, d) / dot(d, d))) - r; }
inline float Taper(V p, V a, V b, float ra, float rb) { V q = p - a, d = b - a; float h = sat(dot(q, d) / dot(d, d)); return len(q - d * h) - mix(ra, rb, h); }
inline float U(float a, float b) { return min(a, b); }
inline float I(float a, float b) { return max(a, b); }
inline float D(float a, float b) { return max(a, -b); }
inline float Us(float a, float b, float k) { float h = max(k - std::fabs(a - b), 0.f) / k; return min(a, b) - h * h * k * .25f; }
inline float Is(float a, float b, float k) { return -Us(-a, -b, k); }
inline float Ds(float a, float b, float k) { return Is(a, -b, k); }
inline float Groove(float a, float b, float deep, float half) { return max(a, min(a + deep, half - std::fabs(b))); }
inline float Ridge(float a, float b, float high, float half) { return min(a, max(a - high, std::fabs(b) - half)); }
inline float Rep(float x, float step, int lo, int hi) { return x - step * clampf(std::round(x / step), float(lo), float(hi)); }
inline V Around(V p, int n, float off = 0) {  // folds rotation about z into one sector centred on +x
    float a = std::atan2(p.y, p.x) - off, s = 2 * PI / n; a -= s * std::round(a / s); float r = len(p.x, p.y);
    return {r * std::cos(a), r * std::sin(a), p.z};
}
inline float Poly2(float x, float y, const vector<V>& c) {  // exact signed distance to a closed outline in x,y
    float d = 1e18f; bool in = false; size_t n = c.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        float ex = c[j].x - c[i].x, ey = c[j].y - c[i].y, wx = x - c[i].x, wy = y - c[i].y, h = clampf((wx * ex + wy * ey) / max(ex * ex + ey * ey, 1e-9f), 0, 1), bx = wx - ex * h, by = wy - ey * h; d = min(d, bx * bx + by * by);
        bool a = y >= c[i].y, b = y < c[j].y, g = ex * wy > ey * wx; if ((a && b && g) || (!a && !b && !g)) in = !in;
    }
    return in ? -std::sqrt(d) : std::sqrt(d);
}
inline float Curve(V p, const vector<V>& c, float r, float* along = nullptr) {
    float best = 1e9f, l = 0, at = 0;
    for (size_t i = 0; i + 1 < c.size(); i++) {
        V q = p - c[i], d = c[i + 1] - c[i]; float h = sat(dot(q, d) / dot(d, d)), k = len2(q - d * h), s = len(d);
        if (k < best) { best = k; at = l + h * s; }
        l += s;
    }
    if (along) *along = at;
    return std::sqrt(best) - r;
}
inline vector<V> Spline(const vector<V>& k, int steps) {
    vector<V> o;
    for (size_t i = 0; i + 1 < k.size(); i++) {
        V a = k[i ? i - 1 : 0], b = k[i], c = k[i + 1], d = k[min(i + 2, k.size() - 1)];
        for (int s = 0; s < steps; s++) {
            float t = float(s) / steps, t2 = t * t, t3 = t2 * t;
            o.push_back((b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * t2 + (b * 3.f - a - c * 3.f + d) * t3) * .5f);
        }
    }
    o.push_back(k.back());
    return o;
}
inline float Hash(int x, int y, int z) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return float((h ^ (h >> 16)) & 0xffffff) / 16777215.f; }
inline float Noise(V p) {  // -1..1
    int i = int(std::floor(p.x)), j = int(std::floor(p.y)), k = int(std::floor(p.z)); V f(p.x - i, p.y - j, p.z - k), u = f * f * (V(3.f) - f * 2.f); float o = 0;
    for (int c = 0; c < 8; c++) o += Hash(i + (c & 1), j + (c >> 1 & 1), k + (c >> 2)) * (c & 1 ? u.x : 1 - u.x) * (c >> 1 & 1 ? u.y : 1 - u.y) * (c >> 2 ? u.z : 1 - u.z);
    return o * 2 - 1;
}
typedef function<float(V)> Fn;
inline V Grad(const Fn& f, V p, float e) {
    float a = f(p + V(e, -e, -e)), b = f(p + V(-e, -e, e)), c = f(p + V(-e, e, -e)), d = f(p + V(e, e, e));
    return V(a - b - c + d, -a - b + c + d, -a + b - c + d) / (4 * e);
}

// ------------------------------------------------------------------------------------------------ meshes
typedef array<int, 3> Tri;
struct Mesh {
    vector<V> p, n;
    vector<Tri> t;
    void face_normals() {  // area weighted
        n.assign(p.size(), V());
        for (auto& f : t) { V c = cross(p[f[2]] - p[f[0]], p[f[1]] - p[f[0]]); for (int k : f) n[k] += c; }
        for (auto& v : n) v = unit(v);
    }
    void add(const Mesh& o) { int b = int(p.size()); p.insert(p.end(), o.p.begin(), o.p.end()); n.insert(n.end(), o.n.begin(), o.n.end()); for (auto f : o.t) t.push_back({f[0] + b, f[1] + b, f[2] + b}); }
    void tidy() {
        vector<int> id(p.size(), -1); Mesh o; bool N = n.size() == p.size();
        for (auto f : t) { for (int& k : f) { if (id[k] < 0) { id[k] = int(o.p.size()); o.p.push_back(p[k]); if (N) o.n.push_back(n[k]); } k = id[k]; } o.t.push_back(f); }
        *this = std::move(o);
    }
};
// Unreal's front faces are clockwise: outward = (c-a) x (b-a). Every mesh here follows that.
inline V out(const Mesh& m, const Tri& f) { return cross(m.p[f[2]] - m.p[f[0]], m.p[f[1]] - m.p[f[0]]); }

// Dual contouring. Corners are placed from the field's own normals, so flat faces stay flat and bevels stay clean.
inline Mesh carve(const Fn& f, V lo, V hi, float h, float lipschitz = 1.35f) {
    const int B = 8; int nb[3]; for (int a = 0; a < 3; a++) nb[a] = int(std::ceil((hi[a] - lo[a]) / (h * B))) + 1;
    int total = nb[0] * nb[1] * nb[2]; vector<int> live;
    { vector<uint8_t> on(total);
#pragma omp parallel for schedule(dynamic, 64)
      for (int b = 0; b < total; b++) { V c(lo.x + (b % nb[0] + .5f) * B * h, lo.y + (b / nb[0] % nb[1] + .5f) * B * h, lo.z + (b / nb[0] / nb[1] + .5f) * B * h); on[b] = std::fabs(f(c)) < .8661f * B * h * lipschitz; }
      for (int b = 0; b < total; b++) if (on[b]) live.push_back(b); }
    struct Out { vector<std::pair<int64_t, V>> v; vector<array<int64_t, 4>> q; };
    vector<Out> outs(live.size()); const int64_t K = 1 << 20;
    auto key = [&](int x, int y, int z) { return ((int64_t(z) + 8) * K + (int64_t(y) + 8)) * K + (int64_t(x) + 8); };
#pragma omp parallel
    { vector<float> g((B + 1) * (B + 1) * (B + 1));
#pragma omp for schedule(dynamic, 4)
      for (int li = 0; li < int(live.size()); li++) {
          int b = live[li], ox = b % nb[0] * B, oy = b / nb[0] % nb[1] * B, oz = b / nb[0] / nb[1] * B; Out& o = outs[li];
          auto at = [&](int i, int j, int k) { return V(lo.x + (ox + i) * h, lo.y + (oy + j) * h, lo.z + (oz + k) * h); };
          auto G = [&](int i, int j, int k) -> float& { return g[(k * (B + 1) + j) * (B + 1) + i]; };
          for (int k = 0; k <= B; k++) for (int j = 0; j <= B; j++) for (int i = 0; i <= B; i++) { float d = f(at(i, j, k)); G(i, j, k) = d == 0 ? 1e-7f : d; }
          for (int k = 0; k < B; k++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) {
              V cut[12], nor[12]; int n = 0; V mid;
              for (int a = 0; a < 3; a++) for (int c = 0; c < 4; c++) {
                  int s[3], e[3]; int u = (a + 1) % 3, w = (a + 2) % 3; s[a] = 0; s[u] = c & 1; s[w] = c >> 1; e[a] = 1; e[u] = s[u]; e[w] = s[w];
                  float p = G(i + s[0], j + s[1], k + s[2]), q = G(i + e[0], j + e[1], k + e[2]); if ((p < 0) == (q < 0)) continue;
                  V A = at(i + s[0], j + s[1], k + s[2]), E = at(i + e[0], j + e[1], k + e[2]); float t = p / (p - q);
                  for (int it = 0; it < 2; it++) { V m = mix(A, E, t); float d = f(m); if (d == 0) break; if ((d < 0) == (p < 0)) { A = m; p = d; } else { E = m; q = d; } t = p / (p - q); }
                  cut[n] = mix(A, E, t); mid += cut[n++];
              }
              if (!n) continue;
              mid = mid / float(n);
              float a00 = .08f, a01 = 0, a02 = 0, a11 = .08f, a12 = 0, a22 = .08f; V r;
              for (int c = 0; c < n; c++) {
                  nor[c] = unit(Grad(f, cut[c], h * .12f)); V N = nor[c]; float d = dot(N, cut[c] - mid);
                  a00 += N.x * N.x; a01 += N.x * N.y; a02 += N.x * N.z; a11 += N.y * N.y; a12 += N.y * N.z; a22 += N.z * N.z; r += N * d;
              }
              float c00 = a11 * a22 - a12 * a12, c01 = a02 * a12 - a01 * a22, c02 = a01 * a12 - a02 * a11, det = a00 * c00 + a01 * c01 + a02 * c02;
              V x((c00 * r.x + c01 * r.y + c02 * r.z) / det, (c01 * r.x + (a00 * a22 - a02 * a02) * r.y + (a01 * a02 - a00 * a12) * r.z) / det, (c02 * r.x + (a01 * a02 - a00 * a12) * r.y + (a00 * a11 - a01 * a01) * r.z) / det);
              float reach = h * .75f; x = mn(mx(x, V(-reach)), V(reach)); o.v.push_back({key(ox + i, oy + j, oz + k), mid + x});
          }
          for (int k = 0; k < B; k++) for (int j = 0; j < B; j++) for (int i = 0; i < B; i++) for (int a = 0; a < 3; a++) {
              int e[3] = {i, j, k}; e[a]++; bool p = G(i, j, k) < 0, q = G(e[0], e[1], e[2]) < 0; if (p == q) continue;
              int c[3] = {ox + i, oy + j, oz + k}, u = (a + 1) % 3, w = (a + 2) % 3; auto cell = [&](int du, int dw) { int z[3] = {c[0], c[1], c[2]}; z[u] += du; z[w] += dw; return key(z[0], z[1], z[2]); };
              array<int64_t, 4> Q = {cell(-1, -1), cell(0, -1), cell(0, 0), cell(-1, 0)}; if (p) std::swap(Q[1], Q[3]); o.q.push_back(Q);
          }
      } }
    Mesh m; std::unordered_map<int64_t, int> id; size_t nv = 0, nq = 0; for (auto& o : outs) { nv += o.v.size(); nq += o.q.size(); }
    id.reserve(nv * 2); m.p.reserve(nv); m.t.reserve(nq * 2);
    for (auto& o : outs) for (auto& v : o.v) { id[v.first] = int(m.p.size()); m.p.push_back(v.second); }
    for (auto& o : outs) for (auto& q : o.q) {
        int k[4]; bool ok = true; for (int c = 0; c < 4; c++) { auto z = id.find(q[c]); if (z == id.end()) { ok = false; break; } k[c] = z->second; }
        if (!ok) continue;
        if (len2(m.p[k[0]] - m.p[k[2]]) < len2(m.p[k[1]] - m.p[k[3]])) { m.t.push_back({k[0], k[1], k[2]}); m.t.push_back({k[0], k[2], k[3]}); }
        else { m.t.push_back({k[0], k[1], k[3]}); m.t.push_back({k[1], k[2], k[3]}); }
    }
    return m;
}

// Quadric edge collapse down to a triangle budget (or until the surface would move more than `slack` cm).
struct Quad10 {
    double q[10] = {};
    void plane(double a, double b, double c, double d, double w) { double v[4] = {a, b, c, d}; int k = 0; for (int i = 0; i < 4; i++) for (int j = i; j < 4; j++) q[k++] += w * v[i] * v[j]; }
    void add(const Quad10& o) { for (int i = 0; i < 10; i++) q[i] += o.q[i]; }
    double at(double x, double y, double z) const { return q[0] * x * x + 2 * q[1] * x * y + 2 * q[2] * x * z + 2 * q[3] * x + q[4] * y * y + 2 * q[5] * y * z + 2 * q[6] * y + q[7] * z * z + 2 * q[8] * z + q[9]; }
    bool best(V& o) const {
        double a = q[0], b = q[1], c = q[2], d = q[4], e = q[5], f = q[7], A = d * f - e * e, B_ = c * e - b * f, C = b * e - c * d, det = a * A + b * B_ + c * C;
        if (std::fabs(det) < 1e-9 * max(1e-12, std::fabs(a * d * f))) return false;
        double r0 = -q[3], r1 = -q[6], r2 = -q[8];
        o = V(float((A * r0 + B_ * r1 + C * r2) / det), float((B_ * r0 + (a * f - c * c) * r1 + (b * c - a * e) * r2) / det), float((C * r0 + (b * c - a * e) * r1 + (a * d - b * b) * r2) / det)); return true;
    }
};
inline Mesh reduce(const Mesh& in, int budget, float slack = 1e9f, vector<int>* origin = nullptr) {
    Mesh m; m.p = in.p; m.t = in.t; int nv = int(m.p.size()), nt = int(m.t.size()), left = nt; vector<Quad10> Q(nv); vector<vector<int>> at(nv); vector<uint8_t> dead(nt), gone(nv); vector<int> stamp(nv);
    V o = nv ? m.p[0] : V(); for (auto& v : m.p) v = v - o;
    std::unordered_map<int64_t, int> edge; edge.reserve(nt * 2); auto ek = [](int a, int b) { if (a > b) std::swap(a, b); return int64_t(a) << 32 | uint32_t(b); };
    for (int i = 0; i < nt; i++) {
        auto& f = m.t[i]; V n = out(m, f); float ar = len(n); if (ar < 1e-12f) { dead[i] = 1; left--; continue; } n = n / ar; double d = -dot(n, m.p[f[0]]);
        for (int k = 0; k < 3; k++) { Q[f[k]].plane(n.x, n.y, n.z, d, ar); at[f[k]].push_back(i); edge[ek(f[k], f[(k + 1) % 3])]++; }
    }
    for (int i = 0; i < nt; i++) if (!dead[i]) for (int k = 0; k < 3; k++) { int a = m.t[i][k], b = m.t[i][(k + 1) % 3]; if (edge[ek(a, b)] != 1) continue; V e = m.p[b] - m.p[a], n = unit(cross(e, out(m, m.t[i]))); double d = -dot(n, m.p[a]), w = 8. * len2(e); Q[a].plane(n.x, n.y, n.z, d, w); Q[b].plane(n.x, n.y, n.z, d, w); }
    struct E { double c; int a, b, s; V p; bool operator<(const E& o) const { return c > o.c; } }; std::priority_queue<E> heap; double limit = slack < 1e8f ? double(slack) * slack : 1e30;
    auto push = [&](int a, int b) {
        Quad10 q = Q[a]; q.add(Q[b]); E e; e.a = a; e.b = b; e.s = stamp[a] + stamp[b]; V mid = (m.p[a] + m.p[b]) * .5f, x; double best = 1e30; auto tryp = [&](V p) { double c = q.at(p.x, p.y, p.z); if (c < best) { best = c; e.p = p; } };
        tryp(m.p[a]); tryp(m.p[b]); tryp(mid); if (q.best(x) && len2(x - mid) < 4 * len2(m.p[a] - m.p[b])) tryp(x);
        e.c = max(best, 0.) + 1e-7 * len2(m.p[a] - m.p[b]); heap.push(e);
    };
    for (auto& e : edge) push(int(e.first >> 32), int(e.first & 0xffffffff));
    vector<int> na, nb;
    auto ring = [&](int v, vector<int>& r) { r.clear(); for (int t : at[v]) if (!dead[t]) for (int k : m.t[t]) if (k != v) r.push_back(k); std::sort(r.begin(), r.end()); r.erase(std::unique(r.begin(), r.end()), r.end()); };
    auto weight = [&](int v) { double w = 0; for (int t : at[v]) if (!dead[t]) w += len(out(m, m.t[t])); return w; };
    while (left > budget && !heap.empty()) {
        E e = heap.top(); heap.pop(); if (gone[e.a] || gone[e.b] || e.s != stamp[e.a] + stamp[e.b]) continue;
        if (limit < 1e29 && e.c > limit * (weight(e.a) + weight(e.b))) break;
        ring(e.a, na); ring(e.b, nb); int common = 0; { size_t i = 0, j = 0; while (i < na.size() && j < nb.size()) { if (na[i] == nb[j]) { common++; i++; j++; } else if (na[i] < nb[j]) i++; else j++; } }
        int shared = 0; for (int t : at[e.a]) if (!dead[t]) { auto& f = m.t[t]; if (f[0] == e.b || f[1] == e.b || f[2] == e.b) shared++; } if (!shared || common != shared) continue;
        bool flip = false;
        for (int s = 0; s < 2 && !flip; s++) { int v = s ? e.b : e.a, w = s ? e.a : e.b; for (int t : at[v]) if (!dead[t]) { Tri f = m.t[t]; if (f[0] == w || f[1] == w || f[2] == w) continue; V n0 = out(m, f), P[3]; for (int k = 0; k < 3; k++) P[k] = f[k] == v ? e.p : m.p[f[k]]; V n1 = cross(P[2] - P[0], P[1] - P[0]); float l1 = len(n1); if (dot(n0, n1) < .25f * len(n0) * l1 || l1 < 1e-9f) { flip = true; break; } } }
        if (flip) continue;
        m.p[e.a] = e.p; Q[e.a].add(Q[e.b]); gone[e.b] = 1; stamp[e.a]++;
        for (int t : at[e.b]) if (!dead[t]) { auto& f = m.t[t]; if (f[0] == e.a || f[1] == e.a || f[2] == e.a) { dead[t] = 1; left--; continue; } for (int& k : f) if (k == e.b) k = e.a; at[e.a].push_back(t); }
        at[e.b].clear(); auto& L = at[e.a]; L.erase(std::remove_if(L.begin(), L.end(), [&](int t) { return dead[t]; }), L.end());
        ring(e.a, na); for (int v : na) push(e.a, v);
    }
    Mesh r; for (auto& v : m.p) v = v + o; r.p = m.p; for (int i = 0; i < nt; i++) if (!dead[i]) r.t.push_back(m.t[i]); r.tidy(); return r;
}

// ------------------------------------------------------------------------------------------------ ray tree
struct Tree {
    struct Node { V lo, hi; int a, b; };  // leaf: a = first, b = -count ; inner: a,b children
    vector<Node> nodes; vector<int> order; const vector<V>* p = nullptr; vector<Tri> t;
    void build(const vector<V>& P, const vector<Tri>& T) {
        p = &P; t = T; order.resize(T.size()); vector<V> c(T.size()); for (size_t i = 0; i < T.size(); i++) { order[i] = int(i); c[i] = (P[T[i][0]] + P[T[i][1]] + P[T[i][2]]) / 3; } nodes.clear(); nodes.reserve(T.size()); if (T.size()) split(0, int(T.size()), c);
    }
    int split(int a, int b, vector<V>& c) {
        int id = int(nodes.size()); nodes.push_back({}); V lo(1e9f), hi(-1e9f), cl(1e9f), ch(-1e9f); for (int i = a; i < b; i++) { for (int k : t[order[i]]) { lo = mn(lo, (*p)[k]); hi = mx(hi, (*p)[k]); } cl = mn(cl, c[order[i]]); ch = mx(ch, c[order[i]]); }
        nodes[id].lo = lo - V(1e-4f); nodes[id].hi = hi + V(1e-4f); V e = ch - cl; int ax = e.x > e.y ? (e.x > e.z ? 0 : 2) : (e.y > e.z ? 1 : 2);
        if (b - a <= 4 || e[ax] < 1e-6f) { nodes[id].a = a; nodes[id].b = -(b - a); return id; }
        int m = (a + b) / 2; std::nth_element(order.begin() + a, order.begin() + m, order.begin() + b, [&](int i, int j) { return c[i][ax] < c[j][ax]; }); int l = split(a, m, c), r = split(m, b, c); nodes[id].a = l; nodes[id].b = r; return id;
    }
    // Nearest hit in (0,far). Returns the triangle or -1.
    int hit(V o, V d, float& far, float* bu = nullptr, float* bv = nullptr, bool any = false) const {
        if (nodes.empty()) return -1; V inv(1 / (std::fabs(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (std::fabs(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (std::fabs(d.z) < 1e-9f ? 1e-9f : d.z)); int st[64], n = 0, best = -1; st[n++] = 0;
        while (n) {
            const Node& N = nodes[st[--n]]; V a = (N.lo - o) * inv, b = (N.hi - o) * inv, l = mn(a, b), h = mx(a, b); float t0 = max(max(l.x, l.y), max(l.z, 0.f)), t1 = min(min(h.x, h.y), min(h.z, far)); if (t0 > t1) continue;
            if (N.b >= 0) { st[n++] = N.a; st[n++] = N.b; continue; }
            for (int i = N.a; i < N.a - N.b; i++) {
                const Tri& f = t[order[i]]; V A = (*p)[f[0]], e1 = (*p)[f[1]] - A, e2 = (*p)[f[2]] - A, P = cross(d, e2); float det = dot(e1, P); if (std::fabs(det) < 1e-12f) continue; float q = 1 / det; V T = o - A; float u = dot(T, P) * q; if (u < 0 || u > 1) continue; V R = cross(T, e1); float v = dot(d, R) * q; if (v < 0 || u + v > 1) continue; float z = dot(e2, R) * q;
                if (z > 1e-4f && z < far) { far = z; best = order[i]; if (bu) { *bu = u; *bv = v; } if (any) return best; }
            }
        }
        return best;
    }
    static V nearest(V q, V a, V b, V c, float* w) {
        V ab_ = b - a, ac = c - a, ap = q - a; float d1 = dot(ab_, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) { w[0] = 1; w[1] = w[2] = 0; return a; }
        V bp = q - b; float d3 = dot(ab_, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) { w[1] = 1; w[0] = w[2] = 0; return b; }
        float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { float v = d1 / (d1 - d3); w[0] = 1 - v; w[1] = v; w[2] = 0; return a + ab_ * v; }
        V cp = q - c; float d5 = dot(ab_, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) { w[2] = 1; w[0] = w[1] = 0; return c; }
        float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { float v = d2 / (d2 - d6); w[0] = 1 - v; w[1] = 0; w[2] = v; return a + ac * v; }
        float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { float v = (d4 - d3) / (d4 - d3 + d5 - d6); w[0] = 0; w[1] = 1 - v; w[2] = v; return b + (c - b) * v; }
        float s = 1 / (va + vb + vc); w[1] = vb * s; w[2] = vc * s; w[0] = 1 - w[1] - w[2]; return a + ab_ * w[1] + ac * w[2];
    }
    int close(V q, float& far, float* w, const function<bool(int)>* keep = nullptr) const {
        int best = -1, st[96], n = 0; float d2 = far * far; if (nodes.empty()) return -1; st[n++] = 0; auto gap = [&](const Node& N) { V c = mx(mx(N.lo - q, q - N.hi), V(0.f)); return len2(c); };
        while (n) {
            const Node& N = nodes[st[--n]]; if (gap(N) >= d2) continue;
            if (N.b >= 0) { float a = gap(nodes[N.a]), b = gap(nodes[N.b]); if (a < b) { st[n++] = N.b; st[n++] = N.a; } else { st[n++] = N.a; st[n++] = N.b; } continue; }
            for (int i = N.a; i < N.a - N.b; i++) { if (keep && !(*keep)(order[i])) continue; const Tri& f = t[order[i]]; float k[3]; V c = nearest(q, (*p)[f[0]], (*p)[f[1]], (*p)[f[2]], k); float g = len2(c - q); if (g < d2) { d2 = g; best = order[i]; w[0] = k[0]; w[1] = k[1]; w[2] = k[2]; } }
        }
        far = std::sqrt(d2); return best;
    }
};

// A closed mesh sampled into a smooth signed distance grid.
struct Field {
    V lo; float h = 1; int n[3] = {}; vector<float> d; float band = 0;
    float& at(int i, int j, int k) { return d[(size_t(k) * n[1] + j) * n[0] + i]; }
    float at(int i, int j, int k) const { return d[(size_t(k) * n[1] + j) * n[0] + i]; }
    void build(const Mesh& m, float cell, float reach) {
        h = cell; band = reach; V a(1e9f), b(-1e9f); for (auto& v : m.p) { a = mn(a, v); b = mx(b, v); } lo = a - V(reach + cell); for (int k = 0; k < 3; k++) n[k] = int(std::ceil((b[k] - a[k] + 2 * reach + 2 * cell) / cell)) + 1;
        d.assign(size_t(n[0]) * n[1] * n[2], reach); Tree tr; tr.build(m.p, m.t);
#pragma omp parallel for schedule(dynamic, 4)
        for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) {
            vector<float> cut; V o(lo.x - 1, lo.y + j * h + 1.3e-3f, lo.z + k * h + 1.7e-3f); float from = 0; while (true) { float far = 1e6f; int f = tr.hit(o + V(from, 0, 0), V(1, 0, 0), far); if (f < 0) break; from += far + 2e-4f; cut.push_back(o.x + from); if (cut.size() > 60) break; }
            size_t c = 0; for (int i = 0; i < n[0]; i++) { V q(lo.x + i * h, lo.y + j * h, lo.z + k * h); while (c < cut.size() && cut[c] < q.x) c++; float w[3], g = reach; tr.close(q, g, w); at(i, j, k) = c & 1 ? -g : g; }
        }
    }
    // Signed field around layered, open meshes. Whatever the outside air cannot reach through gaps wider than `seal` is solid.
    void wrap(const Mesh& m, float cell, float reach, float seal, V clipLo = V(-1e9f), V clipHi = V(1e9f)) {
        h = cell; band = reach; V a(1e9f), b(-1e9f); for (auto& v : m.p) { a = mn(a, v); b = mx(b, v); } a = mx(a, clipLo); b = mn(b, clipHi); lo = a - V(reach + cell); for (int k = 0; k < 3; k++) n[k] = int(std::ceil((b[k] - a[k] + 2 * reach + 2 * cell) / cell)) + 1;
        size_t N = size_t(n[0]) * n[1] * n[2]; d.assign(N, reach); vector<uint8_t> face(N, 1), air(N, 0); Tree tr; tr.build(m.p, m.t);
#pragma omp parallel for schedule(dynamic, 2)
        for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) {
            V q(lo.x + i * h, lo.y + j * h, lo.z + k * h); float w[3], g = reach; int f = tr.close(q, g, w); size_t c = (size_t(k) * n[1] + j) * n[0] + i; d[c] = g; if (f < 0) continue;
            V o = m.p[m.t[f][0]] * w[0] + m.p[m.t[f][1]] * w[1] + m.p[m.t[f][2]] * w[2], no = m.n.size() ? m.n[m.t[f][0]] * w[0] + m.n[m.t[f][1]] * w[1] + m.n[m.t[f][2]] * w[2] : out(m, m.t[f]); face[c] = dot(q - o, no) >= 0;
        }
        vector<size_t> st; { // The filling must begin in the open air. A clipped grid can have its first corner inside a shoulder, so ask the solid angle.
            size_t from = 0; for (int c = 0; c < 8; c++) { int x = c & 1 ? n[0] - 1 : 0, y = c & 2 ? n[1] - 1 : 0, z = c & 4 ? n[2] - 1 : 0; V q(lo.x + x * h, lo.y + y * h, lo.z + z * h); double all = 0;
                for (auto& t : m.t) { V e = m.p[t[0]] - q, f = m.p[t[1]] - q, g = m.p[t[2]] - q; double le = len(e), lf = len(f), lg = len(g); all += 2 * std::atan2(double(dot(e, cross(f, g))), le * lf * lg + dot(e, f) * lg + dot(f, g) * le + dot(g, e) * lf); }
                if (std::fabs(all) < 2 * 3.14159265) { from = (size_t(z) * n[1] + y) * n[0] + x; break; } }
            st.push_back(from); air[from] = 1; } long long step[3] = {1, n[0], (long long)n[0] * n[1]};
        while (!st.empty()) { size_t c = st.back(); st.pop_back(); int x[3] = {int(c % n[0]), int(c / n[0] % n[1]), int(c / n[0] / n[1])}; for (int k = 0; k < 3; k++) for (int s = -1; s < 2; s += 2) { if (x[k] + s < 0 || x[k] + s >= n[k]) continue; size_t o = size_t((long long)c + s * step[k]); if (!air[o] && d[o] > seal) { air[o] = 1; st.push_back(o); } } }
        for (int r = 0; r < int(seal / h) + 2; r++) { vector<uint8_t> o = air;
#pragma omp parallel for
            for (int k = 1; k < n[2] - 1; k++) for (int j = 1; j < n[1] - 1; j++) for (int i = 1; i < n[0] - 1; i++) { size_t c = (size_t(k) * n[1] + j) * n[0] + i; if (o[c] || !face[c]) continue; for (int q = 0; q < 3; q++) if (o[c - step[q]] || o[c + step[q]]) { air[c] = 1; break; } } }
        // Inside, distance counts from the outer face only, so buried layers never show up in parts built on this field.
        for (size_t c = 0; c < N; c++) if (!air[c]) d[c] = -1e6f; long long nx = n[0], nxy = (long long)n[0] * n[1];
        for (int k = 1; k < n[2] - 1; k++) for (int j = 1; j < n[1] - 1; j++) for (int i = 1; i < n[0] - 1; i++) { size_t c = (size_t(k) * n[1] + j) * n[0] + i; if (air[c]) continue; float best = 1e6f; for (int q = 0; q < 3; q++) for (int g = -1; g < 2; g += 2) { size_t o = c + g * step[q]; if (air[o]) best = min(best, h - min(d[o], h)); } if (best < 1e5f) d[c] = -max(best, .02f * h); }
        for (int pass = 0; pass < 2; pass++) {
            for (long long k = 1; k < n[2] - 1; k++) for (long long j = 1; j < n[1] - 1; j++) for (long long i = 1; i < n[0] - 1; i++) { size_t c = k * nxy + j * nx + i; if (d[c] > 0) continue; float b = d[c]; for (int dk = -1; dk <= 0; dk++) for (int dj = -1; dj <= (dk ? 1 : 0); dj++) for (int di = -1; di <= (dk || dj ? 1 : -1); di++) { float o = d[c + dk * nxy + dj * nx + di]; if (o < 0) b = max(b, o - h * std::sqrt(float(dk * dk + dj * dj + di * di))); } d[c] = b; }
            for (long long k = n[2] - 2; k > 0; k--) for (long long j = n[1] - 2; j > 0; j--) for (long long i = n[0] - 2; i > 0; i--) { size_t c = k * nxy + j * nx + i; if (d[c] > 0) continue; float b = d[c]; for (int dk = 1; dk >= 0; dk--) for (int dj = 1; dj >= (dk ? -1 : 0); dj--) for (int di = 1; di >= (dk || dj ? -1 : 1); di--) { float o = d[c + dk * nxy + dj * nx + di]; if (o < 0) b = max(b, o - h * std::sqrt(float(dk * dk + dj * dj + di * di))); } d[c] = b; }
        }
        for (auto& v : d) v = max(v, -reach);
    }
    void soften(int times) { vector<float> o; for (int s = 0; s < times; s++) for (int a = 0; a < 3; a++) { o = d; int st[3] = {1, n[0], n[0] * n[1]};
#pragma omp parallel for
            for (int k = 0; k < n[2]; k++) for (int j = 0; j < n[1]; j++) for (int i = 0; i < n[0]; i++) { int c[3] = {i, j, k}; size_t q = (size_t(k) * n[1] + j) * n[0] + i; float l = c[a] ? o[q - st[a]] : o[q], r = c[a] + 1 < n[a] ? o[q + st[a]] : o[q]; d[q] = l * .25f + o[q] * .5f + r * .25f; } } }
    float operator()(V p) const {
        V q = (p - lo) / h, e(clampf(q.x, 0, n[0] - 1.001f), clampf(q.y, 0, n[1] - 1.001f), clampf(q.z, 0, n[2] - 1.001f)); int i = int(e.x), j = int(e.y), k = int(e.z); V f(e.x - i, e.y - j, e.z - k); float o = 0;
        for (int c = 0; c < 8; c++) o += at(i + (c & 1), j + (c >> 1 & 1), k + (c >> 2)) * (c & 1 ? f.x : 1 - f.x) * (c >> 1 & 1 ? f.y : 1 - f.y) * (c >> 2 ? f.z : 1 - f.z);
        return o + len(q - e) * h;
    }
    V grad(V p) const { float e = h * .8f; return unit(V((*this)(p + V(e, 0, 0)) - (*this)(p - V(e, 0, 0)), (*this)(p + V(0, e, 0)) - (*this)(p - V(0, e, 0)), (*this)(p + V(0, 0, e)) - (*this)(p - V(0, 0, e)))); }
};

// ------------------------------------------------------------------------------------------------ the animated body
struct Body {
    struct Bone { char name[33] = {}; int parent = -1; V p, x, y, z; };
    vector<Bone> bones; Mesh m; vector<array<int, 8>> bi; vector<array<float, 8>> bw; vector<int> mat; vector<array<float, 6>> uv; Tree tree;
    bool load(const string& path) {
        FILE* f = fopen(path.c_str(), "rb"); if (!f) { printf("missing %s\n", path.c_str()); return false; } int h[4]; fread(h, 4, 4, f); m.p.resize(h[0]); bi.resize(h[0]); bw.resize(h[0]); m.t.resize(h[1]); mat.resize(h[1]); uv.resize(h[1]); bones.resize(h[2]);
        for (auto& b : bones) { float q[10]; fread(b.name, 1, 32, f); fread(&b.parent, 4, 1, f); fread(q, 4, 10, f); b.p = {q[0], q[1], q[2]}; float X = q[3], Y = q[4], Z = q[5], W = q[6]; b.x = {1 - 2 * (Y * Y + Z * Z), 2 * (X * Y + W * Z), 2 * (X * Z - W * Y)}; b.y = {2 * (X * Y - W * Z), 1 - 2 * (X * X + Z * Z), 2 * (Y * Z + W * X)}; b.z = {2 * (X * Z + W * Y), 2 * (Y * Z - W * X), 1 - 2 * (X * X + Y * Y)}; }
        for (int i = 0; i < h[0]; i++) { fread(&m.p[i], 4, 3, f); fread(&bi[i], 4, 8, f); fread(&bw[i], 4, 8, f); } for (int i = 0; i < h[1]; i++) { fread(&m.t[i], 4, 3, f); fread(&mat[i], 4, 1, f); fread(&uv[i], 4, 6, f); } fclose(f); m.face_normals(); tree.build(m.p, m.t); return true;
    }
    int bone(const char* n) const { for (size_t i = 0; i < bones.size(); i++) if (!strcmp(bones[i].name, n)) return int(i); printf("no bone %s\n", n); return 0; }
    V at(const char* n) const { return bones[bone(n)].p; }
};
inline Mesh load_wrap(const string& path) { Mesh m; FILE* f = fopen(path.c_str(), "rb"); if (!f) { printf("missing %s\n", path.c_str()); return m; } int h[2]; fread(h, 4, 2, f); m.p.resize(h[0]); m.n.resize(h[0]); m.t.resize(h[1]); for (int i = 0; i < h[0]; i++) { fread(&m.p[i], 4, 3, f); fread(&m.n[i], 4, 3, f); } fread(m.t.data(), 12, h[1], f); fclose(f); return m; }

// ------------------------------------------------------------------------------------------------ finished models
struct Vert { V p, n; float c[4] = {1, .5f, 0, 0}; int b[4] = {0, 0, 0, 0}; float w[4] = {1, 0, 0, 0}; };
struct Model {
    vector<Vert> v; vector<array<int, 4>> t;  // corner, corner, corner, material slot
    void save(const string& path, const Body* body = nullptr) const {
        FILE* f = fopen(path.c_str(), "wb"); int nb = body ? int(body->bones.size()) : 0, h[4] = {0x314C5441, int(v.size()), int(t.size()), nb}; fwrite(h, 4, 4, f); if (body) for (auto& b : body->bones) fwrite(b.name, 1, 32, f);
        for (auto& x : v) { fwrite(&x.p, 4, 3, f); fwrite(&x.n, 4, 3, f); fwrite(x.c, 4, 4, f); fwrite(x.b, 4, 4, f); fwrite(x.w, 4, 4, f); } fwrite(t.data(), 16, t.size(), f); fclose(f);
    }
};
typedef vector<std::pair<const char*, float>> Bind;

// Splits normals where faces meet harder than `angle`; big flat faces win, so bevels carry the whole highlight.
inline void append(Model& M, const Mesh& m, int slot, float angle, const Fn* f, float soft, float mask, const function<void(Vert&)>& skin) {
    float cs = std::cos(angle * PI / 180); vector<vector<int>> at(m.p.size()); vector<V> fn(m.t.size()); for (size_t i = 0; i < m.t.size(); i++) { fn[i] = out(m, m.t[i]); for (int k : m.t[i]) at[k].push_back(int(i)); }
    std::map<array<int, 4>, int> seen;
    for (size_t i = 0; i < m.t.size(); i++) {
        array<int, 4> q; q[3] = slot; V me = unit(fn[i]);
        for (int k = 0; k < 3; k++) {
            int v = m.t[i][k]; V n; for (int o : at[v]) if (dot(unit(fn[o]), me) > cs) n += fn[o]; n = unit(n);
            if (f && soft > 0) { V g = unit(Grad(*f, m.p[v], .04f)); if (dot(g, me) > cs * .5f) n = unit(mix(n, g, soft)); } else if (!f && m.n.size() == m.p.size() && soft > 0) n = unit(mix(n, m.n[v], soft));
            array<int, 4> key = {v, int(std::lround(n.x * 24)), int(std::lround(n.y * 24)), int(std::lround(n.z * 24))}; auto it = seen.find(key);
            if (it == seen.end()) { Vert x; x.p = m.p[v]; x.n = n; x.c[2] = mask; skin(x); it = seen.emplace(key, int(M.v.size())).first; M.v.push_back(x); }
            q[k] = it->second;
        }
        if (q[0] != q[1] && q[1] != q[2] && q[0] != q[2]) M.t.push_back(q);
    }
}
inline function<void(Vert&)> rigid(const Body& b, Bind k) { array<int, 4> i = {0, 0, 0, 0}; array<float, 4> w = {0, 0, 0, 0}; float s = 0; for (size_t n = 0; n < k.size() && n < 4; n++) { i[n] = b.bone(k[n].first); w[n] = k[n].second; s += w[n]; } for (auto& q : w) q /= s; return [=](Vert& x) { for (int n = 0; n < 4; n++) { x.b[n] = i[n]; x.w[n] = w[n]; } }; }
// Copies weights from the nearest skin, averaged over a small neighbourhood so cloth bends evenly.
inline function<void(Vert&)> follow(const Body& b, float spread = 2.2f) {
    return [&b, spread](Vert& x) {
        std::map<int, float> sum; static const V dirs[7] = {V(0, 0, 0), V(1, 0, 0), V(-1, 0, 0), V(0, 1, 0), V(0, -1, 0), V(0, 0, 1), V(0, 0, -1)};
        for (int s = 0; s < 7; s++) { float w[3], far = 40; int f = b.tree.close(x.p + dirs[s] * spread, far, w); if (f < 0) continue; for (int k = 0; k < 3; k++) { int v = b.m.t[f][k]; for (int q = 0; q < 8; q++) if (b.bw[v][q] > 0) sum[b.bi[v][q]] += b.bw[v][q] * w[k] * (s ? .5f : 1.5f); } }
        vector<std::pair<float, int>> o; for (auto& s : sum) o.push_back({s.second, s.first}); std::sort(o.rbegin(), o.rend()); float t = 0; for (int k = 0; k < 4; k++) { x.b[k] = k < int(o.size()) ? o[k].second : 0; x.w[k] = k < int(o.size()) ? o[k].first : 0; t += x.w[k]; } for (float& w : x.w) w /= t;
    };
}
// Openness (R) from real rays against the finished model, and fold sharpness (G) from its own curvature.
inline void light(Model& M, int rays, float reach, float curve = 1.f) {
    vector<V> P(M.v.size()); vector<Tri> T(M.t.size()); for (size_t i = 0; i < P.size(); i++) P[i] = M.v[i].p; for (size_t i = 0; i < T.size(); i++) T[i] = {M.t[i][0], M.t[i][1], M.t[i][2]}; Tree tr; tr.build(P, T);
#pragma omp parallel for schedule(dynamic, 64)
    for (int i = 0; i < int(P.size()); i++) {
        Vert& x = M.v[i]; V u = unit(cross(x.n, std::fabs(x.n.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))), w = cross(x.n, u), o = x.p + x.n * .06f; float open = 0; float jit = Hash(i, 7, 3);
        for (int r = 0; r < rays; r++) { float a = 2 * PI * std::fmod(r * .61803399f + jit, 1.f), s = std::sqrt((r + .5f) / rays), c = std::sqrt(1 - s * s); V d = u * (s * std::cos(a)) + w * (s * std::sin(a)) + x.n * c; float far = reach; open += tr.hit(o, d, far) < 0 ? 1.f : .72f * far / reach; }
        x.c[0] = open / rays;
    }
    vector<float> k(P.size()), a(P.size()); std::map<array<int, 3>, int> weld; vector<int> id(P.size()); for (size_t i = 0; i < P.size(); i++) id[i] = weld.emplace(array<int, 3>{int(std::lround(P[i].x * 200)), int(std::lround(P[i].y * 200)), int(std::lround(P[i].z * 200))}, int(i)).first->second;
    for (auto& f : T) for (int e = 0; e < 3; e++) { int i = f[e], j = f[(e + 1) % 3]; V d = P[j] - P[i]; float l = len(d); if (l < 1e-5f) continue; float c = dot(M.v[j].n - M.v[i].n, d) / (l * l); k[id[i]] += c * l; k[id[j]] += c * l; a[id[i]] += l; a[id[j]] += l; }
    for (size_t i = 0; i < P.size(); i++) M.v[i].c[1] = sat(.5f + curve * k[id[i]] / max(a[id[i]], 1e-6f));
}

// ------------------------------------------------------------------------------------------------ sculpted parts
typedef function<void(Vert&)> Skin;
struct Part { string name; int slot; int budget; float cell; V lo, hi; Fn f; Skin skin, other; float soft = .2f, angle = 50, mask = 0; Fn tone; };  // other: skin of the mirrored copy; tone: mask painted per vertex
inline Mesh flip_x(const Mesh& m) { Mesh o = m; for (auto& v : o.p) v.x = -v.x; for (auto& v : o.n) v.x = -v.x; for (auto& f : o.t) std::swap(f[1], f[2]); return o; }
const float LEVEL[3] = {.80f, .36f, .12f};
inline void place(vector<Model>& M, const Mesh& hi, int slot, int budget, float angle, const Fn* f, float soft, const Fn& tone, float mask, const Skin& skin, const Skin& other) {
    Mesh low = hi; for (size_t l = 0; l < M.size(); l++) {
        low = reduce(low, max(int(budget * LEVEL[l]), 60)); Skin s = [&](Vert& x) { skin(x); if (tone) x.c[2] = tone(x.p); }; append(M[l], low, slot, angle, f, soft, mask, s);
        if (other) { Mesh m = flip_x(low); Fn g = f ? Fn([f](V p) { return (*f)(V(-p.x, p.y, p.z)); }) : Fn(); Skin o = [&](Vert& x) { other(x); if (tone) x.c[2] = tone(V(-x.p.x, x.p.y, x.p.z)); }; append(M[l], m, slot, angle, f ? &g : nullptr, soft, mask, o); }
    }
}
inline void make(vector<Model>& M, const vector<Part>& parts, const string& only = "", bool tell = false) {
    int n = int(parts.size()); vector<vector<Model>> got(n, vector<Model>(M.size())); vector<string> say(n); double t0 = omp_get_wtime();
#pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < n; i++) {
        const Part& q = parts[i]; if (only.size() && q.name.find(only) == string::npos) continue; Mesh hi = carve(q.f, q.lo, q.hi, q.cell); if (hi.t.empty()) { say[i] = "EMPTY " + q.name; continue; }
        place(got[i], hi, q.slot, q.budget, q.angle, &q.f, q.soft, q.tone, q.mask, q.skin, q.other); char b[120]; snprintf(b, 120, "%s %zu>%zu", q.name.c_str(), hi.t.size(), got[i][0].t.size()); say[i] = b;
    }
    for (int i = 0; i < n; i++) { for (size_t l = 0; l < M.size(); l++) { int b = int(M[l].v.size()); M[l].v.insert(M[l].v.end(), got[i][l].v.begin(), got[i][l].v.end()); for (auto t : got[i][l].t) M[l].t.push_back({t[0] + b, t[1] + b, t[2] + b, t[3]}); } if (say[i].size() && (tell || say[i][0] == 'E')) printf("  %s\n", say[i].c_str()); }
    printf("  %d parts in %.1fs\n", n, omp_get_wtime() - t0);
}

// ------------------------------------------------------------------------------------------------ cloth
struct Cloth {
    vector<V> x, v, ref; vector<float> hold; vector<V> pin; vector<Tri> t; struct Link { int a, b; float l, k; }; vector<Link> links, bends;
    struct Rule { float thick = .55f, bend = .25f, drag = .06f, grip = .55f, gravity = 980; int steps = 260, iters = 14; float dt = 1.f / 120; bool self = true; float self_r = .55f; } rule;
    function<float(V)> solid; function<V(V)> solid_n; function<float(int)> press, least;  // press: greatest distance from the body, or a big number; least: the smallest one, where it is not the same for all
    void wire(const function<float(V, V)>& stretch) {  // stretch(middle, span) = rest length of that span
        std::unordered_map<int64_t, array<int, 2>> e; auto ek = [](int a, int b) { if (a > b) std::swap(a, b); return int64_t(a) << 32 | uint32_t(b); };
        for (auto& f : t) for (int k = 0; k < 3; k++) { int a = f[k], b = f[(k + 1) % 3], c = f[(k + 2) % 3]; auto it = e.find(ek(a, b)); if (it == e.end()) e[ek(a, b)] = {c, -1}; else it->second[1] = c; }
        auto rest = [&](int a, int b) { return stretch((ref[a] + ref[b]) * .5f, ref[b] - ref[a]); };
        for (auto& q : e) { int a = int(q.first >> 32), b = int(q.first & 0xffffffff); links.push_back({a, b, rest(a, b), 1}); if (q.second[1] >= 0) bends.push_back({q.second[0], q.second[1], rest(q.second[0], q.second[1]), rule.bend}); }
    }
    static void colour(vector<Link>& L, size_t n, vector<int>& starts) {  // graph colouring, so links solve in parallel without races
        vector<uint64_t> used(n); vector<vector<Link>> c(64); for (auto& l : L) { uint64_t u = used[l.a] | used[l.b]; int k = 0; while (k < 63 && (u >> k & 1)) k++; used[l.a] |= 1ull << k; used[l.b] |= 1ull << k; c[k].push_back(l); } L.clear(); starts = {0}; for (auto& g : c) if (g.size()) { L.insert(L.end(), g.begin(), g.end()); starts.push_back(int(L.size())); }
    }
    void run(const function<void(int)>* watch = nullptr) {
        size_t n = x.size(); v.assign(n, V()); if (hold.empty()) hold.assign(n, 0); if (pin.empty()) pin = x; vector<int> s1, s2; colour(links, n, s1); colour(bends, n, s2); vector<V> old(n); vector<V> push(n);
        auto solve = [&](vector<Link>& L, vector<int>& s) { for (size_t c = 0; c + 1 < s.size(); c++) {
#pragma omp parallel for schedule(static)
                for (int i = s[c]; i < s[c + 1]; i++) { Link& l = L[i]; V d = x[l.b] - x[l.a]; float g = len(d); if (g < 1e-6f) continue; float wa = 1 - hold[l.a], wb = 1 - hold[l.b], w = wa + wb; if (w < 1e-4f) continue; V m = d * (l.k * (g - l.l) / (g * w)); x[l.a] += m * wa; x[l.b] -= m * wb; } } };
        for (int s = 0; s < rule.steps; s++) {
            float calm = s > rule.steps * 3 / 4 ? .5f : 1.f;
#pragma omp parallel for
            for (int i = 0; i < int(n); i++) { old[i] = x[i]; v[i] = v[i] * ((1 - rule.drag) * (calm < 1 ? .9f : 1.f)) + V(0, 0, -rule.gravity * rule.dt); float sp = len(v[i]); if (sp > 260) v[i] *= 260 / sp; x[i] += v[i] * (rule.dt * (1 - hold[i])); }
            if (rule.self && s % 2 == 0) {
                float r = rule.self_r, c = r; std::unordered_map<int64_t, vector<int>> grid; grid.reserve(n); auto K = [&](V p) { return (int64_t(std::floor(p.x / c)) + 4096) * 67108864ll + (int64_t(std::floor(p.y / c)) + 4096) * 8192ll + int64_t(std::floor(p.z / c)) + 4096; }; for (size_t i = 0; i < n; i++) grid[K(x[i])].push_back(int(i));
#pragma omp parallel for schedule(dynamic, 256)
                for (int i = 0; i < int(n); i++) { V o; int cnt = 0; for (int a = -1; a < 2; a++) for (int b = -1; b < 2; b++) for (int d = -1; d < 2; d++) { auto it = grid.find(K(x[i] + V(a * c, b * c, d * c))); if (it == grid.end()) continue; for (int j : it->second) { if (j == i) continue; V q = x[i] - x[j]; float g = len2(q); if (g > r * r || g < 1e-10f || len2(ref[i] - ref[j]) < r * r * 5) continue; g = std::sqrt(g); o += q * ((r - g) * .5f / g); cnt++; } } push[i] = cnt ? o / float(cnt) : V(); }
                for (size_t i = 0; i < n; i++) x[i] += push[i] * (1 - hold[i]);
            }
            for (int k = 0; k < rule.iters; k++) {
                solve(links, s1); if (k % 2 == 0) solve(bends, s2);
                if (k % 3 == 2 || k + 1 == rule.iters) {
#pragma omp parallel for schedule(static)
                    for (int i = 0; i < int(n); i++) {
                        if (hold[i] > .999f) { x[i] = pin[i]; continue; } if (hold[i] > 0) x[i] = mix(x[i], pin[i], hold[i] * .35f); float d = solid(x[i]), top = press ? press(i) : 1e9f, low = least ? least(i) : rule.thick; if (d < low || d > top) { V g = solid_n(x[i]); float to = d < low ? low : top; x[i] += g * (to - d); V slip = x[i] - old[i]; slip -= g * dot(slip, g); x[i] -= slip * (d < low ? rule.grip * .5f : .2f); }
                    }
                }
            }
#pragma omp parallel for
            for (int i = 0; i < int(n); i++) v[i] = (x[i] - old[i]) / rule.dt;
            if (watch) (*watch)(s);
        }
    }
};
// One round of Loop subdivision; carries any number of position sets (simulated and reference) together.
inline void loop(vector<Tri>& t, vector<vector<V>*> sets) {
    std::unordered_map<int64_t, int> id; struct Ed { int a, b, c, d; }; vector<Ed> ed; int n = int(sets[0]->size()); auto ek = [](int a, int b) { if (a > b) std::swap(a, b); return int64_t(a) << 32 | uint32_t(b); };
    for (auto& f : t) for (int k = 0; k < 3; k++) { int a = f[k], b = f[(k + 1) % 3], c = f[(k + 2) % 3]; auto it = id.find(ek(a, b)); if (it == id.end()) { id[ek(a, b)] = int(ed.size()); ed.push_back({a, b, c, -1}); } else ed[it->second].d = c; }
    vector<vector<int>> ring(n); vector<array<int, 2>> rim(n, {-1, -1}); for (auto& e : ed) { ring[e.a].push_back(e.b); ring[e.b].push_back(e.a); if (e.d < 0) { for (int s = 0; s < 2; s++) { int q = s ? e.b : e.a, o = s ? e.a : e.b; if (rim[q][0] < 0) rim[q][0] = o; else rim[q][1] = o; } } }
    for (auto* S : sets) { auto& P = *S; vector<V> o(n + ed.size()); for (int i = 0; i < n; i++) { if (rim[i][0] >= 0) { o[i] = rim[i][1] >= 0 ? P[i] * .75f + (P[rim[i][0]] + P[rim[i][1]]) * .125f : P[i]; continue; } int k = int(ring[i].size()); float c = .375f + .25f * std::cos(2 * PI / max(k, 3)), b = (.625f - c * c) / max(k, 1); V s; for (int j : ring[i]) s += P[j]; o[i] = P[i] * (1 - k * b) + s * b; } for (size_t e = 0; e < ed.size(); e++) o[n + e] = ed[e].d < 0 ? (P[ed[e].a] + P[ed[e].b]) * .5f : (P[ed[e].a] + P[ed[e].b]) * .375f + (P[ed[e].c] + P[ed[e].d]) * .125f; P = std::move(o); }
    vector<Tri> r; r.reserve(t.size() * 4); for (auto& f : t) { int a = n + id[ek(f[0], f[1])], b = n + id[ek(f[1], f[2])], c = n + id[ek(f[2], f[0])]; r.push_back({f[0], a, c}); r.push_back({f[1], b, a}); r.push_back({f[2], c, b}); r.push_back({a, b, c}); } t = std::move(r);
}
struct Garment { Fn cut, loose, hold, press, edge; function<float(V, V)> extra; int coarse = 200, fine = 130; float thick = .5f, gravity = 700, bend = .22f; };  // cut < 0 is cloth; loose: distance from skin; extra: added length; press: greatest distance from skin; edge: how firmly an open rim is pinned (1 when unset)
inline Mesh drape(const Mesh& base, const Garment& g, const Field& solid, const char* name) {
    double t0 = omp_get_wtime(); Mesh m; m.p = base.p; m.n = base.n; vector<float> c(m.p.size()); for (size_t i = 0; i < c.size(); i++) c[i] = g.cut(m.p[i]); for (auto& f : base.t) if (c[f[0]] < .5f && c[f[1]] < .5f && c[f[2]] < .5f) m.t.push_back(f); m.tidy();
    auto rim = [](const vector<Tri>& t, size_t n) { std::unordered_map<int64_t, int> e; for (auto& f : t) for (int k = 0; k < 3; k++) { int a = f[k], b = f[(k + 1) % 3]; if (a > b) std::swap(a, b); e[int64_t(a) << 32 | uint32_t(b)]++; } vector<uint8_t> r(n); for (auto& q : e) if (q.second == 1) r[q.first >> 32] = r[q.first & 0xffffffff] = 1; return r; };
    auto edge = rim(m.t, m.p.size()); for (size_t i = 0; i < m.p.size(); i++) if (edge[i]) for (int k = 0; k < 4; k++) { V d = Grad(g.cut, m.p[i], .1f); m.p[i] -= d * (g.cut(m.p[i]) / max(len2(d), .2f)); }
    vector<V> x(m.p.size()), ref; for (size_t i = 0; i < x.size(); i++) x[i] = m.p[i] + m.n[i] * g.loose(m.p[i]); ref = x; vector<Tri> t = m.t;
    for (int level = 0; level < 2; level++) {
        if (level) loop(t, {&x, &ref}); Cloth k; k.x = x; k.ref = ref; k.t = t; k.pin = x; k.hold.resize(x.size()); auto e = rim(t, x.size()); for (size_t i = 0; i < x.size(); i++) k.hold[i] = e[i] ? (g.edge ? g.edge(ref[i]) : 1.f) : g.hold(ref[i]);
        k.rule.steps = level ? g.fine : g.coarse; k.rule.iters = level ? 16 : 12; k.rule.bend = g.bend * (level ? .5f : 1.f); k.rule.thick = g.thick; k.rule.gravity = g.gravity; k.rule.self_r = level ? .55f : 1.1f; k.solid = [&](V p) { return solid(p); }; k.solid_n = [&](V p) { return solid.grad(p); }; if (g.press) k.press = [&](int i) { return g.press(k.x[i]); }; k.wire(g.extra); k.run(); x = k.x;
    }
    loop(t, {&x}); Mesh r; r.p = x; r.t = t; r.face_normals(); printf("  %-14s draped %zu verts %zu tris  %.1fs\n", name, r.p.size(), r.t.size(), omp_get_wtime() - t0); fflush(stdout); return r;
}
// A rounded cord or hem swept along a line; flat < 1 squashes it against `up`.
inline Mesh sweep(const vector<V>& c, float r, int sides, bool closed, const function<V(V)>& up, float flat = 1) {
    Mesh m; int n = int(c.size()); for (int i = 0; i < n; i++) { V a = c[closed ? (i + n - 1) % n : max(i - 1, 0)], b = c[closed ? (i + 1) % n : min(i + 1, n - 1)], d = unit(b - a), u = up(c[i]); u = unit(u - d * dot(u, d)); V s = cross(d, u); for (int k = 0; k < sides; k++) { float a = 2 * PI * k / sides; V q = s * std::cos(a) + u * (std::sin(a) * flat); m.p.push_back(c[i] + q * r); m.n.push_back(unit(s * std::cos(a) + u * (std::sin(a) / flat))); } }
    for (int i = 0; i < (closed ? n : n - 1); i++) for (int k = 0; k < sides; k++) { int a = i * sides + k, b = i * sides + (k + 1) % sides, c2 = (i + 1) % n * sides + k, d = (i + 1) % n * sides + (k + 1) % sides; m.t.push_back({a, b, c2}); m.t.push_back({b, d, c2}); }
    if (m.t.size() && dot(out(m, m.t[0]), m.n[m.t[0][0]]) < 0) for (auto& f : m.t) std::swap(f[1], f[2]); return m;
}

// ------------------------------------------------------------------------------------------------ preview
struct Paint { V col; float rough = .6f, metal = 0; V glow; };
struct Shot { float yaw, pitch; V at; float span; };  // span = visible height in cm
inline void picture(const Model& M, const vector<Paint>& ink, const vector<Shot>& shots, int W, int H, int cols, const string& path) {
    vector<V> P(M.v.size()); vector<Tri> T(M.t.size()); for (size_t i = 0; i < P.size(); i++) P[i] = M.v[i].p; for (size_t i = 0; i < T.size(); i++) T[i] = {M.t[i][0], M.t[i][1], M.t[i][2]}; Tree tr; tr.build(P, T); int rows = (int(shots.size()) + cols - 1) / cols, FW = W * cols, FH = H * rows; vector<uint8_t> img(size_t(FW) * FH * 3, 90);
    for (size_t s = 0; s < shots.size(); s++) {
        Shot q = shots[s]; float a = q.yaw * PI / 180, b = q.pitch * PI / 180; V f(std::sin(a) * std::cos(b), -std::cos(a) * std::cos(b), -std::sin(b)), r = unit(cross(f, V(0, 0, 1))), u = cross(r, f); V sun = unit(r * -.55f + u * .75f - f * .62f), rim = unit(r * .8f + u * .3f + f * .7f); int X0 = int(s) % cols * W, Y0 = int(s) / cols * H; float px = q.span / H;
#pragma omp parallel for schedule(dynamic, 4)
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            V c(0, 0, 0); for (int k = 0; k < 4; k++) {
                float sx = (x + (k & 1 ? .75f : .25f) - W * .5f) * px, sy = (H * .5f - y - (k >> 1 ? .75f : .25f)) * px; V o = q.at + r * sx + u * sy - f * 400.f; float far = 900, bu = 0, bv = 0; int h = tr.hit(o, f, far, &bu, &bv); if (h < 0) { float g = .30f + .14f * (1 - float(y) / H); c += V(g, g * 1.0f, g * 1.02f); continue; }
                auto& t = M.t[h]; const Vert &A = M.v[t[0]], &B = M.v[t[1]], &C = M.v[t[2]]; float w0 = 1 - bu - bv; V n = unit(A.n * w0 + B.n * bu + C.n * bv), p = o + f * far; float ao = A.c[0] * w0 + B.c[0] * bu + C.c[0] * bv, cv = A.c[1] * w0 + B.c[1] * bu + C.c[1] * bv, mk = A.c[2] * w0 + B.c[2] * bu + C.c[2] * bv; if (dot(n, f) > 0) n = unit(n - f * (dot(n, f) * 1.02f)); const Paint& m = ink[min<size_t>(t[3], ink.size() - 1)];
                V geo = unit(cross(C.p - A.p, B.p - A.p)); float bevel = sat((1 - std::fabs(dot(geo, n))) * 9); float grime = .5f + .5f * Noise(p * .35f) * .6f + .2f * Noise(p * 1.7f); V col = m.col * (.82f + .36f * grime); if (mk > .01f) col = mix(col, m.col * (1 - mk), 1);
                col = col * mix(.72f, 1.22f, sat(cv * 1.3f - .15f)); float ro = m.rough; if (m.metal < .5f && ro < .5f) { float e = sat(bevel * 1.4f - .35f + .5f * Noise(p * 2.3f)); col = mix(col, V(.16f, .14f, .12f), e * .75f); }
                float far2 = 300; bool lit = dot(n, sun) > 0 && tr.hit(p + n * .08f, sun, far2, nullptr, nullptr, true) < 0; V v = -f, hv = unit(v + sun); float nl = max(dot(n, sun), 0.f), nh = max(dot(n, hv), 0.f), al = ro * ro, dn = nh * nh * (al * al - 1) + 1, sp = al * al / (PI * dn * dn) * .25f; V f0 = mix(V(.04f), col, m.metal); float fr = std::pow(1 - max(dot(n, v), 0.f), 5.f);
                V amb = mix(V(.20f, .17f, .14f), V(.46f, .52f, .62f), n.z * .5f + .5f) * (ao * ao * .95f + .03f); V e = col * (1 - m.metal * .75f) * amb; if (lit) e += (col * (1 - m.metal) * (1 / PI) * 3.1f + f0 * (sp * 3.1f)) * nl * V(3.1f, 2.75f, 2.3f) * .55f; V R = f - n * (2 * dot(f, n)); float sky = ease(-.25f, .7f, R.z), strip = ease(.55f, .9f, dot(R, sun)); e += (f0 + V(fr * .6f * (1 - ro))) * (V(.55f, .62f, .72f) * sky + V(1.6f, 1.45f, 1.25f) * strip + V(.10f, .08f, .06f)) * (ao * (1.1f - ro)); e += col * max(dot(n, rim), 0.f) * .28f * ao; e += m.glow; c += e;
            }
            for (int k = 0; k < 3; k++) { float g = c[k] * .25f; g = g * (2.51f * g + .03f) / (g * (2.43f * g + .59f) + .14f); img[(size_t(Y0 + y) * FW + X0 + x) * 3 + k] = uint8_t(clampf(std::pow(sat(g), 1 / 2.2f) * 255, 0, 255)); }
        }
    }
    FILE* f = fopen(path.c_str(), "wb"); fprintf(f, "P6\n%d %d\n255\n", FW, FH); fwrite(img.data(), 1, img.size(), f); fclose(f);
}
