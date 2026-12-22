// The Borrowed: people the Choir plays like instruments. Ragged choir robes, an enamel mask pierced like a violin,
// a bellows strapped over the lungs and a rank of organ pipes that sings with their breath.
//   build.sh host [stoker] [fresh] [only=NAME]      writes Saved/Atelier/host_0..2.mdl (or stoker_0..2.mdl)
#include "atelier.h"
#include "wear.inl"

static const float TILT = 8 * PI / 180;
static V M_(V p) { V d = p - V(0, 4.4f, 169.2f); float c = std::cos(TILT), s = std::sin(TILT); return {d.x, d.y * c - d.z * s, d.y * s + d.z * c}; }  // mask frame: y out of the face, tipped down
static float egg(V q) { float e = Ell(q, V(8.9f, 9.8f, 13.6f)); float k = q.x / 1.25f; return e - .5f * std::exp(-k * k) * sat((q.y - 3) / 4) * ease(-10, -2, q.z) * (1 - ease(5, 11, q.z)); }
static float crackf(V q) { static const vector<V> a = {V(3.2f, 11.5f, 0), V(1.2f, 8.4f, 0), V(2.3f, 6.2f, 0), V(.6f, 4.1f, 0), V(1.4f, 2.6f, 0)}, b = {V(1.2f, 8.4f, 0), V(-1.6f, 7.2f, 0), V(-2.4f, 5.4f, 0)}, c = {V(-7.5f, -3.0f, 0), V(-5.4f, -4.6f, 0), V(-5.0f, -7.0f, 0)}; V k(q.x, q.z, 0); return min(Curve(k, a, 0), min(Curve(k, b, 0), Curve(k, c, 0))); }
static float mask(V p) {
    V q = M_(p); float e = egg(q), d = Slab(4.4f - q.y, e, -.5f, .42f, .34f); float f = fhole(std::fabs(q.x) - 3.75f, q.z - 1.3f); d = Us(d, Slab(max(f - .62f, .1f), e, -.3f, .42f, .1f), .2f); d = Ds(d, max(f, e - 2), .16f);
    d = Ds(d, max(crackf(q) - .07f, -.05f - e), .06f); d = Groove(d, len(q.x / 6.6f, (q.z + .2f) / 10.9f) * 8.6f - 8.6f, .10f, .11f); return d;
}
static float stove(V p) {  // the stoker's mask is a furnace door
    V q = M_(p); float e = Ell(q, V(9.6f, 9.6f, 13.0f)), sq = Box2(q.x, q.z + .2f, 8.3f, 11.6f, 3.4f), d = Slab(max(4.0f - q.y, sq), e, -.7f, .5f, .3f);
    float slats = max(std::fabs(Rep(q.z - .4f, 2.3f, -2, 2)) - .52f, std::fabs(q.x) - 5.4f + .10f * q.z * q.z * .2f); d = Us(d, Slab(max(std::fabs(Rep(q.z - .4f, 2.3f, -2, 2)) - 1.0f, std::fabs(q.x) - 6.1f), e, .1f, 1.0f, .3f), .3f); d = Ds(d, max(slats, e - 3), .2f);
    d = Us(d, Slab(max(std::fabs(sq + .8f) - .45f, 3.6f - q.y), e, .2f, .95f, .3f), .3f); V h(q.x + 8.1f, q.y - 6.8f, Rep(q.z, 11.f, 0, 0) ); d = min(d, max(Cap(V(q.x + 8.4f, q.y - 6.6f, std::fabs(q.z) - 5.4f), V(0, 0, -1.6f), V(0, 0, 1.6f), .85f), -1e9f)); (void)h; return d;
}

// ------------------------------------------------------------------------------------------------ organ pipes: foot, mouth with drawn lips, hollow top
struct Pipe { float x, r, top, mouth; int slot; float bent; };
static const vector<Pipe> RANK = {{-14.8f, 1.35f, 171, 13, BRASS, 0}, {-10.6f, 1.6f, 182, 15, STEEL, 0}, {-6.0f, 1.8f, 194, 17, BRASS, 0}, {-1.0f, 2.0f, 207, 25, STEEL, 0}, {4.6f, 2.35f, 214, 27, BRASS, 0}, {10.6f, 2.1f, 197, 17, STEEL, .5f}, {15.9f, 1.75f, 180, 14, BRASS, 0}};
static Pose pipeAt(const Pipe& k) { V z = unit(V(k.x * .017f, -.12f, 1)); Pose r; r.m[2] = z; r.m[1] = unit(V(k.x * .035f, 1, 0) - z * dot(V(k.x * .035f, 1, 0), z)); r.m[0] = cross(r.m[1], r.m[2]); r.t = V(k.x * .90f, -20.6f + .012f * k.x * k.x, 144.0f); return r; }
static float pipe(V p, const Pipe& k) {
    Pose f = pipeAt(k); V q = f.in(p); float L = (k.top - 144) / f.m[2].z, R = k.r, rr = len(q.x, q.y), m0 = k.mouth, m1 = m0 + .95f * R;
    float rad = R * mix(.34f, 1, sat(q.z / 7.5f)); float d = Is(rr - rad, std::fabs(q.z - L * .5f) - L * .5f, .15f);
    float up = q.z - m1, dn = m0 - q.z, half = .70f * R; float leafU = std::fabs(q.x) - half * std::sqrt(sat(1 - up / (3.4f * R))), leafD = std::fabs(q.x) - half * std::sqrt(sat(1 - dn / (1.9f * R)));  // pressed lips
    if (q.y > 0) { if (up > -.1f && up < 3.4f * R) d = max(d, min(q.y - R * (.62f + .10f * up / R), -leafU + .0f)); if (dn > -.1f && dn < 1.9f * R) d = max(d, min(q.y - R * (.66f + .14f * dn / R), -leafD)); }
    d = D(d, max(rr - R + .30f, L - 7 - q.z)); d = Ds(d, max(max(std::fabs(q.x) - half, std::fabs(q.z - (m0 + m1) * .5f) - (m1 - m0) * .5f), .05f * R - q.y), .06f); d = D(d, max(rr - R * .58f, max(m0 - .4f - q.z, q.z - m1 - .9f)));
    d = min(d, max(Box(V(std::fabs(q.x) - half - .12f, q.y - R * .74f, q.z - (m0 + m1) * .5f), V(.11f, R * .42f, (m1 - m0) * .62f), .05f), -1e9f));  // ears
    d = Us(d, Slab(std::fabs(q.z - L + 2.6f) - 1.2f, rr - R, -.1f, .24f, .1f), .06f);
    if (k.bent > 0) { float cut = q.z - L + 6 + 1.4f * q.x / R + .7f * Noise(V(q.x, q.y, 0) * 1.6f); d = max(d, cut); }
    return d;
}
static float pipeGlow(V p, const Pipe& k) { V q = pipeAt(k).in(p); return Box(q - V(0, -.05f * k.r, k.mouth + .5f * k.r), V(k.r * .70f, .16f, k.r * .62f), .08f); }
static float yokef(V p, float* along = nullptr) {
    static const vector<V> c = Spline({V(0, 19.6f, 138.5f), V(8.8f, 17.8f, 141.f), V(15.6f, 9.5f, 148.f), V(17.2f, -2, 152.8f), V(13, -13.5f, 151.f), V(5, -19.5f, 146.5f), V(-1, -20, 146)}, 8); return Curve(V(std::fabs(p.x), p.y, p.z), c, 2.05f, along);
}

int main(int argc, char** argv) {
    bool fresh = false, stoker = false; string only; for (int i = 1; i < argc; i++) { string a = argv[i]; if (a == "fresh") fresh = true; if (a == "stoker") stoker = true; if (a.substr(0, 5) == "only=") only = a.substr(5); }
    double t0 = omp_get_wtime(); body.load("Saved/Crew/manny.body"); wrapMesh = load_wrap("Saved/Crew/core.bin"); measure(); skinF.build(wrapMesh, .6f, 5); skinF.soften(1); const string O = "Saved/Atelier/", NAME = stoker ? "stoker" : "host";

    Mesh legs = load_wrap(O + "courier_legs.bin"), skull = carve([](V p) { return Us(Ell(p - V(0, .9f, 171), V(7.7f, 9.7f, 10.6f)), Us(Ell(p - V(0, 3.2f, 163.5f), V(6.2f, 7.4f, 7)), len(p.x, p.y + .8f) - 6 + max(p.z - 166, 0.f) * 3, 3), 4); }, V(-12, -14, 156), V(12, 15, 184), .8f); skull.face_normals();
    static Field pants; { Mesh a = wrapMesh; a.add(legs); pants.wrap(a, .6f, 4, .7f, V(-60, -40, 0), V(60, 40, 190)); }
    // ---- the robe: a coat to the knee, split in front, its hem torn to strips. It hangs from a hull that spans both legs.
    auto hull = [](V p) { float t = sat((98 - p.z) / 52), a = mix(16.4f, 22.5f, t), b = mix(11.8f, 17.5f, t); V q(p.x / a, (p.y - 1.8f) / b, 0); float e = (len(q.x, q.y) - 1) * min(a, b); e = max(e, max(p.z - 101, 34 - p.z)); return Us(pants(p) - .3f, e, 5); };
    Garment c; c.gravity = 420; c.bend = .26f; c.thick = .5f;
    c.cut = [](V p) {
        float x = std::fabs(p.x), a = std::atan2(p.x, p.y - 2), arm = x > 26 ? fore(V(x, p.y, p.z)).z - 12.5f - 2.2f * Noise(V(a * 2.2f, p.x * .3f, 4)) : -9, neck = x < 13 ? p.z - 151 - .1f * p.y : -9.f; float hem = 50 + 5.5f * Noise(V(a * 1.9f, 3, 1)) + 2.2f * Noise(V(a * 7, 1, 7));
        float tear = 1e9f; for (int k = 0; k < 7; k++) { float ta = -2.9f + .93f * k + .3f * Hash(k, 1, 2), h = 57 + 13 * Hash(k, 5, 1); tear = min(tear, max(std::fabs(a - ta - .03f * std::sin(p.z * .4f + k)) * 19 - .10f * max(h - p.z, 0.f), p.z - h)); }
        float slit = max(std::fabs(p.x - .6f) - .5f - .075f * max(97 - p.z, 0.f), max(p.z - 97, 3 - p.y)), r = max(max(arm, neck), p.z < 90 ? hem - p.z : -9.f); return max(r, x < 26 ? max(-slit, -tear) : -9.f); };
    c.loose = [](V p) { float x = std::fabs(p.x); return p.z < 97 && x < 27 ? .4f : .7f + 1.1f * ease(100, 112, p.z) * (p.z > 146 && x < 13 ? .4f : 1.f); };
    c.extra = [](V m, V d) { float x = std::fabs(m.x), arm = ease(18, 26, x) * (m.z > 95 ? 1 : 0); V q(x, m.y, m.z), e(m.x < 0 ? -d.x : d.x, d.y, d.z), ax = unit(mix(udir, fdir, ease(-4, 4, dot(q - elbow, unit(udir + fdir))))); ax = unit(mix(V(0, 0, 1), ax, arm)); float a = dot(e, ax), r = std::sqrt(max(len2(e) - a * a, 0.f)); float low = m.z < 97 && x < 27 ? 1.f : 0.f; return len(a * (1 + mix(.05f, .11f, arm) * (1 - low)), r * mix(1.05f, 1.03f, low)); };
    c.hold = [](V) { return 0.f; }; c.edge = [](V p) { return p.z > 140 ? 1.f : std::fabs(p.x) > 27 ? .25f : 0.f; }; c.press = [](V p) { return std::fabs(p.z - 101.5f) < 2.6f && std::fabs(p.x) < 27 ? 1.0f : 1e9f; };
    Mesh coat = read_or(O + "host_coat.bin", fresh, [&] { Mesh b = carve(hull, V(-60, -40, 30), V(60, 42, 158), 1.05f); b.face_normals(); return drape(b, c, pants, "robe"); });

    // ---- the cowl: hood and shoulder cape in one piece, laid over the dressed body
    Field under; { Mesh a = wrapMesh; a.add(skull); a.add(coat); under.wrap(a, .55f, 4, .7f, V(-60, -40, 100), V(60, 40, 190)); }
    static V HC(0, .8f, 170.2f); auto cowl = [&](V p) { float h = Ell(p - HC, V(10.6f, 13.2f, 13.4f)), n = Ext(len(p.x / 1.0f, p.y + 1.5f) - 11.5f, p.z - 155, 9, 3), s = max(under(p) - .6f, 126 - p.z); return Us(Us(h, n, 7), s, 9); };
    Garment w; w.gravity = 380; w.bend = .24f; w.thick = .5f;
    w.cut = [](V p) { float x = std::fabs(p.x), a = std::atan2(p.x, p.y), along = x > 17 ? upper(V(x, p.y, p.z)).z - 11.5f - 2.4f * Noise(V(a * 5, 2, 9)) : -9.f, hem = 133.5f + 3.2f * Noise(V(a * 2.6f, 8, 2)) + 1.6f * Noise(V(a * 9, 8, 5)) - (p.y < 0 ? 4 : 0) - p.z; float face = p.y > 1 ? 1 - len(p.x / 8.2f, (p.z - 168.6f) / 12.2f) : -1.f; return max(max(along, hem), face * 8.f); };
    w.loose = [](V p) { return p.z > 158 ? .5f : .9f; }; w.extra = [](V m, V d) { float k = ease(166, 150, m.z); return len(d.z * (1 + .10f * k), len(d.x, d.y) * (1.02f + .07f * k)); }; w.hold = [](V) { return 0.f; }; w.edge = [](V p) { return p.z > 153 ? 1.f : 0.f; };
    Mesh hood = read_or(O + "host_hood.bin", fresh, [&] { Mesh b = carve(cowl, V(-46, -34, 122), V(46, 34, 190), .95f); b.face_normals(); return drape(b, w, under, "cowl"); });

    { Mesh a = wrapMesh; a.add(skull); a.add(coat); a.add(legs); a.add(hood); suit.wrap(a, .5f, 4, .8f, V(-60, -40, 0), V(60, 40, 190)); smooth = suit; smooth.soften(5); } hands(); printf("dressed %.1fs\n", omp_get_wtime() - t0);

    vector<Model> M(3); Kit K; K.soft = follow(body); K.firm = follow(body, 4.5f); auto R = [&](Bind k) { return rigid(body, k); }; Skin cloth = follow(body, 3); int pel = body.bone("pelvis"), tl = body.bone("thigh_l"), tr = body.bone("thigh_r"), hd = body.bone("head"), s5 = body.bone("spine_05");
    Skin robe = [=](Vert& x) { cloth(x); if (x.p.z < 97 && std::fabs(x.p.x) < 30) { float u = .84f * ease(97, 72, x.p.z), s = ease(-9, 9, x.p.x); x.b[0] = pel; x.b[1] = tl; x.b[2] = tr; x.b[3] = pel; x.w[0] = 1 - u; x.w[1] = u * s; x.w[2] = u * (1 - s); x.w[3] = 0; } };
    Skin cowlSkin = [=](Vert& x) { cloth(x); float h = ease(151, 162, x.p.z); if (h > .01f) { x.b[0] = hd; x.b[1] = s5; x.b[2] = x.b[3] = hd; x.w[0] = h; x.w[1] = 1 - h; x.w[2] = x.w[3] = 0; } };
    const Skin head = R({{"head", 1}}), back = R({{"spine_05", .6f}, {"spine_04", .4f}}), chest = R({{"spine_04", .6f}, {"spine_03", .4f}}), hips = R({{"pelvis", .75f}, {"spine_01", .25f}});
    if (only.empty()) { place(M, coat, RAG, 11500, 180, nullptr, .75f, {}, 0, robe, {}); place(M, hood, RAG, 6200, 180, nullptr, .75f, {}, 0, cowlSkin, {}); place(M, legs, TROUSER, 3600, 180, nullptr, .75f, {}, 0, cloth, {}); }

    // ---- the mask
    V ml(-13, 0, 152), mh(13, 20, 187);
    if (!stoker) {
        K.one("mask", BONE, 4200, .13f, ml, mh, mask, head); K.one("maskglow", EMBER, 260, .24f, ml, mh, [](V p) { V q = M_(p); return Slab(max(max(std::fabs(q.x) - 6.4f, std::fabs(q.z - 1.3f) - 5.2f), 4.6f - q.y), egg(q), -1.9f, -1.3f, .2f); }, head);
        K.one("rim", BRASS, 1100, .14f, ml, mh, [](V p) { V q = M_(p); float e = egg(q); float d = len(e + .02f, q.y - 4.3f) - .55f; float a = std::atan2(q.z / 13.6f, q.x / 8.9f), k = std::round(a / (2 * PI / 16)) * (2 * PI / 16); return min(d, Sph(q - V(7.55f * std::cos(k), 5.75f, 11.5f * std::sin(k)), .46f)); }, head);
    } else {
        K.one("mask", OXIDE, 3800, .14f, ml, mh, stove, head); K.one("maskglow", EMBER, 260, .24f, ml, mh, [](V p) { V q = M_(p); return Slab(max(max(std::fabs(q.x) - 6.6f, std::fabs(q.z - .4f) - 6.2f), 4.4f - q.y), Ell(q, V(9.6f, 9.6f, 13.0f)), -2.2f, -1.6f, .2f); }, head);
        K.one("rim", STEEL, 900, .16f, ml, mh, [](V p) { V q = M_(p); float e = Ell(q, V(9.6f, 9.6f, 13.0f)), sq = Box2(q.x, q.z + .2f, 8.3f, 11.6f, 3.4f); float d = Slab(max(std::fabs(sq - .5f) - .7f, 2.2f - q.y), e, -.9f, .45f, .25f); V l(q.x - 8.3f, q.y - 7.2f, q.z - .4f); d = min(d, Box(l, V(.7f, 1.1f, 2.0f), .35f)); return min(d, Cap(l, V(0, .9f, 0), V(1.9f, 2.4f, -2.6f), .42f)); }, head);
    }
    { V n = unit(V(0, .74f, -.67f)); Pose s; s.t = V(0, 12.6f, 157.2f); s.m[2] = n; s.m[0] = V(1, 0, 0); s.m[1] = cross(n, s.m[0]); K.one("chin", BRASS, 800, .12f, V(-5, 6, 149), V(5, 19, 163), [=](V p) { V q = s.in(p); float r = len(q.x, q.y); float d = Ext(r - 2.2f, q.z, 1.5f, .3f); d = min(d, Ext(r - 2.7f, q.z - .2f, .42f, .2f)); V k = Around(q, 6); return min(d, Screw(k - V(2.25f, 0, .75f), .34f)); }, head); }
    const vector<V> h0 = Spline({V(0, 13.4f, 156.3f), V(0, 17.6f, 152.2f), V(.3f, 21.4f, 145), V(.5f, 21.6f, 136), V(.3f, 19.6f, 129.5f)}, 8);
    K.one("windpipe", RUBBER, 1300, .16f, V(-4, 8, 126), V(4, 26, 160), [=](V p) { float a; float d = Curve(p, h0, 1.18f, &a); return d - .20f * std::fabs(std::sin(a * 3.1f)); }, [=](Vert& x) { float h = ease(141, 156, x.p.z); x.b[0] = hd; x.b[1] = s5; x.b[2] = x.b[3] = s5; x.w[0] = h; x.w[1] = 1 - h; x.w[2] = x.w[3] = 0; });

    // ---- the bellows over the lungs
    { Pose s = seat(suit, V(0, 44, 120.5f), V(0, -1, 0), V(0, 0, 1), 2.5f); V lo = s.t - V(12), hi = s.t + V(12);
      K.one("bellows", LEATHER, 2600, .16f, lo, hi, [=](V p) { V q = s.in(p); float w = std::fabs(std::sin(q.y * PI / 1.9f)), f = .95f * w; return Ext(Box2(q.x, q.z, 7.4f - f, 3.3f - f * .7f, .8f), q.y, 7.0f, .3f); }, chest);
      K.one("boards", stoker ? OXIDE : BONE, 900, .15f, lo, hi, [=](V p) { V q = s.in(p); float d = Box(V(q.x, std::fabs(q.y) - 7.5f, q.z), V(7.9f, .75f, 3.7f), .35f); return Groove(d, Box2(q.x, q.z, 6.9f, 2.7f, .4f), .1f, .1f); }, chest);
      K.one("boardbrass", BRASS, 1100, .11f, lo, hi, [=](V p) { V q = s.in(p); V k(std::fabs(q.x) - 6.7f, q.z - 3.75f, std::fabs(q.y) - 7.5f); float d = Screw(V(k.x, k.z, k.y), .46f); d = min(d, Ext(Box2(std::fabs(q.x) - 3.6f, std::fabs(q.y) - 7.5f, .7f, 1.15f, .3f), q.z - 3.75f, .3f, .15f)); V r(q.x, q.z - .2f, q.y - 8.8f); return min(d, Ext(len(r.x, r.y) - 1.75f, r.z, .9f, .25f)); }, chest);
      K.one("bellstrap", WEB, 900, .18f, V(-26, -22, 112), V(26, 26, 130), [=](V p) { float z = std::fabs(p.z - 120.5f + .10f * (p.y - 14)); return max(Slab(max(std::fabs(z - 4.6f) - 1.0f, std::fabs(p.x) - 21), T(p), -.1f, .5f, .18f), 5.8f - std::fabs(s.in(p).x)); }, K.soft).slot = LEATHER; }

    // ---- the yoke and the windchest
    K.one("yoke", stoker ? STEEL : OXIDE, 3000, .20f, V(-22, -26, 132), V(22, 26, 160), [](V p) { float a; float d = yokef(p, &a); d = Is(d, std::fabs(p.z - 0) * 0 - 9, .1f); return Groove(d, Rep(a - 3, 8.2f, 0, 6), .14f, .16f); }, back);
    K.one("yokebands", BRASS, 1500, .15f, V(-22, -26, 132), V(22, 26, 160), [](V p) { float a; float d = yokef(p, &a); float k = Rep(a - 7.1f, 8.2f, 0, 5); return max(std::fabs(d - .12f) - .20f, std::fabs(k) - .85f); }, back);
    static const V W(0, -21.0f, 130.5f);
    if (!stoker) {
        K.one("windchest", BONE, 2600, .20f, V(-20, -34, 114), V(20, -14, 148), [](V p) { V q = p - W; float d = Box(q, V(10.6f, 5.4f, 12.2f), 1.3f); d = Groove(d, std::fabs(q.z) - 9.4f, .16f, .16f); float pn = Box2(q.x, q.z, 7.0f, 6.2f, 1.0f); d = Ds(d, max(pn, -q.y - 4.95f + 0.f > 0 ? -1.f : q.y + 5.0f), .3f); float rib = max(std::fabs(Rep(q.x, 2.6f, -2, 2)) - .5f, std::fabs(q.z) - 5.2f); return Us(d, max(rib, std::fabs(q.y + 5.1f) - .55f), .4f); }, back);
        K.one("rail", BRASS, 1500, .15f, V(-24, -31, 140), V(24, -15, 150), [](V p) { V q = p - V(0, -20.4f, 144.3f); float d = Box(q, V(16.6f, 3.0f, 1.5f), .5f); d = Groove(d, q.z - .1f, .14f, .14f); V k(Rep(q.x, 4.1f, -3, 3), q.z, q.y - 3.05f); return min(d, Screw(k, .5f)); }, back);
        for (auto& k : RANK) { V a = pipeAt(k).t, b = pipeAt(k).out(V(0, 0, k.top - 143)); V lo = mn(a, b) - V(4, 4, 1), hi = mx(a, b) + V(4, 4, 3); K.one("pipe", k.slot, int(620 + 220 * k.r), .14f, lo, hi, [&k](V p) { return pipe(p, k); }, back); K.one("breath", EMBER, 60, .16f, lo, hi, [&k](V p) { return pipeGlow(p, k); }, back); }
        K.one("brace", STEEL, 1500, .15f, V(-22, -36, 155), V(24, -18, 170), [](V p) { float d = 1e9f; vector<V> c; for (auto& k : RANK) { Pose f = pipeAt(k); V q = f.in(p); float h = 18.5f + .16f * k.x; d = min(d, max(std::fabs(len(q.x, q.y) - k.r - .14f) - .16f, std::fabs(q.z - h) - .6f)); c.push_back(f.out(V(0, -k.r - .35f, h))); } float s = Curve(p, c, 0); return min(d, max(s - .55f, -1e9f)); }, back);
    } else {  // a riveted boiler with two chimneys
        K.one("boiler", BRASS, 2600, .20f, V(-22, -40, 112), V(22, -12, 150), [](V p) { V q = p - V(0, -25.5f, 131); V r(q.y, q.z, q.x); float d = Ext(len(r.x, r.y) - 8.6f, r.z, 15.5f, 3.2f); float k = Rep(r.z, 9.6f, -1, 1); d = Us(d, max(std::fabs(k) - .9f, len(r.x, r.y) - 9.05f), .3f); return d; }, back);
        K.one("boilrivets", STEEL, 1300, .14f, V(-22, -40, 112), V(22, -12, 150), [](V p) { V q = p - V(0, -25.5f, 131); V r(q.y, q.z, q.x); V k = Around(r, 16); return len(V(k.y, Rep(r.z, 9.6f, -1, 1), k.x - 9.0f)) - .5f; }, back);
        for (int s : {-1, 1}) { V a(s * 9.5f, -26, 138), b(s * 13.5f, -30.5f, s > 0 ? 199.f : 184.f); Pose f; f.t = a; f.m[2] = unit(b - a); f.m[0] = unit(cross(V(0, 1, 0), f.m[2])); f.m[1] = cross(f.m[2], f.m[0]); float L = len(b - a); K.one("chimney", STEEL, 1300, .17f, mn(a, b) - V(6), mx(a, b) + V(6), [=](V p) { V q = f.in(p); float r = len(q.x, q.y); float d = Ext(r - 2.7f, q.z - L * .5f, L * .5f, .2f); d = min(d, max(Slab(std::fabs(Rep(q.z - 6, 12, 0, 4)) - .9f, r - 2.7f, -.1f, .42f, .2f), q.z - L + 2)); d = Us(d, Ext(r - 3.7f, q.z - L + 1.6f, 1.6f, .4f), .8f); return D(d, max(r - 2.3f, L - 8 - q.z)); }, back);
          K.one("chimglow", EMBER, 120, .3f, mn(a, b) - V(6), mx(a, b) + V(6), [=](V p) { V q = f.in(p); return Ext(len(q.x, q.y) - 2.35f, q.z - L + 7.2f, .3f, .1f); }, back); }
        K.two("pauldron", BONE, 1900, .18f, V(10, -20, 122), V(44, 18, 162), [](V p) { V q = p - V(20.8f, -2.4f, 141.5f); V n = unit(V(.72f, 0, .69f)); Pose f; f.m[2] = -n; f.m[1] = V(0, 1, 0); f.m[0] = cross(f.m[1], f.m[2]); f.t = V(20.8f, -2.4f, 141.5f) + n * 16.f; V r = f.in(p); (void)q; float t = sat(r.z / 13.5f), prof = 3.6f + 9.2f * std::pow(t, .62f) + 2.2f * ease(.78f, 1, t), rr = len(r.x, r.y * .92f), d = max(std::fabs((rr - prof) * .74f) - .48f, max(r.z - 13.5f, .6f - r.z)); d = min(d, Ext(rr - 4.0f, r.z - .6f, .6f, .3f)); d = Groove(d, r.z - 10.2f, .14f, .16f); return d; }, {{"upperarm_l", .62f}, {"clavicle_l", .38f}});
        K.two("pauldrim", BRASS, 700, .15f, V(10, -20, 122), V(44, 18, 162), [](V p) { V n = unit(V(.72f, 0, .69f)); Pose f; f.m[2] = -n; f.m[1] = V(0, 1, 0); f.m[0] = cross(f.m[1], f.m[2]); f.t = V(20.8f, -2.4f, 141.5f) + n * 16.f; V r = f.in(p); float rr = len(r.x, r.y * .92f); float d = len(rr - 14.9f, r.z - 13.5f) - .62f; return min(d, Ext(rr - 1.5f, r.z + .2f, .9f, .4f)); }, {{"upperarm_l", .62f}, {"clavicle_l", .38f}});
    }

    // ---- belt, bell and wraps
    auto beltf = [](V p) { return max(std::fabs(p.z - 101.6f - .05f * p.y) - 2.4f, std::fabs(p.x) - 26); };
    K.one("belt", LEATHER, 1300, .22f, V(-26, -22, 96), V(26, 24, 108), [=](V p) { float d = Slab(beltf(p), T(p), -.2f, .7f, .25f); return Groove(d, std::fabs(p.z - 101.6f - .05f * p.y) - 1.9f, .1f, .1f); }, K.soft);
    { Pose q = seat(suit, V(3, 44, 101.8f), V(0, -1, 0), V(0, 0, 1), .8f); K.one("clasp", STEEL, 700, .11f, q.t - V(6), q.t + V(6), [=](V p) { return Buckle(q.in(p), 3.4f, 3.0f); }, hips); }
    { V at = seat(suit, V(40, 9, 92), V(-1, -.15f, 0), V(0, 0, 1), 3.6f).t; Skin s = R({{"pelvis", .6f}, {"thigh_l", .4f}}); V lo = at - V(7, 7, 9), hi = at + V(7, 7, 12); K.one("handbell", BRASS, 1300, .13f, lo, hi, [=](V p) { V q = p - at + V(0, 0, 5); float d = bellShape(q, 3.7f, 7.6f); d = Us(d, Tor(V(q.x, q.z - 8.6f, q.y), 1.15f, .32f), .3f); return min(d, len(len(q.x, q.y) - 3.62f, q.z - .3f) - .28f); }, s); K.one("clapper", STEEL, 200, .15f, lo, hi, [=](V p) { V q = p - at + V(0, 0, 5); return min(Sph(q - V(.3f, 0, .2f), .95f), Cap(q, V(.3f, 0, .2f), V(0, 0, 6), .25f)); }, s); K.one("bellhang", LEATHER, 240, .14f, lo, hi + V(0, 0, 3), [=](V p) { V q = p - at + V(0, 0, 5); return Box(q - V(-.7f, 0, 11.6f), V(.22f, .8f, 3.6f), .15f); }, s); }
    K.twos("wraps", RAG, 1500, .19f, V(28, -8, 98), V(58, 24, 124), [](V p) { V f = fore(p); float a = std::atan2(f.y, f.x) / (2 * PI), h = f.z + 2.6f * a + .35f * Noise(p * .6f), k = h / 2.6f - std::floor(h / 2.6f); return Slab(std::fabs(f.z - 16.5f) - 7.2f, skinF(p) - .12f * Noise(p * .8f), -.2f, .55f + .42f * k, .18f); });
    K.twos("puttee", RAG, 1900, .22f, V(2, -16, 9), V(28, 14, 46), [](V p) { float d = min(boot(p), skinF(p) - 1.7f), a = std::atan2(p.x - 13.6f, p.y + 1) / (2 * PI), h = p.z + 4.2f * a + .4f * Noise(p * .5f), k = h / 4.2f - std::floor(h / 4.2f); return Slab(max(p.z - 42.5f, 14.5f - p.z), d - .12f * Noise(p * .7f), -.3f, .45f + .55f * k, .2f); });
    K.twos("boot", LEATHER, 1200, .24f, V(2, -14, 1), V(28, 26, 38), boot); K.twos("sole", RUBBER, 600, .2f, V(4, -12, -1), V(28, 26, 5), sole); K.twos("gloves", GLOVE, 2200, .15f, V(40, 8, 86), V(62, 34, 110), glove);
    K.two("manacle", STEEL, 900, .14f, V(36, 2, 98), V(58, 24, 118), [](V p) { V f = fore(p); float r = len(f.x, f.y); float d = max(std::fabs(r - 4.9f) - .42f, std::fabs(f.z - 21.6f) - 1.5f); d = Us(d, Box(f - V(5.3f, 0, 21.6f), V(.9f, 1.3f, 1.9f), .3f), .3f); return min(d, Tor(V(f.y, f.z - 21.6f, f.x - 6.6f), 1.0f, .28f)); }, {{"lowerarm_twist_01_l", .5f}, {"hand_l", .5f}});
    { V kn = (body.at("index_01_l") + body.at("pinky_01_l")) * .5f, al = unit(body.at("middle_01_l") - wrist), ac = unit(body.at("pinky_01_l") - body.at("index_01_l")), n = unit(cross(ac, al)); if (dot(n, dorsal) < 0) n = -n; Pose q; q.m[2] = n; q.m[1] = al; q.m[0] = unit(cross(al, n)); q.t = kn + n * 1.75f - al * 2.4f; K.two("handplate", stoker ? OXIDE : BONE, 420, .12f, q.t - V(7), q.t + V(7), [=](V p) { V r = q.in(p); float c = r.z + .06f * r.x * r.x; return Ext(Box2(r.x, r.y, 3.0f, 2.6f, .9f), c, .38f, .2f); }, {{"hand_l", 1}}); }

    make(M, K.P, only); for (auto& m : M) printf("level: %zu verts %zu tris\n", m.v.size(), m.t.size()); for (auto& m : M) light(m, 40, 16, 1.3f); if (only.empty()) for (int l = 0; l < 3; l++) M[l].save(O + NAME + "_" + char('0' + l) + ".mdl", &body);
    vector<Shot> sh = {{0, 4, V(0, -4, 104), 222}, {180, 4, V(0, 0, 104), 222}, {90, 4, V(0, -4, 104), 222}, {35, 8, V(0, 0, 104), 222}, {12, 4, V(0, 0, 168), 52}, {40, 8, V(0, 0, 140), 90}, {205, 14, V(0, -10, 160), 110}, {-35, 2, V(0, 0, 50), 100}};
    picture(M[0], inks(), sh, 560, 760, 4, O + NAME + ".ppm"); printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
