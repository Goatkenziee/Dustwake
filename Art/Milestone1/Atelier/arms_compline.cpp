// COMPLINE. The last prayer of the day, said quietly. A pistol behind a carrier of the tube post: the brass cylinder that used to fly through the
// walls of Saint Cecilia with a slip of paper in it is packed with felt now, and what comes out of the front is a cough. The slip is still inside.
//   forge.sh arms_compline [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 1.74f, TOP = 8.75f, R = 2.22f, A0 = 22.0f, A1 = 37.7f, MUZZLE = 38.9f;       // half the width of the box, its back; the carrier: radius, from, to
static const float SX = 7.6f, SZ = 11.4f;                                                           // the ring one looks through
static const V S0(-5.6f, 0, 6.25f), S1(.05f, 0, 9.65f); static const Slope W(S0, S1, .5f, 5.9f);
static float turned(V p) { return std::atan2(p.y, p.z - B); }                                       // round the carrier: 0 on top, below 0 on the left
static V round_(float x, float a, float r) { return V(x, r * std::sin(a), B + r * std::cos(a)); }

static Coat felt(V col) { return [=](const Spot& s, Matter& m) { m = matter(col * (.72f + .42f * cloud(s.p * 5, 3, 801) + .25f * grit(s.p * 26, 803)), .97f); street(s, m, .9f); }; }
static const V WINE(.105f, .020f, .022f);

static float frame(V p) {
    static const vector<V> c = {V(-5.95f, 3.9f, 0), V(-5.95f, 5.85f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(1.05f, S1.z, 0), V(2.3f, TOP, 0), V(19.5f, TOP, 0), V(20.6f, 7.6f, 0), V(20.6f, 3.5f, 0), V(12.9f, 3.5f, 0), V(12.5f, 3.9f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, c), y - H, .28f); d = max(d, (y - H + s + .5f) * .70711f); d = max(d, (y - H + p.z - TOP + .42f) * .70711f); d = W.bed(d, p); d = ports(d, p);
    d = Cut(d, max(Rect(p.x - 12.2f, p.z - 5.05f, 6.9f, .34f) - .16f, H - .13f + p.y), .05f);      // a long shallow cut on the left, where the hand of the smith was still sure
    for (int i = 0; i < 4; i++) d = Cut(d, max(Rect(p.x - 17.6f - i * .62f, p.z - 6.75f, .11f, .95f) - .05f, H - .34f - y), .04f);
    return d;
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.6f, d = Rnd(Rnd(std::fabs(x) - 2.80f, y - 1.62f, .40f), In(p.z, -.7f, 3.7f), .14f); d = Us(d, Rnd(Rnd(std::fabs(x) - 3.02f, y - 1.84f, .5f), In(p.z, -.95f, -.35f), .12f), .10f);
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.12f, 1.26f) - .05f), .16f * sat(.2f - p.z) + .02f);
}
static float clamp_(V p) {  // two halves of a ring, drawn together from below
    float r = ringed(p), d = Bev(r - 2.50f, In(p.x, 20.3f, 22.25f), .10f); V q = p - V(21.28f, 0, B - 2.72f); d = Us(d, Bev(Rnd(std::fabs(q.y) - .92f, std::fabs(q.z) - .52f, .18f), std::fabs(q.x) - .80f, .07f), .14f);
    d = Cut(d, max(std::fabs(p.y) - .06f, p.z - B + 1.2f), .02f); return Cut(d, r - 1.05f, .05f);
}
static float cylinder(V p) {
    float r = ringed(p), d = Bev(r - R, In(p.x, A0, A1), .08f); for (float x : {A0 + .28f, 26.35f, 34.75f, A1 - .25f}) d = Us(d, len(r - R + .02f, p.x - x) - .13f, .07f); return Cut(d, r - .80f, .05f);
}
static const float L0 = 27.0f, L1 = 34.2f, LA = 1.02f;                                               // the lid: from, to, and how far it reaches down on both sides
static const float N0 = 28.3f, N1 = 32.9f, NA = -.66f, NW = .72f;                                    // its window
static float lid(V p) {
    float r = ringed(p), a = turned(p), d = Bev(max(r - R - .085f, R - .10f - r), max(In(p.x, L0, L1), (std::fabs(a) - LA) * R), .035f);
    float w = Rnd(In(p.x, N0, N1), std::fabs(a - NA) * R - NW, .22f); d = Us(d, max(max(w - .17f, -(w - .02f)), max(r - R - .16f, R - r)), .04f); return Cut(d, w, .02f);
}
static float hinge(V p) {  // three knuckles and their pin, on the right
    V c = round_(0, LA + .055f, R + .10f); float r = len(p.y - c.y, p.z - c.z), d = Bev(r - .185f, In(p.x, L0 + .15f, L1 - .15f), .04f); for (float x : {L0 + 2.45f, L1 - 2.45f}) d = Cut(d, std::fabs(p.x - x) - .035f, .012f); return min(d, Rnd(r - .09f, In(p.x, L0 - .06f, L1 + .06f), .04f));
}
static float latch(V p) {  // a bow of wire over a hook, on the left
    float a = turned(p), r = ringed(p), x = p.x - 30.6f, s = (a + LA) * R, plate = Bev(max(r - R - .15f, R - .05f - r), max(std::fabs(x) - .78f, std::fabs(s - .42f) - .36f), .03f), foot = Bev(max(r - R - .13f, R - .05f - r), max(std::fabs(x) - .92f, std::fabs(s + .62f) - .30f), .03f);
    float bow = len(max(std::fabs(Rect(x, s + .10f, .56f, .52f) - .10f), 0.f), r - R - .23f) - .075f; return min(min(plate, foot), Us(bow, max(len(x, s + .56f) - .20f, r - R - .30f), .05f));
}
static float dial(V p, int k) { float r = ringed(p), x = p.x - (k ? 25.58f : 24.52f); return Bev(max(r - R - .24f, R - .06f - r), std::fabs(x) - .46f, .07f); }
static float pad(V p, float a, float b) { float r = ringed(p); return Rnd(r - 2.68f + .05f * cloud(p * 1.7f, 3, 811), In(p.x, a, b), .30f); }
static float hood(V p) {  // ring in ring: a short tube on a saddle, the blade in the middle of it
    V q = p - V(35.42f, 0, SZ); float r = ringed(p), e = len(q.y, q.z), y = std::fabs(q.y), band = Bev(max(r - R - .15f, R - .05f - r), std::fabs(q.x) - .42f, .05f); float leg = Bev(max(y - mix(.72f, .30f, ramp(-2.9f, -1.1f, q.z)), In(q.z, -2.95f, -.86f)), std::fabs(q.x) - .34f, .05f); leg = Cut(leg, max(Rect(y, q.z + 1.9f, .12f, .34f) - .10f, -9.f), .04f);
    float tube = Bev(max(e - 1.03f, .86f - e), std::fabs(q.x) - .52f, .05f), d = Us(Us(band, leg, .12f), tube, .08f); return min(d, Bev(std::fabs(q.y) - mix(.11f, .075f, ramp(-.9f, 0, q.z)), max(In(q.z, -.95f, 0), std::fabs(q.x) - .16f), .015f));
}
static float nose(V p) {
    float r = ringed(p), d = Bev(r - 2.36f, In(p.x, 37.55f, MUZZLE), .12f); d = Cut(d, max(r - 1.86f, MUZZLE - .16f - p.x), .04f); return Cut(d, r - 1.0f, .03f);
}
static float buffer(V p) { float r = ringed(p); return Cut(Rnd(r - 1.88f, In(p.x, 37.8f, MUZZLE - .07f + .03f * cloud(p * 2, 3, 821)), .06f), r - .60f - .10f * ramp(MUZZLE - .3f, MUZZLE, p.x), .05f); }

static void receiver(Forge& f, const Parts& P) {
    Ink sf = mark(V(-1.6f, -H, 5.55f), -X, Z, .055f), scale = witness_scale(W), num = mark(V(17.4f, -H + .02f, 4.45f), -X, Z, .032f); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press(); num->text("9 / 0217", 0, -.13f, .25f, 1).press();
    f.add(P.body, "frame", V(-6.4f, -2.2f, 3.0f), V(21, 2.2f, 10.2f), .03f, frame).detail([=](V p) { float d = frame(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); d = cut_in(d, (*num)(p), .014f); if (p.z > TOP - .12f && p.x > 3.2f && p.x < 19.2f && std::fabs(p.y) < 1.18f) d += .030f * Tooth(p.x, .24f); return d + dings(p, .010f); })
        .paint([=](const Spot& s, Matter& m) { blue(.55f)(s, m); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); ink(m, s, (*num)(s.p) + .004f, V(.42f, .38f, .30f), .55f); polish(m, s, V(9, 1.8f, 7.4f), 2.6f, .5f); }).dense(1.2f);
    // a sign off a corridor wall, cut down to fit
    auto plate = [](V p) { return Bev(Rect(p.x - 9.9f, p.z - 7.0f, 3.62f, .78f) - .12f, In(p.y, -H - .10f, -H + .3f), .05f); }; Ink big = mark(V(9.9f, -H - .10f, 7.0f), -X, Z, .105f), small = mark(V(9.9f, -H - .10f, 7.0f), -X, Z, .030f), edge = mark(V(9.9f, -H - .10f, 7.0f), -X, Z, .035f); big->text("COMPLINE", 0, -.16f, .74f, 1).press(); small->text("VOICES DOWN AFTER NINE", 0, -.60f, .235f, 1).press(); edge->frame(-3.52f, -.70f, 3.52f, .70f).press();
    f.add(P.body, "sign", V(5.6f, -2.4f, 5.7f), V(14.2f, -1.3f, 8.3f), .02f, plate).detail([=](V p) { float d = plate(p); d = raise(d, (*big)(p), .012f); return d + dings(p, .012f, 1.2f); }).paint([=](const Spot& s, Matter& m) { m = enamel(s, V(.60f, .555f, .44f), .34f, V(.12f, .040f, .024f), .22f); const V black(.022f, .020f, .022f); ink(m, s, (*big)(s.p), black, .96f); ink(m, s, (*small)(s.p) + .004f, black, .92f); ink(m, s, (*edge)(s.p) + .004f, black, .85f); street(s, m, .8f); }).dense(1.7f);
    screws(f, P.body, "sign_screws", {on(V(6.55f, -H - .10f, 7.0f), -Y), on(V(13.25f, -H - .10f, 7.0f), -Y)}, .15f, ROUND, cast(.7f, .3f), 61, false);
    screws(f, P.body, "frame_screws", {on(V(-4.9f, -H, 4.75f), -Y), on(V(3.6f, -H, 4.55f), -Y), on(V(-4.9f, H, 4.75f), Y), on(V(4.6f, H, 5.0f), Y), on(V(19.6f, H, 4.4f), Y)}, .28f, CHEESE, blue(.7f), 23);
    f.add(P.body, "well", V(13.0f, -2.2f, -1.3f), V(20.2f, 2.2f, 4.0f), .03f, well).detail([](V p) { return well(p) + dings(p, .010f); }).paint(blue(.7f, Z));
    f.add(P.body, "cap", V(-6.9f, -1.8f, 2.6f), V(-5.6f, 1.8f, 6.2f), .03f, [](V p) { return Rnd(Rnd(std::fabs(p.y) - 1.52f, In(p.z, 3.05f, 5.75f), .3f), In(p.x, -6.5f, -5.85f), .15f); }).paint(steel(.7f, Z)).dense(.8f); loop(f, P.body, "lanyard", V(-6.35f, -.15f, 2.95f), bare(.5f, Z));
}
static void carrier(Forge& f, const Parts& P) {
    f.add(P.body, "clamp", V(19.9f, -2.9f, 2.6f), V(22.7f, 2.9f, 9.3f), .03f, clamp_).detail([](V p) { return clamp_(p) + dings(p, .012f); }).paint(steel(.75f, Z)); screws(f, P.body, "clamp_screw", {on(V(21.28f, -.92f, B - 2.80f), -Y)}, .30f, CHEESE, bare(.4f), 71);
    f.add(P.body, "carrier", V(A0 - .4f, -2.8f, B - 2.8f), V(A1 + .4f, 2.8f, B + 2.8f), .035f, cylinder).tube({V(A0 - .2f, 0, B), V(A1 + .2f, 0, B)}).detail([](V p) { return cylinder(p) + dings(p, .030f, 2.2f); }).paint([](const Spot& s, Matter& m) { m = bronze(s, .62f, .22f); street(s, m, .9f); polish(m, s, V(24, -2, 8), 3, .4f); }).dense(1.1f);
    // the lid, and what is still behind its window
    Ink stamp = mark(round_(30.6f, .42f, R + .085f), -X, V(0, std::cos(.42f), -std::sin(.42f)), .036f); stamp->text("ST. CECILIA", 0, .12f, .34f, 1).text("TUBE POST", 0, -.42f, .34f, 1).press();
    f.add(P.body, "lid", V(L0 - .3f, -2.8f, 5.6f), V(L1 + .3f, 2.8f, 9.1f), .022f, lid).detail([=](V p) { return cut_in(lid(p), (*stamp)(p), .016f) + dings(p, .016f, 1.6f); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .72f, .12f); ink(m, s, (*stamp)(s.p) + .004f, V(.060f, .046f, .030f), .8f); street(s, m, .8f); polish(m, s, V(30, -1, 8.6f), 3, .5f); }).dense(1.5f).solid = false;
    f.add(P.body, "hinge", V(L0 - .3f, .8f, 6.2f), V(L1 + .3f, 2.8f, 8.8f), .02f, hinge).paint(cast(.75f, .15f)).loose(.006f).solid = false; f.add(P.body, "latch", V(29.1f, -3.2f, 5.3f), V(32.1f, -.8f, 9.2f), .018f, latch).paint(bare(.45f, X)).loose(.006f).solid = false;
    const V up(0, std::cos(NA), -std::sin(NA)); Ink type = mark(round_((N0 + N1) * .5f, NA, R - .03f), -X, up, .034f), pen = mark(round_((N0 + N1) * .5f, NA, R - .03f), -X, up, .045f); type->text("TO  NIGHT WARD", -2.05f, .24f, .30f).text("HUSH", -2.05f, -.46f, .42f).line({{-2.05f, .12f}, {2.05f, .12f}}).press();
    { vector<V> k = {V(.30f, -.38f, 0), V(.55f, .02f, 0), V(.72f, -.34f, 0), V(.92f, -.10f, 0), V(1.05f, -.40f, 0), V(1.32f, -.05f, 0), V(1.50f, -.36f, 0), V(2.0f, -.18f, 0)}; auto s = Spline(k, 6); vector<array<float, 2>> o; for (auto& v : s) o.push_back({v.x, v.y}); pen->line(o).press(); }
    f.add(P.body, "slip", V(N0 - .4f, -2.6f, 6.4f), V(N1 + .4f, 0, 8.9f), .02f, [](V p) { float r = ringed(p); return max(max(r - R + .03f, R - .12f - r), Rnd(In(p.x, N0 - .15f, N1 + .15f), std::fabs(turned(p) - NA) * R - NW - .15f, .05f)); }).paint([=](const Spot& s, Matter& m) { m = matter(V(.52f, .455f, .32f) * (.86f + .22f * cloud(s.p * 1.4f, 4, 831)), .84f); ink(m, s, (*type)(s.p), V(.030f, .026f, .030f), .86f); ink(m, s, (*pen)(s.p), V(.030f, .038f, .085f), .8f); }).dense(1.6f).solid = false;
    f.add(P.glass, "pane", V(N0 - .3f, -2.6f, 6.4f), V(N1 + .3f, 0, 8.9f), .022f, [](V p) { float r = ringed(p); return max(max(r - R - .055f, R + .01f - r), Rnd(In(p.x, N0 - .04f, N1 + .04f), std::fabs(turned(p) - NA) * R - NW - .04f, .2f)); }).glass().dense(.9f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.060f, .050f, .030f)); m.mask *= .30f; });
    // where to: two rings with figures, and a mark that says which count
    for (int k = 0; k < 2; k++) { float x = k ? 25.58f : 24.52f, r = R + .24f, off = k ? .9f : -.35f; Ink n = mark(V(x, 0, B + r), Y, X, .055f, r); for (int i = 0; i < 10; i++) { float a = std::remainder((i - 4.5f) * .62832f + off, 2 * PI); if (std::fabs(a) > 2.98f) continue; n->text(std::to_string(i), a * r, -.21f, .42f, 1); } n->press();
        f.add(P.body, k ? "dial_b" : "dial_a", V(x - .8f, -2.8f, B - 2.8f), V(x + .8f, 2.8f, B + 2.8f), .022f, [=](V p) { return dial(p, k); }).tube({V(x - .6f, 0, B), V(x + .6f, 0, B)}).detail([=](V p) { float d = dial(p, k), e = std::fabs(p.x - x); if (e > .30f) d += .035f * weave(turned(p) * 40 / PI) * sat((e - .30f) * 20); return cut_in(d, (*n)(p), .022f); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .5f, .05f); m.col = m.col * .62f; ink(m, s, (*n)(s.p) + .006f, V(.58f, .52f, .40f), .85f); street(s, m, .7f); }).dense(1.3f).solid = false; }
    f.add(P.body, "pointer", V(23.4f, -1.2f, 8.2f), V(26.6f, 0, 9.3f), .02f, [](V p) { V c = round_(25.05f, -.32f, R + .30f); V q = p - c; return Rnd(Rect(q.x, q.y, 1.12f, .06f) - .05f, std::fabs(q.z) - .10f, .04f); }).paint(red_copper(.3f)).loose(.006f).solid = false;
    f.add(P.body, "felt_rear", V(22.0f, -3, B - 3), V(24.2f, 3, B + 3), .035f, [](V p) { return pad(p, 22.62f, 23.92f); }).detail([](V p) { return pad(p, 22.62f, 23.92f) + .030f * grit(p * 14, 805); }).paint(felt(WINE)).loose(.008f).dense(.9f); f.add(P.body, "felt_front", V(35.7f, -3, B - 3), V(37.8f, 3, B + 3), .035f, [](V p) { return pad(p, 36.08f, 37.42f); }).detail([](V p) { return pad(p, 36.08f, 37.42f) + .030f * grit(p * 14, 805); }).paint(felt(WINE)).loose(.008f).dense(.9f);
    f.add(P.body, "fore_sight", V(34.7f, -2.7f, B - 2.7f), V(36.2f, 2.7f, SZ + 1.4f), .022f, hood).detail([](V p) { return hood(p) + dings(p, .008f); }).paint(steel(.65f, Z)).loose(.005f).dense(1.4f); f.add(P.body, "bead", V(35.0f, -.4f, SZ - .4f), V(35.5f, .4f, SZ + .3f), .012f, [](V p) { return len(p - V(35.24f, 0, SZ - .085f)) - .085f; }).paint([](const Spot& s, Matter& m) { m = ceramic(s, V(.70f, .64f, .50f)); }).loose(.004f).solid = false;
    f.add(P.body, "nose", V(37.2f, -2.8f, B - 2.8f), V(MUZZLE + .4f, 2.8f, B + 2.8f), .03f, nose).tube({V(37.3f, 0, B), V(MUZZLE + .2f, 0, B)}).detail([](V p) { return nose(p) + dings(p, .016f); }).paint(cast(.7f, .25f)).dense(1.1f); f.add(P.body, "buffer", V(37.4f, -2.2f, B - 2.2f), V(MUZZLE + .3f, 2.2f, B + 2.2f), .03f, buffer).detail([](V p) { return buffer(p) + .025f * grit(p * 14, 807); }).paint(felt(V(.060f, .052f, .044f))).dense(1.1f);
    vector<Pose> sc; for (int i = 0; i < 4; i++) { float a = (i + .5f) * PI / 2; sc.push_back(on(V(MUZZLE - .01f, 2.11f * std::sin(a), B + 2.11f * std::cos(a)), X, Z)); } screws(f, P.body, "nose_screws", sc, .16f, CHEESE, blue(.6f), 91, false);
    // the hand lies in leather, laced on along the bottom
    auto under = [](V p) { float r = ringed(p), a = PI - std::fabs(turned(p)); return Rnd(max(r - R - .20f, R - .02f - r), max(In(p.x, 26.72f, 34.42f), (a - 1.80f) * R), .07f); };
    f.add(P.body, "sleeve", V(26.2f, -2.8f, B - 2.8f), V(34.9f, 2.8f, B + 1.4f), .03f, under).detail([=](V p) { float d = under(p), a = PI - std::fabs(turned(p)), e = min((1.80f - a) * R, min(p.x - 26.72f, 34.42f - p.x)), run = e == (1.80f - a) * R ? p.x : (PI - std::fabs(turned(p))) * R; d += .028f * ramp(.05f, .02f, std::fabs(e - .26f)); d -= .040f * ramp(.055f, .02f, std::fabs(e - .26f)) * ramp(.2f, .45f, weave(run / .42f)); d += .05f * ramp(.07f, .02f, std::fabs(a * R)); return d + .010f * cloud(p * 2.4f, 4, 841) + .008f * grit(p * 9, 843); })
        .paint([](const Spot& s, Matter& m) { m = leather(s, V(.150f, .070f, .034f), .55f); float a = PI - std::fabs(turned(s.p)), e = min((1.80f - a) * R, min(s.p.x - 26.72f, 34.42f - s.p.x)); if (std::fabs(e - .26f) < .05f) m.col = mix(m.col, V(.36f, .30f, .19f), .55f); polish(m, s, V(30, 0, B - 2.4f), 4, .5f); street(s, m, .85f); }).loose(.007f);
    vector<V> lace; for (int i = 0; i <= 16; i++) lace.push_back(V(27.3f + i * .41f, (i & 1 ? .34f : -.34f), B - R - .24f)); auto cord = std::make_shared<Cord>(lace, .075f, 6); f.add(P.body, "lace", cord->lo, cord->hi, .02f, [=](V p) { return max((*cord)(p), cord->ends(p)); }).tube(cord->c, V(0, 0, 1)).paint(twine()).loose(.006f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("compline", argc, argv); sooty = {{MUZZLE, 1.5f, .75f}, {13.6f, 3.2f, .32f, 5.6f, 8}}; HELD[1] = V(30, 0, 4.0f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.55f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    receiver(f, P); housing_(f, P.body, blue(.6f), 31); grip(f, P.body, TAPED, blue(.6f)); trigger_group(f, P.body, P.trigger, steel(.8f)); lever(f, P.selector, H, bare(.35f)); witness_glass(f, W, P.body, P.witness, P.glass, V(1, .40f, .07f), .66f);
    ring_sight(f, P.body, SX, SZ, TOP - .03f, steel(.7f, Z)); carrier(f, P); side_bolt(f, P.bolt, 1.22f, bare(.4f, Z)); stick(f, P.mag, 1.96f, 1.12f, -8.6f, .5f, blue(.75f, Z), cast(.7f, .05f), "10", 3);
    f.add(P.mag, "sole", V(14.4f, -1.7f, -10.0f), V(19.8f, 1.7f, -8.5f), .03f, [](V p) { return Rnd(Rnd(std::fabs(p.x - 17.1f) - 2.05f, std::fabs(p.y) - 1.22f, .4f), In(p.z, -9.62f, -8.90f), .16f); }).detail([](V p) { return Rnd(Rnd(std::fabs(p.x - 17.1f) - 2.05f, std::fabs(p.y) - 1.22f, .4f), In(p.z, -9.62f, -8.90f), .16f) + .030f * grit(p * 14, 805); }).paint(felt(WINE)).loose(.008f).dense(.8f);
    notes(f, MUZZLE, SX, SZ); return f.run();
}
