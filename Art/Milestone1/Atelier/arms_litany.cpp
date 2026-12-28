// LITANY. A shotgun that says the same thing six times. The drum turns by itself and the hammer on the left cocks itself, so all a finger has
// to do is go on praying. The stock was the end of a church bench; its number is still screwed to it.
//   forge.sh arms_litany [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 2.02f, TOP = 9.15f, RC = 2.30f, CZ = B - RC, RO = 3.42f, X0 = 12.98f, X1 = 20.55f;        // the drum: the circle of its chambers, its axis, how thick it is, from where to where
static const V S0(-5.95f, 0, 5.05f), S1(-.2f, 0, 8.72f); static const Slope W(S0, S1, .55f, 6.2f); static const float EYE = 10.45f; static const V PIVOT(5.5f, -H - .44f, 6.35f);
static float round_(V p) { return len(p.y, p.z - CZ); }

static float frame(V p) {
    static const vector<V> rear = {V(-6.3f, 3.9f, 0), V(-6.3f, 4.8f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.5f, S1.z + .1f, 0), V(1.5f, TOP, 0), V(12.60f, TOP, 0), V(12.60f, 3.4f, 0), V(11.4f, 3.4f, 0), V(10.6f, 3.9f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), c = round_(p), d = Rnd(Poly2(p.x, p.z, rear), y - H, .34f); d = max(d, (y - H + s + .5f) * .70711f);
    d = Us(d, Bev(c - RO - .14f, In(p.x, 10.9f, 12.62f), .20f), .55f);                                                       // the shield behind the drum
    d = Us(d, Rnd(Rnd(y - 1.48f, In(p.z, 7.74f, TOP), .24f), In(p.x, 2, 23.6f), .10f), .16f);                                // the strap over it
    float o = Us(ringed(p) - 1.98f, c - 1.62f, 1.3f); d = Us(d, Bev(o, In(p.x, 20.86f, 23.7f), .14f), .22f);                 // the yoke in front
    d = W.bed(d, p); d = Cut(d, max(ringed(p) - 1.02f, 11.8f - p.x), .03f); d = Cut(d, max(c - RO - .09f, In(p.x, 12.62f, 20.84f)), .04f);
    d = Cut(d, max(Rect(p.x - 11.2f, p.z - 8.45f, 3.9f, .10f) - .14f, 1.0f - p.y), .04f);                                    // the way of the cocking slide
    d = Cut(d, max(std::fabs(p.y) - .26f - .4f * sat((p.z - TOP + .3f) * .8f), max(In(p.x, 9.0f, 23.7f), TOP - .16f - p.z)), .02f); return d;   // a groove to look along
}
static float drum(V p) {
    V q(p.x, p.y, p.z - CZ); float r = len(q.y, q.z), a = std::atan2(q.y, q.z), n = a * 3 / PI, b = (n - std::round(n)) * PI / 3, g = n - .5f, u = (g - std::round(g)) * PI / 3, d = Bev(r - RO, In(q.x, X0, X1), .12f);
    V f(q.x, r * std::sin(u), r * std::cos(u)); d = Ds(d, Cap(f, V(16.1f, 0, RO + .42f), V(22, 0, RO + .42f), .92f), .08f);                                                              // flutes
    float e = len(r * std::sin(b), r * std::cos(b) - RC); d = Cut(d, e - 1.0f, .05f); d = Cut(d, max(len(r - RO, q.x - 13.55f) - .10f, -9.f), .02f);                                       // chambers, a turned ring
    float t = (g - std::round(g)) * PI / 3 * r; d = Cut(d, max(max(std::fabs(t) - .20f, In(q.x, 14.9f, 15.6f)), RO - .16f - r), .03f);                                                      // notches for the pawl
    d = Us(d, Bev(r - .95f, In(q.x, X0 - .22f, X0 + .3f), .05f), .05f); return d;
}
static float shells(V p, bool fine) {
    V q(p.x, p.y, p.z - CZ); float r = len(q.y, q.z), a = std::atan2(q.y, q.z), n = a * 3 / PI, b = (n - std::round(n)) * PI / 3, cx = r * std::sin(b), cy = r * std::cos(b) - RC, e = len(cx, cy);
    float d = Bev(e - 1.12f, In(q.x, X0 - .14f, X0 + .06f), .04f); d = min(d, Bev(e - .94f, In(q.x, X0 - .10f, X1 - .55f), .12f)); d = Cut(d, max(e - .34f, X0 - .08f - q.x - .02f), .02f); d = min(d, Bev(e - .28f, In(q.x, X0 - .13f, X0 + .2f), .03f));
    if (fine && q.x > 19) d += .06f * sat((.9f - e) * 6) * weave(std::atan2(cx, cy) * 6 / (2 * PI)); return d;
}
static Matter dark_steel(const Spot& s, float worn, V dir = X) { Matter m = blued(s, worn, dir); m.col = m.col * V(1.10f, 1.0f, .92f); return m; }
static Coat dark(float worn = .6f, V dir = X) { return with([=](const Spot& s) { return dark_steel(s, worn, dir); }); }

static void receiver(Forge& f, const Parts& P) {
    Ink big = mark(V(-1.2f, H, 6.1f), X, Z, .060f), sf = mark(V(-2.9f, -H, 4.35f), -X, Z, .055f), scale = witness_scale(W), side = mark(V(6.4f, H, 6.5f), X, Z, .044f); (void)big;
    sf->text("S", .55f, -.62f, .36f, 1).press(); scrolls(*side, 0, .75f, 1.25f, 1); scrolls(*side, .3f, -.95f, 1.05f, -1); side->press();
    f.add(P.body, "frame", V(-6.7f, -3.9f, .2f), V(24.1f, 3.9f, 10.5f), .03f, frame).detail([=](V p) { float d = frame(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); d = cut_in(d, (*side)(p), .028f); return d + dings(p, .012f); }).paint([=](const Spot& s, Matter& m) {
        dark(.62f)(s, m); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); ink(m, s, (*side)(s.p) + .010f, V(.020f, .018f, .016f), .8f); }).dense(1.2f).solid = false;
    // the lock: a plate let into the side, engraved, with the name on a ribbon
    static const auto edge = soft({{.9f, 5.0f}, {2.4f, 4.35f}, {6.0f, 4.25f}, {9.6f, 4.45f}, {10.4f, 5.9f}, {10.2f, 7.6f}, {8.8f, 8.45f}, {6.2f, 8.30f}, {3.4f, 7.30f}, {1.4f, 6.3f}}, 6);
    auto plate = [](V p) { return Bev(Poly2(p.x, p.z, *edge), In(p.y, -H - .20f, -H + .3f), .06f); }; Ink deco = mark(V(5.6f, -H - .20f, 6.3f), -X, Z, .040f), name = mark(V(5.6f, -H - .20f, 4.82f), -X, Z, .060f); scrolls(*deco, -2.4f, .55f, .92f, 1); scrolls(*deco, 2.3f, -.15f, .84f, -1); deco->press(); name->text("LITANY", 0, -.06f, .74f, 1).press();
    f.add(P.body, "lock", V(.3f, -H - .5f, 3.8f), V(11, -1.6f, 8.9f), .02f, plate).detail([=](V p) { float d = plate(p); d = cut_in(d, (*deco)(p), .022f); d = cut_in(d, (*name)(p), .026f); d = Groove(d, Poly2(p.x, p.z, *edge) + .20f, .014f, .03f); return d + dings(p, .008f); }).paint([=](const Spot& s, Matter& m) {
        m = case_hard(s, .55f); m.col = mix(m.col, V(gray(m.col)) * 1.05f, .45f); street(s, m, .9f); ink(m, s, (*deco)(s.p) + .010f, V(.020f, .018f, .016f), .85f); ink(m, s, (*name)(s.p) + .012f, V(.60f, .49f, .27f), .92f); }).dense(1.4f);
    screws(f, P.body, "lock_screws", {on(V(2.0f, -H - .20f, 5.5f), -Y), on(V(9.5f, -H - .20f, 5.0f), -Y), on(V(9.3f, -H - .20f, 7.7f), -Y)}, .24f, ROUND, blue(.5f), 61); screws(f, P.body, "frame_screws", {on(V(-5.3f, -H, 4.35f), -Y), on(V(-5.3f, H, 4.35f), Y), on(V(1.8f, H, 4.6f), Y), on(V(11.7f, H + .3f, 5.0f), Y), on(V(22.3f, -1.95f, B), -Y), on(V(22.3f, 1.95f, B), Y)}, .27f, CHEESE, blue(.6f), 23);
}
static void hammer_(Forge& f, int hammer) {  // drawn cocked. It falls forward onto the nose of the shield
    auto neck = std::make_shared<vector<V>>(Spline({PIVOT, PIVOT + V(-.45f, -.05f, 1.0f), PIVOT + V(-.30f, -.10f, 2.0f), PIVOT + V(.35f, -.12f, 2.75f)}, 8)); auto spur = std::make_shared<vector<V>>(Spline({PIVOT + V(-.25f, -.10f, 2.2f), PIVOT + V(-1.05f, -.14f, 2.75f), PIVOT + V(-1.75f, -.16f, 3.45f)}, 8));
    auto h = [=](V p) { V q = p - PIVOT; float d = Bev(len(q.x, q.z) - .78f, std::fabs(q.y + .05f) - .30f, .10f); d = Us(d, Curve(V(p.x, PIVOT.y + (p.y - PIVOT.y) * 1.25f, p.z), *neck, .40f), .25f); d = Us(d, Rnd(Rect(q.x - .55f, q.z - 2.85f, .55f, .34f) - .08f, std::fabs(q.y + .12f) - .36f, .10f), .18f); return Us(d, Curve(V(p.x, PIVOT.y + (p.y - PIVOT.y) * .72f, p.z), *spur, .24f), .16f); };
    f.add(hammer, "hammer", PIVOT + V(-2.6f, -1.1f, -1.1f), PIVOT + V(1.6f, .7f, 4.2f), .02f, h).detail([=](V p) { V q = p - PIVOT; float grip_ = ramp(2.5f, 2.8f, q.z) * ramp(-.75f, -1.0f, q.x); return h(p) + .025f * grip_ * knurl(q.x + q.z, q.y, .16f) + dings(p, .006f); }).paint(dark(.95f, Z)).dense(1.5f).loose(.006f);
    screws(f, hammer, "hammer_screw", {on(PIVOT + V(0, -.36f, 0), -Y)}, .40f, CHEESE, blue(.5f), 67);
}
static void drum_(Forge& f, const Parts& P) {
    static const char* N[6] = {"I", "II", "III", "IV", "V", "VI"}; vector<Ink> num; for (int k = 0; k < 6; k++) { float a = k * PI / 3; V up(0, std::sin(a), std::cos(a)); Ink n = mark(V(14.55f, up.y * RO, CZ + up.z * RO), V(0, up.z, -up.y), X, .085f, RO); n->text(N[k], 0, -.40f, .80f, 1).press(); num.push_back(n); }
    f.add(P.mag, "drum", V(X0 - .6f, -RO - .3f, CZ - RO - .3f), V(X1 + .4f, RO + .3f, CZ + RO + .3f), .03f, drum).tube({V(X0 - .5f, 0, CZ), V(X1 + .3f, 0, CZ)}).detail([=](V p) { float d = drum(p); for (auto& n : num) d = cut_in(d, (*n)(p), .03f); return d + dings(p, .010f); }).paint([=](const Spot& s, Matter& m) { dark(.75f)(s, m); if (round_(s.p) > RO - .3f) for (auto& n : num) ink(m, s, (*n)(s.p) + .010f, V(.58f, .53f, .42f), .86f); if (s.p.x > 19.8f) soot(m, s, .7f * ramp(19.8f, 20.6f, s.p.x)); }).dense(1.2f).solid = false;
    f.add(P.mag, "shells", V(X0 - .5f, -RO - .25f, CZ - RO - .25f), V(X1 + .3f, RO + .25f, CZ + RO + .25f), .03f, [](V p) { return shells(p, false); }).detail([](V p) { return shells(p, true); }).paint([](const Spot& s, Matter& m) { if (s.p.x < X0 + .06f) { m = bronze(s, .8f, .05f); grime(m, s, .6f); } else { m = matter(V(.150f, .026f, .016f) * (1 + .2f * cloud(s.p * 3, 3, 951)), .62f); grime(m, s, .6f); } }).dense(.9f).solid = false;
    auto pin = [](V p) { float r = round_(p), d = Bev(r - .46f, In(p.x, X0 - .3f, X1 + .24f), .05f); return d; }; f.add(P.mag, "arbor", V(X0 - .6f, -.8f, CZ - .8f), V(X1 + .5f, .8f, CZ + .8f), .02f, pin).paint(bare(.25f)).dense(1.1f);
}
static void slide_(Forge& f, const Parts& P) {
    auto bar = [](V p) { return Us(Bev(Rect(p.x - 12.5f, p.z - 8.45f, 1.5f, .09f) - .10f, In(p.y, 1.0f, 1.72f), .03f), Taper(p, V(13.3f, 1.5f, 8.45f), V(13.2f, 3.05f, 8.72f), .30f, .22f), .16f); }; f.add(P.bolt, "slide", V(10.6f, .8f, 7.9f), V(14.5f, 3.4f, 9.3f), .02f, bar).paint(blue(.8f, Y)).dense(1.2f).solid = false;
    f.add(P.bolt, "ball", V(12.0f, 2.4f, 7.7f), V(14.4f, 4.8f, 10.0f), .03f, [](V p) { V q = p - V(13.18f, 3.55f, 8.80f); return Us(len(q * V(1, .92f, 1)) - .78f, Rod(p, V(13.2f, 2.8f, 8.67f), V(13.18f, 3.2f, 8.74f), .42f, .05f), .1f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, Y, .7f); m.col = m.col * V(.5f, .42f, .38f); polish(m, s, s.p, 3, .6f); street(s, m, .7f); }).loose(.005f);
}
static void front(Forge& f, const Parts& P) {
    plain_barrel(f, P.body, 21.0f, 61.6f, 1.30f, [](float x) { return .30f * hump(x, 24, 3) + .4f * hump(x, 61, 4); });
    f.add(P.body, "bore", V(59.8f, -1.7f, B - 1.7f), V(62.2f, 1.7f, B + 1.7f), .025f, [](V p) { float r = ringed(p); return Bev(max(r - 1.42f, .92f - r), In(p.x, 60.2f, 61.75f), .06f); }).tube({V(59.7f, 0, B), V(62.2f, 0, B)}).paint([](const Spot& s, Matter& m) { m = blued(s, .85f); m.heat = .5f; street(s, m); }).solid = false;
    // a rib to look along, standing on little bridges
    auto rib = [](V p) { float d = Bev(max(std::fabs(p.y) - .46f, In(p.z, B + 1.86f, B + 2.22f)), In(p.x, 23.4f, 60.2f), .03f); float x = p.x - 25.2f, k = clampf(std::round(x / 4.25f), 0, 8), u = x - k * 4.25f; return min(d, Bev(max(std::fabs(u) - .42f, std::fabs(p.y) - .30f), In(p.z, B + 1.2f, B + 1.95f), .03f)); };
    f.add(P.body, "rib", V(23, -.8f, B + 1), V(60.6f, .8f, B + 2.5f), .025f, rib).detail([=](V p) { return rib(p) + .016f * sat((p.z - B - 2.18f) * 60) * weave(p.x / .20f); }).paint(blue(.75f)).dense(.8f).solid = false; f.add(P.body, "bead", V(57.2f, -.5f, B + 1.9f), V(59.2f, .5f, 10.9f), .015f, [](V p) { V q = p - V(58.3f, 0, EYE); return Us(len(q) - .29f, Bev(Rect(q.x + .25f * (EYE - p.z), q.y, .34f, .13f), In(p.z, B + 2.1f, EYE - .05f), .03f), .05f); }).paint(cast(.95f, 0)).dense(1.4f);
    auto notch = [](V p) { float d = Bev(max(In(p.x, 10.2f, 10.6f), std::fabs(p.y) - .98f), In(p.z, TOP - .1f, EYE + .40f), .06f); return Cut(d, max(std::fabs(p.y) - .30f - .30f * sat(p.z - EYE + .25f), EYE - .40f - p.z), .02f); }; f.add(P.body, "notch", V(9.8f, -1.3f, 8.8f), V(11, 1.3f, 11.2f), .018f, notch).paint(blue(.7f, Z)).dense(1.5f);
    // the tube underneath takes up the spring that turns the drum
    auto tube_ = [](V p) { return Bev(len(p.y, p.z - 3.55f) - .92f, In(p.x, 23.5f, 43.4f), .04f); }; f.add(P.body, "tube", V(23, -1.3f, 2.2f), V(43.9f, 1.3f, 4.9f), .03f, tube_).tube({V(23.1f, 0, 3.55f), V(43.8f, 0, 3.55f)}).paint(blue(.8f)).dense(.7f); auto cap = [](V p) { float r = len(p.y, p.z - 3.55f), d = Bev(r - 1.20f, In(p.x, 42.6f, 44.6f), .12f); return Us(d, Bev(r - .55f, In(p.x, 44.4f, 45.3f), .16f), .1f); };
    f.add(P.body, "tube_cap", V(42.2f, -1.6f, 2.0f), V(45.7f, 1.6f, 5.1f), .025f, cap).tube({V(42.1f, 0, 3.55f), V(45.7f, 0, 3.55f)}).detail([=](V p) { float r = len(p.y, p.z - 3.55f); return cap(p) + .03f * sat((r - 1.1f) * 30) * weave(std::atan2(p.y, p.z - 3.55f) * 22 / (2 * PI)); }).paint(cast(.7f, .4f)); auto yoke = [](V p) { float o = Us(ringed(p) - 1.72f, len(p.y, p.z - 3.55f) - 1.22f, .6f); return max(Bev(max(o, -(o + .28f)), std::fabs(p.x - 41.4f) - .55f, .05f), 1.24f - ringed(p)); }; f.add(P.body, "yoke", V(40.5f, -2.2f, 1.9f), V(42.3f, 2.2f, 8.5f), .025f, yoke).paint(steel(.75f, Z)).solid = false; loop(f, P.body, "sling_loop", V(41.4f, 0, 1.75f), bare(.55f, Z));
    auto wood = [](V p) { float t = ramp(25, 39.6f, p.x), d = Rnd(Box2(p.y, p.z - 3.05f, 2.42f - .20f * t, 1.72f - .16f * t, 1.2f), In(p.x, 24.4f, 39.6f), .5f); return Ds(d, ringed(p) - 1.40f, .06f); }; auto field = [](V p) { return max(In(p.x, 27.2f, 36.8f), std::fabs(p.z - 2.75f) - 1.05f); };
    f.add(P.body, "fore_end", V(23.9f, -2.9f, .8f), V(40.1f, 2.9f, 5.3f), .04f, wood).detail([=](V p) { float d = wood(p), c = field(p); if (c < .12f) d += sat(-c * 20) * .030f * knurl(p.x, p.z * 1.2f, .19f) + .03f * ramp(.05f, 0, std::fabs(c - .03f)); return d + dings(p, .018f, 1.3f); }).paint([=](const Spot& s, Matter& m) { m = walnut(s, X, .62f); m.col = m.col * V(.62f, .55f, .52f); if (field(s.p) < 0) { m.col = m.col * .74f; m.rough += .05f; } polish(m, s, V(30, s.p.y, 2.2f), 6, .7f); street(s, m, .8f); }).loose(.007f);
    screws(f, P.body, "fore_screws", {on(V(25.6f, -2.40f, 3.1f), -Y), on(V(25.6f, 2.40f, 3.1f), Y)}, .26f, ROUND, cast(.8f, .2f), 101);
}
static void pew(Forge& f, const Parts& P) {
    static const auto line = soft({{-5.4f, 5.0f}, {-9, 4.6f}, {-14, 5.6f}, {-20, 6.6f}, {-27.5f, 6.8f}, {-28.6f, 5.9f}, {-28.5f, .5f}, {-28.4f, -5.0f}, {-27.3f, -6.0f}, {-21, -4.1f}, {-14, -1.1f}, {-8.6f, 1.0f}, {-5.4f, 1.7f}}, 6); const float end = -28.2f; Fn wood = stock_form(line, 1.66f, 2.25f, end);
    // four leaves in a ring, the way they are over every church window
    auto carve = [](V p) { float x = p.x + 21.9f, z = p.z - 1.35f, r = len(x, z), d = std::fabs(r - 3.05f) - .13f; float a = std::atan2(z, x), k = std::round(a * 2 / PI) * PI / 2, u = r * std::cos(a - k) - 1.18f, w = r * std::sin(a - k), l = len(u, w) - 1.22f; d = min(d, std::fabs(l) - .11f); d = min(d, len(x, z) - .34f); return d; };
    f.add(P.body, "stock", V(-29.0f, -2.8f, -6.4f), V(-4.8f, 2.8f, 8.0f), .05f, wood).detail([=](V p) { float d = wood(p), o = Poly2(p.x, p.z, *line); d = max(d, min(d + .10f, -carve(p) * .8f)); d = max(d, min(d + .06f, .07f - std::fabs(o + .72f))); return d + dings(p, .022f, 1.5f); }).paint([=](const Spot& s, Matter& m) { m = walnut(s, unit(V(1, 0, .16f)), .60f); m.col = m.col * V(.70f, .60f, .55f); float c = carve(s.p); if (c < .05f) { m.col = m.col * mix(1.f, .55f, ramp(.05f, -.05f, c)); m.rough += .08f; } polish(m, s, V(-15, -1.6f, 5.5f), 6, .6f); street(s, m, .85f); }).dense(.62f).loose(.008f);
    auto plate = [=](V p) { float d = Rnd(Poly2(p.x, p.z, *line) - .03f, std::fabs(p.y) - 2.28f, 1.35f); return Bev(d, In(p.x, end - .05f, end + .34f), .06f); }; f.add(P.body, "butt_plate", V(end - .4f, -2.8f, -6.4f), V(end + .8f, 2.8f, 8.0f), .04f, plate).detail([=](V p) { return plate(p) + dings(p, .014f); }).paint(cast(.7f, .35f)).dense(.4f).loose(.007f);
    // the number of the bench
    const V N(-11.9f, 0, 2.8f); float side = reach(wood, N + V(0, -4, 0), V(0, 1, 0)).y; auto tag = [=](V p) { return Bev((len((p.x - N.x) / 1.42f, (p.z - N.z) / 1.08f) - 1) * 1.08f, In(p.y, side - .10f, side + .35f), .05f); }; Ink seven = mark(V(N.x, side - .10f, N.z), -X, Z, .10f); seven->text("7", 0, -.52f, 1.04f, 1).press();
    f.add(P.body, "number", V(-13.8f, side - .4f, 1.4f), V(-10, side + .6f, 4.2f), .02f, tag).paint([=](const Spot& s, Matter& m) { m = ceramic(s, V(.60f, .57f, .49f)); float r = len((s.p.x - N.x) / 1.42f, (s.p.z - N.z) / 1.08f); if (std::fabs(r - .86f) < .035f) lay(m, matter(V(.03f), .3f), .85f); ink(m, s, (*seven)(s.p), V(.022f, .022f, .026f), .97f, .25f); float chip = ramp(.45f, .62f, cloud(s.p * 1.6f, 4, 961) + .7f * ramp(.8f, 1.02f, r)); lay(m, matter(V(.10f, .040f, .020f), .85f), chip); street(s, m, .7f); }).dense(1.3f);
    screws(f, P.body, "number_screws", {on(V(N.x - 1.12f, side - .10f, N.z), -Y), on(V(N.x + 1.12f, side - .10f, N.z), -Y)}, .14f, ROUND, cast(.8f, .3f), 111, false);
    auto shoe = [](V p) { return Bev(Rnd(Rect(p.z - 3.38f, p.y, 1.76f, 1.74f) - .1f, In(p.x, -7.4f, -5.5f), .10f), -9.f, .1f); }; f.add(P.body, "tang", V(-7.8f, -2.2f, 1.2f), V(-5.2f, 2.2f, 5.8f), .03f, shoe).paint(dark(.75f, Z)).dense(.8f);
}
int main(int argc, char** argv) {
    Forge f("litany", argc, argv); sooty = {{61.5f, 3, .9f}, {20.7f, 1.6f, .8f}}; HELD[1] = V(31, -2, 2.4f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 4.6f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint}; f.parts[P.bolt].joint = turn(V(13.2f, 1.5f, 8.45f), 0); f.parts[P.bolt].seats = {f.parts[P.bolt].joint}; f.parts[P.bolt].travel = 3.7f;
    int hammer = f.part("hammer", turn(PIVOT, 0), Y, 0, 38);
    receiver(f, P); hammer_(f, hammer); drum_(f, P); slide_(f, P); housing_(f, P.body, steel(.75f), 31); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, dark(.8f)); lever(f, P.selector, H, cast(.8f, .25f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f); front(f, P); pew(f, P);
    notes(f, 61.7f, 58.3f, EYE); f.note("bolt_knob", V(13.18f, 3.55f, 8.80f)); f.eyes = {V(-33, -12.4f, 16.8f), V(-17, 0, EYE)}; for (auto& s : f.shots) if (s.name == "aim") s = {"aim", V(-17, 0, EYE), V(83, 0, EYE), 64, true}; f.shots.push_back({"drum", V(-4, -24, 15), V(14, 0, 5.4f), 36}); return f.run();
}
