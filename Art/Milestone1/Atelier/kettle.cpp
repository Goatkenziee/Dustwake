// THE KETTLE. It was the copper of the laundry and boiled sheets. The Choir stretched a hide over it, hung it in a cage of cart hoops and gave it two beaters.
// It rolls. When it has you in front of it, it stops, and the beaters begin. When they are fast enough it comes.
//   forge.sh kettle [mesh bake paint look size=4096 shot=front,side,top,open small]
// Origin in the middle of the cage, x ahead, y right, z up. The cage turns about y, everything else hangs in it.
#include "forge.inl"
#include "grip.inl"
#include "../../host.h"
using namespace forge;
using Ink = std::shared_ptr<Mark>;
static const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
static const float OUT = 54, RIB = 49.6f, SIDE = 27, BOWL = 31, RIM = 9.0f, SKIN = 13.2f;          // the tyre, the ribs, where the side hoops run, the copper, its edge, the hide
static float round_(V p) { return std::atan2(p.z, p.x); }                                       // about the axle
static float wrapA(float a, float step) { return a - step * std::round(a / step); }
static void street(const Spot& s, Matter& m, float much = 1) { grime(m, s, .55f * much, .45f); rain(m, s, .5f * much); dusting(m, s, .42f * much); }
static Coat with(function<Matter(const Spot&)> base, float dirt = 1) { return [=](const Spot& s, Matter& m) { m = base(s); street(s, m, dirt); }; }
static Coat iron(float worn = .5f, V dir = X) { return with([=](const Spot& s) { return blued(s, worn, dir); }); }
static Coat brass(float worn = .55f, float gr = .28f) { return with([=](const Spot& s) { return bronze(s, worn, gr); }, .9f); }
static float hoop(V p, float y0, float R, float t, float w, float c) { return Rnd(std::fabs(len(p.x, p.z) - R) - t, std::fabs(p.y - y0) - w, c); }

// ---- the cage: a cart wheel's tyre in the middle, a barrel hoop to either side, eight ribs from pole to pole
static float felloe(V p) { return hoop(p, 0, 51.6f, 1.45f, 2.7f, .35f); }
static void cage_(Forge& f, int cage) {
    auto tyre = [](V p) { return hoop(p, 0, 53.45f, .55f, 3.1f, .22f); };
    f.add(cage, "tyre", V(-OUT - 1.4f, -4, -OUT - 1.4f), V(OUT + 1.4f, 4, OUT + 1.4f), .15f, tyre).detail([=](V p) { float d = tyre(p); return d + dings(p, .05f, 3) + .05f * weave(p.y / .8f) * ramp(53.6f, 54, len(p.x, p.z)); }).paint([=](const Spot& s, Matter& m) { m = raw_steel(s, V(-std::sin(round_(s.p)), 0, std::cos(round_(s.p))), .62f); lay(m, matter(V(.150f, .062f, .028f), .88f), ramp(-.1f, .5f, cloud(s.p * .22f, 4, 901)) * .55f); street(s, m, 1.1f); }).solid = false;
    vector<Pose> nails; for (int i = 0; i < 48; i++) { float a = (i + .5f) * PI / 24; V n(std::cos(a), 0, std::sin(a)); nails.push_back(on(n * 53.95f + Y * (i % 2 ? 1.55f : -1.55f), n)); }
    auto studs = std::make_shared<Screws>(nails, .62f, RIVET, 902); f.add(cage, "nails", studs->lo, studs->hi, .12f, [=](V p) { return (*studs)(p); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .30f); street(s, m, .7f); }).solid = false;
    f.add(cage, "felloe", V(-54, -3.6f, -54), V(54, 3.6f, 54), .16f, felloe).detail([](V p) { float a = wrapA(round_(p), PI / 3), r = len(p.x, p.z); return Cut(felloe(p), std::fabs(r * a) - .10f, .10f) + dings(p, .06f, 2.5f) + .02f * grit(V(p.x * .5f, p.y * 6, p.z * .5f), 903); }).paint([](const Spot& s, Matter& m) { float a = round_(s.p); m = walnut(s, V(-std::sin(a), 0, std::cos(a)), .72f); m.col = m.col * V(.92f, .88f, .84f); lay(m, matter(V(.150f, .125f, .100f), .84f), ramp(.05f, .55f, cloud(s.p * .18f, 4, 904)) * .55f); street(s, m, 1.2f); }).solid = false;
    // Every rib is a strip of its own, so that it can be unrolled in one piece. Its ends are hidden under the plates at the poles.
    for (int i = 0; i < 8; i++) {
        const float a = PI / 8 + i * PI / 4, c = std::cos(a), e = std::sin(a); vector<V> line; V lo(1e9f), hi(-1e9f);
        for (int k = 0; k <= 24; k++) { float t = -PI / 2 + .1f + (PI - .2f) * k / 24, u = RIB * std::cos(t); V q(u * c, RIB * std::sin(t), u * e); line.push_back(q); lo = V(min(lo.x, q.x), min(lo.y, q.y), min(lo.z, q.z)); hi = V(max(hi.x, q.x), max(hi.y, q.y), max(hi.z, q.z)); }
        auto rib = [=](V p) { float u = p.x * c + p.z * e, v = p.z * c - p.x * e; return max(Rnd(std::fabs(len(u, p.y) - RIB) - .55f, std::fabs(v) - 1.55f, .22f), 5.4f - u); };
        f.add(cage, "rib" + std::to_string(i), lo - V(2.4f, 2.4f, 2.4f), hi + V(2.4f, 2.4f, 2.4f), .17f, rib).tube(line, V(-e, 0, c)).detail([=](V p) { return rib(p) + dings(p, .045f, 2.6f); }).paint(iron(.55f, Y)).loose(.03f).solid = false;
    }
    const float R = std::sqrt(RIB * RIB - SIDE * SIDE) + 1.05f;
    for (int q : {-1, 1}) {
        auto side = [=](V p) { return hoop(p, q * SIDE, R, .50f, 2.1f, .18f); };
        f.add(cage, q < 0 ? "hoop_l" : "hoop_r", V(-R - 1.2f, q * SIDE - 3, -R - 1.2f), V(R + 1.2f, q * SIDE + 3, R + 1.2f), .14f, side).detail([=](V p) { return side(p) + dings(p, .04f, 2.4f); }).paint([=](const Spot& s, Matter& m) { iron(.42f)(s, m); lay(m, matter(V(.165f, .060f, .024f), .9f), ramp(.02f, .5f, cloud(s.p * .25f, 4, 905 + q)) * .6f); }).solid = false;
        vector<Pose> r; for (int i = 0; i < 8; i++) { float a = PI / 8 + i * PI / 4; V n(std::cos(a), 0, std::sin(a)); for (float y : {-1.0f, 1.0f}) r.push_back(on(n * (R + .48f) + Y * (q * SIDE + y), n)); }
        auto k = std::make_shared<Screws>(r, .55f, RIVET, 906 + q); f.add(cage, q < 0 ? "rivets_l" : "rivets_r", k->lo, k->hi, .10f, [=](V p) { return (*k)(p); }).paint(iron(.8f)).solid = false;
        auto pole = [=](V p) { float y = p.y * q, r = len(p.x, p.z), d = Bev(r - 7.4f, In(y, 47.6f, 50.2f), .5f); d = Us(d, Bev(r - 3.7f, In(y, 45.4f, 52.6f), .5f), .8f); return Us(d, Bev(Six(p.x, p.z, 1.9f), In(y, 52, 53.7f), .25f), .15f); };
        f.add(cage, q < 0 ? "pole_l" : "pole_r", V(-8.6f, q < 0 ? -54.6f : 44.6f, -8.6f), V(8.6f, q < 0 ? -44.6f : 54.6f, 8.6f), .11f, pole).detail([=](V p) { float r = len(p.x, p.z), a = wrapA(round_(p), PI / 4); return Cut(pole(p), len(r - 5.6f, r * a) - .55f, .12f) + cast_skin(p * .4f) * 3 + dings(p, .03f, 2); }).paint(iron(.62f)).solid = false;
    }
}
// ---- the copper, its belt, its rods. It hangs from the axle and always hangs level.
static float bowl_(V p) { V q = p - Z * RIM; float r = len(q.x, q.y), d = len(V(q.x, q.y, q.z * 1.12f)) - BOWL; d = max(d, q.z); d = Us(d, Bev(std::fabs(r - BOWL - .3f) - .9f, std::fabs(q.z) - 1.0f, .35f), .8f); return d; }
static void copper_(Forge& f, int frame) {
    Pose face; { const float a = .58f; const V out = unit(V(std::cos(a), -std::sin(a), -.42f)), right = unit(V(out.y, -out.x, 0)); face.t = V(26.6f * std::cos(a), -26.6f * std::sin(a), -4.4f); face.m[0] = right; face.m[1] = unit(Z - out * out.z); face.m[2] = out; } auto words = std::make_shared<Mark>(face.out(V(0, 0, 1.05f)), face.dir(X), face.dir(Y), .16f);
    words->text("ST CECILIA", 0, 1.55f, 1.35f, 1).text("LAUNDRY", 0, -.35f, 1.35f, 1).text("COPPER No 3  90 L", 0, -2.1f, .85f, 1).press();
    f.add(frame, "copper", V(-34, -34, -21), V(34, 34, 12), .17f, bowl_).detail([](V p) { Pebble k = pebbles(p * .30f, 911); return bowl_(p) + .16f * (k.a - .45f) + dings(p, .10f, 4.5f); }).paint([=](const Spot& s, Matter& m) {
        m = copper(s, .62f); float low = ramp(4, -17, s.p.z), v = cloud(V(s.p.x * .34f, s.p.y * .34f, s.p.z * .10f), 4, 912); lay(m, matter(V(.055f, .190f, .145f), .90f), ramp(.02f, .42f, v + .18f * low) * .72f); lay(m, matter(V(.030f, .022f, .018f), .85f), low * .62f * ramp(-.3f, .4f, cloud(s.p * .22f, 4, 913))); street(s, m, .9f); }).dense(1.1f).solid = false;
    auto shield = [=](V p) { V q = face.in(p); float bend = (sq_(q.x) + sq_(q.y)) / 62; return Bev(Rect(q.x, q.y, 7.0f, 3.3f) - .4f, std::fabs(q.z + bend - .55f) - .42f, .12f); }; V c = face.out(V(0, 0, 0));
    f.add(frame, "plate", c - V(8.4f, 8.4f, 5.4f), c + V(8.4f, 8.4f, 5.4f), .075f, shield).detail([=](V p) { V q = face.in(p); float bend = (sq_(q.x) + sq_(q.y)) / 62; V flat = face.out(V(q.x, q.y, 1.0f)); return raise(shield(p), (*words)(flat), .10f) + dings(p, .02f, 2) + 0 * bend; }).paint([=](const Spot& s, Matter& m) { V q = face.in(s.p); V flat = face.out(V(q.x, q.y, 1.0f)); brass(.6f, .30f)(s, m); float d = (*words)(flat); if (d > .03f && d < 2) lay(m, matter(V(.035f, .022f, .016f), .6f), .55f); }).dense(1.6f).solid = false;
    vector<Pose> pins; for (int x : {-1, 1}) for (int y : {-1, 1}) { V q(x * 6.5f, y * 2.9f, 0); q.z = .95f - (sq_(q.x) + sq_(q.y)) / 62; pins.push_back(on(face.out(q), face.dir(Z))); } auto ps = std::make_shared<Screws>(pins, .42f, CHEESE, 914); f.add(frame, "plate_pins", ps->lo, ps->hi, .06f, [=](V p) { return (*ps)(p); }).detail([=](V p) { return (*ps)(p, true); }).paint(iron(.8f)).solid = false;
    auto belt = [](V p) { return Rnd(std::fabs(len(p.x, p.y) - 31.55f + sq_(max(0.f, 5.0f - p.z)) * .012f) - .55f, std::fabs(p.z - 4.2f) - 1.9f, .2f); };
    f.add(frame, "belt", V(-34, -34, 1.4f), V(34, 34, 7), .13f, belt).detail([=](V p) { return belt(p) + dings(p, .04f, 2.4f); }).paint(iron(.5f)).solid = false;
    auto counter = [](V p) { return Rnd(std::fabs(len(p.x, p.y) - 32.4f) - .95f, std::fabs(p.z - SKIN - .15f) - .75f, .25f); };
    f.add(frame, "counterhoop", V(-34.5f, -34.5f, SKIN - 1.6f), V(34.5f, 34.5f, SKIN + 1.8f), .12f, counter).detail([=](V p) { return counter(p) + dings(p, .03f, 2.2f); }).paint(brass(.62f, .25f)).solid = false;
    // eight rods with wing handles pull the hoop down
    auto rod = [](V p) { float a = wrapA(std::atan2(p.y, p.x) - PI / 8, PI / 4), r = len(p.x, p.y), u = r * std::cos(a) - 35.0f, v = r * std::sin(a); float d = Bev(len(u, v) - .55f, In(p.z, 1.6f, 17.6f), .1f); d = Us(d, Rnd(Rect(u + 1.6f, v, 2.0f, 1.15f), std::fabs(p.z - SKIN - .2f) - .95f, .2f), .25f); d = Us(d, Rnd(Rect(u + 1.6f, v, 2.0f, 1.25f), std::fabs(p.z - 3.6f) - 1.1f, .2f), .25f);
        V w(u, v, p.z - 18.6f); d = Us(d, Rnd(Rect(w.y, w.z, 2.5f, .95f), std::fabs(w.x) - .32f, .25f), .4f); return Us(d, Bev(len(u, v) - .95f, In(p.z, 16.2f, 17.9f), .15f), .15f); };
    f.add(frame, "rods", V(-38.5f, -38.5f, .8f), V(38.5f, 38.5f, 20.6f), .11f, rod).detail([=](V p) { return rod(p) + dings(p, .02f, 1.6f); }).paint(iron(.66f, Z)).solid = false;
    // what hangs the whole pot on the axle: a cast bracket to either side, and an iron strap under it
    for (int q : {-1, 1}) { auto arm = [=](V p) { V k(p.x, p.y * q, p.z); float t = sat((k.y - 32) / 13), wide = mix(6.2f, 2.9f, t), high = mix(4.6f, 2.6f, t); float d = Rnd(Rect(k.x, k.z - mix(4.0f, 0.f, ease(0, 1, t)), wide, high * .5f), In(k.y, 31.4f, 42.6f), .4f); d = Us(d, Bev(len(k.x, k.z) - 3.4f, In(k.y, 39.6f, 45.2f), .3f), .9f); return Cut(d, max(len(k.x, k.z) - 1.5f, k.y - 60), .1f); };
        f.add(frame, q < 0 ? "arm_l" : "arm_r", V(-8, q < 0 ? -46 : 30.6f, -5), V(8, q < 0 ? -30.6f : 46, 8.4f), .11f, arm).detail([=](V p) { return arm(p) + 3 * cast_skin(p * .4f) + dings(p, .03f, 2); }).paint(iron(.58f)).solid = false;
        auto pin = [=](V p) { return RodY(p, 0, 0, 1.42f, q < 0 ? -47 : 37.f, q < 0 ? -37.f : 47, .1f); }; f.add(frame, q < 0 ? "axle_l" : "axle_r", V(-2, q < 0 ? -47.6f : 36.4f, -2), V(2, q < 0 ? -36.4f : 47.6f, 2), .08f, pin).paint([](const Spot& s, Matter& m) { m = raw_steel(s, Y, .3f); grime(m, s, .8f, .9f); }).solid = false; }
    auto strap = [](V p) { V q = p - Z * RIM; float r = len(V(q.x, q.y, q.z * 1.12f)) - BOWL - .55f, d = Rnd(std::fabs(r) - .42f, min(std::fabs(q.x), std::fabs(q.y)) - 1.7f, .18f); return max(d, p.z - 3.2f); };
    f.add(frame, "straps", V(-33.5f, -33.5f, -21), V(33.5f, 33.5f, 4.4f), .14f, strap).detail([=](V p) { return strap(p) + dings(p, .04f, 2.4f); }).paint(iron(.45f)).solid = false;
}
// ---- the burner under it. It is still lit: that is where one has to hit it, and one only sees it when the pot lies on its side.
static const float FIRE = -21.4f;
static void fire_(Forge& f, int frame) {
    auto cup = [](V p) { float r = len(p.x, p.y), d = Bev(std::fabs(r - 7.6f) - .75f, In(p.z, FIRE - 4.2f, FIRE + 4.4f), .2f); float a = wrapA(std::atan2(p.y, p.x), PI / 5); d = Cut(d, Rnd(std::fabs(r * a) - 1.25f, std::fabs(p.z - FIRE + .4f) - 2.3f, .5f), .12f); return Us(d, Bev(std::fabs(r - 7.9f) - 1.1f, std::fabs(p.z - FIRE - 3.9f) - .7f, .2f), .2f); };
    f.add(frame, "burner", V(-9.8f, -9.8f, FIRE - 5), V(9.8f, 9.8f, FIRE + 5.2f), .09f, cup).detail([=](V p) { return cup(p) + 2 * cast_skin(p * .5f) + dings(p, .02f, 2); }).paint([](const Spot& s, Matter& m) { iron(.4f)(s, m); m.heat = .75f * ramp(8.4f, 6.9f, len(s.p.x, s.p.y)); soot(m, s, .5f); }).solid = false;
    f.add(frame, "coal", V(-7.2f, -7.2f, FIRE - 4.4f), V(7.2f, 7.2f, FIRE + 3.4f), .13f, [](V p) { Pebble k = pebbles(p * .42f, 921); return Ell(p - V(0, 0, FIRE - .4f), V(6.5f, 6.5f, 3.5f)) + .5f * (.5f - k.a); }).paint([](const Spot& s, Matter& m) { Pebble k = pebbles(s.p * .42f, 921); m = matter(V(.10f, .035f, .015f), .8f); m.glow = .35f + .65f * ramp(.6f, .2f, k.a); m.heat = 1; }).solid = false;
    auto grate = [](V p) { float r = len(p.x, p.y), z = p.z - FIRE + 4.0f; float d = Rnd(std::fabs(p.x - 3.1f * std::round(p.x / 3.1f)) - .42f, std::fabs(z) - .45f, .15f); d = max(d, r - 7.6f); return d; };
    f.add(frame, "grate", V(-8, -8, FIRE - 5), V(8, 8, FIRE - 3.2f), .08f, grate).paint([](const Spot& s, Matter& m) { iron(.5f)(s, m); m.heat = .8f; }).solid = false;
}
// ---- the clockwork that drives it, a belt to the axle, and the lamp it looks through
static const V MOTOR(-37.2f, 0, -7.5f), LAMP(36.5f, -13.5f, -1.6f);
static void works_(Forge& f, int frame) {
    auto drum = [](V p) { V q = p - MOTOR; float r = len(q.x, q.z); float d = Bev(r - 7.2f, std::fabs(q.y) - 12.4f, .4f); d = Us(d, Bev(r - 7.9f, std::fabs(std::fabs(q.y) - 11.2f) - .9f, .2f), .2f); d = Us(d, Rnd(Rect(q.x - 6.2f, std::fabs(q.y) - 7.0f, 4.4f, 1.5f), std::fabs(q.z - 4.0f) - 2.6f, .3f), .6f); return d; };
    Ink wind = std::make_shared<Mark>(MOTOR + V(-7.2f, 0, 0), Y, Z, .14f); wind->text("WIND DAILY", 0, .3f, 1.5f, 1).press();
    f.add(frame, "clockwork", MOTOR - V(9, 14, 9), MOTOR + V(12, 14, 9.4f), .12f, drum).detail([=](V p) { V q = p - MOTOR; float d = drum(p); d = cut_in(d, (*wind)(V(MOTOR.x - 7.2f, p.y, p.z)) + (q.x < -2 ? 0 : 9), .06f); return d + dings(p, .03f, 2.2f); }).paint([=](const Spot& s, Matter& m) { m = enamel(s, V(.055f, .075f, .060f), .62f, V(.14f, .055f, .026f), .45f); V q = s.p - MOTOR; if (q.x < -2) ink(m, s, (*wind)(V(MOTOR.x - 7.2f, s.p.y, s.p.z)) + .02f, V(.50f, .46f, .36f), .8f); street(s, m, 1); }).solid = false;
    // Its shaft carries two rubber wheels that press against the side hoops from within. That is what rolls the cage.
    auto shaft = [](V p) { V q = p - MOTOR; float r = len(q.x, q.z), y = std::fabs(q.y); return Us(Bev(r - 1.0f, y - 29.6f, .15f), Bev(r - 2.5f, std::fabs(y - SIDE) - 1.9f, .25f), .15f); };
    f.add(frame, "shaft", MOTOR - V(3, 30.4f, 3), MOTOR + V(3, 30.4f, 3), .10f, shaft).paint(brass(.7f, .2f)).solid = false;
    auto tread = [](V p) { V q = p - MOTOR; float r = len(q.x, q.z), y = std::fabs(q.y); return Rnd(std::fabs(r - 3.35f) - .95f, std::fabs(y - SIDE) - 1.5f, .4f); };
    f.add(frame, "treads", MOTOR - V(5, 29.6f, 5), MOTOR + V(5, 29.6f, 5), .10f, tread).detail([=](V p) { V q = p - MOTOR; float r = len(q.x, q.z), a = std::atan2(q.z, q.x); return Cut(tread(p), max(std::fabs(wrapA(a, PI / 9)) * r - .14f, 4.1f - r), .05f); }).paint([](const Spot& s, Matter& m) { m = rubber(s); street(s, m, 1); }).solid = false;
    auto key = [](V p) { V q = p - MOTOR - V(0, 5.4f, 9.4f); float d = Bev(std::fabs(len(std::fabs(q.y) - 2.3f, q.z - 1.6f) - 1.75f) - .55f, std::fabs(q.x) - .38f, .15f); return Us(d, Bev(len(q.x, q.y) - .95f, In(q.z, -3.0f, .9f), .12f), .25f); };
    f.add(frame, "key", MOTOR + V(-1.8f, .2f, 6), MOTOR + V(1.8f, 10.6f, 14.2f), .075f, key).paint(brass(.85f, .12f)).solid = false;
    // the lamp: an inspection lamp behind a grille
    auto can = [](V p) { V q = p - LAMP; float r = len(q.y, q.z), d = Bev(r - 5.2f, In(q.x, -5.4f, 2.4f), .5f); d = Us(d, Bev(r - 6.0f, std::fabs(q.x - 1.9f) - .8f, .25f), .25f); d = max(d, -Bev(r - 4.5f, In(q.x, .2f, 9), .1f)); return Us(d, Rnd(Rect(q.y, q.z - .8f, 2.3f, 1.9f), In(q.x, -9.4f, -4), .3f), .8f); };
    f.add(frame, "lamp", LAMP - V(10, 6.8f, 6.8f), LAMP + V(3.6f, 6.8f, 6.8f), .085f, can).detail([=](V p) { return can(p) + dings(p, .025f, 1.8f); }).paint([](const Spot& s, Matter& m) { V q = s.p - LAMP; float r = len(q.y, q.z); if (r < 4.62f && q.x > -.1f) { m = raw_steel(s, X, .08f); m.col = V(.72f, .70f, .66f); m.glow = .15f; } else iron(.55f)(s, m); }).solid = false;
    f.add(frame, "bulb", LAMP - V(2, 3.4f, 3.4f), LAMP + V(3.4f, 3.4f, 3.4f), .08f, [](V p) { V q = p - LAMP; return Ell(q - V(.6f, 0, 0), V(1.9f, 2.5f, 2.5f)); }).paint([](const Spot&, Matter& m) { m = matter(V(.5f, .10f, .04f), .3f); m.glow = 1; }).solid = false;
    auto cage = [](V p) { V q = p - LAMP; float r = len(q.y, q.z), dome = len(V((q.x - 2.0f) * 1.7f, q.y, q.z)) - 5.0f, a = wrapA(std::atan2(q.z, q.y), PI / 3); float d = len(dome * .8f, r * a) - .26f; d = min(d, len(dome * .8f, r - 2.6f) - .24f); return max(d, 1.9f - q.x); };
    f.add(frame, "guard", LAMP + V(1.6f, -5.8f, -5.8f), LAMP + V(5.8f, 5.8f, 5.8f), .07f, cage).paint(iron(.8f)).solid = false;
    f.add(frame, "pane", LAMP + V(.6f, -5, -5), LAMP + V(2.4f, 5, 5), .08f, [](V p) { V q = p - LAMP; return Bev(len(q.y, q.z) - 4.6f, std::fabs(q.x - 1.5f) - .16f, .03f); }).glass().paint([](const Spot& s, Matter& m) { m = glass(s, V(.060f, .030f, .022f)); });
}
// ---- the hide, whole and torn
static void hide_(Forge& f, int skin, int rag) {
    auto tint_ = [](const Spot& s, Matter& m, float torn) { m = leather(s, V(.52f, .425f, .300f), .35f); float v = cloud(s.p * .16f, 5, 931), r = len(s.p.x, s.p.y), beaten = min(len(s.p.x - 10.5f, s.p.y - 9), len(s.p.x - 10.5f, s.p.y + 9)); m.col = m.col * mix(V(1.f), V(.62f, .48f, .36f), ramp(-.1f, .5f, v)); lay(m, matter(V(.070f, .040f, .024f), .55f), ramp(26, 32, r) * .75f); lay(m, matter(V(.115f, .072f, .045f), .42f), ramp(8.5f, 2, beaten) * .62f);
        float vein = std::fabs(cloud(V(s.p.x * .13f, s.p.y * .13f, 3), 5, 932)); lay(m, matter(V(.21f, .085f, .050f), .6f), ramp(.045f, 0, vein) * .5f); float wet = ramp(.15f, .6f, cloud(s.p * .1f, 4, 933)); m.rough = mix(m.rough, .30f, wet * .6f); m.col = m.col * (1 - .25f * torn * ramp(14, 24, r)); street(s, m, .7f); };
    auto scar = std::make_shared<vector<V>>(Spline({V(-17, -8, 0), V(-11, -13, 0), V(-2, -15.5f, 0), V(6, -20, 0)}, 8));
    auto disc = [](V p) { float r = len(p.x, p.y); return Us(Rnd(r - 32.0f, std::fabs(p.z - SKIN - .55f * (1 - sq_(r / 32))) - .30f, .15f), Rnd(std::fabs(r - 31.55f) - .32f, In(p.z, RIM - .9f, SKIN), .12f), .35f); };
    auto sewn = [=](V p) { float a = 0, d = Curve(V(p.x, p.y, 0), *scar, 0, &a); float s = .16f * std::exp(-sq_(d / .5f)); float k = std::fabs(a / 1.7f - std::round(a / 1.7f)) * 1.7f; return s + (d < 1.3f && p.z > SKIN ? .22f * std::exp(-sq_(k / .16f)) : 0.f); };
    f.add(skin, "hide", V(-33, -33, RIM - 1.6f), V(33, 33, SKIN + 1.4f), .15f, disc).detail([=](V p) { float r = len(p.x, p.y), a = std::atan2(p.y, p.x); return disc(p) - sewn(p) + .10f * std::sin(a * 47 + 3 * grit(p * .2f, 934)) * ramp(27, 32, r) + .05f * grit(p * .8f, 935); }).paint([=](const Spot& s, Matter& m) { tint_(s, m, 0); float a = 0, d = Curve(V(s.p.x, s.p.y, 0), *scar, 0, &a), k = std::fabs(a / 1.7f - std::round(a / 1.7f)) * 1.7f; if (d < 1.2f && k < .2f) lay(m, matter(V(.045f, .030f, .022f), .7f), .9f); }).dense(1.15f).solid = false;
    auto hole = [](float a) { return 19.5f + 5.5f * Noise(V(std::cos(a) * 2.1f, std::sin(a) * 2.1f, 5)) + 3.2f * std::fabs(wrapA(a * 1.f, PI / 4)) * 4 / PI * 2; };
    auto rags = [=](V p) { float r = len(p.x, p.y), a = std::atan2(p.y, p.x), in = hole(a) - 7.5f * sq_(std::cos(a * 3.5f + 1)), sag = r < 27 ? sq_((27 - r) * .175f) * (1.1f + .5f * std::sin(a * 5 + 2)) : 0.f; float d = std::fabs(p.z - SKIN + sag) - .28f; d = d / std::sqrt(1 + sq_(r < 27 ? .5f * sag * .7f : 0.f)); return min(Rnd(max(r - 32.0f, in - r) * .8f, d, .14f), Rnd(std::fabs(r - 31.55f) - .32f, In(p.z, RIM - .9f, SKIN), .12f)); };
    f.add(rag, "rag", V(-33, -33, SKIN - 17), V(33, 33, SKIN + 1.2f), .15f, rags).paint([=](const Spot& s, Matter& m) { tint_(s, m, 1); }).solid = false;
}
// ---- one beater. The shaft is ash, the head is felt from a coat.
static const Pose SEAT[2] = {aim(V(-19, -26, 18.6f), Z, V(23.5f, 16.4f, 0)), aim(V(-19, 26, 18.6f), Z, V(23.5f, -16.4f, 0))};       // x along the shaft at rest, z up
static void beater_(Forge& f, int beater) {
    auto P = [](V p) { return SEAT[0].in(p); };
    auto shaft = [=](V p) { V q = P(p); float t = sat(q.x / 27); return Bev(len(q.y, q.z) - mix(1.05f, .72f, t), In(q.x, -1.5f, 27.5f), .15f); };
    auto box = [](V lo, V hi, V& a, V& b) { a = V(1e9f); b = V(-1e9f); for (int i = 0; i < 8; i++) { V c = SEAT[0].out(V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z)); a = mn(a, c); b = mx(b, c); } }; V a, b;
    box(V(-2, -1.6f, -1.6f), V(28.4f, 1.6f, 1.6f), a, b); f.add(beater, "shaft", a, b, .075f, shaft).paint([=](const Spot& s, Matter& m) { m = walnut(s, SEAT[0].dir(X), .55f); m.col = m.col * V(2.0f, 1.75f, 1.35f); street(s, m, .9f); }).solid = false;
    auto felt = [=](V p) { V q = P(p) - V(29.2f, 0, 0); return Us(Ell(q, V(3.9f, 4.4f, 4.4f)), Bev(len(q.y, q.z) - 1.7f, In(q.x, -5.6f, 0), .4f), 1.2f); };
    box(V(23, -5.4f, -5.4f), V(34.2f, 5.4f, 5.4f), a, b); f.add(beater, "felt", a, b, .12f, felt).detail([=](V p) { V q = P(p) - V(29.2f, 0, 0); float t = std::atan2(q.z, q.y), k = std::cos(t * 7); return felt(p) + .10f * std::exp(-sq_((1 - k) * 3)) + .07f * grit(p * 2.4f, 941); }).paint([=](const Spot& s, Matter& m) { static const Photo F("linen"); m = cloth(s, F, 6, V(.215f, .055f, .040f), X, .6f); V q = P(s.p); lay(m, matter(V(.045f, .026f, .020f), .9f), ramp(-1.5f, -4.2f, q.z) * .7f); street(s, m, 1); }).solid = false;
    auto joint = [=](V p) { V q = P(p); float d = Bev(len(q.x, q.z) - 2.2f, std::fabs(q.y) - 1.7f, .25f); d = Us(d, Bev(len(q.y, q.z) - 1.6f, In(q.x, 0, 4.4f), .25f), .6f); return d; };
    box(V(-3, -2.6f, -3), V(5.4f, 2.6f, 3), a, b); f.add(beater, "joint", a, b, .075f, joint).detail([=](V p) { return joint(p) + 2 * cast_skin(p * .6f); }).paint(brass(.66f, .25f)).solid = false;
}
static void posts_(Forge& f, int frame) {   // what the beaters turn on
    for (int i = 0; i < 2; i++) { const Pose S = SEAT[i]; auto post = [=](V p) { V q = S.in(p); float d = Rnd(Rect(q.x, q.z + 3.6f, 1.7f, 3.4f), std::fabs(std::fabs(q.y) - 2.55f) - .55f, .2f); d = Us(d, Rnd(Rect(q.x, q.y, 2.0f, 3.2f), std::fabs(q.z + 6.2f) - .9f, .25f), .4f); return min(d, Bev(len(q.x, q.z) - .8f, std::fabs(q.y) - 3.7f, .12f)); };
        f.add(frame, i ? "post_r" : "post_l", S.t - V(5, 5, 8), S.t + V(5, 5, 3), .08f, post).detail([=](V p) { return post(p) + dings(p, .02f, 1.8f); }).paint(iron(.6f)).solid = false; }
}
int main(int argc, char** argv) {
    host::polite(); Forge f("kettle", argc, argv); f.flame = V(1, .24f, .045f); f.budget[0] = 46000; f.budget[1] = 12000; f.budget[2] = 3200; f.eyes = {V(260, -60, 60), V(-200, 160, 60), V(60, 240, 40), V(0, 0, 260), V(80, 0, -200)};
    int cage = f.part("cage", Pose(), Y, 0, 360), frame = f.part("pot", Pose(), Y, 0, 118), skin = f.part("hide"), rag = f.part("rag"), beater = f.part("beater", SEAT[0], Y, 0, 62);
    f.parts[beater].seats = {SEAT[0], SEAT[1]};
    cage_(f, cage); copper_(f, frame); fire_(f, frame); works_(f, frame); posts_(f, frame); hide_(f, skin, rag); beater_(f, beater);
    for (auto& p : f.pieces) if (p.err < .01f) p.err = .018f;                                                   // four times the size of a gun, so four times as coarse
    // for the pictures: one beater up, one down, the torn hide left out
    auto up = [](const Pose& s, float deg) { float a = -deg * PI / 180; Pose r = s; r.m[0] = s.dir(V(std::cos(a), 0, -std::sin(a))); r.m[2] = s.dir(V(std::sin(a), 0, std::cos(a))); return r; };
    f.parts[beater].shown = {up(SEAT[0], 34), up(SEAT[1], 4)}; f.parts[rag].shown = {turn(V(0, 0, -400), 0)};
    f.note("flame", f.flame); f.note("tyre", OUT); f.note("skin", SKIN); f.note("fire", V(0, 0, FIRE)); f.note("lamp", LAMP);
    f.shots = {{"front", V(300, -95, 80), V(0, 0, 0), 36}, {"side", V(40, -330, 40), V(0, 0, 0), 34}, {"top", V(150, -120, 260), V(0, 0, 4), 36}, {"back", V(-260, 160, 60), V(0, 0, 0), 38}, {"below", V(120, -90, -210), V(0, 0, -4), 38}, {"plate", V(95, -85, 5), V(20, -18, 0), 26}};
    return f.run();
}
