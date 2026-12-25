// VIGIL. For forty years it stood in a signal box and told trains whether they might come in. Now the lever of that box is its fore-end: the left hand
// pulls it down and back like a signalman, a wire over a brass wheel draws the bolt, and the lamp beside the sight turns green. Green means go.
// On the front sight stands the signal itself, a hand high, an arm on a mast: across the way it says no, hanging down it says yes.
//   forge.sh arms_vigil [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 1.94f, TOP = 9.20f, EYE = 13.3f, MAST = 57.6f, END = 75.2f; static const V S0(-5.95f, 0, 6.25f), S1(-.2f, 0, 9.95f); static const Slope W(S0, S1, .55f, 6.3f);
static const V HUB(47.6f, 0, 3.05f), LAMP(12.9f, -3.18f, 10.75f), GREEN(.10f, 1, .36f);                  // what the lever turns on; the lamp that looks back at whoever aims
static const float ARC = 4.35f;                                                                         // the quadrant the lever runs along

static Coat japan(float worn = .5f) { return with([=](const Spot& s) { Matter m = enamel(s, V(.017f, .018f, .017f), worn, V(.105f, .046f, .022f), .50f); m.col = m.col * (1 + .12f * cloud(s.p * .8f, 3, 811)); return m; }, .95f); }   // black japan over rust
static Coat dark(float worn = .6f, V dir = X) { return with([=](const Spot& s) { return blued(s, worn, dir); }); }
static Coat brass(float worn = .7f, float gr = .16f) { return with([=](const Spot& s) { return bronze(s, worn, gr); }, .9f); }
static Matter red(const Spot& s, float worn) { return enamel(s, V(.215f, .018f, .012f), worn, V(.095f, .070f, .055f), .42f); }

// A casting with a round cover on the left. The founder's name stands on the cover, as it did on the frame.
static const V LID(7.6f, 0, 6.15f);
static float casting(V p) {
    static const vector<V> c = {V(-6.3f, 3.9f, 0), V(-6.3f, 5.9f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.9f, S1.z, 0), V(2.3f, TOP, 0), V(20.4f, TOP, 0), V(23.3f, 8.35f, 0), V(23.3f, 4.5f, 0), V(21.9f, 3.1f, 0), V(12.9f, 3.1f, 0), V(12.5f, 3.85f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, c), y - H, .30f); d = max(d, (y - H + s + .46f) * .70711f); d = max(d, (y - H + p.z - TOP + .50f) * .70711f);
    float e = Poly2(p.x, p.z, c), rib = max(-e - .62f, e + .22f); d = Us(d, Bev(rib, y - H - .09f, .05f), .08f); d = W.bed(d, p); d = ports(d, p);                                                                                          // the raised rim of cast frames
    return Cut(d, max(max(Rect(p.x - 18.8f, p.z - 6.3f, 2.6f, 1.15f) - .3f, .42f - (H - y)), p.y > 0 ? 9.f : -9.f), .06f);
}
static float cover(V p) { float r = len(p.x - LID.x, p.z - LID.z), d = Bev(r - 2.42f, In(p.y, -H - .28f, -H + .2f), .07f); d = Us(d, Bev(std::fabs(r - 2.20f) - .16f, In(p.y, -H - .40f, -H), .05f), .07f); return d; }
static void receiver(Forge& f, const Parts& P) {
    Ink scale = witness_scale(W), sf = mark(V(-1.6f, -H, 5.45f), -X, Z, .055f), name = mark(V(LID.x, -H - .28f, LID.z), -X, Z, .17f), works = mark(V(18.8f, -H + .42f, 6.3f), -X, Z, .034f), side = mark(V(5.0f, H, 6.1f), X, Z, .034f);
    name->text("VIGIL", 0, -.42f, .88f, 1).press(); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    works->text("NORTHERN SIGNAL", 0, .52f, .34f, 1).text("AND LAMP WORKS", 0, 0, .34f, 1).text("BOX No 14", 0, -.60f, .40f, 1).press(); side->text("NOT TO BE PULLED", 0, .48f, .40f, 1).text("WITHOUT LEAVE", 0, -.14f, .40f, 1).press();
    f.add(P.body, "casting", V(-6.8f, -2.5f, 2.6f), V(23.8f, 2.5f, 10.4f), .03f, casting).detail([=](V p) { float d = casting(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); d = raise(d, (*works)(p), .035f); d = cut_in(d, (*side)(p), .022f); return d + dings(p, .015f) + .8f * cast_skin(p); }).paint([=](const Spot& s, Matter& m) {
        japan(.52f)(s, m); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); ink(m, s, (*side)(s.p) + .006f, V(.40f, .36f, .26f), .7f);
        float w = (*works)(s.p); if (w < .02f && s.g.y < -.5f) lay(m, raw_steel(s, X, .4f), ramp(.02f, -.02f, w) * .55f); polish(m, s, V(9, 1.9f, 7.4f), 2.4f, .5f); }).dense(1.15f).solid = false;
    f.add(P.body, "cover", V(LID.x - 2.9f, -H - .7f, LID.z - 2.9f), V(LID.x + 2.9f, -1.5f, LID.z + 2.9f), .024f, cover).detail([=](V p) { return raise(cover(p), (*name)(p), .080f) + dings(p, .012f) + .5f * cast_skin(p); }).paint([=](const Spot& s, Matter& m) {
        japan(.66f)(s, m); float n = (*name)(s.p), r = len(s.p.x - LID.x, s.p.z - LID.z); if (n < .02f && s.g.y < -.5f) { Matter b = bronze(s, .88f, .08f); lay(m, b, ramp(.02f, -.03f, n) * (.72f + .28f * ramp(-.2f, .5f, cloud(s.p * 2, 3, 812)))); } if (r > 2.06f && r < 2.34f && s.g.y < -.6f) lay(m, bronze(s, .85f, .1f), .8f); }).dense(1.4f);
    vector<Pose> pins; for (float a : {45.f, 135.f, 225.f, 315.f}) pins.push_back(on(V(LID.x + 1.72f * std::cos(a * PI / 180), -H - .28f, LID.z + 1.72f * std::sin(a * PI / 180)), -Y)); screws(f, P.body, "cover_screws", pins, .19f, CHEESE, brass(.85f, .1f), 61);
    auto well = [](V p) { float y = std::fabs(p.y), d = Rnd(Rnd(std::fabs(p.x - 16.6f) - 3.25f, y - 1.86f, .35f), In(p.z, -.7f, 3.4f), .10f); d = Us(d, Rnd(Rnd(std::fabs(p.x - 16.6f) - 3.45f, y - 2.04f, .45f), In(p.z, -.75f, -.1f), .12f), .10f); return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.54f, 1.40f) - .05f), .14f * sat(.3f - p.z) + .02f); };
    f.add(P.body, "well", V(12.7f, -2.4f, -1.1f), V(20.5f, 2.4f, 3.8f), .03f, well).detail([=](V p) { return well(p) + dings(p, .012f); }).paint(japan(.72f));
    screws(f, P.body, "casting_bolts", {on(V(-5.1f, -H, 4.7f), -Y), on(V(13.2f, -H, 4.0f), -Y), on(V(13.2f, -H, 8.3f), -Y), on(V(22.3f, -H, 7.9f), -Y), on(V(-5.1f, H, 4.7f), Y), on(V(9.3f, H, 4.1f), Y), on(V(22.1f, H, 4.9f), Y), on(V(22.1f, H, 8.0f), Y), on(V(1.4f, H, 8.4f), Y)}, .30f, HEX, dark(.75f, Z), 23);
}
// The lamp: a bull's eye in a brass ring, a chimney, a bracket. The flame in it is a part of its own.
static void lamp_(Forge& f, const Parts& P, int flame) {
    auto r_ = [](V p) { return len(p.y - LAMP.y, p.z - LAMP.z); };
    auto can = [=](V p) { float r = r_(p), d = Bev(r - 1.40f, In(p.x, LAMP.x - 1.2f, LAMP.x + 2.0f), .16f); d = Us(d, Bev(len(p.x - LAMP.x - .4f, p.y - LAMP.y) - .52f, In(p.z, LAMP.z + .8f, LAMP.z + 2.05f), .05f), .22f); d = Us(d, Rnd(len(p.x - LAMP.x - .4f, p.y - LAMP.y) - .86f, In(p.z, LAMP.z + 2.0f, LAMP.z + 2.26f), .08f), .06f);
        for (float z : {1.55f, 1.78f}) d = max(d, .05f - len(len(p.x - LAMP.x - .4f, p.y - LAMP.y) - .52f, p.z - LAMP.z - z)); return max(d, -max(r - 1.10f, p.x - LAMP.x - .9f)); };
    f.add(P.body, "lamp_can", LAMP - V(1.8f, 1.8f, 1.8f), LAMP + V(2.5f, 1.8f, 2.7f), .024f, can).detail([=](V p) { return can(p) + dings(p, .016f, 1.4f); }).paint([=](const Spot& s, Matter& m) { japan(.62f)(s, m); soot(m, s, .6f * ramp(LAMP.z + 1.4f, LAMP.z + 2.3f, s.p.z)); if (r_(s.p) < 1.12f && s.p.x < LAMP.x + .95f) { m = matter(V(.09f, .13f, .10f), .35f); m.glow = .10f; } }).dense(1.3f).solid = false;
    auto ring = [=](V p) { float r = r_(p); return Bev(max(r - 1.50f, 1.02f - r), In(p.x, LAMP.x - 1.55f, LAMP.x - 1.05f), .10f); }; f.add(P.body, "lamp_ring", LAMP - V(1.9f, 1.8f, 1.8f), LAMP + V(-.7f, 1.8f, 1.8f), .022f, ring).detail([=](V p) { float t = std::atan2(p.y - LAMP.y, p.z - LAMP.z); return ring(p) + .025f * sat((r_(p) - 1.44f) * 30) * (1 - weave(t * 30 / (2 * PI))) + dings(p, .008f); }).paint(brass(.86f, .10f)).dense(1.5f).solid = false;
    auto lens = [=](V p) { V q = p - V(LAMP.x + .55f, LAMP.y, LAMP.z); return max(max(len(q) - 2.28f, 2.10f - len(q)), max(r_(p) - 1.06f, p.x - LAMP.x - .6f)); };
    f.add(P.glass, "bulls_eye", LAMP - V(2.1f, 1.3f, 1.3f), LAMP + V(-.6f, 1.3f, 1.3f), .022f, lens).glass().dense(1.5f).paint([=](const Spot& s, Matter& m) { m = glass(s, V(.016f, .105f, .040f)); float r = r_(s.p); m.high += .012f * weave(r / .30f); lay(m, matter(V(.02f, .03f, .02f), .7f), ramp(.88f, 1.04f, r) * .7f); m.mask *= .75f; });
    auto fire = [=](V p) { V q = p - V(LAMP.x + .15f, LAMP.y, LAMP.z); return min(Rnd(r_(p) - .92f, In(p.x, LAMP.x + .42f, LAMP.x + .62f), .05f), len(q * V(1, 1, .72f)) - .40f); };
    f.add(flame, "flame", LAMP - V(.6f, 1.2f, 1.2f), LAMP + V(.9f, 1.2f, 1.2f), .024f, fire).paint([=](const Spot& s, Matter& m) { m = matter(V(.05f, .20f, .10f), .5f); float r = r_(s.p); m.glow = sat(1.05f - .55f * r + .10f * cloud(s.p * 3, 3, 813)); }).dense(.9f);
    auto arm = [](V p) { return min(Us(Bev(Rect(p.x - LAMP.x - .3f, p.z - 9.0f, .85f, .95f) - .1f, In(p.y, -H - .22f, -H + .1f), .05f), Taper(p, V(LAMP.x + .3f, -H - .1f, 9.0f), V(LAMP.x + .3f, LAMP.y + .35f, LAMP.z - 1.15f), .46f, .36f), .3f), 9.f); }; f.add(P.body, "lamp_arm", V(LAMP.x - 1, LAMP.y - .5f, 7.7f), V(LAMP.x + 1.6f, -1.3f, 10.3f), .025f, arm).paint(japan(.7f)).solid = false;
    screws(f, P.body, "lamp_screws", {on(V(LAMP.x - .28f, -H - .22f, 8.45f), -Y), on(V(LAMP.x + .88f, -H - .22f, 8.45f), -Y)}, .17f, CHEESE, brass(.8f), 71);
}
// The lever of the box, and what it runs in.
static float polar(V p, float& a) { float u = HUB.x - p.x, v = HUB.z - p.z; a = std::atan2(v, u); return len(u, v); }                  // 0 back towards the hand, growing downwards
static float handle(V p) { float d = Taper(p, V(34.0f, 0, 2.50f), V(28.5f, 0, 2.36f), .98f, 1.26f); d = Us(d, Taper(p, V(28.5f, 0, 2.36f), V(23.6f, 0, 2.30f), 1.26f, 1.02f), .3f); return Us(d, len(p - V(22.9f, 0, 2.28f)) - 1.36f, .35f); }
static float shank(V p) {
    float t = ramp(47, 33.4f, p.x), z = mix(HUB.z, 2.50f, t), d = Bev(Box2(p.y, p.z - z, mix(.92f, .70f, t), mix(.98f, .74f, t), .14f), In(p.x, 33.4f, 47.6f), .10f); d = Us(d, RodY(p, HUB.x, HUB.z, 1.42f, -.92f, .92f, .12f), .4f);
    return Us(d, Bev(len(p.y, p.z - 2.5f) - 1.16f, In(p.x, 33.2f, 34.3f), .12f), .12f);
}
static void lever_(Forge& f, int lev) {
    Ink no = mark(V(39.0f, -.86f, 2.72f), -X, Z, .06f); no->text("14", 0, -.40f, .80f, 1).press();
    f.add(lev, "shank", V(32.8f, -1.4f, 1.0f), V(49.4f, 1.4f, 4.9f), .028f, shank).detail([](V p) { return shank(p) + dings(p, .016f, 1.4f); }).paint([](const Spot& s, Matter& m) {
        // the colour says what it is: a red lever stops trains. Two white bands say that another box has a word in it.
        float x = s.p.x; m = raw_steel(s, X, .38f); if (x > 34.6f && x < 45.4f) { Matter r = red(s, .66f); if (std::fabs(x - 43.4f) < .55f) r = enamel(s, V(.42f, .40f, .34f), .62f, V(.10f, .06f, .04f), .4f); lay(m, r, 1); } street(s, m, .9f); }).dense(1.05f).solid = false;
    auto plate = [](V p) { float r = len((p.x - 39.0f) / 1.55f, (p.z - 2.72f) / .74f); return Bev((r - 1) * .74f, In(p.y, -.92f, -.60f), .04f); }; f.add(lev, "number", V(37.2f, -1.2f, 1.8f), V(40.8f, -.5f, 3.7f), .02f, plate).detail([=](V p) { return cut_in(plate(p), (*no)(p), .022f) + dings(p, .008f); }).paint([=](const Spot& s, Matter& m) { brass(.8f, .1f)(s, m); ink(m, s, (*no)(s.p) + .01f, V(.02f, .018f, .016f), .92f); }).dense(1.6f).solid = false;
    f.add(lev, "handle", V(21.2f, -1.7f, .7f), V(35.4f, 1.7f, 3.9f), .03f, handle).detail([](V p) { return handle(p) + dings(p, .008f); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .06f); m.rough = mix(m.rough, .22f, .55f); smear(m, s, .7f); grime(m, s, .35f, .6f); if (s.p.x < 24.1f) { Matter b = bronze(s, .9f, .05f); lay(m, b, ramp(24.1f, 23.9f, s.p.x)); } street(s, m, .55f); }).dense(1.0f);
    // the catch under it: squeezed against the handle it lifts the dog out of the notch
    auto line = std::make_shared<vector<V>>(xz({{25.2f, .62f}, {26.4f, .28f}, {29.5f, .22f}, {32.6f, .48f}, {34.4f, 1.02f}, {35.4f, 1.25f}}, 8)); auto catch_ = [=](V p) { return Curve(V(p.x, p.y * .52f, p.z), *line, .20f); };
    f.add(lev, "catch", V(24.6f, -.8f, -.2f), V(36.0f, .8f, 1.8f), .022f, catch_).paint(bare(.12f)).loose(.006f);
    auto rod = [](V p) { return min(Rod(p, V(35.0f, 0, 1.25f), V(43.0f, 0, 1.38f), .16f, .03f), min(Bev(len(p.y, p.z - 1.36f) - .34f, In(p.x, 36.1f, 36.6f), .05f), Bev(len(p.y, p.z - 1.38f) - .34f, In(p.x, 41.1f, 41.6f), .05f))); }; f.add(lev, "catch_rod", V(34.6f, -.6f, .8f), V(43.4f, .6f, 1.9f), .02f, rod).paint(bare(.25f)).solid = false;
    const Pose coil = aim(V(36.7f, 0, 1.36f), X, Z); f.add(lev, "catch_spring", V(36.4f, -.6f, .8f), V(41.4f, .6f, 2.0f), .02f, [=](V p) { return Helix(coil.in(p), .31f, .062f, .36f, 12) * .8f; }).paint(dark(.8f)).loose(.006f).solid = false;
    auto dog = [](V p) { return Us(Bev(Rect(p.x - 43.25f, p.z - 1.55f, .34f, .52f) - .06f, std::fabs(p.y) - 1.62f, .05f), Bev(Rect(p.x - 43.25f, p.z - 2.1f, .5f, .5f), std::fabs(p.y) - .72f, .06f), .15f); }; f.add(lev, "dog", V(42.4f, -1.9f, .6f), V(44.1f, 1.9f, 2.9f), .024f, dog).paint(bare(.2f, Z)).solid = false;
    screws(f, lev, "hub_nut", {on(V(HUB.x, -.92f, HUB.z), -Y)}, .62f, HEX, brass(.8f), 81);
}
static void quadrant(Forge& f, const Parts& P) {
    // Two cheeks hang from the barrel. On their rim the lever has worn a bright way.
    auto cheek = [](V p) {
        float a, r = polar(p, a), w = std::fabs(p.y), band = max(std::fabs(r - ARC) - .46f, max(-.42f - a, a - 1.10f) * ARC), d = band; d = Us(d, r - 1.55f, .3f);
        for (float g : {-.36f, 1.04f}) { V q(HUB.x - 2.6f * std::cos(g), 0, HUB.z - 2.6f * std::sin(g)), n(std::sin(g), 0, -std::cos(g)); float along = std::fabs((p.x - q.x) * -std::cos(g) + (p.z - q.z) * -std::sin(g)) - 1.8f, off = std::fabs(dot(p - q, V(n.x, 0, n.z))) - .42f; d = Us(d, max(along, off), .25f); }
        d = Us(d, Rect(p.x - HUB.x + .3f, p.z - 4.5f, 1.55f, 1.6f) - .2f, .35f); for (float g : {.36f, 1.02f}) { V c(HUB.x - (ARC + .42f) * std::cos(g), 0, HUB.z - (ARC + .42f) * std::sin(g)); d = max(d, .44f - len(p.x - c.x, p.z - c.z)); }
        return Bev(d, std::fabs(w - 1.24f) - .15f, .04f); };
    auto hanger = [](V p) { float d = Bev(max(ringed(p) - 1.72f, 1.08f - ringed(p)), In(p.x, 45.0f, 49.6f), .10f); return Us(d, Bev(Rect(p.x - HUB.x + .3f, p.z - 5.0f, 1.7f, 1.1f) - .1f, std::fabs(p.y) - 1.39f, .08f), .3f); };
    f.add(P.body, "cheeks", V(41.6f, -1.7f, -1.8f), V(50.0f, 1.7f, 6.9f), .028f, cheek).detail([=](V p) { return cheek(p) + dings(p, .012f); }).paint([](const Spot& s, Matter& m) { japan(.60f)(s, m); float a, r = polar(s.p, a); float w = ramp(.34f, .10f, std::fabs(r - ARC)) * ramp(-.1f, .2f, a); lay(m, raw_steel(s, X, .15f), w * .85f); }).dense(1.0f).solid = false;
    f.add(P.body, "hanger", V(44.5f, -2.0f, 3.4f), V(50.1f, 2.0f, 8.4f), .03f, [=](V p) { return max(hanger(p), -max(std::fabs(p.y) - 1.09f, p.z - 5.1f)); }).detail([=](V p) { return max(hanger(p), -max(std::fabs(p.y) - 1.09f, p.z - 5.1f)) + dings(p, .012f); }).paint(japan(.7f)).solid = false;
    screws(f, P.body, "hub_pin", {on(V(HUB.x, -1.39f, HUB.z), -Y), on(V(HUB.x, 1.39f, HUB.z), Y)}, .52f, HEX, dark(.8f, Z), 91); screws(f, P.body, "cheek_pins", {on(V(HUB.x + .9f, -1.39f, 5.2f), -Y), on(V(HUB.x - 1.5f, -1.39f, 5.2f), -Y), on(V(HUB.x + .9f, 1.39f, 5.2f), Y), on(V(HUB.x - 1.5f, 1.39f, 5.2f), Y)}, .24f, RIVET, dark(.8f, Z), 92);
    // the signal wire on the right: from the lever over a wheel to the bolt
    const V w0(43.4f, 1.92f, 4.55f); auto wheel = [=](V p) { float r = len(p.x - w0.x, p.z - w0.z), y = std::fabs(p.y - w0.y), d = Bev(r - .98f, y - .22f, .05f); d = max(d, .17f - len(r - 1.02f, y)); float t = std::atan2(p.z - w0.z, p.x - w0.x) * 5 / (2 * PI), g = std::fabs(t - std::round(t)) * 2 * PI / 5 * r; d = Cut(d, max(max(r - .70f, .34f - r), .13f - g), .02f); return min(d, RodY(p, w0.x, w0.z, .24f, 1.3f, 2.32f, .05f)); };
    f.add(P.body, "wire_wheel", w0 - V(1.4f, .8f, 1.4f), w0 + V(1.4f, .7f, 1.4f), .02f, wheel).paint(brass(.85f, .1f)).dense(1.3f).solid = false;
    auto w = std::make_shared<Cord>(vector<V>{V(23.0f, 1.72f, 5.45f), V(26, 1.88f, 5.50f), V(34, 1.93f, 5.52f), V(43.2f, 1.93f, 5.53f), V(44.1f, 1.93f, 5.25f), V(44.4f, 1.90f, 4.6f), V(44.9f, 1.6f, 3.9f), V(46.0f, 1.45f, 3.4f)}, .11f, 10);
    f.add(P.body, "wire", w->lo, w->hi, .03f, [=](V p) { return max((*w)(p), w->ends(p)); }).tube(w->c, V(0, 1, .1f)).loose(.006f).detail([=](V p) { float a, t, d = (*w)(p, &a, &t); return d > .2f ? d : d - .022f * weave(a / .30f + t * 3 / (2 * PI)); }).paint(bare(.45f));
    auto eye = [](V p) { return min(Bev(max(len(p.y - 1.93f, p.z - 5.52f) - .26f, .10f - len(p.y - 1.93f, p.z - 5.52f)), std::fabs(p.x - 33.6f) - .16f, .04f), Rod(p, V(33.6f, 1.0f, 6.1f), V(33.6f, 1.78f, 5.62f), .10f, .02f)); }; f.add(P.body, "wire_eye", V(33.2f, .8f, 5.0f), V(34.0f, 2.4f, 6.4f), .018f, eye).paint(brass(.8f)).solid = false;
}
static void front(Forge& f, const Parts& P, int arm) {
    plain_barrel(f, P.body, 23.1f, 63.4f, 1.12f, [](float x) { return .5f * hump(x, 63, 5); });
    // walnut over the barrel, and two bands
    auto wood = [](V p) { float d = Rnd(max(len(p.y, (p.z - B - .15f) * .96f) - 1.86f, B - .55f - p.z), In(p.x, 23.6f, 43.9f), .28f); return Ds(d, ringed(p) - 1.16f, .05f); };
    f.add(P.body, "hand_guard", V(23.0f, -2.3f, 5.4f), V(44.5f, 2.3f, 8.9f), .04f, wood).detail([=](V p) { float g = 9; for (float y : {-1.05f, 0.f, 1.05f}) g = min(g, Cap(V(p.x, p.y - y, 0), V(26.6f, 0, 0), V(40.8f, 0, 0), .13f)); return Ds(wood(p), max(g, B + .9f - p.z), .06f) + dings(p, .018f, 1.4f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, X, .62f); m.col = m.col * V(.92f, .84f, .76f); polish(m, s, V(30, -1, 8), 5, .7f); street(s, m, .85f); }).loose(.007f).dense(.8f);
    auto band = [](V p) { float d = 9; for (float x : {24.6f, 42.8f}) { float o = max(len(p.y, (p.z - B - .15f) * .96f) - 1.98f, B - .62f - p.z); d = min(d, Bev(max(o, -(o + .16f)), std::fabs(p.x - x) - .50f, .04f)); } return max(d, 1.14f - ringed(p)); }; f.add(P.body, "bands", V(23.8f, -2.4f, 5.3f), V(43.6f, 2.4f, 9.0f), .026f, band).paint(brass(.78f, .14f)).loose(.006f).solid = false;
    // the copper chimney. What burns green in it has eaten the slots wider than they were cut
    auto chim = [](V p) { float r = ringed(p), t = std::atan2(p.y, p.z - B), x = p.x, o = 1.74f + .10f * std::exp(-sq_((x - 63.6f) / .9f)) + .42f * sq_(sat((x - 72.6f) / 2.6f)), d = Bev(max(r - o, 1.20f - r), In(x, 62.3f, END), .08f);
        for (float a : {62.9f, 64.3f, 72.9f}) d = min(d, len(r - o, x - a) - .10f); float k = t * 7 / (2 * PI) + .5f, w = (k - std::round(k)) * 2 * PI / 7 * r; int row = int(std::floor((x - 64.9f) / 2.55f)); if (row >= 0 && row < 3) { if (row & 1) { k += .5f; w = (k - std::round(k)) * 2 * PI / 7 * r; } float c = 66.15f + row * 2.55f; d = Cut(d, Rect(w, x - c, .22f, .86f) - .14f, .05f); } return d; };
    f.add(P.body, "chimney", V(61.9f, -2.5f, B - 2.5f), V(END + .4f, 2.5f, B + 2.5f), .026f, chim).tube({V(61.8f, 0, B), V(END + .5f, 0, B)}).detail([=](V p) { return chim(p) + dings(p, .018f, 1.5f); }).paint([](const Spot& s, Matter& m) { m = copper(s, .50f); float h = hump(s.p.x, 69, 4.5f), v = cloud(s.p * .9f, 4, 814); m.col = mix(m.col, tint(.42f + .3f * h), .30f * h); lay(m, matter(V(.055f, .20f, .150f), .88f), ramp(.18f, .52f, v + .35f * s.sky - .4f * h) * .55f); soot(m, s, .35f * ramp(71, END, s.p.x)); m.heat = .5f + .5f * h; street(s, m, .7f); }).dense(1.1f).solid = false;
    auto liner = [](V p) { return Bev(max(ringed(p) - 1.02f, .60f - ringed(p)), In(p.x, 62.6f, END - .5f), .05f); }; f.add(P.body, "liner", V(62.2f, -1.4f, B - 1.4f), V(END, 1.4f, B + 1.4f), .03f, liner).tube({V(62.0f, 0, B), V(END, 0, B)}).paint([](const Spot& s, Matter& m) { m = hot_steel(s, .55f, X); soot(m, s, .5f); m.heat = 1; }).dense(.6f).solid = false;
    // the signal: a mast in a hoop. Its tip is what one aims with
    auto hoop = [](V p) { V q = p - V(MAST, 0, EYE); float e = len(q.y, q.z), d = Bev(max(e - 2.36f, 2.12f - e), std::fabs(q.x) - .36f, .05f); float foot = Bev(max(ringed(p) - 1.66f, 1.08f - ringed(p)), In(p.x, MAST - 1.5f, MAST + 1.5f), .10f); d = Us(d, Bev(Rect(q.x, q.y, .42f, mix(.62f, .40f, sat((p.z - B - 1.4f) / 3))) - .06f, In(p.z, B + 1.3f, EYE - 2.2f), .05f), .22f); d = Us(d, foot, .3f);
        return min(d, min(Taper(p, V(MAST, 0, EYE - 2.2f), V(MAST, 0, EYE - .12f), .135f, .085f), len(p - V(MAST, 0, EYE)) - .155f)); };
    f.add(P.body, "signal_mast", V(MAST - 1.9f, -2.7f, 4.4f), V(MAST + 1.9f, 2.7f, EYE + 2.7f), .024f, hoop).detail([=](V p) { return hoop(p) + dings(p, .008f); }).paint([](const Spot& s, Matter& m) { japan(.66f)(s, m); if (len(s.p - V(MAST, 0, EYE)) < .24f) m = matter(V(.62f, .58f, .46f), .42f); }).dense(1.1f).solid = false;
    const V PIV(MAST - .22f, 0, EYE - .92f); auto blade = [=](V p) { V q = p - PIV; float d = Bev(Rect(q.y + 1.0f, q.z, .84f, .235f), std::fabs(q.x) - .055f, .015f); d = Us(d, Bev(len(q.y, q.z) - .21f, std::fabs(q.x) - .10f, .02f), .05f); return Us(d, Bev(max(len(q.y - .47f, q.z) - .30f, .20f - len(q.y - .47f, q.z)), std::fabs(q.x) - .06f, .015f), .04f); };
    f.add(arm, "arm", PIV - V(.4f, 2.1f, .6f), PIV + V(.4f, 1.1f, .6f), .014f, blade).paint([=](const Spot& s, Matter& m) { m = red(s, .30f); float y = s.p.y - PIV.y; if (std::fabs(y + 1.44f) < .13f) m = enamel(s, V(.52f, .50f, .44f), .3f, V(.1f, .06f, .04f), .4f); if (y > -.16f) m = matter(V(.025f, .025f, .025f), .6f); }).dense(1.8f).solid = false;
    f.add(arm, "spectacle", PIV + V(-.3f, .1f, -.4f), PIV + V(.3f, .9f, .4f), .014f, [=](V p) { V q = p - PIV; return Bev(len(q.y - .47f, q.z) - .215f, std::fabs(q.x) - .03f, .01f); }).paint([](const Spot& s, Matter& m) { m = matter(V(.05f, .30f, .12f), .3f); m.glow = .8f; }).dense(1.6f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("vigil", argc, argv); sooty = {{END, 3.0f, .8f}, {13.6f, 3.4f, .4f, 5.6f, 8}}; green = {{70, 5, .55f}, {13, 2.2f, .25f}, {24, 1.6f, .2f}}; HELD[1] = V(28, 0, 1.8f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.45f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    int lev = f.part("lever", turn(HUB, 0), Y, 0, -38), arm = f.part("signal", turn(V(MAST - .22f, 0, EYE - .92f), 0), X, 0, 47), flame = f.part("lamp");
    receiver(f, P); lamp_(f, P, flame); lever_(f, lev); quadrant(f, P); front(f, P, arm);
    housing_(f, P.body, steel(.75f), 31); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, brass(.72f, .14f)); lever(f, P.selector, H, brass(.8f, .2f)); witness_glass(f, W, P.body, P.witness, P.glass, GREEN, .66f); ring_sight(f, P.body, 8.4f, EYE, TOP - .02f, japan(.7f)); side_bolt(f, P.bolt, 1.20f, brass(.85f, .1f));
    stick(f, P.mag, 2.42f, 1.32f, -5.4f, .5f, [](const Spot& s, Matter& m) { japan(.74f)(s, m); }, brass(.8f, .05f), "8", 2);
    auto line = soft({{-5.4f, 5.6f}, {-9, 5.2f}, {-13, 5.9f}, {-19, 7.0f}, {-27.6f, 7.3f}, {-28.8f, 6.4f}, {-28.7f, 1.0f}, {-28.6f, -4.6f}, {-27.4f, -5.6f}, {-21, -3.6f}, {-14, -.8f}, {-8.6f, 1.2f}, {-5.4f, 1.8f}}, 6);
    wooden_stock(f, P.body, line, 1.62f, 2.10f, -28.4f, brass(.74f, .2f), [](const Spot& s, Matter& m) { m.col = m.col * V(.90f, .80f, .70f); }); Fn wood = stock_form(line, 1.62f, 2.10f, -28.4f);
    wrap(f, P.body, "cheek", wood, V(-24.8f, -3.1f, -6.0f), V(-13.2f, 3.1f, 9.0f), 2.0f, -23.6f, -14.8f, 2.1f, .14f, hide(V(.095f, .040f, .020f), .6f), twine(), 9);
    auto shoe = [](V p) { return Bev(Rnd(Rect(p.z - 3.7f, p.y, 2.0f, 1.70f) - .1f, In(p.x, -7.5f, -5.5f), .10f), -9.f, .1f); }; f.add(P.body, "tang", V(-7.9f, -2.2f, 1.2f), V(-5.2f, 2.2f, 6.3f), .03f, shoe).paint(japan(.8f)).dense(.8f); loop(f, P.body, "sling_loop", V(-24.0f, 0, -5.6f), bare(.5f, Z));
    notes(f, END, 8.4f, EYE); f.shots.push_back({"signal", V(MAST - 17, -7, 17), V(MAST, 0, 12.2f), 28}); f.shots.push_back({"lamp", V(-14, -14, 19), LAMP, 26}); f.shots.push_back({"quadrant", V(34, -28, 4), V(45, 0, 2.6f), 34}); f.shots.push_back({"wire", V(30, 30, 14), V(36, 0, 5), 44}); return f.run();
}
