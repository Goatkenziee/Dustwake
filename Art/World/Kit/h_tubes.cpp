// h_tubes.cpp: the brass pneumatic post: runs, bend, twin run, glass section, wall station, carrier.
//   kit.sh h_tubes [only=station+carrier] [spp=8] [nolook] [tell]
#include "h_common.inl"

static const float R = 5.5f, DROP = 60;  // outside radius of every tube; from the tube's axis up to the ceiling
static const Pose RUN = axes(V(), Y, Z, X);  // local z follows the run
static float sq(float a) { return a * a; }

// Everything below stands along local z.
static void pipe(Kit& k, float a, float b, int seed, int knocks) {  // thin brass, knocked by ladders
    const int L = k.level; struct Knock { float z, g, s, d; }; vector<Knock> kn; if (!L) for (int i = 0; i < knocks; i++) kn.push_back({mix(a + 16, b - 16, (i + .2f + .6f * dice(seed, i)) / knocks), 6.283f * dice(seed, i, 1), 2.6f + 3 * dice(seed, i, 2), .35f + .6f * dice(seed, i, 3)});
    vector<float> z = {a, b}; for (float q = a + 50; q < b - 20; q += L ? 1e3f : 50) z.push_back(q); for (auto& q : kn) for (float t : {-1.9f, -1.1f, -.45f, 0.f, .45f, 1.1f, 1.9f}) z.push_back(q.z + t * q.s); std::sort(z.begin(), z.end());
    Ring o; for (float q : z) if (o.empty() || q - o.back().y > .3f) o.push_back({R, q}); size_t n = k.v.size(); k.use(BRASS, 0, .4f).lathe(o, 24); if (kn.empty()) return;
    const Pose here = k.here; k.warp([=](V w) { V p = here.in(w); float g = std::atan2(p.y, p.x), in = 0; for (auto& q : kn) { float da = std::fabs(g - q.g); while (da > PI) da = std::fabs(da - 2 * PI); in += q.d * std::exp(-(sq(p.z - q.z) + sq(R * da)) / (1.1f * q.s * q.s)); } float r = std::hypot(p.x, p.y); if (r < 1e-3f) return w; p.x *= (r - in) / r; p.y *= (r - in) / r; return here.out(p); }, n);
}
static void sleeve(Kit& k, float a, float b, bool open_a = false, bool open_b = false) { Ring o; if (!open_a) o.push_back({R, a}); o.push_back({R + .55f, a + (open_a ? 0 : .25f)}); o.push_back({R + .55f, b - (open_b ? 0 : .25f)}); if (!open_b) o.push_back({R, b}); k.use(BRASS, 0, .6f).lathe(o, 24, .1f); }  // half of a soldered sleeve; the open end meets its neighbour
static void joint(Kit& k, float z, int seed, bool near = false) {  // two flanges, a gasket, six bolts
    auto h = k.into(at(0, 0, z)); k.use(BRASS, 0, .55f); for (int s : {-1, 1}) { auto g = k.into(axes(V(), X, Y * float(s), Z * float(s))); k.lathe({{R + 3.1f, .16f}, {R + 3.1f, 1.25f}, {R + 1.1f, 1.45f}, {R + .8f, 3.6f}, {R, 3.9f}}, 24, .14f); }
    k.use(RUBBER, 0, .5f).lathe({{R + 2.9f, -.2f}, {R + 2.9f, .2f}}, 24); if (k.level == 2) return; for (int i = 0; i < 6; i++) { float a = i * PI / 3 + .3f; V p(std::cos(a) * (R + 2.15f), std::sin(a) * (R + 2.15f), 0); k.use(STEEL, 0, .75f); if (dice(seed, i, 8) < .08f) { hole(k, p + Z * 1.36f, .4f); continue; } for (int s : {-1, 1}) if (near) k.bolt(p + Z * (1.34f * s), Z * float(s), 1.3f, .7f); else hexhead(k, p + Z * (1.34f * s), Z * float(s), 1.4f, .85f); }
}
static void band(Kit& k, float z, float w, int tint) { k.use(PAINT, tint, .5f).lathe({{R + .03f, z}, {R + .03f, z + w}}, 24); }
static void arrow(Kit& k, float z, float deg) {  // painted on, flies towards +z
    if (k.level == 2) return; k.use(PAINT, RED, .45f); const float s[8] = {0, 2.4f, 4.6f, 4.62f, 6, 7.4f, 8.6f, 9.4f}, w[8] = {.62f, .62f, .62f, 2.1f, 1.45f, .8f, .3f, .02f}; int b = 0; for (int i = 0; i < 8; i++) for (int j = 0; j <= 4; j++) { float a = deg * PI / 180 + w[i] * (j / 2.f - 1) / R; V n(std::cos(a), std::sin(a), 0); int q = k.put(n * (R + .07f) + Z * (z + s[i]), n, 0, s[i], R * a); if (!i && !j) b = q; }
    for (int i = 0; i < 7; i++) for (int j = 0; j < 4; j++) { int q = b + i * 5 + j; if (mirrored(k)) k.quad(q, q + 5, q + 6, q + 1); else k.quad(q, q + 1, q + 6, q + 5); }
}
static void rose(Kit& k, float x, float y, float z0, float r = .6f) {  // threaded rod up to a plate on the ceiling
    k.use(STEEL, 0, .65f).rod(V(x, y, z0), V(x, y, DROP - .6f), r, 8, 0, 0); auto h = k.into(at(x, y, DROP)); k.use(IRON, 0, .6f).lathe({{r, -4.2f}, {1.5f, -4}, {1.7f, -2.4f}, {4.6f, -1.1f}, {4.8f, 0}}, 18, .14f); for (int i = 0; i < 3; i++) { float a = i * 2.094f + x; slotted(k, V(3.4f * std::cos(a), 3.4f * std::sin(a), -1.62f), unit(V(std::cos(a) * .4f, std::sin(a) * .4f, -.9f)), .45f, .12f); }
}

static void hanger(Kit& k, float x) {  // split ring, the tube lies in rubber
    auto h = k.into(at(x, 0, 0)); { auto g = k.into(RUN); k.use(RUBBER, 0, .5f).lathe({{R, -2.1f}, {R + .35f, -2}, {R + .35f, 2}, {R, 2.1f}}, 24); k.use(IRON, 0, .55f).lathe({{R + .3f, -1.6f}, {R + .85f, -1.6f}, {R + .85f, 1.6f}, {R + .3f, 1.6f}}, 24, .12f); }
    for (int s : {-1, 1}) { k.box(V(-1.5f, s * (R + 1.9f) - 1.5f, .12f), V(1.5f, s * (R + 1.9f) + 1.5f, .85f), .1f); k.box(V(-1.5f, s * (R + 1.9f) - 1.5f, -.85f), V(1.5f, s * (R + 1.9f) + 1.5f, -.12f), .1f); k.use(STEEL, 0, .7f); hexhead(k, V(0, s * (R + 2.1f), .85f), Z, 1.5f, .9f); hexhead(k, V(0, s * (R + 2.1f), -.85f), -Z, 1.5f, .9f); k.use(IRON, 0, .55f); }
    { auto g = k.into(at(0, 0, R)); k.lathe({{1.9f, .4f}, {1.7f, 1.6f}, {1.25f, 2.2f}, {1.25f, 4}, {0, 4}}, 14, .12f); } k.use(STEEL, 0, .7f); hexhead(k, V(0, 0, R + 4), Z, 1.8f, 1); rose(k, 0, 0, R + 3.5f);
}
static void run(Kit& k) {
    { auto h = k.into(RUN); pipe(k, 0, 400, 5, 4); sleeve(k, 0, 4.6f, true); sleeve(k, 395.4f, 400, false, true); joint(k, 100, 1); joint(k, 300, 2); band(k, 206, 15, CREAM); for (float a : {-55.f, 235.f}) arrow(k, 208.6f, a); } for (float x : {130.f, 330.f}) hanger(k, x);
}
static void bend_(Kit& k) {
    const float Q = 60; auto P = [&](float a) { return V(Q * std::sin(a), Q - Q * std::cos(a), 0); }; auto D = [&](float a) { return V(std::cos(a), std::sin(a), 0); }; const int N = k.level == 2 ? 4 : k.level ? 8 : 16; vector<V> p; for (int i = 0; i <= N; i++) p.push_back(P(PI / 2 * i / N)); k.use(BRASS, 0, .4f).tube(p, R, 24, false, false);
    auto ring = [&](float a, float hw, float out) { auto h = k.into(aim(P(a), D(a), Z)); k.lathe({{R, -hw}, {R + out, -hw + .2f}, {R + out, hw - .2f}, {R, hw}}, 24, .08f); }; { auto h = k.into(RUN); sleeve(k, 0, 4.6f, true); joint(k, 9, 3); } { auto h = k.into(aim(P(PI / 2), D(PI / 2), Z)); sleeve(k, -4.6f, 0, false, true); } k.use(BRASS, 0, .55f); for (float a : {.52f, 1.05f}) ring(a, .9f, .35f);
}
static void twin(Kit& k) {
    const float G = 8.3f; for (int s : {-1, 1}) { auto h = k.into(at(0, s * G, 0) * RUN); pipe(k, 0, 400, 20 + s, 3); sleeve(k, 0, 4.6f, true); sleeve(k, 395.4f, 400, false, true); joint(k, s < 0 ? 88.f : 104.f, 4 + s); joint(k, s < 0 ? 288.f : 304.f, 7 + s); band(k, s < 0 ? 200.f : 217.f, 15, s < 0 ? CREAM : OCHRE); arrow(k, s < 0 ? 202.6f : 219.6f, s < 0 ? -110.f : 290.f); }
    for (float x : {130.f, 330.f}) {  // a channel under both, a strap over each
        auto h = k.into(at(x, 0, 0)); const float z = -R - .4f; k.use(IRON, 0, .6f); { auto g = k.into(axes(V(0, -19, z), X, Z, Y)); k.prism({{-2, 0}, {-2, -3.2f}, {2, -3.2f}, {2, 0}, {1.5f, 0}, {1.5f, -2.7f}, {-1.5f, -2.7f}, {-1.5f, 0}}, 0, 38, .06f); } k.use(RUBBER, 0, .6f).box(V(-2, -15, z), V(2, 15, z + .45f), .08f);
        for (int s : {-1, 1}) { k.use(STEEL, 0, .65f); vector<V> u; const int N = k.level ? 6 : 12; u.push_back(V(0, s * G - R - .4f, z - 4)); for (int i = 0; i <= N; i++) { float a = PI - PI * i / N; u.push_back(V(0, s * G + (R + .4f) * std::cos(a), (R + .4f) * std::sin(a))); } u.push_back(V(0, s * G + R + .4f, z - 4)); k.tube(u, .4f, 7); for (int q : {-1, 1}) hexhead(k, V(0, s * G + q * (R + .4f), z - 3.2f), -Z, 1.2f, .7f); hexhead(k, V(0, s * 17.6f, z - 3.2f), -Z, 1.7f, 1); hexhead(k, V(0, s * 17.6f, z), Z, 1.7f, 1); rose(k, 0, s * 17.6f, z - 4.4f); }
    }
}
static void glass(Kit& k) {
    auto h = k.into(RUN); k.use(BRASS, 0, .4f).lathe({{R, 0}, {R, 9}}, 24); k.lathe({{R, 111}, {R, 120}}, 24); sleeve(k, 0, 4.6f, true); sleeve(k, 115.4f, 120, false, true);
    for (int s : {-1, 1}) { auto g = k.into(axes(V(0, 0, 60 - s * 50.f), X, Y * float(s), Z * float(s))); k.use(BRASS, 0, .55f).lathe({{R, -4.4f}, {R + .9f, -4}, {R + 1, -1.6f}, {R + 3.1f, -1.3f}, {R + 3.1f, 0}, {R + 1, .2f}, {R + .9f, 2.4f}, {R + .1f, 2.7f}, {R - .6f, 2.7f}}, 24, .14f); }
    k.use(GLASS, 0, .4f).lathe({{R - .05f, 10}, {R - .05f, 110}}, 24); k.lathe({{R - .5f, 110}, {R - .5f, 10}}, 24); k.use(BRASS, 0, .5f).lathe({{R + .02f, 58.4f}, {R + .8f, 58.6f}, {R + .8f, 61.4f}, {R + .02f, 61.6f}}, 24, .12f);
    for (int i = 0; i < 4; i++) { float a = PI / 4 + i * PI / 2; V c(std::cos(a), std::sin(a), 0); k.use(BRASS, 0, .5f).rod(c * (R + 2.1f) + Z * 8.4f, c * (R + 2.1f) + Z * 111.6f, .36f, 7); if (k.level < 2) { k.rod(c * (R + .5f) + Z * 60, c * (R + 2.7f) + Z * 60, .75f, 9, .1f); for (int s : {-1, 1}) { V p = c * (R + 2.1f) + Z * (60 + s * 51.3f); k.bolt(p, Z * float(s), 1.3f, .8f); } } }
}

// ------------------------------------------------------------------------------------------------ the carrier
// 25 long, lies along x, origin in its middle.
static void carrier(Kit& k) {
    auto h = k.into(RUN); const int L = k.level; k.use(GLASS, 0, .3f).lathe({{3.75f, -6.6f}, {3.75f, 6.6f}}, 20); k.use(PAPER, 0, .45f); { Ring s; const int N = L ? 9 : 20; for (int i = 0; i <= N; i++) { float a = 6.283f * 1.35f * i / N, r = 2.15f + .22f * i / N; s.push_back({r * std::cos(a), r * std::sin(a)}); } k.sheet(s, -5.9f, 5.6f, 60); }
    for (int s : {-1, 1}) {
        auto g = k.into(axes(V(), X, Y * float(s), Z * float(s))); k.use(BRASS, 0, .5f).lathe({{3.7f, 5.4f}, {4.05f, 5.6f}, {4.1f, 7.4f}, {4.1f, 9.8f}, {3.7f, 10.3f}}, 22, .12f); k.use(LINEN, 0, .7f).lathe({{4.05f, 7.5f}, {4.9f, 7.7f}, {5.0f, 8.6f}, {4.9f, 9.5f}, {4.05f, 9.7f}}, 22); k.use(BRASS, 0, .45f).lathe({{4.1f, 9.7f}, {4.45f, 9.8f}, {4.4f, 10.5f}, {3.6f, 10.9f}, {3.1f, 11}}, 22, .1f); k.use(RUBBER, 0, .5f).lathe({{3.3f, 10.9f}, {3.3f, 11.8f}, {2.7f, 12.5f}, {0, 12.6f}}, 20, .2f);
        if (L < 2) { k.use(BRASS, 0, .5f); if (s > 0) { k.rod(V(3.9f, -1.3f, 6.5f), V(3.9f, 1.3f, 6.5f), .42f, 8, .08f); k.box(V(-4.5f, -.6f, 5.7f), V(-3.9f, .6f, 9.7f), .12f); k.rod(V(-4.4f, 0, 6), V(-5.0f, 0, 6), .35f, 7, .06f); } for (int i = 0; i < 6; i++) { float a = i * PI / 3; rivet(k, V(4.08f * std::cos(a), 4.08f * std::sin(a), 6.4f), V(std::cos(a), std::sin(a), 0), .28f, .15f, 6); } }
    }
    k.use(PAINT, OCHRE, .4f).lathe({{3.79f, -1.1f}, {3.79f, 1.1f}}, 20);
}

// ------------------------------------------------------------------------------------------------ the wall station
// x out of the wall, origin on the floor at the wall. Tubes leave at the top, z 232, 14 off the wall, at y +15 (arrivals) and -15 (sending).
static const float FROM_WALL = 14, SIDE = 15, HEAD = 232;
static void saddle(Kit& k, float y, float z) {  // a cast foot on the board and a strap round the tube
    k.use(BRASS, 0, .6f); auto h = k.into(at(0, y, z)); k.box(V(2.4f, -4.4f, -2.2f), V(3.4f, 4.4f, 2.2f), .15f); k.box(V(3.2f, -1.1f, -1.5f), V(FROM_WALL - R, 1.1f, 1.5f), .15f); { auto g = k.into(at(FROM_WALL, 0, 0)); k.lathe({{R, -1.3f}, {R + .5f, -1.3f}, {R + .5f, 1.3f}, {R, 1.3f}}, 24, .1f); } for (int s : {-1, 1}) slotted(k, V(3.4f, s * 3.1f, 0), X, .55f, .2f);
}
static void station(Kit& k) {
    const int L = k.level; const Pose front = axes(V(), -Y, Z, X);  // local x to the viewer's right, y up, z out of the wall
    k.use(OAK, 0, .4f); { auto h = k.into(front); mould(k, rect(68, 124, {0, 158}), {{0, 0}, {0, 1.5f}, {-.5f, 2.0f}, {-1.4f, 2.1f}, {-1.9f, 2.9f}, {-2.7f, 3.1f}, {-3.4f, 2.7f}, {-3.7f, 1.9f}}, .06f); for (int i = 0; i < 4; i++) k.box(V(-30.6f + i * 15.3f, 99.4f, .3f), V(-15.34f + i * 15.3f, 216.6f, vary(2.0f, .05f, i, 3)), .1f); for (int s : {-1, 1}) for (float z : {104.f, 212.f}) { k.use(BRASS, 0, .6f); slotted(k, V(s * 27.6f, z, 2.0f), Z, .8f, .25f); } }
    // arrivals: down from the ceiling, out through a bend, a flap that lets go into the basket
    { const float y = SIDE; const V end(FROM_WALL + 15.5f, y, 139); const V d = unit(V(1, 0, -1)); vector<V> p = bend({V(FROM_WALL, y, HEAD), V(FROM_WALL, y, end.z + 15.5f), end}, 17, k.steps(9)); k.use(BRASS, 0, .4f).tube(p, R, 24, false, false); for (float z : {207.f, 172.f}) saddle(k, y, z); { auto h = k.into(at(FROM_WALL, y, 190)); joint(k, 0, 31, true); }
      auto h = k.into(aim(end, d, Y)); k.use(BRASS, 0, .5f).lathe({{R, -3.4f}, {R + .6f, -3.2f}, {R + .8f, -1.2f}, {R + 1.5f, -.9f}, {R + 1.5f, 0}, {R - .4f, 0}, {R - .5f, -6}}, 24, .12f); k.use(RUBBER, 0, .9f).lathe({{R - .5f, -5}, {0, -5}}, 20);
      const V top = k.here.in(end + unit(V(1, 0, 1)) * (R + 2.0f)); auto g = k.into(about(top, X, top.y > 0 ? -38.f : 38.f)); k.use(BRASS, 0, .55f).lathe({{0, .15f}, {R + 1.3f, .15f}, {R + 1.3f, .55f}, {R + .6f, .8f}, {2.2f, .9f}, {1.9f, 1.6f}, {0, 1.7f}}, 24, .08f); k.use(LEATHER, 0, .6f).lathe({{R - .1f, -.15f}, {R - .1f, .16f}}, 20); k.lathe({{0, -.15f}, {R - .1f, -.15f}}, 20); k.use(BRASS, 0, .6f).rod(top - X * 2.2f, top + X * 2.2f, .5f, 9, .08f); k.box(V(min(0.f, top.x) - 1.4f, min(top.y * .55f, top.y), .5f), V(1.4f, max(top.y * .55f, top.y), .95f), .08f); }
    // the basket
    { const float y0 = SIDE - 14, y1 = SIDE + 14, x0 = 3.4f, x1 = 34, z0 = 98, z1 = 113; auto ringed = [&](float z, float in, float r) { k.tube(bend({V((x0 + x1) / 2, y0 + in, z), V(x1 - in, y0 + in, z), V(x1 - in, y1 - in, z), V(x0, y1 - in, z), V(x0, y0 + in, z), V((x0 + x1) / 2, y0 + in, z)}, 3, k.steps(3)), r, 6); }; k.use(BRASS, 0, .65f); ringed(z1, 0, .5f); ringed(z0, 2.2f, .4f);
      if (L < 2) { ringed(z0 + 5, 1.5f, .18f); ringed(z0 + 10, .8f, .18f); auto wire = [&](V a, V b, int i) { V m = (a + b) * .5f + V(vary(0, .25f, i, 1), vary(0, .25f, i, 2), 0); k.tube({a, m, b}, .17f, 4, false, false); }; const int N = L ? 4 : 9; for (int i = 0; i <= N; i++) { float t = float(i) / N; for (int s : {0, 1}) { float ya = s ? y1 : y0, in = s ? -2.2f : 2.2f; wire(V(mix(x0 + .4f, x1 - 1, t), ya, z1), V(mix(x0 + .4f, x1 - 3, t), ya + in, z0), i * 3 + s); } if (i && i < N) wire(V(x1, mix(y0, y1, t), z1), V(x1 - 2.2f, mix(y0 + 2.2f, y1 - 2.2f, t), z0), i * 3 + 90); } }
      else { auto h = k.into(at(0, 0, z0)); for (int s : {0, 1}) k.box(V(x0, s ? y1 - 1.6f : y0 + .6f, 0), V(x1 - 1.4f, s ? y1 - .6f : y0 + 1.6f, 15), 0); k.box(V(x1 - 1.6f, y0 + 1, 0), V(x1 - .6f, y1 - 1, 15), 0); }
      k.use(LEATHER, 0, .7f); { size_t n = k.v.size(); k.box(V(x0 + .4f, y0 + 2.8f, z0 + .3f), V(x1 - 2.8f, y1 - 2.8f, z0 + 1.9f), .5f); k.warp([=](V p) { return p + Z * (p.z > z0 + 1 ? .5f * Noise(p * .2f) : 0); }, n); } k.use(BRASS, 0, .6f); for (int s : {-1, 1}) { V a(2.6f, SIDE + s * 10.5f, z0 - 7), b(x1 - 5, SIDE + s * 10.5f, z0 - .3f); k.tube(bend({a + V(0, 0, 7), a, b}, 4, k.steps(4)), .55f, 7); } }
    // sending: a cast valve body with a slanting mouth and a lid on a spring
    { const float y = -SIDE, z = 156; { auto h = k.into(at(FROM_WALL, y, 0)); pipe(k, 171, HEAD, 9, 1); joint(k, 190, 32, true); } saddle(k, y, 207);
      { auto h = k.into(at(FROM_WALL, y, z)); k.use(BRASS, 0, .5f).lathe({{0, -21}, {2.4f, -21}, {2.7f, -19}, {5.2f, -17.4f}, {7.1f, -15}, {7.4f, -13}, {8.8f, -12.6f}, {8.8f, -11.4f}, {7.4f, -11}, {7.4f, 11}, {8.8f, 11.4f}, {8.8f, 12.6f}, {7.2f, 13}, {6.4f, 15}, {R + .5f, 15.6f}, {R, 16.6f}}, 26, .16f); for (int i = 0; i < 6 && L < 2; i++) { float a = i * PI / 3 + .52f; for (int s : {-1, 1}) { k.use(STEEL, 0, .7f); k.bolt(V(8.05f * std::cos(a), 8.05f * std::sin(a), s * 12.f + (s > 0 ? .6f : -.6f)), Z * float(s), 1.1f, .6f); } } }
      const V d = unit(V(1, 0, .62f)), m = V(FROM_WALL, y, z - 1), e = m + d * 17; { auto h = k.into(aim(m, d, Y)); k.use(BRASS, 0, .5f).lathe({{6.3f, 0}, {6.3f, 13.6f}, {7.6f, 14.4f}, {7.9f, 15.4f}, {7.9f, 17}, {6.4f, 17}, {5.4f, 16}, {5.2f, 9}}, 26, .14f); k.use(RUBBER, 0, .9f).lathe({{5.3f, 10}, {0, 10}}, 20); }
      { auto h = k.into(aim(e, d, Y)); const V up = k.here.in(e + unit(V(-.62f, 0, 1))); const float s = up.y > 0 ? 1.f : -1.f; const V hinge(0, s * 9.2f, .3f); { auto g = k.into(about(hinge, X, s * 12.f)); k.use(BRASS, 0, .5f).lathe({{0, .1f}, {8.0f, .1f}, {8.3f, .5f}, {8.0f, 1.3f}, {6.6f, 1.7f}, {3, 1.9f}, {2.4f, 2.6f}, {0, 2.7f}}, 26, .1f); k.box(V(-1.7f, min(s * 6.f, s * 10.f), .4f), V(1.7f, max(s * 6.f, s * 10.f), 1.5f), .15f); k.rod(V(0, -s * 7, 1.2f), V(0, -s * 11.4f, 2.6f), .55f, 8); { auto q = k.into(at(0, -s * 11.8f, 2.8f)); k.use(PAINT, BLACK, .3f).lathe({{0, -1.3f}, {.95f, -.9f}, {1.35f, 0}, {.95f, .9f}, {0, 1.3f}}, 12); } } k.use(BRASS, 0, .55f).rod(hinge - X * 3, hinge + X * 3, .6f, 10, .1f); for (int q : {-1, 1}) k.box(V(q * 2.5f - .4f, min(s * 7.4f, s * 9.8f), -1.6f), V(q * 2.5f + .4f, max(s * 7.4f, s * 9.8f), .8f), .1f); if (!L) { vector<V> c; for (int i = 0; i <= 40; i++) { float a = i * PI / 4; c.push_back(hinge + V(-1.6f + 3.2f * i / 40, .85f * std::cos(a), .85f * std::sin(a))); } k.use(STEEL, 0, .5f).tube(c, .13f, 4); } }
      k.use(COPPER, 0, .6f).tube(bend({V(FROM_WALL, y, z - 20), V(FROM_WALL, y, 127), V(0, y, 127)}, 4.5f, k.steps(6)), 2.0f, 12); { auto h = k.into(aim(V(2.2f, y, 127), X, Z)); k.use(BRASS, 0, .6f).lathe({{4, 0}, {3.8f, .5f}, {2.4f, 1}, {2.1f, 1.6f}}, 18, .1f); }
      { auto h = k.into(axes(V(FROM_WALL - 2, y - 7.2f, z), Z, X, -Y)); k.use(BRASS, 0, .5f).lathe({{1.6f, 0}, {1.6f, 2.2f}, {1.1f, 2.6f}, {1.1f, 3.2f}, {0, 3.3f}}, 12, .1f); auto g = k.into(spin(V(0, 0, 2.6f), Z, 24)); lever_handle(k, 0, 8); } }
    // between the two: number, line selector, gauge, speaking horn, and the card with the lines on the right
    { auto h = k.into(front * at(0, 206, 2.0f)); k.use(ENAMEL, WHITE, .5f).prism(rounded(12, 14, 1.6f, L ? 2 : 5), 0, .55f, .22f); k.use(ENAMEL, NAVY, .3f); { auto g = k.into(at(0, -4.4f, .55f)); writing(k, "7", 8.8f, .2f, .05f); } k.use(BRASS, 0, .6f); for (int s : {-1, 1}) slotted(k, V(0, s * 6.1f, .55f), Z, .45f, .16f); }
    { auto h = k.into(front * at(0, 185, 2.0f)); k.use(BRASS, 0, .5f).lathe({{8.4f, 0}, {8.4f, 1.6f}, {7.9f, 2.1f}, {7.0f, 2.1f}, {6.7f, 1.6f}}, 32, .12f); k.use(ENAMEL, BONE, .45f).lathe({{6.8f, 1.6f}, {0, 1.6f}}, 28); k.use(PAINT, BLACK, .3f); if (L < 2) for (int i = 0; i < 8; i++) { float a = (i * 45 - 90) * PI / 180; auto g = k.into(at(5.3f * std::cos(a), -5.3f * std::sin(a) - .75f, 1.6f)); writing(k, string(1, char('1' + i)), 1.5f, .17f, .03f); }
      { auto g = k.into(at(0, 0, 1.6f) * spin(V(), Z, 72)); k.use(BRASS, 0, .4f).lathe({{0, 0}, {2, 0}, {2, .9f}, {1.4f, 1.5f}, {0, 1.6f}}, 18, .1f); k.prism({{-.85f, -2.6f}, {.85f, -2.6f}, {.55f, 2.6f}, {0, 4}, {-.55f, 2.6f}}, .4f, 1.1f, .1f); auto q = k.into(at(0, -2.4f, 1.1f)); k.use(PAINT, BLACK, .3f).lathe({{.4f, 0}, {.45f, .8f}, {.9f, 1.3f}, {.8f, 2.2f}, {0, 2.5f}}, 12, .08f); } }
    { auto h = k.into(front * at(0, 166.5f, 4.4f)); dial(k, 5.0f, -62, "VACUUM"); }
    { const V a(2.2f, 0, 146), d = unit(V(1, 0, .42f)); k.use(BRASS, 0, .5f); { auto h = k.into(aim(V(1.9f, 0, 146), X, Z)); k.lathe({{3.8f, 0}, {3.6f, .6f}, {2.2f, 1}, {1.6f, 1.6f}}, 18, .1f); } k.tube(bend({a, a + X * 5, a + X * 5 + d * 5}, 3, k.steps(4)), 1.45f, 12, false, false); auto h = k.into(aim(a + X * 5 + d * 4.6f, d, Y)); k.lathe({{1.75f, 0}, {1.75f, 1}, {1.5f, 1.4f}, {1.7f, 3.4f}, {2.5f, 6}, {3.8f, 8}, {5.7f, 9.5f}, {6.0f, 9.8f}, {5.8f, 10.1f}, {5.4f, 9.9f}, {3.5f, 8.3f}, {2.2f, 6.2f}, {1.35f, 3.4f}}, 24, .05f); k.use(RUBBER, 0, 1).lathe({{1.6f, 4}, {0, 4}}, 12); }
    if (L < 2) { vector<V> c = Spline({V(5, -2.4f, 145), V(6.4f, -4, 139), V(6.2f, -4.6f, 133), V(5.4f, -3.6f, 129.6f)}, k.steps(5)); k.use(BRASS, 0, .6f).tube(c, .16f, 4); auto h = k.into(at(5.4f, -3.6f, 125.8f)); k.use(OAK, 0, .4f).lathe({{0, 0}, {1.0f, .2f}, {1.5f, 1}, {1.3f, 2}, {.7f, 2.5f}, {.8f, 3.5f}, {0, 3.9f}}, 12); }  // the whistle that plugs it
    { auto h = k.into(front * at(SIDE, 110.5f, 2.0f)); k.use(BRASS, 0, .55f); mould(k, rect(21, 17), {{0, 0}, {0, .5f}, {-.3f, .7f}, {-1.1f, .7f}, {-1.3f, .3f}}, .04f); k.use(PAPER, 0, .5f).face(V(-9.4f, -7.4f, .28f), V(9.4f, -7.4f, .28f), V(9.4f, 7.4f, .28f), V(-9.4f, 7.4f, .28f)); if (L == 0) { k.use(PAINT, BLACK, .3f); const char* t[5] = {"1 ADMISSIONS", "2 DISPENSARY", "3 THEATRE", "4 WARDS", "5 STACKS"}; for (int i = 0; i < 5; i++) { string w = t[i]; auto g = k.into(at(-7.6f + writing_width(w, 1.3f) / 2, 4.9f - i * 2.7f, .28f)); writing(k, w, 1.3f, .13f, .015f); } } }
}

int main(int argc, char** argv) {
    Shop shop(argc, argv); auto dust = [](V p, V n) { return .55f * sat(n.z) * (.5f + .5f * sat(.5f + Noise(p * .12f))); }; const string how = " Tube 11 outside, axis on the origin's height; hang it 60 under the ceiling";
    shop.piece("h_tube_run", run, "pneumatic tube, 400 from the origin along +x, repeats every 400, flanges at 100 and 300, hangers at 130 and 330." + how, "", 10, dust);
    shop.piece("h_tube_bend", bend_, "quarter bend, centre line radius 60: enters at the origin along +x, leaves at (60, 60, 0) along +y; turn it about x for a bend up or down", "", 10, dust);
    shop.piece("h_tube_twin", twin, "two tubes at y -8.3 and +8.3 on one trapeze, 400 from the origin along +x, repeats every 400." + how, "", 10, dust);
    shop.piece("h_tube_glass", glass, "120 of glass between brass rings, from the origin along +x; the bore is 10 wide and empty, a carrier fits through", "", 10, dust);
    shop.piece("h_carrier", carrier, "post capsule, 25 long and 10 across the felt, along x, origin in its middle; fits h_tube_glass", "", 6);
    shop.piece("h_station", station, "wall station, x out of the wall, origin on the floor at the wall. Both tubes end at z 232, 14 off the wall: arrivals at y +15, sending at y -15", "", 16, [](V p, V n) { return .35f * sat(n.z); }, [](V p, V n) { return p.x > 24 && p.y < -8 ? .5f : 0; });
    if (shop.has("h_tube_run") && shop.has("h_tube_bend") && shop.has("h_tube_twin")) {
        Stage s; s.ground().wall_x(-90, 40, -500, 500, 420, {}).wall_x(130, -40, -500, 500, 420, {}); s.use(WALL, 0, 0).box(V(-500, -90, 420), V(500, -28, 440), 0); s.box(V(-500, 34, 420), V(500, 130, 440), 0); for (int i = 0; i < 2; i++) s.put_in(shop.made["h_tube_run"], at(-400 + i * 400.f, -58, 360)).put_in(shop.made["h_tube_twin"], at(-400 + i * 400.f, 60, 360)); s.someone(V(-60, 20, 0), 180);
        shop.photo("tubes_1", s, {{V(330, 24, 165), V(-200, 0, 262), 72}}, 1400, 900, 1); shop.photo("tubes_2", s, {{V(170, -10, 300), V(108, -58, 362), 44}, {V(-10, -5, 300), V(14, -58, 352), 44}, {V(210, 10, 300), V(140, 60, 356), 50}, {V(60, 20, 320), V(-46, 60, 362), 46}}, 760, 640);
    }
    if (shop.has("h_tube_glass") && shop.has("h_carrier") && shop.has("h_tube_bend")) { Stage s; s.ground().wall_x(-50, 40, -300, 300, 300, {}); s.put_in(shop.made["h_tube_glass"], at(-90, 0, 130)).put_in(shop.made["h_tube_bend"], axes(V(30, 0, 130), X, -Z, Y)).put_in(shop.made["h_carrier"], at(-52, 0, 130)).put_in(shop.made["h_carrier"], turn(V(-20, 20, 100), 30)); s.use(OAK, 0, .3f).box(V(-90, 0, 91), V(30, 50, 95), .5f); shop.photo("tubes_3", s, {{V(-20, 170, 165), V(-10, 0, 135), 54}, {V(-60, 60, 150), V(-46, 0, 128), 46}, {V(-6, 62, 128), V(-18, 20, 101), 34}, {V(90, 70, 190), V(64, 0, 150), 60}}, 760, 640); }
    if (shop.has("h_station")) { Stage s; s.ground().wall_y(0, 40, -300, 300, 420, {}); s.put_in(shop.made["h_station"]).someone(V(50, 70, 0), 90); shop.photo("tubes_4", s, {{V(190, -30, 165), V(8, 0, 150), 50}, {V(78, -30, 172), V(16, -12, 158), 50}, {V(80, 30, 150), V(16, 14, 124), 48}, {V(62, 0, 188), V(4, 0, 184), 50}}, 760, 900); }
    return 0;
}
