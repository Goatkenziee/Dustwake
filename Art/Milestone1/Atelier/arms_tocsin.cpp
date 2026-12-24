// TOCSIN. The movement of a tower clock, a barrel, and the mouth of the bell it used to strike. Ten heavy rounds, slowly, one after the other,
// and everybody within a mile knows that something is wrong. The great wheel behind the glass turns on by a few teeth with every shot.
//   forge.sh arms_tocsin [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 2.16f, TOP = 9.15f; static const V S0(-5.95f, 0, 6.35f), S1(-.2f, 0, 10.05f); static const Slope W(S0, S1, .55f, 6.3f);
static const V HUB(6.55f, -1.98f, 6.25f), PIN(9.72f, -1.98f, 7.55f); static const float GEAR = 1.92f, PINION = .74f;                   // the great wheel and its pinion, on the left

static float box(V p) {  // two plates, and between them what a clockmaker calls the going train
    static const vector<V> c = {V(-6.3f, 3.9f, 0), V(-6.3f, 6.0f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.9f, S1.z, 0), V(2.4f, TOP, 0), V(21.6f, TOP, 0), V(23.4f, 7.9f, 0), V(23.4f, 3.6f, 0), V(22.2f, 3.2f, 0), V(12.9f, 3.2f, 0), V(12.5f, 3.9f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, c), y - H, .16f); d = max(d, (y - H + s + .5f) * .70711f); d = max(d, (y - H + p.z - TOP + .42f) * .70711f); d = W.bed(d, p); d = ports(d, p);
    float win = min(len(p.x - HUB.x, p.z - HUB.z) - GEAR - .20f, len(p.x - PIN.x, p.z - PIN.z) - PINION - .20f); d = Cut(d, max(win, p.y + H - .52f), .05f);                                // where one looks at the wheels
    for (float x : {15.2f, 17.0f, 18.8f}) d = Cut(d, max(Cap(V(p.x, 0, p.z), V(x, 0, 8.0f), V(x + 1.0f, 0, 5.9f), .28f), H - .45f + p.y), .05f); return d;
}
static float gear(V p, V hub, float r, int teeth, float deep, float half, float bore, int spokes) {
    V q = p - hub; float u = len(q.x, q.z), a = std::atan2(q.z, q.x), k = a * teeth / (2 * PI), t = std::fabs(k - std::round(k)) * 2 * PI / teeth * u, w = PI * r / teeth;                      // t: distance from the middle of the tooth
    float body = u - r + deep, tooth = max(max(t - w * mix(.62f, .34f, sat((u - r + deep) / deep)), u - r), r - deep * 1.5f - u), d = min(body, tooth);
    if (spokes) { float s = a * spokes / (2 * PI), g = std::fabs(s - std::round(s)) * 2 * PI / spokes * u, hole = max(max(u - r + deep + .26f, r * .34f - u), .17f - g); d = Cut(d, hole + .05f, .03f); }
    return Cut(Bev(d, std::fabs(q.y) - half, .025f), u - bore, .02f);
}
static float bell(V p) {  // the lip of a bell on the end of the barrel
    float r = ringed(p), x = p.x, t = sat((x - 70.2f) / 9.6f), o = 1.30f + .30f * t + 1.45f * t * t * t, d = Bev(r - o, In(x, 69.4f, 79.8f), .07f); d = Us(d, len(r - 2.98f, x - 79.55f) - .17f, .06f); for (float a : {71.4f, 71.9f, 76.6f}) d = min(d, len(r - o, x - a) - .075f);
    float bore = .62f + 2.15f * sq_(sat((x - 73.0f) / 6.8f)); return Cut(d, r - bore, .04f);
}
static Matter metal_(const Spot& s, float worn, float green) { Matter m = bronze(s, worn, green); m.col = m.col * V(.86f, .92f, .98f); return m; }                                                // bell metal has more tin in it
static Coat bell_metal(float worn = .55f, float green_ = .35f) { return with([=](const Spot& s) { return metal_(s, worn, green_); }); }
static Coat browned(float worn = .5f, V dir = X) { return with([=](const Spot& s) { Matter m = blued(s, worn, dir); m.col = m.col * V(1.45f, 1.08f, .78f); return m; }); }

static void receiver(Forge& f, const Parts& P) {
    Ink big = mark(V(17.0f, -H, 4.35f), -X, Z, .075f), small = mark(V(1.6f, -H, 4.05f), -X, Z, .032f), sf = mark(V(-1.6f, -H, 5.55f), -X, Z, .055f), scale = witness_scale(W), side = mark(V(4.8f, H, 6.2f), X, Z, .034f);
    big->text("TOCSIN", 0, 0, .74f, 1).press(); small->text("STRIKE No 4", 0, 0, .28f, 1).press(); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press(); side->text("ST CECILIA", 0, .55f, .42f, 1).text("NORTH TOWER 1871", 0, -.15f, .30f, 1).line({{-2.6f, -.45f}, {2.6f, -.45f}}).press();
    f.add(P.body, "case", V(-6.7f, -2.7f, 2.8f), V(23.8f, 2.7f, 10.5f), .03f, box).detail([=](V p) { float d = box(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); d = cut_in(d, (*small)(p), .02f); d = cut_in(d, (*side)(p), .022f); d = cut_in(d, (*big)(p), .03f); return d + dings(p, .014f); }).paint([=](const Spot& s, Matter& m) {
        browned(.62f)(s, m); ink(m, s, (*big)(s.p) + .008f, V(.44f, .38f, .26f), .75f); ink(m, s, (*small)(s.p) + .006f, V(.40f, .35f, .25f), .7f); ink(m, s, (*side)(s.p) + .006f, V(.40f, .35f, .25f), .7f); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); }).dense(1.2f);
    // the frame of the movement: pillars and a plate of bell metal round the window
    auto cock = [](V p) { float a = len(p.x - HUB.x, p.z - HUB.z), b = len(p.x - PIN.x, p.z - PIN.z), o = Us(a - GEAR - .74f, b - PINION - .62f, .8f), i = min(a - GEAR - .16f, b - PINION - .16f); return Bev(max(o, -i), In(p.y, -H - .26f, -H + .2f), .06f); };
    f.add(P.body, "cock", V(3.4f, -2.6f, 3.2f), V(11.4f, -1.8f, 9.3f), .022f, cock).detail([=](V p) { return cock(p) + dings(p, .008f); }).paint(bell_metal(.75f, .40f)).dense(1.3f).solid = false;
    vector<Pose> pins; for (float a : {58.f, 128.f, 200.f, 272.f}) pins.push_back(on(V(HUB.x + 2.36f * std::cos(a * PI / 180), -H - .26f, HUB.z + 2.36f * std::sin(a * PI / 180)), -Y)); pins.push_back(on(V(PIN.x + 1.06f, -H - .26f, PIN.z + .12f), -Y)); screws(f, P.body, "cock_screws", pins, .21f, CHEESE, blue(.5f), 61);
    // a bridge across the wheel that holds its pivot
    auto bridge = [](V p) { V q = p - V(HUB.x, -H - .40f, HUB.z); float a = 20 * PI / 180, u = q.x * std::cos(a) + q.z * std::sin(a), w = q.z * std::cos(a) - q.x * std::sin(a), n = .30f + .22f * sat(std::fabs(u) - 1.4f) - .06f * sat(1 - std::fabs(u)); float d = Bev(max(std::fabs(u) - 2.52f, std::fabs(w) - n), std::fabs(q.y) - .10f, .04f); return Us(d, Bev(len(u, w) - .52f, std::fabs(q.y) - .14f, .04f), .10f); };
    f.add(P.body, "bridge", V(3.6f, -2.9f, 4.4f), V(9.5f, -2.3f, 8.1f), .02f, bridge).paint(bell_metal(.85f, .3f)).dense(1.4f).solid = false; screws(f, P.body, "jewel", {on(V(HUB.x, -H - .54f, HUB.z), -Y)}, .24f, SOCKET, red_copper(.3f), 71, false); { float a = 20 * PI / 180; screws(f, P.body, "bridge_screws", {on(V(HUB.x + 2.2f * std::cos(a), -H - .50f, HUB.z + 2.2f * std::sin(a)), -Y), on(V(HUB.x - 2.2f * std::cos(a), -H - .50f, HUB.z - 2.2f * std::sin(a)), -Y)}, .20f, CHEESE, blue(.45f), 73); }
    auto well = [](V p) { float y = std::fabs(p.y), d = Rnd(Rnd(std::fabs(p.x - 16.6f) - 3.35f, y - 1.95f, .35f), In(p.z, -.7f, 3.4f), .10f); d = Us(d, Rnd(Rnd(std::fabs(p.x - 16.6f) - 3.55f, y - 2.12f, .45f), In(p.z, -.75f, -.1f), .12f), .10f); return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.62f, 1.46f) - .05f), .14f * sat(.3f - p.z) + .02f); };
    f.add(P.body, "well", V(12.6f, -2.5f, -1.1f), V(20.6f, 2.5f, 3.8f), .03f, well).detail([=](V p) { return well(p) + dings(p, .012f); }).paint(browned(.75f));
    screws(f, P.body, "case_bolts", {on(V(-5.1f, -H, 4.7f), -Y), on(V(13.2f, -H, 4.1f), -Y), on(V(21.9f, -H, 4.3f), -Y), on(V(21.6f, -H, 8.0f), -Y), on(V(-5.1f, H, 4.7f), Y), on(V(9.3f, H, 4.3f), Y), on(V(21.9f, H, 4.3f), Y), on(V(21.6f, H, 8.0f), Y), on(V(1.4f, H, 8.4f), Y)}, .32f, HEX, browned(.7f, Z), 23);
}
static void train(Forge& f, int great, int small) {
    auto g = [](V p) { return min(gear(p, HUB, GEAR, 30, .24f, .15f, .10f, 5), RodY(p, HUB.x, HUB.z, .40f, HUB.y - .22f, HUB.y + .2f, .04f)); }; auto n = [](V p) { return min(gear(p, PIN, PINION, 12, .20f, .19f, .06f, 0), RodY(p, PIN.x, PIN.z, .22f, PIN.y - .26f, PIN.y + .2f, .04f)); };
    f.add(great, "great_wheel", HUB - V(GEAR + .3f, .6f, GEAR + .3f), HUB + V(GEAR + .3f, .6f, GEAR + .3f), .018f, g).paint([](const Spot& s, Matter& m) { m = bronze(s, .95f, .05f); float r = len(s.p.x - HUB.x, s.p.z - HUB.z); m.rough = mix(m.rough, .24f, .5f); float turn_ = weave(r / .055f); m.high += (turn_ - .5f) * .0010f; grime(m, s, .8f, .8f); smear(m, s, .8f); }).dense(1.7f).loose(.006f);
    f.add(small, "pinion", PIN - V(PINION + .3f, .6f, PINION + .3f), PIN + V(PINION + .3f, .6f, PINION + .3f), .016f, n).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Y, .12f); grime(m, s, .8f, .9f); smear(m, s, .8f); }).dense(1.7f).loose(.006f);
}
static void front(Forge& f, const Parts& P) {
    plain_barrel(f, P.body, 23.2f, 70.6f, 1.16f, [](float x) { return .55f * hump(x, 55, 9) + .4f * hump(x, 71, 4); });
    f.add(P.body, "bell", V(68.8f, -3.5f, B - 3.5f), V(80.3f, 3.5f, B + 3.5f), .03f, bell).tube({V(68.8f, 0, B), V(80.2f, 0, B)}).detail([](V p) { return bell(p) + dings(p, .016f) + .3f * cast_skin(p); }).paint([](const Spot& s, Matter& m) { m = metal_(s, .70f, .45f); float h = hump(s.p.x, 74.5f, 4); heated(m, s, .30f + .3f * h, .35f * h, Y); m.heat = .7f * h; street(s, m); }).solid = false;
    // gas rod above, two bands
    auto rod = [](V p) { return Bev(len(p.y, p.z - B - 2.15f) - .56f, In(p.x, 22.8f, 52.4f), .05f); }; f.add(P.body, "gas_rod", V(22.4f, -.9f, B + 1.3f), V(52.8f, .9f, B + 3.0f), .025f, rod).tube({V(22.5f, 0, B + 2.15f), V(52.7f, 0, B + 2.15f)}).paint(blue(.8f)).dense(.7f);
    auto block = [](V p) { float o = Us(ringed(p) - 1.62f, len(p.y, p.z - B - 2.15f) - .92f, .6f); return Bev(max(o, 1.10f - ringed(p)), std::fabs(p.x - 51.6f) - 1.7f, .10f); }; f.add(P.body, "gas_block", V(49.4f, -2, 4.4f), V(53.8f, 2, 9.9f), .025f, block).paint(browned(.8f, Z)).solid = false; screws(f, P.body, "gas_pins", {on(V(50.8f, -1.62f, B), -Y), on(V(52.4f, -1.62f, B), -Y), on(V(50.8f, 1.62f, B), Y), on(V(52.4f, 1.62f, B), Y)}, .22f, RIVET, bare(.4f), 81, false);
    // the wood: a beam that carried the bell
    auto beam = [](V p) { float t = ramp(24, 43.5f, p.x), d = Rnd(Box2(p.y, p.z - 4.05f, 2.55f - .30f * t, 2.55f - .45f * t, 1.2f), In(p.x, 23.6f, 44.2f), .35f); d = Bev(d, p.z - 6.45f, .10f); return Ds(d, ringed(p) - 1.32f, .05f); };
    f.add(P.body, "fore_end", V(23.1f, -3.0f, 1.0f), V(44.7f, 3.0f, 6.9f), .045f, beam).detail([=](V p) { float d = beam(p), g = sat(min(p.x - 26.0f, 41.5f - p.x) * 2); float slot = Cap(V(p.x, std::fabs(p.y), p.z), V(27, 2.5f, 4.75f), V(40, 2.32f, 4.65f), .30f); d = Ds(d, slot, .10f); (void)g; return d + dings(p, .020f, 1.4f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, X, .68f); m.col = m.col * V(.78f, .70f, .66f); polish(m, s, V(30, s.p.y, 2.2f), 6, .7f); street(s, m, .85f); }).dense(.8f).loose(.007f);
    auto band = [](V p) { float d = 9; for (float x : {24.4f, 43.3f}) { float t = ramp(24, 43.5f, p.x), o = Rnd(Box2(p.y, p.z - 4.05f, 2.55f - .30f * t, 2.55f - .45f * t, 1.2f), -9.f, .2f); o = Us(o, ringed(p) - 1.55f, .5f); d = min(d, Bev(max(o - .13f, -(o + .02f)), std::fabs(p.x - x) - .55f, .04f)); } return max(d, 1.20f - ringed(p)); };
    f.add(P.body, "bands", V(23.5f, -3.1f, .9f), V(44.3f, 3.1f, 8.6f), .03f, band).paint(steel(.85f, Z)).loose(.006f).solid = false; loop(f, P.body, "sling_loop", V(43.3f, 0, 1.05f), bare(.5f, Z)); wrap(f, P.body, "fore_wrap", beam, V(28.4f, -3.2f, .7f), V(37.4f, 3.2f, 7.0f), 4.0f, 29.2f, 36.4f, 1.6f, .10f, duck(V(.125f, .105f, .070f), .7f), twine(), 5);
}
// The hand of the clock is what one aims with now.
static void hand_(Forge& f, const Parts& P, float x, float z) {
    const float foot = B + .9f; auto o = [=](V p) { float t = sat((p.z - foot) / (z - foot)); float shaft = std::fabs(p.y) - mix(.26f, .08f, t); V q(p.y, p.z - (z - 1.45f), 0); float spade = min(len(std::fabs(q.x) - .40f, q.y) - .42f, max(std::fabs(q.x) * .82f + (q.y - 1.40f) * .42f, -q.y - .02f)); spade = Cut(spade, len(std::fabs(q.x) - .36f, q.y) - .20f, .02f); float d = Us(shaft, spade, .06f); d = max(d, In(p.z, foot, z)); return Bev(d, std::fabs(p.x - x) - .13f, .02f); };
    auto base = [=](V p) { float d = Bev(max(ringed(p) - 1.72f, 1.10f - ringed(p)), std::fabs(p.x - x) - .85f, .08f); d = Us(d, Bev(Rect(p.x - x, p.y, .45f, .40f) - .08f, In(p.z, B + 1.2f, B + 2.4f), .05f), .2f); return max(d, 1.10f - ringed(p)); }; f.add(P.body, "hand", V(x - .5f, -1.2f, foot - .2f), V(x + .5f, 1.2f, z + .3f), .014f, o).paint(blue(.35f, Z)).dense(1.8f).solid = false; f.add(P.body, "hand_foot", V(x - 1.2f, -2.1f, 4.4f), V(x + 1.2f, 2.1f, 9.2f), .025f, base).paint(browned(.8f, Z)).solid = false;
    auto ears = [=](V p) { V q = p - V(x, 0, z - .1f); float e = len(q.y, q.z); return Bev(max(max(e - 1.42f, 1.16f - e), q.z - .95f), std::fabs(q.x) - .42f, .04f); }; f.add(P.body, "ears", V(x - .8f, -1.8f, z - 2), V(x + .8f, 1.8f, z + 1.5f), .02f, ears).paint(browned(.85f, Z)).solid = false; auto legs = [=](V p) { return Bev(max(std::fabs(std::fabs(p.y) - mix(.55f, .95f, sat((p.z - B - 1.6f) / (z - B - 2.6f)))) - .13f, In(p.z, B + 1.5f, z - .95f)), std::fabs(p.x - x) - .40f, .04f); }; f.add(P.body, "ear_legs", V(x - .8f, -1.5f, B + 1.2f), V(x + .8f, 1.5f, z), .02f, legs).paint(browned(.85f, Z)).solid = false;
}
int main(int argc, char** argv) {
    Forge f("tocsin", argc, argv); sooty = {{79, 3.2f, .9f}, {13.6f, 3.4f, .4f, 5.6f, 8}, {51.6f, 2.2f, .4f}}; green = {{76, 5, .35f}, {6.5f, 2.6f, .25f}}; HELD[1] = V(31, -2, 2.4f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    int great = f.part("wheel", turn(HUB, 0), Y, 0, 24), small = f.part("pinion", turn(PIN, 0), Y, 0, -60);       // two teeth with every shot: 30 of them on the wheel, 12 on the pinion
    receiver(f, P); train(f, great, small); housing_(f, P.body, steel(.75f), 31); grip(f, P.body, CHEQUERED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, browned(.8f)); lever(f, P.selector, H, cast(.8f, .25f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f);
    ring_sight(f, P.body, 8.2f, 13.0f, TOP - .02f, browned(.8f, Z)); front(f, P); hand_(f, P, 62.0f, 13.0f); side_bolt(f, P.bolt, 1.24f, bell_metal(.8f, .2f));
    stick(f, P.mag, 2.48f, 1.36f, -7.4f, .7f, [](const Spot& s, Matter& m) { browned(.8f, Z)(s, m); }, cast(.8f, .05f), "10", 3);
    auto line = soft({{-5.4f, 5.6f}, {-9, 5.3f}, {-13, 6.2f}, {-19, 7.4f}, {-27.4f, 7.7f}, {-28.6f, 6.8f}, {-28.5f, 1.2f}, {-28.4f, -4.4f}, {-27.3f, -5.4f}, {-21, -3.7f}, {-14, -.9f}, {-8.6f, 1.2f}, {-5.4f, 1.8f}}, 6); wooden_stock(f, P.body, line, 1.70f, 2.20f, -28.2f, browned(.8f), [](const Spot& s, Matter& m) { m.col = m.col * V(.80f, .72f, .68f); }); Fn wood = stock_form(line, 1.70f, 2.20f, -28.2f);
    wrap(f, P.body, "cheek", wood, V(-26.8f, -3.2f, -6.2f), V(-14.6f, 3.2f, 9.2f), 2.0f, -25.6f, -16.2f, 1.9f, .13f, linen(V(.155f, .130f, .090f), .7f), twine(), 9);
    auto shoe = [](V p) { return Bev(Rnd(Rect(p.z - 3.7f, p.y, 2.0f, 1.78f) - .1f, In(p.x, -7.5f, -5.5f), .10f), -9.f, .1f); }; f.add(P.body, "tang", V(-7.9f, -2.3f, 1.2f), V(-5.2f, 2.3f, 6.3f), .03f, shoe).paint(browned(.8f, Z)).dense(.8f);
    notes(f, 79.8f, 8.2f, 13.0f); f.shots.push_back({"train", V(-6, -22, 13), V(7.2f, -2, 6.6f), 34}); return f.run();
}
