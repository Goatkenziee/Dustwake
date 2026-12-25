// THE DIAPASON. The longest pipe of the chapel organ, taken off its chest and put on a surveyor's legs. It looks down the long halls through a theatre lamp.
// Where its light rests it draws breath, and when the bellows are full it says one note.
//   forge.sh diapason [mesh bake paint look size=4096 shot=side,front,mouth,lens,legs,far small]
// Origin where the pipe turns in its fork, x along the pipe, y right, z up.
#include "forge.inl"
#include "grip.inl"
#include "../../host.h"
using namespace forge;
using Ink = std::shared_ptr<Mark>;
static const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
static const float R = 8.2f, FOOT = -78, LIP = -42, END = 90, EYE = 107;                          // the pipe, the tip of its foot, the mouth, where the lamp begins, the glass
static const V HIP(0, 0, -36), FIRE(0, 0, 0); static const float HIPS = 13.5f, THIGH = 62, SHIN = 66, HINGE = -30, DROP = 24;        // the legs, and the bellows: hinged at x = HINGE, opening to the rear by so many degrees
static float ring(V p) { return len(p.y, p.z); }
static float wrapA(float a, float step) { return a - step * std::round(a / step); }
static void street(const Spot& s, Matter& m, float much = 1) { grime(m, s, .5f * much, .4f); rain(m, s, .45f * much); dusting(m, s, .5f * much); }
static Coat with(function<Matter(const Spot&)> base, float dirt = 1) { return [=](const Spot& s, Matter& m) { m = base(s); street(s, m, dirt); }; }
static Coat iron(float worn = .5f, V dir = X) { return with([=](const Spot& s) { return blued(s, worn, dir); }); }
static Coat brass(float worn = .55f, float gr = .28f) { return with([=](const Spot& s) { return bronze(s, worn, gr); }, .9f); }
static Matter tin(const Spot& s) {      // spotted metal: tin and lead that part while they cool, scraped and never polished
    Pebble a = pebbles(s.p * V(.62f, .85f, .85f), 951), b = pebbles(s.p * 1.45f, 952); float spot_ = ramp(.52f, .30f, a.a) * .8f + ramp(.45f, .25f, b.a) * .35f; Matter m = matter(mix(V(.235f, .238f, .240f), V(.46f, .465f, .46f), sat(spot_)), mix(.52f, .34f, sat(spot_)), 1);
    float age = cloud(V(s.p.x * .06f, s.p.y * .2f, s.p.z * .2f), 5, 953); lay(m, matter(V(.150f, .145f, .135f), .70f, .55f), ramp(.02f, .5f, age) * .6f); m.high += .010f * spot_; float l = scratch(s, .5f, .006f, .35f, 954); m.rough = clampf(m.rough + .15f * l, .1f, 1); return m;
}
static Coat ash(float worn = .55f) { return [=](const Spot& s, Matter& m) { m = walnut(s, X, worn); m.col = m.col * V(1.75f, 1.45f, 1.10f); street(s, m, 1); }; }

// ---- the pipe
static float body_(V p) {
    float r = ring(p), t = sat((p.x - FOOT) / (LIP - FOOT)), out = mix(2.3f, R, t); float d = Bev(r - out, In(p.x, FOOT, END + 3), .2f); d = max(d * mix(.985f, 1.f, t), -Bev(r - (R - .75f), In(p.x, LIP + 1.2f, END + 9), .1f));
    float flat = p.z - 6.7f, lips = std::exp(-sq_(max(0.f, std::fabs(p.x - LIP) - 5) / 6)); d = Is(d, flat - (1 - lips) * 6, 1.2f);                 // pressed flat above and below the mouth
    return Cut(d, max(max(std::fabs(p.y) - 5.6f, std::fabs(p.x - LIP - 2.1f) - 2.1f), 2 - p.z), .08f);                                                // the mouth
}
static float leafOf(V p) { float u = (p.x - LIP - 4.6f) / 21; if (u < 0 || u > 1) return 5; float w = 5.4f * std::pow(1 - u, .62f) * (1 + .12f * std::sin(u * 9)); return std::fabs(p.y) - w; }   // the gilded lip
static void pipe_(Forge& f, int pipe) {
    Ink name = std::make_shared<Mark>(V(38, -R, -.4f), -X, Z, .16f), note = std::make_shared<Mark>(V(-60, -6, .4f), -X, Z, .13f); name->text("OPEN DIAPASON", 0, .25f, 2.6f, 1).text("GREAT ORGAN   8 FT   C", 0, -2.5f, 1.25f, 1).press(); note->text("C", 0, 0, 2.4f, 1).press();
    auto near_ = [=](V p) { float a = std::atan2(p.z, -p.y) * R; return p.y < 0 ? (*name)(V(p.x, -R, a)) : 9.f; };
    f.add(pipe, "body", V(FOOT - 1, -9.4f, -9.4f), V(END + 4.2f, 9.4f, 9.4f), .15f, body_).detail([=](V p) { float d = body_(p); d = cut_in(d, near_(p), .05f); d = min(d, max(d - .16f, len(p.y, p.z + R) - .7f)); if (leafOf(p) < 3 && p.z > 3) d = raise(d, leafOf(p), .14f); return d + dings(p, .10f, 4) + .012f * grit(p * V(.4f, 5, 5), 955); }).paint([=](const Spot& s, Matter& m) {
        m = tin(s); street(s, m, .85f); ink(m, s, near_(s.p) + .02f, V(.055f, .050f, .045f), .85f); float g = leafOf(s.p); if (s.p.z > 3 && g < .1f) lay(m, matter(V(.62f, .40f, .13f), .30f, 1), ramp(.06f, -.12f, g) * (.80f - .55f * rubbed(s, .6f)));
        if (s.p.z > 1) soot(m, s, .75f * ramp(9, 1, len(s.p.x - LIP - 6, s.p.y * .6f))); }).tube({V(FOOT, 0, 0), V(-60, 0, 0), V(LIP, 0, 0), V(0, 0, 0), V(50, 0, 0), V(END + 3, 0, 0)}, V(0, 0, -1)).solid = false;
    auto languid = [](V p) { return max(max(ring(p) - R + .5f, std::fabs(p.x - LIP + .1f) - .5f), p.z - 5.5f); }; f.add(pipe, "languid", V(LIP - 1.4f, -8.4f, -8.4f), V(LIP + 1.2f, 8.4f, 6), .12f, languid).paint([](const Spot& s, Matter& m) { m = tin(s); soot(m, s, .8f); }).solid = false;
    auto ears = [](V p) { return Rnd(Rect(p.x - LIP - 2.5f, p.z - 6.3f, 7.2f, 3.3f) - .3f, std::fabs(std::fabs(p.y) - 7.1f) - .22f, .12f); }; f.add(pipe, "ears", V(LIP - 6, -7.8f, 2), V(LIP + 11, 7.8f, 10.4f), .10f, ears).detail([=](V p) { return ears(p) + dings(p, .06f, 2.4f); }).paint([](const Spot& s, Matter& m) { m = tin(s); street(s, m, .9f); }).solid = false;
    // the slot it was tuned with, its strip rolled up like the lid of a tin of fish
    auto roll = [](V p) { V q = p - V(80, 0, R + 1.35f); float a = std::atan2(q.z, q.x), r = len(q.x, q.z), k = 1.75f - .19f * (a + PI) / (2 * PI), d = 9; for (int i = 0; i < 4; i++) d = min(d, std::fabs(r - k + i * .42f) - .10f); return Rnd(max(d, .35f - r), std::fabs(q.y) - 1.7f, .08f); };
    f.add(pipe, "roll", V(77.6f, -2.2f, R - .9f), V(82.4f, 2.2f, R + 3.8f), .055f, roll).paint([](const Spot& s, Matter& m) { m = tin(s); street(s, m, .9f); }).solid = false;
    auto slot = [](V p) { return Rnd(Rect(p.x - 70.5f, p.y, 7.8f, 1.5f), std::fabs(ring(p) - R - .02f) - .06f, .02f); }; f.add(pipe, "slot", V(62, -2, R - 1), V(79, 2, R + .5f), .06f, [=](V p) { return p.z < 0 ? 5.f : slot(p); }).paint([](const Spot&, Matter& m) { m = matter(V(.012f), .9f); }).solid = false;
    for (int i = 0; i < 2; i++) { float x = i ? 56.f : -20.f; auto band = [=](V p) { float d = Rnd(std::fabs(ring(p) - R - .28f) - .32f, std::fabs(p.x - x) - 1.3f, .1f); return Us(d, Rnd(Rect(p.y, p.z + R + 1.5f, .75f, 1.6f), std::fabs(p.x - x) - 1.1f, .12f), .25f); };
        f.add(pipe, i ? "band_front" : "band_rear", V(x - 1.8f, -9.4f, -R - 3.8f), V(x + 1.8f, 9.4f, 9.4f), .08f, band).detail([=](V p) { return band(p) + dings(p, .03f, 2); }).paint(iron(.55f)).solid = false;
        auto k = std::make_shared<Screws>(vector<Pose>{on(V(x, .8f, -R - 2.1f), Y), on(V(x, -.8f, -R - 2.1f), -Y)}, .62f, HEX, 956 + i); f.add(pipe, i ? "clip_front" : "clip_rear", k->lo, k->hi, .06f, [=](V p) { return (*k)(p); }).paint(iron(.8f)).solid = false; }
    // the band it turns in, and the arc that says how steeply it looks
    auto collar = [](V p) { float d = Rnd(std::fabs(ring(p) - R - .75f) - .8f, std::fabs(p.x) - 4.2f, .25f); d = Us(d, RodY(p, 0, 0, 2.0f, -15.2f, 15.2f, .2f), .8f); return max(d, R - .1f - ring(p)); };
    f.add(pipe, "collar", V(-5, -16, -10.6f), V(5, 16, 10.6f), .10f, collar).detail([=](V p) { return collar(p) + 2 * cast_skin(p * .5f) + dings(p, .03f, 2); }).paint(brass(.6f, .25f)).solid = false;
    Ink deg = std::make_shared<Mark>(V(0, 10.1f, 0), X, Z, .07f); for (int i = -6; i <= 6; i++) { float a = -PI / 2 + i * 5 * PI / 180, l = i % 2 ? .8f : 1.4f; deg->line({{19.2f * std::cos(a), 19.2f * std::sin(a)}, {(19.2f - l) * std::cos(a), (19.2f - l) * std::sin(a)}}); } deg->press();
    auto arc = [](V p) { float r = len(p.x, p.z), a = std::atan2(p.x, -p.z); float d = Rnd(max(std::fabs(r - 18.2f) - 1.5f, (std::fabs(a) - .66f) * r), std::fabs(p.y - 10.6f) - .42f, .1f); d = max(d, -(max(std::fabs(weave(a * 19.7f / .95f) - .5f) * -1 + .28f, 19.1f - r))); for (float s : {-1.f, 1.f}) d = Us(d, Rnd(Rod(p, V(s * 2.8f, 10.6f, -7), V(s * 9.8f, 10.6f, -15.3f), .62f, .1f), std::fabs(p.y - 10.6f) - .4f, .05f), .3f); return d; };
    f.add(pipe, "arc", V(-13.4f, 9.6f, -20.6f), V(13.4f, 11.8f, -5.6f), .075f, arc).detail([=](V p) { return cut_in(arc(p), (*deg)(p), .03f); }).paint([=](const Spot& s, Matter& m) { brass(.7f, .16f)(s, m); if (std::fabs(s.g.y) > .6f) ink(m, s, (*deg)(s.p) + .01f, V(.02f, .018f, .015f), .9f); }).solid = false;
    // a small telescope to find things with
    auto finder = [](V p) { V q = p - V(0, -6.4f, 11.6f); float r = len(q.y, q.z), d = Bev(r - 1.45f, In(q.x, 18, 50), .15f); d = Us(d, Bev(r - 1.95f, In(q.x, 46, 53), .2f), .2f); d = Us(d, Bev(r - 1.8f, In(q.x, 14.6f, 19.5f), .2f), .2f); d = max(d, -(max(r - 1.5f, 51.5f - q.x))); for (float x : {25.f, 42.f}) d = Us(d, Rnd(Rect(q.x - x, q.y - q.z * -.55f + .0f, .8f, .55f), In(q.z, -4.6f, 0), .15f), .3f); return d; };
    f.add(pipe, "finder", V(13.4f, -9.4f, 3.6f), V(54.2f, -3.2f, 14.4f), .08f, finder).paint(brass(.74f, .12f)).solid = false;
}
// ---- the theatre lamp at its end
static void lamp_(Forge& f, int pipe, int lens, int shards) {
    auto can = [](V p) { float r = ring(p), d = Bev(r - 9.7f, In(p.x, END - 2, 98), .4f); d = Us(d, Bev(r - 11.6f, In(p.x, 95, 110), .5f), 1.2f); d = max(d, -Bev(r - 9.6f, In(p.x, 100, 130), .2f)); d = Us(d, Rnd(std::fabs(r - 11.7f) - .75f, std::fabs(p.x - 109.2f) - 1.1f, .3f), .25f);
        float a = std::atan2(p.y, p.z), hood = Rnd(max(std::fabs(r - 11.9f - (p.x - 110) * .06f) - .28f, (std::fabs(a) - 1.25f) * r), In(p.x, 108, 121 - 5 * sq_(a)), .1f); d = min(d, hood); for (int i = 0; i < 4; i++) d = max(d, -Rnd(std::fabs(p.x - 98.6f) * 0 + max(std::fabs(p.x - 97.6f - i * 1.7f) - .42f, r - 20), 10.7f - r, .05f)); return d; };
    f.add(pipe, "lamp", V(END - 3, -13.4f, -13.4f), V(122.4f, 13.4f, 13.4f), .12f, can).detail([=](V p) { return can(p) + dings(p, .05f, 2.6f); }).paint([](const Spot& s, Matter& m) { float r = ring(s.p); if (r < 9.8f && s.p.x > 99.8f) { m = raw_steel(s, X, .06f); m.col = V(.70f, .71f, .72f); } else { m = enamel(s, V(.040f, .048f, .046f), .62f, V(.13f, .055f, .03f), .42f); street(s, m, 1); soot(m, s, .5f * ramp(104, 98, s.p.x) * ramp(-2, 8, s.p.z)); } }).solid = false;
    auto iris = [](V p) { float r = ring(p), a = std::atan2(p.z, p.y), k = wrapA(a + .55f * (r - 3) / 6, PI / 4); float d = std::fabs(p.x - 102.6f - .22f * k * r * .25f) - .13f; return max(max(d, r - 9.5f), 2.7f - r * std::cos(wrapA(a, PI / 4))); };
    f.add(pipe, "iris", V(101.6f, -9.9f, -9.9f), V(103.8f, 9.9f, 9.9f), .10f, iris).detail([=](V p) { float r = ring(p), a = std::atan2(p.z, p.y), k = std::fabs(wrapA(a + .55f * (r - 3) / 6, PI / 4)) * r; return iris(p) + .06f * ramp(.35f, 0, std::fabs(k - PI / 8 * r)); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Y, .42f); m.col = m.col * .55f; m.glow = .10f * ramp(6, 2.6f, ring(s.p)); }).solid = false;
    f.add(pipe, "arc_light", V(99.6f, -3.4f, -3.4f), V(103.2f, 3.4f, 3.4f), .07f, [](V p) { return Ell(p - V(101.3f, 0, 0), V(1.3f, 2.5f, 2.5f)); }).paint([](const Spot&, Matter& m) { m = matter(V(.5f, .6f, .7f), .2f); m.glow = 1; }).solid = false;
    auto glass_ = [](V p) { float r = ring(p), z = p.x - 106.2f - 2.4f * (1 - sq_(r / 9.6f)); return max(max(std::fabs(z) - .32f, r - 9.5f), 0 - 1.f); };
    f.add(lens, "glass", V(104.8f, -9.9f, -9.9f), V(109.8f, 9.9f, 9.9f), .12f, glass_).glass().paint([](const Spot& s, Matter& m) { m = glass(s, V(.030f, .045f, .060f)); m.mask *= .5f; }).solid = false;
    auto rest = [=](V p) { float a = std::atan2(p.z, p.y), r = ring(p), k = 6.1f + 2.6f * Noise(V(std::cos(a) * 2.6f, std::sin(a) * 2.6f, 2)) + 1.6f * weave(a * 11 / (2 * PI)); return max(glass_(p), (k - r) * .7f); };
    f.add(shards, "shards", V(104.8f, -9.9f, -9.9f), V(109.8f, 9.9f, 9.9f), .11f, rest).glass().paint([](const Spot& s, Matter& m) { m = glass(s, V(.030f, .045f, .060f)); m.mask = min(1.f, m.mask + .2f); }).solid = false;
}
// ---- the bellows. A wedge of leather between two boards, hinged in front; the lower board falls open when it draws breath.
static const float LONG = 46, WIDE = 11.5f, UNDER = -13.2f;                                              // how far they reach back from the hinge, half their width, the underside of the upper board
static void bellows_(Forge& f, int pipe, int folds, int board) {
    auto top = [](V p) { V q = p - V(HINGE - LONG * .5f, 0, UNDER + .8f); return Rnd(Rect(q.x, q.y, LONG * .5f + 1, WIDE + .4f), std::fabs(q.z) - .8f, .22f); };
    f.add(pipe, "upper", V(HINGE - LONG - 2, -13, UNDER - .6f), V(HINGE + 2, 13, UNDER + 2.4f), .11f, top).detail([=](V p) { return top(p) + dings(p, .04f, 2.4f); }).paint(ash(.6f)).solid = false;
    auto hang = [](V p) { float d = 9; for (float x : {HINGE - 6, HINGE - 34}) for (float y : {-1.f, 1.f}) { V a(x, y * 6.2f, UNDER + 1.4f), b = x < HINGE - 20 ? V(x, y * 2.7f, -3.2f) : V(x, y * 4.4f, -6.2f); d = min(d, Rnd(Rod(p, a, b, 1.0f, .1f), std::fabs(p.x - x) - .8f, .1f)); } return d; };
    f.add(pipe, "hangers", V(HINGE - 37, -8.6f, UNDER), V(HINGE - 3, 8.6f, -3.6f), .09f, hang).paint(iron(.6f)).solid = false;
    auto duct = std::make_shared<Cord>(vector<V>{V(HINGE - LONG + 4, 0, UNDER + 1.2f), V(HINGE - LONG - 4, 0, -8.6f), V(FOOT - 5.5f, 0, -4.4f), V(FOOT - 6.4f, 0, -.8f), V(FOOT - 3.4f, 0, 0), V(FOOT + 2, 0, 0)}, 1.75f, 10);
    f.add(pipe, "duct", duct->lo - V(1, 1, 1), duct->hi + V(1, 1, 1), .10f, [=](V p) { float a = 0, d = (*duct)(p, &a); return Us(max(d, duct->ends(p)), max((*duct)(p) - .35f, min(std::fabs(a - 3.2f), std::fabs(a - duct->length() + 3.8f)) - .8f), .15f); }).paint([](const Spot& s, Matter& m) { m = copper(s, .55f); street(s, m, .9f); }).tube(duct->c, V(0, 0, 1)).solid = false;
    const float T = std::tan(DROP * PI / 180);
    auto wedge = [=](V p) { float u = HINGE - p.x, z = UNDER - p.z, deep = max(.8f, u * T), k = z / deep; float n = 6, big = 2.4f * ramp(9, 24, u), fold = weave(k * n + .5f) * big, steep = 2 * n * big / deep; float d = max(std::fabs(p.y) - WIDE + .3f + fold, max(u - LONG + .3f + fold, .4f - u)); d = max(d * .92f / std::sqrt(1 + 1.25f * steep * steep), max(-z - .2f, (z - deep) * .91f));      // near the hinge the folds lie so close that the field has to be told how steep it is
         return max(d, -max(max(std::fabs(p.y) - WIDE + 3.6f, u - LONG + 3.6f), 6 - u)); };
    f.add(folds, "folds", V(HINGE - LONG - 1.4f, -13, UNDER - LONG * T - 1), V(HINGE + 1, 13, UNDER + .6f), .16f, wedge).detail([=](V p) { return wedge(p) + .05f * grit(p * .9f, 961); }).paint([=](const Spot& s, Matter& m) { m = leather(s, V(.300f, .205f, .120f), .55f); float u = HINGE - s.p.x, k = (UNDER - s.p.z) / max(.8f, u * T), in = weave(k * 6 + .5f); lay(m, matter(V(.050f, .030f, .018f), .7f), ramp(.55f, .95f, in) * .7f); lay(m, matter(V(.42f, .33f, .22f), .8f), ramp(.12f, 0, in) * .5f); street(s, m, .9f); }).loose(.045f).solid = false;
    const Pose low = aim(V(HINGE, 0, UNDER), V(-std::sin(DROP * PI / 180), 0, -std::cos(DROP * PI / 180)), V(-std::cos(DROP * PI / 180), 0, std::sin(DROP * PI / 180) * -1)); (void)low;
    f.parts[board].joint = turn(V(HINGE, 0, UNDER), 0); f.parts[board].seats = {f.parts[board].joint}; f.parts[board].axis = Y; f.parts[board].angle = DROP;
    const float C = std::cos(DROP * PI / 180), Sn = std::sin(DROP * PI / 180); auto in = [=](V p) { float x = p.x - HINGE, z = p.z - UNDER; return V(-(x * C + z * Sn), p.y, -(z * C - x * Sn)); };      // x back along the open board, z down out of it
    auto plank = [=](V p) { V q = in(p); return Rnd(Rect(q.x - LONG * .5f, q.y, LONG * .5f + 1, WIDE + .4f), std::fabs(q.z - .8f) - .8f, .22f); };
    f.add(board, "lower", V(HINGE - LONG - 3, -13, UNDER - LONG * T - 5), V(HINGE + 2, 13, UNDER + 1), .13f, plank).detail([=](V p) { return plank(p) + dings(p, .04f, 2.4f); }).paint(ash(.65f)).solid = false;
    auto lead = [=](V p) { V q = in(p); return min(Rnd(Rect(q.x - 33, q.y, 6.5f, 5), std::fabs(q.z - 3.3f) - 1.8f, .5f), Rnd(Rect(q.x - 17.5f, q.y, 4, 5), std::fabs(q.z - 2.8f) - 1.3f, .5f)); };
    f.add(board, "weights", V(HINGE - LONG, -6, UNDER - LONG * T - 7), V(HINGE - 8, 6, UNDER - 3), .11f, lead).detail([=](V p) { return lead(p) + 3 * cast_skin(p * .4f) + dings(p, .07f, 2); }).paint([](const Spot& s, Matter& m) { m = matter(V(.150f, .155f, .165f), .58f, .8f); m.col = m.col * (1 + .25f * cloud(s.p * .5f, 4, 962)); street(s, m, .8f); }).solid = false;
}
// ---- the fork, the head of the legs
static void fork_(Forge& f, int fork, int hub) {
    auto arms = [](V p) { V q(p.x, std::fabs(p.y), p.z); static const vector<V> c = Spline({V(0, 12.9f, 1.5f), V(0, 13.3f, -10), V(0, 11.6f, -20.5f), V(0, 5, -26.2f), V(0, 0, -27.2f)}, 8); float a = 0, d = 9; V k(q.y, q.z, 0); vector<V> flat; (void)a; for (size_t i = 0; i + 1 < c.size(); i++) { V u(c[i].y, c[i].z, 0), w(c[i + 1].y, c[i + 1].z, 0); V e = w - u; float t = sat(dot(k - u, e) / len2(e)); d = min(d, len(k - u - e * t)); }
        float wide = 3.4f + 1.4f * ramp(-14, -26, p.z); d = Rnd(d - 1.25f, std::fabs(p.x) - wide, .4f); d = Us(d, Bev(len(p.x, p.z) - 4.2f, In(q.y, 11.4f, 14.7f), .35f), .8f); d = Us(d, Bev(len(p.x, p.y) - 6.4f, In(p.z, -30.4f, -25.8f), .4f), .8f); return max(d, -Bev(len(p.x, p.z) - 2.05f, q.y - 40, .1f)); };
    f.add(fork, "fork", V(-7.4f, -16, -31.2f), V(7.4f, 16, 5.4f), .11f, arms).detail([=](V p) { return arms(p) + 3 * cast_skin(p * .4f) + dings(p, .04f, 2.2f); }).paint(iron(.58f)).solid = false;
    auto wheel = [](V p) { V q = p - V(0, 17.6f, -21.4f); float r = len(q.x, q.z), a = wrapA(std::atan2(q.z, q.x), 2 * PI / 3); float d = len(r - 4.3f, q.y) - .5f; d = Us(d, Rnd(Rect(r * std::cos(a) - 2.2f, r * std::sin(a), 2.2f, .36f), std::fabs(q.y) - .3f, .1f), .3f); d = Us(d, Bev(r - 1.1f, In(q.y, -6, 1), .15f), .3f); return Us(d, Taper(q, V(4.3f, .4f, 0), V(4.3f, 3.4f, 0), .5f, .8f), .1f); };
    f.add(fork, "wheel", V(-5.4f, 11, -26.8f), V(5.8f, 22, -16), .075f, wheel).paint(brass(.8f, .12f)).solid = false;
    auto pinion = [](V p) { V q = p - V(0, 10.6f, -21.4f); float r = len(q.x, q.z), a = std::atan2(q.z, q.x); return Bev(r - 1.55f - .28f * std::cos(a * 11), std::fabs(q.y) - .8f, .06f); }; f.add(fork, "pinion", V(-2.2f, 9.4f, -23.6f), V(2.2f, 11.9f, -19.2f), .055f, pinion).paint(brass(.85f, .08f)).solid = false;
    auto head_ = [](V p) { V q = p - HIP; float r = len(q.x, q.y), d = Bev(r - 9.2f, In(q.z, 1.4f, 5.4f), .4f); d = Us(d, Bev(r - 6.6f, In(q.z, -13, 2), .5f), 1.2f); V k = Around(V(q.x, q.y, q.z), 3); d = Us(d, Rnd(Rect(k.x - 10, k.z, 5.6f, 2.6f), std::fabs(std::fabs(k.y) - 3.0f) - .95f, .3f), .6f); d = Us(d, Bev(len(q.x, q.y) - 4.4f, In(q.z, -15.2f, -12), .3f), .4f); return min(d, Bev(len(k.x - HIPS, k.z) - .95f, std::fabs(k.y) - 4.6f, .15f)); };
    f.add(hub, "head", V(-16.6f, -16.6f, -52), V(16.6f, 16.6f, -30), .13f, head_).detail([=](V p) { return head_(p) + 3 * cast_skin(p * .4f) + dings(p, .04f, 2.2f); }).paint(iron(.52f)).solid = false;
    Ink mk = std::make_shared<Mark>(V(0, 0, 0), X, Z, .1f); mk->text("N", 0, 0, 1, 1).press();
    auto level = [](V p) { V q = p - HIP - V(0, 0, 6.0f); float r = len(q.x, q.y); return Bev(r - 8.2f, std::fabs(q.z) - .55f, .1f) + .03f * weave(std::atan2(q.y, q.x) * 36 / PI) * ramp(7.6f, 8.2f, r); }; f.add(hub, "circle", HIP + V(-9, -9, 5), HIP + V(9, 9, 7), .08f, level).paint(brass(.75f, .15f)).solid = false;
}
// ---- one leg. Joints: the hip, the knee. x runs down the leg, z is its outer side.
static void leg_(Forge& f, int thigh, int shin) {
    const V H(0, 60, 0), K(0, 90, 0);                                                                   // carved out of the way, each in its own corner
    f.parts[thigh].joint = turn(H, 0); f.parts[thigh].seats = {f.parts[thigh].joint}; f.parts[shin].joint = turn(K, 0); f.parts[shin].seats = {f.parts[shin].joint};
    auto staves = [=](V p) { V q = p - H; float t = sat(q.x / THIGH), y = std::fabs(q.y) - mix(2.0f, 3.2f, std::sin(t * PI)), d = Rnd(Rect(y, q.z, 1.05f, 1.75f), In(q.x, 2.5f, THIGH - 4), .3f); return d * .97f; };
    f.add(thigh, "staves", H + V(1.6f, -5.4f, -2.6f), H + V(THIGH - 3, 5.4f, 2.6f), .11f, staves).detail([=](V p) { return staves(p) + dings(p, .06f, 2.4f); }).paint(ash(.62f)).solid = false;
    auto metal = [=](V p) { V q = p - H; float d = Rnd(Bev(len(q.x, q.z) - 2.4f, std::fabs(q.y) - 1.9f, .2f), .95f - len(q.x, q.z), .1f); d = Us(d, Rnd(Rect(q.x - 4, q.z, 3.6f, 2.05f), std::fabs(q.y) - 3.3f, .25f), .4f); d = min(d, Rnd(Rect(q.y, q.z, 4.5f, 2.15f), std::fabs(q.x - 32) - 1.1f, .3f)); float e = Rnd(Rect(q.y, q.z, 3.4f, 2.2f), In(q.x, THIGH - 9, THIGH + .5f), .3f); e = Us(e, Bev(len(q.x - THIGH, q.z) - 2.7f, std::fabs(q.y) - 3.3f, .25f), .4f); e = max(e, -Bev(std::fabs(q.y) - 1.75f, THIGH - 4 - q.x, .1f)); return min(d, e); };
    f.add(thigh, "fittings", H + V(-3.4f, -5.4f, -3.4f), H + V(THIGH + 3.6f, 5.4f, 3.4f), .10f, metal).detail([=](V p) { return metal(p) + 2 * cast_skin(p * .5f) + dings(p, .03f, 2); }).paint(brass(.58f, .28f)).solid = false;
    auto knob = [=](V p) { V q = p - H - V(THIGH, 0, 0); float r = len(q.x, q.z); return min(Bev(r - 1.0f, std::fabs(q.y) - 4.2f, .1f), Bev(r - 1.9f - .15f * std::cos(8 * std::atan2(q.z, q.x)), In(q.y, 3.9f, 6.2f), .25f)); }; f.add(thigh, "knee_screw", H + V(THIGH - 2.6f, -4.6f, -2.6f), H + V(THIGH + 2.6f, 6.6f, 2.6f), .075f, knob).paint(iron(.75f)).solid = false;
    auto tube = [=](V p) { V q = p - K; float r = len(q.y, q.z), d = Bev(r - 1.55f, In(q.x, 1, SHIN - 9), .15f); d = Us(d, Bev(len(q.x, q.z) - 2.3f, std::fabs(q.y) - 1.6f, .2f), .6f); return d; };
    f.add(shin, "tube", K + V(-2.8f, -2.4f, -2.8f), K + V(SHIN - 8, 2.4f, 2.8f), .10f, tube).detail([=](V p) { V q = p - K; return Groove(tube(p), wrapA(q.x, 5) * (q.x > 12 && q.x < 52 ? 1.f : 9.f), .06f, .10f) + dings(p, .03f, 2); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .45f); lay(m, matter(V(.145f, .060f, .028f), .88f), ramp(.05f, .55f, cloud(s.p * .3f, 4, 971)) * .5f); street(s, m, 1); }).solid = false;
    auto spike = [=](V p) { V q = p - K; float r = len(q.y, q.z), d = Bev(r - 2.2f, In(q.x, SHIN - 13, SHIN - 7), .3f); d = Us(d, (r - mix(1.9f, .15f, sat((q.x - SHIN + 8) / 8))) * .97f + 0.f * q.x, .3f); d = max(d, max(SHIN - 13 - q.x, q.x - SHIN)); return Us(d, Bev(r - 3.6f, std::fabs(q.x - SHIN + 5.4f) - .32f, .12f), .25f); };
    f.add(shin, "spike", K + V(SHIN - 14, -4.2f, -4.2f), K + V(SHIN + .6f, 4.2f, 4.2f), .09f, spike).paint(iron(.72f)).solid = false;
}
int main(int argc, char** argv) {
    host::polite(); Forge f("diapason", argc, argv); f.flame = V(1, .66f, .28f); f.budget[0] = 58000; f.budget[1] = 15000; f.budget[2] = 4000; f.eyes = {V(300, -120, 40), V(-220, -200, 60), V(40, 320, 30), V(60, -260, -90), V(0, 0, 300)};
    int pipe = f.part("pipe", Pose(), Y, 0, 40), lens = f.part("lens"), shards = f.part("shards"), folds = f.part("folds", turn(V(HINGE, 0, UNDER), 0)), board = f.part("board"), fork = f.part("fork", Pose(), Z, 0, 360), hub = f.part("hub", turn(HIP, 0)), thigh = f.part("thigh"), shin = f.part("shin");
    pipe_(f, pipe); lamp_(f, pipe, lens, shards); bellows_(f, pipe, folds, board); fork_(f, fork, hub); leg_(f, thigh, shin);
    for (auto& p : f.pieces) if (p.err < .01f) p.err = .016f;                                                   // four times the size of a gun, so four times as coarse
    // for the pictures it stands on its three legs
    auto stick = [](V a, V b, V out) { V x = unit(b - a), z = unit(out - x * dot(out, x)); Pose r; r.m[0] = x; r.m[2] = z; r.m[1] = cross(z, x); r.t = a; return r; }; vector<Pose> up, down;
    for (int i = 0; i < 3; i++) { float a = (i * 120 + 60) * PI / 180; V o(std::cos(a), std::sin(a), 0), hip = HIP + o * HIPS, foot = o * 74 + V(0, 0, -148); V d = foot - hip; float L = len(d), k = (L * L + THIGH * THIGH - SHIN * SHIN) / (2 * L), h = std::sqrt(max(0.f, THIGH * THIGH - k * k)); V u = unit(d), n = unit(o - u * dot(o, u)), knee = hip + u * k + n * h; up.push_back(stick(hip, knee, n)); down.push_back(stick(knee, foot, n)); }
    f.parts[thigh].shown = up; f.parts[shin].shown = down; f.parts[shards].shown = {turn(V(0, 0, -900), 0)};
    f.note("flame", f.flame); f.note("lens", V(EYE, 0, 0)); f.note("hip", HIP); f.note("hips", HIPS); f.note("thigh_long", THIGH); f.note("shin_long", SHIN); f.note("hinge", V(HINGE, 0, UNDER)); f.note("drop", DROP);
    f.shots = {{"side", V(20, -560, 10), V(14, 0, -66), 30}, {"front", V(420, -230, 34), V(10, 0, -66), 33}, {"mouth", V(-90, -150, 90), V(-44, 0, -10), 27}, {"lens", V(230, -60, 14), V(100, 0, 0), 22}, {"legs", V(-150, -190, -60), V(0, 0, -45), 30}, {"far", V(1500, -900, 60), V(14, 0, -66), 9}, {"name", V(60, -190, 20), V(34, 0, 0), 24}};
    return f.run();
}
