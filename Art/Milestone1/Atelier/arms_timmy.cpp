// TIMMY II. The gun everybody starts with: an old machined submachine gun with a drum, kept alive by three generations of couriers.
// Blued steel worn to silver, a finned barrel, walnut, and a set of teeth somebody painted on the compensator.
//   forge.sh arms_timmy [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 2.18f, TOP = 9.4f;                                                          // half the width of the receiver, its top
static const V S0(-5.95f, 0, 6.35f), S1(-.2f, 0, 10.05f); static const Slope W(S0, S1, .55f, 6.3f);

static float frame(V p) {
    static const vector<V> c = {V(-6.3f, 3.9f, 0), V(-6.3f, 6.0f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.9f, S1.z, 0), V(1.9f, TOP, 0), V(21.5f, TOP, 0), V(21.5f, 3.5f, 0), V(12.9f, 3.5f, 0), V(12.5f, 3.9f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Bev(Poly2(p.x, p.z, c), y - H, .06f); d = max(d, (y - H + s + .42f) * .70711f); d = max(d, (y - H + p.z - (p.x < 1.5f ? S1.z : TOP) + .42f) * .70711f);
    d = W.bed(d, p);
    d = Cut(d, max(Rect(p.x - 13.4f, p.z - 6.7f, 2.9f, 1.15f) - .28f, .8f - p.y), .06f);                   // ejection port
    d = Cut(d, max(Rect(p.x - 11.4f, p.z - 7.3f, 3.6f, .06f) - .3f, 1.f - p.y), .04f);                     // slot of the handle
    d = Cut(d, max(Rect(p.x - 16.7f, p.y, 3.55f, .001f) - .40f, 7.9f - p.z), .05f);                        // slot of the actuator, on top
    d = Cut(d, max(ringed(p) - 1.28f, In(p.x, 5.8f, 22)), .03f);                                           // bolt way
    d = Cut(d, max(Rect(p.x - 16.6f, p.y, 3.5f, 1.3f), p.z - 6), .03f);                                    // the rounds come up through here
    d = Cut(d, Bev(Rect(p.x - 17.3f, p.z - 6.15f, 2.9f, 1.55f) - .35f, H - .10f + p.y, .04f), .05f);       // milled panel, left
    d = Cut(d, max(Rect(p.x - 20.7f, p.z - 6.5f, .38f, 1.6f) - .15f, Side(p.y, H - .10f)), .03f);          // spanner flats for the barrel
    return Groove(d, p.z - 4.55f, .07f, .05f);                                                             // where the two halves meet
}
static float housing(V p) {
    static const vector<V> c = {V(-5.7f, 4.6f, 0), V(-5.7f, 3.0f, 0), V(-4.5f, 1.85f, 0), V(10.4f, 1.85f, 0), V(11.6f, 2.5f, 0), V(12.7f, 2.5f, 0), V(12.7f, 4.6f, 0)};
    float d = Slab(p, c, 1.74f, .05f); d = max(d, (std::fabs(p.y) - 1.74f - p.z + 1.85f + .45f) * .70711f); return Cut(d, max(Rect(p.x - 5.9f, p.y, 1.9f, .42f), p.z - 3.6f), .05f);
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.65f; float d = Bev(Rnd(std::fabs(x) - 3.7f, y - 1.66f, .35f), In(p.z, .2f, 3.7f), .05f); d = min(d, Bev(Rnd(std::fabs(x) - 3.95f, y - 1.92f, .5f), In(p.z, .2f, .95f), .12f)); d = min(d, Bev(Rnd(std::fabs(x) - 3.95f, y - 2.05f, .3f), In(p.z, 2.7f, 3.7f), .08f));
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.95f, 1.30f) - .05f), .16f * sat(1.2f - p.z) + .02f);
}
static float comp(V p) {  // a turned sleeve with four slots on top and a ramp that carries the front sight
    float r = ringed(p), d = Bev(r - mix(1.36f, 1.56f, ramp(46.5f, 47.6f, p.x)), In(p.x, 45.6f, 54.0f), .10f); d = Us(d, Bev(r - 1.62f, In(p.x, 45.6f, 46.7f), .10f), .06f); static const vector<V> ramp_ = {V(45.8f, 7.4f, 0), V(45.8f, 8.6f, 0), V(47.0f, 8.9f, 0), V(47.6f, 8.9f, 0), V(48.6f, 7.4f, 0)}; d = Us(d, Bev(Poly2(p.x, p.z, ramp_), std::fabs(p.y) - .55f, .06f), .22f);
    for (float x : {49.1f, 50.3f, 51.5f, 52.7f}) d = Cut(d, max(std::fabs(p.x - x - .10f * (p.z - B)) - .24f, B + .45f - p.z), .04f); d = Cut(d, r - .62f - .35f * ramp(53.3f, 54.0f, p.x), .03f); return max(d, .60f - r);
}
static vector<array<float, 2>> dog() {  // the terrier the gun is named after, in one line
    vector<V> k = {V(-1.55f, -.95f, 0), V(-1.40f, -.25f, 0), V(-1.0f, .35f, 0), V(-1.15f, 1.05f, 0), V(-.75f, .80f, 0), V(-.35f, .62f, 0), V(.15f, .55f, 0), V(.55f, .22f, 0), V(1.35f, .05f, 0), V(1.62f, -.22f, 0), V(1.50f, -.48f, 0), V(.95f, -.52f, 0), V(.45f, -.62f, 0), V(.10f, -.95f, 0)}; auto s = Spline(k, 5); vector<array<float, 2>> o; for (auto& v : s) o.push_back({v.x, v.y}); return o;
}
static void receiver(Forge& f, const Parts& P) {
    Ink big = mark(V(5.4f, -H, 6.35f), -X, Z, .13f), small = mark(V(5.4f, -H, 6.35f), -X, Z, .036f); big->text("TIMMY II", 0, -.05f, 1.02f, 1).press(); small->text("COURIER WORKS  BAY 7", 0, -.72f, .27f, 1).text("NO 0417", 0, 1.22f, .27f, 1).line({{-3.4f, 1.12f}, {-1.0f, 1.12f}}).line({{1.0f, 1.12f}, {3.4f, 1.12f}}).press();
    Ink pet = mark(V(17.4f, -H + .10f, 6.15f), -X, Z, .065f); auto k = dog(); pet->line(k).ring(.02f, .12f, .07f).line({{1.02f, -.22f}, {1.35f, -.28f}}).line({{-1.05f, .95f}, {-.90f, .42f}, {-.62f, .72f}}).press(); Ink sf = mark(V(-1.6f, -H, 5.55f), -X, Z, .055f); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    Ink tally = mark(V(9.9f, -H, 8.35f), -X, Z, .026f); for (int g = 0; g < 3; g++) { for (int i = 0; i < (g == 2 ? 3 : 4); i++) { float x = -1.0f + g * 1.0f + i * .19f; tally->line({{x + .02f * i, -.28f + .05f * (i & 1)}, {x + .05f, .28f - .06f * (i % 3)}}); } if (g < 2) tally->line({{-1.12f + g, -.18f}, {-.26f + g, .14f}}); } tally->press(); Ink scale = witness_scale(W);
    f.add(P.body, "frame", V(-6.7f, -2.7f, 3), V(22, 2.7f, 10.6f), .03f, frame).detail([=](V p) { float d = frame(p); d = cut_in(d, (*big)(p), .028f); d = cut_in(d, (*small)(p), .018f); d = cut_in(d, (*pet)(p), .020f); d = cut_in(d, (*tally)(p), .014f); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); if (p.z > TOP - .08f && p.x > 2.2f && p.x < 6.6f) d += .035f * ramp(.45f, .75f, weave(p.x / .32f)) * sat((1.7f - std::fabs(p.y)) * 20); return d + dings(p, .012f); })
        .paint([=](const Spot& s, Matter& m) { m = blued(s, .82f); float t = (*tally)(s.p); if (t < .02f && s.p.y < 0) lay(m, raw_steel(s, Z, .3f), ramp(.02f, -.005f, t)); street(s, m); ink(m, s, (*big)(s.p) + .012f, V(.50f, .44f, .30f), .58f); ink(m, s, (*small)(s.p) + .006f, V(.48f, .43f, .32f), .5f); ink(m, s, (*pet)(s.p) + .008f, V(.48f, .30f, .12f), .62f); ink(m, s, (*scale)(s.p) + .006f, V(.52f, .48f, .38f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.52f, .46f, .34f), .75f); polish(m, s, V(11, 2.2f, 8.4f), 2.4f, .5f); }).dense(1.2f);
    f.add(P.body, "housing", V(-6, -2.1f, 1.5f), V(13.1f, 2.1f, 4.9f), .03f, housing).detail([](V p) { return housing(p) + dings(p, .010f); }).paint(steel(.65f));
    f.add(P.body, "well", V(12.3f, -2.4f, -.2f), V(21, 2.4f, 4), .03f, well).detail([](V p) { return well(p) + dings(p, .012f); }).paint(steel(.7f));
    screws(f, P.body, "frame_screws", {on(V(-5.3f, -H, 5.15f), -Y), on(V(11.6f, -H, 5.2f), -Y), on(V(13.5f, -H, 8.55f), -Y), on(V(-5.3f, H, 5.15f), Y), on(V(6.4f, H, 5.3f), Y), on(V(19.2f, H, 5.3f), Y), on(V(19.2f, H, 8.3f), Y)}, .29f, ROUND, blue(.75f), 23);
    screws(f, P.body, "housing_pins", {on(V(-2.6f, -1.74f, 3.0f), -Y), on(V(9.6f, -1.74f, 3.3f), -Y), on(V(4.2f, -1.74f, 3.1f), -Y), on(V(-2.6f, 1.74f, 3.0f), Y), on(V(9.6f, 1.74f, 3.3f), Y)}, .24f, RIVET, bare(.35f), 31, false);
    // actuator: what one sees jump at every shot
    auto act = [](V p) { V q = p - V(19.15f, 0, 9.4f); float r = len(q.x, q.y), d = Bev(Rnd(r - .72f, In(q.z, .10f, 1.25f), .10f), -9.f, .01f); d = Us(d, Bev(Rect(q.x, q.y, .95f, .36f), In(q.z, -1.6f, .16f), .04f), .05f); return Cut(d, max(std::fabs(q.y) - .17f, .45f - q.z), .04f); };
    f.add(P.bolt, "actuator", V(17.8f, -1.1f, 7.6f), V(20.5f, 1.1f, 11), .02f, act).detail([=](V p) { V q = p - V(19.15f, 0, 9.4f); return act(p) + .025f * sat((len(q.x, q.y) - .6f) * 30) * weave(std::atan2(q.x, q.y) * 20 / (2 * PI)); }).paint(bare(.25f, Y)).dense(1.2f);
}
static void front(Forge& f, const Parts& P) {
    f.add(P.body, "barrel_nut", V(21, -2.4f, B - 2.4f), V(23, 2.4f, B + 2.4f), .025f, [](V p) { return min(Bev(Six(p.y, p.z - B, 1.86f), In(p.x, 21.45f, 22.25f), .10f), Bev(ringed(p) - 1.75f, In(p.x, 22.1f, 22.7f), .05f)); }).paint(blue(.8f, Y));
    fins(f, P.body, 22.7f, 36.6f, 1.95f, 1.66f, .70f, 24, 8); plain_barrel(f, P.body, 36.2f, 46.6f, 1.03f, [](float x) { return .55f * hump(x, 47, 5); });
    Ink no = mark(V(46.15f, 0, B + 1.62f), -X, Y, .04f); (void)no; auto line = [](float x) { return .10f * std::sin((x - 47) * .5f); };
    f.add(P.body, "comp", V(45.2f, -2.1f, B - 2.1f), V(54.4f, 2.1f, 9.4f), .025f, comp).tube({V(45, 0, B), V(54.6f, 0, B)}).detail([](V p) { return comp(p) + dings(p, .016f); }).paint([=](const Spot& s, Matter& m) {
        m = blued(s, .7f); float h = ramp(50.5f, 54, s.p.x + .8f * cloud(s.p * .9f, 3, 521)); heated(m, s, .22f + .5f * h, h * .6f); m.heat = h;
        // the grin: dark red mouth, cream teeth, one eye; laid on by hand and half burnt off again
        float z = s.p.z - B + .25f + line(s.p.x), a = ramp(47.3f, 47.9f, s.p.x), open = .62f * ramp(47.3f, 50.5f, s.p.x) + .10f, e = max(std::fabs(z) - open, max(47.3f - s.p.x, s.p.x - 53.9f)); if (std::fabs(s.g.y) > .25f) { float brush = .05f * cloud(V(s.p.x * 2.6f, s.p.y, s.p.z * 7), 3, 611); ink(m, s, e + brush, V(.17f, .020f, .014f), .66f, .55f); float t = weave(s.p.x / .78f), up = open - z, dn = open + z; float tooth = min(up - .50f * t * a, dn - .50f * (1 - t) * a); ink(m, s, max(tooth + brush * .6f, e + .02f), V(.56f, .50f, .36f), .68f, .5f); ink(m, s, std::fabs(e) - .035f + brush * .5f, V(.030f, .026f, .022f), .6f, .6f);
            float eye = len(s.p.x - 48.3f, s.p.z - B - .98f); ink(m, s, eye - .30f + brush * .4f, V(.56f, .50f, .36f), .7f, .5f); ink(m, s, len(s.p.x - 48.42f, s.p.z - B - .95f) - .13f, V(.02f, .018f, .016f), .8f, .4f); }
        street(s, m); }).dense(1.3f);
    f.add(P.body, "blade", V(45.7f, -.4f, 8.5f), V(47.8f, .4f, 10.3f), .015f, [](V p) { static const vector<V> c = {V(46.1f, 8.7f, 0), V(46.7f, 9.95f, 0), V(47.2f, 9.95f, 0), V(47.3f, 8.7f, 0)}; return Bev(Poly2(p.x, p.z, c), std::fabs(p.y) - .12f, .02f); }).paint(blue(.7f, Z));
    // fore-end: one piece of walnut, a finger groove along each side, a steel cap and a band that carries the sling loop
    auto fore = [](V p) { float y = std::fabs(p.y), t = ramp(30, 40, p.x), d = Rnd(Box2(p.y, p.z - 2.98f, 2.52f - .22f * t, 1.36f - .10f * t, 1.0f), In(p.x, 21.8f, 40.4f), .16f); d = Bev(d, p.z - 4.35f, .06f); d = Ds(d, Cap(V(p.x, y, p.z), V(24.2f, 2.86f, 3.0f), V(37.0f, 2.72f, 3.0f), .50f), .14f); return Ds(d, len(p.y, p.z - B) - 2.10f, .08f); };
    f.add(P.body, "fore_end", V(21.4f, -2.9f, 1.2f), V(40.8f, 2.9f, 4.8f), .04f, fore).detail([=](V p) { float d = fore(p), c = max(std::fabs(p.x - 30.5f) - 4.6f, p.z - 2.15f); if (c < .1f) d += sat(-c * 20) * .026f * knurl(p.x, std::atan2(p.y, p.z - 3.6f) * 2.2f, .19f) + .03f * ramp(.05f, 0, std::fabs(c - .03f)); return d + dings(p, .018f, 1.2f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, X, .65f); lay(m, matter(V(.020f, .014f, .010f), .7f), ramp(3.5f, 4.3f, s.p.z + .5f * cloud(s.p * .9f, 3, 461)) * .7f); polish(m, s, V(28, s.p.y, 2.4f), 6, .6f); street(s, m, .8f); }).loose(.006f);
    auto band = [](V p) { float r = ringed(p), u = std::fabs(p.x - 38.6f), o = Us(r - 1.36f, Box2(p.y, p.z - 3.0f, 2.42f, 1.38f, 1.0f), .9f); return min(Bev(max(o, -(o + .16f)), u - .52f, .04f), Bev(max(r - 1.36f, 1.0f - r), u - .52f, .04f)); }; f.add(P.body, "band", V(37.8f, -2.8f, 1.2f), V(39.4f, 2.8f, 8.1f), .03f, band).paint(blue(.7f, Z)).solid = false;
    auto cap = [](V p) { return Bev(Rnd(Box2(p.y, p.z - 2.98f, 2.36f, 1.32f, 1.0f), In(p.x, 40.1f, 41.0f), .16f), p.z - 4.3f, .04f); }; f.add(P.body, "fore_cap", V(39.8f, -2.8f, 1.2f), V(41.4f, 2.8f, 4.7f), .03f, cap).paint(steel(.7f)); screws(f, P.body, "fore_screws", {on(V(38.6f, -2.40f, 3.0f), -Y), on(V(38.6f, 2.40f, 3.0f), Y), on(V(25.0f, 0, 1.62f), -Z, X), on(V(40.98f, 0, 3.0f), X)}, .28f, ROUND, blue(.7f), 101);
    auto loop = [](V p) { V q = p - V(38.6f, -2.75f, 1.9f); return min(max(std::fabs(len(q.x, q.z + .35f) - .82f), std::fabs(q.y)) - .15f, Bev(len(q.x, q.z - .55f) - .30f, In(q.y, -.25f, .45f), .04f)); }; f.add(P.body, "sling_loop", V(37.4f, -3.2f, .5f), V(39.8f, -2.1f, 3), .025f, loop).paint(bare(.55f, Z)).loose(.005f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("timmy", argc, argv); sooty = {{53.8f, 2.6f, .9f}, {13.6f, 3.4f, .30f, 5.6f, 8}, {24, 6, .25f, 7, 9}}; Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    receiver(f, P); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, blue(.8f)); lever(f, P.selector, H, bare(.35f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f);
    tube_sight(f, P.body, P.glass, 9.6f, 13.2f, TOP, 3.1f, steel(.6f), blue(.6f)); front(f, P); side_bolt(f, P.bolt, 1.22f, with([](const Spot& s) { return bakelite(s, V(.060f, .022f, .012f), .5f); }, .5f));
    auto olive = [](const Spot& s, Matter& m) { m = enamel(s, V(.062f, .064f, .034f), .58f, V(.13f, .045f, .026f), .46f); street(s, m); }; drum_mag(f, P.mag, 5.7f, 2.6f, olive, cast(.6f, .3f), "30 RDS");
    wooden_stock(f, P.body, soft({{-5.4f, 6.0f}, {-9, 5.6f}, {-13, 6.2f}, {-20, 6.9f}, {-27.6f, 7.0f}, {-28.6f, 6.0f}, {-28.4f, 1.0f}, {-28.4f, -4.2f}, {-27.4f, -5.2f}, {-22, -3.5f}, {-14, -.6f}, {-8.6f, 1.5f}, {-5.4f, 2.2f}}, 6), 1.62f, 2.15f, -28.2f, steel(.7f, Z)); auto shoe = [](V p) { return Bev(Rnd(Rect(p.z - 4.15f, p.y, 1.95f, 1.70f) - .1f, In(p.x, -7.4f, -5.5f), .10f), -9.f, .1f); }; f.add(P.body, "tang", V(-7.8f, -2.2f, 1.7f), V(-5.2f, 2.2f, 6.7f), .03f, shoe).paint(steel(.7f)).dense(.8f);
    screws(f, P.body, "tang_screws", {on(V(-6.5f, -1.8f, 5.1f), -Y), on(V(-6.5f, -1.8f, 3.1f), -Y), on(V(-6.5f, 1.8f, 5.1f), Y), on(V(-6.5f, 1.8f, 3.1f), Y)}, .26f, ROUND, blue(.7f), 151);
    notes(f, 54, 9.6f, 13.2f); return f.run();
}
