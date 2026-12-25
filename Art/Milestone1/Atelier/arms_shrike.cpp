// RIPSAW-9. It was a sewing machine, and it still stitches: a japanned iron arm with what is left of its gold leaf, the handwheel that turned
// the shaft, the take-up lever that jumps with every round, the iron of the treadle against the shoulder. Nothing else in there fires this fast.
//   forge.sh arms_shrike [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float TOP = 8.95f; static const V S0(-5.95f, 0, 6.35f), S1(-.2f, 0, 10.05f); static const Slope W(S0, S1, .55f, 6.3f);
static const V HUB(-3.1f, -4.35f, 7.75f); static const float WR = 2.10f;                               // the handwheel, and how large it is
static const V LIFT(21.0f, -2.42f, 7.0f);                                                              // the take-up lever
static float wide(float x) { return 2.04f - .22f * hump(x, 9.5f, 5) + .08f * hump(x, 20, 3); }          // half the width of the arm: it has a waist

static float iron_arm(V p) {  // one casting: a pillar, an arm, a head
    static const auto side = soft({{-6.1f, 3.9f}, {-6.25f, 6.0f}, {-4.6f, 7.9f}, {-1.2f, 9.15f}, {3.4f, 9.25f}, {8.4f, 8.80f}, {13.6f, 8.72f}, {17.6f, 9.30f}, {21.2f, 9.30f}, {23.1f, 7.9f}, {23.35f, 5.4f}, {22.2f, 3.6f}, {18, 3.22f}, {10, 3.32f}, {2, 3.42f}, {-4.2f, 3.40f}}, 6);
    static const vector<V> back = {V(-6.2f, 4.2f, 0), V(-6.2f, 6.0f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.7f, S1.z, 0), V(3.4f, 9.0f, 0), V(3.4f, 4.2f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, *side), y - wide(p.x), 1.15f), h = Rnd(Poly2(p.x, p.z, back), y - 1.66f, .22f); h = max(h, (y - 1.66f + s + .40f) * .70711f); d = Us(d, h, .55f);
    // the arm that carries the shaft of the wheel
    d = Us(d, Taper(p, V(1.9f, -1.5f, 7.1f), V(1.9f, HUB.y, HUB.z), .95f, .82f), .55f); d = Us(d, RodX(p, HUB.y, HUB.z, .92f, -.35f, 4.3f, .16f), .30f);
    d = W.bed(d, p); d = ports(d, p); d = Cut(d, max(std::fabs(p.x - LIFT.x) - .24f, max(In(p.z, 4.9f, 9.9f), p.y + 1.85f)), .05f);   // the slot the lever runs in
    return Ds(d, max(len(p.x - 9.6f, (p.z - 6.35f) * 1.30f) - 1.92f, -(p.y + wide(9.6f) - .04f)), .03f);                       // a flat for the badge
}
static float well(V p) { float y = std::fabs(p.y), x = p.x - 16.6f, d = Rnd(Rnd(std::fabs(x) - 2.95f, y - 1.72f, .45f), In(p.z, -.7f, 3.8f), .18f); d = Us(d, Rnd(Rnd(std::fabs(x) - 3.15f, y - 1.92f, .55f), In(p.z, -.75f, -.05f), .16f), .12f); return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.16f, 1.26f) - .05f), .14f * sat(.3f - p.z) + .02f); }

static Matter japan(const Spot& s, float worn) { Matter m = enamel(s, V(.0105f, .0100f, .0105f), worn, V(.050f, .034f, .026f), .17f); float hair = ramp(.60f, .9f, cloud(V(s.p.x * .6f, s.p.y * 2, s.p.z * 2), 4, 911)); m.rough += .10f * hair; return m; }
static Coat black(float worn = .46f) { return [=](const Spot& s, Matter& m) { m = japan(s, worn); street(s, m, .85f); }; }
static Coat nickel(float worn = .5f, V dir = X) {  // plated a hundred years ago: bright, yellowish, blind where the brass comes through
    return [=](const Spot& s, Matter& m) { m = raw_steel(s, dir, .06f); m.col = m.col * V(1.02f, .95f, .82f); float gone = ramp(.35f, .8f, rubbed(s, 1.1f * worn) + .30f * cloud(s.p * 2.1f, 4, 921)); lay(m, bronze(s, .85f, .1f), gone * .8f); float spots = specks(s, .16f, .30f * worn, 922); lay(m, matter(V(.045f, .034f, .024f), .8f), spots * .8f); street(s, m, .7f); };
}

static void casting(Forge& f, const Parts& P) {
    Ink big = mark(V(9.0f, -2.02f, 4.30f), -X, Z, .070f), left = mark(V(14.1f, -2.0f, 5.2f), -X, Z, .050f), right = mark(V(3.6f, 2.02f, 6.4f), X, Z, .052f), rear = mark(V(-3.2f, -2.0f, 4.9f), -X, Z, .046f), band = mark(V(8.0f, 0, 8.86f), Y, X, .040f), sf = mark(V(-1.6f, -1.98f, 5.55f), -X, Z, .055f), scale = witness_scale(W);
    big->text("RIPSAW 9", 0, -.02f, .66f, 1).press(); scrolls(*left, 0, 0, 1.02f, 1); left->press(); scrolls(*rear, .2f, -.35f, .62f, -1); rear->press(); scrolls(*right, 0, .62f, 1.35f, 1); scrolls(*right, 0, -1.30f, 1.15f, -1); scrolls(*right, 14.6f, -.2f, .95f, 1); right->press(); scrolls(*band, 0, 0, .01f, 1); band->line({{-1.05f, -6.2f}, {-1.05f, 9}}).line({{1.05f, -6.2f}, {1.05f, 9}}).line({{-.92f, -6.2f}, {-.92f, 9}}).line({{.92f, -6.2f}, {.92f, 9}}).press(); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    f.add(P.body, "arm", V(-6.8f, -5.6f, 2.8f), V(24, 2.5f, 10.5f), .03f, iron_arm).detail([=](V p) { float d = iron_arm(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); return d + dings(p, .010f) + .35f * cast_skin(p); }).paint([=](const Spot& s, Matter& m) {
        m = japan(s, .40f); if (s.g.y < -.35f) { leaf(m, s, (*big)(s.p), 1.0f); leaf(m, s, (*left)(s.p), .92f); leaf(m, s, (*rear)(s.p), .80f); } if (s.g.y > .35f) leaf(m, s, (*right)(s.p), .90f); if (s.g.z > .4f && s.p.x > 1.8f) leaf(m, s, (*band)(s.p), .74f);
        street(s, m, .75f); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); }).dense(1.25f);
    f.add(P.body, "well", V(12.8f, -2.4f, -1.1f), V(20.4f, 2.4f, 4.2f), .03f, well).detail([](V p) { return well(p) + dings(p, .010f); }).paint(black(.60f));
    // the maker's badge: a bird on a thorn
    vector<V> b = {V(.95f, -.58f, 0), V(.62f, -.20f, 0), V(.30f, .16f, 0), V(-.02f, .46f, 0), V(-.34f, .62f, 0), V(-.62f, .52f, 0), V(-.90f, .40f, 0), V(-.62f, .28f, 0), V(-.52f, .02f, 0), V(-.34f, -.22f, 0), V(.02f, -.32f, 0), V(.42f, -.42f, 0), V(.95f, -.58f, 0)}; Pen_ bird; for (auto& v : Spline(b, 5)) bird.push_back({v.x, v.y});
    Ink pet = mark(V(9.6f, -1.92f, 6.35f), -X, Z, .050f); pet->line(bird).ring(-.50f, .47f, .035f).line({{-.20f, -.26f}, {-.24f, -.56f}}).line({{.02f, -.30f}, {.02f, -.58f}}).line({{-1.05f, -.60f}, {-.3f, -.58f}, {.5f, -.66f}, {1.15f, -.60f}}).line({{-.62f, -.60f}, {-.72f, -.26f}}).line({{.62f, -.66f}, {.74f, -.92f}}).ring(0, 0, 1.36f).press();
    auto badge = [](V p) { return Bev((len((p.x - 9.6f) / 1.72f, (p.z - 6.35f) / 1.32f) - 1) * 1.32f, In(p.y, -2.02f, -1.6f), .05f); }; f.add(P.body, "badge", V(7.6f, -2.2f, 4.8f), V(11.6f, -1.5f, 7.9f), .02f, badge).detail([=](V p) { return raise(badge(p) + .015f, (*pet)(p), .035f); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .85f, .25f); street(s, m, .9f); }).dense(1.6f);
    screws(f, P.body, "badge_pins", {on(V(8.12f, -2.02f, 6.35f), -Y), on(V(11.08f, -2.02f, 6.35f), -Y)}, .13f, ROUND, cast(.9f, .2f), 61, false);
}
static void head_(Forge& f, const Parts& P, int lift) {
    // the face plate in front, engraved by somebody who had time
    auto plate = [](V p) { float d = Rect(p.x - 18.55f, p.z - 6.45f, 1.05f, 1.75f) - .30f; return Bev(d, In(p.y, -2.30f, -1.85f), .06f); }; Ink deco = mark(V(18.55f, -2.30f, 6.45f), -X, Z, .030f); deco->frame(-1.12f, -1.82f, 1.12f, 1.82f); for (float y : {-.95f, .95f}) { deco->line(curl(-.42f, y, 0, .52f, .06f, 1.2f, 1)).line(curl(.42f, y, 180, .52f, .06f, 1.2f, -1)); } deco->ring(0, 0, .26f).press();
    f.add(P.body, "face", V(16.8f, -2.5f, 4.1f), V(20.3f, -1.7f, 8.8f), .02f, plate).detail([=](V p) { return cut_in(plate(p), (*deco)(p), .016f) + dings(p, .006f); }).paint([=](const Spot& s, Matter& m) { nickel(.45f, Z)(s, m); ink(m, s, (*deco)(s.p) + .004f, V(.03f, .025f, .02f), .85f); }).dense(1.5f); screws(f, P.body, "face_screws", {on(V(17.62f, -2.30f, 8.02f), -Y), on(V(19.48f, -2.30f, 4.88f), -Y)}, .19f, CHEESE, nickel(.6f), 131, false);
    // two discs, a spring and a knurled nut: once they held a thread tight
    const V T(13.2f, -1.9f, 7.55f); auto disc = [=](V p) { V q = p - T; float r = len(q.x, q.z), d = 9; for (float y : {-.42f, -.66f}) { float bow = .10f * sq_(r / .9f) * (y < -.5f ? -1.f : 1.f); d = min(d, Bev(r - .94f, std::fabs(q.y - y - bow) - .055f, .02f)); } d = min(d, RodY(p, T.x, T.z, .17f, T.y - 1.95f, T.y + .3f, .03f)); return min(d, Bev(r - .52f, In(q.y, -.28f, .3f), .05f)); };
    f.add(P.body, "tension", T + V(-1.2f, -2.2f, -1.2f), T + V(1.2f, .5f, 1.2f), .018f, disc).paint(nickel(.35f, Y)).dense(1.4f).solid = false; Pose sp = aim(T + V(0, -.80f, 0), -Y, Z); f.add(P.body, "tension_spring", T + V(-.6f, -1.7f, -.6f), T + V(.6f, -.7f, .6f), .016f, [=](V p) { V q = sp.in(p); return max(Helix(q, .33f, .055f, .17f, 5), In(q.z, 0, .80f)); }).tube(helix_line(sp, .33f, .17f, 4.7f, 12)).paint(nickel(.3f)).solid = false;
    auto nut = [=](V p) { V q = p - T; return Bev(len(q.x, q.z) - .46f, In(q.y, -1.98f, -1.56f), .05f); }; f.add(P.body, "tension_nut", T + V(-.7f, -2.2f, -.7f), T + V(.7f, -1.4f, .7f), .018f, nut).detail([=](V p) { V q = p - T; return nut(p) + .03f * sat((len(q.x, q.z) - .38f) * 30) * weave(std::atan2(q.x, q.z) * 20 / (2 * PI)); }).paint(nickel(.6f, Y)).dense(1.3f);
    // the lever that pulls the thread up again after every stitch
    auto hook = std::make_shared<vector<V>>(Spline({V(21.0f, -2.42f, 5.4f), V(21.0f, -2.42f, 7.6f), V(20.92f, -2.46f, 8.9f), V(20.55f, -2.50f, 9.70f), V(20.75f, -2.52f, 10.35f)}, 8)); auto lever_ = [=](V p) { float d = Curve(V(p.x, LIFT.y + (p.y - LIFT.y) * 1.4f, p.z), *hook, .20f); V q = p - V(20.95f, -2.52f, 10.72f); d = Us(d, len(len(q.x, q.z) - .36f, q.y) - .125f, .08f); return Us(d, RodY(p, 21.0f, 5.5f, .40f, -2.72f, -2.10f, .06f), .08f); };
    f.add(lift, "takeup", V(20.1f, -3.0f, 4.9f), V(21.8f, -1.9f, 11.4f), .02f, lever_).detail([=](V p) { return lever_(p) + dings(p, .005f); }).paint(nickel(.55f, Z)).dense(1.5f).loose(.005f);
}
static void wheel_(Forge& f, const Parts& P, int wheel) {
    auto w = [](V p) { V q = p - HUB; float r = len(q.y, q.z), a = std::atan2(q.z, q.y), d = len(r - WR + .24f, q.x) - .25f; d = Groove(d, r - WR - .02f + std::fabs(q.x) * .4f, .06f, .10f); float k = std::round(a * 5 / (2 * PI)) * 2 * PI / 5, bow = .38f * sat((r - .5f) / 1.4f), u = a - k - bow * .55f, t = u * r; d = Us(d, max(len(t, (q.x + .02f) * 1.15f) - mix(.24f, .15f, sat(r / WR)), r - WR + .2f), .10f); d = Us(d, Bev(r - .58f, In(q.x, -.62f, .75f), .08f), .12f); return d; };
    f.add(wheel, "handwheel", HUB - V(1.0f, WR + .3f, WR + .3f), HUB + V(1.0f, WR + .3f, WR + .3f), .025f, w).detail([=](V p) { return w(p) + dings(p, .010f); }).paint([](const Spot& s, Matter& m) { V q = s.p - HUB; float r = len(q.y, q.z); if (r > WR - .52f) nickel(.75f, V(0, -q.z, q.y))(s, m); else { m = japan(s, .5f); if (std::fabs(r - .82f) < .03f) leaf(m, s, -.02f, .7f); street(s, m, .7f); } }).dense(1.3f);
    auto knob = [](V p) { V q = p - HUB; return Bev(len(q.y, q.z) - .74f, In(q.x, -1.28f, -.58f), .10f); }; f.add(wheel, "clutch", HUB + V(-1.6f, -1, -1), HUB + V(-.4f, 1, 1), .02f, knob).detail([=](V p) { V q = p - HUB; float r = len(q.y, q.z); return Cut(knob(p) + .04f * sat((r - .64f) * 30) * weave(std::atan2(q.y, q.z) * 26 / (2 * PI)), max(Rect(q.y, q.z, .5f, .05f), -1.16f - q.x) * 1.f, .01f); }).paint(nickel(.6f)).dense(1.3f);
    f.add(wheel, "shaft", HUB + V(.4f, -.6f, -.6f), HUB + V(8.4f, .6f, .6f), .02f, [](V p) { V q = p - HUB; return Bev(len(q.y, q.z) - .33f, In(q.x, .6f, 7.95f), .04f); }).paint(bare(.25f)).loose(.006f); auto nut = [](V p) { V q = p - HUB; return Bev(Six(q.y, q.z, .52f), In(q.x, 7.52f, 7.98f), .05f); }; f.add(wheel, "shaft_nut", HUB + V(7.2f, -.8f, -.8f), HUB + V(8.4f, .8f, .8f), .02f, nut).paint(blue(.7f)); (void)P;
    screws(f, P.body, "oiler", {on(V(1.9f, HUB.y, HUB.z + .92f), Z, X), on(V(8.2f, 0, 8.74f), Z, X), on(V(18.2f, 0, 9.28f), Z, X)}, .27f, CHEESE, cast(.8f, .25f), 23);
}
static void front(Forge& f, const Parts& P) {
    plain_barrel(f, P.body, 21.8f, 41.2f, .86f, [](float x) { return .55f * hump(x, 34, 7); }); jacket(f, P.body, 22.9f, 36.4f, 1.66f, 7, 1.75f, .30f, blue(.70f), 33);
    auto nose = [](V p) { float r = ringed(p), x = p.x, d = Bev(r - 1.22f + .22f * ramp(41, 43.4f, x), In(x, 39.6f, 43.4f), .10f); for (int i = 0; i < 3; i++) d = Cut(d, max(std::fabs(x - 40.7f - i * .72f) - .15f, .35f - std::fabs(p.z - B) - .2f), .03f); return Cut(d, r - .50f - .20f * ramp(42.9f, 43.4f, x), .04f); };
    f.add(P.body, "nose", V(39, -1.6f, B - 1.6f), V(43.9f, 1.6f, B + 1.6f), .025f, nose).tube({V(38.9f, 0, B), V(43.9f, 0, B)}).paint([](const Spot& s, Matter& m) { m = blued(s, .85f); heated(m, s, .55f, .4f); m.heat = .6f; street(s, m); }).dense(1.2f).solid = false;
    auto fore = [](V p) { float t = ramp(22, 35, p.x), d = Rnd(Box2(p.y, p.z - 3.05f, 2.36f - .24f * t, 1.62f - .14f * t, 1.15f), In(p.x, 21.7f, 34.9f), .45f); d = Ds(d, ringed(p) - 1.74f, .06f); return Bev(d, p.z - 5.3f, .06f); }; f.add(P.body, "fore_end", V(21.2f, -2.9f, 1.0f), V(35.5f, 2.9f, 5.7f), .04f, fore).detail([=](V p) { float d = fore(p), g = sat(min(p.x - 23.0f, 33.6f - p.x) * 3) * ramp(4.6f, 4.2f, p.z); return d + .07f * ramp(.35f, .8f, weave(p.x / .62f)) * g + dings(p, .014f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, X, .62f); m.col = m.col * V(.40f, .34f, .32f); m.rough *= .82f; polish(m, s, V(28, s.p.y, 2.0f), 6, .6f); street(s, m, .75f); }).loose(.006f);
    auto yoke = [](V p) { float o = Us(ringed(p) - 1.90f, Rect(p.y, p.z - 3.2f, 1.55f, 1.0f) - .25f, .5f); return Bev(max(o, 1.60f - ringed(p)), std::fabs(p.x - 35.6f) - .52f, .05f); }; f.add(P.body, "yoke", V(34.8f, -2.4f, 1.6f), V(36.4f, 2.4f, 8.6f), .025f, yoke).paint(steel(.75f, Z)).solid = false; screws(f, P.body, "yoke_screws", {on(V(35.6f, -1.80f, 3.2f), -Y), on(V(35.6f, 1.80f, 3.2f), Y)}, .30f, CHEESE, blue(.6f), 71);
}
// The treadle: cast iron, open work, made to carry a foot all day.
static void treadle(Forge& f, const Parts& P) {
    static const auto rim = soft({{-6.0f, 6.5f}, {-10, 6.7f}, {-17, 7.5f}, {-25.8f, 8.0f}, {-28.1f, 7.4f}, {-28.5f, 4.6f}, {-28.4f, -.6f}, {-28.4f, -4.1f}, {-27.0f, -5.3f}, {-23.6f, -3.9f}, {-17, -.7f}, {-11, 1.9f}, {-6.0f, 2.9f}}, 7);
    static const auto hole = soft({{-9.2f, 4.0f}, {-9.6f, 5.4f}, {-13, 6.0f}, {-18, 6.55f}, {-25.4f, 6.95f}, {-27.1f, 6.2f}, {-27.3f, 2.4f}, {-27.2f, -2.9f}, {-26.4f, -3.9f}, {-23.2f, -2.5f}, {-17, .5f}, {-12, 2.7f}}, 7);
    vector<vector<V>> vine; auto bend = [&](float x, float z, float a0, float r0, float r1, float turns, float hand) { vector<V> l; int n = int(10 + 22 * turns); for (int i = 0; i <= n; i++) { float t = float(i) / n, a = (a0 + hand * turns * 360 * t) * PI / 180, r = mix(r0, r1, t * (2 - t)); l.push_back(V(x + r * std::cos(a), 0, z + r * std::sin(a))); } vine.push_back(l); };
    bend(-23.9f, 4.0f, -170, 2.95f, .45f, 1.45f, -1); bend(-24.4f, -.6f, 100, 2.55f, .40f, 1.35f, -1); bend(-18.3f, 3.6f, 10, 2.75f, .40f, 1.45f, 1); bend(-13.2f, 4.35f, 200, 1.62f, .30f, 1.2f, -1); vine.push_back(Spline({V(-26.9f, 0, 1.7f), V(-23.5f, 0, 1.35f), V(-20.6f, 0, .75f), V(-17.6f, 0, .55f)}, 6)); vine.push_back(Spline({V(-15.6f, 0, 6.2f), V(-15.5f, 0, 4.2f), V(-15.9f, 0, 2.3f), V(-16.2f, 0, 1.0f)}, 6)); auto lines = std::make_shared<vector<vector<V>>>(vine);
    auto iron = [=](V p) { float y = std::fabs(p.y), o = Poly2(p.x, p.z, *rim), i = Poly2(p.x, p.z, *hole), d = Rnd(max(o, -i), y - .62f, .30f); if (o < 1) for (auto& l : *lines) d = Us(d, max(Curve(V(p.x, p.y * 1.05f, p.z), l, .30f), o + .2f), .16f); return Us(d, Rnd(Rect(p.x + 7.2f, p.z - 4.7f, 1.0f, 1.55f) - .2f, y - 1.15f, .35f), .4f); };
    f.add(P.body, "treadle", V(-29.3f, -1.7f, -6.4f), V(-4.6f, 1.7f, 9.0f), .04f, iron).detail([=](V p) { return iron(p) + cast_skin(p) + dings(p, .016f); }).paint([=](const Spot& s, Matter& m) { m = japan(s, .72f); float r = ramp(.15f, .6f, hollow(s) + .35f * cloud(s.p * .9f, 4, 931)); lay(m, matter(mix(V(.075f, .030f, .014f), V(.16f, .070f, .030f), .5f + .5f * grit(s.p * 11, 932)), .9f), r * .55f); street(s, m, .9f); }).dense(.55f);
    // leather laced over the end of it
    auto pad = [](V p) { float d = Rnd(Rect(p.x + 28.75f, p.z - 1.55f, .72f, 5.65f) - .35f, std::fabs(p.y) - 1.55f, .75f); return d; }; f.add(P.body, "pad", V(-30.2f, -2, -5.0f), V(-27.2f, 2, 8.1f), .04f, pad).detail([=](V p) { float e = std::fabs(p.x + 28.05f) - .03f; return pad(p) + .05f * ramp(.05f, .0f, e) + .02f * cloud(p * 1.6f, 3, 941); }).paint(hide(V(.105f, .050f, .024f), .7f)).dense(.45f).loose(.008f);
    vector<Pose> lace; for (int i = 0; i < 9; i++) for (float s : {-1.f, 1.f}) lace.push_back(on(V(-28.10f, 1.55f * s, -3.3f + i * 1.22f), V(0, s, 0), Z)); auto st = std::make_shared<vector<Pose>>(lace); f.add(P.body, "lace", V(-28.8f, -1.9f, -4.2f), V(-27.4f, 1.9f, 7.4f), .022f, [=](V p) { float d = 9; for (auto& q : *st) { V a = q.in(p); d = min(d, len(max(std::fabs(a.y) - .34f, 0.f), len(a.x, a.z)) - .085f); } return d; }).paint(twine()).loose(.006f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("shrike", argc, argv); sooty = {{43, 1.8f, .8f}, {13.6f, 3.0f, .35f, 5.6f, 8}}; HELD[1] = V(28, -2, 2.4f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -2.02f, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    int wheel = f.part("wheel", turn(HUB, 0), X, 0, 46), lift = f.part("takeup", turn(LIFT, 0), Z, 1.15f);
    casting(f, P); housing_(f, P.body, steel(.75f), 31); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, nickel(.7f)); lever(f, P.selector, 2.02f, nickel(.7f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f);
    ring_sight(f, P.body, 6.0f, 12.2f, 8.90f, nickel(.6f, Z)); post(f, P.body, 33.8f, 12.2f, 1.72f, steel(.8f, Z)); head_(f, P, lift); wheel_(f, P, wheel); front(f, P); treadle(f, P);
    side_bolt(f, P.bolt, 1.22f, nickel(.5f)); stick(f, P.mag, 1.98f, 1.18f, -14.8f, 2.4f, [](const Spot& s, Matter& m) { m = japan(s, .62f); street(s, m, .85f); }, cast(.7f, .05f), "SHRIKE 28", 5);
    notes(f, 43.4f, 6.0f, 12.2f); f.shots.push_back({"wheel", V(-24, -15, 15), V(-1, -3, 7.4f), 44}); return f.run();
}
