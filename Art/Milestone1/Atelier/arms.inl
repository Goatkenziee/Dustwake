// What the couriers' guns have in common: the grip the hand is modelled round, trigger and guard, the witness glass on its slope,
// sights, magazines, stocks, barrels, and a year on the road. Include after forge.inl and grip.inl.
// Gun space: x along the barrel, y to the right, z up, centimetres, origin in the right palm.
#pragma once
#include <memory>
static const float B = 6.4f;                       // height of the bore
static const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
typedef std::shared_ptr<Mark> Ink;
static Ink mark(V at, V right, V up, float line, float wrap = 0) { return std::make_shared<Mark>(at, right, up, line, wrap); }
static float Side(float y, float s) { return s - std::fabs(y); }                                   // below 0 beyond s on both sides
static float ringed(V p) { return len(p.y, p.z - B); }                                             // distance from the bore
static float hump(float x, float a, float w) { return std::exp(-sq_((x - a) / w)); }
static float Tooth(float x, float pitch) { x = x / pitch - std::floor(x / pitch); return std::fabs(x * 2 - 1); }   // 0 in the valley, 1 on the crest

// ------------------------------------------------------------------------------------------------ paint
struct Stripe { Pose at; V plate, screw; float r; }; static vector<Stripe> stripes;                // paint across screw and plate; out of line where somebody turned the screw
struct Zone { float x, w, much, z0 = -99, z1 = -98; };                                              // a place along the gun
static vector<Zone> sooty, green; static V HELD[2] = {V(1, 0, -4), V(28, -2, 2.6f)};               // where fire blackens it, where copper has run, where the hands are
static void street(const Spot& s, Matter& m, float much = 1) {                                     // what a year on the road does to all of it
    float up = ramp(.1f, .9f, s.g.z); rain(m, s, .5f * much); grime(m, s, .62f * much, .45f); float a = 0, b = 0; for (auto& z : sooty) a += hump(s.p.x, z.x, z.w) * z.much * ramp(z.z0, z.z1, s.p.z); if (a > .03f) soot(m, s, a);
    for (auto& z : green) b += hump(s.p.x, z.x, z.w) * z.much; if (b > .02f) { b *= ramp(.18f, .62f, hollow(s) * .8f + .5f * cloud(V(s.p.x * 1.7f, s.p.y * 1.7f, s.p.z * .7f), 4, 401)); lay(m, matter(mix(V(.075f, .20f, .155f), V(.20f, .36f, .29f), .5f + .5f * grit(s.p * 9, 402)), .88f), b * .55f * much); }
    dusting(m, s, (.32f + .32f * up) * much); smear(m, s, .35f * much); for (V h : HELD) polish(m, s, h, 6.5f, .35f);
    for (auto& k : stripes) { V q = s.p - k.at.t; if (len2(q) > 1) continue; float h = dot(q, k.at.m[2]); if (std::fabs(h) > .3f) continue; bool in = len2(q - k.at.m[2] * h) < sq_(k.r); V d = in ? k.screw : k.plate; float a = dot(q, d), w = dot(q, cross(k.at.m[2], d)); float e = max(std::fabs(w + .02f * grit(s.p * 6, 403)) - .055f - .015f * grit(s.p * 9, 404), In(a, k.r * .15f, k.r * 1.95f)); if (e < .05f) ink(m, s, e, V(.47f, .36f, .17f), .80f, .55f); }
}
static Coat with(function<Matter(const Spot&)> base, float dirt = 1) { return [=](const Spot& s, Matter& m) { m = base(s); street(s, m, dirt); }; }
static Coat steel(float worn = .42f, V dir = X) { return with([=](const Spot& s) { return phosphate(s, worn, dir); }); }
static Coat blue(float worn = .4f, V dir = X) { return with([=](const Spot& s) { return blued(s, worn, dir); }); }
static Coat bare(float dull = .35f, V dir = X) { return with([=](const Spot& s) { return raw_steel(s, dir, dull); }); }
static Coat cast(float worn = .45f, float gr = .3f) { return with([=](const Spot& s) { return bronze(s, worn, gr); }); }
static Coat red_copper(float old) { return with([=](const Spot& s) { return copper(s, old); }); }
static Coat oiled(float worn = .55f, V along = X) { return with([=](const Spot& s) { return walnut(s, along, worn); }, .8f); }
static void heated(Matter& m, const Spot& s, float t, float much, V dir = X) { Matter h = hot_steel(s, t, dir); h.high = 0; lay(m, h, much); }

static void screws(Forge& f, int part, const string& name, vector<Pose> at, float r, int kind, Coat coat, uint32_t seed = 3, bool painted = true) {
    auto k = std::make_shared<Screws>(at, r, kind, seed);
    if (painted) for (auto& q : k->at) { uint32_t h = seed++ * 7919; float a = chance(h) * 2 * PI, b = a + (chance(h) < .25f ? .35f + .8f * chance(h) : .05f * chance(h)); if (chance(h) < .75f) stripes.push_back({q, q.m[0] * std::cos(a) + q.m[1] * std::sin(a), q.m[0] * std::cos(b) + q.m[1] * std::sin(b), r}); }
    f.add(part, name, k->lo, k->hi, r > .3f ? .02f : .016f, [=](V p) { return (*k)(p); }).detail([=](V p) { return (*k)(p, true); }).paint(coat).loose(.0045f).solid = false;
}
static V reach(const Fn& d, V from, V dir) { for (int i = 0; i < 80; i++) { float e = d(from); if (e < .0005f) break; from = from + dir * e; } return from; }                   // walks onto a surface
static vector<V> xz(std::initializer_list<array<float, 2>> k, int n) { vector<V> v; for (auto& a : k) v.push_back(V(a[0], 0, a[1])); return Spline(v, n); }
static std::shared_ptr<vector<V>> shape(std::initializer_list<array<float, 2>> k) { auto v = std::make_shared<vector<V>>(); for (auto& a : k) v->push_back(V(a[0], a[1], 0)); return v; }     // an outline seen from the side
static std::shared_ptr<vector<V>> soft(std::initializer_list<array<float, 2>> k, int n) { vector<V> v; for (auto& a : k) v.push_back(V(a[0], a[1], 0)); v.push_back(v[0]); v.push_back(v[1]); vector<V> s = Spline(v, n); auto o = std::make_shared<vector<V>>(); for (int i = 0; i < int(k.size()) * n; i++) o->push_back(s[i]); return o; }   // the same, with a smooth line

// ------------------------------------------------------------------------------------------------ grip and trigger
static float gripX(V p) { return p.x - (.75f + .27f * (p.z + 1)); }
static float gripShape(V p) {  // the hand is modelled around this section: do not change it
    V q(gripX(p), p.y, p.z); float w = 1.42f + .24f * std::exp(-sq_((p.z + 5.2f) * .33f)), l = 2.12f + .32f * ease(-7, -10.5f, p.z) + .55f * ease(-.6f, 2.6f, p.z), d = (len(q.x / l, q.y / w) - 1) * w; d += .10f * std::cos((p.z + 1.1f) * 2 * PI / 2.35f) * sat(q.x) * ease(-9.4f, -8, p.z);
    float tang = Ext(Box2(p.x + 2.4f, p.z - 1.9f, 2.9f, 1.5f, 1.1f), p.y, 1.35f, .6f); d = Us(d, tang, 1.6f); return Is(d, In(p.z, -10.4f, 3.4f), .25f);
}
static float woodTop(V p) { return p.z - 1.15f - .10f * (p.x + 1); }                                // where the scales of the grip end
enum Hold { CHEQUERED, RIBBED, TAPED };
static void grip(Forge& f, int body, int kind, Coat frame) {
    auto spine = [](V p) { return Bev(gripShape(p) - .02f, min(std::fabs(p.y) - .34f, -woodTop(p)), .04f); }; f.add(body, "grip_frame", V(-6, -2.2f, -11.2f), V(5, 2.2f, 3.9f), .03f, spine).paint(frame).loose(.005f);
    auto field = [](V p) { float u = gripX(p); return max(max(std::fabs(u + .05f) - 1.32f, std::fabs(p.z + 5.0f) - 3.55f), (std::fabs(u + .05f) + std::fabs(p.z + 5.0f) - 4.2f) * .7071f); };
    for (int k = 0; k < 2; k++) { float s = k ? 1.f : -1.f; auto wood = [=](V p) { return Bev(gripShape(p), max(.37f - p.y * s, woodTop(p) + .03f), .03f); };
        f.add(body, k ? "grip_right" : "grip_left", k ? V(-6, .2f, -11) : V(-6, -3, -11), k ? V(5, 3, 2.2f) : V(5, -.2f, 2.2f), .04f, wood).detail([=](V p) { float d = wood(p), c = field(p), u = gripX(p); if (kind == RIBBED) { if (c < .12f) d += sat(-c * 12) * .06f * ramp(.35f, .75f, weave(p.z / .42f)); } else if (c < .12f) d += sat(-c * 20) * .028f * knurl(p.z, u * 1.7f, .17f) + .03f * ramp(.05f, 0, std::fabs(c - .03f)); return d + dings(p, .010f); })
            .paint([=](const Spot& q, Matter& m) { if (kind == RIBBED) m = bakelite(q, V(.045f, .026f, .019f), .5f); else { m = walnut(q, unit(V(.27f, 0, 1)), .6f); if (field(q.p) < 0) { m.col = m.col * .72f; m.rough += .06f; } } polish(m, q, V(.5f, q.p.y, -4.5f), 5, .55f); street(q, m, .8f); }).loose(.006f); }
    vector<Pose> gs; for (float s : {-1.f, 1.f}) for (V at : {V(.62f, 0, -.55f), V(-1.95f, 0, -9.55f)}) gs.push_back(on(reach(gripShape, at + V(0, 3 * s, 0), V(0, -s, 0)), V(0, s, 0))); screws(f, body, "grip_screws", gs, .29f, ROUND, blue(.7f), 41, false);
    auto cap = [](V p) { return Bev((len(gripX(p) / 2.56f, p.y / 1.56f) - 1) * 1.5f, In(p.z, -11.05f, -10.25f), .12f); }; f.add(body, "grip_cap", V(-5.3f, -2, -11.4f), V(2, 2, -9.9f), .03f, cap).paint(steel(.7f));
    if (kind == TAPED) { auto wound = [](V p, bool fine) { float a = p.z / .85f + .10f * p.y; return Is(gripShape(p) - .07f - (fine ? .03f * (a - std::floor(a)) : .012f), In(p.z, -8.1f, -2.0f), .03f); };
        f.add(body, "grip_tape", V(-5.4f, -2.4f, -8.6f), V(4, 2.4f, -1.6f), .035f, [=](V p) { return wound(p, false); }).detail([=](V p) { return wound(p, true); }).paint([=](const Spot& q, Matter& m) { m = tape(q, Z, V(.052f, .048f, .040f), .6f); polish(m, q, V(1, q.p.y, -4.5f), 5, .5f); street(q, m, .8f); }).loose(.006f); }
}
static void trigger_group(Forge& f, int body, int trigger, Coat bow_coat) {
    auto bow = std::make_shared<vector<V>>(xz({{2.5f, .9f}, {3.0f, -.1f}, {3.9f, -.45f}, {6.0f, -.55f}, {8.6f, -.20f}, {9.75f, .9f}, {10.1f, 2.4f}}, 9)); auto guard = [=](V p) { float d = Curve(V(p.x, p.y * .42f, p.z), *bow, .25f); d = Us(d, Bev(max(In(p.x, 9.3f, 11.9f), In(p.z, 1.45f, 1.95f)), std::fabs(p.y) - .95f, .08f), .35f); d = Us(d, Bev(max(In(p.x, 1.4f, 3.3f), In(p.z, .9f, 1.95f)), std::fabs(p.y) - .80f, .10f), .3f); return max(d, -max(len(p.x - 10.9f, p.y) - .17f, -5.f)); };
    f.add(body, "guard", V(.6f, -1.6f, -1.4f), V(12.8f, 1.6f, 2.7f), .025f, guard).detail([=](V p) { return guard(p) + dings(p, .008f); }).paint(bow_coat);
    auto latch = [](V p) { V q = p - V(11.95f, 0, 1.35f); float d = Bev(max(In(q.x, -.18f, .22f), In(q.z, -1.75f, .7f)), std::fabs(q.y) - .62f, .06f); return min(d, Bev(Rect(q.x + .3f, q.z + 1.65f, .55f, .14f), std::fabs(q.y) - .82f, .05f)); };
    f.add(body, "mag_latch", V(10.7f, -1.2f, -.9f), V(12.6f, 1.2f, 2.5f), .025f, latch).detail([=](V p) { return latch(p) + .02f * ramp(-.12f, -.2f, p.z) * weave(p.y / .14f); }).paint(steel(.8f));
    auto blade = std::make_shared<vector<V>>(xz({{5.0f, 3.4f}, {5.5f, 2.2f}, {5.25f, 1.2f}, {5.9f, .25f}}, 8)); auto trig = [=](V p) { return Curve(V(p.x, p.y * .55f, p.z), *blade, .24f); };
    f.add(trigger, "blade", V(4.4f, -.8f, -.2f), V(6.4f, .8f, 3.9f), .02f, trig).detail([=](V p) { return trig(p) + .012f * weave(p.y / .11f) * ramp(2.0f, 1.6f, p.z) * ramp(5.3f, 5.6f, p.x + .2f); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Z, .2f); grime(m, s, .5f); }).loose(.004f);
}
// The lever under the left thumb. half: the plate it turns on lies at y = -half.
static void lever(Forge& f, int selector, float half, Coat coat) {
    auto l = [=](V p) { V q = p - V(-1.6f, -half, 5.55f); float d = Bev(len(q.x, q.z) - .50f, In(q.y, -.36f, .2f), .06f), a = 25 * PI / 180, u = q.x * std::cos(a) + q.z * std::sin(a), w = q.z * std::cos(a) - q.x * std::sin(a); d = Us(d, Bev(max(In(u, 0, 1.70f), std::fabs(w) - mix(.32f, .20f, sat(u / 1.7f))), In(q.y, -.50f, -.14f), .05f), .12f); d = Us(d, Bev(len(u - 1.58f, w) - .27f, In(q.y, -.76f, -.14f), .05f), .1f); return Cut(d, max(std::fabs(q.x - q.z) * .7071f - .06f, q.y + .28f), .01f); };
    f.add(selector, "lever", V(-2.7f, -half - 1, 4.7f), V(.6f, -half + .4f, 6.9f), .02f, l).detail([=](V p) { V q = p - V(-1.6f, -half, 5.55f); float a = 25 * PI / 180, u = q.x * std::cos(a) + q.z * std::sin(a), w = q.z * std::cos(a) - q.x * std::sin(a); return l(p) + .02f * sat((-q.y - .68f) * 40) * (1 - weave((u + w * .3f) / .11f)); }).paint(coat).dense(1.2f);
}

// ------------------------------------------------------------------------------------------------ the witness: a gauge glass lying on a slope that faces the shooter
struct Slope {  // from C0 up to C1; the glass begins `from` along it and is `l` long
    V C0, D, N; float l; Slope(V a, V b, float from, float l) : D(unit(b - a)), l(l) { N = V(-D.z, 0, D.x); C0 = a + D * from; } V at(float s, float up = 0) const { return C0 + D * s + N * (.15f + up); }
    float bed(float d, V p) const { V q = p - at(0); float s = dot(q, D), u = dot(q, N); return Cut(d, Bev(len(p.y, u - .1f) - .95f, In(s, -.35f, l + .65f), .05f), .06f); }
};
static void witness_glass(Forge& f, const Slope& w, int body, int witness, int glass_, V light, float worn = .62f) {
    auto gland = [=](V p, float s0, float dir, bool fine) {
        V c = p - w.at(s0), q(c.y, dot(c, w.N), dot(c, w.D) * dir); float r = len(q.x, q.y), d = Bev(Six(q.x, q.y, .70f), In(q.z, 0, .62f), .02f); d = max(d, (r - .77f + std::fabs(q.z - .31f) * 1.2f - .28f) * .64f); float cap = Bev(r - .69f, In(q.z, .60f, 1.02f), .06f);
        if (fine) cap += .03f * sat((r - .60f) * 50) * sat((q.z - .64f) * 40) * sat((1 - q.z) * 40) * (1 - weave(std::atan2(q.x, q.y) * 28 / (2 * PI))); d = min(d, cap); d = min(d, Rnd(r - .52f, In(q.z, -.75f, .1f), .05f)); d = Us(d, len(r - .50f, q.z + .52f) - .13f, .08f); return max(d, -max(r - .585f, .5f - q.z)); };
    for (int k = 0; k < 2; k++) { float s0 = k ? w.l - .3f : .35f, dir = k ? -1.f : 1.f; V c = w.at(s0); f.add(body, k ? "gauge_high" : "gauge_low", c - V(1.3f, 1.1f, 1.2f), c + V(1.3f, 1.1f, 1.2f), .02f, [=](V p) { return gland(p, s0, dir, false); }).detail([=](V p) { return gland(p, s0, dir, true); }).paint(cast(worn, .28f)).dense(1.4f); }
    float a = 1.15f, b = w.l - 1.1f; V mid = w.at((a + b) / 2); f.add(witness, "column", mid - V(w.l * .5f, .6f, w.l * .4f), mid + V(w.l * .5f, .6f, w.l * .4f), .03f, [=](V p) { V q = p - w.at(0); return Rnd(len(p.y, dot(q, w.N)) - .37f, In(dot(q, w.D), a, b), .08f); }).tube({w.at(a - .15f), w.at(b + .2f)}, -w.N).paint([=](const Spot& s, Matter& m) { float l = dot(s.p - w.at(0), w.D), e = min(l - a, b - l); m = matter(light * .55f, .45f); m.glow = sat(.40f + .20f * grit(V(l * 1.7f, s.p.y * 3, 0), 541) + .22f * grit(s.p * 7, 542) + .16f * grit(s.p * 19, 543)) * mix(.25f, 1.f, ramp(0, .45f, e)); });
    f.add(glass_, "gauge", mid - V(w.l * .55f, .9f, w.l * .45f), mid + V(w.l * .55f, .9f, w.l * .45f), .03f, [=](V p) { V q = p - w.at(0); float r = len(p.y, dot(q, w.N)); return Bev(max(r - .575f, .47f - r), In(dot(q, w.D), .95f, b + .2f), .015f); }).tube({w.at(.9f), w.at(b + .3f)}, -w.N).glass().dense(1.5f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.030f, .046f, .038f)); m.mask *= .5f; });
    f.note("witness_from", w.at(a)); f.note("witness_toward", w.D); f.note("witness_length", b - a); f.note("witness_radius", .37f); f.note("flame", light); f.flame = light;
}
static Ink witness_scale(const Slope& w) { Ink k = mark(w.at(0, -.15f), Y, w.D, .030f); int n = int((w.l - 2.4f) / .235f); for (int i = 0; i <= n; i++) { float x = 1.35f + i * .235f, l = i % 5 ? .16f : .32f; k->line({{1.03f, x}, {1.03f + l, x}}).line({{-1.03f, x}, {-1.03f - l, x}}); } k->press(); return k; }

// ------------------------------------------------------------------------------------------------ sights
// A short collimator: a tube in two clamps, lens at both ends, drums for windage and height. Its axis lies at height z, its middle at x.
static void tube_sight(Forge& f, int body, int glass_, float x, float z, float top, float half, Coat coat, Coat hoop) {
    const float R = 1.62f, I = 1.33f; auto r_ = [=](V p) { return len(p.y, p.z - z); };
    auto tube_ = [=](V p) { float r = r_(p), u = p.x - x, d = Bev(r - R, In(u, -half, half), .05f); d = min(d, Bev(r - R - .16f, In(u, -half, -half + .85f), .07f)); d = min(d, Bev(r - R - .30f, In(u, half - 1.25f, half + .15f), .08f)); d = Us(d, Bev(len(u - .1f, p.y) - .62f, In(p.z - z, 1.2f, R + .42f), .05f), .12f); d = Us(d, Bev(len(u - .1f, p.z - z) - .62f, In(p.y, 1.2f, R + .42f), .05f), .12f); return max(d, I + .10f * sat(1 - (half - std::fabs(u)) * 2) - r); };
    f.add(body, "sight_tube", V(x - half - .4f, -2.4f, z - 2.4f), V(x + half + .6f, 2.5f, z + 2.5f), .025f, tube_).detail([=](V p) { float u = p.x - x, r = r_(p); return tube_(p) + .02f * sat((r - R - .1f) * 30) * weave(std::atan2(p.y, p.z - z) * 34 / (2 * PI)) * ramp(half - 1.2f, half - 1.0f, u) + dings(p, .010f); }).paint(coat).dense(1.25f).solid = false;
    auto drum = [=](V q, bool fine) { float r = len(q.x, q.y), d = Bev(r - .52f, In(q.z, 0, .46f), .05f); if (fine) d += .03f * sat((r - .44f) * 40) * weave(std::atan2(q.x, q.y) * 22 / (2 * PI)); return Cut(d, max(std::fabs(q.x) - .06f, .30f - q.z), .01f); }; Pose A = on(V(x + .1f, 0, z + R + .38f), Z, X), C = on(V(x + .1f, R + .38f, z), Y, X);
    f.add(body, "sight_drums", V(x - .8f, -1, z - .8f), V(x + 1, R + 1.1f, z + R + 1.1f), .02f, [=](V p) { return min(drum(A.in(p), false), drum(C.in(p), false)); }).detail([=](V p) { return min(drum(A.in(p), true), drum(C.in(p), true)); }).paint(hoop).solid = false;
    auto mount = [=](V p) { float u = std::fabs(p.x - x), r = r_(p), foot = Bev(Rect(p.x - x, p.y, half * .78f, 1.15f), In(p.z, top - .05f, top + .55f), .08f); float hoops = max(max(r - R - .28f, R - .01f - r), std::fabs(u - half * .42f) - .36f), leg = Bev(max(u - half * .42f - .36f - .5f * ramp(top + 1.1f, top + .4f, p.z), std::fabs(p.y) - .62f - .35f * ramp(top + 1.0f, top + .4f, p.z)), In(p.z, top + .3f, z - R + .25f), .05f); leg = Cut(leg, Rect(p.x - x, p.z - (top + z - R) * .5f - .12f, half * .16f, max((z - R - top) * .5f - .62f, .02f)) - .16f, .05f); float d = min(Us(foot, leg, .18f), hoops); d = min(d, Bev(max(std::fabs(u - half * .42f) - .36f, std::fabs(std::fabs(p.y) - R - .42f) - .26f), std::fabs(p.z - z) - .30f, .04f)); return max(d, R - .01f - r); };
    f.add(body, "sight_mount", V(x - half, -2.6f, top - .3f), V(x + half, 2.6f, z + 2.2f), .025f, mount).detail([=](V p) { return mount(p) + dings(p, .006f); }).paint(hoop).dense(1.2f); vector<Pose> sc; for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f}) sc.push_back(on(V(x + a * half * .42f, b * (R + .42f), z + .30f), Z, X)); for (float a : {-1.f, 1.f}) sc.push_back(on(V(x + a * half * .60f, -.75f * a, top + .55f), Z, X)); screws(f, body, "sight_screws", sc, .19f, SOCKET, blue(.5f), 131, false);
    for (int k = 0; k < 2; k++) { float a = x + (k ? half - .55f : -half + .35f); f.add(glass_, k ? "lens_front" : "lens_rear", V(a - .25f, -1.5f, z - 1.5f), V(a + .25f, 1.5f, z + 1.5f), .03f, [=](V p) { return Bev(r_(p) - I - .02f, std::fabs(p.x - a) - .06f, .02f); }).glass().dense(.8f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.050f, .034f, .060f)); m.mask *= .35f; }); }
}
// A ring on a foot with a folding post far in front, both on the line of sight.
static void ring_sight(Forge& f, int body, float x, float z, float top, Coat coat) {
    auto foot = [=](V p) { return Cut(Bev(Rect(p.x - x, p.y, 2.7f, 1.15f), In(p.z, top - .1f, top + .75f), .22f), max(Rect(p.x - x, p.y, 1.3f, .72f), top + .5f - p.z), .04f); }; f.add(body, "sight_foot", V(x - 3, -1.5f, top - .4f), V(x + 3, 1.5f, top + 1), .025f, foot).paint(coat).dense(1.2f); float h = z - top;
    auto ring = [=](V p) { V q = p - V(x, 0, z); float r = len(q.y, q.z), y = std::fabs(q.y), d = Bev(max(r - 1.42f, 1.12f - r), std::fabs(q.x) - .28f, .05f); d = Us(d, Bev(max(y - mix(.95f, .62f, ramp(-3, -1.2f, q.z)), In(q.z, -h + .35f, -1.25f)), std::fabs(q.x) - .40f, .06f), .25f); d = max(d, 1.12f - r); return Cut(d, Rect(y, q.z + 2.1f, .26f, .36f) - .12f, .05f); }; f.add(body, "sight_ring", V(x - .8f, -1.8f, top), V(x + .8f, 1.8f, z + 1.7f), .02f, ring).paint(coat).dense(1.5f);
    screws(f, body, "sight_screws", {on(V(x - 2.0f, 0, top + .75f), Z, X), on(V(x + 2.0f, 0, top + .75f), Z, X)}, .28f, CHEESE, blue(.6f), 131);
}

// ------------------------------------------------------------------------------------------------ barrels
static void plain_barrel(Forge& f, int body, float a, float b, float r, function<float(float)> hot) {
    f.add(body, "barrel", V(a - .3f, -r - .6f, B - r - .6f), V(b + .3f, r + .6f, B + r + .6f), .03f, [=](V p) { return Bev(ringed(p) - r, In(p.x, a, b), .04f); }).tube({V(a - .2f, 0, B), V(b + .2f, 0, B)}).paint([=](const Spot& s, Matter& m) { m = blued(s, .5f); float h = hot(s.p.x); if (h > .02f) heated(m, s, .18f + .62f * h, ramp(0, .5f, h) * .8f); m.heat = h; street(s, m); }).dense(.9f);
}
static void fins(Forge& f, int body, float a, float b, float r0, float r1, float pitch, float hot_at, float width) {
    int n = int((b - a) / pitch); float mid = (a + b) / 2; auto d_ = [=](V p) { float r = ringed(p), x = p.x - mid, k = clampf(std::round(x / pitch - .5f * (n & 1 ? 0 : 1)) + .5f * (n & 1 ? 0 : 1), -n * .5f, n * .5f), u = x - k * pitch, R = mix(r0, r1, sat((p.x - a) / (b - a))), d = Rnd(r - R, std::fabs(u) - .12f - .03f * ramp(R, r1 * .6f, r), .035f); d = Us(d, r - R * .62f, .10f); return max(d, In(p.x, a, b)); };
    f.add(body, "fins", V(a - .3f, -r0 - .4f, B - r0 - .4f), V(b + .3f, r0 + .4f, B + r0 + .4f), .03f, d_).tube({V(a - .5f, 0, B), V(b + .5f, 0, B)}).detail([=](V p) { return d_(p) + dings(p, .012f); }).paint([=](const Spot& s, Matter& m) { m = blued(s, .75f, Y); float h = hump(s.p.x + 1.6f * cloud(s.p * .6f, 3, 511), hot_at, width); heated(m, s, .18f + .60f * h, ramp(.05f, .7f, h) * .75f * ramp(r0 * .5f, r0 * .9f, ringed(s.p)), Y); m.heat = h * .7f; street(s, m); }).loose(.010f).dense(.8f);
}
// A sheet-metal jacket with rows of holes; wide open enough to see the barrel in it.
static void jacket(Forge& f, int body, float a, float b, float r, int rows, float pitch, float hole, Coat coat, float hot_at) {
    auto d_ = [=](V p) { float q = ringed(p), d = Bev(std::fabs(q - r) - .10f, In(p.x, a, b), .02f), t = std::atan2(p.z - B, p.y) / (2 * PI / rows), i = std::round((p.x - a - 1.6f) / pitch); i = clampf(i, 0, std::floor((b - a - 3.2f) / pitch)); float o = t - (int(i) & 1 ? .5f : 0.f), w = (o - std::round(o)) * 2 * PI / rows * r, u = p.x - a - 1.6f - i * pitch; float h = Rect(u, w, hole * .55f, .001f) - hole; return Cut(d, h, .03f); };
    f.add(body, "jacket", V(a - .3f, -r - .4f, B - r - .4f), V(b + .3f, r + .4f, B + r + .4f), .035f, d_).tube({V(a - .5f, 0, B), V(b + .5f, 0, B)}).detail([=](V p) { return d_(p) + dings(p, .02f, 1.6f); }).paint([=](const Spot& s, Matter& m) { coat(s, m); float h = hump(s.p.x + 1.4f * cloud(s.p * .5f, 3, 512), hot_at, 6); heated(m, s, .15f + .55f * h, ramp(.1f, .8f, h) * .6f * ramp(-.2f, .8f, s.g.z)); m.heat = h * .5f; }).loose(.007f).solid = false;
    auto ends = [=](V p) { float q = ringed(p); return min(Bev(max(q - r - .22f, r - .6f - q), In(p.x, a - .5f, a + .7f), .08f), Bev(max(q - r - .20f, r - .8f - q), In(p.x, b - .6f, b + .4f), .08f)); }; f.add(body, "jacket_ends", V(a - .9f, -r - .6f, B - r - .6f), V(b + .8f, r + .6f, B + r + .6f), .03f, ends).tube({V(a - 1, 0, B), V(b + 1, 0, B)}).paint(blue(.6f, Y)).dense(.8f).solid = false;
}

// ------------------------------------------------------------------------------------------------ stocks
// Carved from one board: outline seen from the side, thinner at the wrist, a steel plate over the end.
static Fn stock_form(std::shared_ptr<vector<V>> line, float wrist, float butt, float end) { return [=](V p) { float t = sat((-6 - p.x) / 20), w = mix(wrist, butt, t * t * (3 - 2 * t)); float d = Rnd(Poly2(p.x, p.z, *line), std::fabs(p.y) - w, min(w * .72f, 1.45f)); return max(d, end + .32f - p.x); }; }
static void wooden_stock(Forge& f, int body, std::shared_ptr<vector<V>> line, float wrist, float butt, float end, Coat plate_coat, std::function<void(const Spot&, Matter&)> extra = nullptr) {
    Fn wood = stock_form(line, wrist, butt, end); V lo(1e9f), hi(-1e9f); for (V v : *line) lo = mn(lo, V(v.x, 0, v.y)), hi = mx(hi, V(v.x, 0, v.y));
    f.add(body, "stock", V(lo.x - .4f, -butt - .5f, lo.z - .5f), V(hi.x + .4f, butt + .5f, hi.z + .5f), .05f, wood).detail([=](V p) { return wood(p) + dings(p, .020f, 1.5f); }).paint([=](const Spot& s, Matter& m) { m = walnut(s, unit(V(1, 0, .16f)), .55f); polish(m, s, V(-16, -1, 7.4f), 6, .6f); if (extra) extra(s, m); street(s, m, .8f); }).dense(.5f).loose(.008f);
    auto plate = [=](V p) { float d = Rnd(Poly2(p.x, p.z, *line) - .03f, std::fabs(p.y) - butt - .03f, 1.35f); return Bev(d, In(p.x, end - .05f, end + .34f), .06f); }; f.add(body, "butt_plate", V(end - .4f, -butt - .5f, lo.z - .5f), V(end + .8f, butt + .5f, hi.z + .5f), .04f, plate).detail([=](V p) { return plate(p) + .03f * sat((end + .02f - p.x) * 30) * knurl(p.z, p.y, .28f) + dings(p, .012f); }).paint(plate_coat).dense(.4f).loose(.007f);
}
// Two bent rods and a shoulder piece, folded out; the upper rod can be wrapped.
static void wire_stock(Forge& f, int body, float x0, Coat coat, Coat wrap_coat) {
    auto up = std::make_shared<vector<V>>(xz({{x0, 6.5f}, {-9, 6.9f}, {-16, 7.3f}, {-25.5f, 7.4f}, {-27.6f, 6.8f}, {-28.0f, 4.4f}, {-28.0f, .8f}, {-28.1f, -2.6f}, {-27.0f, -3.7f}, {-25.2f, -3.2f}}, 8)), low = std::make_shared<vector<V>>(xz({{x0, 3.0f}, {-8.5f, 2.2f}, {-14, .4f}, {-21, -2.0f}, {-25.2f, -3.2f}, {-27.0f, -3.7f}}, 8)); const float g = 1.35f;
    auto rods = [=](V p) { V q(p.x, std::fabs(p.y) - g, p.z); float d = min(Curve(q, *up, .36f), Curve(q, *low, .33f)); d = min(d, Rod(p, V(-28.1f, -g, .8f), V(-28.1f, g, .8f), .33f, .03f)); return min(d, Rod(p, V(-15.2f, -g, 7.27f), V(-15.2f, g, 7.27f), .30f, .03f)); };
    f.add(body, "stock_rods", V(-28.8f, -1.9f, -4.5f), V(x0 + .4f, 1.9f, 8.2f), .035f, rods).paint(coat).dense(.6f).loose(.006f).solid = false;
    auto pad = [](V p) { return Rnd(Rect(p.x + 28.55f, p.z - 1.6f, .55f, 5.4f) - .3f, std::fabs(p.y) - 1.85f, .4f); }; f.add(body, "stock_pad", V(-29.8f, -2.3f, -4.5f), V(-27.4f, 2.3f, 7.8f), .04f, pad).detail([=](V p) { return pad(p) + .07f * ramp(.3f, .8f, weave(p.z / .8f)) * sat((-28.6f - p.x) * 5); }).paint(with([](const Spot& s) { return rubber(s, V(.030f, .028f, .026f), .6f); })).dense(.45f).loose(.008f);
    auto wound = [=](V p, bool fine) { float a = (p.x + 20) / 1.05f + .12f * std::atan2(p.y, p.z - 7.35f), d = Box2(p.y, p.z - 7.33f, g + .52f, .56f, .5f); return Is(d - (fine ? .05f * (a - std::floor(a)) + .02f * cloud(p * 1.3f, 3, 281) : .02f), In(p.x, -24.2f, -10.6f), .06f); };
    f.add(body, "stock_wrap", V(-24.8f, -2.4f, 6.2f), V(-10, 2.4f, 8.6f), .04f, [=](V p) { return wound(p, false); }).detail([=](V p) { return wound(p, true); }).paint(wrap_coat).dense(.55f).loose(.008f);
    auto hinge = [=](V p) { return Bev(Rect(p.x - x0 - .1f, p.z - 4.8f, .75f, 2.6f) - .15f, std::fabs(p.y) - 1.9f, .1f); }; f.add(body, "stock_hinge", V(x0 - 1.4f, -2.2f, 1.6f), V(x0 + 1.4f, 2.2f, 8), .035f, hinge).paint(steel(.6f)).dense(.8f); screws(f, body, "hinge_pins", {on(V(x0 + .1f, -1.9f, 6.5f), -Y), on(V(x0 + .1f, -1.9f, 3.0f), -Y), on(V(x0 + .1f, 1.9f, 6.5f), Y), on(V(x0 + .1f, 1.9f, 3.0f), Y)}, .36f, RIVET, bare(.4f), 63, false);
}

// Strips of cloth wound round something that lies along x: every turn covers the edge of the last. Cord ties down both ends.
static void wrap(Forge& f, int part, const string& name, Fn under, V lo, V hi, float cz, float a, float b, float wide, float thick, Coat coat, Coat cord, int seed) {
    auto turns = [=](V p, bool fine) { float t = std::atan2(p.y, p.z - cz) / (2 * PI), n = cloud(V(p.x * 1.2f, p.y * .9f, p.z * .9f), 3, 700 + seed), s = (p.x + .22f * std::sin(t * 4 * PI + seed) + .15f * n) / wide + t, u = s - std::floor(s), e = ramp(1.f, .93f, u), h = thick * (.50f + .95f * u * e + .40f * n);
        if (fine) h += (.016f * std::sin((u * 5.5f + n * 3) * 2 * PI) + .010f * grit(p * 6, 705 + seed)) * e; return Is(under(p) - h, In(p.x + .16f * n, a, b), .12f); };
    f.add(part, name, lo, hi, .04f, [=](V p) { return turns(p, false); }).detail([=](V p) { return turns(p, true); }).paint(coat).loose(.008f).dense(.9f).solid = false;
    auto ties = [=](V p, bool fine) { float t = std::atan2(p.y, p.z - cz), u = under(p) - thick * 1.40f, d = 9, r = .100f + (fine ? .018f * (1 - weave((t * 3 + p.x * 9) / 1.05f)) : 0.f); for (float e : {a + .65f, b - .65f}) for (int k = -1; k < 2; k++) d = min(d, len(u, p.x - e - k * .20f - .06f * std::sin(t + k * 2 + seed)) - r); return d; };
    f.add(part, name + "_cord", lo, hi, .025f, [=](V p) { return ties(p, false); }).detail([=](V p) { return ties(p, true); }).paint(cord).loose(.007f).dense(.8f).solid = false;
}
static Coat linen(V col, float worn = .5f) { return [=](const Spot& s, Matter& m) { static const Photo P("linen"); m = cloth(s, P, 5, col, X, worn); street(s, m, .9f); }; }
static Coat duck(V col, float worn = .5f) { return [=](const Spot& s, Matter& m) { static const Photo P("canvas"); m = cloth(s, P, 7, col, X, worn); street(s, m, .9f); }; }
static Coat hide(V col, float worn = .5f) { return with([=](const Spot& s) { return leather(s, col, worn); }, .8f); }
static Coat twine() { return [](const Spot& s, Matter& m) { m = matter(V(.215f, .165f, .095f) * (1 + .25f * grit(s.p * 7, 711)), .88f); street(s, m, .8f); }; }
// The tray under every receiver: trigger and lever sit in it, the guard hangs from it.
static float tray(V p) {
    static const vector<V> c = {V(-5.7f, 4.6f, 0), V(-5.7f, 3.0f, 0), V(-4.5f, 1.85f, 0), V(10.4f, 1.85f, 0), V(11.6f, 2.5f, 0), V(12.7f, 2.5f, 0), V(12.7f, 4.6f, 0)};
    float d = Slab(p, c, 1.74f, .05f); d = max(d, (std::fabs(p.y) - 1.74f - p.z + 1.85f + .45f) * .70711f); return Cut(d, max(Rect(p.x - 5.9f, p.y, 1.9f, .42f), p.z - 3.6f), .05f);
}
static void housing_(Forge& f, int body, Coat coat, uint32_t seed) {
    f.add(body, "housing", V(-6, -2.1f, 1.5f), V(13.1f, 2.1f, 4.9f), .03f, tray).detail([](V p) { return tray(p) + dings(p, .010f); }).paint(coat);
    screws(f, body, "housing_pins", {on(V(-2.6f, -1.74f, 3.0f), -Y), on(V(9.6f, -1.74f, 3.3f), -Y), on(V(4.2f, -1.74f, 3.1f), -Y), on(V(-2.6f, 1.74f, 3.0f), Y), on(V(9.6f, 1.74f, 3.3f), Y)}, .24f, RIVET, bare(.35f), seed, false);
}
// Port, slot of the handle and bolt way: the same hole for every gun that is loaded from the right.
static float ports(float d, V p) {
    d = Cut(d, max(Rect(p.x - 13.4f, p.z - 6.7f, 2.9f, 1.15f) - .28f, .8f - p.y), .06f); d = Cut(d, max(Rect(p.x - 11.4f, p.z - 7.3f, 3.6f, .06f) - .3f, 1.f - p.y), .04f);
    d = Cut(d, max(ringed(p) - 1.28f, In(p.x, 5.8f, 23)), .03f); return Cut(d, max(Rect(p.x - 16.6f, p.y, 3.05f, 1.35f), p.z - 6), .03f);
}
// The post that stands in the ring: a frame on a collar round the barrel, ears beside the blade.
static void post(Forge& f, int body, float x, float z, float r, Coat coat) {
    float foot = B + r * .6f; auto o = shape({{x - 2.5f, foot}, {x - .85f, z - 1.7f}, {x - .85f, z - .85f}, {x + .85f, z - .85f}, {x + .85f, z - 1.7f}, {x + 1.9f, foot}}), i = shape({{x - 1.35f, foot + 1.4f}, {x - .35f, z - 2.3f}, {x + .35f, z - 2.3f}, {x + .95f, foot + 1.4f}});
    auto d_ = [=](V p) { float d = Bev(Poly2(p.x, p.z, *o), std::fabs(p.y) - mix(.62f, .40f, ramp(foot + .6f, z - 2, p.z)), .06f); d = Cut(d, Poly2(p.x, p.z, *i) - .12f, .06f); d = Us(d, Bev(ringed(p) - r - .42f, In(p.x, x - 2.7f, x + 2.1f), .10f), .22f); d = max(d, r - .06f - ringed(p)); V q = p - V(x, 0, z); float e = len(q.y, q.z), ear = Bev(max(e - 1.10f, .86f - e), max(std::fabs(q.x) - .72f + .25f * sat(q.z), q.z - .62f), .04f); d = Us(d, ear, .10f); return min(d, Bev(len(q.x, q.y) - .105f, In(q.z, -1.1f, 0), .015f)); };
    f.add(body, "post", V(x - 3, -r - .8f, B - r - .8f), V(x + 2.5f, r + .8f, z + 1.0f), .025f, d_).detail([=](V p) { return d_(p) + dings(p, .010f); }).paint(coat).loose(.005f);
    screws(f, body, "post_pins", {on(V(x - 1.7f, -.62f, B + r + .75f), -Y), on(V(x + 1.2f, -.62f, B + r + .75f), -Y), on(V(x - 1.7f, .62f, B + r + .75f), Y), on(V(x + 1.2f, .62f, B + r + .75f), Y)}, .17f, RIVET, bare(.4f), 151, false);
}
// A loop of wire for the sling.
static void loop(Forge& f, int body, const string& name, V at, Coat coat) { auto d = [=](V p) { V q = p - at; return min(max(std::fabs(len(q.x, q.z + .35f) - .82f), std::fabs(q.y)) - .15f, Bev(len(q.x, q.z - .55f) - .30f, In(q.y, -.25f, .55f), .04f)); }; f.add(body, name, at - V(1.2f, .6f, 1.6f), at + V(1.2f, .8f, 1.2f), .025f, d).paint(coat).loose(.005f).solid = false; }

// ------------------------------------------------------------------------------------------------ magazines
// A box of pressed steel on an arc: bend is how far its foot swings forward. Ribs, floor plate, witness holes with rounds behind them, lips.
static void stick(Forge& f, int mag, float w, float t, float foot, float bend, Coat coat, Coat brass_, const char* word, int holes) {
    auto to = [=](V p) { float h = sat((2 - p.z) / (2 - foot)); return V(p.x - 16.6f - bend * h * h, p.y, p.z); };
    auto box = [=](V p) { V q = to(p); float y = std::fabs(q.y), d = Rnd(Rect(q.x, q.y, w - .32f, t - .32f) - .3f, In(q.z, foot, 3.1f), .04f); for (float x : {-w * .42f, w * .42f}) d = Us(d, Rnd(std::fabs(q.x - x) - .34f, max(y - t - .10f, In(q.z, foot + .8f, -1.4f)), .10f), .10f); for (int i = 0; i < 5; i++) d = Cut(d, max(Rect(q.x, q.z - foot - 2.2f - i * 1.7f, w * .17f, .10f) - .05f, t - .05f - y), .03f); for (int i = 0; i < holes; i++) d = Cut(d, max(len(q.x - w * .74f, q.z + 2.4f + i * 2.1f) - .22f, t - .3f - y), .03f); return max(d * .94f, -max(Rect(q.x, q.y, w - .14f, t - .14f), foot + .3f - q.z)); };
    Ink n = mark(V(16.6f + bend * .1f, -t - .04f, -1.55f), -X, Z, .05f); n->text(word, 0, 0, .46f, 1).press();
    f.add(mag, "box", V(16.6f - w - .5f, -t - .4f, foot - .4f), V(16.6f + w + bend + .5f, t + .4f, 3.5f), .03f, box).detail([=](V p) { return cut_in(box(p), (*n)(p), .012f) + dings(p, .014f, 1.3f); }).paint([=](const Spot& s, Matter& m) { coat(s, m); ink(m, s, (*n)(s.p), V(.50f, .46f, .36f), .55f); }).dense(.8f).solid = false;
    auto floor_ = [=](V p) { V q = to(p); return Rnd(Rect(q.x, q.y, w + .02f, t + .02f) - .20f, In(q.z, foot - .35f, foot + .18f), .10f); }; f.add(mag, "floor", V(16.6f + bend - w - .8f, -t - .6f, foot - .7f), V(16.6f + bend + w + .8f, t + .6f, foot + .5f), .03f, floor_).paint(coat).dense(.7f);
    auto rounds = [=](V p) { V q = to(p); float d = 9; for (int i = 0; i < 14; i++) { float z = 2.95f - i * 1.02f; if (z < foot + .8f) break; float r = len(q.y - (i & 1 ? .22f : -.22f), q.z - z) - .50f; d = min(d, Bev(r, In(q.x, -w + .3f, w * .50f), .04f)); float c = sat((q.x - w * .50f) / (w * .42f)); d = min(d, max(r + .08f + .34f * c * c, In(q.x, w * .45f, w * .93f)) * .85f); } return d; };
    f.add(mag, "rounds", V(16.6f - w, -1.1f, foot), V(16.6f + w + bend, 1.1f, 3.8f), .03f, rounds).paint([=](const Spot& s, Matter& m) { V q = to(s.p); if (q.x < w * .48f) { brass_(s, m); } else { m = copper(s, .28f); street(s, m, .4f); } }).dense(.7f).solid = false;
}
// The drum: a flat tin with its axis along the barrel. Pressed rays on both lids, a rolled rim, the key that winds the spring, a neck.
static void drum_mag(Forge& f, int mag, float r0, float half, Coat coat, Coat key_coat, const char* word) {
    const V C(16.6f, 0, 1.35f - r0); auto ax = [=](V p) { return V(p.x - C.x, p.y, p.z - C.z); };
    auto tin = [=](V p) { V q = ax(p); float r = len(q.y, q.z), u = std::fabs(q.x), t = std::atan2(q.z, q.y), k = 14, a = t * k / (2 * PI), w = (a - std::round(a)) * 2 * PI / k * r; float d = Rnd(r - r0, u - half, .28f); float ray = max(std::fabs(w) - .22f, In(r, r0 * .42f, r0 * .84f)); d = Us(d, max(ray, u - half - .12f), .16f); d = Us(d, max(len(r - r0 * .93f, u - half + .02f) - .20f, -9.f), .12f); d = Us(d, max(r - r0 * .32f, u - half - .16f), .14f); return Groove(d, q.x, .05f, .06f); };
    Ink w1 = mark(V(C.x - half - .02f, 0, C.z), -Y, Z, .055f); w1->text(word, 0, -r0 * .70f, .52f, 1).press();
    f.add(mag, "tin", C - V(half + .5f, r0 + .4f, r0 + .4f), C + V(half + .5f, r0 + .4f, r0 + .4f), .035f, tin).detail([=](V p) { return tin(p) + dings(p, .022f, 1.5f); }).paint([=](const Spot& s, Matter& m) { coat(s, m); if (s.p.x < C.x) ink(m, s, (*w1)(s.p), V(.50f, .46f, .36f), .6f); }).dense(.7f).loose(.007f);
    auto neck = [=](V p) { V q(p.x - 16.6f, p.y, p.z); float d = Rnd(Rect(q.x, q.y, 2.55f, .95f) - .3f, In(q.z, -.6f, 3.0f), .05f); return max(d, -max(Rect(q.x, q.y, 2.7f, 1.06f), 1.6f - q.z)); }; f.add(mag, "neck", V(13.2f, -1.6f, -1), V(20, 1.6f, 3.4f), .03f, neck).paint(coat).dense(.8f).solid = false;
    auto top = [](V p) { float d = 9; for (int i = 0; i < 2; i++) { float r = len(p.y - (i ? .30f : -.30f), p.z - 2.75f + i * .5f) - .52f; d = min(d, Bev(r, In(p.x, 14.5f, 17.4f), .04f)); d = min(d, max(r + .08f + .3f * sq_(sat((p.x - 17.4f) / 1.5f)), In(p.x, 17.2f, 18.8f)) * .85f); } return d; }; f.add(mag, "top_rounds", V(14, -1.2f, 1.4f), V(19.4f, 1.2f, 3.6f), .03f, top).paint([](const Spot& s, Matter& m) { m = s.p.x < 17.3f ? bronze(s, .7f, .05f) : copper(s, .25f); grime(m, s, .4f); }).solid = false;
    auto key = [=](V p, bool fine) { V q = ax(p) - V(half, 0, 0); float r = len(q.y, q.z), d = Bev(r - .95f, In(q.x, -.1f, .55f), .08f); d = Us(d, Bev(Rect(q.y, q.z, 1.75f, .16f) - .10f, In(q.x, .35f, 1.35f), .08f), .15f); return d - (fine ? 0 : 0.f); }; f.add(mag, "key", V(C.x + half - .3f, -2.2f, C.z - 1.3f), V(C.x + half + 1.7f, 2.2f, C.z + 1.3f), .03f, [=](V p) { return key(p, false); }).paint(key_coat);
    auto clips = [=](V p) { V q = ax(p); float r = len(q.y, q.z), t = std::atan2(q.z, q.y), a = t * 3 / (2 * PI) + .25f, w = (a - std::round(a)) * 2 * PI / 3 * r0; return Bev(max(max(r - r0 - .20f, r0 - .05f - r), std::fabs(w) - .55f), std::fabs(q.x) - half * .62f, .05f); }; f.add(mag, "clips", C - V(half, r0 + .5f, r0 + .5f), C + V(half, r0 + .5f, r0 + .5f), .03f, clips).paint(steel(.7f)).solid = false;
}
// Bolt and its handle on the right side, where the left hand reaches for it.
static void side_bolt(Forge& f, int bolt, float r, Coat knob_coat) {
    auto b = [=](V p) { float q = ringed(p), d = Bev(q - r, In(p.x, 9.0f, 17.6f), .06f); for (float x : {10.4f, 11.0f, 11.6f}) d = max(d, .06f - len(q - r - .02f, p.x - x)); return Cut(d, max(Rect(p.x - 16.7f, p.z - B - .1f, 1.0f, .28f), r - .27f - p.y), .03f); };
    f.add(bolt, "bolt", V(8.6f, -r - .4f, B - r - .4f), V(18, r + .4f, B + r + .4f), .025f, b).tube({V(8.6f, 0, B), V(18, 0, B)}, -Y).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Y, .16f); smear(m, s, .7f); grime(m, s, .7f, .9f); }).dense(1.1f);
    f.add(bolt, "handle", V(13.2f, .3f, 6.6f), V(15.4f, 3.8f, 8.1f), .025f, [](V p) { return Us(Bev(max(In(p.x, 13.6f, 15.0f), std::fabs(p.z - 7.3f) - .33f), In(p.y, .6f, 2.15f), .06f), Taper(p, V(14.3f, 1.9f, 7.3f), V(14.1f, 3.35f, 7.55f), .30f, .22f), .18f); }).paint(blue(.75f, Y));
    f.add(bolt, "ball", V(13, 2.6f, 6.5f), V(15.2f, 5.1f, 8.8f), .03f, [](V p) { V q = p - V(14.05f, 3.85f, 7.63f); return Us(len(q * V(1, .92f, 1)) - .80f, Rod(p, V(14.1f, 3.0f, 7.5f), V(14.05f, 3.5f, 7.6f), .42f, .05f), .1f); }).paint(knob_coat).loose(.005f);
}
// ------------------------------------------------------------------------------------------------ ornament: a curl ends in an eye. Engraved, or in gold leaf that has mostly gone
typedef vector<array<float, 2>> Pen_;
static Pen_ curl(float x, float y, float a0, float r0, float r1, float turns, float hand) { Pen_ o; int n = int(14 + 26 * turns); for (int i = 0; i <= n; i++) { float t = float(i) / n, a = (a0 + hand * turns * 360 * t) * PI / 180, r = mix(r0, r1, t * (2 - t)); o.push_back({x + r * std::cos(a), y + r * std::sin(a)}); } return o; }
static void scrolls(Mark& k, float x, float y, float s, float dir) {  // one branch: a stem and four curls, leaves between them
    auto at = [&](Pen_ q) { for (auto& a : q) a = {x + a[0] * s * dir, y + a[1] * s}; return q; };
    k.line(at({{-2.6f, -.10f}, {-1.8f, .12f}, {-.9f, .16f}, {0, -.02f}, {.9f, -.20f}, {1.8f, -.14f}, {2.7f, .14f}}));
    k.line(at(curl(-1.55f, .52f, -95, .46f, .08f, 1.05f, 1))).line(at(curl(-.25f, -.44f, 80, .44f, .08f, 1.05f, -1))).line(at(curl(1.05f, .34f, -100, .50f, .08f, 1.10f, 1))).line(at(curl(2.35f, -.34f, 95, .42f, .08f, 1.0f, -1)));
    for (auto q : {array<float, 3>{-2.15f, -.36f, 40}, {-.85f, .60f, 120}, {.45f, .30f, 60}, {.55f, -.62f, -70}, {1.75f, .42f, 50}, {-1.1f, -.32f, -120}}) { float a = q[2] * PI / 180, c = std::cos(a) * .26f, e = std::sin(a) * .26f; k.line(at({{q[0] - c, q[1] - e}, {q[0], q[1]}, {q[0] + c, q[1] + e}})); k.line(at({{q[0] - c * .5f + e * .22f, q[1] - e * .5f - c * .22f}, {q[0] + c * .5f + e * .22f, q[1] + e * .5f - c * .22f}})); }
}
static void leaf(Matter& m, const Spot& s, float d, float keep) {
    float a = ramp(s.px * .6f, -s.px * .6f, d); if (a <= 0) return; float n = .62f * cloud(s.p * 1.7f, 4, 901) + .40f * grit(s.p * 19, 902); a *= ramp(-.16f, .20f, keep - .5f - n) * (1 - .85f * rubbed(s, .9f));
    lay(m, matter(V(.68f, .46f, .165f) * (1 + .18f * grit(s.p * 9, 903)), .33f + .10f * n, 1), a * .94f);
}
// The parts every gun has, in the order the game knows them.
struct Parts { int body, mag, bolt, trigger, selector, witness, glass; };
static Parts parts(Forge& f, const Slope& w) {
    Parts p; p.body = f.part("body"); p.mag = f.part("mag", turn(V(16.6f, 0, 1.6f), 0), V(0, 0, -1), 14); p.bolt = f.part("bolt", turn(V(14.3f, 0, B), 0), V(-1, 0, 0), 5.8f); p.trigger = f.part("trigger", turn(V(5.0f, 0, 3.4f), 0), V(0, 1, 0), 0, 11); p.selector = f.part("selector", turn(V(-1.6f, -2.2f, 5.55f), 0), V(0, 1, 0), 0, 70);
    p.witness = f.part("witness", aim(w.at(1.15f), w.N, w.D), X, w.l - 2.25f); p.glass = f.part("glass"); return p;
}
static void notes(Forge& f, float muzzle, float sx, float sz) {
    f.note("muzzle", V(muzzle, 0, B)); f.note("bore", X); f.note("sight_eye", V(sx - 26, 0, sz)); f.note("sight_rear", V(sx, 0, sz)); f.note("eject_at", V(13.8f, 2.3f, 6.7f)); f.note("eject_toward", unit(V(-.25f, 1, .45f))); f.note("mag_seat", V(16.6f, 0, 1.6f)); f.note("mag_path", V(0, 0, -1)); f.note("bolt_knob", V(14.05f, 3.85f, 7.63f)); f.note("wrist_right", WRIST_R); f.note("wrist_left", WRIST_L);
    float m = (muzzle - 30) * .5f, w = muzzle * .42f; f.eyes = {V(-33, -12.4f, 16.8f), V(sx - 26, 0, sz)};
    f.shots = {{"beauty", V(m - 16, -78, 32), V(m, 0, 3.6f), 46}, {"left", V(m, -210, 4), V(m, 0, 2.6f), w}, {"right", V(m, 210, 4), V(m, 0, 2.6f), w}, {"hip", V(-33, -12.4f, 16.8f), V(67, -12.4f, 16.8f), 66, true}, {"aim", V(sx - 26, 0, sz), V(83, 0, sz), 52, true}, {"close_rear", V(-20, -17, 21), V(4, 0, 7.4f), 38}, {"close_mid", V(14, -30, 17), V(25, 0, 5), 40}, {"close_front", V(muzzle + 16, -21, 13), V(muzzle - 5, 0, 6.6f), 38}, {"top", V(m, -1, 150), V(m, 0, 0), 40}};
}
