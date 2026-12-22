// The viewing room: a small path tracer that looks at the Vielle in the game's own space (x ahead, y right, z up, centimetres).
// The workshop's `picture` mirrors left and right, and this machine is not the same on both sides.
#include <immintrin.h>
namespace view {
struct Finish { V col; float rough = .5f, metal = 0; V glow, n; };       // the surface at one spot
struct Actor { const Mesh* m = nullptr; const vector<uint16_t>* sub = nullptr; int part = -1; Pose f; V grow = V(1.f); };
typedef function<Finish(const Actor&, int sub, V p, V n, float foot)> Painter;  // p and n in the part's own space; foot: width of a pixel there in cm, 0 for a glimpse
struct Lamp { V at, u, v, col; float ball = 0; };                         // a glowing rectangle with half sides u and v, or a small ball
struct Lens { V eye, at; float fov = 40, roll = 0; };                     // fov across the picture, degrees
struct Room { vector<Lamp> lamps; function<V(V)> sky; float haze = 0, gain = 1, bloom = .04f, vignette = .25f; V hazeCol = V(1.f); };

struct World {
    struct Node { V lo; int a; V hi; int n; };                            // n > 0: that many faces from a; otherwise children a and a + 1
    struct Face { V a, e, f; int actor, tri; };
    vector<Node> node; vector<Face> face; vector<Actor> cast;
    static V place(const Actor& c, V q) { return c.f.out(q * c.grow); }
    static V local(const Actor& c, V p) { return c.f.in(p) / c.grow; }
    void add(const Actor& c) {
        int id = int(cast.size()); cast.push_back(c); face.reserve(face.size() + c.m->t.size());
        for (size_t i = 0; i < c.m->t.size(); i++) { auto& t = c.m->t[i]; V a = place(c, c.m->p[t[0]]); face.push_back({a, place(c, c.m->p[t[1]]) - a, place(c, c.m->p[t[2]]) - a, id, int(i)}); }
    }
    void build() { node.clear(); node.reserve(face.size()); node.push_back({}); if (face.size()) split(0, 0, int(face.size())); }
    void split(int id, int a, int b) {
        V lo(1e9f), hi(-1e9f), cl(1e9f), ch(-1e9f); auto mid = [](const Face& f) { return f.a + (f.e + f.f) / 3; };
        for (int i = a; i < b; i++) { auto& f = face[i]; V q = f.a + f.e, r = f.a + f.f; lo = mn(lo, mn(f.a, mn(q, r))); hi = mx(hi, mx(f.a, mx(q, r))); V c = mid(f); cl = mn(cl, c); ch = mx(ch, c); }
        node[id].lo = lo - V(1e-3f); node[id].hi = hi + V(1e-3f); node[id].a = a; node[id].n = b - a; if (b - a <= 4) return;
        const int B = 14; float best = 1e30f; int axis = -1, cut = 0; auto area = [](V l, V h) { V d = mx(h - l, V(0.f)); return d.x * d.y + d.y * d.z + d.z * d.x; };
        for (int k = 0; k < 3; k++) {
            float span = ch[k] - cl[k]; if (span < 1e-5f) continue; V bl[B], bh[B]; int cnt[B] = {}; for (int i = 0; i < B; i++) { bl[i] = V(1e9f); bh[i] = V(-1e9f); }
            for (int i = a; i < b; i++) { auto& f = face[i]; int s = min(int((mid(f)[k] - cl[k]) / span * B), B - 1); V q = f.a + f.e, r = f.a + f.f; bl[s] = mn(bl[s], mn(f.a, mn(q, r))); bh[s] = mx(bh[s], mx(f.a, mx(q, r))); cnt[s]++; }
            float left[B]; V l(1e9f), h(-1e9f); int n = 0; for (int i = 0; i < B - 1; i++) { l = mn(l, bl[i]); h = mx(h, bh[i]); n += cnt[i]; left[i] = n ? n * area(l, h) : 1e30f; }
            l = V(1e9f); h = V(-1e9f); n = 0; for (int i = B - 1; i > 0; i--) { l = mn(l, bl[i]); h = mx(h, bh[i]); n += cnt[i]; float c = n ? left[i - 1] + n * area(l, h) : 1e30f; if (c < best) { best = c; axis = k; cut = i; } }
        }
        int m = (a + b) / 2;
        if (axis >= 0) { float span = ch[axis] - cl[axis], base = cl[axis]; m = int(std::partition(face.begin() + a, face.begin() + b, [&](const Face& f) { return min(int((mid(f)[axis] - base) / span * B), B - 1) < cut; }) - face.begin()); }
        if (m == a || m == b) m = (a + b) / 2;
        int k = int(node.size()); node.push_back({}); node.push_back({}); node[id].a = k; node[id].n = 0; split(k, a, m); split(k + 1, m, b);
    }
    // Nearest face in (0, far), or -1. With ANY the first one found will do.
    template <bool ANY> int walk(V o, V d, float& far, float* bu = nullptr, float* bv = nullptr) const {
        for (int k = 0; k < 3; k++) if (std::fabs(d[k]) < 1e-8f) d[k] = 1e-8f;
        __m128 O = _mm_setr_ps(o.x, o.y, o.z, 0), I = _mm_setr_ps(1 / d.x, 1 / d.y, 1 / d.z, 0); int st[72], n = 0, best = -1; st[n++] = 0;
        auto gap = [&](int i) {
            const Node& N = node[i]; __m128 a = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(&N.lo.x), O), I), b = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(&N.hi.x), O), I), l = _mm_min_ps(a, b), h = _mm_max_ps(a, b);
            float t0 = _mm_cvtss_f32(_mm_max_ss(_mm_max_ss(l, _mm_shuffle_ps(l, l, 1)), _mm_shuffle_ps(l, l, 2))), t1 = _mm_cvtss_f32(_mm_min_ss(_mm_min_ss(h, _mm_shuffle_ps(h, h, 1)), _mm_shuffle_ps(h, h, 2)));
            t0 = max(t0, 0.f); return t0 <= min(t1, far) ? t0 : 1e30f;
        };
        if (node.empty() || gap(0) > 1e29f) return -1;
        while (n) {
            const Node& N = node[st[--n]];
            if (!N.n) { float g = gap(N.a), h = gap(N.a + 1); int p = N.a, q = N.a + 1; if (h < g) { std::swap(g, h); std::swap(p, q); } if (h < 1e29f) st[n++] = q; if (g < 1e29f) st[n++] = p; continue; }
            for (int i = N.a; i < N.a + N.n; i++) {
                const Face& f = face[i]; V P = cross(d, f.f); float det = dot(f.e, P); if (std::fabs(det) < 1e-12f) continue; float q = 1 / det; V T = o - f.a; float u = dot(T, P) * q; if (u < 0 || u > 1) continue;
                V R = cross(T, f.e); float v = dot(d, R) * q; if (v < 0 || u + v > 1) continue; float z = dot(f.f, R) * q; if (z > 1e-3f && z < far) { far = z; best = i; if (bu) { *bu = u; *bv = v; } if (ANY) return i; }
            }
        }
        return best;
    }
};

inline bool sound(V a) { uint32_t b[3]; memcpy(b, &a, 12); for (uint32_t k : b) if ((k & 0x7f800000u) == 0x7f800000u) return false; return true; }  // no infinities or broken numbers
struct Dice { uint32_t s; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.f / 16777216.f); } };
inline void basis(V n, V& a, V& b) { a = unit(cross(n, std::fabs(n.z) < .9f ? V(0, 0, 1) : V(1, 0, 0))); b = cross(n, a); }
inline V mirror_(V d, V n) { return d - n * (2 * dot(d, n)); }

struct Studio {
    World world; Painter paint; Room room;
    struct Spot { Finish f; V p, g; float far = -1; };                    // what a ray met; g: true face direction
    Spot meet(V o, V d, float foot) const {
        Spot s; float far = 1e6f, u, v; int i = world.walk<false>(o, d, far, &u, &v); if (i < 0) return s;
        auto& F = world.face[i]; auto& c = world.cast[F.actor]; auto& t = c.m->t[F.tri]; s.far = far; s.p = o + d * far; s.g = unit(cross(F.f, F.e)); if (dot(s.g, d) > 0) s.g = -s.g;
        V n = unit(c.m->n[t[0]] * (1 - u - v) + c.m->n[t[1]] * u + c.m->n[t[2]] * v);
        s.f = paint(c, c.sub ? (*c.sub)[F.tri] : 0, World::local(c, s.p), n, foot * far); s.f.n = unit(c.f.dir(s.f.n / c.grow)); if (dot(s.f.n, s.g) < 0) s.f.n = -s.f.n;
        if (dot(s.f.n, d) > -.02f) s.f.n = unit(s.f.n - d * (dot(s.f.n, d) + .02f));
        return s;
    }
    static V fresnel(V f0, float c) { float k = std::pow(1 - sat(c), 5.f); return f0 + (V(1.f) - f0) * k; }
    // Light leaving toward v for light arriving from l, split into matt and shine; pdf of picking l by `pick`.
    struct Bounce { V matt, shine; float pdf = 0; };
    static float chance(const Finish& f) { V f0 = mix(V(.045f), f.col, f.metal); float s = max(f0.x, max(f0.y, f0.z)) + .12f, d = (1 - f.metal) * max(f.col.x, max(f.col.y, f.col.z)) + .02f; return s / (s + d); }
    static Bounce scatter(const Finish& f, V v, V l) {
        Bounce b; V n = f.n; float nl = dot(n, l), nv = max(dot(n, v), 1e-3f); if (nl <= 0) return b; V h = unit(v + l); float nh = max(dot(n, h), 0.f), vh = max(dot(v, h), 1e-3f), a = max(f.rough * f.rough, .003f), a2 = a * a, q = nh * nh * (a2 - 1) + 1, D = a2 / (PI * q * q);
        float k = a * .5f, G = 1 / ((nl * (1 - k) + k) * (nv * (1 - k) + k) * 4); V F = fresnel(mix(V(.045f), f.col, f.metal), vh); float c = chance(f);
        b.shine = F * (D * G * nl); b.matt = (V(1.f) - F) * ((1 - f.metal) * nl / PI); b.pdf = c * D * nh / (4 * vh) + (1 - c) * nl / PI; return b;  // matt still has to be multiplied by the colour
    }
    static V pick(const Finish& f, V v, float a, float b, float c) {
        V x, y; basis(f.n, x, y); float t = 2 * PI * a;
        if (c < chance(f)) { float r = max(f.rough * f.rough, .003f), z = std::sqrt((1 - b) / (1 + (r * r - 1) * b)), s = std::sqrt(max(1 - z * z, 0.f)); V h = x * (s * std::cos(t)) + y * (s * std::sin(t)) + f.n * z; return -mirror_(v, h); }
        float s = std::sqrt(b); return x * (s * std::cos(t)) + y * (s * std::sin(t)) + f.n * std::sqrt(1 - b);
    }
    // Light from the lamps at one spot.
    void direct(const Spot& s, V v, Dice& dice, V& matt, V& shine, bool both) const {
        for (auto& L : room.lamps) {
            V to; float pdf, dist; V e = L.col;
            if (L.ball > 0) { V c = L.at - s.p; float d = len(c); V z = c / d, x, y; basis(z, x, y); float sm = min(L.ball / d, .999f), cm = std::sqrt(1 - sm * sm), ct = mix(1.f, cm, dice()), st = std::sqrt(max(1 - ct * ct, 0.f)), a = 2 * PI * dice(); to = x * (st * std::cos(a)) + y * (st * std::sin(a)) + z * ct; pdf = 1 / (2 * PI * max(1 - cm, 1e-6f)); dist = d - L.ball * 1.3f; }
            else { V q = L.at + L.u * (dice() * 2 - 1) + L.v * (dice() * 2 - 1) - s.p, n = cross(L.u, L.v); float ar = len(n) * 4; n = unit(n); dist = len(q); to = q / dist; float c = std::fabs(dot(n, to)); if (c < 1e-3f) continue; pdf = dist * dist / (c * ar); dist -= .05f; }
            if (dot(to, s.g) <= 0) continue; Bounce b = scatter(s.f, v, to); if (b.pdf <= 0) continue; float far = dist; if (far <= 0 || world.walk<true>(s.p + s.g * .02f, to, far) >= 0) continue;
            float w = both && L.ball <= 0 ? pdf / (pdf + b.pdf) : 1; float air = std::exp(-room.haze * dist); matt += b.matt * e * (w * air / pdf); shine += b.shine * e * (w * air / pdf);
        }
    }
    // A ray that leaves the room sees the sky, or a lamp on the way.
    bool lampAt(V o, V d, float far, V& col, float& pdf) const {
        bool got = false; for (auto& L : room.lamps) { if (L.ball > 0) continue; V n = unit(cross(L.u, L.v)); float c = dot(n, d); if (std::fabs(c) < 1e-4f) continue; float t = dot(L.at - o, n) / c; if (t <= 0 || t >= far) continue; V q = o + d * t - L.at; float a = dot(q, L.u) / len2(L.u), b = dot(q, L.v) / len2(L.v); if (std::fabs(a) > 1 || std::fabs(b) > 1) continue; far = t; col = L.col; pdf = t * t / (std::fabs(c) * len(cross(L.u, L.v)) * 4); got = true; }
        return got;
    }
};

// One picture. `spots` rays per pixel for the shape, `rays` for the light. Returns 8 bit RGB.
struct Film { int w, h; vector<V> matt, shine, air, col, spec, glow, nor; vector<float> far, m2; };
inline vector<uint8_t> develop(Film& F, const Room& R, int clean);
inline vector<uint8_t> expose(const Studio& S, const Lens& L, int W, int H, int rays, int clean = 4, uint32_t seed = 1) {
    Film F; F.w = W; F.h = H; size_t N = size_t(W) * H; for (auto* v : {&F.matt, &F.shine, &F.air, &F.col, &F.spec, &F.glow, &F.nor}) v->assign(N, V()); F.far.assign(N, 0); F.m2.assign(N, 0);
    V f = unit(L.at - L.eye), r = unit(cross(V(0, 0, 1), f)), u = cross(f, r); { float a = L.roll * PI / 180; V r2 = r * std::cos(a) + u * std::sin(a); u = u * std::cos(a) - r * std::sin(a); r = r2; } float px = 2 * std::tan(L.fov * PI / 360) / W;
#pragma omp parallel for schedule(dynamic, 1)
    for (int ty = 0; ty < (H + 15) / 16; ty++) for (int y = ty * 16; y < min(H, ty * 16 + 16); y++) for (int x = 0; x < W; x++) {
        size_t c = size_t(y) * W + x; Dice dice{(uint32_t(c) * 2654435761u ^ seed * 40503u) | 1}; for (int k = 0; k < 4; k++) dice();
        const int A = 4; Studio::Spot spot[A]; V way[A]; int hits = 0;
        for (int k = 0; k < A; k++) {
            float sx = (x + (k & 1) * .5f + .5f * dice() - W * .5f) * px, sy = (H * .5f - y - (k >> 1) * .5f - .5f * dice()) * px; way[k] = unit(f + r * sx + u * sy); spot[k] = S.meet(L.eye, way[k], px); auto& s = spot[k];
            if (s.far < 0) { V e = S.room.sky(way[k]); F.glow[c] += e * .25f; F.far[c] += 1e4f * .25f; F.nor[c] += -way[k] * .25f; continue; }
            hits++; float air = std::exp(-S.room.haze * s.far); F.col[c] += s.f.col * ((1 - s.f.metal) * air * .25f); F.spec[c] += mix(V(.045f), s.f.col, s.f.metal) * (air * .25f); F.glow[c] += s.f.glow * (air * .25f); F.nor[c] += s.f.n * .25f; F.far[c] += s.far * .25f;
        }
        V matt, shine, air; float sq = 0; int got = 0;
        for (int i = 0; i < rays; i++) {
            auto& s = spot[i % A]; V d = way[i % A];
            if (S.room.haze > 0) for (auto& B : S.room.lamps) {  // light caught by the dust between the eye and the wall
                float end = s.far < 0 ? 4000.f : s.far, t0 = clampf(dot(B.at - L.eye, d), 0, end); V near_ = L.eye + d * t0; float gap = max(len(near_ - B.at), 6.f), a = std::atan2(-t0, gap), b = std::atan2(end - t0, gap), th = mix(a, b, dice()), t = t0 + gap * std::tan(th); V p = L.eye + d * t, to = B.at + B.u * (dice() * 2 - 1) + B.v * (dice() * 2 - 1) - p; float dist = len(to), pdf = gap / ((b - a) * (gap * gap + (t - t0) * (t - t0)));
                to = to / dist; float far = dist - max(B.ball * 1.3f, .05f); if (far > 0 && S.world.walk<true>(p, to, far) >= 0) continue; float face = B.ball > 0 ? PI * B.ball * B.ball : 4 * std::fabs(dot(cross(B.u, B.v), to)); air += S.room.hazeCol * B.col * (S.room.haze * std::exp(-S.room.haze * (t + dist)) * face / (4 * PI * dist * dist * pdf));
            }
            if (s.far < 0) continue;
            V m, g, v = -d; S.direct(s, v, dice, m, g, true); V l = S.pick(s.f, v, dice(), dice(), dice()); auto b = S.scatter(s.f, v, l);
            if (b.pdf > 1e-6f && dot(l, s.g) > 0) {
                V o = s.p + s.g * .02f, e; Studio::Spot t = S.meet(o, l, 0); float pdf; V lc; float end = t.far < 0 ? 1e6f : t.far;
                if (S.lampAt(o, l, end, lc, pdf)) e = lc * (b.pdf / (b.pdf + pdf)); else if (t.far < 0) e = S.room.sky(l); else { V m2, g2; S.direct(t, -l, dice, m2, g2, false); V n = t.f.n; e = t.f.glow + m2 * t.f.col + g2 * .6f + (S.room.sky(n) * .45f + S.room.sky(V(0, 0, 1)) * .1f) * mix(t.f.col, V(.05f), t.f.metal * .5f) * .55f; }
                float k = 1 / b.pdf; V e2 = e * k; m += b.matt * e2; g += b.shine * e2;
            }
            V f0 = mix(V(.045f), s.f.col, s.f.metal); g = g / (f0 + V(.01f)); float top = max(g.x, max(g.y, g.z)); if (top > 90) g = g * (90 / top); top = max(m.x, max(m.y, m.z)); if (top > 60) m = m * (60 / top);
            if (!sound(m) || !sound(g)) continue;
            matt += m; shine += g; float lum = dot(m, V(.3f, .6f, .1f)) + dot(g, V(.3f, .6f, .1f)) * .2f; sq += lum * lum; got++;
        }
        if (got) { F.matt[c] = matt / float(got); F.shine[c] = shine / float(got); float lum = dot(F.matt[c], V(.3f, .6f, .1f)) + dot(F.shine[c], V(.3f, .6f, .1f)) * .2f; F.m2[c] = max(sq / got - lum * lum, 0.f) / got; } F.air[c] = air / float(max(rays, 1));
    }
    return develop(F, S.room, clean);
}
inline vector<uint8_t> develop(Film& F, const Room& R, int clean) {
    int W = F.w, H = F.h; size_t N = size_t(W) * H; static const float K[3] = {.375f, .25f, .0625f};
    for (auto& n : F.nor) n = unit(n);
    // Smooths the light, never the surface: neighbours count when they face the same way at the same depth and are about as bright as the noise allows.
    for (int pass = 0; pass < clean; pass++) {
        int step = 1 << pass; vector<V> a = F.matt, b = F.shine, e = F.air; vector<float> q = F.m2;
#pragma omp parallel for schedule(dynamic, 8)
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            size_t c = size_t(y) * W + x; V m, g, h; float wm = 0, wg = 0, wh = 0, v = 0, lc = dot(a[c], V(.3f, .6f, .1f)), lg = dot(b[c], V(.3f, .6f, .1f)), sd = 2.2f * std::sqrt(q[c]) + .004f; bool solid = F.far[c] < 5e3f;
            for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) {
                int X = x + i * step, Y = y + j * step; if (X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t o = size_t(Y) * W + X; float k = K[abs(i)] * K[abs(j)]; float wd = std::exp(-std::fabs(F.far[o] - F.far[c]) / (.012f * F.far[c] * step + 1.f)); h += e[o] * (k * wd); wh += k * wd; if (!solid || F.far[o] > 5e3f) continue;
                float n = max(dot(F.nor[o], F.nor[c]), 0.f); n = std::pow(n, 48.f) * wd * k; float w1 = n * std::exp(-std::fabs(dot(a[o], V(.3f, .6f, .1f)) - lc) / (sd * 2 + .05f * lc)), w2 = n * std::exp(-std::fabs(dot(b[o], V(.3f, .6f, .1f)) - lg) / (sd * 6 + .12f * lg + .01f)); m += a[o] * w1; wm += w1; g += b[o] * w2; wg += w2; v += q[o] * w1 * w1;
            }
            if (wm > 1e-6f) { F.matt[c] = m / wm; F.m2[c] = v / (wm * wm); } if (wg > 1e-6f) F.shine[c] = g / wg; if (wh > 0) F.air[c] = h / wh;
        }
    }
    vector<V> pic(N); for (size_t c = 0; c < N; c++) pic[c] = (F.matt[c] * F.col[c] + F.shine[c] * (F.spec[c] + V(F.far[c] < 5e3f ? .01f : 0)) + F.glow[c] + F.air[c]) * R.gain;
    if (R.bloom > 0) {  // light spills in the eye
        int s = 4, w = W / s, h = H / s; vector<V> small(size_t(w) * h), t; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { V o; for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) o += pic[size_t(y * s + j) * W + x * s + i]; small[size_t(y) * w + x] = mn(o / float(s * s), V(40.f)); }
        vector<V> sum(small.size()); for (int rad : {2, 8, 26}) { t = small; for (int pass = 0; pass < 2; pass++) for (int ax = 0; ax < 2; ax++) { vector<V> o(t.size());
#pragma omp parallel for
                    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { V q; float n = 0; for (int i = -rad; i <= rad; i++) { int X = ax ? x : x + i, Y = ax ? y + i : y; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; float k = 1 - std::fabs(i / float(rad + 1)); q += t[size_t(Y) * w + X] * k; n += k; } o[size_t(y) * w + x] = q / n; } t = o; } for (size_t i = 0; i < t.size(); i++) sum[i] += t[i] / 3; }
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float fx = clampf((x + .5f) / s - .5f, 0, w - 1.001f), fy = clampf((y + .5f) / s - .5f, 0, h - 1.001f); int i = int(fx), j = int(fy); fx -= i; fy -= j; auto at = [&](int a, int b) { return sum[size_t(min(b, h - 1)) * w + min(a, w - 1)]; }; V b = mix(mix(at(i, j), at(i + 1, j), fx), mix(at(i, j + 1), at(i + 1, j + 1), fx), fy); size_t c = size_t(y) * W + x; pic[c] = mix(pic[c], b, R.bloom); }
    }
    vector<uint8_t> out(N * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t c = size_t(y) * W + x; float dx = (x + .5f) / W - .5f, dy = ((y + .5f) / H - .5f) * H / W, k = 1 - R.vignette * 3.2f * (dx * dx + dy * dy); for (int a = 0; a < 3; a++) { float g = max(pic[c][a] * k, 0.f); g = g * (2.51f * g + .03f) / (g * (2.43f * g + .59f) + .14f); g = std::pow(sat(g), 1 / 2.2f) * 255 + (Hash(x, y, a) - .5f); out[c * 3 + a] = uint8_t(clampf(g + .5f, 0, 255)); } }
    return out;
}
struct Sheet {  // several pictures on one page
    int w, h, cols, rows; vector<uint8_t> px; int next = 0;
    Sheet(int w_, int h_, int cols_, int rows_) : w(w_), h(h_), cols(cols_), rows(rows_), px(size_t(w_ * cols_) * (h_ * rows_) * 3) {}
    void put(const vector<uint8_t>& im) { int X = next % cols * w, Y = next / cols * h; next++; for (int y = 0; y < h; y++) memcpy(&px[(size_t(Y + y) * w * cols + X) * 3], &im[size_t(y) * w * 3], size_t(w) * 3); }
    void save(const string& path) const { FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("cannot write %s\n", path.c_str()); return; } fprintf(f, "P6\n%d %d\n255\n", w * cols, h * rows); fwrite(px.data(), 1, px.size(), f); fclose(f); }
};

// Only the shape, black on light: how much of each pixel it covers.
inline vector<uint8_t> outline(const World& w, const Lens& L, int W, int H, V paper = V(214, 206, 190)) {
    vector<uint8_t> o(size_t(W) * H * 3); V f = unit(L.at - L.eye), r = unit(cross(V(0, 0, 1), f)), u = cross(f, r); float px = 2 * std::tan(L.fov * PI / 360) / W;
#pragma omp parallel for schedule(dynamic, 4)
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int n = 0; for (int k = 0; k < 25; k++) { float far = 1e6f; n += w.walk<true>(L.eye, unit(f + r * ((x + (k % 5 + .5f) * .2f - W * .5f) * px) + u * ((H * .5f - y - (k / 5 + .5f) * .2f) * px)), far) >= 0; } float a = n / 25.f; V c = mix(paper, V(12, 12, 14), a); for (int k = 0; k < 3; k++) o[(size_t(y) * W + x) * 3 + k] = uint8_t(c[k]); }
    return o;
}
}
