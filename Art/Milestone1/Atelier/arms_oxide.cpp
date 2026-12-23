// OXIDE. It feeds a copper slug between two electrodes in a glass chamber, burns it, and blows the green fire down a
// ceramic-lined barrel. Six copper flaps on the vent block let the heat out after every shot.
//   forge.sh arms_oxide [mesh bake paint look size=4096 shot=hip,aim hands]
// Gun space: x along the barrel, y to the right, z up, centimetres, origin in the right palm.
#include <memory>
#include "forge.inl"
#include "grip.inl"
using namespace forge;

static const float B = 6.4f;                       // height of the bore
static const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
typedef std::shared_ptr<Mark> Ink;
static Ink mark(V at, V right, V up, float line, float wrap = 0) { return std::make_shared<Mark>(at, right, up, line, wrap); }
static float Side(float y, float s) { return s - std::fabs(y); }                                   // below 0 beyond s on both sides
static float ringed(V p) { return len(p.y, p.z - B); }                                             // distance from the bore
static float hump(float x, float a, float w) { return std::exp(-sq_((x - a) / w)); }

// ------------------------------------------------------------------------------------------------ paint shared by the whole gun
struct Stripe { Pose at; V plate, screw; float r; }; static vector<Stripe> stripes;                // paint across screw and plate; out of line where somebody turned the screw
static void street(const Spot& s, Matter& m, float much = 1) {                                     // what a year on the road does to all of it
    float up = ramp(.1f, .9f, s.g.z); rain(m, s, .5f * much); grime(m, s, .62f * much, .45f);
    float fire = hump(s.p.x, 74.6f, 3.2f) * .95f + hump(s.p.x, 45, 7.5f) * ramp(B - .5f, B + 3, s.p.z) * .42f; if (fire > .03f) soot(m, s, fire);
    float green = (hump(s.p.x, 29, 9) * .55f + hump(s.p.x, 45, 8) * .75f + hump(s.p.x, 74, 2.5f) * .5f) * ramp(.18f, .62f, hollow(s) * .8f + .5f * cloud(V(s.p.x * 1.7f, s.p.y * 1.7f, s.p.z * .7f), 4, 401)); lay(m, matter(mix(V(.075f, .20f, .155f), V(.20f, .36f, .29f), .5f + .5f * grit(s.p * 9, 402)), .88f), green * .55f * much);
    dusting(m, s, (.35f + .35f * up) * much); smear(m, s, .35f * much);
    for (auto& k : stripes) { V q = s.p - k.at.t; if (len2(q) > 1) continue; float h = dot(q, k.at.m[2]); if (std::fabs(h) > .3f) continue; bool in = len2(q - k.at.m[2] * h) < sq_(k.r); V d = in ? k.screw : k.plate; float a = dot(q, d), w = dot(q, cross(k.at.m[2], d)); float e = max(std::fabs(w + .02f * grit(s.p * 6, 403)) - .055f - .015f * grit(s.p * 9, 404), In(a, k.r * .15f, k.r * 1.95f)); if (e < .05f) ink(m, s, e, V(.47f, .36f, .17f), .80f, .55f); }
}
static Coat with(function<Matter(const Spot&)> base, float dirt = 1) { return [=](const Spot& s, Matter& m) { m = base(s); street(s, m, dirt); }; }
static Coat steel(float worn = .42f, V dir = X) { return with([=](const Spot& s) { return phosphate(s, worn, dir); }); }
static Coat blue(float worn = .4f, V dir = X) { return with([=](const Spot& s) { return blued(s, worn, dir); }); }
static Coat bare(float dull = .35f, V dir = X) { return with([=](const Spot& s) { return raw_steel(s, dir, dull); }); }
static Coat cast(float worn = .45f, float green = .3f) { return with([=](const Spot& s) { return bronze(s, worn, green); }); }
static Coat red_copper(float old) { return with([=](const Spot& s) { return copper(s, old); }); }
static void heated(Matter& m, const Spot& s, float t, float much, V dir = X) { Matter h = hot_steel(s, t, dir); h.high = 0; lay(m, h, much); }

static void screws(Forge& f, int part, const string& name, vector<Pose> at, float r, int kind, Coat coat, uint32_t seed = 3, bool painted = true) {
    auto k = std::make_shared<Screws>(at, r, kind, seed);
    if (painted) for (auto& q : k->at) { uint32_t h = seed++ * 7919; float a = chance(h) * 2 * PI, b = a + (chance(h) < .25f ? .35f + .8f * chance(h) : .05f * chance(h)); if (chance(h) < .75f) stripes.push_back({q, q.m[0] * std::cos(a) + q.m[1] * std::sin(a), q.m[0] * std::cos(b) + q.m[1] * std::sin(b), r}); }
    f.add(part, name, k->lo, k->hi, r > .3f ? .02f : .016f, [=](V p) { return (*k)(p); }).detail([=](V p) { return (*k)(p, true); }).paint(coat).loose(.0045f).solid = false;
}
static V reach(const Fn& d, V from, V dir) { for (int i = 0; i < 80; i++) { float e = d(from); if (e < .0005f) break; from = from + dir * e; } return from; }                   // walks onto a surface
static vector<V> xz(std::initializer_list<array<float, 2>> k, int n) { vector<V> v; for (auto& a : k) v.push_back(V(a[0], 0, a[1])); return Spline(v, n); }

// ------------------------------------------------------------------------------------------------ receiver
// The cab: the sloped rear of the receiver, with the witness glass lying in it, turned to the shooter's eye.
static const V C0(-5.6f, 0, 7.3f), C1(3.3f, 0, 11.2f), SD = unit(C1 - C0), SN(-SD.z, 0, SD.x);
static V on_glass(float s, float up = 0) { return C0 + SD * (s + .85f) + SN * (.15f + up); }

static float frame(V p) {
    static const vector<V> rear = {V(-6.2f, 4.2f, 0), V(-6.2f, 6.75f, 0), V(C0.x, C0.z, 0), V(C1.x, C1.z, 0), V(4.4f, C1.z, 0), V(5.3f, 9.3f, 0), V(6.2f, 9.3f, 0), V(6.2f, 4.2f, 0)};
    float y = std::fabs(p.y), s = dot(p - C0, SN), g = dot(p - on_glass(0), SD), u = dot(p - on_glass(0), SN);
    float a = max(Bev(Poly2(p.x, p.z, rear), y - 2.2f, .06f), max(y - 2.2f + s + .6f, y - 2.2f + p.z - C1.z + .6f) * .70711f);
    float b = Bev(max(In(p.x, 5.3f, 20.8f), max(p.z - 9.7f, 3.4f - p.z)), y - 2.35f, .06f); b = max(b, max(y - 2.35f + p.z - 9.7f + 1.f, std::fabs(p.x - 13.05f) - 7.75f + p.z - 9.7f + .06f) * .70711f);
    float d = min(a, b);
    d = Cut(d, Bev(len(p.y, u - .1f) - .95f, In(g, -.35f, 7.75f), .05f), .06f);                            // the bed of the witness glass
    d = Cut(d, max(Rect(p.x - 13.75f, p.z - 6.6f, 3.25f, 1.3f) - .3f, .8f - p.y), .07f);                   // ejection port
    d = Cut(d, max(Rect(p.x - 11.4f, p.z - 7.3f, 3.6f, .06f) - .3f, 1.f - p.y), .04f);                     // slot of the bolt handle
    d = Cut(d, max(ringed(p) - 1.28f, In(p.x, 5.8f, 21)), .03f);                                           // bolt way
    d = Cut(d, max(Rect(p.x - 16.6f, p.y, 3.5f, 1.3f), p.z - 6), .03f);                                    // the slugs come up through here
    d = Cut(d, Bev(Rect(p.x + .1f, p.z - 6.0f, 4.3f, .75f) - .35f, 2.05f - p.y, .04f), .05f);              // milled pocket, right
    d = Cut(d, max(Rect(p.x - 6.7f, p.z - 6.65f, 5.7f, 1.3f) - .32f, 2.27f + p.y), .02f);                  // seat of the name plate, left
    d = Cut(d, max(Rect(p.x - 18.9f, p.z - 6.6f, .55f, 1.9f) - .2f, Side(p.y, 2.12f)), .04f);              // spanner flats at the front
    return Groove(d, p.z - 4.72f, .08f, .055f);                                                            // where the two halves meet
}
static float housing(V p) {
    static const vector<V> c = {V(-5.7f, 4.6f, 0), V(-5.7f, 3.1f, 0), V(-4.5f, 1.85f, 0), V(10.4f, 1.85f, 0), V(11.6f, 2.5f, 0), V(12.7f, 2.5f, 0), V(12.7f, 4.6f, 0)};
    float d = Slab(p, c, 1.72f, .05f); d = max(d, (std::fabs(p.y) - 1.72f - p.z + 1.85f + .45f) * .70711f); d = Cut(d, max(Rect(p.x - 5.9f, p.y, 1.9f, .42f), p.z - 3.6f), .05f);
    return Cut(d, max(Rect(p.x - 4.4f, p.z - 3.35f, 3.9f, .32f) - .25f, Side(p.y, 1.6f)), .04f);
}
static float well(V p) {
    float y = std::fabs(p.y), x = p.x - 16.65f; float d = Bev(Rnd(std::fabs(x) - 4.05f, y - 1.86f, .35f), In(p.z, -1.1f, 3.7f), .05f); d = min(d, Bev(Rnd(std::fabs(x) - 4.28f, y - 2.12f, .5f), In(p.z, -1.1f, -.35f), .12f));
    d = min(d, Bev(Rnd(std::fabs(x) - 4.05f, y - 2.12f, .3f), In(p.z, 2.7f, 3.7f), .08f)); d = Us(d, Bev(std::fabs(std::fabs(x) - 2.95f) - .22f, max(y - 2.1f, In(p.z, -.5f, 3)), .06f), .12f);
    return Bev(d, -(Rect(p.x - 16.6f, p.y, 3.42f, 1.22f) - .05f), .16f * sat(-p.z) + .02f);
}
static float gripX(V p) { return p.x - (.75f + .27f * (p.z + 1)); }
static float gripShape(V p) {  // the hand is modelled around this section: do not change it
    V q(gripX(p), p.y, p.z); float w = 1.42f + .24f * std::exp(-sq_((p.z + 5.2f) * .33f)), l = 2.12f + .32f * ease(-7, -10.5f, p.z) + .55f * ease(-.6f, 2.6f, p.z), d = (len(q.x / l, q.y / w) - 1) * w; d += .10f * std::cos((p.z + 1.1f) * 2 * PI / 2.35f) * sat(q.x) * ease(-9.4f, -8, p.z);
    float tang = Ext(Box2(p.x + 2.4f, p.z - 1.9f, 2.9f, 1.5f, 1.1f), p.y, 1.35f, .6f); d = Us(d, tang, 1.6f); return Is(d, In(p.z, -10.4f, 3.4f), .25f);
}
static float woodTop(V p) { return p.z - 1.15f - .10f * (p.x + 1); }                                // where the wood of the grip ends

static void receiver(Forge& f, int body, int selector) {
    Ink serial = mark(V(-.1f, 2.05f, 6), X, Z, .034f); serial->text("P-0417", 0, .10f, .42f, 1).text("BAY 7 WORKS", 0, -.42f, .24f, 1).text("*", 2.55f, -.05f, .34f, 1).text("*", -2.55f, -.05f, .34f, 1).press();
    Ink tally = mark(V(-4.35f, -2.2f, 5.95f), -X, Z, .026f); for (int g = 0; g < 2; g++) for (int i = 0; i < 4; i++) { float x = -1.0f + g * 1.0f + i * .19f; tally->line({{x + .02f * i, -.32f + .05f * (i & 1)}, {x + .05f, .33f - .06f * (i % 3)}}); } tally->line({{-1.12f, -.2f}, {-.26f, .16f}}).press();
    Ink proof = mark(V(18.9f, -2.12f, 6.6f), -X, Z, .04f); proof->text("7", 0, .5f, .55f, 1).text("*", 0, -1.1f, .42f, 1).press();
    Ink sf = mark(V(-1.6f, -2.2f, 5.55f), -X, Z, .055f); sf->text("S", 1.12f, -.70f, .40f, 1).text("F", .86f, .72f, .40f, 1).press();
    Ink scale = mark(on_glass(0, -.15f), Y, SD, .030f); for (int i = 0; i <= 20; i++) { float x = 1.35f + i * .235f, l = i % 5 ? .16f : .32f; scale->line({{1.03f, x}, {1.03f + l, x}}).line({{-1.03f, x}, {-1.03f - l, x}}); } scale->press();
    f.add(body, "frame", V(-6.6f, -2.8f, 3), V(21.2f, 2.8f, 11.6f), .03f, frame).detail([=](V p) { float d = frame(p); d = cut_in(d, (*serial)(p), .022f); d = cut_in(d, (*proof)(p), .02f); d = cut_in(d, (*tally)(p), .014f); d = cut_in(d, (*scale)(p), .02f); d = cut_in(d, (*sf)(p), .02f); return d + dings(p, .010f); })
        .paint([=](const Spot& s, Matter& m) { m = phosphate(s, .46f); if ((*serial)(s.p) < 0) m.col = m.col * .6f; float t = (*tally)(s.p); if (t < .02f && s.p.y < 0) lay(m, raw_steel(s, Z, .3f), ramp(.02f, -.005f, t)); street(s, m); ink(m, s, (*scale)(s.p) + .006f, V(.52f, .48f, .38f), .82f); ink(m, s, (*sf)(s.p) + .006f, V(.52f, .46f, .34f), .75f); ink(m, s, (*proof)(s.p) + .008f, V(.50f, .40f, .22f), .6f);
            polish(m, s, V(-4, 2.2f, 7.6f), 2.6f, .6f); polish(m, s, V(12, 2.3f, 8.3f), 2.4f, .5f); }).dense(1.15f);
    f.add(body, "housing", V(-6, -2.1f, 1.5f), V(13.1f, 2.1f, 4.9f), .03f, housing).paint(steel(.5f));
    Ink only = mark(V(16.65f, -1.86f, 1.05f), -X, Z, .06f); only->text("COPPER", 0, .10f, .56f, 1).text("ONLY", 0, -.72f, .56f, 1).press();
    f.add(body, "well", V(12, -2.5f, -1.5f), V(21.3f, 2.5f, 4), .03f, well).detail([=](V p) { return raise(well(p) + cast_skin(p) * ramp(1.2f, 1.6f, std::fabs(p.y)), (*only)(p), .04f); }).paint([=](const Spot& s, Matter& m) { m = phosphate(s, .5f); street(s, m); ink(m, s, (*only)(s.p), V(.50f, .46f, .36f), .70f); });

    // lid over the bolt way, with a grease cup
    auto lid = [](V p) { V q = p - V(16.3f, 0, 9.76f); float d = Cube(q, V(3.75f, 1.14f, .12f), .05f); d = Us(d, Rnd(Rect(q.x, std::fabs(q.y) - .52f, 2.9f, .001f) - .16f, In(q.z, 0, .20f), .06f), .08f); return Cut(d, max(len(q.x + 3.75f, q.y) - .34f, -1.f), .04f); };
    f.add(body, "lid", V(12.2f, -1.5f, 9.4f), V(20.4f, 1.5f, 10.3f), .025f, lid).paint(steel(.62f)); screws(f, body, "lid_screws", {on(V(13.3f, .86f, 9.88f), Z, X), on(V(13.3f, -.86f, 9.88f), Z, X), on(V(19.6f, .86f, 9.88f), Z, X), on(V(19.6f, -.86f, 9.88f), Z, X)}, .17f, ROUND, blue(.6f), 7, false);

    // name plate, left: stove enamel on copper, the one bright thing on the gun
    Ink big = mark(V(6.7f, -2.41f, 6.65f), -X, Z, .20f), small = mark(V(6.7f, -2.41f, 6.65f), -X, Z, .045f), rim = mark(V(6.7f, -2.41f, 6.65f), -X, Z, .05f);
    big->text("OXIDE", 1.05f, -.22f, 1.18f, 1).press(); small->text("P-0417", 5.05f, -.93f, .36f, 2).text("42 KV", -2.95f, -.93f, .36f, 0).text("COPPER ONLY", 1.05f, -.93f, .36f, 1).ring(-3.95f, .38f, .62f).ring(-3.95f, .38f, .50f).line({{-4.25f, .06f}, {-3.95f, .72f}, {-3.65f, .06f}}).line({{-4.12f, .30f}, {-3.78f, .30f}}).press(); rim->frame(-5.55f, -1.16f, 5.55f, 1.16f).press();
    auto plate = [](V p) { return max(Rnd(Rect(p.x - 6.7f, p.z - 6.65f, 5.55f, 1.15f) - .3f, -p.y - 2.42f, .05f), p.y + 2.2f); };
    f.add(body, "plate", V(.4f, -2.7f, 4.9f), V(13, -2.1f, 8.4f), .03f, plate).detail([=](V p) { return plate(p) + dings(p, .006f); }).paint([=](const Spot& s, Matter& m) {
        m = enamel(s, V(.46f, .405f, .300f), .50f, V(.06f, .075f, .070f), .24f); auto print = [&](float d) { float a = ramp(s.px * .6f, -s.px * .6f, d); if (m.high > .009f && m.metal < .2f) { m.col = mix(m.col, V(.030f, .062f, .050f) * (1 + .15f * grit(s.p * 7)), a * .96f); m.rough = mix(m.rough, .30f, a); } };
        print((*big)(s.p)); print((*small)(s.p)); print((*rim)(s.p)); float leak = ramp(.35f, .8f, cloud(V(s.p.x * 1.6f, 0, s.p.z * .35f), 4, 411) + ramp(6.6f, 5.3f, s.p.z) * .35f); lay(m, matter(V(.22f, .13f, .06f), .6f), leak * .28f); street(s, m, .8f); }).dense(1.25f);
    vector<Pose> four; for (float x : {1.45f, 11.95f}) for (float z : {5.72f, 7.58f}) four.push_back(on(V(x, -2.42f, z), -Y)); screws(f, body, "plate_screws", four, .22f, ROUND, bare(.4f), 11, false);
    screws(f, body, "frame_screws", {on(V(-5.35f, -2.2f, 5.15f), -Y), on(V(14.6f, -2.35f, 5.35f), -Y), on(V(16.6f, -2.35f, 7.6f), -Y), on(V(-5.2f, 2.2f, 5.0f), Y), on(V(6.4f, 2.35f, 5.35f), Y), on(V(19.0f, 2.12f, 5.1f), Y), on(V(19.0f, 2.12f, 8.1f), Y)}, .27f, ROUND, blue(.55f), 23);
    screws(f, body, "housing_pins", {on(V(-2.6f, -1.72f, 3.0f), -Y), on(V(9.6f, -1.72f, 3.3f), -Y), on(V(-2.6f, 1.72f, 3.0f), Y), on(V(9.6f, 1.72f, 3.3f), Y)}, .24f, CHEESE, bare(.35f), 31);

    // witness fittings: a gauge glass as on a boiler
    auto gland = [](V p, float s0, float dir, bool fine) {
        V q(dot(p - on_glass(s0), Y), dot(p - on_glass(s0), SN), dot(p - on_glass(s0), SD) * dir); float r = len(q.x, q.y), d = Bev(Six(q.x, q.y, .70f), In(q.z, 0, .62f), .02f); d = max(d, (r - .77f + std::fabs(q.z - .31f) * 1.2f - .28f) * .64f); float cap = Bev(r - .69f, In(q.z, .60f, 1.02f), .06f);
        if (fine) cap += .03f * sat((r - .60f) * 50) * sat((q.z - .64f) * 40) * sat((1 - q.z) * 40) * (1 - weave(std::atan2(q.x, q.y) * 28 / (2 * PI))); d = min(d, cap); d = min(d, Rnd(r - .52f, In(q.z, -.75f, .1f), .05f)); d = Us(d, len(r - .50f, q.z + .52f) - .13f, .08f); return max(d, -max(r - .585f, .5f - q.z)); };
    for (int k = 0; k < 2; k++) { float s0 = k ? 7.0f : .35f, dir = k ? -1.f : 1.f; V c = on_glass(s0); f.add(body, k ? "gauge_high" : "gauge_low", c - V(1.3f, 1.1f, 1.2f), c + V(1.3f, 1.1f, 1.2f), .02f, [=](V p) { return gland(p, s0, dir, false); }).detail([=](V p) { return gland(p, s0, dir, true); }).paint(cast(.62f, .28f)).dense(1.4f); }

    // selector, left, under the thumb
    auto lever = [](V p) { V q = p - V(-1.6f, -2.2f, 5.55f); float d = Bev(len(q.x, q.z) - .50f, In(q.y, -.36f, .2f), .06f), a = 25 * PI / 180, u = q.x * std::cos(a) + q.z * std::sin(a), w = q.z * std::cos(a) - q.x * std::sin(a); d = Us(d, Bev(max(In(u, 0, 1.70f), std::fabs(w) - mix(.32f, .20f, sat(u / 1.7f))), In(q.y, -.50f, -.14f), .05f), .12f); d = Us(d, Bev(len(u - 1.58f, w) - .27f, In(q.y, -.76f, -.14f), .05f), .06f); return Us(d, Bev(max(-u - .72f, std::fabs(w) * 1.6f + (-u - .72f) * .8f), max(In(q.y, -.30f, -.02f), u), .03f), .06f); };
    f.add(selector, "lever", V(-2.7f, -3.2f, 4.7f), V(.6f, -1.8f, 6.9f), .02f, lever).detail([=](V p) { V q = p - V(-1.6f, -2.2f, 5.55f); float a = 25 * PI / 180, u = q.x * std::cos(a) + q.z * std::sin(a), w = q.z * std::cos(a) - q.x * std::sin(a); return lever(p) + .02f * sat((-q.y - .68f) * 40) * (1 - weave((u + w * .3f) / .11f)); }).paint(steel(.75f)).dense(1.2f);

    // trigger guard, magazine latch
    auto bow = std::make_shared<vector<V>>(xz({{2.5f, .9f}, {3.0f, -.1f}, {3.9f, -.45f}, {6.0f, -.55f}, {8.6f, -.20f}, {9.75f, .9f}, {10.1f, 2.4f}}, 9)); auto guard = [=](V p) { float d = Curve(V(p.x, p.y * .42f, p.z), *bow, .25f); d = Us(d, Bev(max(In(p.x, 9.3f, 11.9f), In(p.z, 1.45f, 1.95f)), std::fabs(p.y) - .95f, .08f), .35f); d = Us(d, Bev(max(In(p.x, 1.4f, 3.3f), In(p.z, .9f, 1.95f)), std::fabs(p.y) - .80f, .10f), .3f); return max(d, p.z - 1.9f); };
    f.add(body, "guard", V(1, -1.3f, -1.2f), V(12.3f, 1.3f, 2.2f), .025f, guard).detail([=](V p) { float d = guard(p); return min(d, max(d - .022f, std::fabs(p.y) - .035f)) + cast_skin(p); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .55f, .30f); polish(m, s, V(6, 0, -.5f), 2.2f, .8f); street(s, m, .8f); });
    auto latch = [](V p) { V q = p - V(11.95f, 0, 1.35f); float d = Bev(max(In(q.x, -.18f, .22f), In(q.z, -1.75f, .7f)), std::fabs(q.y) - .62f, .06f); return min(d, Bev(Rect(q.x + .3f, q.z + 1.65f, .55f, .14f), std::fabs(q.y) - .82f, .05f)); };
    f.add(body, "mag_latch", V(10.7f, -1.2f, -.9f), V(12.6f, 1.2f, 2.5f), .025f, latch).detail([=](V p) { return latch(p) + .02f * ramp(-.12f, -.2f, p.z) * weave(p.y / .14f); }).paint(steel(.8f));

    // grip: walnut scales on a steel frame
    auto spine = [](V p) { return Bev(gripShape(p) - .02f, min(std::fabs(p.y) - .34f, -woodTop(p)), .04f); }; f.add(body, "grip_frame", V(-6, -2.2f, -11.2f), V(5, 2.2f, 3.9f), .03f, spine).paint([=](const Spot& s, Matter& m) { m = phosphate(s, .75f, Z); polish(m, s, V(-1.5f, 0, -3), 4, .8f); street(s, m, .7f); }).loose(.005f);
    auto field = [](V p) { float u = gripX(p); return max(max(std::fabs(u + .05f) - 1.32f, std::fabs(p.z + 5.0f) - 3.55f), (std::fabs(u + .05f) + std::fabs(p.z + 5.0f) - 4.2f) * .7071f); };
    for (int k = 0; k < 2; k++) { float s = k ? 1.f : -1.f; auto wood = [=](V p) { return Bev(gripShape(p), max(.37f - p.y * s, woodTop(p) + .03f), .03f); };
        f.add(body, k ? "grip_right" : "grip_left", k ? V(-6, .2f, -11) : V(-6, -3, -11), k ? V(5, 3, 2.2f) : V(5, -.2f, 2.2f), .04f, wood).detail([=](V p) { float d = wood(p), c = field(p), u = gripX(p); if (c < .12f) d += sat(-c * 20) * .028f * knurl(p.z, u * 1.7f, .17f) + .03f * ramp(.05f, 0, std::fabs(c - .03f)); return d + dings(p, .010f); })
            .paint([=](const Spot& q, Matter& m) { m = walnut(q, unit(V(.27f, 0, 1)), .55f); if (field(q.p) < 0) { m.col = m.col * .72f; m.rough += .06f; } polish(m, q, V(.5f, q.p.y, -4.5f), 5, .55f); street(q, m, .8f); }).loose(.006f); }
    vector<Pose> gs; for (float s : {-1.f, 1.f}) for (V at : {V(.62f, 0, -.55f), V(-1.95f, 0, -9.55f)}) gs.push_back(on(reach(gripShape, at + V(0, 3 * s, 0), V(0, -s, 0)), V(0, s, 0))); screws(f, body, "grip_screws", gs, .29f, ROUND, blue(.7f), 41, false);
    auto cap = [](V p) { return Bev((len(gripX(p) / 2.56f, p.y / 1.56f) - 1) * 1.5f, In(p.z, -11.05f, -10.25f), .12f); }; f.add(body, "grip_cap", V(-5.3f, -2, -11.4f), V(2, 2, -9.9f), .03f, cap).paint(steel(.7f));
}

// ------------------------------------------------------------------------------------------------ stock
static void stock(Forge& f, int body) {
    Ink marks = mark(V(-9.2f, 0, 5.75f + 1.28f), -X, Y, .045f, 1.28f); for (int i = 0; i < 6; i++) marks->line({{i * .4f - 1.2f, i % 5 ? -.35f : -.6f}, {i * .4f - 1.2f, i % 5 ? .35f : .6f}}); marks->press();
    auto tube_ = [](V p) { return RodX(p, 0, 5.75f, 1.28f, -25, -5.4f, .06f); };
    f.add(body, "recoil_tube", V(-25.4f, -1.6f, 4.2f), V(-5, 1.6f, 7.3f), .03f, tube_).detail([=](V p) { return cut_in(tube_(p), (*marks)(p), .02f); }).tube({V(-25, 0, 5.75f), V(-5.4f, 0, 5.75f)}).paint([=](const Spot& s, Matter& m) { m = raw_steel(s, X, .35f); smear(m, s, .8f); street(s, m, .9f); }).dense(.6f);
    auto collar = [](V p) { float r = len(p.y, p.z - 5.75f), a = std::atan2(p.y, p.z - 5.75f) / (PI / 3); float d = Bev(r - 1.85f, In(p.x, -7.3f, -6.15f), .08f), n = std::fabs(a - std::round(a)) * PI / 3 * 1.85f; return Cut(d, max(n - .26f, 1.62f - r), .03f); }; f.add(body, "collar", V(-7.7f, -2.2f, 3.5f), V(-5.8f, 2.2f, 8), .03f, collar).paint(blue(.6f, Y)).dense(.7f);
    // butt: a steel shoe on the tube, a leather pad laced over the end
    static const vector<V> shoe = {V(-24.0f, 7.25f, 0), V(-24.0f, 4.0f, 0), V(-26.6f, 1.2f, 0), V(-28.0f, -4.6f, 0), V(-29.4f, -4.6f, 0), V(-29.4f, 7.6f, 0), V(-28.9f, 7.9f, 0)};
    auto butt = [](V p) { float d = Slab(p, shoe, 1.75f, .10f); d = Cut(d, Rect(p.x + 27.1f - (p.z - 1.0f) * .18f, p.z - 1.0f, .55f, 1.9f) - .45f, .06f); return Us(d, RodX(p, 0, 5.75f, 1.75f, -27, -22.4f, .08f), .25f); }; f.add(body, "butt", V(-29.8f, -2.1f, -5), V(-22, 2.1f, 8.3f), .04f, butt).paint(steel(.5f)).dense(.5f).loose(.006f);
    auto pad = [](V p) { return Rnd(Rect(p.x + 30.2f, p.z - 1.5f, .85f, 6.0f) - .25f, std::fabs(p.y) - 1.95f, .45f); };
    f.add(body, "pad", V(-31.8f, -2.4f, -5.2f), V(-28.8f, 2.4f, 8.2f), .04f, pad).detail([=](V p) { float d = pad(p), st = std::fabs(p.x + 29.72f); if (std::fabs(p.y) > 1.6f) { d = min(d, max(d - .05f, max(st - .05f, .30f - weave(p.z / .42f)))); d += .05f * ramp(.09f, 0, std::fabs(st - .09f)); } return d + dings(p, .02f, 1.4f); }).paint([=](const Spot& s, Matter& m) { m = leather(s, V(.105f, .052f, .027f), .5f); if (std::fabs(s.p.y) > 1.6f && std::fabs(s.p.x + 29.72f) < .055f && weave(s.p.z / .42f) > .30f) { m.col = V(.30f, .25f, .17f); m.rough = .8f; } street(s, m); }).dense(.45f).loose(.008f);
    static const vector<V> comb = {V(-23.6f, 6.4f, 0), V(-23.6f, 8.0f, 0), V(-22.6f, 8.75f, 0), V(-13.4f, 8.45f, 0), V(-11.8f, 7.5f, 0), V(-11.6f, 6.4f, 0)};
    auto cheek = [](V p) { float d = Rnd(Poly2(p.x, p.z, comb), std::fabs(p.y) - 1.55f, .55f); d = Is(d, len(p.y, p.z - 6.4f) - 2.25f, .4f); return Cut(d, len(p.y, p.z - 5.75f) - 1.31f, .03f); }; f.add(body, "cheek", V(-24.1f, -2, 6), V(-11, 2, 9.2f), .04f, cheek).detail([=](V p) { return cheek(p) + dings(p, .016f, 1.3f); }).paint(with([](const Spot& s) { Matter m = walnut(s, X, .5f); polish(m, s, V(-16, 0, 8.6f), 5, .8f); return m; }, .8f)).dense(.55f).loose(.006f);
    // accumulator: bakelite case hung under the tube in two bronze straps
    auto box = [](V p) { V q = p - V(-15.9f, 0, 2.05f); float d = Rnd(Rect(q.x, q.z, 5.2f, 1.95f) - .35f, std::fabs(q.y) - 2.0f, .25f); d = Us(d, Bev(Rect(q.x, q.z - 1.2f, 5.75f, .22f), std::fabs(q.y) - 2.12f, .06f), .06f); return Groove(d, Rep(q.x, 1.15f, -4, 4), .10f * sat((1.0f - q.z) * 4) * sat((q.z + 1.9f) * 4), .16f); };
    Ink volts = mark(V(-15.9f, -2.0f, 3.75f), -X, Z, .05f); volts->text("42 KV", 0, -.12f, .34f, 1).press();
    f.add(body, "accumulator", V(-22.2f, -2.5f, -.8f), V(-9.6f, 2.5f, 4.8f), .04f, box).detail([=](V p) { return raise(box(p), (*volts)(p), .03f); }).paint([=](const Spot& s, Matter& m) { m = bakelite(s, V(.050f, .030f, .022f), .45f); street(s, m); ink(m, s, (*volts)(s.p), V(.46f, .40f, .28f), .62f); }).dense(.55f).loose(.006f);
    auto straps = [](V p) { float o = Rnd(std::fabs(p.y) - 2.2f, std::fabs(p.z - 2.0f) - 2.45f, .35f), ring = Us(max(o, p.z - 4.6f), len(p.y, p.z - 5.75f) - 1.46f, .8f); return Bev(max(ring, -(ring + .17f)), std::fabs(std::fabs(p.x + 15.9f) - 4.05f) - .45f, .04f); };
    f.add(body, "straps", V(-20.8f, -2.6f, -.9f), V(-11, 2.6f, 7.7f), .035f, straps).paint(cast(.5f, .35f)).dense(.5f).loose(.006f).solid = false;
    screws(f, body, "strap_screws", {on(V(-19.95f, -2.2f, 3.3f), -Y), on(V(-11.85f, -2.2f, 3.3f), -Y), on(V(-19.95f, 2.2f, 3.3f), Y), on(V(-11.85f, 2.2f, 3.3f), Y)}, .26f, ROUND, blue(.5f), 61);
    screws(f, body, "terminals", {on(V(-10.8f, -1.55f, 4.28f), Z, X), on(V(-10.8f, 1.55f, 4.28f), Z, X)}, .36f, NUT, cast(.7f, .4f), 67, false);
}

// ------------------------------------------------------------------------------------------------ chamber
static const float COIL0 = 25.15f, PITCH = 1.1f, TURNS = 7, COILR = 2.2f, WIRE = .175f; static const V STUD[2] = {V(22.15f, -.55f, B + 3.22f), V(35.65f, -.55f, B + 3.22f)};
static V tie(int i) { return V(0, (i & 1 ? 1 : -1) * 2.08f, B + (i & 2 ? -1 : 1) * 2.08f); }
static float clampShape(V p, float x0, float x1) {
    float r = ringed(p), d = Rnd(r - 2.62f, In(p.x, x0, x1), .16f), m = (x0 + x1) * .5f; for (int i = 0; i < 4; i++) { V t = tie(i); d = Us(d, Rnd(len(p.y - t.y, p.z - t.z) - .60f, In(p.x, x0, x1), .12f), .35f); }
    d = Us(d, Rnd(Rect(p.x - m, p.y, (x1 - x0) * .5f - .15f, 1.15f), max(p.z - B - 3.2f, B - p.z), .10f), .25f); d = Us(d, Rnd(Rect(p.x - m, p.z - 3.6f, (x1 - x0) * .5f, .9f), std::fabs(p.y) - 2.2f, .15f), .3f); return max(d, 1.72f - r);
}
static float eaten(V p, float much) { return (cloud(p * 1.9f, 4, 421) * .16f + ramp(.15f, .6f, grit(p * 4.2f, 422)) * .10f) * much; }
static void chamber(Forge& f, int body, int glass_) {
    for (int k = 0; k < 2; k++) { float a = k ? 34.3f : 20.8f, b = k ? 37.0f : 23.5f; auto c = [=](V p) { return clampShape(p, a, b); }; Ink no = mark(V((a + b) * .5f, -2.62f, B), -X, Z, .07f); no->text(k ? "2" : "1", 0, -.35f, .7f, 1).press();
        f.add(body, k ? "clamp_front" : "clamp_rear", V(a - .3f, -3.1f, 2.3f), V(b + .3f, 3.1f, 10), .03f, c).detail([=](V p) { float d = raise(c(p), (*no)(p), .05f); if (p.z > B + 2.2f) d = min(d, max(d - .025f, std::fabs(p.y - .3f) - .04f)); return d + cast_skin(p) * 1.2f; }).paint(cast(.5f, .42f)).loose(.005f); }
    vector<Pose> nuts; for (int i = 0; i < 4; i++) { V t = tie(i); nuts.push_back(on(V(23.5f, t.y, t.z), X)); nuts.push_back(on(V(34.3f, t.y, t.z), -X)); } screws(f, body, "tie_nuts", nuts, .36f, NUT, bare(.45f), 71);
    auto rods = [](V p) { float d = 9; for (int i = 0; i < 4; i++) { V t = tie(i); d = min(d, len(p.y - t.y, p.z - t.z) - .2f); } return max(d, In(p.x, 23.2f, 34.6f)); }; f.add(body, "tie_rods", V(22.8f, -2.5f, 4), V(35, 2.5f, 8.9f), .03f, rods).paint([](const Spot& s, Matter& m) { m = hot_steel(s, .30f + .32f * hump(s.p.x, 29, 3), X); street(s, m); }).loose(.005f).solid = false;
    // glass, gland nuts, gaskets
    f.add(glass_, "tube", V(23.0f, -2.2f, 4.2f), V(34.8f, 2.2f, 8.6f), .04f, [](V p) { float r = ringed(p); return Bev(max(r - 1.86f, 1.66f - r), In(p.x, 23.4f, 34.4f), .02f); }).tube({V(23, 0, B), V(35, 0, B)}, -Z).glass().dense(.8f).paint([](const Spot& s, Matter& m) { m = glass(s); float e = min(s.p.x - 24.6f, 33.2f - s.p.x), burn = ramp(1.6f, 0, e + .6f * cloud(s.p * 1.4f, 4, 431)) * .7f + ramp(.25f, .8f, cloud(s.p * 1.1f, 4, 432)) * .25f; lay(m, matter(V(.055f, .070f, .055f), .7f), burn); m.mask = max(m.mask, burn); });
    for (int k = 0; k < 2; k++) { float a = k ? 33.45f : 23.4f, g = k ? 33.2f : 24.6f; auto nut = [=](V p) { float r = ringed(p), t = std::atan2(p.y, p.z - B) / (PI / 4), n = std::fabs(t - std::round(t)) * PI / 4 * 2.3f, d = Bev(r - 2.34f, In(p.x, a, a + .95f), .07f); d = Cut(d, max(n - .17f, 2.1f - r), .03f); return max(d, 1.90f - r); };
        f.add(body, k ? "gland_front" : "gland_rear", V(a - .3f, -2.7f, B - 2.7f), V(a + 1.3f, 2.7f, B + 2.7f), .025f, nut).paint(with([](const Spot& s) { return hot_steel(s, .28f, Y); }));
        f.add(body, k ? "gasket_front" : "gasket_rear", V(g - .5f, -2.4f, B - 2.4f), V(g + .5f, 2.4f, B + 2.4f), .025f, [=](V p) { float r = ringed(p); return max(len(r - 1.98f, (p.x - g) * .8f) - .20f, 1.88f - r); }).paint(with([](const Spot& s) { return rubber(s, V(.05f, .026f, .018f), .6f); })); }
    // electrodes: copper, eaten where the arc stands
    auto rear = [](V p) { float t = ramp(25.8f, 28.3f, p.x), d = Rnd(ringed(p) - mix(1.12f, .50f, t * t), In(p.x, 21.5f, 28.25f), .22f); return (d + eaten(p, ramp(25.6f, 27.6f, p.x))) * .8f; }; auto front = [](V p) { float r = ringed(p), d = Rnd(max(r - 1.28f, .72f - r), In(p.x, 30.35f, 35.2f), .16f); return (d + eaten(p, ramp(32.6f, 31, p.x))) * .8f; };
    auto fire = [](const Spot& s, Matter& m, float tip) { m = copper(s, .46f + .30f * tip); lay(m, matter(V(.035f, .040f, .034f), .8f), ramp(.55f, 1, tip) * .55f); m.glow = ramp(.35f, 1, tip) * (.35f + .65f * ramp(-.3f, .5f, cloud(s.p * 2.3f, 4, 441))); m.heat = tip; };
    f.add(body, "electrode_rear", V(21.2f, -1.5f, B - 1.5f), V(28.8f, 1.5f, B + 1.5f), .03f, rear).detail([=](V p) { return rear(p) + .02f * ramp(24, 26.5f, p.x) * cloud(p * 7, 3, 442); }).tube({V(21, 0, B), V(29, 0, B)}).paint([=](const Spot& s, Matter& m) { fire(s, m, ramp(25.4f, 28.1f, s.p.x)); }).loose(.006f);
    f.add(body, "electrode_front", V(29.9f, -1.6f, B - 1.6f), V(35.5f, 1.6f, B + 1.6f), .03f, front).detail([=](V p) { return front(p) + .02f * ramp(33.5f, 31.5f, p.x) * cloud(p * 7, 3, 443); }).tube({V(29.8f, 0, B), V(35.5f, 0, B)}).paint([=](const Spot& s, Matter& m) { fire(s, m, ramp(33.2f, 30.6f, s.p.x)); }).loose(.006f);
    // coil on two bakelite combs
    Pose ax = aim(V(COIL0, 0, B), X, Z); f.add(body, "coil", V(COIL0 - .5f, -2.6f, B - 2.6f), V(COIL0 + PITCH * TURNS + .5f, 2.6f, B + 2.6f), .03f, [=](V p) { return Helix(ax.in(p), COILR, WIRE, PITCH, TURNS); }).tube(helix_line(ax, COILR, PITCH, TURNS), -Z).paint([](const Spot& s, Matter& m) { float mid = hump(s.p.x, 29, 2.6f); m = copper(s, .30f + .22f * mid); m.col = mix(m.col, tint(.30f + .40f * mid + .08f * cloud(s.p * 1.2f, 3, 451)), .45f * mid); street(s, m, .8f); m.heat = .6f * mid; }).loose(.008f).solid = false;
    auto spoke = [](int k) { float a = (k ? 342 : 198) * PI / 180; return V(0, std::cos(a), std::sin(a)); }; auto combs = [=](V p) { float d = 9; for (int k = 0; k < 2; k++) { V n = spoke(k); float u = p.y * n.y + (p.z - B) * n.z, w = (p.z - B) * n.y - p.y * n.z; d = min(d, Bev(Rect(u - 2.27f, w, .30f, .26f), In(p.x, 24.45f, 33.35f), .05f)); } return d; };
    f.add(body, "combs", V(24, -2.9f, 4.9f), V(33.8f, 2.9f, 6.5f), .03f, combs).paint(with([](const Spot& s) { return bakelite(s, V(.075f, .030f, .016f), .3f); })).solid = false; vector<Pose> cs; for (int k = 0; k < 2; k++) for (float x : {24.75f, 33.05f}) cs.push_back(on(V(x, 0, B) + spoke(k) * 2.57f, spoke(k), X)); screws(f, body, "comb_screws", cs, .15f, ROUND, cast(.6f, .3f), 83, false);
    for (int k = 0; k < 2; k++) { float x0 = k ? COIL0 + PITCH * TURNS : COIL0, x1 = STUD[k].x + (k ? -.35f : .35f); auto tail = std::make_shared<Cord>(vector<V>{V(x0, 0, B + COILR), V(mix(x0, x1, .25f), -.1f, B + COILR + .28f), V(mix(x0, x1, .6f), -.35f, B + COILR + .72f), V(x1, -.55f, B + 3.28f)}, WIRE, 8); f.add(body, k ? "tail_front" : "tail_rear", tail->lo, tail->hi, .03f, [=](V p) { return max((*tail)(p), tail->ends(p)); }).tube(tail->c, -Z).paint(red_copper(.35f)).loose(.006f); }
    screws(f, body, "studs", {on(STUD[0] + V(0, 0, .12f), Z, X), on(STUD[1] + V(0, 0, .12f), Z, X)}, .40f, NUT, cast(.75f, .25f), 91, false);
    // chassis under it, and the fore-end
    auto chassis = [](V p) { float y = std::fabs(p.y), d = Bev(max(In(p.x, 20.4f, 37.8f), In(p.z, 1.9f, 4.95f)), y - 2.36f, .05f); d = max(d, (y - 2.36f - p.z + 1.9f + .5f) * .70711f); d = Cut(d, max(max(y - 2.08f, 2.3f - p.z), In(p.x, 20.7f, 37.5f)), .03f); return Cut(d, max(Rect(Rep(p.x - 28.95f, 2.2f, -2, 2), p.z - 4.3f, .45f, .001f) - .27f, 1.5f - y), .04f); };
    f.add(body, "chassis", V(20, -2.7f, 1.5f), V(38.2f, 2.7f, 5.3f), .03f, chassis).paint([](const Spot& s, Matter& m) { m = phosphate(s, .5f); float h = hump(s.p.x, 29, 5) * ramp(3.4f, 5, s.p.z); heated(m, s, .25f + .45f * h, h * .55f); street(s, m); }).solid = false;
    auto fore = [](V p) { float y = std::fabs(p.y), d = Rnd(Box2(p.y, p.z - 2.72f, 2.55f, 1.14f, .95f), In(p.x, 21.3f, 35.3f), .12f); d = Bev(d, p.z - 3.70f, .06f); d = Ds(d, Cap(V(p.x, y, p.z), V(23.4f, 2.86f, 2.75f), V(33.2f, 2.86f, 2.75f), .48f), .12f); return max(d, -max(y - 1.9f, 2.5f - p.z)); };
    f.add(body, "fore_end", V(20.9f, -2.9f, 1.2f), V(35.7f, 2.9f, 4.1f), .04f, fore).detail([=](V p) { return fore(p) + dings(p, .016f, 1.2f); }).paint([](const Spot& s, Matter& m) { m = walnut(s, X, .6f); lay(m, matter(V(.020f, .014f, .010f), .7f), ramp(3.0f, 3.8f, s.p.z + .5f * cloud(s.p * .9f, 3, 461)) * .75f); polish(m, s, V(28, s.p.y, 2.4f), 5.5f, .6f); street(s, m, .8f); }).loose(.006f);
    auto ends = [](V p) { float o = Box2(p.y, p.z - 2.78f, 2.62f, 1.24f, 1.0f); return max(min(Rnd(o, In(p.x, 35.2f, 36.3f), .14f), Rnd(o, In(p.x, 20.9f, 21.5f), .10f)), p.z - 3.9f); }; f.add(body, "fore_caps", V(20.5f, -3, 1.2f), V(36.7f, 3, 4.2f), .03f, ends).detail([=](V p) { return ends(p) + cast_skin(p); }).paint(cast(.6f, .3f)); screws(f, body, "fore_screws", {on(V(24, 0, 1.58f), -Z, X), on(V(32.6f, 0, 1.58f), -Z, X)}, .32f, ROUND, blue(.6f), 101);
}

// ------------------------------------------------------------------------------------------------ leads: both run up the shooter's side
static void leads(Forge& f, int body) {
    const float R = .37f; std::shared_ptr<Cord> c[2] = {std::make_shared<Cord>(vector<V>{V(-10.8f, -1.55f, 4.7f), V(-10.7f, -1.75f, 5.35f), V(-9.4f, -2.5f, 6.0f), V(-6.6f, -2.66f, 6.65f), V(-3, -2.60f, 7.45f), V(.6f, -2.61f, 8.35f), V(5.0f, -2.70f, 8.60f), V(9, -2.76f, 8.62f), V(14.6f, -2.76f, 8.66f), V(18.4f, -2.62f, 8.98f), V(20.4f, -1.95f, 9.62f), V(21.55f, -1.05f, 9.80f)}, R, 8),
        std::make_shared<Cord>(vector<V>{V(-10.8f, 1.55f, 4.7f), V(-10.6f, 1.85f, 5.7f), V(-9.9f, 1.55f, 6.95f), V(-9.0f, .1f, 7.52f), V(-7.6f, -1.45f, 7.42f), V(-5.6f, -2.12f, 7.42f), V(-2.6f, -2.16f, 8.52f), V(1.4f, -2.17f, 10.25f), V(3.6f, -2.22f, 10.92f), V(5.6f, -2.34f, 10.45f), V(8.2f, -2.18f, 9.60f), V(12, -2.13f, 9.49f), V(17, -2.14f, 9.52f), V(20.6f, -2.52f, 9.62f), V(24, -2.95f, 9.30f), V(29, -3.05f, 9.12f), V(33, -2.62f, 9.45f), V(35.0f, -1.15f, 9.84f)}, R, 8)};
    for (int k = 0; k < 2; k++) { auto w = c[k]; float L = w->length();
        f.add(body, k ? "lead_front" : "lead_rear", w->lo, w->hi, .04f, [=](V p) { return max((*w)(p), w->ends(p)); }).tube(w->c, V(.2f, 1, -.8f)).loose(.008f).detail([=](V p) { float a, t, d = (*w)(p, &a, &t); return d > .3f ? d : max(d - .030f * Cord::braid(a, t, R, .15f) + .015f, w->ends(p)); }).paint([=](const Spot& s, Matter& m) {
            float a, t; (*w)(s.p, &a, &t); float b = Cord::braid(a, t, R, .15f); int id = int(std::floor(a / .15f + t / (2 * PI) * 15.f)); m = matter(mix(V(.075f, .060f, .040f), V(.19f, .155f, .105f), b) * (1 + .25f * cloud(s.p * 1.3f, 4, 471)), .86f); if (((id % 15) + 15) % 15 < 2) m.col = (k ? V(.045f, .070f, .055f) : V(.10f, .045f, .028f)) * (.6f + .7f * b); m.col = mix(m.col, V(.26f, .22f, .16f), rubbed(s, .35f) * .4f); street(s, m); });
        for (int e = 0; e < 2; e++) { float a0 = e ? L - 1.6f : -.1f, a1 = e ? L + .1f : 1.0f; V lo(1e9f), hi(-1e9f); for (size_t i = 0; i < w->c.size(); i++) if (w->l[i] > a0 - .3f && w->l[i] < a1 + .3f) { lo = mn(lo, w->c[i]); hi = mx(hi, w->c[i]); } f.add(body, string("boot_") + char('a' + k * 2 + e), lo - V(.8f), hi + V(.8f), .025f, [=](V p) { float a, d = (*w)(p, &a); return Rnd(d - .09f - .04f * weave(a / .5f), In(a, a0, a1), .05f); }).paint(with([](const Spot& s) { return rubber(s); })).loose(.006f); }
        V e = w->c.back(), tip = STUD[k] + V(0, 0, .02f), dir = unit(V(tip.x - e.x, tip.y - e.y, 0)); f.add(body, k ? "lug_front" : "lug_rear", mn(e, tip) - V(1, 1, .7f), mx(e, tip) + V(1, 1, .7f), .025f, [=](V p) { V q = p - tip; float u = dot(q, dir), v = q.y * dir.x - q.x * dir.y, d = Bev(min(len(u, v) - .52f, max(std::fabs(v) - .30f, In(u, -1.2f, 0))), In(q.z, -.02f, .12f), .02f); return Us(d, Rod(p, e - dir * .2f, tip - dir * .62f + V(0, 0, .14f), .25f, .03f), .12f); }).paint(red_copper(.38f)); }
    // cleats: one bronze saddle over both, one screw between them
    int n = 0; for (float x : {-3.4f, 9.6f, 15.8f}) { auto pick = [&](int k) { size_t i = 0; while (i + 2 < c[k]->c.size() && !(c[k]->c[i].x > x && c[k]->l[i] > 5)) i++; return c[k]->c[i]; }; V a = pick(0), b = pick(1), mid = (a + b) * .5f, side_ = unit(b - a), out_ = unit(cross(side_, X)); if (out_.y > 0) out_ = -out_; V al = unit(cross(out_, side_)); auto A = c[0], C = c[1]; Fn cleat = [=](V p) { return Bev(Us((*A)(p) - .10f, (*C)(p) - .10f, .75f), std::fabs(dot(p - mid, al)) - .42f, .04f); };
        string nm = string("cleat_") + char('a' + n); f.add(body, nm, mid - V(1.5f), mid + V(1.5f), .022f, cleat).detail([=](V p) { return cleat(p) + cast_skin(p); }).paint(cast(.7f, .3f)).solid = false; screws(f, body, nm + "_screw", {on(reach(cleat, mid + out_ * 1.2f, -out_), out_, al)}, .20f, ROUND, blue(.6f), 111 + n * 5); n++; }
    // the repair: friction tape where the cloth has worn through on the clamp
    auto w = c[1]; auto wound = [=](V p, bool fine) { float a, t, d = (*w)(p, &a, &t); float s = a / .62f - t / (2 * PI); return Rnd(d - .045f - (fine ? .022f * (s - std::floor(s)) : .01f), In(a, 33.6f, 36.4f), .02f); }; V lo(1e9f), hi(-1e9f); for (size_t i = 0; i < w->c.size(); i++) if (w->l[i] > 33 && w->l[i] < 37) { lo = mn(lo, w->c[i]); hi = mx(hi, w->c[i]); }
    f.add(body, "lead_tape", lo - V(.7f), hi + V(.7f), .03f, [=](V p) { return wound(p, false); }).detail([=](V p) { return wound(p, true); }).paint(with([=](const Spot& s) { return tape(s, X, V(.040f, .040f, .037f), .5f); })).loose(.006f);
}

// ------------------------------------------------------------------------------------------------ vent block
static const V FN(0, .7407f, .6718f);              // which way the right-hand flaps face
static Pose hinge(int i) { float s = i / 3 ? 1.f : -1.f; V n(0, s * FN.y, FN.z); return aim(V(38.75f + (i % 3) * 3.95f, s * 1.875f, B + 1.825f) + n * .15f, n, X); }
static float block(V p) {
    static const vector<V> c = {V(-.9f, 2.9f, 0), V(.9f, 2.9f, 0), V(2.85f, .75f, 0), V(2.85f, -1.3f, 0), V(1.55f, -2.6f, 0), V(-1.55f, -2.6f, 0), V(-2.85f, -1.3f, 0), V(-2.85f, .75f, 0)};
    float o = Poly2(p.y, p.z - B, c), d = Bev(o, In(p.x, 37.0f, 51.0f), .07f); d = min(d, Bev(o - .16f, In(p.x, 37.0f, 38.0f), .06f)); d = min(d, Bev(o - .16f, In(p.x, 50.35f, 51.2f), .06f));
    for (int i = 0; i < 6; i++) { V q = hinge(i).in(p); d = Cut(d, max(Rect(q.x - 1.95f, q.y, 1.15f, .72f) - .18f, -q.z - 1.35f), .07f); d = Cut(d, max(Rect(q.x - 1.80f, q.y, 1.62f, 1.04f) - .15f, std::fabs(q.z + .15f) - .09f), .02f); }
    d = Cut(d, max(Rect(p.x - 44.2f, p.z - B + .28f, 5.2f, .30f) - .25f, Side(p.y, 2.72f)), .05f); return max(d, -max(ringed(p) - 1.05f, -In(p.x, 36, 52)));
}
static float flap(V q) {  // about its hinge: x toward the free edge, y along the pin, z out
    float bow = .035f * sq_(q.y / 1.1f), z = q.z + bow; float d = Bev(Rect(q.x - 1.80f, q.y, 1.42f, .84f) - .16f, In(z, -.17f, .02f), .03f); d = Us(d, Bev(Rect(q.x - 1.85f, std::fabs(q.y) - .50f, 1.1f, .001f) - .11f, In(z, -.1f, .13f), .04f), .06f); d = Us(d, Bev(Rect(q.x - 3.30f, q.y, .09f, .80f) - .04f, In(q.z, -.19f, .15f), .04f), .08f);
    d = Us(d, Bev(len(q.x, q.z) - .19f, std::fabs(q.y) - .48f, .03f), .08f); return min(d, Bev(Rect(q.x - .30f, q.y, .24f, .44f), In(q.z, -.15f, .06f), .03f));
}
static void venting(Forge& f, int body, int vents) {
    Ink breathe = mark(V(44.2f, 0, B + 2.9f), -X, Y, .05f); breathe->text("LET IT BREATHE", 0, -.23f, .46f, 1).press();
    f.add(body, "vent_block", V(36.6f, -3.4f, B - 3.2f), V(51.6f, 3.4f, B + 3.5f), .03f, block).detail([=](V p) { return cut_in(block(p), (*breathe)(p), .025f) + dings(p, .008f); }).paint([=](const Spot& s, Matter& m) { m = phosphate(s, .5f); float in = 0; for (int i = 0; i < 6; i++) { V q = hinge(i).in(s.p); in = max(in, ramp(.9f, 0, max(std::fabs(q.x - 1.9f) - 1.5f, std::fabs(q.y) - .9f)) * ramp(-1.6f, -.1f, q.z)); } heated(m, s, sat(.30f + .55f * in + .2f * cloud(s.p * .8f, 3, 481)), ramp(.1f, .8f, in) * .8f); m.heat = in; street(s, m); ink(m, s, (*breathe)(s.p) + .008f, V(.50f, .44f, .31f), .72f); });
    auto lugs = [](V p) { float d = 1.2f; for (int i = 0; i < 6; i++) { V q = hinge(i).in(p); if (len2(q) > 6) continue; float y = std::fabs(q.y) - .70f; d = min(d, Bev(min(len(q.x, q.z) - .23f, max(std::fabs(q.x) - .23f, In(q.z, -.4f, 0))), std::fabs(y) - .18f, .03f)); d = min(d, Bev(len(q.x, q.z) - .095f, std::fabs(q.y) - 1.02f, .02f)); } return d; };
    f.add(body, "hinges", V(38.2f, -3, B + 1), V(47.2f, 3, B + 3), .022f, lugs).paint(bare(.5f, Y)).solid = false; Pose h = hinge(0);
    f.add(vents, "flap", V(38.2f, -3.6f, B + .6f), V(42.8f, -.6f, B + 3.5f), .022f, [=](V p) { return flap(h.in(p)); }).detail([=](V p) { V q = h.in(p); return flap(q) + dings(q * 1.7f, .014f) + .006f * cloud(q * 3, 3, 491); }).paint([=](const Spot& s, Matter& m) { V q = h.in(s.p); float hot = ramp(3.6f, .6f, q.x + 1.2f * std::fabs(q.y)); m = copper(s, .50f + .16f * cloud(q * .9f, 3, 492) + .12f * ramp(1.8f, 3.4f, q.x)); m.col = mix(m.col, tint(.45f + .3f * hot), .22f * hot); m.heat = .8f; street(s, m, .9f); }).dense(1.2f);
}

// ------------------------------------------------------------------------------------------------ barrel and muzzle
static void barrel(Forge& f, int body) {
    auto tube_ = [](V p) { float r = ringed(p), d = Bev(r - 1.22f, In(p.x, 50.6f, 67), .03f); d = min(d, Bev(r - 1.75f, In(p.x, 51.1f, 51.95f), .10f)); return min(d, Bev(Six(p.y, p.z - B, 1.78f), In(p.x, 63.05f, 64.35f), .10f)); };
    Ink proof = mark(V(63.7f, -1.54f, B + .89f), -X, V(0, .5f, .866f), .035f); proof->text("*", -.3f, -.2f, .4f, 1).text("20", .25f, -.17f, .34f, 1).press();
    f.add(body, "barrel", V(50.2f, -2.2f, B - 2.2f), V(67.4f, 2.2f, B + 2.2f), .03f, tube_).detail([=](V p) { return cut_in(tube_(p), (*proof)(p), .02f); }).tube({V(50, 0, B), V(68, 0, B)}).paint([](const Spot& s, Matter& m) { if (s.p.x > 66.9f) { m = matter(V(.015f), .9f); return; } m = blued(s, .45f); float h = ramp(57, 51, s.p.x + 1.3f * cloud(s.p * .7f, 3, 501)); heated(m, s, .22f + .6f * h, ramp(0, .5f, h) * .8f); m.heat = h * .8f; street(s, m); });
    auto fins = [](V p) { float r = ringed(p), x = Rep(p.x - 57.4f, .82f, -6, 6), R = mix(2.55f, 2.05f, ramp(52, 62.5f, p.x - x)), d = Rnd(r - R, std::fabs(x) - .115f - .03f * ramp(R, 1.2f, r), .035f); d = Us(d, r - 1.25f, .10f); d = max(d, p.z - B - 1.88f); return max(max(d, 1.1f - r), In(p.x, 52.2f, 62.6f)); };
    f.add(body, "fins", V(51.8f, -2.9f, B - 2.9f), V(63, 2.9f, B + 2.3f), .03f, fins).tube({V(51, 0, B), V(64, 0, B)}).detail([=](V p) { return fins(p) + dings(p, .010f); }).paint([](const Spot& s, Matter& m) { m = phosphate(s, .62f, Y); float h = ramp(58.5f, 52, s.p.x + 1.6f * cloud(s.p * .6f, 3, 511)); heated(m, s, .18f + .60f * h, ramp(.05f, .7f, h) * .75f * ramp(1.2f, 2.3f, ringed(s.p)), Y); m.heat = h * .7f; street(s, m); }).loose(.006f);
    // collar and front sight tower
    static const vector<V> leg = {V(64.5f, 7.6f, 0), V(65.25f, 12.35f, 0), V(66.55f, 12.35f, 0), V(67.4f, 7.6f, 0)}, hole = {V(65.35f, 8.9f, 0), V(65.68f, 11.35f, 0), V(66.18f, 11.35f, 0), V(66.55f, 8.9f, 0)};
    auto tower = [](V p) { float y = std::fabs(p.y), d = Bev(Poly2(p.x, p.z, leg), y - mix(.62f, .40f, ramp(8, 12, p.z)), .05f); d = Cut(d, Poly2(p.x, p.z, hole) - .12f, .05f); d = Us(d, Rnd(ringed(p) - 2.0f, In(p.x, 64.3f, 67.6f), .12f), .35f); d = Us(d, Rnd(max(In(p.x, 64.7f, 67.2f), std::fabs(p.y) - .55f), In(p.z, 2.45f, B), .10f), .3f); V q(p.x - 65.9f, p.y, p.z - 12.3f); d = Us(d, Bev(max(max(std::fabs(q.x) - .62f, std::fabs(y - .62f - .10f * sat(q.z)) - .10f), In(q.z, -.3f, 1.9f)), (std::fabs(q.x) + q.z - 2.1f) * .75f, .03f), .10f); d = Us(d, Bev(Rect(q.x, q.z + .1f, .6f, .16f), y - .70f, .04f), .08f); return max(max(d, 1.24f - ringed(p)), .38f - len(p.y, p.z - 3.05f)); };
    f.add(body, "front_sight", V(63.9f, -2.4f, 2), V(68, 2.4f, 14.7f), .03f, tower).detail([=](V p) { return tower(p) + cast_skin(p) * ramp(11.6f, 10.6f, p.z); }).paint(steel(.55f, Z)).loose(.005f);
    auto post = [](V p) { float x = p.x - 65.9f; return Bev(min(max(len(x, p.y) - .105f, 12.2f - p.z), max(Six(x, p.y, .24f), In(p.z, 12.2f, 12.55f))), p.z - 13.4f, .012f); }; f.add(body, "post", V(65.5f, -.4f, 12), V(66.3f, .4f, 13.6f), .015f, post).paint([](const Spot& s, Matter& m) { m = blued(s, .5f); lay(m, matter(V(.52f, .47f, .36f), .5f), ramp(13.02f, 13.05f, s.p.z + .02f * grit(s.p * 20)) * .9f); }).solid = false;
    screws(f, body, "tower_pins", {on(V(65.0f, -2.0f, B - .2f), -Y), on(V(66.9f, -2.0f, B - .2f), -Y), on(V(65.0f, 2.0f, B - .2f), Y), on(V(66.9f, 2.0f, B - .2f), Y)}, .22f, CHEESE, bare(.4f), 121, false);
    // earth rod: carries the current home from the muzzle
    f.add(body, "earth_rod", V(37, -.8f, 2.2f), V(68.8f, .8f, 3.9f), .03f, [](V p) { float r = len(p.y, p.z - 3.05f), d = Bev(r - .34f, In(p.x, 37.4f, 68.2f), .06f); return min(d, Bev(Six(p.y, p.z - 3.05f, .58f), In(p.x, 37.75f, 38.5f), .06f)); }).tube({V(37, 0, 3.05f), V(68.5f, 0, 3.05f)}, Z).paint([](const Spot& s, Matter& m) { m = blued(s, .55f); street(s, m); }).dense(.7f); screws(f, body, "earth_nut", {on(V(67.2f, 0, 3.05f), X)}, .52f, NUT, cast(.6f, .3f), 127, false);
    // muzzle: a slotted steel shroud over a ceramic throat
    auto shroud = [](V p) { float r = ringed(p), x = p.x, d = Bev(r - 1.95f - .42f * ramp(71.6f, 72.7f, x), In(x, 67.5f, 74.0f), .08f); d = max(d, (r - 2.37f + x - 74.0f + .42f) * .70711f); d = max(d, 1.55f - r); float a = std::atan2(p.y, p.z - B) / (PI / 3), t = (a - std::round(a)) * PI / 3 * 1.95f, n = (a + .5f - std::round(a + .5f)) * PI / 3 * 2.3f; d = Cut(d, max(Rect(x - 69.55f, t, 1.15f, .001f) - .27f, .5f - r), .05f); return Cut(d, len(n, (x - 74.1f) * .8f) - .33f, .04f); };
    f.add(body, "shroud", V(67.2f, -2.8f, B - 2.8f), V(74.4f, 2.8f, B + 2.8f), .03f, shroud).tube({V(67, 0, B), V(75, 0, B)}).detail([=](V p) { return shroud(p) + dings(p, .016f); }).paint([](const Spot& s, Matter& m) { m = phosphate(s, .55f); float h = ramp(70.5f, 74, s.p.x + .8f * cloud(s.p * .9f, 3, 521)); heated(m, s, .25f + .55f * h, h * .75f); m.heat = h; street(s, m); }).solid = false;
    f.add(body, "throat", V(66.2f, -1.9f, B - 1.9f), V(74.7f, 1.9f, B + 1.9f), .03f, [](V p) { float r = ringed(p); return Rnd(max(r - 1.52f, .92f + .22f * ramp(73.2f, 74.3f, p.x) - r), In(p.x, 66.5f, 74.32f), .10f); }).tube({V(66, 0, B), V(75, 0, B)}).paint([](const Spot& s, Matter& m) { m = ceramic(s, V(.50f, .435f, .32f)); float r = ringed(s.p), h = ramp(72.0f, 74.2f, s.p.x) * .55f + ramp(1.4f, .9f, r) * .75f; lay(m, matter(V(.055f, .050f, .042f), .7f), sat(h + .4f * cloud(s.p * 1.6f, 4, 531)) * .85f); lay(m, matter(V(.10f, .22f, .17f), .8f), ramp(.35f, .7f, cloud(s.p * 1.9f, 4, 532) + h * .4f) * .5f); m.heat = h; }).solid = false;
}

// ------------------------------------------------------------------------------------------------ sight and moving parts
static void sight(Forge& f, int body) {
    static const vector<V> foot = {V(6.0f, 9.6f, 0), V(6.0f, 10.1f, 0), V(6.5f, 10.55f, 0), V(11.4f, 10.55f, 0), V(11.9f, 10.1f, 0), V(11.9f, 9.6f, 0)};
    auto base = [](V p) { return Cut(Slab(p, foot, 1.25f, .06f), max(Rect(p.x - 9, p.y, 1.3f, .78f), 10.35f - p.z), .04f); }; f.add(body, "sight_foot", V(5.6f, -1.7f, 9.3f), V(12.3f, 1.7f, 10.9f), .025f, base).paint(steel(.6f)).dense(1.2f);
    auto ring = [](V p) { V q = p - V(9, 0, 13.4f); float r = len(q.y, q.z), y = std::fabs(q.y), d = Bev(max(r - 1.42f, 1.10f - r), std::fabs(q.x) - .30f, .05f); d = Us(d, Bev(max(y - mix(.95f, .62f, ramp(-3, -1.2f, q.z)), In(q.z, -3.15f, -1.25f)), std::fabs(q.x) - .42f, .06f), .25f); d = max(d, 1.10f + .12f * sat(std::fabs(q.x) / .3f) - r); return Cut(d, Rect(y, q.z + 2.1f, .26f, .36f) - .12f, .05f); };
    Ink clicks = mark(V(8.70f, 0, 13.4f), Y, Z, .04f); for (int i = -4; i <= 4; i++) { float a = (90 + i * 11) * PI / 180, r = i % 2 ? 1.33f : 1.37f; clicks->line({{1.26f * std::cos(a), 1.26f * std::sin(a)}, {r * std::cos(a), r * std::sin(a)}}); } clicks->press();
    f.add(body, "sight_ring", V(8.3f, -1.8f, 10), V(9.8f, 1.8f, 15.1f), .02f, ring).detail([=](V p) { return cut_in(ring(p), (*clicks)(p), .02f); }).paint([=](const Spot& s, Matter& m) { m = blued(s, .55f, Z); street(s, m, .7f); ink(m, s, (*clicks)(s.p) + .01f, V(.52f, .47f, .36f), .8f); }).dense(1.5f);
    auto knob = [](V p, bool fine) { V q = p - V(9.0f, 0, 10.12f); float r = len(q.x, q.z), d = Bev(r - .62f, In(q.y, 1.35f, 1.95f), .07f); if (fine) d += .035f * weave(std::atan2(q.x, q.z) * 30 / (2 * PI)) * sat((r - .5f) * 30) * sat((q.y - 1.42f) * 40) * sat((1.88f - q.y) * 40); return min(d, Bev(r - .3f, In(q.y, 1.0f, 1.45f), .03f)); };
    f.add(body, "sight_knob", V(8.1f, .8f, 9.2f), V(9.9f, 2.3f, 11), .02f, [=](V p) { return knob(p, false); }).detail([=](V p) { return knob(p, true); }).paint(cast(.7f, .25f)); screws(f, body, "sight_screws", {on(V(7.1f, 0, 10.55f), Z, X), on(V(10.9f, 0, 10.55f), Z, X)}, .30f, CHEESE, blue(.6f), 131);
}
static void moving(Forge& f, int mag, int bolt, int trigger, int witness, int glass_) {
    // magazine: pressed steel box, ribs, windows, slugs waiting
    auto box = [](V p) { V q = p - V(16.6f, 0, 0); float y = std::fabs(q.y), d = Rnd(Rect(q.x, q.y, 3.06f, .86f) - .3f, In(q.z, -7.6f, 3.1f), .04f); for (float x : {-2.2f, .9f, 2.4f}) d = Us(d, Rnd(std::fabs(q.x - x) - .20f, max(y - 1.26f, In(q.z, -7.0f, -1.6f)), .10f), .12f); d = Cut(d, max(Rect(q.x + .65f, q.z + 4.2f, .30f, 2.0f) - .14f, .8f - y), .03f); return max(d, -max(Rect(q.x, q.y, 3.15f, .98f), -7.2f - q.z)); };
    Ink n20 = mark(V(16.6f, -1.16f, -2.3f), -X, Z, .055f); n20->text("20", .66f, .1f, .55f, 1).press(); f.add(mag, "box", V(12.8f, -1.6f, -8), V(20.4f, 1.6f, 3.5f), .03f, box).paint([=](const Spot& s, Matter& m) { m = phosphate(s, .7f, Z); street(s, m); ink(m, s, (*n20)(s.p), V(.50f, .46f, .36f), .62f); }).dense(.8f).solid = false;
    f.add(mag, "floor", V(12.6f, -1.8f, -8.4f), V(20.6f, 1.8f, -7.2f), .03f, [](V p) { return Rnd(Rect(p.x - 16.5f, p.y, 3.3f, 1.12f) - .28f, In(p.z, -8.05f, -7.5f), .12f); }).paint(cast(.6f, .3f)).dense(.7f); screws(f, mag, "floor_screw", {on(V(16.6f, 0, -8.05f), -Z, X)}, .35f, ROUND, blue(.6f), 141, false);
    auto slugs = [](V p) { float d = 9; for (int i = 0; i < 9; i++) { float r = len(p.y - (i & 1 ? .16f : -.16f), p.z - 2.95f + i * 1.05f) - .56f; d = min(d, Bev(r, max(In(p.x, 13.6f, 19.6f), (r + p.x - 19.2f) * .7f), .05f)); } return d; };
    f.add(mag, "slugs", V(13.2f, -1, -6.4f), V(20, 1, 3.9f), .03f, slugs).paint(with([](const Spot& s) { return copper(s, .22f); }, .6f)).dense(.7f).solid = false;
    // bolt: turned, polished by its own work, blued handle with a bakelite ball
    auto body_ = [](V p) { float r = ringed(p), d = Bev(r - 1.22f, In(p.x, 9.0f, 17.6f), .06f); d = min(d, Bev(r - .95f, In(p.x, 6.4f, 9.2f), .06f)); for (float x : {10.4f, 11.0f, 11.6f}) d = max(d, .06f - len(r - 1.24f, p.x - x)); return Cut(d, max(Rect(p.x - 16.7f, p.z - B - .1f, 1.0f, .28f), .95f - p.y), .03f); };
    f.add(bolt, "bolt", V(6, -1.6f, B - 1.6f), V(18, 1.6f, B + 1.6f), .025f, body_).tube({V(6, 0, B), V(18, 0, B)}, -Y).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Y, .16f); smear(m, s, .7f); grime(m, s, .7f, .9f); }).dense(1.1f);
    f.add(bolt, "handle", V(13.2f, .3f, 6.6f), V(15.4f, 3.8f, 8.1f), .025f, [](V p) { return Us(Bev(max(In(p.x, 13.6f, 15.0f), std::fabs(p.z - 7.3f) - .33f), In(p.y, .6f, 2.15f), .06f), Taper(p, V(14.3f, 1.9f, 7.3f), V(14.1f, 3.35f, 7.55f), .30f, .22f), .18f); }).paint(blue(.75f, Y)); f.add(bolt, "ball", V(13, 2.6f, 6.5f), V(15.2f, 5.1f, 8.8f), .03f, [](V p) { V q = p - V(14.05f, 3.85f, 7.63f); return Us(len(q * V(1, .92f, 1)) - .80f, Rod(p, V(14.1f, 3.0f, 7.5f), V(14.05f, 3.5f, 7.6f), .42f, .05f), .1f); }).paint(with([](const Spot& s) { return bakelite(s, V(.045f, .020f, .014f), .5f); }, .5f)).loose(.005f);
    f.add(bolt, "claw", V(12.3f, .6f, B - 1.1f), V(17.8f, 1.6f, B), .025f, [](V p) { return Bev(Rect(p.x - 15.0f, p.z - B + .55f, 2.4f, .24f), In(p.y, .9f, 1.30f), .04f); }).paint(blue(.6f)).solid = false;
    auto blade = std::make_shared<vector<V>>(xz({{5.0f, 3.4f}, {5.5f, 2.2f}, {5.25f, 1.2f}, {5.9f, .25f}}, 8)); auto trig = [=](V p) { return Curve(V(p.x, p.y * .55f, p.z), *blade, .24f); }; f.add(trigger, "blade", V(4.4f, -.8f, -.2f), V(6.4f, .8f, 3.9f), .02f, trig).detail([=](V p) { return trig(p) + .012f * weave(p.y / .11f) * ramp(2.0f, 1.6f, p.z) * ramp(5.3f, 5.6f, p.x + .2f); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Z, .2f); grime(m, s, .5f); }).loose(.004f);
    // the witness: a column of light in the gauge glass
    f.add(witness, "column", on_glass(3.5f) - V(3.2f, .6f, 1.9f), on_glass(3.5f) + V(3.2f, .6f, 1.9f), .03f, [](V p) { V q = p - on_glass(0); return Rnd(len(p.y, dot(q, SN)) - .37f, In(dot(q, SD), 1.15f, 6.2f), .08f); }).tube({on_glass(1), on_glass(6.4f)}, -SN).paint([](const Spot& s, Matter& m) { m = matter(V(.10f, .42f, .20f), .5f); m.glow = .85f + .15f * grit(V(dot(s.p, SD) * 2.2f, s.p.y * 4, 0), 541); });
    f.add(glass_, "gauge", on_glass(3.65f) - V(3.6f, .9f, 2.4f), on_glass(3.65f) + V(3.6f, .9f, 2.4f), .03f, [](V p) { V q = p - on_glass(0); float r = len(p.y, dot(q, SN)); return Bev(max(r - .575f, .47f - r), In(dot(q, SD), .95f, 6.4f), .015f); }).tube({on_glass(.9f), on_glass(6.5f)}, -SN).glass().dense(1.5f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.030f, .046f, .038f)); m.mask *= .5f; });
}

// The courier's hands in the aiming pose, for looking only.
static bool hands(Room& r) {
    Rig rest, aim_; Model m; vector<string> b; if (!rest.load("Saved/Crew/rest.pose") || !aim_.load("Saved/Crew/aim.pose") || !load_model("Saved/Atelier/courier_0.mdl", m, b)) return false; Pose g = carry(aim_); bend(m, b, rest, aim_);
    Mesh h; vector<int> id(m.v.size(), -1); for (auto& t : m.t) { bool in = true; for (int k = 0; k < 3; k++) { V p = g.in(m.v[t[k]].p); in &= p.x > -24 && p.z < 9; } if (!in) continue; Tri q; for (int k = 0; k < 3; k++) { int v = t[k]; if (id[v] < 0) { id[v] = int(h.p.size()); h.p.push_back(g.in(m.v[v].p)); V n = m.v[v].n; h.n.push_back(V(dot(n, g.m[0]), dot(n, g.m[1]), dot(n, g.m[2]))); } q[k] = id[v]; } h.t.push_back(q); }
    r.guests.push_back({h, V(.075f, .052f, .036f), .62f}); return true;
}

int main(int argc, char** argv) {
    Forge f("oxide", argc, argv); f.eyes = {V(-33, -12.4f, 16.8f), V(-17, 0, 13.4f)};
    int body = f.part("body"), mag = f.part("mag", turn(V(16.6f, 0, 1.6f), 0), V(0, 0, -1), 14), bolt = f.part("bolt", turn(V(14.3f, 0, B), 0), V(-1, 0, 0), 5.8f), trigger = f.part("trigger", turn(V(5.0f, 0, 3.4f), 0), V(0, 1, 0), 0, 11), selector = f.part("selector", turn(V(-1.6f, -2.2f, 5.55f), 0), V(0, 1, 0), 0, 70);
    int vents = f.part("vents", hinge(0), V(0, -1, 0), 0, 62), witness = f.part("witness", aim(on_glass(1.15f), SN, SD), X, 5.05f), glass_ = f.part("glass"); f.parts[vents].seats.clear(); for (int i = 0; i < 6; i++) f.parts[vents].seats.push_back(hinge(i));
    receiver(f, body, selector); stock(f, body); chamber(f, body, glass_); leads(f, body); venting(f, body, vents); barrel(f, body); sight(f, body); moving(f, mag, bolt, trigger, witness, glass_);
    f.note("muzzle", V(74.3f, 0, B)); f.note("bore", X); f.note("sight_eye", V(-17, 0, 13.4f)); f.note("sight_rear", V(9, 0, 13.4f)); f.note("sight_front", V(65.9f, 0, 13.4f)); f.note("eject_at", V(13.8f, 2.3f, 6.7f)); f.note("eject_toward", unit(V(-.25f, 1, .45f))); f.note("mag_seat", V(16.6f, 0, 1.6f)); f.note("mag_path", V(0, 0, -1)); f.note("bolt_knob", V(14.05f, 3.85f, 7.63f));
    f.note("witness_from", on_glass(1.15f)); f.note("witness_toward", SD); f.note("witness_length", 5.05f); f.note("witness_radius", .37f); f.note("spark_from", V(28.3f, 0, B)); f.note("spark_to", V(30.4f, 0, B)); f.note("wrist_right", WRIST_R); f.note("wrist_left", WRIST_L); f.note("flame", V(.10f, 1, .36f));
    f.shots = {{"beauty", V(8, -82, 34), V(20, 0, 3.6f), 46}, {"left", V(21.5f, -210, 4), V(21.5f, 0, 2.6f), 29}, {"right", V(21.5f, 210, 4), V(21.5f, 0, 2.6f), 29}, {"hip", V(-33, -12.4f, 16.8f), V(67, -12.4f, 16.8f), 66, true}, {"aim", V(-17, 0, 13.4f), V(83, 0, 13.4f), 52, true},
        {"close_cab", V(-15, -14, 19), V(1.5f, 0, 8.6f), 38}, {"close_chamber", V(17, -26, 16), V(29.5f, 0, 6.6f), 40}, {"close_vents", V(37, -24, 19), V(47, 0, 7), 42}, {"close_muzzle", V(88, -21, 13), V(68, 0, 7.4f), 38}, {"top", V(20, -1, 150), V(21.5f, 0, 0), 40}, {"behind", V(-55, -40, 30), V(12, 0, 3), 44}};
    if (f.said("hands")) f.guests = hands; return f.run();
}
