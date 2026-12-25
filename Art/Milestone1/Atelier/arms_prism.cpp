// PRISM. It was the signal lamp on the coal quay, and it talked to ships. It has one word left and two ways of saying it: into every corner of a
// room, or down one line as far as one can see. Whoever holds the trigger closes the shutter in front of the glass, and the brass ring on its
// neck turns along and shows how far it has come. Eight glass fuses stand in the box underneath; every word burns one of them.
//   forge.sh arms_prism [mesh bake paint look size=4096 shot=hip,aim small]
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"

static const float H = 2.06f, TOP = 9.35f, EYE = 13.5f; static const V S0(-5.95f, 0, 6.15f), S1(-.2f, 0, 9.85f); static const Slope W(S0, S1, .55f, 6.3f);
static const float N0 = 22.5f, N1 = 34.9f, RN = 2.72f, R0 = 35.2f, R1 = 38.0f, RR = 3.58f, L0 = 39.1f, L1 = 48.9f, RL = 3.30f, Z0 = 49.1f, Z1 = 52.1f, RB = 4.45f, END = 56.4f;    // the neck, the ring, the glass, the shutter, the hood
static const float CROWN = B + RN + 1.30f;                                                              // the top of the chimney
static const V LIGHT(1, .46f, .085f);

static Matter grey(const Spot& s, float worn) { Matter m = enamel(s, V(.046f, .058f, .064f), worn, V(.150f, .046f, .024f), .40f); m.col = m.col * (1 + .10f * cloud(s.p * .7f, 3, 971)); return m; }      // the grey of ships, over red lead
static Coat sea(float worn = .55f) { return [=](const Spot& s, Matter& m) { m = grey(s, worn); street(s, m, .95f); }; }
static float turn_of(V p) { return std::atan2(p.y, p.z - B); }                                          // 0 on top, growing to the right

static float casing(V p) {
    static const vector<V> side = {V(-6.3f, 3.2f, 0), V(-6.3f, 5.6f, 0), V(S0.x, S0.z, 0), V(S1.x, S1.z, 0), V(1.0f, S1.z, 0), V(2.7f, TOP, 0), V(22.2f, TOP, 0), V(22.9f, 8.6f, 0), V(22.9f, 3.7f, 0), V(21.9f, 2.8f, 0), V(-5.5f, 2.8f, 0)};
    float y = std::fabs(p.y), s = dot(p - S0, W.N), d = Rnd(Poly2(p.x, p.z, side), y - H, .40f); d = max(d, (y - H + s + .42f) * .70711f); d = W.bed(d, p);
    // cooling ribs on the right, where nobody lays a hand
    if (p.y > 0) { float x = p.x - 18.4f, k = clampf(std::round(x / .92f), -3, 3), u = x - k * .92f; d = Us(d, Bev(max(std::fabs(u) - .17f, In(p.z, 4.0f, 8.6f)), p.y - H - .30f, .06f), .08f); }
    d = Cut(d, max(ringed(p) - 1.28f, In(p.x, 5.8f, 23.4f)), .03f); d = Cut(d, max(Rect(p.x - 11.4f, p.z - 7.3f, 3.6f, .06f) - .3f, 1.f - p.y), .04f); return Cut(d, max(Rect(p.x - 16.6f, p.y, 3.05f, 1.35f), p.z - 6), .03f);
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.6f, d = Bev(Rnd(std::fabs(x) - 2.95f, y - 1.68f, .35f), In(p.z, -.9f, 3.4f), .06f); d = Us(d, Bev(Rnd(std::fabs(x) - 3.2f, y - 1.93f, .5f), In(p.z, -.95f, -.15f), .12f), .12f);
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 2.68f, 1.26f) - .05f), .14f * sat(.1f - p.z) + .02f);
}
static float lid(V p) {  // a cover on the left, with a rolled rim
    float r = Rect(p.x - 7.0f, p.z - 6.2f, 4.75f, 1.85f) - .55f, d = Bev(r, In(p.y, -H - .26f, -H + .3f), .07f); return Us(d, max(std::fabs(r + .30f) - .16f, In(p.y, -H - .38f, -H)), .10f);
}
static void receiver(Forge& f, const Parts& P) {
    Ink scale = witness_scale(W), sf = mark(V(-1.6f, -H, 5.0f), -X, Z, .055f), name = mark(V(6.95f, -H - .26f, 6.2f), -X, Z, .20f), tag = mark(V(17.0f, -H - .10f, 7.0f), -X, Z, .034f); name->text("PRISM", 0, -.74f, 1.48f, 1).press();
    sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press(); tag->text("LAMP, SIGNAL No 3", 0, .52f, .30f, 1).text("COAL QUAY", 0, -.02f, .30f, 1).text("ONE WORD AT A TIME", 0, -.56f, .24f, 1).frame(-2.02f, -.80f, 2.02f, 1.02f).press();
    f.add(P.body, "casing", V(-6.8f, -2.6f, 2.4f), V(23.4f, 2.9f, 10.4f), .03f, casing).detail([=](V p) { float d = casing(p); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); return d + dings(p, .018f, 1.3f) + .5f * cast_skin(p); }).paint([=](const Spot& s, Matter& m) {
        sea(.52f)(s, m); ink(m, s, (*scale)(s.p) + .006f, V(.50f, .46f, .36f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.50f, .44f, .32f), .8f); polish(m, s, V(9, 1.9f, 7.4f), 2.4f, .5f); }).dense(1.15f).solid = false;
    f.add(P.body, "lid", V(1.4f, -H - .7f, 3.4f), V(12.6f, -1.5f, 9.0f), .025f, lid).detail([=](V p) { return raise(lid(p), (*name)(p), .085f) + dings(p, .012f); }).paint([=](const Spot& s, Matter& m) { sea(.62f)(s, m); float n = (*name)(s.p); if (n < .02f && s.g.y < -.5f) { Matter b = bronze(s, .85f, .10f); lay(m, b, ramp(.02f, -.03f, n) * (.70f + .3f * ramp(-.2f, .5f, cloud(s.p * 2, 3, 972)))); } }).dense(1.35f);
    auto ear = [](V p) { float d = 9; for (float x : {4.0f, 10.0f}) { V q(p.x - x, p.y + H + .36f, p.z - 8.62f); d = min(d, Us(Bev(len(q.x, q.z) - .34f, In(q.y, -.34f, .3f), .05f), Rnd(Rect(q.x, q.z, .74f, .14f) - .10f, In(q.y, -.66f, -.12f), .08f), .12f)); } return d; };      // two wing nuts keep it shut
    f.add(P.body, "wing_nuts", V(3.0f, -H - 1.3f, 8.0f), V(11.0f, -1.8f, 9.3f), .02f, ear).paint(cast(.85f, .18f)).dense(1.4f).solid = false;
    auto hinge = [](V p) { float d = 9; for (float x : {4.0f, 10.0f}) d = min(d, RodX(p, -H - .28f, 3.72f, .27f, x - .8f, x + .8f, .05f)); return d; }; f.add(P.body, "lid_hinges", V(2.9f, -H - .8f, 3.3f), V(11.1f, -1.7f, 4.2f), .02f, hinge).paint(cast(.8f, .2f)).solid = false;
    auto plate = [](V p) { return Bev(Rect(p.x - 17.0f, p.z - 7.1f, 2.10f, .98f) - .10f, In(p.y, -H - .10f, -H + .2f), .03f); };
    f.add(P.body, "tag", V(14.5f, -H - .3f, 5.8f), V(19.5f, -1.7f, 8.4f), .018f, plate).detail([=](V p) { return cut_in(plate(p), (*tag)(p), .018f) + dings(p, .010f); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .72f, .14f); street(s, m, .7f); ink(m, s, (*tag)(s.p) + .008f, V(.018f, .016f, .014f), .94f); }).dense(1.7f);
    screws(f, P.body, "tag_pins", {on(V(15.05f, -H - .10f, 7.1f), -Y), on(V(18.95f, -H - .10f, 7.1f), -Y)}, .11f, ROUND, cast(.8f, .1f), 41, false);
    f.add(P.body, "well", V(12.9f, -2.3f, -1.4f), V(20.4f, 2.3f, 3.8f), .03f, well).detail([](V p) { return well(p) + dings(p, .012f); }).paint(sea(.72f));
    screws(f, P.body, "casing_screws", {on(V(-5.3f, -H, 4.3f), -Y), on(V(21.6f, -H, 3.6f), -Y), on(V(21.6f, -H, 8.7f), -Y), on(V(-5.3f, H, 4.3f), Y), on(V(2.2f, H, 5.0f), Y), on(V(22.1f, H, 3.6f), Y), on(V(13.6f, H, 3.6f), Y)}, .27f, CHEESE, blue(.7f), 23);
}
// The neck: once the oil burner stood in here. Its chimney still draws, and three flaps on each side let the heat out after every word.
static Pose flap_at(int i) { float s = i < 3 ? -1.f : 1.f; return aim(V(26.1f + (i % 3) * 2.55f, s * 1.62f, B + RN + .98f), V(0, s, 0), -Z); }
static float neck(V p) {
    float r = ringed(p), d = Bev(r - RN, In(p.x, N0, N1), .10f); for (float x : {23.2f, 34.2f}) d = Us(d, Bev(r - RN - .27f, std::fabs(p.x - x) - .50f, .09f), .06f);
    float c = Rnd(Rnd(std::fabs(p.y) - 1.55f, std::fabs(p.x - 28.65f) - 3.95f, .40f), In(p.z, B, CROWN), .08f); c = Us(c, Bev(Rect(p.x - 28.65f, p.y, 3.7f, 1.45f) - .55f, In(p.z, B, B + RN - .12f), .1f), .25f); d = Us(d, c, .30f);
    for (int i = 0; i < 3; i++) d = Cut(d, max(Rect(p.x - 26.1f - i * 2.55f, p.z - B - RN - .52f, .92f, .34f) - .06f, .95f - std::fabs(p.y)), .04f);
    d = max(d, 1.9f - max(r, max(std::fabs(p.x - 28.65f) - 9, .0f))); return max(d, -max(Rect(p.x - 28.65f, p.y, 3.55f, 1.10f) - .1f, In(p.z, B + 1.2f, CROWN + 1)));
}
static void burner(Forge& f, const Parts& P, int vents, int lamp) {
    Ink dial = mark(V(34.2f, 0, B + RN + .27f), Y, X, .055f, RN + .27f); const float R = RN + .27f, a = .56f; for (int i = -2; i <= 2; i++) dial->line({{i * a * .5f * R, .16f}, {i * a * .5f * R, i & 1 ? .34f : .46f}});
    dial->line({{-a * R - .02f, -.36f}, {-a * R - .30f, .02f}}).line({{-a * R, -.36f}, {-a * R, .04f}}).line({{-a * R + .02f, -.36f}, {-a * R + .30f, .02f}}).line({{a * R, -.38f}, {a * R, .04f}}).press();      // a fan on one side, one line on the other
    f.add(P.body, "neck", V(22, -3.5f, B - 3.4f), V(35.4f, 3.5f, CROWN + .4f), .03f, neck).detail([=](V p) { return cut_in(neck(p), (*dial)(p), .025f) + dings(p, .016f, 1.4f); }).paint([=](const Spot& s, Matter& m) {
        sea(.66f)(s, m); float hot = ramp(1.9f, .2f, std::fabs(s.p.z - B - RN - .5f)) * ramp(5.2f, 3.2f, std::fabs(s.p.x - 28.65f)); heated(m, s, .22f + .45f * hot + .15f * cloud(s.p * .8f, 3, 973), hot * .55f); soot(m, s, hot * .55f); m.heat = hot; ink(m, s, (*dial)(s.p) + .008f, V(.60f, .55f, .42f), .88f); }).dense(1.1f).solid = false;
    auto hat = [](V p) { float x = p.x - 28.65f, r = Rect(x, p.y, 3.55f, 1.15f) - .75f, bow = .30f * (1 - sq_(p.y / 1.9f)); float d = Rnd(r, In(p.z - bow, CROWN + .42f, CROWN + .66f), .10f); d = Us(d, max(std::fabs(r + .02f) - .12f, In(p.z - bow, CROWN + .22f, CROWN + .60f)), .10f); for (float a : {-3.0f, 3.0f}) for (float b : {-1.0f, 1.0f}) d = min(d, RodZ(p, 28.65f + a, b, .22f, CROWN - .6f, CROWN + .5f, .03f)); return d; };
    f.add(P.body, "hat", V(23.8f, -2.4f, CROWN - .8f), V(33.5f, 2.4f, CROWN + 1.3f), .028f, hat).detail([=](V p) { return hat(p) + dings(p, .020f, 1.3f); }).paint([=](const Spot& s, Matter& m) { sea(.75f)(s, m); float low = ramp(CROWN + .5f, CROWN + .2f, s.p.z); soot(m, s, .25f + .7f * low); heated(m, s, .35f, .30f * (1 - low)); m.heat = .6f; }).solid = false;
    const Pose h = flap_at(0); auto flap = [=](V p) { V q = h.in(p); float d = Bev(Rect(q.x - .50f, q.y, .42f, .92f) - .10f, In(q.z, -.02f, .07f), .02f); d = Us(d, Rod(q, V(0, -1.02f, .02f), V(0, 1.02f, .02f), .10f, .02f), .05f); return Us(d, Bev(Rect(q.x - .92f, q.y, .10f, .5f) - .04f, In(q.z, .02f, .22f), .03f), .06f); };
    f.add(vents, "flap", V(24.6f, -2.2f, B + RN - .6f), V(27.6f, -1.2f, B + RN + 1.5f), .02f, flap).detail([=](V p) { return flap(p) + dings(p * 1.6f, .012f); }).paint([=](const Spot& s, Matter& m) { m = copper(s, .62f); m.col = mix(m.col, tint(.55f), .25f); soot(m, s, .25f); m.heat = .8f; street(s, m, .8f); }).dense(1.5f);
    // the fire in it, which one sees through the flaps
    f.add(lamp, "burner", V(24.6f, -1.2f, B + 1.0f), V(32.8f, 1.2f, B + RN + 1.2f), .04f, [](V p) { return Rnd(Rect(p.x - 28.65f, p.y, 3.0f, .55f) - .2f, In(p.z, B + 1.3f, B + RN + .85f), .2f); }).paint([](const Spot& s, Matter& m) { m = matter(V(.12f, .06f, .03f), .8f); m.glow = sat(.62f + .5f * cloud(V(s.p.x * 1.1f, s.p.y, s.p.z * .7f), 4, 974)); }).dense(.7f);
    // a cloth-covered lead from the box to the burner
    auto w = std::make_shared<Cord>(vector<V>{V(12.4f, -1.95f, 8.55f), V(13.4f, -2.75f, 8.62f), V(16.0f, -2.92f, 8.95f), V(19.6f, -2.80f, 9.25f), V(22.4f, -2.72f, 8.75f), V(24.0f, -2.35f, 8.05f)}, .27f, 10);
    f.add(P.body, "lead", w->lo, w->hi, .035f, [=](V p) { return max((*w)(p), w->ends(p)); }).tube(w->c, V(.1f, 1, -.6f)).loose(.008f).detail([=](V p) { float a, t, d = (*w)(p, &a, &t); return d > .3f ? d : max(d - .028f * Cord::braid(a, t, .27f, .14f) + .014f, w->ends(p)); }).paint([=](const Spot& s, Matter& m) {
        float a, t; (*w)(s.p, &a, &t); float b = Cord::braid(a, t, .27f, .14f); int id = int(std::floor(a / .14f + t / (2 * PI) * 13.f)); m = matter(mix(V(.052f, .040f, .026f), V(.150f, .115f, .072f), b) * (1 + .25f * cloud(s.p * 1.3f, 4, 975)), .86f); if (((id % 13) + 13) % 13 < 2) m.col = V(.115f, .032f, .020f) * (.6f + .7f * b); street(s, m); });
    auto gland = [](V p, V at, V dir) { V q = p - at; float h = dot(q, dir), r = len(q - dir * h); return min(Bev(r - .56f, In(h, -.1f, .42f), .05f), Bev(r - .44f, In(h, .3f, .85f), .10f)); };
    const V a0(12.55f, -2.02f, 8.55f), d0 = unit(V(.55f, -1, .05f)), a1(23.85f, -2.42f, 8.08f), d1 = unit(V(-1, -.42f, .52f)); f.add(P.body, "glands", V(11.6f, -3.6f, 7.2f), V(24.6f, -1.4f, 9.8f), .025f, [=](V p) { return min(gland(p, a0, d0), gland(p, a1, d1)); }).paint(cast(.75f, .22f)).dense(1.2f).solid = false;
}
static void ring_(Forge& f, int ring) {  // drawn wide open: the tooth points to the fan
    static const float A = -.56f; auto body = [](V p) { float r = ringed(p), d = Bev(max(r - RR, RN - .3f - r), In(p.x, R0, R1), .10f); for (float x : {R0 + .52f, R1 - .52f}) d = max(d, .07f - len(r - RR, p.x - x)); float t = turn_of(p) - A, w = (t - std::round(t / (2 * PI)) * 2 * PI) * RR; float tooth = Bev(std::fabs(w) - .24f - .16f * sat((p.x - R0) * .8f), max(r - RR - .36f, max(RR - .3f - r, In(p.x, R0 - .52f, R0 + 1.15f))), .07f); return Us(d, tooth, .10f); };
    f.add(ring, "ring", V(R0 - .8f, -RR - .7f, B - RR - .7f), V(R1 + .3f, RR + .7f, B + RR + .7f), .025f, body).detail([=](V p) { float r = ringed(p), t = turn_of(p); return body(p) + .035f * sat((r - RR + .16f) * 12) * ramp(R0 + .60f, R0 + .68f, p.x) * ramp(R1 - .60f, R1 - .68f, p.x) * knurl(p.x, t * RR, .2163f) + dings(p, .008f); }).paint([=](const Spot& s, Matter& m) {
        m = bronze(s, .80f, .08f); float t = turn_of(s.p) - A, w = (t - std::round(t / (2 * PI)) * 2 * PI) * RR; if (std::fabs(w) < .13f && ringed(s.p) > RR + .28f) lay(m, matter(V(.30f, .030f, .018f), .55f), .85f); street(s, m, .9f); }).dense(1.35f).solid = false;
}
static float rib(float x) {  // the outside of the glass: a belt in the middle, prisms on both sides that lean towards it
    float u = std::fabs(x - (L0 + L1) * .5f); if (u < 1.35f) return RL + .20f * (1 - sq_(u / 1.35f)); float t = (u - 1.35f) / .70f; t -= std::floor(t); return RL - .02f - .30f * t;
}
static void glass_(Forge& f, const Parts& P, int lamp) {
    auto drum = [](V p) { float r = ringed(p); return Bev(max(r - rib(p.x), 2.62f - r), In(p.x, L0, L1), .03f) * .82f; };
    f.add(P.glass, "prisms", V(L0 - .3f, -RL - .5f, B - RL - .5f), V(L1 + .3f, RL + .5f, B + RL + .5f), .03f, drum).tube({V(L0 - .4f, 0, B), V(L1 + .4f, 0, B)}, -Z).glass().dense(.9f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.120f, .055f, .014f)); float e = min(s.p.x - L0, L1 - s.p.x); lay(m, matter(V(.045f, .026f, .012f), .7f), ramp(.8f, .1f, e + .5f * cloud(s.p * 1.3f, 4, 976)) * .6f); m.mask *= .8f; });
    // what burns behind it: three wires round a clay rod
    auto wire = [](V p) { float r = ringed(p), t = turn_of(p), u = p.x - 40.4f, k = u / 2.4f * 3 - t * 3 / (2 * PI), w = (k - std::round(k)) * 2.4f / 3; return max(Us(r - .78f, len(r - .98f, w * .92f) - .20f, .08f), In(p.x, 40.3f, 47.7f)); };
    f.add(lamp, "wires", V(39.9f, -1.6f, B - 1.6f), V(48.1f, 1.6f, B + 1.6f), .03f, wire).paint([](const Spot& s, Matter& m) { float r = ringed(s.p), on_ = ramp(.84f, 1.0f, r); m = matter(mix(V(.32f, .28f, .22f), V(.20f, .10f, .05f), on_), .7f); m.glow = sat(.30f + .70f * on_ + .15f * grit(s.p * 2.3f, 977)); }).dense(.7f);
    // the cage
    auto cage = [](V p) { float r = ringed(p), d = min(Bev(max(r - RL - .40f, 2.3f - r), In(p.x, R1 + .12f, L0 + .34f), .08f), Bev(max(r - RL - .40f, 2.3f - r), In(p.x, L1 - .34f, Z0 + .2f), .08f)); float t = (turn_of(p) / (2 * PI) * 6) + .5f, w = (t - std::round(t)) * 2 * PI / 6; V q(p.x, r * std::sin(w), r * std::cos(w)); return min(d, Us(RodX(q, 0, RL + .62f, .20f, R1 + .2f, Z0 + .3f, .02f), min(RodX(q, 0, RL + .56f, .36f, R1 + .2f, L0 + .30f, .06f), RodX(q, 0, RL + .56f, .36f, L1 - .30f, Z0 + .2f, .06f)), .06f)); };
    f.add(P.body, "cage", V(R1 - .1f, -RL - 1.2f, B - RL - 1.2f), V(Z0 + .5f, RL + 1.2f, B + RL + 1.2f), .028f, cage).detail([=](V p) { return cage(p) + dings(p, .012f); }).paint([](const Spot& s, Matter& m) { cast(.70f, .30f)(s, m); m.heat = .35f; }).dense(1.1f).solid = false;
}
// The shutter: eight leaves, each on a pin of its own. One turns, all turn.
static const float RI = 3.62f, X0 = 50.6f; static Pose leaf_at(int k) { float a = k * PI / 4; return aim(V(X0, RI * std::sin(a), B + RI * std::cos(a)), V(0, std::sin(a), std::cos(a)), X); }
static void shutter(Forge& f, const Parts& P, int iris) {
    auto bezel = [](V p) { float r = ringed(p), d = Bev(max(r - RB, 3.04f - r), In(p.x, Z0, Z1), .14f); d = Us(d, Bev(r - RB - .22f, In(p.x, Z0 + .3f, Z0 + 1.0f), .08f), .08f); d = Cut(d, max(In(p.x, X0 - .50f, X0 + .50f), r - 4.26f), .02f); for (float x : {Z1 - .55f, Z1 - .85f}) d = max(d, .06f - len(r - RB, p.x - x)); return d; };
    f.add(P.body, "bezel", V(Z0 - .3f, -RB - .6f, B - RB - .6f), V(Z1 + .3f, RB + .6f, B + RB + .6f), .028f, bezel).detail([=](V p) { return bezel(p) + dings(p, .012f); }).paint([](const Spot& s, Matter& m) { if (ringed(s.p) < 4.3f && std::fabs(s.p.x - X0) < .6f) { m = phosphate(s, .4f); grime(m, s, .8f, .9f); } else { m = bronze(s, .76f, .14f); street(s, m, .9f); } }).dense(1.05f).solid = false;
    auto leaf = [](V p) { float r = ringed(p), t = turn_of(p); if (t < -.6f) t += 2 * PI; const float far = 175 * PI / 180; float x = X0 + (sat(t / far) - .5f) * .62f, end = max(-t, t - far) * RI; float d = Rnd(std::fabs(r - RI) - .57f, end, .42f); d = min(d, len(p.y, p.z - B - RI) - .50f); return max(d, (std::fabs(p.x - x) - .036f) * .97f); };
    f.add(iris, "leaf", V(X0 - .55f, -1.2f, B - 4.7f), V(X0 + .55f, 4.7f, B + 4.7f), .022f, leaf).paint([](const Spot& s, Matter& m) { m = blued(s, .60f, Y); float a = scratch(s, .8f, .010f, .6f, .1f, 2, 978); m.rough -= .12f * a; soot(m, s, .25f); m.heat = .5f; }).dense(.9f).solid = false;
    vector<Pose> pins; for (int k = 0; k < 8; k++) { float a = (k + .5f) * PI / 4; pins.push_back(on(V(Z1, 3.86f * std::sin(a), B + 3.86f * std::cos(a)), X, Z)); } screws(f, P.body, "bezel_screws", pins, .22f, CHEESE, blue(.7f), 201);
    // a short hood, longer above than below, so that nobody on the quay is blinded by it
    auto hood = [](V p) { float r = ringed(p), end = END - 1.75f + 1.75f * std::cos(turn_of(p)), d = Bev(std::fabs(r - 4.16f) - .085f, In(p.x, Z1 - .5f, end), .02f); return Us(d, len(r - 4.20f, (p.x - end) * .92f) - .17f, .06f); };
    f.add(P.body, "hood", V(Z1 - .9f, -4.8f, B - 4.8f), V(END + .5f, 4.8f, B + 4.8f), .03f, hood).tube({V(Z1 - 1, 0, B), V(END + .6f, 0, B)}).detail([=](V p) { return hood(p) + dings(p, .030f, 1.7f); }).paint([=](const Spot& s, Matter& m) { sea(.72f)(s, m); bool in = dot(s.g, V(0, s.p.y, s.p.z - B)) < 0; if (in) { m = matter(V(.026f, .024f, .023f), .82f); soot(m, s, .8f); m.heat = .6f; } else soot(m, s, .6f * ramp(END - 2.2f, END, s.p.x)); }).loose(.007f).solid = false;
}
static void fore(Forge& f, const Parts& P) {
    auto wood = [](V p) { float t = ramp(27, 34.6f, p.x), d = Rnd(Box2(p.y, p.z - 2.72f, 2.46f - .16f * t, 1.56f - .12f * t, 1.15f), In(p.x, 23.3f, 34.7f), .45f); d = Ds(d, ringed(p) - RN - .03f, .06f); return Ds(d, max(len(std::fabs(p.y) - 2.72f, p.z - 3.05f) - .42f, In(p.x, 24.8f, 33.2f)), .18f); };
    f.add(P.body, "fore_end", V(22.9f, -2.9f, .8f), V(35.1f, 2.9f, 5.2f), .035f, wood).detail([=](V p) { return wood(p) + dings(p, .020f, 1.4f); }).paint([=](const Spot& s, Matter& m) { m = walnut(s, X, .70f); m.col = m.col * V(.80f, .72f, .64f); polish(m, s, V(28.5f, s.p.y, 1.8f), 6, .8f); street(s, m, .85f); }).loose(.007f);
    // small stuff wound round it, the way sailors do when a watch is long
    Fn under = [=](V p) { return min(wood(p), ringed(p) - RN - .02f); }; auto cord = [=](V p, bool fine) { float u = under(p), d = 9; for (float x0 : {24.4f, 32.2f}) { float t = std::atan2(p.y, p.z - 4.0f) / (2 * PI), s = (p.x - x0) / .30f + t, k = s - std::round(s); d = min(d, Is(len(k * .30f, u - .10f) - .145f + (fine ? .02f * weave(t * 34 + k * 1.2f) : 0.f), In(p.x, x0 - .05f, x0 + 1.75f), .04f)); } return d; };
    f.add(P.body, "cord", V(24.0f, -3.4f, .7f), V(34.4f, 3.4f, B + 3.2f), .03f, [=](V p) { return max(cord(p, false), p.z - B - 2.3f); }).detail([=](V p) { return max(cord(p, true), p.z - B - 2.3f); }).paint(twine()).loose(.008f).dense(1.1f).solid = false;
    loop(f, P.body, "sling_loop", V(35.0f, -.2f, 2.95f), bare(.55f, Z)); ring_sight(f, P.body, 9.6f, EYE, TOP - .04f, cast(.62f, .20f));
    // the blade in front, on a saddle that is screwed to the shutter's ring
    const float x = 50.6f, foot = B + RB; auto side = shape({{x - 1.9f, foot - .4f}, {x - .75f, foot + .75f}, {x - .55f, EYE - .95f}, {x + .55f, EYE - .95f}, {x + .75f, foot + .75f}, {x + 1.9f, foot - .4f}});
    auto blade = [=](V p) { float d = Bev(Poly2(p.x, p.z, *side), std::fabs(p.y) - mix(.80f, .34f, ramp(foot, foot + 1.1f, p.z)), .07f); V q = p - V(x, 0, EYE); float e = len(q.y, q.z), ear = Bev(max(e - 1.02f, .80f - e), max(std::fabs(q.x) - .62f + .22f * sat(q.z), q.z - .55f), .04f); d = Us(d, ear, .10f); d = Us(d, Bev(max(ringed(p) - RB - .24f, RB - .1f - ringed(p)), Rect(p.x - x, p.y, 1.30f, 1.75f) - .15f, .08f), .10f); return min(d, Bev(len(q.x, q.y) - .10f, In(q.z, -1.1f, 0), .015f)); };
    f.add(P.body, "saddle", V(x - 2.4f, -2.4f, foot - 1.0f), V(x + 2.4f, 2.4f, EYE + 1.1f), .025f, blade).detail([=](V p) { return blade(p) + dings(p, .008f); }).paint(cast(.66f, .2f)).loose(.005f);
    vector<Pose> s_; for (float a : {-.30f, .30f}) for (float u : {-.95f, .95f}) { V n(0, std::sin(a), std::cos(a)); s_.push_back(on(V(x + u, 0, B) + n * (RB + .24f), n, X)); } screws(f, P.body, "saddle_screws", s_, .17f, ROUND, bare(.4f), 151, false);
}
// Eight glass fuses, four to a side, in a carrier of brass and iron.
static void fuses(Forge& f, const Parts& P) {
    static const float ZZ[4] = {-2.25f, -4.65f, -7.05f, -9.45f}; auto near_ = [](V p, float& u) { float d = 9; for (float z : ZZ) { float r = len(std::fabs(p.y) - .80f, p.z - z); if (r < d) d = r; } u = p.x - 16.6f; return d; };
    auto frame = [](V p) { V q(p.x - 16.6f, p.y, p.z); float d = Rnd(Rect(q.x, q.y, 2.28f, .86f) - .3f, In(q.z, -1.0f, 3.0f), .05f); d = Us(d, Rnd(Rect(q.x, q.y, 2.62f, 1.36f) - .3f, In(q.z, -1.25f, -.92f), .08f), .08f); d = min(d, Rnd(Rect(q.x, q.y, 2.62f, 1.36f) - .3f, In(q.z, -11.5f, -10.55f), .14f)); d = min(d, Bev(Rect(std::fabs(q.x) - 2.62f, q.y, .11f, 1.20f) - .02f, In(q.z, -11, -1), .02f)); for (float z : {-3.45f, -5.85f, -8.25f}) d = min(d, Bev(Rect(q.x, q.y, 2.6f, 1.30f), std::fabs(q.z - z) - .07f, .02f)); return Us(d, Bev(std::fabs(q.y) - .10f, max(std::fabs(q.x) - 2.6f, In(q.z, -11, -1)), .02f), .05f); };
    Ink n = mark(V(16.6f - 2.75f, 0, -5.85f), -Y, Z, .06f); n->text("8", 0, -.62f, 1.24f, 1).press();
    f.add(P.mag, "carrier", V(13.4f, -2.0f, -11.9f), V(19.8f, 2.0f, 3.4f), .03f, frame).detail([=](V p) { return cut_in(frame(p), (*n)(p), .02f) + dings(p, .012f); }).paint([=](const Spot& s, Matter& m) { if (s.p.z < -10.4f || (s.p.z < -.88f && s.p.z > -1.3f)) { m = bronze(s, .70f, .16f); street(s, m, .9f); } else steel(.75f, Z)(s, m); ink(m, s, (*n)(s.p) + .01f, V(.52f, .47f, .36f), .8f); }).dense(.95f).solid = false;
    f.add(P.mag, "caps", V(13.6f, -1.9f, -10.6f), V(19.6f, 1.9f, -1.2f), .028f, [=](V p) { float u, r = near_(p, u), e = std::fabs(u); float d = Bev(r - .84f, In(e, 1.78f, 2.50f), .07f); return max(d, .06f - len(r - .84f, e - 2.05f)); }).paint([](const Spot& s, Matter& m) { m = bronze(s, .86f, .06f); street(s, m, .7f); }).dense(1.0f).solid = false;
    f.add(P.mag, "sparks", V(14.6f, -1.6f, -10.2f), V(18.6f, 1.6f, -1.6f), .03f, [=](V p) { float d = 9; for (float z : ZZ) for (float s : {-1.f, 1.f}) { V q(p.x - 16.6f, p.y - s * .80f, p.z - z); float r = len(q.y, q.z); if (r > .75f) { d = min(d, r - .42f); continue; } float t = std::atan2(q.z, q.y), k = q.x / .62f - t / (2 * PI), w = (k - std::round(k)) * .62f, thin = .80f + .20f * std::cos(q.x * 1.7f); d = min(d, max(len(r - .30f * thin, w * .93f) - .085f, std::fabs(q.x) - 1.80f)); d = min(d, max(r - .075f, std::fabs(q.x) - 1.86f)); } return d; }).paint([](const Spot& s, Matter& m) { float hot = ramp(1.75f, .9f, std::fabs(s.p.x - 16.6f)); m = matter(V(.20f, .10f, .04f), .6f); m.glow = sat((.35f + .65f * hot) * (.85f + .3f * grit(s.p * 2.6f, 979))); }).dense(.8f).solid = false;
    f.add(P.mag, "bulbs", V(14.4f, -1.9f, -10.6f), V(18.8f, 1.9f, -1.2f), .03f, [=](V p) { float u, r = near_(p, u); return Bev(max(r - .76f, .64f - r), std::fabs(u) - 1.84f, .01f); }).glass().paint([](const Spot& s, Matter& m) { m = glass(s, V(.090f, .046f, .015f)); m.mask *= .6f; }).dense(.9f).solid = false;
    // a leather tongue to pull it out by
    auto strap = std::make_shared<vector<V>>(xz({{15.3f, -11.0f}, {15.0f, -12.0f}, {15.7f, -13.1f}, {17.0f, -13.2f}, {17.9f, -12.2f}, {17.8f, -11.0f}}, 8)); auto pull = [=](V p) { return Rnd(Curve(V(p.x, 0, p.z), *strap, .11f), std::fabs(p.y) - .62f, .05f); }; f.add(P.mag, "tongue", V(14.4f, -1.0f, -13.8f), V(18.6f, 1.0f, -10.6f), .028f, pull).paint(hide(V(.120f, .052f, .026f), .7f)).loose(.008f).solid = false;
}
int main(int argc, char** argv) {
    Forge f("prism", argc, argv); f.budget[0] = 76000; f.budget[1] = 20000; f.budget[2] = 5600; sooty = {{END, 2.2f, .6f}, {28.65f, 4, .25f, 9.4f, 12}}; HELD[1] = V(29, -2, 1.9f); Parts P = parts(f, W); f.parts[P.selector].joint = turn(V(-1.6f, -H, 5.0f), 0); f.parts[P.selector].seats = {f.parts[P.selector].joint};
    int lamp = f.part("lamp"), ring = f.part("focus", turn(V(R0 + 1.4f, 0, B), 0), V(-1, 0, 0), 0, 64), iris = f.part("iris", leaf_at(0), V(-1, 0, 0), 0, 43.5f), vents = f.part("vents", flap_at(0), V(0, -1, 0), 0, 58); f.parts[iris].seats.clear(); f.parts[vents].seats.clear(); for (int k = 0; k < 8; k++) f.parts[iris].seats.push_back(leaf_at(k)); for (int i = 0; i < 6; i++) f.parts[vents].seats.push_back(flap_at(i));
    // half closed in the pictures; a leaf that nobody can see would be thrown away
    { const float c = std::cos(24 * PI / 180), s = std::sin(24 * PI / 180); for (int k = 0; k < 8; k++) { Pose q = leaf_at(k); auto spin_ = [&](V v) { return V(v.x, v.y * c + v.z * s, v.z * c - v.y * s); }; for (V& a : q.m) a = spin_(a); f.parts[iris].shown.push_back(q); } }
    receiver(f, P); burner(f, P, vents, lamp); ring_(f, ring); glass_(f, P, lamp); shutter(f, P, iris); fore(f, P); fuses(f, P);
    housing_(f, P.body, sea(.7f), 31); grip(f, P.body, TAPED, steel(.7f, Z)); trigger_group(f, P.body, P.trigger, cast(.7f, .2f)); lever(f, P.selector, H, cast(.8f, .2f)); witness_glass(f, W, P.body, P.witness, P.glass, LIGHT, .66f); side_bolt(f, P.bolt, 1.20f, cast(.85f, .1f)); wire_stock(f, P.body, -6.7f, sea(.8f), twine());
    notes(f, END, 9.6f, EYE); f.shots.push_back({"shutter", V(92, -26, 17), V(50, 0, B), 24}); f.shots.push_back({"neck", V(12, -26, 26), V(33, 0, 8), 40}); f.shots.push_back({"fuses", V(-2, -30, 2), V(16.6f, 0, -4.5f), 36}); f.shots.push_back({"lens", V(26, -26, 20), V(44, 0, B), 38}); return f.run();
}
