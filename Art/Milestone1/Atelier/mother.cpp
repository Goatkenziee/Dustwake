// The Carillon: a church bell that learned to walk. A timber headstock on four long legs carries the bell; when it calls,
// the bell swings up and the mouth faces you. Bellmother is the same machine half as large again, hung with small bells.
//   build.sh mother [only=NAME]      writes Saved/Atelier/mother_{bell,clapper,stock,thigh,shin,small}_0..2.mdl, each about its own joint
#include "atelier.h"
#include "wear.inl"

static const float LT = 190, LS = 345;
static const vector<V> PROFILE = Spline({V(0, -20, 0), V(22, -20.5f, 0), V(32, -24, 0), V(36.5f, -33, 0), V(37.5f, -48, 0), V(39.5f, -76, 0), V(44, -106, 0), V(52, -132, 0), V(62.5f, -151, 0), V(72, -163, 0), V(73.5f, -166.5f, 0), V(70.5f, -168, 0), V(62, -159, 0), V(53, -146, 0), V(45, -128, 0), V(38.5f, -104, 0), V(34.5f, -76, 0), V(32.5f, -48, 0), V(31, -36, 0), V(26, -28.5f, 0), V(0, -27, 0)}, 5);
static float wallAt(float z) { float best = 0; for (size_t i = 0; i + 1 < PROFILE.size() / 2 + 3; i++) { const V &a = PROFILE[i], &b = PROFILE[i + 1]; if ((a.y - z) * (b.y - z) <= 0 && a.y != b.y) best = max(best, a.x + (b.x - a.x) * (z - a.y) / (b.y - a.y)); } return best; }
static float turned(V p) { return Poly2(len(p.x, p.y), p.z, PROFILE); }
static float holes(V p) { float a = std::atan2(p.x, std::fabs(p.y)), s = (std::fabs(a) - .52f) * 41; return fhole(s / 8.6f, (p.z + 86) / 8.6f) * 8.6f; }
static float bell(V p) {
    float r = len(p.x, p.y), d = turned(p) + .35f * Noise(p * .05f); for (float z : {-37.f, -41.5f, -121.f, -125.5f, -141.f}) d = Us(d, len(r - wallAt(z), p.z - z) - 1.0f, 1.2f);
    float h = holes(p); if (r > 30) { d = Us(d, max(h - 3.0f, turned(p) - .9f), 1.0f); d = Ds(d, h, .5f); }
    static const vector<V> c1 = {V(-16, -168, 0), V(-13, -150, 0), V(-17, -139, 0), V(-11, -126, 0)}, c2 = {V(-17, -139, 0), V(-23, -131, 0)}; if (p.y > 0) d = D(d, min(Curve(V(p.x, p.z, 0), c1, .30f), Curve(V(p.x, p.z, 0), c2, .22f)));
    return d;
}
static float glyphs(V p) {  // a frozen waveform cast around the waist
    float r = len(p.x, p.y), a = std::atan2(p.y, p.x), n = 72, k = std::round(a * n / (2 * PI)), s = (a - k * 2 * PI / n) * 45; int i = int(k) + 40; float h = 1.0f + 4.2f * std::fabs(std::sin(i * .47f) * std::sin(i * .173f + 1)) + 1.1f * Hash(i, 3, 3); return Slab(Box2(s, p.z + 131.5f - 0, 1.15f, h, .5f), max(turned(p), wallAt(p.z) - .6f - r), -.5f, 1.15f, .4f);
}
static float strut(V p, V a, V b, float w0, float w1, float t0, float t1, float r, V side) {  // a tapered flat beam
    V d = b - a; float L = len(d), k = clampf(dot(p - a, d) / (L * L), 0, 1); V z = d / L, x = unit(side - z * dot(side, z)), y = cross(z, x), q = p - a; float h = dot(q, z) - L * .5f; return Ext(Box2(dot(q, x), dot(q, y), mix(w0, w1, k), mix(t0, t1, k), r), h, L * .5f, r) * .92f;
}

int main(int argc, char** argv) {
    string only; for (int i = 1; i < argc; i++) { string a = argv[i]; if (a.substr(0, 5) == "only=") only = a.substr(5); }
    double t0 = omp_get_wtime(); const string O = "Saved/Atelier/"; Skin none = [](Vert&) {}; struct Piece { string name; Kit k; vector<Model> m = vector<Model>(3); }; vector<Piece> all(6); const char* N[6] = {"bell", "clapper", "stock", "thigh", "shin", "small"}; for (int i = 0; i < 6; i++) all[i].name = N[i];
    auto add = [&](int i, const char* n, int slot, int budget, float cell, V lo, V hi, Fn f) -> Part& { return all[i].k.one(n, slot, budget, cell, lo, hi, f, none); };

    // ---- the bell
    V bl(-78, -78, -172), bh(78, 78, -16);
    add(0, "shell", BONE, 9000, .85f, bl, bh, [](V p) { return max(bell(p), max(min(wallAt(p.z) - 2.4f - len(p.x, p.y), 18 - p.z - 46), -165.5f - p.z)); });
    add(0, "liner", OXIDE, 3000, .9f, bl, V(78, 78, -30), [](V p) { float r = len(p.x, p.y), t = turned(p), in = max(max(t - .7f, r - wallAt(p.z) + 2.0f), -165.5f - p.z); V k = Around(p, 24); in = Us(in, max(max(t - 2.0f, max(std::fabs(k.y) - .8f, r - wallAt(p.z) + 2.6f)), max(p.z + 52, -146 - p.z)), .8f); return Ds(in, holes(p), .4f); });
    add(0, "lip", BRASS, 1800, .7f, bl, V(78, 78, -150), [](V p) { float r = len(p.x, p.y); return max(Slab(std::fabs(p.z + 156.5f) - 4.6f, turned(p), -.4f, .8f, .4f), wallAt(p.z) - 1.2f - r); });
    add(0, "bead", BRASS, 1500, .5f, V(-78, -78, -172), V(78, 78, -160), [](V p) { return len(len(p.x, p.y) - 71.2f, (p.z + 165.8f) * .9f) - 2.9f; });
    add(0, "glyphs", BRASS, 2600, .42f, bl, V(78, 78, -120), glyphs);
    add(0, "throat", STEEL, 2200, .7f, V(-36, -36, -100), V(36, 36, -24), [](V p) { float r = len(p.x, p.y), d = 1e9f; for (int i = 0; i < 4; i++) { float z = -40 - 13.f * i, R = 17 + 2.6f * i; d = min(d, len(r - R, p.z - z) - 1.6f); } V k = Around(p, 6); V a(k.x, k.y, k.z); d = min(d, Cap(a, V(14, 0, -30), V(27.5f, 0, -86), 1.15f)); return Us(d, Ext(r - 13, p.z + 32, 5, 1.2f), 1.5f); });
    add(0, "heart", EMBER, 500, .8f, V(-16, -16, -48), V(16, 16, -34), [](V p) { return Ell(p - V(0, 0, -38), V(11, 11, 5.5f)); });
    add(0, "canons", STEEL, 1800, .55f, V(-22, -22, -26), V(22, 22, 9), [](V p) { float d = 1e9f; for (int i = 0; i < 3; i++) { float a = i * PI / 3 + PI / 6; V q(p.x * std::cos(a) + p.y * std::sin(a), -p.x * std::sin(a) + p.y * std::cos(a), p.z + 14); d = min(d, max(len(len(q.x, q.z) - 13.5f, q.y) - 2.7f, -q.z - 9)); } d = min(d, Ext(len(p.x, p.y) - 18.5f, p.z + 20.5f, 2.0f, .8f)); V r(p.y, p.z, p.x); return min(d, Ext(len(r.x, r.y) - 8.6f, r.z, 6, 1)); });
    // ---- the clapper, with the eye in its ball
    add(1, "rod", BRASS, 900, .5f, V(-15, -15, -166), V(15, 15, -24), [](V p) { float d = Taper(p, V(0, 0, -30), V(0, 0, -138), 2.2f, 3.6f); d = Us(d, Tor(V(p.x, p.z + 30, p.y), 4.2f, 1.6f), .8f); for (float z : {-58.f, -96.f, -128.f}) d = Us(d, Ext(len(p.x, p.y) - 5.0f, p.z - z, 1.5f, .6f), .6f); return d; });
    add(1, "ball", GUNMETAL, 1500, .5f, V(-17, -17, -168), V(17, 17, -132), [](V p) { V q = p - V(0, 0, -148); float d = Sph(q, 13.5f); d = Is(d, -q.z - 9.5f, 1.4f); d = Groove(d, q.z, .7f, .5f); V k = Around(q, 8); d = Ds(d, Cap(k, V(13.6f, 0, -6), V(13.6f, 0, 6), 1.2f), .4f); return Ds(d, max(len(q.x, q.y) - 7.2f, q.z + 5.0f), .5f); });
    add(1, "bezel", BRASS, 800, .4f, V(-12, -12, -162), V(12, 12, -150), [](V p) { V q = p - V(0, 0, -157.6f); float r = len(q.x, q.y), d = len(r - 8.0f, q.z) - 1.05f; V k = Around(q, 8); return min(d, Cap(k, V(8, 0, -.4f), V(3.2f, 0, -2.4f), .55f)); });
    add(1, "eye", EMBER, 400, .5f, V(-9, -9, -162), V(9, 9, -150), [](V p) { return Ell(p - V(0, 0, -154.5f), V(7.2f, 7.2f, 3.4f)); });

    // ---- the headstock: old oak in iron straps, a casting that carries the hips, the rank of pipes and the minds it has taken
    V sl(-104, -74, -26), sh(104, 74, 60);
    add(2, "timber", WALNUT, 2600, .8f, V(-92, -22, 4), V(92, 22, 46), [](V p) { float t = std::fabs(p.x) / 84, h = 15.5f - 4.5f * t * t; float d = Box(p - V(0, 0, 24.5f - 1.5f * t * t), V(86, 12.5f, h), 2.2f) * .93f; d += .22f * Noise(V(p.x * .03f, p.y * .5f, p.z * .5f)) + .10f * std::sin(p.z * 1.7f + 2 * Noise(V(p.x * .05f, p.y * .2f, 1))); float ck = max(std::fabs(p.z - 27 - 2.0f * std::sin(p.x * .05f)) - .30f, std::fabs(p.x - 38) - 26); return D(d, max(ck, 10.5f - p.y)); });
    add(2, "straps", STEEL, 3400, .6f, V(-92, -24, -2), V(92, 24, 48), [](V p) { float t = std::fabs(p.x) / 84, h = 15.5f - 4.5f * t * t, d = Box(p - V(0, 0, 24.5f - 1.5f * t * t), V(86.8f, 13.4f, h + .9f), 2.6f) * .93f, k = std::fabs(p.x), b = min(std::fabs(k - 14) - 3.4f, min(std::fabs(k - 46) - 3.0f, std::fabs(k - 80) - 3.8f)); d = max(d, b); V s(std::fabs(k - 46) < 16 ? k - 46 : std::fabs(k - 80) < 14 ? k - 80 : k - 14, std::fabs(p.z - 24) - 8.5f, std::fabs(p.y) - 13.6f); return min(d, Ext(len(Around(V(s.x, s.y, 0), 6).x, 0) - 1.7f, s.z, 1.0f, .3f)); });
    add(2, "axle", STEEL, 900, .6f, V(-84, -12, -12), V(84, 12, 12), [](V p) { V r(p.y, p.z, p.x); float d = Ext(len(r.x, r.y) - 5.0f, r.z, 76, 1.0f); return min(d, Ext(len(Around(r, 6).x, 0) - 7.6f, std::fabs(r.z) - 78, 3.2f, .8f)); });
    add(2, "bearings", BRASS, 2200, .55f, V(-78, -20, -14), V(78, 20, 14), [](V p) { V q(std::fabs(p.x) - 62, p.y, p.z), r(q.y, q.z, q.x); float d = Ext(len(r.x, r.y) - 10.5f, r.z, 6.2f, 1.2f); d = Us(d, Box(q - V(0, 0, 6), V(5.6f, 15, 4), 1.4f), 2); d = Us(d, Ext(len(r.x, r.y) - 12, std::fabs(r.z) - 4.6f, 1.2f, .5f), .5f); d = min(d, Ext(len(q.x, std::fabs(q.y) - 12.4f) - 1.9f, q.z - 10.6f, 1.2f, .4f)); return min(d, Us(Cyl(q - V(0, 0, 12), 3, 1.9f, .4f), Sph(q - V(0, 0, 15.5f), 1.7f), .6f)); });
    add(2, "casting", OXIDE, 6400, .85f, sl, sh, [](V p) {
        V q(std::fabs(p.x), std::fabs(p.y), p.z); static const vector<V> arm = Spline({V(52, 0, 11), V(66, 16, 12), V(76, 34, 10), V(80, 50, 2)}, 6), rail = Spline({V(80, 50, 2), V(58, 57, 9), V(28, 59, 12), V(-2, 59.5f, 12.5f)}, 6); float d = Us(Curve(q, arm, 6.4f), Curve(q, rail, 5.0f), 5);
        V h = q - V(80, 50, 2); V n = unit(V(.62f, .78f, 0)); Pose f = aim(V(80, 50, 2), n, V(0, 0, 1)); V r = f.in(q); d = Us(d, Ext(len(r.x, r.y) - 13.5f, r.z, 7.5f, 1.8f), 3); d = Ds(d, max(len(r.x, r.y) - 9.6f, 4 - r.z), .8f); (void)h;
        d = Us(d, Box(q - V(66, 0, 19), V(9.5f, 17.5f, 19), 3), 2.5f); d = Ds(d, Box(q - V(66, 0, 25), V(12, 13.6f, 16.6f), 2.2f), .6f); float rib = max(std::fabs(Curve(q, rail, 0)) - 6.6f, std::fabs(Rep(q.x, 14, 0, 3)) - .9f); return Us(d, max(rib, q.y - 66), .8f); });
    add(2, "hipcaps", BRASS, 1600, .55f, sl, sh, [](V p) { V q(std::fabs(p.x), std::fabs(p.y), p.z); Pose f = aim(V(80, 50, 2), unit(V(.62f, .78f, 0)), V(0, 0, 1)); V r = f.in(q); float d = Sph(r - V(0, 0, 3), 9.2f); d = min(d, len(len(r.x, r.y) - 12.2f, r.z - 7.4f) - 1.3f); V k = Around(r, 8); return min(d, Ext(len(k.x - 12.0f, k.y) - 1.25f, r.z - 8.2f, .9f, .3f)); });
    struct Q { float x, r, h; int slot; }; static const vector<Q> rank = {{-39, 4.6f, 62, STEEL}, {-27.5f, 5.4f, 84, BRASS}, {-14.5f, 6.2f, 108, STEEL}, {0, 7.0f, 132, BRASS}, {14.5f, 6.2f, 112, STEEL}, {27.5f, 5.4f, 78, BRASS}, {39, 4.6f, 70, STEEL}};
    for (auto& k : rank) {
        Pose f; f.m[2] = unit(V(k.x * .0045f, -.20f, 1)); f.m[1] = unit(V(k.x * .012f, 1, 0) - f.m[2] * dot(V(k.x * .012f, 1, 0), f.m[2])); f.m[0] = cross(f.m[1], f.m[2]); f.t = V(k.x, -21, 34); V a = f.t, b = f.out(V(0, 0, k.h)); V lo = mn(a, b) - V(9), hi = mx(a, b) + V(9);
        auto tube = [=](V p, int part) { V q = f.in(p); float R = k.r, L = k.h, rr = len(q.x, q.y), m0 = 20 + R * 1.6f, m1 = m0 + R * 1.1f; if (part) return Box(q - V(0, -.1f * R, (m0 + m1) * .5f), V(R * .66f, .5f, R * .7f), .3f);
            float d = Is(rr - R * mix(.36f, 1, sat(q.z / 16)), std::fabs(q.z - L * .5f) - L * .5f, .5f), up = q.z - m1, dn = m0 - q.z, half = .72f * R, lu = std::fabs(q.x) - half * std::sqrt(sat(1 - up / (3.6f * R))), ld = std::fabs(q.x) - half * std::sqrt(sat(1 - dn / (2.0f * R)));
            if (q.y > 0) { if (up > -.3f && up < 3.6f * R) d = max(d, min(q.y - R * (.62f + .09f * up / R), -lu)); if (dn > -.3f && dn < 2 * R) d = max(d, min(q.y - R * (.66f + .13f * dn / R), -ld)); }
            d = D(d, max(rr - R + .8f, L - 16 - q.z)); d = Ds(d, max(max(std::fabs(q.x) - half, std::fabs(q.z - (m0 + m1) * .5f) - (m1 - m0) * .5f), .05f * R - q.y), .2f); d = min(d, Box(V(std::fabs(q.x) - half - .4f, q.y - R * .74f, q.z - (m0 + m1) * .5f), V(.4f, R * .42f, (m1 - m0) * .62f), .15f)); return Us(d, Slab(std::fabs(q.z - L + 7) - 3.2f, rr - R, -.2f, .7f, .3f), .2f); };
        add(2, "pipe", k.slot, int(700 + 90 * k.r), .42f, lo, hi, [=](V p) { return tube(p, 0); }); add(2, "breath", EMBER, 60, .5f, lo, hi, [=](V p) { return tube(p, 1); });
    }
    add(2, "windbox", BONE, 1900, .7f, V(-54, -36, 22), V(54, -6, 46), [](V p) { V q = p - V(0, -21, 34); float d = Box(q, V(47, 10.5f, 7.5f), 2.4f); d = Groove(d, std::fabs(q.z) - 5.0f, .5f, .5f); V k(Rep(q.x, 11, -3, 3), q.z, q.y + 10.6f); return Us(d, Ext(len(k.x, k.y) - 2.0f, k.z, .8f, .3f), .3f); });
    add(2, "bellows", LEATHER, 2600, .55f, V(-34, -66, 2), V(34, -26, 34), [](V p) { V q = p - V(0, -45, 17); float w = std::fabs(std::sin(q.y * PI / 5.2f)); return Ext(Box2(q.x, q.z, 27 - 3.2f * w, 12.5f - 3.2f * w, 3), q.y, 14, 1.0f); });
    add(2, "boards", WALNUT, 700, .6f, V(-36, -66, 0), V(36, -26, 36), [](V p) { V q = p - V(0, -45, 17); return Box(V(q.x, std::fabs(q.y) - 15.4f, q.z), V(29.5f, 1.7f, 14.5f), .8f); });
    add(2, "jar", JAR, 700, .6f, V(-14, 6, 38), V(14, 34, 78), [](V p) { V q = p - V(0, 19.5f, 57); return Is(Ext(len(q.x, q.y) - 9.0f, q.z, 14, 3), 1e-3f - 1e9f, 1); });
    add(2, "jarcage", BRASS, 1700, .45f, V(-16, 4, 36), V(16, 36, 84), [](V p) { V q = p - V(0, 19.5f, 57); float r = len(q.x, q.y), d = Ext(r - 10.6f, std::fabs(q.z) - 14.5f, 2.0f, .6f); d = D(d, max(r - 8.8f, 13.4f - std::fabs(q.z))); V k = Around(q, 6, .5f); d = min(d, Ext(len(k.x - 10, k.y) - .75f, q.z, 14.5f, .2f)); d = Us(d, Ell(q - V(0, 0, 17), V(9, 9, 4.5f)), 1); return min(d, Tor(V(q.x, q.z - 23, q.y), 3.2f, .8f)); });
    add(2, "lamp", STEEL, 1300, .5f, V(26, 6, 34), V(58, 42, 62), [](V p) { V q = p - V(42, 22, 48), r(q.x, q.z, q.y); float a = len(r.x, r.y), d = Us(Ext(a - 9.2f, r.z - 3, 6, 1), Ell(q - V(0, -3, 0), V(8.6f, 9, 8.6f)), 1.5f); d = Ds(d, max(a - 7.6f, 6.2f - r.z), .4f); d = min(d, len(a - 8.6f, r.z - 9.2f) - 1.0f); return Us(d, Cap(q, V(0, -2, -8), V(-4, -9, -16), 2.4f), 1.2f); });
    add(2, "lamplight", LAMP, 260, .6f, V(32, 24, 38), V(52, 34, 58), [](V p) { V q = p - V(42, 28.5f, 48); return Ell(q, V(7.6f, 2.4f, 7.6f)); });
    add(2, "hoses", RUBBER, 2400, .6f, sl, V(104, 74, 70), [](V p) { static const vector<V> a = Spline({V(46, -26, 36), V(62, -36, 40), V(76, -46, 26), V(80, -50, 10)}, 7), b = Spline({V(24, -58, 18), V(44, -64, 14), V(66, -60, 8), V(78, -52, 6)}, 7), c = Spline({V(44, -14, 40), V(58, 14, 46), V(70, 36, 30), V(79, 48, 12)}, 7); V q(std::fabs(p.x), p.y, p.z); float s, t, u, d = Curve(q, a, 2.1f, &s) - .3f * std::fabs(std::sin(s * .9f)), e = Curve(q, b, 1.7f, &t) - .25f * std::fabs(std::sin(t)), g = Curve(q, c, 1.7f, &u) - .25f * std::fabs(std::sin(u)); return min(d, min(e, g)); });

    // ---- legs: thigh and shin run along +Z from their upper joint, the knee bends about X, the outside of the leg faces +Y
    auto hub = [](V p, float r, float h) { V q(p.y, p.z, p.x); float a = len(q.x, q.y), d = Ext(a - r, q.z, h, 1.0f); d = Us(d, Ext(a - r * .55f, q.z, h + 1.8f, .8f), .8f); V k = Around(q, 6); return min(d, Ext(len(k.x - r * .76f, k.y) - r * .11f, q.z, h + .9f, .3f)); };
    V tl(-18, -22, -16), th(18, 22, LT + 16);
    add(3, "beam", OXIDE, 1900, .65f, tl, th, [](V p) { float k = sat(p.z / LT), d = strut(p, V(0, 1, 0), V(0, 0, LT), 5.6f, 4.4f, 11.5f, 7.5f, 1.8f, V(1, 0, 0)); d = Us(d, Ext(len(p.y, p.z) - 11.5f, p.x, 6.4f, 1.4f), 3); d = Us(d, Ext(len(p.y, p.z - LT) - 9.5f, p.x, 5.4f, 1.2f), 3); float w = mix(6.0f, 3.6f, k); V q(0, p.y, Rep(p.z - 82, 34, -1, 1)); d = Ds(d, Box2(q.y, q.z, w, 11.5f, w * .95f), .6f); return Groove(d, std::fabs(p.y) - mix(9.4f, 5.6f, k), .4f, p.z > 14 && p.z < LT - 14 ? .45f : -1.f); });
    add(3, "hubs", BRASS, 1500, .5f, tl, th, [=](V p) { return min(hub(p, 8.6f, 8.2f), hub(p - V(0, 0, LT), 7.2f, 7.2f)); });
    add(3, "ram", STEEL, 1000, .5f, tl, th, [](V p) { V a(0, -13.5f, 22), b(0, -10.5f, LT - 26), m = mix(a, b, .58f); float d = Us(Cap(p, a, m, 3.3f), Cap(p, m, b, 1.7f), .5f); d = Us(d, Tor(V(p.x, p.y - a.y, p.z - a.z), 0, 4.2f), .6f); d = Us(d, Cap(p, a, V(0, -3, 16), 2.2f), 1); d = Us(d, Cap(p, b, V(0, -2, LT - 20), 2.0f), 1); V q = p - m; return min(d, Ext(len(q.x, q.y) - 4.1f, q.z, 1.6f, .5f)); });
    add(3, "vein", RUBBER, 700, .5f, tl, th, [](V p) { static const vector<V> c = Spline({V(5, 8, 4), V(7.6f, 12, 40), V(7.0f, 8.5f, 90), V(6.4f, 9.5f, 136), V(4, 6, LT - 2)}, 7); float s; return Curve(p, c, 1.35f, &s) - .22f * std::fabs(std::sin(s * 1.2f)); });
    V nl(-16, -20, -14), nh(16, 22, LS + 4);
    add(4, "bone", STEEL, 1500, .65f, nl, nh, [](V p) { float d = Taper(p, V(0, 0, 0), V(0, 1.5f, LS - 34), 5.2f, 3.0f); d = Us(d, Ext(len(p.y, p.z) - 8, p.x, 4.6f, 1), 2.5f); V k(p.x, p.y - 1.4f, 0); float w = max(std::fabs(Rep(p.z - (LS - 62), 5.2f, -4, 4)) - 1.5f, -1e9f); d = min(d, max(len(len(k.x, k.y) - 5.6f, 0) - 1.2f, w)); return Us(d, Ext(len(k.x, k.y) - 6.8f, std::fabs(p.z - (LS - 62)) - 24.5f, 1.4f, .5f), .5f); });
    add(4, "greave", BONE, 1900, .6f, nl, nh, [](V p) { float k = sat((p.z - 8) / 212); float w = mix(9.6f, 5.0f, k * k), d = max(std::fabs(len(p.x, p.y + 1.5f) - w) - .95f, max(4.0f - p.z + 12 * sat(-p.y * .1f), p.z - 220 + 1.4f * std::fabs(p.x))); d = Is(d, -p.y - 1.0f - .8f * std::cos(p.z * .05f), 1); d = Us(d, max(std::fabs(p.x) - 1.1f, max(len(p.x, p.y + 1.5f) - w - 1.8f, max(-p.y, std::fabs(p.z - 108) - 94))), .9f); for (float z : {34.f, 150.f}) d = Groove(d, p.z - z, .45f, .5f); return d; });
    add(4, "tip", BRASS, 900, .5f, V(-12, -12, LS - 40), V(12, 14, LS + 4), [](V p) { V q = p - V(0, 1.5f, 0); float r = len(q.x, q.y); float d = Ext(r - 5.2f, p.z - (LS - 33), 4.5f, 1.0f); d = Us(d, Taper(q, V(0, 0, LS - 32), V(0, 0, LS - 8), 4.4f, 2.8f), 1); return Us(d, Ext(r - 6.0f, p.z - (LS - 11), 1.6f, .6f), .8f); });
    add(4, "claw", GUNMETAL, 700, .5f, V(-16, -14, LS - 22), V(16, 16, LS + 4), [](V p) { V q = p - V(0, 1.5f, 0); float d = Taper(q, V(0, 0, LS - 12), V(0, 0, LS), 2.6f, .9f); V k = Around(q, 3, PI / 2); return Us(d, Us(Taper(k, V(4.5f, 0, LS - 14), V(9.5f, 0, LS - 5), 1.9f, 1.5f), Taper(k, V(9.5f, 0, LS - 5), V(10.5f, 0, LS + 0), 1.5f, .8f), .8f), 1); });
    add(4, "hub", BRASS, 700, .5f, nl, V(16, 22, 16), [=](V p) { return hub(p, 6.2f, 6.0f); });
    // ---- small bells for the mother
    add(5, "small", BRASS, 1600, .4f, V(-20, -20, -46), V(20, 20, 4), [](V p) { V q = p + V(0, 0, 42); float d = bellShape(q, 17, 34); d = Us(d, Tor(V(q.x, q.z - 38, q.y), 4.2f, 1.2f), .8f); d = Us(d, len(len(q.x, q.y) - 16.6f, q.z - .8f) - 1.1f, .6f); return Us(d, Slab(std::fabs(std::fabs(q.z - 14) - 3) - .7f, bellShape(q, 17, 34), -.3f, .5f, .3f), .2f); });
    add(5, "tongue", STEEL, 260, .5f, V(-6, -6, -48), V(6, 6, -8), [](V p) { return min(Sph(p - V(0, 0, -42), 3.8f), Cap(p, V(0, 0, -42), V(0, 0, -14), .9f)); });

    for (auto& a : all) { make(a.m, a.k.P, only, a.name == "bell"); for (auto& m : a.m) light(m, 40, a.name == "small" ? 24.f : 46.f, 3.2f); if (only.empty()) for (int l = 0; l < 3; l++) a.m[l].save(O + "mother_" + a.name + "_" + char('0' + l) + ".mdl"); printf("%-8s %zu / %zu / %zu tris\n", a.name.c_str(), a.m[0].t.size(), a.m[1].t.size(), a.m[2].t.size()); }

    // ---- preview: hanging and calling
    auto put = [](Model& M, const Model& s, const Pose& f) { int b = int(M.v.size()); for (auto x : s.v) { x.p = f.out(x.p); x.n = f.dir(x.n); M.v.push_back(x); } for (auto t : s.t) M.t.push_back({t[0] + b, t[1] + b, t[2] + b, t[3]}); };
    auto stand = [&](float swing, bool mother) {
        Model M; float hz = 292; Pose hub_; hub_.t = V(0, 0, hz); put(M, all[2].m[0], hub_); Pose b = turn(V(0, 0, hz), 0, swing); put(M, all[0].m[0], b); put(M, all[1].m[0], turn(V(0, 0, hz), 0, swing * 1.02f));
        for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1; V h(80 * sx, 50 * sy, hz + 2), f(205 * sx, (175 + (i == 1 ? 40 : i == 2 ? -30 : 0)) * sy, 0), d = f - h; float D_ = len(d); V z = d / D_, up = unit(V(sx * .25f, sy * .25f, 1) - z * dot(V(sx * .25f, sy * .25f, 1), z)); float a = (LT * LT + D_ * D_ - LS * LS) / (2 * D_), e = std::sqrt(max(LT * LT - a * a, 0.f)); V k = h + z * a + up * e; V o = unit(V(sx, sy, 0));
            Pose t; t.t = h; t.m[2] = unit(k - h); t.m[0] = unit(cross(up, z)); t.m[1] = cross(t.m[2], t.m[0]); put(M, all[3].m[0], t); Pose s; s.t = k; s.m[2] = unit(f - k); s.m[0] = t.m[0]; s.m[1] = cross(s.m[2], s.m[0]); put(M, all[4].m[0], s); (void)o; }
        if (mother) for (int i = 0; i < 6; i++) put(M, all[5].m[0], turn(V((i % 3 - 1) * 34.f, i < 3 ? 59.f : -59.f, hz + 8), 0, i * 5.f - 12)); return M; };
    Model A = stand(0, false), B = stand(88, true); vector<Shot> sa = {{28, 4, V(0, 0, 240), 560}, {90, 2, V(0, 0, 230), 560}, {-35, -10, V(0, 0, 300), 270}, {200, 16, V(0, 0, 350), 270}}, sb = {{12, 2, V(0, 0, 240), 560}, {0, 0, V(0, 0, 330), 220}, {55, 6, V(0, 0, 300), 380}, {30, 30, V(0, 0, 330), 420}};
    picture(A, inks(), sa, 560, 700, 4, O + "mother.ppm"); picture(B, inks(), sb, 560, 700, 4, O + "mother2.ppm"); printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
