// The couriers' guns and the Choir's. Everything is in gun space (see grip.inl): the palm closes round the origin, the bore runs along +x at z = 6.4.
//   build.sh guns [only=wren]     writes Saved/Atelier/gun_{wren,vespers,knell,cinder,timmy,rush,oxide,reed,torch}, mag_{wren,drum,box,slab}, gun_{bolt,jewel,relay}
#include "atelier.h"
#include "wear.inl"
#include "grip.inl"
static Skin none = [](Vert&) {};
static const float BORE = 6.4f;
struct Gun : Kit { string name; void add(const char* n, int slot, int budget, float cell, V lo, V hi, Fn f) { one(n, slot, budget, cell, lo, hi, f, none); } };
static float In(float x, float a, float b) { return std::fabs(x - (a + b) * .5f) - (b - a) * .5f; }
static float Rx(V p, float y, float z, float r, float a, float b, float e = .18f) { return Ext(len(p.y - y, p.z - z) - r, p.x - (a + b) * .5f, (b - a) * .5f, e); }
static float Ry(V p, float x, float z, float r, float h, float e = .15f) { return Ext(len(p.x - x, p.z - z) - r, p.y, h, e); }
static float Flat(V p, const vector<V>& c, float w, float e = .2f) { return Ext(Poly2(p.x, p.z, c), p.y, w, e); }
static vector<V> Loop(vector<V> c, int n = 5) { vector<V> o; int k = int(c.size()); for (int i = 0; i < k; i++) { V a = c[(i + k - 1) % k], b = c[i], d = c[(i + 1) % k], e = c[(i + 2) % k]; for (int j = 0; j < n; j++) { float t = float(j) / n; o.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * (t * t) + (b * 3 - a - d * 3 + e) * (t * t * t)) * .5f); } } return o; }
static float Arch(V p, float w, float top, float bot, float a, float b, float e = .35f) { float zc = top - w; return Ext(Us(len(p.y, p.z - zc) - w, Box2(p.y, p.z - (zc + bot) * .5f, w, (zc - bot) * .5f, .45f), .05f), p.x - (a + b) * .5f, (b - a) * .5f, e); }
static float Bolt_(V p, float x, float z, float y, float r) { V q(p.x - x, p.z - z, std::fabs(p.y) - y); return Screw(q, r); }

// ---- parts shared by the family
static void grip(Gun& g, int wood, float lean = 0) {
    auto ax = [=](V p) { return V(p.x - (.75f + (.24f + lean) * (p.z + 1)), p.y, p.z); };
    g.add("grip", wood, 1500, .17f, V(-6, -3, -11.6f), V(5, 3, 4.2f), [=](V p) {
        V q = ax(p); float w = 1.42f + .24f * std::exp(-sqr2((p.z + 5.2f) * .33f)), l = 2.12f + .32f * ease(-7, -10.5f, p.z) + .55f * ease(-.6f, 2.6f, p.z); float d = (len(q.x / l, q.y / w) - 1) * w; d += .10f * std::cos((p.z + 1.1f) * 2 * PI / 2.35f) * sat(q.x) * ease(-9.4f, -8, p.z);
        float tang = Ext(Box2(p.x + 2.4f, p.z - 1.9f, 2.9f, 1.5f, 1.1f), p.y, 1.35f, .6f); d = Us(d, tang, 1.6f); d = Is(d, In(p.z, -10.4f, 3.4f), .25f);
        return Ds(d, max(max(std::fabs(Rep(q.x + .35f, .62f, -1, 1)) - .10f, In(p.z, -8.4f, -1.9f)), w - .16f - std::fabs(p.y)), .10f); });
    g.add("cap", BRASS, 260, .14f, V(-6, -3, -12), V(3, 3, -9.6f), [=](V p) { V q = ax(p); float d = (len(q.x / 2.52f, q.y / 1.52f) - 1) * 1.5f; d = Is(d, In(p.z, -11.0f, -10.3f), .22f); return min(d, Screw(V(q.x, q.y, -(p.z + 11.0f)), .55f)); });
    g.add("guard", STEEL, 560, .13f, V(1.4f, -1.4f, -1.2f), V(12, 1.4f, 4), [](V p) { static const vector<V> c = Spline({V(2.5f, 0, .2f), V(3.6f, 0, -.42f), V(6.0f, 0, -.55f), V(8.6f, 0, -.20f), V(9.9f, 0, 1.2f), V(10.2f, 0, 3.2f)}, 5); return Curve(V(p.x, p.y * .42f, p.z), c, .26f); });
    g.add("trigger", BRASS, 180, .12f, V(3, -1, -.2f), V(7.4f, 1, 3.8f), [](V p) { static const vector<V> c = Spline({V(5.0f, 0, 3.4f), V(5.5f, 0, 2.2f), V(5.25f, 0, 1.2f), V(5.9f, 0, .25f)}, 5); return Curve(V(p.x, p.y * .55f, p.z), c, .27f); });
}
static void ring(Gun& g, float x, float z, float r, int glass) {  // the courier's halo sight: a brass hoop with a floating amber lens
    g.add("halo", BRASS, 520, .11f, V(x - 2.4f, -3, z - r - 3.4f), V(x + 2.4f, 3, z + r + .8f), [=](V p) { V q(p.x - x, p.y, p.z - z); float a = len(q.y, q.z), d = Ext(std::fabs(a - r) - .24f, q.x, .75f, .16f); d = Us(d, Ext(Box2(q.y, q.z + r + 1.0f, .62f, 1.1f, .2f), q.x, .62f, .15f), .4f); d = Us(d, Box(q - V(0, 0, -r - 2.2f), V(1.7f, 1.15f, .45f), .2f), .25f); return min(d, Ext(len(q.x, q.z + r + 1.1f) - .42f, std::fabs(q.y) - 1.0f, .5f, .15f)); });
    g.add("lens", glass, 160, .14f, V(x - 1, -3, z - r - .4f), V(x + 1, 3, z + r + .4f), [=](V p) { return Ell(V(p.x - x, p.y, p.z - z), V(.22f, r - .14f, r - .14f)); });
}
static float slot(V p, float x, float z, float w, float h) { return Box2(p.x - x, p.z - z, w, h, min(w, h) * .98f); }
static void badge(Gun& g, float x, float z, float y, float s) {  // the post horn, cast on both sides
    g.add("horn", BRASS, 620, .085f, V(x - 3 * s, -y - .6f, z - 2 * s), V(x + 3 * s, y + .6f, z + 2 * s), [=](V p) { V q((p.x - x) / s, 0, (p.z - z) / s); float a = len(q.x + .25f, q.z), d = std::fabs(a - .92f) - .15f; d = min(d, Curve(V(q.x, q.z, 0), {V(-.25f, .92f, 0), V(1.0f, .92f, 0)}, .15f)); float t = sat((q.x - .9f) / 1.1f); d = min(d, max(std::fabs(q.z - .92f) - .15f - .5f * t * t, In(q.x, .8f, 2.05f))); d = min(d, max(std::fabs(q.z - .92f) - .11f, In(q.x, -1.7f, 0.f))); return Slab(d * s, std::fabs(p.y) - y, -.15f, .16f, .09f); });
}

// ---- WREN: the carbine every courier signs for. A little enamel mailbox with a barrel.
static void wrenBody(Gun& g, int shell, bool rush) {
    float end = rush ? 19 : 24;
    g.add("receiver", shell, 3000, .16f, V(-8, -3.6f, 1.6f), V(end + 2, 3.6f, 11.4f), [=](V p) {
        float d = Arch(p, 2.35f, 10.0f, 2.9f, -6.4f, end, .5f); d = Us(d, Ext(Box2(p.x - 16.4f, p.z - 3.0f, 4.6f, 1.9f, .5f), p.y, 2.15f, .4f), .5f);
        d = Ds(d, max(max(In(p.x, 11.2f, 17.4f), In(p.z, 6.0f, 8.6f)), .9f - p.y), .25f); d = Ds(d, max(slot(p, 13.4f, 7.3f, 4.7f, .55f), p.y + 1.4f), .15f);
        d = Groove(d, p.x - 8.6f, .16f, p.z > 3.2f ? .11f : -1.f); d = Groove(d, p.z - 5.0f, .14f, p.x < 8.4f ? .10f : -1.f); d = Groove(d, In(p.x, -4.2f, -2.6f), .12f, .10f);
        for (int i = 0; i < 4; i++) d = Ds(d, max(slot(p, -4.9f + 1.1f * i, 7.7f, .26f, 1.1f), 1.9f - std::fabs(p.y)), .12f); return Ds(d, Rx(p, 0, BORE, 1.35f, end - 3, end + 3), .1f); });
    g.add("bolt", STEEL, 360, .14f, V(9, -1.6f, 5), V(19, 2.4f, 9.4f), [](V p) { float d = Rx(p, .5f, 7.3f, 1.5f, 10.2f, 18.2f, .2f); return Groove(d, Rep(p.x - 14, 1.1f, -1, 1), .12f, .16f); });
    g.add("lipport", BRASS, 420, .10f, V(10, 1, 5), V(19, 3, 9.6f), [](V p) { float d = Box2(p.x - 14.3f, p.z - 7.3f, 3.35f, 1.55f, .5f); return Ext(std::fabs(d) - .20f, p.y - 2.22f, .28f, .1f); });
    g.add("mailslot", BRASS, 320, .10f, V(-6.5f, -2, 8.8f), V(4, 2, 11), [](V p) { float top = len(p.y, p.z - 7.65f) - 2.35f; float d = Slab(Box2(p.x + .6f, p.y, 2.9f, 1.05f, .3f), top, -.2f, .28f, .12f); return Ds(d, Box(V(p.x + .6f, p.y, p.z - 10.3f), V(2.2f, .24f, .5f), .1f), .08f); });
    badge(g, 3.0f, 7.2f, 2.35f, 1.0f);
    g.add("screws", BRASS, 420, .09f, V(-7, -3, 2.5f), V(end, 3, 9), [=](V p) { float d = 1e9f; for (V s : {V(-5.4f, 3.9f, 0), V(9.9f, 3.9f, 0), V(end - 1.4f, 8.4f, 0), V(end - 1.4f, 4.0f, 0)}) d = min(d, Bolt_(p, s.x, s.y, 2.30f, .46f)); return d; });
    grip(g, WALNUT);
}
static void wireStock(Gun& g, int pad) {
    g.add("wires", STEEL, 900, .15f, V(-29, -2.4f, -3), V(-5, 2.4f, 9.4f), [](V p) { V q(p.x, std::fabs(p.y), p.z); static const vector<V> up = Spline({V(-5, 1.25f, 8.1f), V(-14, 1.25f, 8.2f), V(-26.5f, .9f, 8.0f)}, 4), lo = Spline({V(-5, 1.1f, 4.1f), V(-11, 1.1f, 3.6f), V(-19, 1.0f, .8f), V(-26.5f, .8f, -1.2f)}, 5); float d = min(Curve(q, up, .40f), Curve(q, lo, .40f)); d = Us(d, Ext(Box2(p.x + 6.4f, p.z - 6.2f, .9f, 2.9f, .5f), p.y, 1.8f, .3f), .3f); return min(d, Cap(p, V(-17, -1.0f, 1.6f), V(-17, 1.0f, 1.6f), .32f)); });
    g.add("cheek", CANVAS, 700, .17f, V(-25, -3, 4.4f), V(-9, 3, 11), [](V p) { float d = Us(Ext(Box2(p.y, p.z - 7.7f, 1.75f, 1.35f, 1.2f), p.x + 16.6f, 6.4f, .7f), 1e3f, .1f); d += .09f * Noise(p * .7f) + .07f * std::sin(p.x * 1.5f + 1.3f * Noise(p * .35f)); return d; });
    g.add("lacing", WEB, 520, .11f, V(-23, -3, 5), V(-10, 3, 10.4f), [](V p) { float d = Box2(p.y, p.z - 7.7f, 1.75f, 1.35f, 1.2f), k = std::fabs(std::fabs(p.x + 16.6f) - 3.9f) - .72f; return Slab(k, d, -.1f, .24f, .1f); });
    g.add("butt", pad, 760, .16f, V(-30.4f, -2.6f, -4), V(-25, 2.6f, 10.6f), [](V p) { static const vector<V> c = Loop({V(-26.0f, 9.0f, 0), V(-28.4f, 9.4f, 0), V(-28.0f, 4.6f, 0), V(-28.6f, -.8f, 0), V(-28.8f, -2.8f, 0), V(-26.4f, -2.4f, 0), V(-25.8f, 3, 0)}, 5); float d = Flat(p, c, 1.75f, .7f); return Groove(d, Rep(p.z - 3, 1.35f, -4, 4), .10f, p.x < -27.4f ? .14f : -1.f); });
    g.add("buttplate", BRASS, 260, .13f, V(-27, -2.6f, -3.6f), V(-24.8f, 2.6f, 10.2f), [](V p) { return Ext(Box2(p.y, p.z - 3.4f, 1.6f, 5.5f, 1.2f), p.x + 25.8f, .28f, .12f); });
}
static void perforated(Gun& g, int slotId, float a, float b, float r, int rows) {  // a heat shield round the barrel, real holes
    g.add("shroud", slotId, rows > 8 ? 4600 : 3200, .13f, V(a - 1, -r - 1, BORE - r - 1), V(b + 1, r + 1, BORE + r + 1), [=](V p) { float d = Ext(std::fabs(len(p.y, p.z - BORE) - r) - .17f, p.x - (a + b) * .5f, (b - a) * .5f, .12f); float t = std::atan2(p.z - BORE, p.y), s = 2 * PI / rows, u = p.x - a - 1.7f; float i = std::round(u / 2.1f), n = (b - a - 3.4f) / 2.1f; i = clampf(i, 0, std::floor(n)); float off = (int(i) & 1) ? .5f : 0; float k = std::round(t / s - off) + off; return Ds(d, len(u - i * 2.1f, (t - k * s) * r) - .56f, .12f); });
    g.add("bands", BRASS, 520, .12f, V(a - 1, -r - 1, BORE - r - 1), V(b + 1, r + 1, BORE + r + 1), [=](V p) { float d = len(p.y, p.z - BORE) - r; return min(Slab(std::fabs(p.x - a) - .55f, d, -.4f, .34f, .14f), Slab(std::fabs(p.x - b) - .55f, d, -.4f, .34f, .14f)); });
}
static void wren(Gun& g) {
    wrenBody(g, ENAMEL, false); wireStock(g, LEATHER); perforated(g, STEEL, 25, 41.5f, 2.05f, 8);
    g.add("fore", WALNUT, 1500, .16f, V(23, -3.6f, .6f), V(43, 3.6f, 8), [](V p) { float d = Ext(Box2(p.y, p.z - 4.5f, 2.62f, 2.7f, 1.7f), p.x - 32.6f, 8.4f, .8f); d = max(d, p.z - 6.1f - .3f * std::fabs(p.y)); d = Ds(d, len(p.y, p.z - BORE) - 2.3f, .15f); return Groove(d, Rep(p.x - 32.6f, 1.9f, -3, 3), .16f, p.z < 4.9f ? .24f : -1.f); });
    g.add("wrap", WEB, 420, .12f, V(37, -3.6f, .8f), V(41.4f, 3.6f, 9.4f), [](V p) { float d = Us(Box2(p.y, p.z - 4.5f, 2.62f, 2.7f, 1.7f), len(p.y, p.z - BORE) - 2.2f, .8f); return Slab(std::fabs(p.x - 39.2f) - 1.05f, d, -.15f, .20f, .1f); });
    g.add("barrel", GUNMETAL, 700, .14f, V(20, -2.6f, BORE - 2.6f), V(54, 2.6f, BORE + 2.6f), [](V p) { float d = Rx(p, 0, BORE, .98f, 21, 50, .15f); d = Us(d, Rx(p, 0, BORE, 1.32f, 41.8f, 44.4f, .3f), .3f); return Ds(d, Rx(p, 0, BORE, .52f, 47, 56), .06f); });
    g.add("muzzle", BRASS, 900, .11f, V(46, -2.6f, BORE - 2.6f), V(55, 2.6f, BORE + 2.6f), [](V p) { float r = len(p.y, p.z - BORE), t = sat((p.x - 47.4f) / 6.2f), R = 1.38f + .62f * t * t; float d = Ext(r - R, p.x - 50.6f, 3.3f, .16f) * .95f; d = Ds(d, r - (.72f + .5f * t), .1f); d = Ds(d, max(Box2(Rep(p.x - 50.4f, 1.5f, -1, 1), p.z - BORE, .32f, 9, .3f), .5f - std::fabs(p.y)), .12f); return Us(d, Slab(std::fabs(p.x - 47.8f) - .5f, r - 1.38f, -.2f, .22f, .1f), .1f); });
    g.add("front", STEEL, 320, .11f, V(42, -1.4f, 7), V(46, 1.4f, 13.4f), [](V p) { float d = Box(V(p.x - 43.6f, p.y, p.z - 8.6f), V(.75f, .5f, 1.5f), .2f); d = Us(d, Ext(std::fabs(len(p.y, p.z - 11.4f) - 1.0f) - .16f, p.x - 43.6f, .6f, .12f), .25f); return min(d, Cap(p, V(43.6f, 0, 10), V(43.6f, 0, 11.4f), .16f)); });
    g.add("rail", GUNMETAL, 560, .13f, V(3, -1.6f, 9.2f), V(23, 1.6f, 11.6f), [](V p) { float d = Box(V(p.x - 13, p.y, p.z - 10.15f), V(8.6f, .95f, .45f), .15f); return Ds(d, max(std::fabs(Rep(p.x - 13, 1.35f, -5, 5)) - .30f, 10.25f - p.z), .08f); });
    ring(g, 9.6f, 13.2f, 1.55f, VISOR);
}
static void rush(Gun& g) {
    wrenBody(g, OXIDE, true); wireStock(g, RUBBER); perforated(g, GUNMETAL, 20.4f, 43, 2.5f, 9);
    g.add("fore", RUBBER, 1300, .16f, V(24, -3.6f, -3), V(39, 3.6f, 8), [](V p) { float d = Ext(Box2(p.y, p.z - 3.4f, 2.35f, 2.6f, 1.6f), p.x - 32, 5.6f, .9f); d = Ds(d, len(p.y, p.z - BORE) - 2.7f, .15f); return Groove(d, Rep(p.x - 32, 1.35f, -3, 3), .16f, .22f); });
    g.add("barrel", STEEL, 500, .14f, V(18, -2, BORE - 2), V(47, 2, BORE + 2), [](V p) { float d = Rx(p, 0, BORE, 1.05f, 19, 45.6f, .2f); return Ds(d, Rx(p, 0, BORE, .55f, 43, 49), .06f); });
    g.add("rail", GUNMETAL, 420, .13f, V(1, -1.6f, 9.2f), V(19, 1.6f, 11.6f), [](V p) { float d = Box(V(p.x - 10, p.y, p.z - 10.15f), V(7.4f, .95f, .45f), .15f); return Ds(d, max(std::fabs(Rep(p.x - 10, 1.35f, -4, 4)) - .30f, 10.25f - p.z), .08f); }); ring(g, 7.6f, 12.9f, 1.4f, VISOR);
}

// ---- solid furniture
static void woodStock(Gun& g, float drop, float comb) {
    static vector<vector<V>> keep; keep.push_back(Loop({V(-4.2f, 8.7f, 0), V(-9, 8.0f + comb * .3f, 0), V(-15, 7.6f + comb, 0), V(-22, 7.4f + comb, 0), V(-27.6f, 7.2f + comb * .8f, 0), V(-28.0f, 2.2f - drop * .5f, 0), V(-27.6f, -3.0f - drop, 0), V(-23, -2.3f - drop, 0), V(-14, .6f - drop * .4f, 0), V(-8.5f, 2.6f, 0), V(-4.4f, 3.4f, 0)}, 5)); vector<V> c = keep.back();
    g.add("stock", WALNUT, 2300, .19f, V(-29, -3.2f, -6 - drop), V(-3, 3.2f, 11 + comb), [=](V p) { float t = sat((-p.x - 5) / 20), w = 1.75f + .55f * t; float d = Poly2(p.x, p.z, c), e = 1.5f; d = Ext(d, p.y, w, e); d = Ds(d, max(slot(p, -17.5f, 3.6f, 3.6f, 1.0f), 1.55f - std::fabs(p.y)), .3f); return d + .03f * Noise(V(p.x * .3f, p.y * 2, p.z * 1.4f)); });
    keep.push_back(Loop({V(-27.4f, 7.3f + comb * .8f, 0), V(-30.0f, 7.5f + comb * .8f, 0), V(-29.7f, 2.4f - drop * .5f, 0), V(-30.2f, -3.3f - drop, 0), V(-27.4f, -3.1f - drop, 0), V(-27.7f, 2.2f - drop * .5f, 0)}, 5)); vector<V> b = keep.back();
    g.add("pad", LEATHER, 760, .16f, V(-31.5f, -3.4f, -5.5f - drop), V(-26, 3.4f, 10 + comb), [=](V p) { float d = Flat(p, b, 2.2f, .9f); return Groove(d, p.x + 28.2f, .14f, .12f); });
}
static void gunstrap(Gun& g, float x0, float x1, float z) {
    g.add("swivels", STEEL, 300, .12f, V(x0 - 2, -1.4f, z - 4), V(x0 + 2, 1.4f, z + 1), [=](V p) { V q(p.x - x0, p.y, p.z - z); return min(std::fabs(len(len(q.x, q.z + 1.7f) - 1.1f, q.y)) - .22f, Ext(len(q.x, q.y) - .5f, q.z + .3f, .7f, .15f)); }); (void)x1;
}

// ---- VESPERS: two organ pipes, two hammers, evening service.
static void vespers(Gun& g) {
    g.add("action", GUNMETAL, 2400, .16f, V(-7, -3.8f, 1.6f), V(14, 3.8f, 11), [](V p) { static const vector<V> c = Loop({V(-5.6f, 3.0f, 0), V(-6.0f, 7.6f, 0), V(-3, 9.6f, 0), V(3, 9.9f, 0), V(10.8f, 9.2f, 0), V(12.4f, 8.4f, 0), V(12.4f, 3.6f, 0), V(10.6f, 2.8f, 0), V(2.4f, 2.9f, 0)}, 5); float d = Flat(p, c, 2.75f, .75f); d = Groove(d, p.x - 9.4f, .15f, .10f); return Us(d, Ext(Box2(p.x - 16, p.z - 3.4f, 5.2f, 2.2f, .5f), p.y, 2.2f, .4f), .5f); });
    g.add("plates", BRASS, 2800, .075f, V(-5.6f, -3.6f, 2.8f), V(9.4f, 3.6f, 9.8f), [](V p) { static const vector<V> c = Loop({V(-4.4f, 4.0f, 0), V(-4.6f, 7.2f, 0), V(-1.6f, 8.8f, 0), V(3.4f, 8.9f, 0), V(8.3f, 8.0f, 0), V(8.5f, 4.2f, 0), V(2.4f, 3.7f, 0)}, 5); float r = Poly2(p.x, p.z, c), d = Slab(r, std::fabs(p.y) - 2.75f, -.2f, .20f, .12f); float s = 1.12f; d = Ds(d, max(fhole((p.z - 6.3f) / s, (p.x - 1.8f) / s) * s, 2.5f - std::fabs(p.y)), .04f); return Groove(d, r + .42f, .09f, .06f); });
    g.add("hammers", STEEL, 700, .12f, V(-9, -2.6f, 6.4f), V(-1.6f, 2.6f, 13), [](V p) { V q(p.x, std::fabs(p.y) - 1.35f, p.z); static const vector<V> c = Spline({V(-3.6f, 8.0f, 0), V(-5.0f, 9.6f, 0), V(-5.2f, 11.0f, 0), V(-7.0f, 11.6f, 0)}, 5); float t; float d = Curve(V(q.x, q.z, 0), c, .52f, &t); d = Ext(d, q.y, .5f, .2f); d = Us(d, Ext(len(q.x + 3.6f, q.z - 7.9f) - 1.0f, q.y, .6f, .2f), .3f); return d; });
    auto pipes = [](V p) { return V(p.x, std::fabs(p.y) - 1.72f, p.z - 6.6f); };
    g.add("pipes", STEEL, 2600, .15f, V(11, -4, 3.8f), V(62, 4, 9.6f), [=](V p) { V q = pipes(p); float r = len(q.y, q.z), d = Ext(r - 1.62f, p.x - 36, 24, .15f); d = Ds(d, max(r - 1.16f, 46 - p.x), .08f); float m = max(max(std::fabs(q.y) - 1.0f, In(p.x, 49.5f, 52.2f)), .5f - q.z); d = Ds(d, m, .15f); d = Us(d, max(max(std::fabs(q.y) - .95f, In(p.x, 52.2f, 53.0f)), std::fabs(q.z - 1.55f) - .35f), .1f); return Us(d, Ext(Box2(p.y, p.z - 7.9f, .55f, .5f, .2f), p.x - 35, 23, .2f), .3f); });
    g.add("collars", BRASS, 1500, .12f, V(11, -4.4f, 3.6f), V(62, 4.4f, 9.8f), [=](V p) { V q = pipes(p); float r = len(q.y, q.z) - 1.62f, d = 1e9f; for (float x : {13.4f, 44.2f}) d = min(d, Slab(std::fabs(p.x - x) - .7f, r, -.3f, .32f, .14f)); float t = sat((p.x - 56.4f) / 3.8f); d = min(d, Ext(std::fabs(len(q.y, q.z) - 1.5f - .42f * t * t) - .24f, p.x - 58.4f, 1.9f, .12f)); return d; });
    g.add("fore", WALNUT, 1900, .17f, V(20, -5, 1), V(44, 5, 8.4f), [=](V p) { V q = pipes(p); float d = Ext(Box2(p.y, p.z - 4.6f, 3.75f, 2.5f, 1.9f), p.x - 32.2f, 9.6f, 1.2f); d = max(d, p.z - 6.7f); d = Ds(d, min(len(q.y, q.z) - 1.72f, len(p.y, p.z - 6.6f) - 1.2f), .15f); return Groove(d, Rep(p.z - 3.4f, .95f, -1, 1), .13f, In(p.x, 25.4f, 38.6f) < 0 ? .20f : -1.f); });
    g.add("foretip", BRASS, 360, .13f, V(40, -4.6f, 1.4f), V(44, 4.6f, 7.4f), [](V p) { float d = Ext(Box2(p.y, p.z - 4.6f, 3.72f, 2.45f, 1.9f), p.x - 41.6f, .55f, .2f); return max(d, p.z - 6.3f); });
    g.add("bead", BRASS, 90, .12f, V(55, -1, 7.6f), V(58, 1, 10), [](V p) { return Us(Sph(p - V(56.6f, 0, 9.0f), .42f), Box(p - V(56.6f, 0, 8.3f), V(.6f, .3f, .5f), .1f), .15f); });
    g.add("shells", BRASS, 900, .12f, V(-24, -4.6f, 1.6f), V(-10, -1.6f, 8.6f), [](V p) { float x = Rep(p.x + 16.8f, 2.25f, -2, 2); float d = Ext(len(x, p.y + 2.75f) - .92f, p.z - 5.1f, 2.5f, .15f); return Us(d, Ext(len(x, p.y + 2.75f) - 1.06f, p.z - 7.5f, .22f, .1f), .05f); });
    g.add("loops", LEATHER, 800, .13f, V(-25, -4.6f, 1.2f), V(-9, 0, 8.4f), [](V p) { float x = Rep(p.x + 16.8f, 2.25f, -2, 2), d = Slab(std::fabs(p.z - 4.6f) - 1.0f, len(x, p.y + 2.75f) - .95f, -.1f, .22f, .1f); return min(d, Box(p - V(-16.8f, -2.05f, 4.6f), V(6.2f, .16f, 1.9f), .12f)); });
    woodStock(g, 1.4f, 0); grip(g, WALNUT, .05f); gunstrap(g, -22, 40, -3.4f);
}
// ---- KNELL: one note, a long way off.
static void knell(Gun& g) {
    g.add("receiver", GUNMETAL, 2200, .16f, V(-7, -3.2f, 1.8f), V(27, 3.2f, 10), [](V p) { float d = Arch(p, 2.0f, 8.9f, 3.0f, -6, 25.4f, .5f); d = Us(d, Ext(Box2(p.x - 16.6f, p.z - 3.0f, 4.0f, 1.5f, .5f), p.y, 1.95f, .4f), .5f); d = Ds(d, max(max(In(p.x, 8.2f, 15.6f), In(p.z, 5.6f, 8.1f)), .5f - p.y), .25f); return Groove(d, p.x - 6.2f, .14f, .10f); });
    g.add("cheekplates", ENAMEL, 1100, .13f, V(-6, -2.8f, 3), V(25.6f, 2.8f, 8.6f), [](V p) { float w = 1.98f, r = min(Box2(p.x - .2f, p.z - 5.7f, 5.2f, 1.75f, .7f), Box2(p.x - 20.2f, p.z - 5.7f, 3.7f, 1.75f, .7f)); return Slab(r, std::fabs(p.y) - w, -.2f, .26f, .14f); }); badge(g, 20.0f, 5.5f, 2.22f, .8f);
    g.add("rivets", BRASS, 420, .09f, V(-6, -3, 3.6f), V(25, 3, 8), [](V p) { float d = 1e9f; for (V s : {V(-4.2f, 5.7f, 0), V(4.6f, 5.7f, 0)}) d = min(d, Bolt_(p, s.x, s.y, 2.24f, .45f)); return d; });
    g.add("bolt", STEEL, 700, .13f, V(-4, -1, 4.6f), V(17, 6.4f, 9.4f), [](V p) { float d = Rx(p, .35f, 6.9f, 1.22f, 7.2f, 16.4f, .2f); d = min(d, Taper(p, V(9.2f, 1.2f, 6.9f), V(8.4f, 4.2f, 5.6f), .46f, .38f)); return Us(d, Sph(p - V(8.2f, 4.9f, 5.3f), .95f), .3f); });
    g.add("barrel", STEEL, 1500, .15f, V(23, -2.2f, BORE - 2.2f), V(86, 2.2f, BORE + 2.2f), [](V p) { float y = std::fabs(p.y), z = std::fabs(p.z - BORE), R = mix(1.32f, .98f, sat((p.x - 25) / 50)), oct = max(max(y, z), (y + z) * .7071f) - R; float d = Ext(oct, p.x - 53, 29, .1f); return Ds(d, max(len(p.y, p.z - BORE) - .5f, 76 - p.x), .06f); });
    g.add("bell", BRASS, 1300, .12f, V(74, -4, BORE - 4), V(89, 4, BORE + 4), [](V p) { V q(p.y, p.z - BORE, 87.2f - p.x); float d = bellShape(q, 3.0f, 8.4f); d = Ds(d, max(max(std::fabs(p.y) - .42f, In(p.x, 80.2f, 83.4f)), .2f - std::fabs(p.z - BORE)), .12f); d = Us(d, Ext(len(q.x, q.y) - 1.55f, p.x - 77.6f, 1.9f, .2f), .4f); return Ds(d, max(len(q.x, q.y) - .62f, p.x - 82), .06f); });
    g.add("fore", WALNUT, 1900, .18f, V(22, -3.4f, 1.4f), V(56, 3.4f, 8), [](V p) { float t = sat((p.x - 26) / 27), w = mix(2.45f, 1.75f, t); float d = Ext(Box2(p.y, p.z - 4.8f, w, 2.3f - .3f * t, 1.5f), p.x - 39.4f, 15.4f, 1.1f); d = max(d, p.z - 6.5f); d = Ds(d, len(p.y, p.z - BORE) - 1.5f, .1f); return Ds(d, max(slot(p, 38, 4.6f, 5.5f, .42f), 1.7f - std::fabs(p.y)), .2f); });
    g.add("bands", BRASS, 620, .12f, V(24, -3.4f, 2), V(56, 3.4f, 8.6f), [](V p) { float d = 1e9f; for (float x : {27.0f, 51.6f}) { float t = sat((p.x - 26) / 27), w = mix(2.45f, 1.75f, t), s = Us(Box2(p.y, p.z - 4.8f, w, 2.3f - .3f * t, 1.5f), len(p.y, p.z - BORE) - 1.35f, .6f); d = min(d, Slab(std::fabs(p.x - x) - .62f, s, -.2f, .18f, .1f)); } return d; });
    g.add("bipod", STEEL, 800, .13f, V(48, -3, .4f), V(76, 3, 6.8f), [](V p) { V q(p.x, std::fabs(p.y), p.z); float d = Cap(q, V(56.4f, 1.15f, 4.3f), V(73, 1.0f, 4.2f), .42f); d = min(d, Rx(q, 1.0f, 4.2f, .56f, 65, 67, .15f)); d = Us(d, Sph(q - V(73.6f, 1.0f, 4.2f), .72f), .3f); return Us(d, Box(p - V(56.2f, 0, 4.7f), V(1.0f, 1.5f, .7f), .3f), .3f); });
    const float Z = 12.6f;
    g.add("scope", BRASS, 2300, .13f, V(-7, -3.2f, Z - 3.2f), V(29, 3.2f, Z + 3.2f), [=](V p) { float r = len(p.y, p.z - Z), d = Ext(r - 1.45f, p.x - 11, 15, .15f); float a = Ext(r - 2.05f, p.x + 2.6f, 2.6f, .3f), b = Ext(r - 2.35f, p.x - 24.4f, 3.4f, .3f); d = Us(Us(d, a, 1.2f), b, 1.6f); d = min(d, Ext(len(p.x - 9.4f, p.y) - .95f, p.z - Z - 1.7f, .8f, .2f)); V k(p.x - 9.4f, p.y - 1.8f, p.z - Z); d = min(d, Ext(len(k.x, k.z) - .95f, k.y, .7f, .2f)); d = Ds(d, max(r - 1.65f, 26.2f - p.x), .1f); d = Ds(d, max(r - 1.5f, p.x + 4.4f), .1f); for (float x : {-4.6f, 21.6f}) d = Groove(d, p.x - x, .12f, .14f); return d; });
    g.add("wrapped", LEATHER, 480, .13f, V(12, -2.4f, Z - 2.4f), V(20, 2.4f, Z + 2.4f), [=](V p) { return Slab(std::fabs(p.x - 15.6f) - 2.5f, len(p.y, p.z - Z) - 1.45f, -.1f, .24f, .12f); });
    g.add("glass", VISOR, 320, .16f, V(-6, -2.4f, Z - 2.4f), V(28, 2.4f, Z + 2.4f), [=](V p) { return min(Ell(p - V(25.9f, 0, Z), V(.4f, 1.72f, 1.72f)), Ell(p - V(-4.1f, 0, Z), V(.3f, 1.55f, 1.55f))); });
    g.add("mounts", STEEL, 700, .12f, V(0, -2.2f, 8), V(22, 2.2f, Z + 2.2f), [=](V p) { float d = 1e9f; for (float x : {2.2f, 19.4f}) { d = min(d, Slab(std::fabs(p.x - x) - .62f, len(p.y, p.z - Z) - 1.45f, -.1f, .34f, .12f)); d = Us(d, Box(p - V(x, 0, 9.8f), V(.8f, .8f, 1.4f), .2f), .3f); } return d; });
    woodStock(g, .6f, .7f); grip(g, WALNUT, .02f); gunstrap(g, -21, 48, -2.4f);
    g.add("sock", CANVAS, 900, .18f, V(-26, -3.4f, -3), V(-12, 3.4f, 10.4f), [](V p) { static const vector<V> c = Loop({V(-13.5f, 9.1f, 0), V(-19, 9.4f, 0), V(-24.6f, 9.0f, 0), V(-24.8f, -2.4f, 0), V(-19, -.9f, 0), V(-13.6f, .5f, 0)}, 5); float d = Flat(p, c, 2.62f, 1.5f); return d + .07f * std::sin(p.z * 1.7f + 2 * Noise(p * .3f)) + .06f * Noise(p * .8f); });
    g.add("cords", WEB, 460, .12f, V(-25, -3.6f, -2), V(-13, 3.6f, 10.6f), [](V p) { static const vector<V> c = Loop({V(-13.5f, 9.1f, 0), V(-19, 9.4f, 0), V(-24.6f, 9.0f, 0), V(-24.8f, -2.4f, 0), V(-19, -.9f, 0), V(-13.6f, .5f, 0)}, 5); return Slab(std::fabs(std::fabs(p.x + 19) - 3.2f) - .7f, Flat(p, c, 2.62f, 1.5f), -.1f, .26f, .1f); });
}
// ---- CINDER: a burst rifle built round a firebox. Every three rounds it breathes in.
static void cinder(Gun& g) {
    g.add("receiver", OXIDE, 3000, .16f, V(-8, -3.8f, 1.4f), V(27, 3.8f, 11.4f), [](V p) { static const vector<V> c = {V(-6.4f, 3.2f, 0), V(-6.4f, 8.4f, 0), V(-4.6f, 9.8f, 0), V(8, 9.8f, 0), V(10, 10.4f, 0), V(23.6f, 10.4f, 0), V(25.6f, 9.0f, 0), V(25.6f, 3.4f, 0), V(22.4f, 2.0f, 0), V(12, 2.0f, 0), V(10.6f, 2.9f, 0)}; float d = Ext(Poly2(p.x, p.z, c) + .4f, p.y, 2.55f, .5f) - .0f; d = Ds(d, max(Box2(p.x - 17.6f, p.z - 7.3f, 5.6f, 1.65f, .8f), 1.3f - std::fabs(p.y)), .3f); d = Groove(d, p.z - 4.6f, .15f, p.x < 9 || p.x > 10.6f ? .10f : -1.f); d = Groove(d, p.x - 9.6f, .16f, .11f); for (int i = 0; i < 3; i++) d = Ds(d, max(slot(p, -4.2f + 1.5f * i, 7.4f, .32f, 1.3f), 2.1f - std::fabs(p.y)), .12f); return d; });
    g.add("fire", EMBER, 420, .20f, V(11.4f, -2, 5), V(24, 2, 9.6f), [](V p) { return Ext(Box2(p.y, p.z - 7.3f, 1.35f, 1.35f, .9f), p.x - 17.6f, 5.1f, .5f); });
    g.add("grate", STEEL, 1200, .11f, V(11, -3.2f, 4.8f), V(24.2f, 3.2f, 9.8f), [](V p) { float f = Box2(p.x - 17.6f, p.z - 7.3f, 5.7f, 1.75f, .85f), d = Ext(std::fabs(f) - .26f, std::fabs(p.y) - 2.45f, .30f, .1f); return min(d, max(max(std::fabs(Rep(p.x - 17.6f, 1.55f, -3, 3)) - .26f, f), std::fabs(std::fabs(p.y) - 2.2f) - .24f)); });
    perforated(g, OXIDE, 25.4f, 45.6f, 2.3f, 7);
    g.add("coal", EMBER, 700, .22f, V(26, -2.1f, BORE - 2.1f), V(46, 2.1f, BORE + 2.1f), [](V p) { return Rx(p, 0, BORE, 1.66f, 27.4f, 44.8f, .3f); });
    g.add("fore", RUBBER, 1300, .16f, V(24, -3.6f, .2f), V(43, 3.6f, 7), [](V p) { float d = Ext(Box2(p.y, p.z - 4.2f, 2.75f, 2.5f, 1.5f), p.x - 33.2f, 7.9f, .8f); d = max(d, p.z - 5.6f - .3f * std::fabs(p.y)); d = Ds(d, len(p.y, p.z - BORE) - 2.5f, .15f); return Groove(d, Rep(p.x - 34, 1.6f, -3, 3), .16f, .26f); });
    g.add("barrel", GUNMETAL, 700, .15f, V(44, -2.4f, BORE - 2.4f), V(67, 2.4f, BORE + 2.4f), [](V p) { float d = Rx(p, 0, BORE, 1.1f, 45, 64, .15f); return Ds(d, Rx(p, 0, BORE, .58f, 60, 70), .06f); });
    g.add("brake", STEEL, 1200, .12f, V(60, -3.2f, BORE - 2.6f), V(71.6f, 3.2f, BORE + 2.6f), [](V p) { V q = p - V(66.0f, 0, BORE); float d = Box(q, V(4.6f, 1.75f, 1.55f), .5f); for (int i = -1; i <= 1; i++) d = Ds(d, max(Box2(q.x - 2.5f * i - .18f * std::fabs(q.y), q.z, .62f, 1.05f, .3f), .55f - std::fabs(q.y)), .15f); return Ds(d, max(len(q.y, q.z) - .72f, -9 - q.x), .08f); });
    g.add("gas", BRASS, 700, .13f, V(26, -1.6f, 8), V(58, 1.6f, 12), [](V p) { float d = Rx(p, 0, 9.9f, .72f, 26, 54.6f, .2f); d = Us(d, Rx(p, 0, 9.9f, 1.02f, 45, 47.4f, .2f), .2f); return Us(d, Box(p - V(54.4f, 0, 8.4f), V(1.1f, .8f, 1.9f), .3f), .4f); });
    g.add("handle", GUNMETAL, 1300, .14f, V(-2, -1.8f, 9), V(25, 1.8f, 15.2f), [](V p) { static const vector<V> c = Loop({V(.4f, 9.8f, 0), V(1.2f, 13.2f, 0), V(4, 14.4f, 0), V(18.4f, 14.4f, 0), V(21.4f, 13.4f, 0), V(23.4f, 10.2f, 0), V(20.4f, 10.2f, 0), V(18.4f, 12.4f, 0), V(5.6f, 12.4f, 0), V(4, 9.8f, 0)}, 4); float d = Flat(p, c, .95f, .35f); return Ds(d, Box(p - V(11, 0, 14.4f), V(13, .34f, .7f), .2f), .1f); });
    g.add("post", LAMP, 90, .12f, V(18, -1, 13), V(21, 1, 16), [](V p) { return Cap(p, V(19.6f, 0, 13.6f), V(19.6f, 0, 14.7f), .24f); });
    g.add("frame", STEEL, 1200, .16f, V(-29, -2.2f, -4), V(-5, 2.2f, 10), [](V p) { static const vector<V> c = Loop({V(-5, 8.6f, 0), V(-16, 8.4f, 0), V(-27.2f, 8.6f, 0), V(-27.4f, 2, 0), V(-27.2f, -2.8f, 0), V(-20, -1.2f, 0), V(-11.6f, 2.2f, 0), V(-5, 3.6f, 0)}, 5), h = Loop({V(-9.4f, 6.4f, 0), V(-16, 6.2f, 0), V(-24.6f, 6.2f, 0), V(-24.8f, 2, 0), V(-24.4f, -.4f, 0), V(-19, 1.2f, 0), V(-12.4f, 4.2f, 0)}, 5); float d = Flat(p, c, 1.35f, .45f); return Ds(d, Poly2(p.x, p.z, h), .3f); });
    g.add("pad", LEATHER, 700, .17f, V(-31, -2.6f, -4.6f), V(-26, 2.6f, 10.4f), [](V p) { float d = Ext(Box2(p.x + 28.4f, p.z - 3.0f, 1.1f, 6.2f, .8f), p.y, 1.95f, .8f); return Groove(d, Rep(p.z - 3, 1.5f, -4, 4), .10f, p.x < -28.6f ? .15f : -1.f); });
    g.add("rollup", CANVAS, 620, .17f, V(-26, -2.6f, 6), V(-9, 2.6f, 11.6f), [](V p) { float d = Ext(len(p.y * .9f, p.z - 8.9f) - 1.55f, p.x + 17.4f, 6.2f, .6f); return d + .08f * Noise(p * .8f) + .05f * std::sin(p.x * 1.9f); });
    g.add("ties", WEB, 380, .12f, V(-24, -2.8f, 6), V(-11, 2.8f, 11.8f), [](V p) { return Slab(std::fabs(std::fabs(p.x + 17.4f) - 3.6f) - .6f, len(p.y * .9f, p.z - 8.9f) - 1.55f, -.1f, .28f, .1f); });
    g.add("screws", BRASS, 420, .09f, V(-7, -3.2f, 2.6f), V(26, 3.2f, 10), [](V p) { float d = 1e9f; for (V s : {V(-5.2f, 3.9f, 0), V(8.0f, 3.9f, 0), V(24.4f, 3.7f, 0), V(24.4f, 9.2f, 0), V(11.0f, 3.4f, 0)}) d = min(d, Bolt_(p, s.x, s.y, 2.50f, .48f)); return d; });
    grip(g, RUBBER, .02f);
}
// ---- TIMMY II: somebody's pet. Black enamel, brass stripes, and it bites.
static void timmy(Gun& g) {
    wrenBody(g, PAINT, false); woodStock(g, .8f, .5f); perforated(g, BRASS, 25, 42.5f, 2.15f, 8);
    auto stripes = [](V p, float t0, float t1) { float s = p.x + 1.5f * std::sin(p.z * .8f) + .9f * Noise(V(p.x * .4f, 1, p.z * .5f)), k = std::fabs(Rep(s, 3.1f, -3, 8)); float w = .52f * sat((p.z - t0) / 3.6f) * sat((t1 - p.z) / .6f + .3f); return k - w; };
    g.add("stripes", BRASS, 2400, .10f, V(-6, -2.9f, 3), V(24, 2.9f, 10.6f), [=](V p) { float d = Arch(p, 2.35f, 10.0f, 2.9f, -6.4f, 24, .5f), s = stripes(p, 3.4f, 11); s = max(s, max(-In(p.x, 10.4f, 18.4f), -In(p.x, -.6f, 6.6f)) < 0 ? s : 9.f); if (p.x > 9.6f && p.x < 19.0f) s = 9; if (p.x > -.8f && p.x < 6.9f) s = 9; return Slab(s, d, -.15f, .11f, .06f); });
    g.add("fore", WALNUT, 1500, .16f, V(23, -3.6f, .6f), V(43, 3.6f, 8), [](V p) { float d = Ext(Box2(p.y, p.z - 4.4f, 2.75f, 2.8f, 1.8f), p.x - 32.8f, 8.6f, .9f); d = max(d, p.z - 6.1f - .3f * std::fabs(p.y)); d = Ds(d, len(p.y, p.z - BORE) - 2.4f, .15f); return Groove(d, Rep(p.x + p.z * .55f - 34.6f, 1.75f, -3, 3), .14f, p.z < 5.2f ? .22f : -1.f); });
    g.add("barrel", GUNMETAL, 700, .14f, V(20, -2.6f, BORE - 2.6f), V(52, 2.6f, BORE + 2.6f), [](V p) { return Rx(p, 0, BORE, 1.05f, 21, 49, .15f); });
    g.add("jaw", GUNMETAL, 1700, .11f, V(43, -3.4f, BORE - 3.6f), V(56, 3.4f, BORE + 3.6f), [](V p) { V q(p.x - 48.6f, std::fabs(p.y), p.z - BORE); float t = sat((q.x + 4) / 9), R = 1.55f + .95f * t; float up = Ell(V(q.x - .4f, q.y, q.z - .75f - .35f * t), V(5.6f, 1.7f + .4f * t, 1.55f)), dn = Ell(V(q.x + .4f, q.y, q.z + .95f + .55f * t), V(4.6f, 1.45f + .3f * t, 1.05f)); float d = Us(Us(up, dn, .4f), Ext(len(q.y, q.z) - 1.6f, q.x + 3.6f, 1.2f, .3f), .8f); (void)R; d = Ds(d, max(Box2(q.x - 3.4f, q.z + .28f, 3.6f, .34f + .42f * t, .2f), q.y - 9), .2f); d = Us(d, Ell(V(q.x + .6f, q.y - 1.05f, q.z - 2.0f), V(1.0f, .5f, .55f)), .3f); return Ds(d, max(len(q.y, q.z) - .62f, -q.x), .08f); });
    g.add("teeth", BONE, 900, .09f, V(47, -3, BORE - 2.6f), V(55, 3, BORE + 2.4f), [](V p) { V q(p.x - 48.6f, std::fabs(p.y), p.z - BORE); float d = 1e9f; for (int i = 0; i < 4; i++) { float x = .8f + 1.05f * i, t = sat((x + 4) / 9), y = 1.25f + .15f * t - .10f * i * i * .3f, h = .28f + .42f * t; d = min(d, Taper(q, V(x, y, -.28f + h + .15f), V(x + .1f, y, -.28f + h - .62f), .26f, .05f)); d = min(d, Taper(q, V(x + .5f, y - .1f, -.28f - h - .1f), V(x + .6f, y - .1f, -.28f - h + .52f), .22f, .05f)); } return d; });
    g.add("eyes", EMBER, 160, .10f, V(47, -2.4f, BORE + 1.2f), V(51, 2.4f, BORE + 3), [](V p) { return Ell(V(p.x - 48.3f, std::fabs(p.y) - 1.36f, p.z - BORE - 2.02f), V(.52f, .30f, .34f)); });
    g.add("rail", GUNMETAL, 560, .13f, V(3, -1.6f, 9.2f), V(23, 1.6f, 11.6f), [](V p) { float d = Box(V(p.x - 13, p.y, p.z - 10.15f), V(8.6f, .95f, .45f), .15f); return Ds(d, max(std::fabs(Rep(p.x - 13, 1.35f, -5, 5)) - .30f, 10.25f - p.z), .08f); }); ring(g, 9.6f, 13.2f, 1.6f, VISOR);
}
static void oxide(Gun& g) {  badge(g, 1.6f, 6.6f, 2.5f, 1.0f);
    g.add("straps", GUNMETAL, 900, .12f, V(-7, -3.4f, 2.4f), V(28, 3.4f, 11), [](V p) { float d = Arch(p, 2.5f, 10.2f, 2.9f, -6, 26.4f, .5f); return min(Slab(std::fabs(p.x + 4.4f) - .9f, d, -.2f, .24f, .1f), Slab(std::fabs(p.x - 23.6f) - 1.1f, d, -.2f, .24f, .1f)); });
    g.add("studs", BRASS, 560, .09f, V(-7, -3.4f, 2.6f), V(28, 3.4f, 10), [](V p) { float d = 1e9f; for (V s : {V(-4.4f, 4.0f, 0), V(-4.4f, 7.4f, 0), V(23.6f, 4.0f, 0), V(23.6f, 7.4f, 0), V(8.6f, 4.0f, 0)}) d = min(d, Bolt_(p, s.x, s.y, s.x > 0 && s.x < 20 ? 2.48f : 2.70f, .46f)); return d; });  // the breaker: a short heavy barrel in a wrapped jacket, one slow hard knock at a time
    g.add("receiver", OXIDE, 2200, .17f, V(-7, -3.6f, 1.6f), V(28, 3.6f, 11), [](V p) { float d = Arch(p, 2.5f, 10.2f, 2.9f, -6, 26.4f, .5f); d = Us(d, Ext(Box2(p.x - 16.6f, p.z - 2.8f, 4.8f, 1.7f, .5f), p.y, 2.3f, .4f), .5f); d = Ds(d, max(max(In(p.x, 9.2f, 17.8f), In(p.z, 6.1f, 8.9f)), .9f - p.y), .25f); return Groove(d, p.x - 7.2f, .15f, .11f); });
    g.add("bolt", STEEL, 500, .13f, V(8, -1.4f, 5), V(19, 5.6f, 10), [](V p) { float d = Rx(p, .6f, 7.5f, 1.55f, 8.6f, 18.4f, .2f); d = min(d, Cap(p, V(11, 1.8f, 7.5f), V(10.6f, 4.0f, 7.1f), .42f)); return Us(d, Sph(p - V(10.5f, 4.6f, 7.0f), .85f), .3f); });
    g.add("jacket", RAG, 2200, .18f, V(25, -4.4f, BORE - 4.4f), V(56, 4.4f, BORE + 4.4f), [](V p) { float r = len(p.y, p.z - BORE), a = std::atan2(p.z - BORE, p.y), s = p.x + a * .42f; float d = Ext(r - 2.55f - .22f * std::fabs(std::sin(s * PI / 2.5f)), p.x - 40.6f, 13.6f, .5f); return d + .06f * Noise(p * .9f); });
    g.add("rings", BRASS, 800, .13f, V(25, -4.4f, BORE - 4.4f), V(74, 4.4f, BORE + 4.4f), [](V p) { float r = len(p.y, p.z - BORE), d = 1e9f; for (float x : {27.2f, 54.4f}) d = min(d, Ext(std::fabs(r - 2.35f) - .62f, p.x - x, .8f, .2f)); return d; });
    g.add("barrel", GUNMETAL, 900, .16f, V(24, -3.6f, BORE - 3.6f), V(76, 3.6f, BORE + 3.6f), [](V p) { float r = len(p.y, p.z - BORE), d = Rx(p, 0, BORE, 1.75f, 26, 72, .2f); d = Us(d, Ext(r - 2.55f, p.x - 70, 4.2f, .5f), .8f); for (float x : {67.6f, 70.0f, 72.4f}) d = Groove(d, p.x - x, .2f, .26f); return Ds(d, max(r - 1.05f, 60 - p.x), .1f); });
    g.add("fore", WALNUT, 1100, .17f, V(26, -3.4f, -1), V(40, 3.4f, 5.4f), [](V p) { float d = Ext(Box2(p.y, p.z - 2.9f, 2.4f, 2.1f, 1.5f), p.x - 33, 5.6f, 1.0f); return Groove(d, Rep(p.x - 33, 1.7f, -2, 2), .16f, .26f); });
    g.add("rail", GUNMETAL, 420, .13f, V(2, -1.6f, 9.2f), V(20, 1.6f, 12), [](V p) { return Box(V(p.x - 11, p.y, p.z - 10.4f), V(7.4f, .95f, .5f), .2f); }); ring(g, 9.0f, 13.4f, 1.7f, VISOR);
    woodStock(g, 1.0f, .4f); grip(g, WALNUT, .03f);
}
// ---- what the Choir hands to the people it borrows
static void reed(Gun& g) {
    g.add("tube", BRASS, 2600, .18f, V(-12, -5, BORE - 5), V(72, 5, BORE + 5), [](V p) { float r = len(p.y, p.z - BORE), t = sat((p.x - 40) / 28), R = 1.5f + .25f * sat((p.x + 8) / 40) + 2.5f * t * t * t; float d = Ext(r - R, p.x - 30, 39, .18f) * .92f; d = Ds(d, max(r - R + .3f, 48 - p.x), .1f); for (float x : {-4.f, 12.f, 26.f, 40.f}) d = Us(d, Slab(std::fabs(p.x - x) - .6f, r - R, -.3f, .35f, .15f), .15f); return d; });
    g.add("throat", EMBER, 260, .25f, V(46, -3, BORE - 3), V(56, 3, BORE + 3), [](V p) { return Rx(p, 0, BORE, 1.35f, 48.6f, 51, .3f); });
    g.add("stockwood", WALNUT, 1700, .2f, V(-29, -3, -4), V(24, 3, 7), [](V p) { static const vector<V> c = Loop({V(22, 5.4f, 0), V(8, 5.6f, 0), V(-6, 6.4f, 0), V(-16, 6.6f, 0), V(-27, 6.8f, 0), V(-28, -2.2f, 0), V(-22, -1.6f, 0), V(-8, 2.0f, 0), V(4, 2.6f, 0), V(20, 2.6f, 0)}, 5); float d = Flat(p, c, 1.75f, 1.0f); return Ds(d, len(p.y, p.z - BORE) - 1.65f, .15f); });
    g.add("keys", STEEL, 1100, .13f, V(6, -3.6f, 6), V(34, 3.6f, 11), [](V p) { float x = Rep(p.x - 19, 4.4f, -2, 2); float d = Ext(len(x, p.y) - 1.1f, p.z - 8.9f, .28f, .15f); d = Us(d, Cap(V(x, p.y, p.z), V(0, 0, 7.4f), V(0, 0, 8.8f), .35f), .2f); return min(d, Cap(p, V(9, 2.3f, 7.2f), V(30, 2.3f, 7.2f), .3f)); });
    g.add("binding", LEATHER, 700, .15f, V(28, -3, 3), V(39, 3, 10), [](V p) { float r = len(p.y, p.z - BORE) - 1.78f; return Ext(r - .35f - .16f * std::fabs(std::sin(p.x * 2.4f)), p.x - 33.4f, 4.4f, .3f); });
    g.add("hose", RUBBER, 700, .18f, V(-14, -6, -10), V(2, 4, 8), [](V p) { static const vector<V> c = Spline({V(-7.6f, 0, 6.4f), V(-10.6f, -1.6f, 4.6f), V(-9.6f, -4.0f, -1), V(-4, -4.4f, -6.6f)}, 7); float s; return Curve(p, c, .95f, &s) - .16f * std::fabs(std::sin(s * 2.2f)); }); grip(g, LEATHER, .03f);
}
static void torch(Gun& g) {
    g.add("lance", STEEL, 1800, .19f, V(-10, -4, BORE - 4), V(66, 4, BORE + 4), [](V p) { float r = len(p.y, p.z - BORE), d = Rx(p, 0, BORE, 1.5f, -8, 52, .2f); d = Us(d, Ext(std::fabs(r - 2.75f + .9f * sat((60 - p.x) / 9)) - .35f, p.x - 57, 6.4f, .2f), .3f); float a = std::atan2(p.z - BORE, p.y); d = Ds(d, max(std::fabs(std::fmod(a + 7 * PI, PI / 3) - PI / 6) * 2.4f - .38f, In(p.x, 54, 60)), .15f); return d; });
    g.add("pilot", EMBER, 300, .25f, V(50, -2.4f, BORE - 2.4f), V(62, 2.4f, BORE + 2.4f), [](V p) { return Taper(p, V(52, 0, BORE), V(59, 0, BORE), 1.5f, .7f); });
    g.add("tank", BRASS, 1600, .19f, V(4, -4, -6), V(28, 4, 5), [](V p) { V q = p - V(16.6f, 0, .4f); float d = Us(Ext(len(q.y, q.z) - 2.7f, q.x, 6.5f, 1.2f), 1e3f, .1f); d = Us(d, Ell(q - V(6.4f, 0, 0), V(2.6f, 2.5f, 2.5f)), .5f); for (float x : {-4.2f, 3.6f}) d = Us(d, Slab(std::fabs(q.x - x) - .6f, len(q.y, q.z) - 2.7f, -.2f, .3f, .15f), .15f); return d; });
    g.add("body", OXIDE, 1500, .18f, V(-8, -3.6f, 1.6f), V(28, 3.6f, 10.6f), [](V p) { float d = Arch(p, 2.45f, 9.6f, 2.9f, -6.6f, 12.6f, .6f); return Groove(d, Rep(p.x - 3, 3.4f, -2, 2), .14f, .12f); });
    g.add("wheel", BRASS, 700, .13f, V(-2, 1.6f, 3), V(9, 5, 11), [](V p) { V q(p.x - 3.4f, p.z - 6.6f, p.y - 3.5f); float r = len(q.x, q.y), d = len(r - 2.4f, q.z) - .36f; V k = Around(q, 5); d = min(d, Cap(k, V(0, 0, 0), V(2.4f, 0, 0), .26f)); return min(d, Ext(r - .55f, q.z + .5f, 1.0f, .15f)); });
    g.add("lagging", RAG, 900, .18f, V(26, -3.2f, BORE - 3.2f), V(46, 3.2f, BORE + 3.2f), [](V p) { float r = len(p.y, p.z - BORE), a = std::atan2(p.z - BORE, p.y); return Ext(r - 2.0f - .2f * std::fabs(std::sin((p.x + a * .4f) * 1.4f)), p.x - 35.6f, 8.4f, .4f) + .05f * Noise(p); });
    g.add("hose", RUBBER, 700, .18f, V(-26, -7, -12), V(0, 5, 8), [](V p) { static const vector<V> c = Spline({V(-6, 0, 6), V(-12, -1, 5.2f), V(-16, -3.6f, .6f), V(-14, -5.0f, -8)}, 7); float s; return Curve(p, c, 1.2f, &s) - .2f * std::fabs(std::sin(s * 1.9f)); }); grip(g, RUBBER, .03f);
}
// ---- what moves. Magazines hang from (0,0,0) = the middle of the well's mouth; the charging knob sits on its own axis.
static float curved(V p, float R) { return R > 1e5f ? p.x : R - len(p.x - R, p.z); }
static void magWren(Gun& g) {
    auto at = [](V p) { float a = std::atan2(-p.z, 46 + 0.f - p.x), r = len(46 - p.x, p.z); return V(46 - r, p.y, -a * 46); };
    g.add("case", GUNMETAL, 1200, .14f, V(-4, -2, -18), V(9, 2, 3), [=](V p) { V q = at(p); float d = Ext(Box2(q.x, q.y, 2.75f, 1.25f, .35f), q.z + 6.6f, 9.0f, .25f); d = Us(d, max(std::fabs(std::fabs(q.x) - 1.1f) - .28f, max(std::fabs(q.y) - 1.38f, In(q.z, -14, -1.6f))), .15f); return Ds(d, max(max(std::fabs(q.x + 0) - .34f, std::fabs(Rep(q.z + 7.4f, 2.2f, -2, 2)) - .62f), 1.05f - std::fabs(q.y)), .08f); });
    g.add("rounds", BRASS, 420, .16f, V(-3, -1.2f, -15), V(8, 1.2f, 4.4f), [=](V p) { V q = at(p); float z = Rep(q.z + 6, 1.1f, -7, 8); return Ext(len(q.y, z) - .48f, q.x, 2.1f, .2f); });
    g.add("sole", BRASS, 260, .12f, V(-4, -2.2f, -18), V(10, 2.2f, -13), [=](V p) { V q = at(p); return Ext(Box2(q.x, q.y, 3.05f, 1.55f, .4f), q.z + 15.8f, .55f, .2f); });
    g.add("tab", WEB, 200, .12f, V(-3, -1.4f, -20.6f), V(10, 1.4f, -14.6f), [=](V p) { V q = at(p); return Ext(D(Box2(q.x, q.z + 17.4f, 1.3f, 1.5f, 1.0f), Box2(q.x, q.z + 17.5f, .85f, 1.0f, .7f)), q.y, .62f, .1f); });
}
static void magDrum(Gun& g) {
    g.add("neck", GUNMETAL, 360, .15f, V(-4, -2, -4), V(4, 2, 3), [](V p) { return Ext(Box2(p.x, p.y, 2.75f, 1.3f, .35f), p.z + .4f, 2.8f, .25f); });
    g.add("drum", BRASS, 1500, .15f, V(-7, -3.6f, -14), V(7, 3.6f, 0), [](V p) { V q(p.x, p.z + 7.2f, p.y); float r = len(q.x, q.y), d = Ext(r - 5.6f, q.z, 2.35f, .5f); d = Groove(d, std::fabs(q.z) - 1.3f, .12f, .14f); V k = Around(q, 8); d = Us(d, Cap(V(k.x, k.y, q.z), V(5.75f, 0, -2.4f), V(5.75f, 0, 2.4f), .34f), .1f); return Ds(d, max(r - 3.9f, 2.05f - std::fabs(q.z)), .2f); });
    g.add("skin", BONE, 420, .2f, V(-5, -2.6f, -12), V(5, 2.6f, -2.6f), [](V p) { V q(p.x, p.z + 7.2f, p.y); return Ext(len(q.x, q.y) - 3.8f, q.z, 2.12f, .15f); });
    g.add("key", STEEL, 300, .12f, V(-3, -3.6f, -9.6f), V(3, 3.6f, -4.8f), [](V p) { V q(p.x, p.z + 7.2f, std::fabs(p.y) - 2.35f); return Us(Ext(len(q.x, q.y) - .9f, q.z, .5f, .2f), Ext(Box2(q.x, q.y, 1.9f, .38f, .3f), q.z - .4f, .25f, .1f), .15f); });
}
static void magBox(Gun& g) {
    g.add("case", GUNMETAL, 700, .15f, V(-4.4f, -2, -9), V(4.4f, 2, 3), [](V p) { float d = Ext(Box2(p.x, p.y, 3.4f, 1.2f, .35f), p.z + 2.2f, 4.6f, .25f); return Us(d, max(std::fabs(std::fabs(p.x) - 1.6f) - .3f, max(std::fabs(p.y) - 1.36f, In(p.z, -5.4f, -.4f))), .15f); });
    g.add("sole", BRASS, 240, .12f, V(-5, -2.2f, -9), V(5, 2.2f, -5.6f), [](V p) { return Ext(Box2(p.x, p.y, 3.75f, 1.5f, .4f), p.z + 7.0f, .45f, .2f); }); g.add("round", BRASS, 160, .13f, V(-4, -1, .8f), V(4, 1, 4), [](V p) { return Us(Rx(p, 0, 2.6f, .52f, -3, 1.6f, .1f), Taper(p, V(1.4f, 0, 2.6f), V(3.2f, 0, 2.6f), .4f, .1f), .2f); });
}
static void magSlab(Gun& g) {
    g.add("case", GUNMETAL, 900, .15f, V(-6, -2.2f, -17), V(6, 2.2f, 3), [](V p) { V q(p.x + .16f * p.z, p.y, p.z); float d = Ext(Box2(q.x, q.y, 3.2f, 1.45f, .4f), q.z + 5.4f, 7.8f, .3f); for (int i = 0; i < 4; i++) d = Ds(d, max(Box2(q.x, q.z + 3.4f + 2.6f * i, 2.3f, .55f, .4f), 1.2f - std::fabs(q.y)), .15f); return d; });
    g.add("glow", EMBER, 200, .2f, V(-6, -1.4f, -14), V(6, 1.4f, 0), [](V p) { V q(p.x + .16f * p.z, p.y, p.z); return Ext(Box2(q.x, q.y, 2.5f, 1.1f, .3f), q.z + 7.3f, 4.8f, .3f); }); g.add("sole", BRASS, 260, .13f, V(-6, -2.4f, -17), V(7, 2.4f, -12), [](V p) { V q(p.x + .16f * p.z, p.y, p.z); return Ext(Box2(q.x, q.y, 3.6f, 1.8f, .5f), q.z + 13.5f, .6f, .25f); });
}
static void bolt(Gun& g) { g.add("knob", BRASS, 520, .09f, V(-1.6f, -3.2f, -1.4f), V(1.6f, .6f, 1.4f), [](V p) { V q(p.x, p.z, -p.y); float r = len(q.x, q.y), d = Us(Ext(r - .42f, q.z - .6f, 1.2f, .1f), Ext(r - .86f, q.z - 2.0f, .75f, .25f), .2f); V k = Around(q, 14); return Ds(d, Cap(k, V(.9f, 0, 1.4f), V(.9f, 0, 2.6f), .09f), .03f); }); }
static void jewel(Gun& g) { g.add("glass", LAMP, 160, .06f, V(-.8f, -.8f, -.4f), V(.8f, .8f, .8f), [](V p) { return Ell(p - V(0, 0, .1f), V(.40f, .40f, .30f)); }); g.add("cup", BRASS, 260, .06f, V(-.9f, -.9f, -.5f), V(.9f, .9f, .6f), [](V p) { return Ext(std::fabs(len(p.x, p.y) - .50f) - .13f, p.z, .24f, .08f); }); }
static void relay(Gun& g) {  // the bank of coils that clips under the barrel when Timmy is let off the lead
    g.add("frame", BRASS, 900, .14f, V(-7, -3, -3), V(7, 3, 3), [](V p) { float d = 1e9f; for (float x : {-5.2f, 0.f, 5.2f}) d = min(d, Ext(std::fabs(len(p.y, p.z) - 1.75f) - .24f, p.x - x, .5f, .12f)); V k = Around(V(p.y, p.z, p.x), 4, PI / 4); return min(d, Cap(k, V(1.75f, 0, -5.4f), V(1.75f, 0, 5.4f), .26f)); });
    g.add("coil", EMBER, 700, .16f, V(-6, -2, -2), V(6, 2, 2), [](V p) { return Ext(len(p.y, p.z) - 1.25f - .18f * std::fabs(std::sin(p.x * 3.1f)), p.x, 4.9f, .3f); });
}

int main(int argc, char** argv) {
    string only, holdName = "wren"; for (int i = 1; i < argc; i++) { string a = argv[i]; if (a.substr(0, 5) == "only=") only = a.substr(5); if (a.substr(0, 5) == "hold=") holdName = a.substr(5); }
    double t0 = omp_get_wtime(); const string O = "Saved/Atelier/"; vector<Gun> all; auto reg = [&](const char* n, void (*f)(Gun&)) { if (!only.empty() && ("," + only + ",").find("," + string(n) + ",") == string::npos) return; Gun g; g.name = n; f(g); all.push_back(g); };
    reg("gun_wren", wren); reg("gun_vespers", vespers); reg("gun_knell", knell); reg("gun_cinder", cinder); reg("gun_timmy", timmy); reg("gun_rush", rush); reg("gun_oxide", oxide); reg("gun_reed", reed); reg("gun_torch", torch); reg("mag_wren", magWren); reg("mag_drum", magDrum); reg("mag_box", magBox); reg("mag_slab", magSlab); reg("gun_bolt", bolt); reg("gun_jewel", jewel); reg("gun_relay", relay);
    std::map<string, Model> made; for (auto& g : all) { vector<Model> m(3); make(m, g.P); for (auto& x : m) light(x, 36, 7, .8f); for (int l = 0; l < 3; l++) m[l].save(O + g.name + "_" + char('0' + l) + ".mdl"); printf("%-12s %zu / %zu / %zu tris\n", g.name.c_str(), m[0].t.size(), m[1].t.size(), m[2].t.size()); made[g.name] = m[0]; }
    printf("sculpted %.1fs\n", omp_get_wtime() - t0);
    // the wall chart: each gun from its right and its left, magazine and knob in place. x runs to the camera's right when seen from -y.
    std::map<string, string> mag = {{"gun_wren", "mag_wren"}, {"gun_vespers", "mag_drum"}, {"gun_knell", "mag_box"}, {"gun_cinder", "mag_slab"}, {"gun_timmy", "mag_drum"}, {"gun_rush", "mag_wren"}, {"gun_oxide", "mag_box"}};
    auto need = [&](const string& n) -> Model { if (made.count(n)) return made[n]; Model m; vector<string> b; load_model(O + n + "_0.mdl", m, b); return m; };
    auto dressed = [&](const string& n) { Model m = need(n); Pose f; f.m[0] = V(1, 0, 0); f.m[1] = V(0, 1, 0); f.m[2] = V(0, 0, 1); if (mag.count(n)) { f.t = V(16.6f, 0, 1.6f); join(m, need(mag[n]), f); f.t = V(13.4f, -2.2f, 7.3f); join(m, need("gun_bolt"), f); } return m; };
    vector<string> row; for (auto& g : all) if (g.name.substr(0, 4) == "gun_" && g.P.size() > 5) row.push_back(g.name); if (row.empty()) return 0;
    Model wall; vector<Shot> sh; for (size_t i = 0; i < row.size(); i++) { Model m = dressed(row[i]); Pose f; f.m[0] = V(1, 0, 0); f.m[1] = V(0, 1, 0); f.m[2] = V(0, 0, 1); f.t = V(0, 400.f * i, 0); join(wall, m, f); float c = row[i] == "gun_knell" ? 28 : 18; sh.push_back({180, 6, V(c, 400.f * i, 3), 46}); sh.push_back({28, 10, V(c, 400.f * i, 3), 46}); }
    picture(wall, inks(), sh, 1000, 420, 2, O + "guns.ppm");
    Rig rest, aim; rest.load("Saved/Crew/rest.pose"); aim.load("Saved/Crew/aim.pose"); Model M; vector<string> b; load_model(O + "courier_0.mdl", M, b); Pose g = carry(aim); bend(M, b, rest, aim); join(M, dressed("gun_" + holdName), g); V c = g.out(V(8, 0, 2));
    vector<Shot> hs = {{90, 0, c, 90}, {-90, 0, c, 90}, {35, 5, c, 120}, {165, 12, c, 120}, {0, 88, c, 90}}; picture(M, inks(), hs, 480, 480, 5, O + "gunhold.ppm"); printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
