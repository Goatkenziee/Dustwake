// What is in the satchel, and the bell on the wrist: the black roll, the needle and its cap, the can, the plate cell, the spike, and the cloth on the arm.
//   forge.sh meds [size=4096] [mesh bake paint look] [shot=roll,stim,can,cell,spike,arm]
// Every thing is made in the space of the hand that holds it (Atelier/grasp.cpp): it stands up along z, the palm lies at -x, the thumb is up.
// The four turns on the forearm are sewn round the sleeve of Atelier/crew_arms.cpp and go to the game with its bones; the way they go round is the
// way the hand goes round in Source/Dustwake/Nurse.cpp. Needs Saved/Crew/mend.pose (Bench/tests/nurse.cpp).
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"
#include "crew.inl"
#include "crew_wear.inl"
static const V RED(.34f, .016f, .011f), BLACK(.031f, .0295f, .028f), CREAM(.46f, .42f, .32f);
// Our own sign for "this heals": four arms that do not touch, a dot between them, a ring round it. x, y in units of the ring's radius.
static float sign(float x, float y, float s) {
    x /= s; y /= s; float ring = std::fabs(len(x, y) - 1) - .072f, ax = std::fabs(x), ay = std::fabs(y); return min(ring, min(len(x, y) - .115f, min(Rect(ax - .51f, y, .245f, .155f), Rect(x, ay - .51f, .155f, .245f)))) * s;
}
static float dice(uint32_t h) { return chance(h); }
static float turn_(float a) { a = a / (2 * PI); return (a - std::floor(a + .5f)) * 2 * PI; }                      // -pi..pi
// Black crepe: twisted threads across, stretched ones along. l runs along the cloth, w across it, in cm; half: half its width.
static float crepe(float l, float w, float half) {
    float wave = .05f * grit(V(l * .9f, w * 2.3f, 0), 801), rib = weave((l + wave) / .118f), warp = weave(w / .085f), slack = .5f + .5f * cloud(V(l * .5f, w * .8f, 3), 3, 802), edge = ramp(half - .20f, half - .10f, std::fabs(w));
    return (.0165f * (1 - rib) * (1 - .5f * slack) + .0055f * (1 - warp)) * (1 - edge) + .014f * edge * (1 - .5f * weave(l / .07f)) + .006f * grit(V(l * 6, w * 6, 1), 803);
}
static void crepe_coat(const Spot& s, Matter& m, float l, float w, float half, float dirty, float print) {              // print: distance to what is printed on it
    static const Photo P("linen"); Spot t = s; t.p = V(l, w, 0); t.g = t.n = Z; m = cloth(t, P, 3.1f, BLACK, X, .28f); m.high = 0; float rib = weave((l + .05f * grit(V(l * .9f, w * 2.3f, 0), 801)) / .118f);
    m.col = m.col * mix(1.55f, .58f, rib) + V(.006f) * cloud(V(l * .25f, w * .5f, 2), 3, 804); m.rough = .90f + .05f * rib; float line = std::fabs(std::fabs(w) - half * .862f) - .062f, d = min(line, print); float a = ramp(.012f, -.012f, d);
    if (a > 0) { float worn = ramp(-.55f, .5f, cloud(V(l * 2.6f, w * 2.6f, 1), 4, 805) + .5f * grit(V(l * 9, w * 9, 0), 806)); lay(m, matter(RED * mix(.72f, 1.15f, 1 - rib), .82f), a * mix(.55f, .96f, worn)); m.high = 0; }
    m.col = m.col * mix(.55f, 1.f, sat(s.sky * 1.3f)); if (dirty > 0) { grime(m, s, .45f * dirty, .1f); dusting(m, s, .40f * dirty); } m.mask = 0; m.metal = 0;
}
static Pose spot(V t) { Pose p; p.m[0] = X; p.m[1] = Y; p.m[2] = Z; p.t = t; return p; }
static Coat brass_(float worn = .6f) { return cast(worn, .16f); }
// Where the cloth lies: how thick the sleeve is round the forearm (NA places round it, ND along it), and the forearm itself.
static const int NA = 180, ND = 72; static const float D0 = 5.0f, DS = .2f, WRIST = -26.3f, HALF = 2.4f, PITCH = 1.9f, THICK = .10f, STRETCH = 1.018f; static vector<float> hull; static Pose F;
struct Lap {  // turn i: u runs along it from 0 to 1, w across it from -1 (towards the hand) to 1 (towards the elbow)
    int i; float start;
    static float under(float d, float a) { a = a / (2 * PI); a = (a - std::floor(a)) * NA; d = clampf((d - D0) / DS, 0, ND - 1.001f); int x = int(a), y = int(d); a -= x; d -= y; auto H = [&](int p, int q) { return hull[q * NA + p % NA]; }; return mix(mix(H(x, y), H(x + 1, y), a), mix(H(x, y + 1), H(x + 1, y + 1), a), d); }
    float lies(float u, float w) const {                                                                // the middle of the cloth: so far from the bone
        float a = start + 2 * PI * u, d = 9.2f + PITCH * (i + u) + HALF * w, laid = i + u, over = 0; for (int k = 1; k <= 3; k++) { if (laid - k < -.02f) break; float edge = 1 - PITCH * k / HALF; over += ease(edge + .10f, edge - .10f, w) * ease(-.02f, .05f, laid - k); }
        float pull = .030f * cloud(V(laid * 5.5f, w * 1.9f, 7), 3, 871) + .035f * std::sin(w * 5 + laid * 9) * ease(.5f, 1, std::fabs(w)); return under(d, a) + .085f + .125f * over + pull - .05f * ease(.80f, 1.f, w) * (over < .3f) - .075f * ease(1.f, 1.006f, u); }
    V at(float u, float w, float up) const { float a = start + 2 * PI * u, r = lies(u, w) + up; return F.out(V(WRIST + 9.2f + PITCH * (i + u) + HALF * w, r * std::cos(a), r * std::sin(a))); }
    bool find(V p, float& u, float& w, float& h) const { V q = F.in(p); float a = std::atan2(q.z, q.y), t = (a - start) / (2 * PI); t -= std::floor(t); float best = 1e9f; for (float c : {t, t - 1, t + 1}) { float w_ = (q.x - WRIST - 9.2f - PITCH * (i + c)) / HALF, o = max(max(std::fabs(w_) - 1, 0.f) * HALF, max(-c, c - STRETCH) * 31); if (o < best) { best = o; u = c; w = w_; } } h = len(q.y, q.z) - lies(clampf(u, 0, STRETCH), clampf(w, -1, 1)); return best < 1; }
    float d(V p, bool fine) const { float u, w, h; find(p, u, w, h); float lift = fine ? crepe((i + u) * 31, w * HALF, HALF) - .008f + .022f * std::exp(-sq_((std::fabs(w) - .94f) / .05f)) : 0; return Rnd(std::fabs(h) - THICK * .5f - (h > 0 ? lift : 0.f), max((std::fabs(w) - 1) * HALF, max(-u, u - STRETCH) * 31), .035f); }
    void cut(Hull& H) const {
        const int NU = 104; static const float ROW[][2] = {{-.80f, -.5f}, {-.955f, -.5f}, {-1.f, 0}, {-.985f, .36f}, {-.94f, .5f}, {-.80f, .5f}, {-.60f, .5f}, {-.40f, .5f}, {-.20f, .5f}, {0, .5f}, {.20f, .5f}, {.40f, .5f}, {.60f, .5f}, {.80f, .5f}, {.94f, .5f}, {.985f, .36f}, {1.f, 0}, {.955f, -.5f}, {.80f, -.5f}}; const int NW = int(sizeof ROW / sizeof ROW[0]);
        float across[32] = {}; for (int k = 1; k < NW; k++) across[k] = across[k - 1] + len((ROW[k][0] - ROW[k - 1][0]) * HALF, (ROW[k][1] - ROW[k - 1][1]) * THICK); float run = 0; vector<float> along(NU + 1, 0); for (int j = 1; j <= NU; j++) { run += len(at(STRETCH * j / NU, 0, 0) - at(STRETCH * (j - 1) / NU, 0, 0)); along[j] = run; }
        for (int j = 0; j <= NU; j++) for (int k = 0; k < NW; k++) { H.p.push_back(at(STRETCH * j / NU, ROW[k][0], ROW[k][1] * THICK)); H.uv.push_back(UV{along[j] + 1, across[k] + 1}); }
        auto face = [&](int a, int b, int c, int c_) { H.t.push_back({a, b, c}); H.tu.push_back({a, b, c}); H.chart.push_back(c_); }; for (int j = 0; j < NU; j++) for (int k = 0; k + 1 < NW; k++) { int a = j * NW + k, b = a + 1, c = a + NW, d_ = c + 1; face(a, b, c, 0); face(b, d_, c, 0); }
        V mid = F.out(V(WRIST + 9.2f + PITCH * (i + .5f), 0, 0)); size_t t = size_t(NU / 2) * (NW - 1) * 2 + 18; V a = H.p[H.t[t][0]], b = H.p[H.t[t][1]], c = H.p[H.t[t][2]]; if (dot(cross(c - a, b - a), a - mid) < 0) for (size_t k = 0; k < H.t.size(); k++) { std::swap(H.t[k][1], H.t[k][2]); std::swap(H.tu[k][1], H.tu[k][2]); }
    }
};
int main(int argc, char** argv) {
    Forge f("meds", argc, argv); f.budget[0] = 62000; f.budget[1] = 17000; f.budget[2] = 4200; f.density = 58; f.flame = V(1, .045f, .03f); f.note("flame", f.flame); f.note("mouth", V(0, 0, 0));
    HELD[0] = V(0, 0, -400); HELD[1] = V(0, 0, -400);
    // =============================================================================================== the roll
    const V Or(0, 0, 0); int roll = f.part("roll", spot(Or));
    {
        const float R = 3.1f, H = 3.0f; auto ang = [](V p) { return std::atan2(p.y, p.x); };
        auto skin = [=](V p) { float a = turn_(ang(p) - 2.2f) + PI; return R - .05f + .085f * a / (2 * PI) + .10f * sat(1 - (2 * PI - a) * R / .9f) * sat((2 * PI - a) * 60); };       // the loose end lies on top of the last layer and lifts a little
        auto body = [=](V p, bool fine) {
            float r = len(p.x, p.y), a = ang(p), l = r / .083f + a / (2 * PI), n = std::floor(l), k = l - n; uint32_t q = uint32_t(int(n)) * 7919u; float top = H + (fine ? .035f * (dice(q) - .5f) + .03f * cloud(V(p.x, p.y, 0) * .9f, 3, 811) - .050f * ramp(.30f, .5f, std::fabs(k - .5f)) * sat((r - .85f) * 6) : 0.f);
            float d = Rnd(r - skin(p) - (fine ? crepe(a * R, p.z, H) - .006f : 0.f), std::fabs(p.z) - top, .07f); return Rnd(d, .63f - r + (fine ? .012f * weave(a * 5) : 0.f), .05f);
        };
        auto printed = [=](V p) { float d = 9, r = len(p.x, p.y); if (std::fabs(r - R) > .3f) return d; for (int k = 0; k < 3; k++) { float u = turn_(ang(p) - k * 2 * PI / 3) * R; if (std::fabs(u) < 2) d = min(d, sign(u, p.z, 1.12f)); } return d; };
        f.add(roll, "roll", V(-R - .3f, -R - .3f, -H - .2f), V(R + .3f, R + .3f, H + .2f), .05f, [=](V p) { return body(p, false); }).detail([=](V p) { return body(p, true); }).turned(V(0, 0, -H - .3f), V(0, 0, H + .3f), -X).loose(.009f).dense(1.05f).paint([=](const Spot& s, Matter& m) {
            float r = len(s.p.x, s.p.y), a = ang(s.p); bool end = std::fabs(s.g.z) > .6f && r < R - .1f; if (r < .86f) { static const Photo C("canvas"); m = cloth(s, C, 5, V(.24f, .165f, .095f), Z, .3f); m.rough = .85f; m.mask = 0; grime(m, s, .6f, .1f); return; }        // a paper core
            if (end) { float l = r / .083f + a / (2 * PI), n = std::floor(l), k = l - n; crepe_coat(s, m, a * r, 0, H * 3, .8f, 9); m.col = m.col * mix(1.45f, .5f, ramp(.25f, .5f, std::fabs(k - .5f))) * (.8f + .4f * dice(uint32_t(int(n)) * 13u)); if (dice(uint32_t(int(n)) * 31u) < .9f) m.col += RED * .10f * ramp(.35f, .05f, std::fabs(k - .5f)); }
            else crepe_coat(s, m, a * R, s.p.z, H, .7f, printed(s.p));
        });
    }
    // =============================================================================================== the needle
    const V Os(0, 24, 0); int stim = f.part("stim", spot(Os)); auto in = [](V O, Fn d) { return [=](V p) { return d(p - O); }; };
    auto rounds = [&](int part, const char* n, V O, float r, float a, float b, float cell, Fn d, Coat c, Fn fine = nullptr, float texels = 1) -> Piece& { Piece& q = f.add(part, n, O + V(-r - .12f, -r - .12f, a - .12f), O + V(r + .12f, r + .12f, b + .12f), cell, in(O, d)).turned(O + V(0, 0, a - .1f), O + V(0, 0, b + .1f), -X).loose(.005f).dense(texels).paint(c); if (fine) q.detail(in(O, fine)); return q; };
    auto ring = [](float r, float z, float at, float R, float t) { return len(r - R, z - at) - t; };
    {
        auto rr = [](V p) { return len(p.x, p.y); };
        rounds(stim, "stim_needle", Os, .10f, -12.45f, -9.8f, .012f, [=](V p) { float r = rr(p); return max(max(Bev(r - .072f, In(p.z, -12.42f, -9.7f), .004f), .036f - r - ramp(-12.0f, -11.7f, p.z) * .05f), (-12.17f + 2.6f * p.x - p.z) * .35f); }, bare(.12f, Z));
        rounds(stim, "stim_hub", Os, 1.0f, -10.0f, -8.35f, .022f, [=](V p) { float r = rr(p), R = p.z < -9.55f ? .30f + .10f * (p.z + 10) : mix(.36f, .98f, ease(-9.5f, -9.0f, p.z)); float d = Rnd((r - R) * .75f, In(p.z, -9.95f, -8.42f), .05f); return Us(d, ring(r, p.z, -8.62f, .96f, .075f), .05f); }, brass_(.7f), [=](V p) { float r = rr(p), R = p.z < -9.55f ? .30f + .10f * (p.z + 10) : mix(.36f, .98f, ease(-9.5f, -9.0f, p.z)); float d = Rnd((r - R) * .75f, In(p.z, -9.95f, -8.42f), .05f); d = Us(d, ring(r, p.z, -8.62f, .96f, .075f), .05f); return d + .022f * knurl(p.z, std::atan2(p.y, p.x) * .96f, .17f) * sat((p.z + 9.02f) * 30) * sat((-8.72f - p.z) * 30); });
        // the glass, what is in it, and the cage that keeps it whole
        rounds(stim, "stim_red", Os, .72f, -8.45f, -4.15f, .03f, [=](V p) { return Rnd(rr(p) - .66f, In(p.z, -8.35f, -4.35f), .16f); }, [=](const Spot& s, Matter& m) { V p = s.p - Os; float up = ramp(-8.3f, -4.5f, p.z), n = cloud(V(p.x, p.y, p.z * .6f) * 1.9f, 4, 821); m = matter(V(.42f, .012f, .010f), .25f); m.glow = sat(.62f - .20f * up + .34f * n + .25f * grit(V(p.x * 5, p.y * 5, p.z * 2.4f), 822)) * mix(1.f, .30f, ramp(-4.9f, -4.5f, p.z)); m.mask = 0; });
        rounds(stim, "stim_glass", Os, 1.0f, -8.45f, -4.1f, .025f, [=](V p) { float r = rr(p); return Bev(max(r - .92f, .78f - r), In(p.z, -8.45f, -4.05f), .02f); }, [](const Spot& s, Matter& m) { m = forge::glass(s, V(.055f, .024f, .022f)); m.mask *= .45f; }, nullptr, 1.2f).glass();
        for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2; V c(std::cos(a) * 1.07f, std::sin(a) * 1.07f, 0), O = Os; f.add(stim, "stim_bar_" + std::to_string(k), O + c + V(-.3f, -.3f, -8.7f), O + c + V(.3f, .3f, -3.8f), .022f, [=](V p) { V q = p - O; float u = q.x * std::cos(a) + q.y * std::sin(a), v = q.y * std::cos(a) - q.x * std::sin(a); return Bev(Box2(u - 1.07f, v, .085f, .19f, .04f), In(q.z, -8.6f, -3.9f), .03f); }).paint(steel(.6f, Z)).loose(.006f); }
        auto grip_ = [=](V p, bool fine) { float r = rr(p), R = 1.20f + .045f * std::cos((p.z + .4f) * 2 * PI / 9.2f); float d = Rnd(r - R, In(p.z, -4.15f, 5.05f), .12f); if (fine) { float z = p.z / .46f, k = std::fabs(z - std::floor(z) - .5f); d += .060f * ramp(.30f, .40f, k) * sat((p.z + 3.7f) * 9) * sat((4.6f - p.z) * 9); d += .008f * grit(p * 14, 823); } return d; };
        rounds(stim, "stim_grip", Os, 1.3f, -4.2f, 5.1f, .03f, [=](V p) { return grip_(p, false); }, [](const Spot& s, Matter& m) { m = rubber(s, V(.034f, .032f, .030f), .55f); grime(m, s, .6f, .3f); dusting(m, s, .45f); }, [=](V p) { return grip_(p, true); }, .8f);
        Ink says = mark(Os + V(1.13f, 0, 5.52f), -Y, Z, .038f, 1.13f); says->text("40", -.62f, 0, .52f, 1).text("ONCE", .72f, .06f, .36f, 1).press();
        auto neck = [=](V p, bool fine) { float r = rr(p), d = Rnd(r - 1.13f, In(p.z, 4.95f, 6.42f), .07f); d = min(d, Rnd(r - 1.20f, In(p.z, 6.20f, 6.50f), .05f)); if (fine) d = max(d, min(d + .022f, -(*says)(p + Os))); return Cut(d, r - .74f + 9 * ramp(6.2f, 6.0f, p.z), .03f); };
        rounds(stim, "stim_neck", Os, 1.22f, 4.9f, 6.55f, .022f, [=](V p) { return neck(p, false); }, with([=](const Spot& s) { Matter m = raw_steel(s, Z, .34f); V p = s.p - Os; if ((*says)(s.p) < .01f) lay(m, matter(V(.02f), .7f), .85f); if (std::fabs(p.z - 5.18f) < .075f) lay(m, matter(RED, .5f), .9f); return m; }), [=](V p) { return neck(p, true); });
        auto knob = [=](V p, bool fine) { float r = rr(p), d = Bev(r - .60f, In(p.z, 6.0f, 7.75f), .04f), top = Rnd(r - .98f, In(p.z, 7.55f, 8.42f - .10f * sq_(r)), .14f); if (fine) top += .035f * ramp(.35f, .15f, std::fabs(weave(std::atan2(p.y, p.x) * 9 / PI))) * sat((r - .8f) * 8); return Us(d, top, .08f); };
        rounds(stim, "stim_button", Os, 1.05f, 5.95f, 8.5f, .025f, [=](V p) { return knob(p, false); }, [=](const Spot& s, Matter& m) { if (s.p.z < 7.45f) { m = raw_steel(s, Z, .22f); } else m = enamel(s, V(.36f, .022f, .014f), .52f); street(s, m, .8f); }, [=](V p) { return knob(p, true); });
        // -------- its cap, with a loop for the teeth
        const V Oc(0, 34, 0); int cap = f.part("cap", spot(Oc)); auto cover = [=](V p, bool fine) { float r = rr(p), R = mix(.50f, 1.04f, ease(-10.3f, -9.2f, p.z)); float d = Rnd((r - R) * .85f, In(p.z, -13.0f, -8.72f), .16f); if (fine) d += .045f * ramp(.25f, .42f, std::fabs(p.z * 2.4f - std::floor(p.z * 2.4f) - .5f)) * sat((-10.6f - p.z) * 6) * sat((p.z + 12.8f) * 8); d = Cut(d, Rnd((r - R + .13f) * .85f, In(p.z, -12.8f, -8.0f), .1f), .02f); return d; };
        rounds(cap, "cap", Oc, 1.12f, -13.1f, -8.65f, .025f, [=](V p) { return cover(p, false); }, [](const Spot& s, Matter& m) { m = bakelite(s, V(.21f, .020f, .012f), .5f); street(s, m, .6f); }, [=](V p) { return cover(p, true); });
        f.add(cap, "cap_loop", Oc + V(-1, -.4f, -14.5f), Oc + V(1, .4f, -12.7f), .022f, [=](V p) { V q = p - Oc; return len(len(q.x, q.z + 13.55f) - .66f, q.y) - .085f; }).tube([&] { vector<V> o; for (int i = 0; i < 48; i++) { float a = PI / 2 + i * 2 * PI / 48; o.push_back(Oc + V(std::cos(a) * .66f, 0, std::sin(a) * .66f - 13.55f)); } return o; }(), Y).paint(bare(.3f, X)).loose(.006f);
    }
    // =============================================================================================== the can
    const V On(0, 50, 0); int can = f.part("can", spot(On));
    {
        auto rr = [](V p) { return len(p.x, p.y); };
        auto tin = [=](V p) { float r = rr(p), d = Rnd(r - 2.55f, In(p.z, -6.85f, 5.0f), .08f), dome = max(len(r, (p.z - 3.15f) * 1.02f) - 3.05f, max(r - 2.55f, 3.6f - p.z)); d = min(Rnd(r - 2.55f, In(p.z, -6.85f, 4.6f), .05f), Rnd(dome, p.z - 5.95f, .05f)); d = min(d, ring(r, p.z, -6.78f, 2.52f, .13f)); d = Us(d, ring(r, p.z, 4.62f, 2.50f, .12f), .06f); d = max(d, -(len(r * .38f, p.z + 7.55f) - .95f)); return d; };
        auto stencil = std::make_shared<Mark>(On + V(2.55f, 0, -5.55f), -Y, Z, .115f, 2.55f); stencil->text("SALVE 90", 0, 0, .82f, 1, true).press(.012f);
        auto small = std::make_shared<Mark>(On + V(2.55f, 0, -6.28f), -Y, Z, .045f, 2.55f); small->text("SHAKE UNTIL IT RATTLES. KEEP FROM FIRE.", 0, 0, .30f, 1).press();
        auto back = std::make_shared<Mark>(On + V(-2.55f, 0, -5.55f), Y, Z, .115f, 2.55f); back->text("SALVE 90", 0, 0, .82f, 1, true).press(.012f);
        auto painted = [=](V q) { V p = q - On; float d = 9, a = std::atan2(p.y, p.x); if (rr(p) < 2.35f) return d; for (float k : {0.f, PI}) { float u = turn_(a - k) * 2.55f; if (std::fabs(u) < 2.6f) d = min(d, sign(u, p.z - .4f, 1.85f)); } d = min(d, std::fabs(p.z - 3.35f) - .11f); return min(d, std::fabs(p.z + 4.42f) - .07f); };
        rounds(can, "can_tin", On, 2.72f, -7.0f, 6.0f, .05f, tin, [=](const Spot& s, Matter& m) {
            V p = s.p - On; m = enamel(s, V(.078f, .082f, .048f), .62f, V(.13f, .045f, .028f), .42f); float a = std::atan2(p.y, p.x), w = std::fabs(turn_(a - 2.5f)) * 2.55f; if (std::fabs(w) < .16f && p.z < 4.5f) { Matter seam = raw_steel(s, Z, .5f); seam.high = 0; lay(m, seam, .35f); }
            ink(m, s, painted(s.p), RED * 1.1f, .82f, .5f); ink(m, s, (*stencil)(s.p), CREAM, .80f, .55f); ink(m, s, (*back)(s.p), CREAM, .80f, .55f); ink(m, s, (*small)(s.p), CREAM, .72f, .55f); street(s, m, .95f); }, [=](V p) { return tin(p) + dings(p, .030f, .55f) + .012f * std::exp(-sq_(turn_(std::atan2(p.y, p.x) - 2.5f) * 2.55f / .10f)) * (p.z < 4.4f); });
        // valve, collar, and the button with its spout
        rounds(can, "can_collar", On, 1.45f, 5.6f, 6.75f, .025f, [=](V p) { float r = rr(p), d = Rnd(r - 1.30f, In(p.z, 5.75f, 6.22f), .10f); d = min(d, ring(r, p.z, 6.15f, 1.27f, .12f)); return min(d, Bev(r - .52f, In(p.z, 6.0f, 6.72f), .03f)); }, brass_(.55f));
        auto press_ = [=](V p, bool fine) { V q = p - V(-.12f, 0, 0); float r = rr(q), d = Rnd(r - .93f, In(p.z, 6.52f, 7.68f), .13f); d = Us(d, Rod(p, V(.4f, 0, 7.06f), V(1.36f, 0, 7.10f), .36f, .05f), .12f); d = Ds(d, len(p - V(-.32f, 0, 9.35f)) - 1.82f, .06f); if (fine) { float z = p.z * 7.2f; d += .022f * ramp(.28f, .42f, std::fabs(z - std::floor(z) - .5f)) * sat((r - .85f) * 12) * sat((7.35f - p.z) * 8) * (p.x < .55f); for (int k = -2; k < 3; k++) d += .02f * std::exp(-sq_((p.x + .32f - k * .20f) / .045f)) * (r < .55f && p.z > 7.3f); } return Cut(d, len(p.y, p.z - 7.10f) - .15f + 9 * (p.x < 1.1f), .02f); };
        f.add(can, "can_button", On + V(-1.15f, -1.05f, 6.4f), On + V(1.5f, 1.05f, 7.85f), .026f, in(On, [=](V p) { return press_(p, false); })).detail(in(On, [=](V p) { return press_(p, true); })).paint([](const Spot& s, Matter& m) { m = bakelite(s, V(.055f, .018f, .012f), .55f); street(s, m, .6f); }).loose(.005f);
        f.add(can, "can_jet", On + V(1.0f, -.25f, 6.85f), On + V(1.5f, .25f, 7.35f), .014f, in(On, [=](V p) { return Cut(Rod(p, V(1.08f, 0, 7.1f), V(1.40f, 0, 7.1f), .145f, .02f), len(p.y, p.z - 7.1f) - .04f, .01f); })).paint(brass_(.7f)).loose(.003f);
        // a wire guard, so that it does not go off in the bag
        vector<V> wire = Spline({V(-1.32f, 0, 6.1f), V(-1.50f, 0, 6.8f), V(-1.42f, 0, 7.7f), V(-1.0f, 0, 8.05f)}, 6); (void)wire;
    }
    // =============================================================================================== the plate cell
    const V Oe(0, 72, 0); int cell = f.part("cell", spot(Oe));
    {
        auto frame = [=](V p) { float o = Box2(p.y, p.z, 4.42f, 6.35f, .75f), w = Box2(p.y, p.z + .15f, 3.25f, 4.55f, .5f), d = Rnd(o, std::fabs(p.x) - 1.22f, .10f); d = Cut(d, w, .07f); float lip = max(Box2(p.y, p.z + .15f, 3.62f, 4.92f, .7f), -w); return min(d, Bev(lip, std::fabs(p.x) - 1.34f, .05f)); };
        Ink name = mark(Oe + V(1.22f, 0, 5.18f), -Y, Z, .062f), name2 = mark(Oe + V(-1.22f, 0, 5.18f), Y, Z, .062f), foot = mark(Oe + V(1.22f, 0, -5.95f), -Y, Z, .042f); for (auto& k : {name, name2}) k->text("PLATE CELL", 0, 0, .56f, 1).press(); foot->text("50   GLASS   THIS SIDE UP", 0, 0, .30f, 1).press();
        f.add(cell, "cell_frame", Oe + V(-1.45f, -4.6f, -6.55f), Oe + V(1.45f, 4.6f, 6.55f), .05f, in(Oe, frame)).detail([=](V p) { float d = frame(p - Oe) + dings(p, .020f, .7f); return max(d, min(d + .025f, -min((*name)(p), min((*name2)(p), (*foot)(p))))); }).paint([=](const Spot& s, Matter& m) { m = enamel(s, V(.060f, .083f, .098f), .66f, V(.13f, .05f, .03f), .38f); ink(m, s, min((*name)(s.p), min((*name2)(s.p), (*foot)(s.p))), CREAM, .85f, .55f); street(s, m, 1.f); }).loose(.007f);
        for (int k : {1, -1}) { V O = Oe; f.add(cell, k > 0 ? "cell_pane_a" : "cell_pane_b", O + V(k * .98f - .2f, -3.4f, -4.9f), O + V(k * .98f + .2f, 3.4f, 4.6f), .05f, [=](V p) { V q = p - O; return Bev(Box2(q.y, q.z + .15f, 3.24f, 4.54f, .5f), std::fabs(q.x - k * .98f) - .07f, .02f); }).glass().paint([](const Spot& s, Matter& m) { m = forge::glass(s, V(.020f, .040f, .052f)); m.mask *= .55f; }).dense(.8f); }
        // six plates in the blue, brighter at the foot, with a web of light between them
        auto stack = [=](V p) { float q = std::fabs(p.y / 1.06f - std::floor(p.y / 1.06f) - .5f) * 1.06f; float fin = Bev(.36f - (.53f - q), std::fabs(p.x) - .64f, .04f); return max(min(max(fin, Box2(p.y, p.z + .15f, 3.1f, 4.35f, .3f)), Bev(Box2(p.y, p.z + .15f, 3.2f, 4.5f, .4f), std::fabs(p.x) - .30f, .03f)), -99.f); };
        f.add(cell, "cell_core", Oe + V(-.75f, -3.4f, -4.85f), Oe + V(.75f, 3.4f, 4.6f), .05f, in(Oe, stack)).paint([=](const Spot& s, Matter& m) { V p = s.p - Oe; float up = ramp(-4.4f, 4.1f, p.z), web = cloud(V(p.y * 1.3f, p.z * 1.3f, p.x + 4), 5, 831), g = grit(V(p.y * 5, p.z * 5, p.x * 5), 832), fin = ramp(.40f, .62f, std::fabs(p.x)); m = matter(mix(V(.05f, .10f, .13f), V(.10f, .13f, .14f), fin), .42f, .4f * fin); m.glow = sat((.86f - .50f * up) * (.55f + .55f * web + .18f * g) * mix(1.f, .42f, fin) + .30f * ramp(.35f, .7f, web)); m.mask = 0; }).loose(.01f).dense(.8f);
        for (int k : {1, -1}) for (float z : {1.55f, -1.85f}) f.add(cell, string("cell_bar_") + (k > 0 ? "a" : "b") + (z > 0 ? "1" : "2"), Oe + V(k * 1.28f - .3f, -3.8f, z - .3f), Oe + V(k * 1.28f + .3f, 3.8f, z + .3f), .03f, [=](V p) { V q = p - Oe; return Rod(q, V(k * 1.27f, -3.55f, z), V(k * 1.27f, 3.55f, z), .125f, .03f); }).paint(steel(.55f, Y)).loose(.007f);
        for (int k : {1, -1}) { vector<Pose> v; for (float y : {-3.95f, 3.95f}) for (float z : {-5.35f, 5.05f}) v.push_back(on(Oe + V(k * 1.23f, y, z), V(float(k), 0, 0))); screws(f, cell, k > 0 ? "cell_screws_a" : "cell_screws_b", v, .27f, CHEESE, bare(.4f, Y), 41 + k); }
        for (int k : {1, -1}) { V O = Oe + V(0, k * 2.1f, 0); rounds(cell, k > 0 ? "cell_pole_a" : "cell_pole_b", O, .78f, 6.2f, 7.6f, .024f, [=](V p) { float r = len(p.x, p.y), d = Bev(Six(p.x, p.y, .60f), In(p.z, 6.25f, 6.72f), .05f); d = min(d, Bev(r - .40f, In(p.z, 6.3f, 7.45f), .07f)); return min(d, Bev(r - .72f, In(p.z, 6.2f, 6.40f), .03f)); }, brass_(.75f)); }
        // a loop of webbing at the foot, to get it out of the pouch
        auto loop = [=](V p) { V q = p - V(0, 0, -6.2f); float u = std::fabs(Rect(q.y, q.z + .45f, .35f, .55f) - .42f) - .085f; return Rnd(max(u, q.z - .15f), std::fabs(q.x) - .72f, .06f); };
        f.add(cell, "cell_loop", Oe + V(-.85f, -1.0f, -7.8f), Oe + V(.85f, 1.0f, -5.9f), .035f, in(Oe, loop)).paint(duck(V(.13f, .110f, .070f), .5f)).loose(.008f).dense(.7f);
    }
    // =============================================================================================== the spike
    const V Op(0, 96, 0); int spike = f.part("spike", spot(Op));
    {
        auto rr = [](V p) { return len(p.x, p.y); };
        rounds(spike, "spike_shaft", Op, .75f, -15.6f, -4.6f, .024f, [=](V p) { float r = rr(p), R = mix(.012f, .24f, ease(-15.55f, -13.2f, p.z)); float d = max((r - R) * .9f, In(p.z, -15.55f, -4.6f)); d = Us(d, Rnd(r - .42f, In(p.z, -8.2f, -4.5f), .10f), .22f); return Us(d, ring(r, p.z, -8.05f, .40f, .10f), .06f); }, [=](const Spot& s, Matter& m) { m = raw_steel(s, Z, .16f); heated(m, s, .55f, .55f * ramp(-10.5f, -13.5f, s.p.z), Z); if (s.p.z > -8.3f) lay(m, bronze(s, .7f, .2f), .9f); street(s, m, .5f); });
        auto guard = [=](V p, bool fine) { float r = rr(p), d = Rnd(r - 2.05f, In(p.z, -4.75f, -4.18f), .16f); if (fine) d += .035f * knurl(p.z, std::atan2(p.y, p.x) * 2.05f, .22f) * sat((r - 1.95f) * 20); for (int k = 0; k < 6; k++) { float a = k * PI / 3; d = Cut(d, len(p.x - 1.42f * std::cos(a), p.y - 1.42f * std::sin(a)) - .30f, .04f); } return d; };
        rounds(spike, "spike_guard", Op, 2.12f, -4.85f, -4.1f, .035f, [=](V p) { return guard(p, false); }, steel(.6f, Y), [=](V p) { return guard(p, true); });
        auto grip_ = [=](V p, bool fine) { float a = std::atan2(p.y, p.x), r = rr(p), R = 1.20f + .05f * std::cos((p.z - .2f) * 2 * PI / 8.8f), h = (p.z + a / (2 * PI) * 1.05f) / 1.05f, k = h - std::floor(h); R += .055f * (k - .5f) + (fine ? .02f * std::exp(-sq_((k - .06f) / .05f)) + .006f * grit(p * 9, 841) : 0.f); return Rnd((r - R) * .95f, In(p.z, -4.25f, 4.65f), .10f); };
        rounds(spike, "spike_grip", Op, 1.35f, -4.3f, 4.75f, .035f, [=](V p) { return grip_(p, false); }, hide(V(.085f, .040f, .022f), .6f), [=](V p) { return grip_(p, true); }, .8f);
        Ink tells = mark(Op + V(1.62f, 0, 5.85f), -Y, Z, .045f, 1.62f); tells->text("STAND CLEAR", 0, 0, .40f, 1).press();
        auto house = [=](V p, bool fine) { float r = rr(p), d = Rnd(r - mix(1.25f, 1.62f, ease(4.6f, 5.2f, p.z)), In(p.z, 4.55f, 7.55f), .09f); d = Us(d, ring(r, p.z, 5.42f, 1.60f, .09f), .05f); d = Us(d, ring(r, p.z, 6.78f, 1.60f, .09f), .05f); d = min(d, Rnd(r - 1.74f, In(p.z, 7.25f, 7.62f), .06f)); if (fine) { d = max(d, min(d + .022f, -(*tells)(p + Op))); d += .03f * knurl(p.z, std::atan2(p.y, p.x) * 1.74f, .19f) * sat((r - 1.66f) * 20) * sat((p.z - 7.25f) * 20); } return d; };
        rounds(spike, "spike_house", Op, 1.82f, 4.5f, 7.7f, .03f, [=](V p) { return house(p, false); }, with([=](const Spot& s) { Matter m = bronze(s, .62f, .22f); if ((*tells)(s.p) < .01f) lay(m, matter(V(.02f, .016f, .012f), .7f), .85f); return m; }), [=](V p) { return house(p, true); });
        // a coil in a bulb: this is what fills up with light
        rounds(spike, "spike_core", Op, .55f, 7.5f, 11.0f, .03f, [=](V p) { return Bev(rr(p) - .36f, In(p.z, 7.5f, 10.95f), .05f); }, [=](const Spot& s, Matter& m) { V p = s.p; m = matter(V(.10f, .02f, .015f), .5f); m.glow = sat(.55f + .4f * grit(V(p.x * 3, p.y * 3, p.z * 1.6f), 842)); m.mask = 0; });
        f.add(spike, "spike_coil", Op + V(-1.0f, -1.0f, 7.4f), Op + V(1.0f, 1.0f, 11.1f), .028f, in(Op, [=](V p) { return Helix(p - V(0, 0, 7.75f), .62f, .105f, .36f, 8.4f); })).paint([=](const Spot& s, Matter& m) { m = copper(s, .25f); m.heat = .55f; m.glow = .30f + .25f * sat(-dot(s.g, unit(V(s.p.x - Op.x, s.p.y - Op.y, 0)))); m.mask = 0; }).tube(helix_line(spot(Op + V(0, 0, 7.75f)), .62f, .36f, 8.4f)).loose(.010f).dense(.7f);
        rounds(spike, "spike_glass", Op, 1.3f, 7.5f, 11.2f, .03f, [=](V p) { float r = rr(p), R = 1.16f + .06f * std::sin((p.z - 7.5f) * PI / 3.6f); return Bev(max(r - R, R - .12f - r), In(p.z, 7.5f, 11.15f), .02f); }, [](const Spot& s, Matter& m) { m = forge::glass(s, V(.050f, .030f, .024f)); m.mask *= .5f; }, nullptr, .9f).glass();
        rounds(spike, "spike_crown", Op, 1.45f, 10.95f, 12.35f, .025f, [=](V p) { float r = rr(p), d = Rnd(r - 1.34f, In(p.z, 11.0f, 11.52f), .07f); d = Us(d, Rnd(r - .92f, In(p.z, 11.3f, 11.95f), .10f), .10f); return Us(d, Bev(Six(p.x, p.y, .42f), In(p.z, 11.8f, 12.28f), .05f), .04f); }, brass_(.7f));
        for (int k = 0; k < 3; k++) { float a = PI / 6 + k * 2 * PI / 3; V c(std::cos(a) * 1.36f, std::sin(a) * 1.36f, 0); f.add(spike, "spike_stay_" + std::to_string(k), Op + c + V(-.3f, -.3f, 7.3f), Op + c + V(.3f, .3f, 11.5f), .024f, [=](V p) { V q = p - Op - c; return Bev(len(q.x, q.y) - .115f, In(q.z, 7.4f, 11.4f), .02f); }).paint(steel(.55f, Z)).loose(.006f); }
    }
    // =============================================================================================== the piece between the arm and the roll
    const V Ot(0, 118, 0); int tail = f.part("tail", spot(Ot)); const float HW = HALF;
    f.add(tail, "tail", Ot + V(-.1f, -HW - .2f, -.25f), Ot + V(10.1f, HW + .2f, .25f), .045f, [=](V p) { V q = p - Ot; return Rnd(std::fabs(q.z) - .050f, Rect(q.x - 5, q.y, 5, HW), .03f); }).detail([=](V p) { V q = p - Ot; float s = q.z > 0 ? 1.f : -1.f; return Rnd(std::fabs(q.z) - .050f - crepe(q.x, q.y * s, HW), Rect(q.x - 5, q.y, 5, HW), .03f) + .05f * std::fabs(cloud(V(q.x * .12f, q.y * 1.7f, 5), 3, 851)); }).paint([=](const Spot& s, Matter& m) { V q = s.p - Ot; crepe_coat(s, m, q.x, q.y, HW, .5f, 9); }).loose(.006f);
    // =============================================================================================== a bandage somebody else wears
    const V Ob(0, 140, 0); int band = f.part("band", spot(Ob));
    {
        const float L = 4.6f, P_ = 2.15f; auto shape_ = [=](V q, bool fine) {
            float r = len(q.y, q.z), a = std::atan2(q.z, q.y), R0 = 6.62f + .13f * std::cos(2 * a + 1) + .07f * std::cos(3 * a) + .10f * cloud(V(q.x * .25f, std::cos(a) * 1.2f, std::sin(a) * 1.2f), 3, 861), h = (q.x + L) / P_ + a / (2 * PI), n = std::floor(h), k = h - n;
            float step = .11f * (k < .93f ? .5f + .5f * k / .93f : 1 - (k - .93f) / .14f), R = R0 - .10f * ramp(L - 1.4f, L, std::fabs(q.x)) + step; if (fine) R += crepe((n + a / (2 * PI)) * 41 + a * 6.6f, (k - .5f) * 2.1f, 3.4f) + .02f * grit(q * 2.2f, 862); return max(Rnd((r - R) * .96f, std::fabs(q.x) - L, .13f), 5.95f - r); };
        auto printed = [=](V q) { float a = std::atan2(q.z, q.y), d = 9; for (int k = 0; k < 3; k++) { float u = turn_(a - .4f - k * 2 * PI / 3) * 6.7f; if (std::fabs(u) < 3) d = min(d, sign(u, q.x - .35f + .3f * k, 1.95f)); } return d; };
        f.add(band, "band", Ob + V(-L - .2f, -7.2f, -7.2f), Ob + V(L + .2f, 7.2f, 7.2f), .10f, in(Ob, [=](V q) { return shape_(q, false); })).detail(in(Ob, [=](V q) { return shape_(q, true); })).turned(Ob + V(-L - .3f, 0, 0), Ob + V(L + .3f, 0, 0), -Z).loose(.016f).dense(.50f).paint([=](const Spot& s, Matter& m) {
            V q = s.p - Ob; float a = std::atan2(q.z, q.y), h = (q.x + L) / P_ + a / (2 * PI), n = std::floor(h), k = h - n; crepe_coat(s, m, (n + a / (2 * PI)) * 41, (k - .5f) * 2.1f, 9, .9f, printed(q)); float line = std::fabs(k - .80f) * P_ - .062f; if (line < .012f) { lay(m, matter(RED * .95f, .82f), ramp(.012f, -.012f, line) * .85f); m.high = 0; } m.col = m.col * mix(.45f, 1.f, ramp(.0f, .10f, std::fabs(k - .965f))); });
        // a brass clip with teeth holds its end
        const float ca = 1.35f; V out(0, std::cos(ca), std::sin(ca)), side(0, -std::sin(ca), std::cos(ca)); V c = Ob + V(1.1f, 0, 0) + out * 6.83f; f.add(band, "band_clip", c - V(1.0f), c + V(1.0f), .03f, [=](V p) { V q = p - c; float u = dot(q, side), h = dot(q, out) + u * u * .072f; float d = Rnd(Box2(q.x, u, .42f, .82f, .12f), std::fabs(h - .02f) - .045f, .02f); return min(d, min(Rnd(Box2(q.x, u - .74f, .42f, .10f, .05f), std::fabs(h) - .09f, .02f), Rnd(Box2(q.x, u + .74f, .42f, .10f, .05f), std::fabs(h) - .09f, .02f))); }).paint(brass_(.7f)).loose(.006f);
    }
    // =============================================================================================== the bell
    // Made in the space of the left forearm: x to the hand, y out of its back, -z towards the eye of whoever wears it. It sits on a strap round the cuff of Atelier/crew_arms.cpp.
    const V Oq(0, 170, 0); int bell = f.part("bell", spot(Oq)); Pose B; const float X0 = 22.4f;
    {
        static const float CUFF[18] = {4.02f, 3.92f, 3.73f, 3.40f, 3.30f, 3.24f, 3.29f, 3.31f, 3.32f, 3.43f, 3.72f, 3.87f, 4.20f, 4.36f, 4.55f, 4.55f, 4.50f, 4.35f};          // how thick it is there, every twenty degrees
        auto thick = [](float a) { float u = a / (2 * PI); u = (u - std::floor(u)) * 18; int i = int(u) % 18; float k = u - std::floor(u); k = k * k * (3 - 2 * k); return mix(CUFF[i], CUFF[(i + 1) % 18], k); };
        const float A0 = 38 * PI / 180; const V out(0, std::cos(A0), -std::sin(A0)); B.m[0] = X; B.m[2] = out; B.m[1] = cross(out, X); B.t = Oq + V(X0, 0, 0) + out * (thick(A0) + .27f);
        auto near_ = [=](Fn d) { return [=](V p) { return d(B.in(p)); }; };
        auto strap = [=](V p, bool fine) { V q = p - Oq; float r = len(q.y, q.z), a = std::atan2(-q.z, q.y), d = Rnd(std::fabs(r - thick(a) - .18f) - .085f, std::fabs(q.x - X0) - .88f, .05f); if (fine) d -= .035f * Winch::stitch(a * r, std::fabs(q.x - X0) - .68f); return d * .85f; };
        f.add(bell, "bell_strap", Oq + V(X0 - 1.1f, -4.2f, -4.4f), Oq + V(X0 + 1.1f, 4.7f, 5.1f), .045f, [=](V p) { return strap(p, false); }).detail([=](V p) { return strap(p, true); }).paint(Winch::strap_());
        auto box = [=](V lo, V hi, float r) { V a(1e9f), b(-1e9f); for (int i = 0; i < 8; i++) { V c = B.out(V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z)); a = V(min(a.x, c.x), min(a.y, c.y), min(a.z, c.z)); b = V(max(b.x, c.x), max(b.y, c.y), max(b.z, c.z)); } return std::make_pair(a - V(r), b + V(r)); };
        auto put = [&](const char* n, V lo, V hi, float cell, Fn d, Coat c, Fn fine = nullptr) -> Piece& { auto b = box(lo, hi, .08f); Piece& q = f.add(bell, n, b.first, b.second, cell, near_(d)); if (fine) q.detail(near_(fine)); q.paint(c); return q; };
        auto shiny = [](float dull) { return with([=](const Spot& s) { return raw_steel(s, X, dull); }, .7f); };
        put("bell_foot", V(-1.05f, -.92f, -.16f), V(1.05f, .92f, .30f), .025f, [](V q) { return min(Rnd(Box2(q.x, q.y, 1.0f, .86f, .22f), In(q.z, -.12f, .10f), .05f), Bev(len(q.x, q.y) - .52f, In(q.z, 0, .30f), .04f)); }, shiny(.55f));
        put("bell_case", V(-1.3f, -1.3f, .16f), V(1.3f, 1.3f, .72f), .025f, [](V q) { return Bev(len(q.x, q.y) - 1.22f, In(q.z, .20f, .70f), .06f); }, [](const Spot& s, Matter& m) { m = phosphate(s, .7f, X); grime(m, s, .7f, .4f); smear(m, s, .4f); });
        auto cup = [](V q, bool fine) { float r = len(q.x, q.y), e = (len(r / 1.76f, (q.z - .60f) / 1.30f) - 1) * 1.30f, d = max(max(e, -(e + .12f)), .60f - q.z); d = min(d, len(r - 1.74f, q.z - .64f) - .095f); if (fine) for (float g : {.78f, 1.36f}) d += .022f * std::exp(-sq_((r - g) / .035f)) * sat((q.z - .7f) * 9); return d * .8f; };
        put("bell_cup", V(-1.9f, -1.9f, .5f), V(1.9f, 1.9f, 1.95f), .03f, [=](V q) { return cup(q, false); }, [=](const Spot& s, Matter& m) { m = bronze(s, .80f, .10f); V q = B.in(s.p); float r = len(q.x, q.y); m.rough = mix(m.rough, .17f, .55f * sat(1.5f - r)); grime(m, s, .8f, .45f); smear(m, s, .55f); },
            [=](V q) { return cup(q, true) + dings(B.out(q), .012f, 1.1f); }).dense(1.4f);
        put("bell_nut", V(-.42f, -.42f, 1.78f), V(.42f, .42f, 2.3f), .018f, [](V q) { return min(Bev(Six(q.x, q.y, .33f), In(q.z, 1.80f, 2.02f), .03f), max(len(q - V(0, 0, 1.98f)) - .25f, 1.95f - q.z)); }, shiny(.35f));
        put("bell_lever", V(.9f, -.2f, .28f), V(2.75f, 1.25f, .86f), .022f, [](V q) { return Us(Cap(q, V(1.02f, .22f, .42f), V(2.18f, .68f, .58f), .12f), Rnd(len(q.x - 2.28f, q.y - .74f) - .38f, std::fabs(q.z - .62f) - .10f, .06f), .10f); }, shiny(.30f), [](V q) { return Us(Cap(q, V(1.02f, .22f, .42f), V(2.18f, .68f, .58f), .12f), Rnd(len(q.x - 2.28f, q.y - .74f) - .38f, std::fabs(q.z - .62f) - .10f - .030f * std::fabs(weave((q.x + q.y * .4f) / .15f)), .06f), .10f); });
    }
    // =============================================================================================== four turns round the sleeve
    Person P; Stance hold, mend; if (!P.load("Saved/Crew/person.body") || !P.stance("Saved/Crew/hold.pose", hold) || !P.stance("Saved/Crew/mend.pose", mend)) return 1; for (auto& b : P.b.bones) f.bones.push_back(b.name);
    static Worn R; R.sew(P, hold, 0, "hold"); const int fore = P.id("lowerarm_r"); F = hold.f[fore]; const Pose Fm = mend.f[fore]; float START = std::atan2(Fm.m[2].z, Fm.m[1].z) - 1.75f; const V eye(0, 8, 163); { V m = Fm.in(eye); printf("cloth: begins at %.0f degrees, the eye looks from %.0f\n", START * 180 / PI, std::atan2(m.z, m.y) * 180 / PI); }
    // what the cloth hangs on: only the sleeve below the elbow. With the arm bent the sleeve above it lies nearer to the last turn than its own does
    vector<Tri> low; for (auto& t : R.m.t) { bool in = true; for (int k : t) in = in && R.c.cloth(k / R.c.nu) < 21.5f; if (in) low.push_back(t); } static Tree lower; lower.build(R.m.p, low);
    auto held = [&](int, V p) { float w[3], far = 12; int t = lower.close(p, far, w); if (t < 0) return R.on_(p); float fi = 0, fj = 0; const int first_ = low[t][0] % R.c.nu; for (int k = 0; k < 3; k++) { int a = low[t][k] % R.c.nu, b = low[t][k] / R.c.nu; if (a - first_ > R.c.nu / 2) a -= R.c.nu; if (first_ - a > R.c.nu / 2) a += R.c.nu; fi += w[k] * a; fj += w[k] * b; } return R.between(fi / R.c.nu, fj * R.c.cloth(1)); };
    auto after = [](const Lin& a, const Lin& b) { Lin l; l.x = a.dir(b.x); l.y = a.dir(b.y); l.z = a.dir(b.z); l.t = a.at(b.t); return l; };                       // first b, then a
    auto moved = [&](V p) { Held h = held(0, p); return after(Person::blend(mend, h), Person::undo(Person::blend(hold, h))); };
    // the sleeve turns with the hand: from where one looks at it, seen from the cloth itself
    float EYE[4], turned_ = 0; for (int i = 0; i < 4; i++) { Lin l; l.x = l.y = l.z = l.t = V(); for (int k = 0; k < 24; k++) { float a = k * 2 * PI / 24; Lin o = moved(F.out(V(WRIST + 10.2f + PITCH * i, 5.6f * std::cos(a), 5.6f * std::sin(a)))); l.x += o.x * (1 / 24.f); l.y += o.y * (1 / 24.f); l.z += o.z * (1 / 24.f); l.t += o.t * (1 / 24.f); } V m = F.in(Person::undo(l).at(eye)); EYE[i] = std::atan2(m.z, m.y); if (!i) { V n = Fm.in(eye); turned_ = EYE[0] - std::atan2(n.z, n.y); } }
    START = EYE[0] + PI; printf("cloth: the sleeve is turned by %.0f degrees at the first turn\n", turned_ * 180 / PI);
    // how thick the sleeve is where the cloth lies: the hull round it, evened out along the arm
    hull.assign(NA * ND, 0);
    {
        vector<vector<V>> cut(ND); for (size_t k = 0; k < R.m.p.size(); k++) { V q = F.in(R.m.p[k]); float d = q.x - WRIST; if (R.c.cloth(int(k) / R.c.nu) > 24 || d < D0 - 1 || d > D0 + ND * DS + 1) continue; for (int j = max(0, int((d - D0 - .55f) / DS)); j < min(ND, int((d - D0 + .55f) / DS) + 1); j++) cut[j].push_back(V(q.y, q.z, 0)); }
        for (int j = 0; j < ND; j++) for (int i = 0; i < NA; i++) { float a = i * 2 * PI / NA, best = 1e9f; for (int k = -44; k <= 44; k++) { float b = a + k * 2 * PI / 180; V n(std::cos(b), std::sin(b), 0); float h = -1e9f; for (V& q : cut[j]) h = max(h, dot(q, n)); best = min(best, h / std::cos(k * 2 * PI / 180)); } hull[j * NA + i] = best; }
        for (int r = 0; r < 5; r++) { auto o = hull; for (int j = 0; j < ND; j++) for (int i = 0; i < NA; i++) { float s = 0, w = 0; for (int dj = -3; dj <= 3; dj++) for (int di = -3; di <= 3; di++) { float g = std::exp(-(dj * dj + di * di) / 5.f); s += g * o[Sleeve::clamp_(j + dj, ND) * NA + (i + di + NA) % NA]; w += g; } hull[j * NA + i] = max(s / w, r < 4 ? o[j * NA + i] - .02f : 0.f); } }
        float lo = 1e9f, hi = 0; for (float v : hull) { lo = min(lo, v); hi = max(hi, v); } printf("cloth: the sleeve under it is %.1f to %.1f cm thick\n", lo, hi);
    }
    const int first = int(f.pieces.size()); uint64_t salt = R.key ^ 105; { uint32_t b; memcpy(&b, &START, 4); salt = (salt ^ b) * 1099511628211ull; }
    for (int i = 0; i < 4; i++) {
        int part = f.part("wrap" + std::to_string(i)); f.soft[part] = true; Lap T{i, START}; V lo(1e9f), hi(-1e9f); for (int k = 0; k <= 60; k++) for (float w : {-1.f, 0.f, 1.f}) { V q = T.at(k / 60.f, w, 0); lo = mn(lo, q); hi = mx(hi, q); }
        // the sign comes round once in every turn, on the side one looks at, and never in quite the same place
        static const float OFF[4] = {.10f, -.22f, .16f, -.06f}; const float at = [&] { float t = (EYE[i] + OFF[i] - START) / (2 * PI); return (t - std::floor(t)) * 31; }();
        f.add(part, "turn" + std::to_string(i), lo - V(.6f), hi + V(.6f), .10f, [=](V p) { return T.d(p, false); }).detail([=](V p) { return T.d(p, true); }).sewn([=](Hull& h) { T.cut(h); }, salt + uint64_t(i) * 977).dense(1.15f)
            .paint([=](const Spot& s, Matter& m) { float u = 0, w = 0, h = 0; T.find(s.p, u, w, h); float l = u * 31, v = w * HALF, d = 9; for (float c : {at, at + 15.5f, at - 15.5f}) d = min(d, sign(l - c, v, 1.50f)); crepe_coat(s, m, (i + u) * 31, v, HALF, .55f, d); float loose = ramp(.9f, .0f, l) + ramp(30.1f, 31, l); m.col = m.col * (1 + .25f * loose); });
    }
    auto bent = [](const Lin& l, const Held& h) { Bent b; b.x = l.x; b.y = l.y; b.z = l.z; b.t = l.t; for (int k = 0; k < 4; k++) { b.b[k] = h.b[k]; b.w[k] = h.w[k]; } return b; };
    f.bend = [&](int k, V p) { Held h = held(k, p); return bent(Person::undo(Person::blend(hold, h)), h); }; f.stand = [&](int k, V p) { Held h = held(k, p); return bent(after(Person::blend(mend, h), Person::undo(Person::blend(hold, h))), h); };
    f.eyes = {eye}; (void)first;
    f.guests = [&](Room& r) { Mesh all = P.posed(mend), b = all, s = R.m; b.t.clear(); for (auto& t : all.t) { int in = 0; for (int k : t) in += P.arm(P.b.bi[k][0], 0) && string(P.b.bones[P.b.bi[k][0]].name).rfind("upperarm", 0) != 0; if (in == 3) b.t.push_back(t); } b.tidy(); for (size_t i = 0; i < s.p.size(); i++) { Held h = R.on_(s.p[i]); s.p[i] = after(Person::blend(mend, h), Person::undo(Person::blend(hold, h))).at(s.p[i]); } r.guests.push_back({b, V(.075f, .042f, .026f), .6f}); r.guests.push_back({s, V(.110f, .100f, .066f), .8f}); return true; };
    const V W = Fm.out(V(WRIST + 13.0f, 0, 0)); auto close = [&](const char* n, V at, V from, float wide) { f.shots.push_back({n, at + from, at, wide, false, 1400, 1000, 32}); };
    f.shots = {{"mine", eye, eye + V(0, 60, -14), 66, false, 1600, 900, 32}}; close("arm", W, unit(eye - W) * 34, 40); close("arm_far", W, unit(eye - W) * -30 + V(0, 0, 12), 40); close("arm_top", W, unit(eye - W + V(0, 0, 60)) * 30, 40);
    close("bell", B.t, V(-15, 6, -13), 30); close("bell_top", B.t, B.m[2] * 15 + V(-5, 0, 0), 32); close("roll", Or, V(14, -12, 10), 34); close("roll_end", Or, V(4, -6, 16), 32); close("stim", Os + V(0, 0, -2), V(26, -20, 6), 42); close("stim_red", Os + V(0, 0, -7), V(9, -8, 1.5f), 40); close("cap", V(0, 34, -11), V(10, -8, 3), 40); close("can", On, V(26, -14, 10), 36); close("can_top", On + V(0, 0, 5), V(10, -9, 9), 36); close("cell", Oe, V(26, -14, 8), 36); close("cell_edge", Oe + V(0, 0, 3), V(8, -14, 10), 40); close("spike", Op + V(0, 0, -2), V(34, -26, 8), 44); close("spike_coil", Op + V(0, 0, 8), V(11, -9, 4), 40); close("tail", Ot + V(5, 0, 0), V(-4, -8, 12), 44); close("band", Ob, V(4, 22, 14), 40);
    string rest = "{"; for (size_t i = 0; i < P.b.bones.size(); i++) { const Pose& q = P.rest.f[i]; char line[400]; snprintf(line, sizeof line, "%s\n    \"%s\": [%.5f, %.5f, %.5f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f]", i ? "," : "", P.b.bones[i].name, q.t.x, q.t.y, q.t.z, q.m[0].x, q.m[0].y, q.m[0].z, q.m[1].x, q.m[1].y, q.m[1].z, q.m[2].x, q.m[2].y, q.m[2].z); rest += line; } f.note_raw("rest", rest + "}");
    return f.run();
}
