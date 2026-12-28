// CINDER. The couriers' battle rifle: pressed steel and beech, limed white for a winter that never quite ended and rubbed dark again
// where it is carried. Linen round the wood, a handguard full of holes that has been hot too often.
//   forge.sh arms_cinder [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 2.24f, TOP = 8.7f, LID = 10.05f, GAS = 9.08f;                                // half the width, top of the box, top of its lid, height of the gas tube
static const V S0(-5.95f, 0, 6.35f), S1(.45f, 0, 10.35f); static const Slope W(S0, S1, .6f, 6.9f);

static float frame(V p) {
    static const vector<V> c = {V(-6.3f, 3.4f, 0), V(-6.3f, 6.0f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(1.3f, S1.z, 0), V(2.2f, TOP, 0), V(22.6f, TOP, 0), V(22.6f, 2.9f, 0), V(12.9f, 2.9f, 0), V(12.3f, 3.4f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, c), y - H, .15f); d = max(d, (y - H + s + .5f) * .70711f); d = W.bed(d, p); d = ports(d, p);
    d = Cut(d, max(Rect(p.x - 6.1f, p.z - 7.55f, 3.7f, .10f) - .30f, H - .15f + p.y), .10f);                // pressed in along the left side
    d = Us(d, Rnd(Rect(p.x - 17.1f, p.z - 5.05f, 3.35f, .95f) - .45f, y - H - .17f, .16f), .16f);           // pressed out round the magazine
    d = Ds(d, max(Rect(p.x - 17.1f, p.z - 5.05f, 2.2f, .02f) - .20f, H + .07f - y), .08f);
    return Groove(d, p.z - TOP + .32f, .06f, p.x > 2.4f ? .05f : -1);
}
static float lid(V p) {
    float y = std::fabs(p.y), k = clampf(std::round((p.x - 11.3f) / 2.2f), -3, 2), u = p.x - 11.3f - k * 2.2f; float d = Rnd(Rnd(y - 2.0f, p.z - LID, 1.10f), In(p.x, 2.15f, 22.8f), .12f);
    d = Us(d, Rnd(std::fabs(u) - .40f, Rnd(y - 2.10f, p.z - LID - .13f, 1.15f), .13f), .14f); d = max(d, TOP - .28f - p.z); return Cut(d, max(Rect(p.x - 20.9f, p.y, .8f, .30f) - .2f, LID - .10f - p.z), .04f);
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.65f, d = Bev(Rnd(std::fabs(x) - 3.75f, y - 1.82f, .35f), In(p.z, -.2f, 3.3f), .05f); d = min(d, Bev(Rnd(std::fabs(x) - 4.05f, y - 2.10f, .5f), In(p.z, -.2f, .60f), .12f)); for (float o : {-1.7f, 0.f, 1.7f}) d = Us(d, Rnd(std::fabs(x - o) - .20f, max(y - 1.95f, In(p.z, .7f, 2.7f)), .10f), .08f);
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 3.03f, 1.38f) - .05f), .16f * sat(.8f - p.z) + .02f);
}
static float brake(V p) {  // three pairs of windows; what comes out of them throws snow to both sides
    float r = ringed(p), y = std::fabs(p.y), z = p.z - B, d = Bev(r - mix(1.50f, 1.66f, ramp(63.5f, 65, p.x)), In(p.x, 62.9f, 70.6f), .12f); d = Us(d, Bev(Six(p.y, z, 1.52f), In(p.x, 62.9f, 64.2f), .10f), .05f);
    for (float x : {65.6f, 67.35f, 69.1f}) d = Cut(d, max(Rect(p.x - x - .30f * z * (p.x > 0), z, .36f, .82f) - .18f, .72f - y), .05f); for (float x : {65.6f, 67.35f, 69.1f}) d = Cut(d, max(len(p.x - x, p.y) - .16f, .6f - z), .03f);
    return Cut(d, r - .66f - .40f * ramp(69.9f, 70.6f, p.x), .04f);
}
static Coat winter(float much, float worn = .5f, V dir = X) { return with([=](const Spot& s) { Matter m = phosphate(s, worn, dir); whitewash(m, s, much, dir); return m; }, .9f); }

static void receiver(Forge& f, const Parts& P) {
    Ink big = mark(V(6.1f, -H, 5.85f), -X, Z, .12f), small = mark(V(6.1f, -H, 5.85f), -X, Z, .034f), no = mark(V(17.1f, -H - .17f, 5.05f), -X, Z, .05f), sf = mark(V(-1.6f, -H, 5.55f), -X, Z, .055f), scale = witness_scale(W);
    big->text("CINDER", 0, .12f, .98f, 1).press(); small->text("STATE ARSENAL 4   7.9", 0, -.68f, .25f, 1).press(); no->text("2207", 0, -.62f, .40f, 1).press(); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    f.add(P.body, "frame", V(-6.7f, -2.8f, 2.4f), V(23, 2.8f, 10.9f), .03f, frame).detail([=](V p) { float d = frame(p); d = cut_in(d, (*big)(p), .030f); d = cut_in(d, (*small)(p), .018f); d = cut_in(d, (*no)(p), .022f); d = cut_in(d, (*sf)(p), .02f); d = cut_in(d, (*scale)(p), .02f); return d + dings(p, .022f, 1.4f); })
        .paint([=](const Spot& s, Matter& m) { winter(.80f)(s, m); ink(m, s, (*big)(s.p) + .010f, V(.030f, .028f, .026f), .85f); ink(m, s, (*small)(s.p) + .006f, V(.032f, .030f, .028f), .8f); ink(m, s, (*no)(s.p) + .006f, V(.20f, .035f, .022f), .8f); ink(m, s, (*scale)(s.p) + .006f, V(.45f, .42f, .34f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.24f, .035f, .022f), .85f);
            polish(m, s, V(10, 2.3f, 7.6f), 2.6f, .5f); }).dense(1.15f);
    f.add(P.body, "lid", V(1.8f, -2.4f, 8.2f), V(23.2f, 2.4f, 10.5f), .03f, lid).detail([](V p) { return lid(p) + dings(p, .024f, 1.5f); }).paint(winter(.72f, .6f)).dense(1.1f);
    f.add(P.body, "lid_latch", V(1.2f, -.9f, 9.0f), V(3.2f, .9f, 11.0f), .02f, [](V p) { V q = p - V(2.15f, 0, 9.75f); return Bev(len(q.y, q.z) - .52f, In(q.x, -.45f, .35f), .07f); }).paint(bare(.4f, Y));
    f.add(P.body, "well", V(12.2f, -2.5f, -.6f), V(21.1f, 2.5f, 3.7f), .03f, well).detail([](V p) { return well(p) + dings(p, .014f); }).paint(winter(.42f, .75f, Z));
    screws(f, P.body, "frame_rivets", {on(V(-5.4f, -H, 4.6f), -Y), on(V(12.4f, -H, 4.1f), -Y), on(V(12.4f, -H, 7.9f), -Y), on(V(21.7f, -H, 7.9f), -Y), on(V(21.7f, -H, 3.9f), -Y), on(V(-5.4f, H, 4.6f), Y), on(V(5.6f, H, 5.3f), Y), on(V(21.7f, H, 3.9f), Y), on(V(21.7f, H, 7.9f), Y), on(V(1.5f, H, 5.3f), Y)}, .27f, RIVET, winter(.3f, .8f, Y), 23, false);
}
static void front(Forge& f, const Parts& P) {
    jacket(f, P.body, 23.3f, 44.2f, 1.98f, 8, 2.45f, .40f, winter(.55f, .7f), 41); plain_barrel(f, P.body, 23.5f, 63.4f, 1.02f, [](float x) { return .75f * hump(x, 50, 7) + .4f * hump(x, 63, 4); });
    f.add(P.body, "gas_tube", V(22.4f, -1, GAS - 1), V(46.4f, 1, GAS + 1), .03f, [](V p) { return Bev(len(p.y, p.z - GAS) - .60f, In(p.x, 22.7f, 46.0f), .04f); }).tube({V(22.4f, 0, GAS), V(46.4f, 0, GAS)}).paint([](const Spot& s, Matter& m) { m = blued(s, .7f); float h = ramp(33, 45, s.p.x + 2 * cloud(s.p * .5f, 3, 731)); heated(m, s, .2f + .5f * h, h * .7f); m.heat = h * .4f; street(s, m); }).dense(.8f);
    auto hoop = [](V p) { float d = 9, r = ringed(p), g = len(p.y, p.z - GAS); for (float x : {31.2f, 42.3f}) { float o = Us(r - 2.10f, g - .74f, .5f); d = min(d, Bev(max(o, -(o + .20f)), std::fabs(p.x - x) - .55f, .04f)); } return max(d, max(2.0f - r, -9.f)); };
    f.add(P.body, "hoops", V(30.3f, -2.6f, 3.9f), V(43.2f, 2.6f, 10.2f), .03f, hoop).paint(steel(.75f, Z)).solid = false;
    auto block = [](V p) { float r = ringed(p), g = len(p.y, p.z - GAS), d = Bev(Us(r - 1.48f, g - 1.02f, .9f), In(p.x, 45.3f, 48.6f), .12f); d = Us(d, Bev(Six(p.y, p.z - GAS, .66f), In(p.x, 48.2f, 50.1f), .08f), .06f); d = Us(d, Bev(Rect(p.x - 47, p.y, 1.1f, .42f), In(p.z, 3.9f, 5.4f), .10f), .2f); d = Cut(d, max(len(p.x - 47, p.z - 4.45f) - .24f, -9.f), .03f); return max(d, .97f - r); };
    f.add(P.body, "gas_block", V(44.9f, -1.9f, 3.5f), V(50.5f, 1.9f, 10.6f), .03f, block).detail([=](V p) { return block(p) + cast_skin(p) + dings(p, .012f); }).paint(steel(.65f)); loop(f, P.body, "sling_loop", V(47, -.60f, 3.75f), bare(.55f, Z));
    post(f, P.body, 57.6f, 14.6f, 1.02f, steel(.7f, Z)); f.add(P.body, "brake", V(62.5f, -2, B - 2), V(71, 2, B + 2), .025f, brake).tube({V(62.4f, 0, B), V(71, 0, B)}).detail([](V p) { return brake(p) + dings(p, .016f); }).paint([](const Spot& s, Matter& m) { m = phosphate(s, .8f); float h = ramp(64, 70, s.p.x + cloud(s.p * .9f, 3, 521)); heated(m, s, .25f + .45f * h, h * .55f); m.heat = h; street(s, m); }).dense(1.3f);
    // the wood under the hand, and what is wound round it
    auto fore = [](V p) { float y = std::fabs(p.y), t = ramp(28, 37, p.x), d = Rnd(Box2(p.y, p.z - 2.92f, 2.46f - .20f * t, 1.34f - .12f * t, 1.0f), In(p.x, 22.7f, 37.6f), .30f); d = Bev(d, p.z - 4.30f, .06f); (void)y; return Ds(d, len(p.y, p.z - B) - 2.14f, .08f); }; auto beech = [](const Spot& s, Matter& m) { m = walnut(s, X, .75f); m.col = mix(m.col, V(.30f, .20f, .11f), .35f); whitewash(m, s, .45f, X); polish(m, s, V(28, s.p.y, 2.0f), 6, .5f); street(s, m, .9f); };
    f.add(P.body, "fore_end", V(22.3f, -2.9f, 1.1f), V(38, 2.9f, 4.8f), .04f, fore).detail([=](V p) { return fore(p) + dings(p, .020f, 1.2f); }).paint(beech).loose(.006f);
    Fn both = [](V p) { return Box2(p.y, p.z - 5.0f, 2.44f, 3.42f, 1.95f); }; wrap(f, P.body, "linen", both, V(23.2f, -3.3f, .8f), V(34.4f, 3.3f, 9.2f), 5.0f, 24.0f, 33.6f, 2.25f, .13f, linen(V(.36f, .32f, .245f), .6f), twine(), 1);
    auto cap = [](V p) { return Bev(Rnd(Box2(p.y, p.z - 2.92f, 2.34f, 1.30f, 1.0f), In(p.x, 37.0f, 37.9f), .16f), p.z - 4.35f, .04f); }; f.add(P.body, "fore_cap", V(36.7f, -2.8f, 1.1f), V(38.3f, 2.8f, 4.8f), .03f, cap).paint(winter(.35f, .8f)); screws(f, P.body, "fore_screw", {on(V(37.9f, 0, 2.9f), X)}, .32f, CHEESE, blue(.7f), 101);
}
int main(int argc, char** argv) {
    Forge f("cinder", argc, argv); sooty = {{69.5f, 3.2f, .9f}, {13.6f, 3.4f, .35f, 5.6f, 8}, {47, 3, .35f, 7, 9.5f}}; Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    receiver(f, P); housing_(f, P.body, winter(.25f, .75f), 31); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, steel(.8f)); lever(f, P.selector, H, bare(.4f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .55f);
    ring_sight(f, P.body, 19.6f, 14.6f, LID - .02f, steel(.7f, Z)); front(f, P); side_bolt(f, P.bolt, 1.22f, bare(.3f, Z));
    auto black = [](const Spot& s, Matter& m) { m = phosphate(s, .75f, Z); street(s, m); }; stick(f, P.mag, 2.92f, 1.26f, -12.4f, 2.1f, black, cast(.7f, .05f), "24 RDS", 5);
    auto line = soft({{-5.4f, 6.1f}, {-8.5f, 5.7f}, {-12, 6.5f}, {-19, 7.4f}, {-27.4f, 7.5f}, {-28.6f, 6.4f}, {-28.5f, 1.0f}, {-28.5f, -4.8f}, {-27.5f, -5.8f}, {-21, -3.9f}, {-14, -1.0f}, {-8.6f, 1.3f}, {-5.4f, 2.0f}}, 6);
    wooden_stock(f, P.body, line, 1.66f, 2.20f, -28.3f, winter(.3f, .8f, Z), [](const Spot& s, Matter& m) { m.col = mix(m.col, V(.30f, .20f, .11f), .30f); whitewash(m, s, .62f, X); }); Fn wood = stock_form(line, 1.66f, 2.20f, -28.3f);
    wrap(f, P.body, "cheek", wood, V(-25.4f, -3, -6.6f), V(-13, 3, 8.6f), 2.4f, -24.6f, -14.0f, 2.6f, .15f, linen(V(.33f, .29f, .22f), .7f), twine(), 4);
    auto shoe = [](V p) { return Bev(Rnd(Rect(p.z - 4.05f, p.y, 2.05f, 1.75f) - .1f, In(p.x, -7.6f, -5.5f), .10f), -9.f, .1f); }; f.add(P.body, "tang", V(-8, -2.2f, 1.5f), V(-5.2f, 2.2f, 6.7f), .03f, shoe).paint(winter(.3f, .8f)).dense(.8f); screws(f, P.body, "tang_screws", {on(V(-6.6f, -1.85f, 5.1f), -Y), on(V(-6.6f, -1.85f, 3.0f), -Y), on(V(-6.6f, 1.85f, 5.1f), Y), on(V(-6.6f, 1.85f, 3.0f), Y)}, .28f, ROUND, blue(.7f), 151);
    notes(f, 70.6f, 19.6f, 14.6f); return f.run();
}
