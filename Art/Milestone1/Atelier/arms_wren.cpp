// WREN. A submachine gun a bicycle works could build and did: one folded sheet of steel, welded underneath, a barrel in a pipe
// full of holes, a wire to put against the shoulder. The paint was meant for railings.
//   forge.sh arms_wren [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 1.72f, R0 = 2.02f, TOP = B + R0;                                              // half the width of the box, the pipe on it, its back
static const V S0(-5.95f, 0, 6.15f), S1(-.2f, 0, 9.85f); static const Slope W(S0, S1, .55f, 6.3f);

static float shell(V p) {
    static const vector<V> back = {V(-6.3f, 4.2f, 0), V(-6.3f, 5.8f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(.9f, S1.z, 0), V(2.9f, TOP - .15f, 0), V(2.9f, 4.2f, 0)};
    float y = std::fabs(p.y), r = ringed(p), s = dot(p - S0, W.N), pipe = Bev(r - R0, In(p.x, -.6f, 22.5f), .08f), box = Bev(Rnd(y - H, In(p.z, 2.7f, B), .16f), In(p.x, -6.3f, 22.5f), .08f), d = Us(pipe, box, .55f);
    float hump = Bev(Poly2(p.x, p.z, back), y - H - .06f, .05f); hump = max(hump, (y - H + s + .42f) * .70711f); d = Us(d, hump, .30f); d = W.bed(d, p); d = ports(d, p);
    d = Ds(d, Cap(V(p.x, p.y, p.z), V(4.2f, -R0 - .10f, 7.0f), V(18.8f, -R0 - .10f, 7.0f), .34f), .12f);                                        // a groove that stiffens the sheet
    d = Us(d, Cap(V(p.x, y, p.z), V(8.6f, H - .10f, 4.05f), V(20.6f, H - .10f, 4.05f), .32f), .20f);                                       // and a rib that does the same
    for (float x : {-3.9f, 4.4f}) d = Cut(d, max(len(p.x - x, p.z - 4.2f) - .20f, H - .3f - y), .05f); return d;
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.6f, d = Bev(Rnd(std::fabs(x) - 2.75f, y - 1.56f, .35f), In(p.z, -.9f, 3.2f), .05f); d = min(d, Bev(Rnd(std::fabs(x) - 3.0f, y - 1.80f, .5f), In(p.z, -.9f, -.25f), .12f)); d = Us(d, Bev(Rect(p.x - 16.6f, p.y, 3.35f, 1.62f) - .1f, In(p.z, 2.35f, 3.0f), .06f), .12f);
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.06f, 1.24f) - .05f), .16f * sat(.1f - p.z) + .02f);
}
static float muzzle(V p) {  // a strip of plate bent round the end: the gas goes up, the gun stays down
    float r = ringed(p), z = p.z - B, d = Bev(r - 1.34f, In(p.x, 45.8f, 54), .08f); d = Us(d, Bev(r - 1.52f, In(p.x, 45.8f, 47.2f), .08f), .05f); d = Cut(d, max(r - 1.10f, In(p.x, 47.8f, 53.2f)), .03f); d = Cut(d, max(max(In(p.x, 48.4f, 52.6f), std::fabs(p.y) - 1.12f), .15f - z), .05f); d = Us(d, Bev(max(std::fabs(p.x - 50.5f) - .28f, std::fabs(r - 1.22f) - .12f), -z - .2f, .03f), .02f);
    return Cut(d, r - .52f - .25f * ramp(53.4f, 54, p.x), .03f);
}
static vector<array<float, 2>> bird() {  // tail up, the way they sit
    vector<V> k = {V(1.55f, .62f, 0), V(1.02f, .78f, 0), V(.62f, .38f, 0), V(.12f, .12f, 0), V(-.45f, .18f, 0), V(-.80f, .42f, 0), V(-1.08f, .34f, 0), V(-1.42f, .20f, 0), V(-1.05f, .12f, 0), V(-.92f, -.30f, 0), V(-.45f, -.68f, 0), V(.18f, -.66f, 0), V(.70f, -.28f, 0), V(1.12f, .26f, 0), V(1.55f, .62f, 0)}; auto s = Spline(k, 5); vector<array<float, 2>> o; for (auto& v : s) o.push_back({v.x, v.y}); return o;
}
static Coat railing(float chipped = .62f) { return with([=](const Spot& s) { return enamel(s, V(.074f, .092f, .066f), chipped, V(.13f, .045f, .026f), .46f); }); }

static void receiver(Forge& f, const Parts& P) {
    Ink pet = mark(V(7.2f, -R0, 5.0f), -X, Z, .062f), big = mark(V(15.6f, -H, 5.55f), -X, Z, .075f), small = mark(V(-3.0f, -H, 3.35f), -X, Z, .034f), sf = mark(V(-1.6f, -H, 5.55f), -X, Z, .055f), scale = witness_scale(W); pet->line(bird()).ring(-.95f, .27f, .06f).line({{-.10f, -.64f}, {-.16f, -1.0f}}).line({{.18f, -.64f}, {.16f, -1.0f}}).line({{-.30f, -.10f}, {.10f, -.32f}, {.52f, -.22f}}).press(); big->text("WREN", 0, .05f, .80f, 1).press(); small->text("BAY 7 / 1163", 0, 0, .26f, 1).press(); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    f.add(P.body, "shell", V(-6.7f, -2.4f, 2.3f), V(23, 2.4f, 10.3f), .03f, shell).detail([=](V p) { float d = shell(p); d = cut_in(d, (*small)(p), .016f); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); return d + dings(p, .026f, 1.5f); }).paint([=](const Spot& s, Matter& m) {
        railing()(s, m); float hand = .010f * cloud(s.p * 3, 3, 741); if (s.g.y < -.3f) { ink(m, s, (*pet)(s.p) + hand, V(.46f, .42f, .33f), .72f); ink(m, s, (*big)(s.p) + hand, V(.44f, .40f, .31f), .62f); } ink(m, s, (*small)(s.p) + .006f, V(.030f, .028f, .026f), .8f); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); polish(m, s, V(9, 1.9f, 7.4f), 2.4f, .5f); }).dense(1.2f);
    // the seam underneath, laid by somebody who was paid by the piece
    vector<V> seam; for (int i = 0; i <= 12; i++) seam.push_back(V(-6.0f + i * .5f, -H - .02f + .04f * std::sin(i * 2.1f), 2.95f)); vector<V> seam2; for (int i = 0; i <= 8; i++) seam2.push_back(V(13.2f + i * .85f, -1.70f, 2.72f)); f.add(P.body, "weld_rear", V(-6.6f, -2.1f, 2.5f), V(.5f, -1.4f, 3.4f), .02f, [=](V p) { return bead(p, seam, .15f); }).paint(railing(.8f)).loose(.006f).solid = false; f.add(P.body, "weld_well", V(12.7f, -2.1f, 2.3f), V(20.6f, -1.3f, 3.2f), .02f, [=](V p) { return bead(p, seam2, .15f); }).paint(railing(.8f)).loose(.006f).solid = false;
    f.add(P.body, "well", V(12.6f, -2.2f, -1.3f), V(20.6f, 2.2f, 3.5f), .03f, well).detail([](V p) { return well(p) + dings(p, .016f); }).paint(railing(.75f));
    screws(f, P.body, "rivets", {on(V(-5.4f, -H, 4.6f), -Y), on(V(12.0f, -H, 4.95f), -Y), on(V(21.5f, -H, 5.0f), -Y), on(V(-5.4f, H, 4.6f), Y), on(V(5.6f, H, 5.0f), Y), on(V(21.5f, H, 5.0f), Y)}, .25f, RIVET, railing(.8f), 23, false);
    f.add(P.body, "cap", V(-7.3f, -1.9f, 2.4f), V(-5.9f, 1.9f, 6.3f), .03f, [](V p) { return Rnd(Rnd(std::fabs(p.y) - 1.55f, In(p.z, 2.8f, 5.7f), .3f), In(p.x, -6.9f, -6.1f), .15f); }).paint(steel(.7f, Z)).dense(.8f);
}
static void front(Forge& f, const Parts& P) {
    jacket(f, P.body, 23.1f, 43.4f, 1.78f, 7, 1.95f, .34f, railing(.72f), 40); plain_barrel(f, P.body, 23.2f, 47.0f, .84f, [](float x) { return .8f * hump(x, 45, 6); });
    f.add(P.body, "muzzle", V(45.3f, -1.9f, B - 1.9f), V(54.4f, 1.9f, B + 1.9f), .022f, muzzle).detail([](V p) { return muzzle(p) + dings(p, .014f); }).paint([](const Spot& s, Matter& m) { m = phosphate(s, .8f); float h = ramp(48, 53, s.p.x + cloud(s.p * .9f, 3, 521)); heated(m, s, .22f + .5f * h, h * .6f); m.heat = h; street(s, m); }).dense(1.3f);
    post(f, P.body, 44.9f, 13.2f, 1.30f, railing(.8f)); loop(f, P.body, "sling_loop", V(43.0f, -.30f, 4.10f), bare(.55f, Z));
    // brown bakelite under the pipe, cracked and mended with tape
    auto fore = [](V p) { float t = ramp(28, 36, p.x), d = Rnd(Box2(p.y, p.z - 2.98f, 2.40f - .15f * t, 1.36f - .12f * t, 1.05f), In(p.x, 22.9f, 36.6f), .35f); d = Bev(d, p.z - 4.45f, .06f); return Ds(d, len(p.y, p.z - B) - 1.96f, .08f); };
    f.add(P.body, "fore_end", V(22.4f, -2.8f, 1.2f), V(37.0f, 2.8f, 4.9f), .04f, fore).detail([=](V p) { float d = fore(p); if (p.x > 24.4f && p.x < 35.4f && p.z < 3.9f) d += .10f * ramp(.40f, .78f, weave(p.x / .62f)) * sat((3.9f - p.z) * 3) * sat(std::min(p.x - 24.4f, 35.4f - p.x) * 3); return d + dings(p, .014f, 1.2f); }).paint([](const Spot& s, Matter& m) { m = bakelite(s, V(.070f, .027f, .015f), .6f); polish(m, s, V(28, s.p.y, 2.0f), 6, .5f); street(s, m, .85f); }).loose(.007f);
    auto hoop = [=](V p) { float d = 9, r = ringed(p), o = Us(r - 1.92f, Box2(p.y, p.z - 2.98f, 2.44f, 1.42f, 1.05f), .8f); for (float x : {23.7f, 35.9f}) d = min(d, Bev(max(o, -(o + .16f)), std::fabs(p.x - x) - .42f, .04f)); return d; }; f.add(P.body, "hoops", V(23, -2.9f, 1.1f), V(36.7f, 2.9f, 8.7f), .03f, hoop).paint(steel(.75f, Z)).solid = false;
    Fn under = [=](V p) { return min(ringed(p) - 1.89f, 9.f); }; auto friction = [](const Spot& s, Matter& m) { m = tape(s, X, V(.040f, .038f, .034f), .6f); street(s, m, .9f); };
    auto turns = [=](V p, bool fine) { float t = std::atan2(p.y, p.z - B) / (2 * PI), s = p.x / 1.9f + t, u = s - std::floor(s); return Is(under(p) - .06f - .05f * u * ramp(1.f, .95f, u) - (fine ? .010f * cloud(p * 2.2f, 3, 751) : 0.f), In(p.x + .10f * grit(p * 1.4f, 752), 38.2f, 41.9f), .03f); }; f.add(P.body, "mend", V(37.7f, -2.2f, B - 2.2f), V(42.4f, 2.2f, B + 2.2f), .03f, [=](V p) { return turns(p, false); }).detail([=](V p) { return turns(p, true); }).paint(friction).loose(.007f).dense(.9f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("wren", argc, argv); sooty = {{53.2f, 2.4f, .9f}, {13.6f, 3.4f, .38f, 5.6f, 8}, {44, 4, .3f}}; Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    receiver(f, P); housing_(f, P.body, railing(.75f), 31); grip(f, P.body, RIBBED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, steel(.8f)); lever(f, P.selector, H, bare(.35f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f);
    ring_sight(f, P.body, 9.6f, 13.2f, TOP - .04f, steel(.7f, Z)); front(f, P); side_bolt(f, P.bolt, 1.22f, bare(.4f, Z)); stick(f, P.mag, 1.96f, 1.12f, -14.2f, 2.8f, railing(.7f), cast(.7f, .05f), "32", 6);
    wire_stock(f, P.body, -6.7f, steel(.85f), duck(V(.115f, .105f, .062f), .6f)); notes(f, 54, 9.6f, 13.2f); return f.run();
}
