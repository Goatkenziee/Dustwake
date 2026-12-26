// s_common.inl: what the warehouse pieces share. Rivets, angle iron, straps, boards, torn sheet, forged bars, rope, chain, lettering.
// Everything thins itself out with the level of the kit, as in mason.inl.
#pragma once
#include "mason.inl"
const V EX(1, 0, 0), EY(0, 1, 0), EZ(0, 0, 1);

struct Dice {  // the same throws every time
    uint32_t s; explicit Dice(uint32_t seed) : s(seed * 2654435769u + 77777u) { for (int i = 0; i < 4; i++) next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; return s ^= s << 5; }
    float operator()(float a = 0, float b = 1) { return a + (b - a) * float(next() >> 8) / 16777216.f; }
    bool odds(float p) { return (*this)() < p; }
};
inline Pose facing(V at, V n, V up = EZ) { V z = unit(n), x = unit(cross(z, up)); return axes(at, x, cross(x, z), z); }  // a sheet you can read: x to the reader's right, y up, z towards the reader
inline Pose tilt(V at, V about, float degrees) { float a = degrees * PI / 180, c = std::cos(a), s = std::sin(a); V w = unit(about); auto R = [&](V v) { return v * c + cross(w, v) * s + w * (dot(w, v) * (1 - c)); }; return axes(at, R(EX), R(EY), R(EZ)); }
inline V sideways(V out) { return std::fabs(out.z) < .9f ? EZ : EX; }

// Moves the texture of everything made since `from`, by an amount that belongs to the place, so that no two bars show the same stain.
struct Slip {
    Kit& k; size_t from; float u, w; Slip(Kit& q, V at) : k(q), from(q.v.size()) { V p = q.here.out(at) * .37f; int a = int(std::floor(p.x)), b = int(std::floor(p.y)), c = int(std::floor(p.z)); u = Hash(a, b, c) * 3; w = Hash(c, a, b) * 3; }
    ~Slip() { for (size_t i = from; i < k.v.size(); i++) k.v[i].u += u, k.v[i].v += w; }
};

// ---- fixings
inline void stud(Kit& k, V p, V out, float r = 1.5f, int n = 7) {  // rivet head
    if (!k.fine()) return; auto h = k.into(aim(p, out, sideways(out))); int b = int(k.v.size());
    for (int j = 0; j < 2; j++) for (int i = 0; i < n; i++) { float a = 2 * PI * i / n, c = std::cos(a), s = std::sin(a), q = j ? r * .68f : r; k.put(V(q * c, q * s, j ? r * .46f : 0), V(c, s, j ? 1.1f : .25f), j ? .4f : .1f, q * c, q * s); }
    int top = k.put(V(0, 0, r * .62f), EZ, .45f, 0, 0); for (int i = 0; i < n; i++) { int j = (i + 1) % n; k.quad(b + i, b + j, b + n + j, b + n + i); k.tri(b + n + i, b + n + j, top); }
}
inline void studs(Kit& k, V a, V b, float pitch, V out, float r = 1.5f, int n = 7, float lost = 0) { int c = max(1, int(len(b - a) / pitch + .5f)); for (int i = 0; i <= c; i++) { V p = mix(a, b, float(i) / c); if (Hash(int(p.x * 7), int(p.y * 7), int(p.z * 7) + 5) >= lost) stud(k, p, out, r, n); } }
inline void hex(Kit& k, V p, V out, float across = 2.4f, float high = 1.5f, float washer = 0, float thread = 0) {  // bolt head or nut, washer factor and thread length when wanted
    if (k.level == 2 || (k.level == 1 && across < 5)) return; auto h = k.into(aim(p, out, sideways(out))); float r = across / std::sqrt(3.f), z = 0;
    if (washer > 0) { z = high * .14f; k.prism(circle(r * washer, 14), 0, z, 0, {}, 2); } k.prism(circle(r, 6), z, z + high, across > 2 ? high * .1f : 0, {}, 2);
    if (thread > 0 && k.fine()) k.lathe({{r * .52f, z + high}, {r * .52f, z + high + thread - .2f}, {r * .4f, z + high + thread}, {0, z + high + thread}}, 9);
}

inline void nut(Kit& k, V p, V out, float across = 3) {  // nut with the end of its bolt, cheap enough for hundreds
    if (!k.fine()) return; int s = k.slot, t = k.tint; k.use(STEEL, 0, .75f); auto h = k.into(aim(p, out, sideways(out))); k.prism(circle(across * .58f, 6), 0, across * .6f, 0, {}, 2); k.prism(circle(across * .3f, 6), across * .6f, across * 1.1f, 0, {}, 2); k.use(s, t);
}
inline void collar(Kit& k, V p, V d, float r, float l) { if (!k.fine()) return; d = unit(d) * (l / 2); auto h = k.into(lay(p - d, p + d)); k.lathe({{r * .8f, 0}, {r, 0}, {r, l}, {r * .8f, l}}, 10); }  // sleeve round a tube

// ---- bars
// Angle iron. Its corner runs from a to b, one leg lies along p, the other along q.
inline void angle(Kit& k, V a, V b, V p, V q, float leg, float t, float bevel = 0, int ends = 3, float other = 0) {
    V z = unit(b - a), x = unit(p - z * dot(p, z)), y = unit(q - z * dot(q, z) - x * dot(q, x)); if (other <= 0) other = leg; Slip s(k, a); auto h = k.into(axes(a, x, y, z));
    k.prism(k.level == 2 ? Ring{{0, 0}, {leg, 0}, {0, other}} : angle_iron(leg, other, t), 0, len(b - a), k.fine() ? bevel : 0, {}, k.level == 2 ? 0 : ends);
}
// Two angles back to back with room for a gusset between them. face points across the truss, side from the outstanding legs to the free edge.
inline void twin(Kit& k, V a, V b, V face, V side, float leg, float t, float gap, float bevel = 0, int ends = 3) {
    if (k.level == 2) { V z = unit(b - a), y = unit(side - z * dot(side, z)); auto h = k.into(axes(a, face, y, z)); k.prism({{-leg * .8f, 0}, {leg * .8f, 0}, {0, leg}}, 0, len(b - a), 0, {}, 0); return; }
    for (float s : {-1.f, 1.f}) angle(k, a + face * (s * gap / 2), b + face * (s * gap / 2), side, face * s, leg, t, bevel, ends);
}
// Flat bar riveted onto a face that looks along n; a and b are its rivets.
inline void strap(Kit& k, V a, V b, V n, float wide, float thick, bool round = false, float bevel = 0) {
    V d = unit(b - a); n = unit(n - d * dot(n, d)); float l = len(b - a), w = wide / 2; Slip s(k, a); auto h = k.into(axes(a, d, cross(n, d), n));
    if (k.level == 2) { for (float z : {0.f, thick}) { int i = k.put(V(-w, -w, z), z > 0 ? EZ : -EZ, 0, 0, 0); k.put(V(l + w, -w, z), z > 0 ? EZ : -EZ, 0, l, 0); k.put(V(l + w, w, z), z > 0 ? EZ : -EZ, 0, l, wide); k.put(V(-w, w, z), z > 0 ? EZ : -EZ, 0, 0, wide); k.quad(i, i + 1, i + 2, i + 3); } return; }
    if (k.level == 1) { k.box(V(-w, -w, 0), V(l + w, w, thick), 0); return; } Ring o;
    if (round) { arc(o, {l, 0}, w, -90, 90, 7); arc(o, {0, 0}, w, 90, 270, 7); } else { float c = w * .45f; o = {{-w, -w + c}, {-w + c, -w}, {l + w - c, -w}, {l + w, -w + c}, {l + w, w - c}, {l + w - c, w}, {-w + c, w}, {-w, w - c}}; } k.prism(o, 0, thick, bevel);
}
// Sawn board from a to b; up is its good face. Upper edges are eased, ends are square.
inline void board(Kit& k, V a, V b, V up, float wide, float thick, float ease = .35f) {
    Slip s(k, a); auto h = k.into(lay(a, b, up)); float w = wide / 2, t = thick / 2, l = len(b - a), e = k.fine() ? ease : 0; struct Side { P2 p, q, a, b; float worn; }; vector<Side> o = {{{-w, -t}, {w, -t}, {0, -1}, {0, -1}, 0}, {{w, -t}, {w, t - e}, {1, 0}, {1, 0}, 0}, {{w - e, t}, {-w + e, t}, {0, 1}, {0, 1}, 0}, {{-w, t - e}, {-w, -t}, {-1, 0}, {-1, 0}, 0}};
    if (e > 0) { o.push_back({{w, t - e}, {w - e, t}, {1, 0}, {0, 1}, .8f}); o.push_back({{-w + e, t}, {-w, t - e}, {0, 1}, {-1, 0}, .8f}); }
    float y = 0; for (auto& c : o) { float g = len(c.q - c.p); int i = k.put(V(c.p.x, c.p.y, 0), V(c.a.x, c.a.y, 0), c.worn, 0, y); k.put(V(c.q.x, c.q.y, 0), V(c.b.x, c.b.y, 0), c.worn, 0, y + g); k.put(V(c.q.x, c.q.y, l), V(c.b.x, c.b.y, 0), c.worn, l, y + g); k.put(V(c.p.x, c.p.y, l), V(c.a.x, c.a.y, 0), c.worn, l, y); k.quad(i, i + 1, i + 2, i + 3); y += g; }
    Ring f = {{-w, -t}, {w, -t}, {w, t - e}}; if (e > 0) f.push_back({w - e, t}), f.push_back({-w + e, t}); f.push_back({-w, t - e}); for (float z : {0.f, l}) { int i = int(k.v.size()); for (auto& p : f) k.put(V(p.x, p.y, z), z > 0 ? EZ : -EZ, .25f, p.y, p.x); for (int j = 1; j + 1 < int(f.size()); j++) k.tri(i, i + j, i + j + 1); }
}
// The same board torn off at b, in two layers: long fibres stand where it gave way.
inline void snapped(Kit& k, V a, V b, V up, float wide, float thick, int seed) {
    if (!k.fine()) { board(k, a, b, up, wide, thick); return; } Dice d(seed); V x = unit(b - a), z = unit(up - x * dot(up, x)); float l = len(b - a), w = wide / 2; Slip s(k, a); auto h = k.into(axes(a - z * (thick / 2), x, cross(z, x), z)); int n = 4 + int(wide / 5);
    for (int q = 0; q < 2; q++) { Ring o = {{0, -w}}; float lean = d(-.6f, .6f); for (int i = 0; i <= n; i++) { float y = -w + wide * i / n, run = l + lean * y + (q ? wide * .25f : 0); o.push_back({run + d(-.35f, .3f) * wide, y}); if (i < n) o.push_back({run - d(.3f, .95f) * wide, y + wide / n * d(.25f, .75f)}); } o.push_back({0, w}); k.prism(o, thick * .5f * q, thick * .5f * (q + 1), 0); }
}
// A bar whose thickness changes on its way: hooks, handles, forged and cast arms. size(t) gives half width (along x of the first frame) and half height.
inline void loft(Kit& k, const vector<V>& c, const function<P2(float)>& size, int n, V up = EZ, int ends = 3) {
    int m = int(c.size()); n = k.sides(n); if (m < 2) return; vector<float> s(m); for (int i = 1; i < m; i++) s[i] = s[i - 1] + len(c[i] - c[i - 1]); Pose f = lay(c[0], c[1], up); int b = int(k.v.size()); vector<Pose> F(m);
    for (int i = 0; i < m; i++) {
        V d = unit(c[min(i + 1, m - 1)] - c[max(i - 1, 0)]), x = cross(f.m[2], d); float q = len(x), g = dot(f.m[2], d); if (q > 1e-6f) { x = x / q; auto R = [&](V w) { return w * g + cross(x, w) * q + x * (dot(x, w) * (1 - g)); }; f.m[0] = unit(R(f.m[0])); f.m[1] = unit(R(f.m[1])); } f.m[2] = d; f.t = c[i]; F[i] = f;
        float t = s[i] / s[m - 1]; P2 r = size(t), r2 = size(min(t + .02f, 1.f)), r1 = size(max(t - .02f, 0.f)); float fall = (r2.x + r2.y - r1.x - r1.y) * .5f / ((min(t + .02f, 1.f) - max(t - .02f, 0.f)) * s[m - 1]);
        for (int j = 0; j <= n; j++) { float a = 2 * PI * j / n, co = std::cos(a), si = std::sin(a); k.put(f.t + f.m[0] * (r.x * co) + f.m[1] * (r.y * si), unit(f.m[0] * (co / max(r.x, .01f)) + f.m[1] * (si / max(r.y, .01f))) - d * fall, .15f, s[i], a * (r.x + r.y) * .5f); }
    }
    for (int i = 0; i + 1 < m; i++) for (int j = 0; j < n; j++) { int a = b + i * (n + 1) + j; k.quad(a, a + 1, a + n + 2, a + n + 1); }
    for (int e = 0; e < 2; e++) if (ends & (1 << e)) { int i = e ? m - 1 : 0; V o = e ? F[i].m[2] : -F[i].m[2]; P2 r = size(e ? 1.f : 0.f); int a = k.put(F[i].t, o, 0, 0, 0); for (int j = 0; j <= n; j++) { float q = 2 * PI * j / n; k.put(F[i].t + F[i].m[0] * (r.x * std::cos(q)) + F[i].m[1] * (r.y * std::sin(q)), o, .3f, r.x * std::cos(q), r.y * std::sin(q)); } for (int j = 0; j < n; j++) k.tri(a, a + 1 + j, a + 2 + j); }
}
inline vector<V> hang(V a, V b, float sag, int n) { vector<V> c; for (int i = 0; i <= n; i++) { float t = float(i) / n; c.push_back(mix(a, b, t) - EZ * (sag * 4 * t * (1 - t))); } return c; }
// Laid rope: three strands seen as a turning, lobed section. Far away it is a plain cord.
inline void rope(Kit& k, vector<V> c, float r) {
    if (!k.fine()) { vector<V> o; int skip = k.level == 1 ? 2 : 4; for (size_t i = 0; i < c.size(); i += skip) o.push_back(c[i]); if (len(o.back() - c.back()) > .1f) o.push_back(c.back()); k.sweep(circle(r, k.level == 1 ? 5 : 3), o, false, 0, EZ, 0); return; }
    vector<V> p; float step = r * 1.15f; for (size_t i = 0; i + 1 < c.size(); i++) { int n = max(1, int(len(c[i + 1] - c[i]) / step + .5f)); for (int j = 0; j < n; j++) p.push_back(mix(c[i], c[i + 1], float(j) / n)); } p.push_back(c.back());
    Pose f = lay(p[0], p[1]); int n = 9, b = int(k.v.size()), m = int(p.size()); float s = 0; for (int i = 0; i < m; i++) { V d = unit(p[min(i + 1, m - 1)] - p[max(i - 1, 0)]); f.m[0] = unit(f.m[0] - d * dot(f.m[0], d)); f.m[1] = cross(d, f.m[0]); if (i) s += len(p[i] - p[i - 1]); for (int j = 0; j <= n; j++) { float a = 2 * PI * j / n, w = 3 * a - s / r * 1.5f, R = r * (.84f + .16f * std::cos(w)), D = -r * .48f * std::sin(w); V u = f.m[0] * std::cos(a) + f.m[1] * std::sin(a), t = f.m[1] * std::cos(a) - f.m[0] * std::sin(a); k.put(p[i] + u * R, u * R - t * D, 0, s, a * r); } }
    for (int i = 0; i + 1 < m; i++) for (int j = 0; j < n; j++) { int a = b + i * (n + 1) + j; k.quad(a, a + 1, a + n + 2, a + n + 1); }
}
// Welded chain hanging from a to b.
inline void chain(Kit& k, V a, V b, float pitch, float wire, float sag = 0) {
    float l = len(b - a) + sag * sag * 2.6f / max(len(b - a), 1.f); int n = max(1, int(l / pitch + .5f)); auto c = hang(a, b, sag, n); if (k.level == 2) { k.sweep(circle(wire * 1.6f, 3), sag > 0 ? hang(a, b, sag, min(n, 6)) : vector<V>{a, b}, false, 0, EZ, 0); return; }
    float w = wire * 1.75f; int seg = k.fine() ? 4 : 2; for (int i = 0; i < n; i++) { V d = unit(c[i + 1] - c[i]), up = std::fabs(d.z) < .9f ? EZ : EX, x = unit(cross(up, d)), y = cross(d, x), s = i % 2 ? x : y, m = (c[i] + c[i + 1]) * .5f; float h = max(pitch * .5f + wire * .5f - w, .1f); vector<V> o; for (int e = 0; e < 2; e++) for (int j = 0; j <= seg; j++) { float q = (e * 180 + 180.f * j / seg) * PI / 180; o.push_back(m + s * (w * std::cos(q)) + d * ((e ? -h : h) + w * std::sin(q))); } k.sweep(circle(wire, k.fine() ? 6 : 3), o, true, 0, unit(cross(d, s))); }
}

// Tube railing over a row of post feet: hand rail, knee rail, sleeves where tubes meet. The rails run on to a and b when these are given.
inline void railing(Kit& k, const vector<V>& feet, float high, V a = V(1e9f), V b = V(1e9f), float r = 2.1f, float below = 0) {
    if (a.x > 1e8f) a = feet[0]; if (b.x > 1e8f) b = feet.back(); for (V p : feet) k.tube({p - EZ * below, p + EZ * high}, r, 9, false, 0);
    for (float z : {high, high * .52f}) { float q = z == high ? r : r * .82f; vector<V> c = {a + EZ * z}, f = feet; if (len(a - f[0]) > 1) f.insert(f.begin(), a); if (len(b - f.back()) > 1) f.push_back(b); for (size_t i = 0; i + 1 < f.size(); i++) { if (k.fine()) { V m = mix(f[i], f[i + 1], .5f); float w = m.x * .7f + m.y * 1.3f + z; V side = unit(cross(EZ, f[i + 1] - f[i])); c.push_back(m + side * (.5f * std::sin(w)) + EZ * (z - .5f * std::fabs(std::sin(w * 2)))); } c.push_back(f[i + 1] + EZ * z); } k.tube(c, q, 9); for (V p : feet) collar(k, p + EZ * z, b - a, q * 1.3f, 6); }
}

// ---- sheet
// A surface f(u, v), u and v from 0 to 1, seen from both sides. Where keep(u, v) falls below 0 the sheet is gone and the tear runs between the grid points.
inline void skin(Kit& k, int nu, int nv, const function<V(float, float)>& f, const function<float(float, float)>& keep = nullptr, float thick = .15f, int faces = 3) {
    struct G { V p, n; float s, t, q; }; vector<G> g((nu + 1) * (nv + 1)); auto at = [&](int i, int j) -> G& { return g[j * (nu + 1) + i]; }; const float e = .002f;
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { float u = float(i) / nu, w = float(j) / nv; G& o = at(i, j); o.p = f(u, w); o.n = unit(cross(f(min(u + e, 1.f), w) - f(max(u - e, 0.f), w), f(u, min(w + e, 1.f)) - f(u, max(w - e, 0.f)))); o.q = keep ? keep(u, w) : 1; o.s = i ? at(i - 1, j).s + len(o.p - at(i - 1, j).p) : 0; o.t = j ? at(i, j - 1).t + len(o.p - at(i, j - 1).p) : 0; }
    for (int j = 0; j <= nv; j++) for (int i = 0; i <= nu; i++) { at(i, j).s = at(i, 0).s; at(i, j).t = at(0, j).t; }
    for (int side = 0; side < 2; side++) if (faces & (1 << side)) {
        float z = side ? -1.f : 1.f; vector<int> id(g.size(), -1); auto give = [&](const G& o, float worn) { return k.put(o.p + o.n * (z * thick * .5f), o.n * z, worn, o.s, o.t); }; auto whole = [&](int i, int j) { int& q = id[j * (nu + 1) + i]; if (q < 0) q = give(at(i, j), 0); return q; };
        for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) {
            const G* c[4] = {&at(i, j), &at(i + 1, j), &at(i + 1, j + 1), &at(i, j + 1)}; int in = 0; for (auto* o : c) in += o->q >= 0; if (in == 4) { k.quad(whole(i, j), whole(i + 1, j), whole(i + 1, j + 1), whole(i, j + 1)); continue; } if (!in) continue;
            vector<int> o; for (int q = 0; q < 4; q++) { const G &a = *c[q], &b = *c[(q + 1) % 4]; if (a.q >= 0) o.push_back(give(a, 0)); if ((a.q >= 0) != (b.q >= 0)) { float t = a.q / (a.q - b.q); G m; m.p = mix(a.p, b.p, t); m.n = unit(mix(a.n, b.n, t)); m.s = mix(a.s, b.s, t); m.t = mix(a.t, b.t, t); o.push_back(give(m, 1)); } } for (size_t q = 1; q + 1 < o.size(); q++) k.tri(o[0], o[q], o[q + 1]);
        }
    }
}
inline void dent(Kit& k, size_t from, V c, float r, V push) { c = k.here.out(c); push = k.here.dir(push); k.warp([=](V p) { float d = len(p - c) / r; return d < 1 ? p + push * ((1 - d * d) * (1 - d * d)) : p; }, from); }

// ---- paint
inline Ring cut(const Ring& o, P2 n, float d) { Ring r; for (size_t i = 0; i < o.size(); i++) { P2 a = o[i], b = o[(i + 1) % o.size()]; float p = dot(a, n) - d, q = dot(b, n) - d; if (p >= 0) r.push_back(a); if ((p >= 0) != (q >= 0)) r.push_back(a + (b - a) * (p / (p - q))); } return r; }  // keeps the side n points to
inline void paint(Kit& k, const Ring& o, float lift = .06f) { if (o.size() < 3) return; int b = int(k.v.size()); for (auto& p : o) k.put(V(p.x, p.y, lift), EZ, 0, p.x, p.y); for (size_t i = 1; i + 1 < o.size(); i++) k.tri(b, b + int(i), b + int(i) + 1); }  // a flat convex patch on a frame
inline void stripes(Kit& k, const Pose& f, float w, float h, float wide, float lift = .06f) { auto q = k.into(f); float s = wide * std::sqrt(2.f); for (float x = -h; x < w; x += 2 * s) { Ring o = {{x, 0}, {x + s, 0}, {x + s + h, h}, {x + h, h}}; o = cut(cut(o, {1, 0}, 0), {-1, 0}, -w); paint(k, o, lift); } }  // slanting warning stripes, lower left corner on the frame

// Letters as a sign painter draws them with a flat brush: six units high, corners cut.
inline const char* strokes(char c) {
    switch (c) {
        case 'A': return "00 05 16 36 45 40;02 42"; case 'B': return "03 06 36 45 44 33 03 00 30 41 42 33"; case 'C': return "45 36 16 05 01 10 30 41"; case 'D': return "00 06 26 44 42 20 00 01"; case 'E': return "46 06 00 40;03 33"; case 'F': return "46 06 00;03 33"; case 'G': return "45 36 16 05 01 10 30 41 43 23"; case 'H': return "00 06;40 46;03 43"; case 'I': return "00 06";
        case 'J': return "46 41 30 10 01"; case 'K': return "00 06;46 13;23 40;03 13"; case 'L': return "06 00 40"; case 'M': return "00 06 23 46 40"; case 'N': return "00 06 40 46"; case 'O': return "26 16 05 01 10 30 41 45 36 26"; case 'P': return "00 06 36 45 44 33 03"; case 'Q': return "26 16 05 01 10 30 41 45 36 26;22 40"; case 'R': return "00 06 36 45 44 33 03;23 40"; case 'S': return "45 36 16 05 04 13 33 42 41 30 10 01"; case 'T': return "06 46;26 20"; case 'U': return "06 01 10 30 41 46";
        case 'V': return "06 20 46"; case 'W': return "06 10 24 30 46"; case 'X': return "00 46;06 40"; case 'Y': return "06 23 46;23 20"; case 'Z': return "06 46 00 40"; case '0': return "26 16 05 01 10 30 41 45 36 26"; case '1': return "04 26 20"; case '2': return "05 16 36 45 44 00 40"; case '3': return "05 16 36 45 44 33 42 41 30 10 01;13 33"; case '4': return "30 36 02 42"; case '5': return "46 06 03 33 42 41 30 10 01"; case '6': return "45 36 16 05 01 10 30 41 42 33 03"; case '7': return "06 46 10"; case '8': return "13 04 05 16 36 45 44 33 13 02 01 10 30 41 42 33"; case '9': return "01 10 30 41 45 36 16 05 04 13 43";
        case '-': return "13 33"; case '.': return "00 01"; case '/': return "00 46"; case ':': return "01 02;04 05"; case '+': return "13 33;22 24"; case '?': return "05 16 36 45 44 23 22;20 21"; default: return "";
    }
}
inline float letter_step(char c) { return c == 'I' || c == '.' || c == ':' ? 2.f : c == '1' ? 4.2f : c == ' ' ? 3.4f : 5.7f; }
inline float words_wide(const string& s, float high) { float w = 0; for (char c : s) w += letter_step(c); return (w - 1.7f) * high / 6; }
// Writes on a frame (x to the right, y up, z out). align: -1 starts at the frame, 0 sits in the middle, 1 ends there. A stencil leaves bridges.
inline void words(Kit& k, const string& s, const Pose& f, float high, float bold = .9f, int align = 0, bool stencil = false, float lift = .08f) {
    auto h = k.into(f); float g = high / 6, x0 = align < 0 ? 0 : -words_wide(s, high) * (align ? 1.f : .5f), w = bold * g / 2;
    for (char c : s) {
        const char* q = strokes(c); while (*q) {
            Ring p; while (*q && *q != ';') { if (*q == ' ') { q++; continue; } p.push_back({x0 + (q[0] - '0') * g, (q[1] - '0') * g}); q += 2; } if (*q == ';') q++; int n = int(p.size()); if (n < 2) continue; bool shut = len(p[0] - p[n - 1]) < .01f;
            auto side = [&](int i) { P2 d = unit(p[i + 1] - p[i]); return P2{-d.y, d.x}; }; auto rim = [&](int i) { P2 a = i ? side(i - 1) : shut ? side(n - 2) : side(0), b = i < n - 1 ? side(i) : shut ? side(0) : side(n - 2), m = unit(a + b); return m * (w / max(dot(m, b), .4f)); };
            for (int i = 0; i + 1 < n; i++) { P2 a = p[i], b = p[i + 1], ra = rim(i), rb = rim(i + 1); auto lay4 = [&](P2 u, P2 ru, P2 v, P2 rv) { paint(k, {u - ru, v - rv, v + rv, u + ru}, lift); }; bool flat = std::fabs(a.y - b.y) < .01f && len(b - a) > 1.5f * g; if (stencil && flat) { P2 m = (a + b) * .5f, d = unit(b - a) * (g * .28f), r = side(i) * w; lay4(a, ra, m - d, r); lay4(m + d, r, b, rb); } else lay4(a, ra, b, rb); }
        }
        x0 += letter_step(c) * g;
    }
}
// Enamelled plate on a frame at its middle: rolled rim, a screw in each corner, words in rows. Letters shrink when a row would not fit.
inline void sign(Kit& k, const Pose& f, float w, float h, int ground, int ink, const vector<string>& rows, float high, float bold = 1, float thick = .35f) {
    float most = 0; for (auto& r : rows) most = max(most, words_wide(r, high) + high * .2f); high *= min(1.f, w * .86f / max(most, 1.f));
    auto q = k.into(f); int was = k.slot, tint = k.tint; k.use(ENAMEL, ground); k.prism(rounded(w, h, min(w, h) * .06f, k.fine() ? 3 : 1), 0, thick, .12f, {}, k.fine() ? 3 : 2);
    if (k.level < 2) { k.use(ENAMEL, ink); float m = min(w, h) * .035f; for (int s = 0; s < 4; s++) { float a = s % 2 ? h / 2 - m * 2 : w / 2 - m * 2, b = (s % 2 ? w : h) / 2 - m * 2; V d = s == 0 ? -EY : s == 1 ? EX : s == 2 ? EY : -EX, r = s % 2 ? EY : EX; Ring o; for (P2 c : Ring{{-a, b - m}, {a, b - m}, {a, b}, {-a, b}}) { V p = r * c.x + d * c.y; o.push_back({p.x, p.y}); } paint(k, o, thick + .05f); } }
    k.use(ENAMEL, ink); float step = high * 1.5f, y = step * (rows.size() - 1) / 2 - high / 2; for (auto& r : rows) { words(k, r, at(0, y, 0), high, bold, 0, false, thick + .06f); y -= step; }
    if (k.fine()) { k.use(STEEL); for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) k.screw(V(x * (w / 2 - w * .06f - .6f), y * (h / 2 - h * .06f - .6f), thick), EZ, .55f); } k.use(was, tint);
}
