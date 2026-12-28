// The live chain: a bronze winch on the left forearm, a claw with three talons, and the links between them.
// Everything flies along +x. The winch sits in the frame of the forearm: x towards the hand, y out of the back of the arm, z across.
//   build.sh chain        writes Saved/Atelier/chain_{link,claw,talon,seat,winch,drum}_{0..2}.mdl and a picture; then python3 Art/Milestone1/kitbag.py
#include "atelier.h"
#include "wear.inl"
#include "grip.inl"
static Skin none = [](Vert&) {};
struct Thing : Kit { string name; void add(const char* n, int slot, int budget, float cell, V lo, V hi, Fn f) { one(n, slot, budget, cell, lo, hi, f, none); } };
static float Rx(V p, float y, float z, float r, float a, float b, float e = .18f) { return Ext(len(p.y - y, p.z - z) - r, p.x - (a + b) * .5f, (b - a) * .5f, e); }
static V Fold(V p, int n, float off = 0) { return Around(V(p.y, p.z, p.x), n, off); }  // round the line of flight: (outward, sideways, ahead)

// ---- the claw. The chain holds it by the eye at the origin; the talons turn about pins at (4.1, 2.15 outward).
static const float PIN_X = 4.1f, PIN_R = 2.15f;
static void claw(Thing& g) {
    g.add("eye", STEEL, 520, .075f, V(-2, -2, -2), V(3, 2, 2), [](V p) { V q(p.x - .30f, p.z, p.y); float d = len(len(q.x, q.y) - 1.06f, q.z) - .37f; return Us(d, Rx(p, 0, 0, .66f, 1.3f, 2.7f, .2f), .45f); });
    g.add("hub", GUNMETAL, 1050, .08f, V(2, -3.2f, -3.2f), V(6, 3.2f, 3.2f), [](V p) {
        float d = Rx(p, 0, 0, 1.55f, 2.5f, 4.7f, .3f); V k = Fold(p, 3); d = Us(d, Box(V(k.x - 1.7f, k.y, k.z - 3.8f), V(.95f, .74f, 1.0f), .22f), .3f);
        d = Ds(d, Box(V(k.x - 2.5f, k.y, k.z - 4.3f), V(1.25f, .33f, 1.5f), .06f), .08f); return Groove(d, p.x - 3.0f, .11f, .10f); });
    g.add("rope", BRASS, 560, .07f, V(1.4f, -2.2f, -2.2f), V(3, 2.2f, 2.2f), [](V p) { float a = std::atan2(p.z, p.y), x = p.x - 2.2f, r = len(p.y, p.z) - 1.18f; float t = std::atan2(x, r); return len(r, x) - .33f - .055f * std::cos(3 * t + 12 * a); });
    g.add("core", EMBER, 420, .09f, V(4, -1.5f, -1.5f), V(8.4f, 1.5f, 1.5f), [](V p) { return Ell(V(p.x - 6.0f, p.y, p.z), V(1.75f, .98f, .98f)) - .02f * std::sin(p.x * 9); });
    g.add("cage", BRASS, 780, .065f, V(4, -2, -2), V(8.8f, 2, 2), [](V p) {
        static const vector<V> c = Spline({V(1.18f, 0, 4.3f), V(1.36f, 0, 5.6f), V(1.02f, 0, 7.2f), V(.12f, 0, 8.05f)}, 5); V k = Fold(p, 3, PI / 3); float d = Curve(k, c, .15f);
        return min(min(d, Sph(V(p.x - 8.1f, p.y, p.z), .34f)), len(len(p.y, p.z) - 1.28f, p.x - 6.1f) - .12f); });
    g.add("pins", BRASS, 420, .07f, V(3, -3.2f, -3.2f), V(5, 3.2f, 3.2f), [](V p) { V k = Fold(p, 3); return Ext(len(k.x - PIN_R, k.z - PIN_X) - .34f, k.y, .92f, .1f); });
}
static const vector<V>& bow() { static const vector<V> c = Spline({V(-.7f, -.35f, 0), V(.3f, .18f, 0), V(2.2f, 1.25f, 0), V(4.8f, 1.72f, 0), V(7.0f, .95f, 0), V(8.5f, -.75f, 0), V(8.9f, -1.95f, 0)}, 6); return c; }
static float talonForm(V p, float grow, float* at = nullptr) {
    static const float whole = [] { float l = 0; for (size_t i = 1; i < bow().size(); i++) l += len(bow()[i] - bow()[i - 1]); return l; }();
    float t = 0, d = Curve(V(p.x, p.y, p.z * 1.45f), bow(), 0, &t); t /= whole; if (at) *at = t; float r = mix(.86f, .12f, std::pow(sat(t), 1.7f)) + .16f * std::exp(-sqr2((t - .10f) * 11)); return (d - r - grow) * .8f;
}
static void talon(Thing& g) {
    g.add("blade", GUNMETAL, 900, .065f, V(-2, -3.4f, -1.2f), V(10.4f, 3, 1.2f), [](V p) {
        float t, d = talonForm(p, 0, &t); d = Us(d, Ext(len(p.x, p.y) - .62f, p.z, .29f, .08f), .3f);
        d = Ds(d, Ext(len(p.x - 2.7f, p.y - 1.10f) - .30f, p.z, 2, .05f), .06f); d = Ds(d, Ext(len(p.x - 4.1f, p.y - 1.42f) - .22f, p.z, 2, .05f), .06f);  // two holes to make it lighter
        return Groove(d, p.z, .07f, t > .16f && t < .70f ? .08f : -1.f); });
    g.add("tooth", BRASS, 460, .055f, V(5.4f, -3.4f, -1), V(10.4f, 2.4f, 1), [](V p) { float t, d = talonForm(p, .075f, &t); d = max(d, .69f - t); return Groove(d, std::fabs(t - .735f), .06f, .008f); });
}

// ---- the winch
static const float DX = 9.4f, DY = 10.1f, MUZZLE = 9.35f;  // the drum's axis, and the height at which the chain leaves
static float strap(V p, float x, float rs, float rc, float half, float thick) { float a = std::atan2(p.z, p.y), top = .5f + .5f * std::cos(a); float r = mix(rs, rc, top * top); return Ext(std::fabs(len(p.y, p.z) - r) - thick, p.x - x, half, .1f) * .9f; }
static void winch(Thing& g) {
    static const vector<V> side = {V(4.9f, 7.0f, 0), V(5.6f, 5.9f, 0), V(18.6f, 5.6f, 0), V(20.3f, 6.6f, 0), V(20.5f, 11.0f, 0), V(17.6f, 11.6f, 0), V(14.2f, 12.0f, 0), V(12.2f, 13.6f, 0), V(9.4f, 14.3f, 0), V(6.6f, 13.5f, 0), V(5.0f, 11.2f, 0)};
    for (int s : {-1, 1}) g.add(s < 0 ? "cheek_near" : "cheek_far", BRASS, 1500, .12f, V(3.8f, 4.6f, s < 0 ? -4.6f : 2.2f), V(21.6f, 15.4f, s < 0 ? -2.2f : 4.6f), [s](V p) {
        float o = Poly2(p.x, p.y, side), d = Ext(o - .15f, p.z - s * 3.25f, .30f, .12f); d = min(d, Ext(std::fabs(o + .12f) - .30f, p.z - s * 3.45f, .32f, .12f));  // a raised rim
        float hole = len(p.x - DX, p.y - DY); d = Us(d, Ext(std::fabs(hole - 1.35f) - .34f, p.z - s * 3.5f, .42f, .12f), .12f); d = D(d, hole - 1.02f);
        for (int i = 0; i < 5; i++) { float a = 2 * PI * i / 5 + .3f; d = Ds(d, Ext(len(p.x - DX - 2.55f * std::cos(a), p.y - DY - 2.55f * std::sin(a)) - .62f, p.z, 6, .1f), .1f); }
        return Ds(d, max(Box2(p.x - 16.2f, p.y - 8.4f, 2.3f, .62f, .6f), std::fabs(p.z) - 6), .1f); });
    g.add("bed", GUNMETAL, 900, .14f, V(4, 4.6f, -4), V(21, 8.4f, 4), [](V p) { float d = Box(V(p.x - 12.3f, p.y - 6.35f, p.z), V(7.3f, .55f, 3.1f), .2f); return Ds(d, Ext(len(p.y - 1.0f, p.z) - 5.55f, p.x - 12, 12, .1f), .15f); });
    g.add("bolts", STEEL, 700, .08f, V(4, 5, -4.4f), V(21, 14.6f, 4.4f), [](V p) { float d = 1e9f; V q(p.x, p.y, std::fabs(p.z) - 3.72f); for (V s : {V(5.9f, 7.2f, 0), V(5.9f, 11.0f, 0), V(9.4f, 13.7f, 0), V(13.0f, 12.1f, 0), V(19.4f, 7.0f, 0), V(19.5f, 10.5f, 0), V(14.0f, 6.4f, 0)}) d = min(d, Screw(V(q.x - s.x, q.y - s.y, q.z), .40f)); return d; });
    g.add("muzzle", GUNMETAL, 1000, .10f, V(12.4f, 6, -3.2f), V(22.8f, 12.4f, 3.2f), [](V p) {
        float r = len(p.y - MUZZLE, p.z), d = Ext(r - mix(2.25f, 2.5f, ease(19.5f, 22, p.x)), p.x - 17.6f, 4.6f, .25f); d = D(d, r - mix(1.45f, 2.02f, ease(18.5f, 22.2f, p.x)));
        for (int i = 0; i < 3; i++) d = Groove(d, p.x - 14.4f - .7f * i, .14f, .15f); V k = Around(V(p.y - MUZZLE, p.z, p.x), 3, PI / 3); return Ds(d, Box(V(k.x - 2.4f, k.y, k.z - 21.6f), V(1.2f, .42f, 1.8f), .3f), .1f); });  // the talons fold into three notches
    g.add("lips", BRASS, 620, .08f, V(12.4f, 6, -3.2f), V(23, 12.4f, 3.2f), [](V p) { float r = len(p.y - MUZZLE, p.z), d = Ext(std::fabs(r - 2.42f) - .22f, p.x - 13.4f, .5f, .14f); d = min(d, Ext(std::fabs(r - 2.62f) - .20f, p.x - 21.2f, .32f, .12f)); V k = Around(V(p.y - MUZZLE, p.z, p.x), 3, PI / 3); return Ds(d, Box(V(k.x - 2.6f, k.y, k.z - 21.6f), V(1.2f, .46f, 1.8f), .1f), .05f); });
    // the fuse: when it burns the chain is ready
    g.add("fuse", LAMP, 420, .08f, V(11.6f, 11.4f, -4.2f), V(18.6f, 14.6f, -.6f), [](V p) { return Rx(p, 12.75f, -2.35f, .60f, 12.9f, 17.4f, .3f); });
    g.add("caps", BRASS, 760, .07f, V(11.2f, 11.0f, -4.2f), V(19, 14.6f, -.6f), [](V p) { float d = 1e9f; for (float x : {12.7f, 17.6f}) { d = min(d, Rx(p, 12.75f, -2.35f, .84f, x - .45f, x + .45f, .14f)); d = min(d, Ext(Box2(p.y - 12.0f, p.z + 2.55f, .85f, .34f, .1f), p.x - x, .30f, .08f)); }
        V k = Around(V(p.y - 12.75f, p.z + 2.35f, p.x), 3); return min(d, Cap(k, V(.78f, 0, 12.9f), V(.78f, 0, 17.4f), .10f)); });
    g.add("leads", BRASS, 520, .07f, V(10, 9.4f, -4.6f), V(23, 14, 0), [](V p) { static const vector<V> a = Spline({V(18.0f, 12.75f, -2.35f), V(19.4f, 12.9f, -2.3f), V(20.6f, 12.4f, -1.6f), V(21.1f, 11.7f, -1.1f)}, 5), b = Spline({V(12.3f, 12.75f, -2.35f), V(11.4f, 12.8f, -2.5f), V(10.7f, 12.2f, -3.2f), V(10.3f, 11.3f, -3.7f)}, 5); return min(Curve(p, a, .17f), Curve(p, b, .17f)); });
    // straps round the sleeve
    g.add("straps", WEB, 1100, .13f, V(5.2f, -7.8f, -7.8f), V(20, 8, 7.8f), [](V p) { return min(strap(p, 7.6f, 6.75f, 7.1f, 1.15f, .19f), strap(p, 17.2f, 5.75f, 6.6f, 1.05f, .19f)); });
    g.add("buckles", BRASS, 520, .08f, V(5.2f, -3, -8.2f), V(20, 3, -4.6f), [](V p) { float d = 1e9f; int i = 0; for (float x : {7.6f, 17.2f}) { float z = i++ ? -6.25f : -7.2f; float f = Box2(p.x - x, p.y - .3f, 1.55f, 1.05f, .3f); d = min(d, Ext(std::fabs(f + .2f) - .20f, p.z - z, .22f, .1f)); d = min(d, Cap(p, V(x, -.6f, z), V(x, 1.2f, z), .15f)); } return d; });
}
// ---- the drum turns inside it: flanges, three turns of chain, and a ratchet on the near side. Its axis is the origin.
static void drum(Thing& g) {
    g.add("spool", STEEL, 900, .11f, V(-4, -4, -3.2f), V(4, 4, 3.2f), [](V p) { float r = len(p.x, p.y), z = std::fabs(p.z), d = Ext(r - 1.9f, p.z, 2.6f, .1f); d = min(d, Ext(r - 3.35f, z - 2.45f, .20f, .1f)); return D(d, r - .75f); });
    g.add("turns", STEEL, 1500, .09f, V(-4, -4, -2.6f), V(4, 4, 2.6f), [](V p) { float a = std::atan2(p.y, p.x), r = len(p.x, p.y) - 2.55f, d = 1e9f; for (int i = -1; i <= 1; i++) { float z = p.z - i * 1.45f, w = .5f + .5f * std::cos(9 * a + i * 1.1f); d = min(d, len(r * mix(1, 1.7f, w), z * mix(1.7f, 1, w)) - .66f); } return d * .6f; });
    g.add("ratchet", BRASS, 700, .08f, V(-3.6f, -3.6f, -4.4f), V(3.6f, 3.6f, -2.7f), [](V p) { float a = std::atan2(p.y, p.x) / (2 * PI) * 15, saw = a - std::floor(a), r = len(p.x, p.y); float d = Ext((r - 1.95f - .62f * saw) * .8f, p.z + 3.75f, .24f, .07f); d = D(d, r - .72f); for (int i = 0; i < 5; i++) { float b = 2 * PI * i / 5; d = Ds(d, len(p.x - 1.35f * std::cos(b), p.y - 1.35f * std::sin(b)) - .30f, .06f); } return d; });
    g.add("axle", BRASS, 300, .08f, V(-1.2f, -1.2f, -4.6f), V(1.2f, 1.2f, 4.6f), [](V p) { V q(p.x, p.y, std::fabs(p.z)); float d = Ext(len(p.x, p.y) - .72f, p.z, 4.0f, .1f); return min(d, Screw(V(p.x, p.y, q.z - 4.1f), .55f)); });
}

// ---- one link: a bent bar of 4.8 mm, welded on one long side. 3.2 cm from link to link, 2 cm wide: a load chain, not an anchor chain.
static Model link(int level) {
    const int N[3] = {20, 12, 8}, S[3] = {9, 6, 4}; const int n = N[level], s = S[level]; const float half = 1.08f, bend = .76f, wire = .24f; Model m;
    auto path = [&](float t, V& at, V& out) { float straight = 2 * half, arc = PI * bend, all = 2 * (straight + arc), x = t * all; if (x < straight) { at = V(-half + x, bend, 0); out = V(0, 1, 0); } else if (x < straight + arc) { float a = (x - straight) / bend; out = V(std::sin(a), std::cos(a), 0); at = V(half, 0, 0) + out * bend; } else if (x < 2 * straight + arc) { at = V(half - (x - straight - arc), -bend, 0); out = V(0, -1, 0); } else { float a = (x - 2 * straight - arc) / bend; out = V(-std::sin(a), -std::cos(a), 0); at = V(-half, 0, 0) + out * bend; } };
    auto ring = [&](V at, V out, float r, int slot, float wear) { for (int k = 0; k < s; k++) { float a = 2 * PI * (k + .5f) / s; V d = out * std::cos(a) + V(0, 0, 1) * std::sin(a); Vert v; v.p = at + d * r; v.n = d; float in = sat(-std::cos(a)); v.c[0] = 1 - .55f * in * (std::fabs(at.x) > half ? 1.f : .35f); v.c[1] = .5f + wear * (.35f + .65f * in); m.v.push_back(v); } (void)slot; };
    auto quad = [&](int a, int b, int slot) { for (int k = 0; k < s; k++) { int k2 = (k + 1) % s; m.t.push_back({a + k, b + k, b + k2, slot}); m.t.push_back({a + k, b + k2, a + k2, slot}); } };
    // more stations in the bends than on the straights
    vector<float> T; float straight = 2 * half, arc = PI * bend, all = 2 * (straight + arc); int b = max(3, n / 2 - 1); for (int side = 0; side < 2; side++) { float base = side * (straight + arc); T.push_back(base / all); for (int i = 0; i < b; i++) T.push_back((base + straight + arc * i / b) / all); }
    for (float t : T) { V at, out; path(t, at, out); ring(at, out, wire, STEEL, std::fabs(at.x) > half ? .42f : .12f); } for (size_t i = 0; i < T.size(); i++) quad(int(i) * s, int((i + 1) % T.size()) * s, STEEL);
    if (level < 2) { int at0 = int(m.v.size()); const float X[4] = {-.26f, -.11f, .11f, .26f}, R[4] = {wire * .98f, wire * 1.20f, wire * 1.20f, wire * .98f}; for (int i = 0; i < 4; i++) ring(V(X[i], bend, 0), V(0, 1, 0), R[i], STEEL, .22f); for (int i = 0; i < 3; i++) quad(at0 + i * s, at0 + (i + 1) * s, STEEL); }
    // outward winding, the way the other pieces are wound
    for (auto& t : m.t) { V a = m.v[t[0]].p, b2 = m.v[t[1]].p, c = m.v[t[2]].p, o = m.v[t[0]].n + m.v[t[1]].n + m.v[t[2]].n; if (dot(cross(c - a, b2 - a), o) < 0) std::swap(t[1], t[2]); }
    return m;
}

int main() {
    double t0 = omp_get_wtime(); const string O = "Saved/Atelier/"; vector<Thing> all; auto reg = [&](const char* n, void (*f)(Thing&)) { Thing g; g.name = n; f(g); all.push_back(g); };
    reg("chain_claw", claw); reg("chain_talon", talon); reg("chain_winch", winch); reg("chain_drum", drum); std::map<string, vector<Model>> made;
    for (auto& g : all) { vector<Model> m(3); make(m, g.P); for (auto& x : m) light(x, 40, 5, .8f); made[g.name] = m; }
    { vector<Model> m; for (int l = 0; l < 3; l++) m.push_back(link(l)); made["chain_link"] = m; }
    auto turn = [](V x, V y, V t) { Pose p; p.m[0] = x; p.m[1] = y; p.m[2] = cross(x, y); p.t = t; return p; };
    // the claw at rest in the winch is one piece: whoever does not throw costs three objects less
    auto whole = [&](Model& M, int l, V at, float open) { join(M, made["chain_claw"][l], turn(V(1, 0, 0), V(0, 1, 0), at)); for (int i = 0; i < 3; i++) { float a = 2 * PI * i / 3; V out(0, std::cos(a), std::sin(a)), x = V(std::cos(open), 0, 0) + out * std::sin(open), y = out * std::cos(open) - V(std::sin(open), 0, 0); join(M, made["chain_talon"][l], turn(x, y, at + V(PIN_X, 0, 0) + out * PIN_R)); } };
    { vector<Model> m(3); for (int l = 0; l < 3; l++) whole(m[l], l, V(0.f), -.03f); made["chain_seat"] = m; }
    for (auto& [n, m] : made) { for (int l = 0; l < 3; l++) m[l].save(O + n + "_" + char('0' + l) + ".mdl"); printf("%-12s %zu / %zu / %zu tris, %zu points\n", n.c_str(), m[0].t.size(), m[1].t.size(), m[2].t.size(), m[0].v.size()); }
    Model A; join(A, made["chain_winch"][0], turn(V(1, 0, 0), V(0, 1, 0), V(0.f))); join(A, made["chain_drum"][0], turn(V(1, 0, 0), V(0, 1, 0), V(DX, DY, 0))); join(A, made["chain_seat"][0], turn(V(1, 0, 0), V(0, 1, 0), V(16.2f, MUZZLE, 0)));
    Model B; whole(B, 0, V(0.f), .66f); for (int i = 0; i < 14; i++) join(B, made["chain_link"][0], i % 2 ? turn(V(1, 0, 0), V(0, 1, 0), V(-1.4f - 3.2f * i, 0, 0)) : turn(V(1, 0, 0), V(0, 0, 1), V(-1.4f - 3.2f * i, 0, 0)));
    // the picture lies on its side: y of the winch is up in it
    auto stand = [](const Model& m, V t) { Model o = m; for (auto& v : o.v) { v.p = V(v.p.x, -v.p.z, v.p.y) + t; v.n = V(v.n.x, -v.n.z, v.n.y); } return o; };
    Model wall = stand(A, V(0.f)); { Model b = stand(B, V(0, 400, 0)); Pose id = turn(V(1, 0, 0), V(0, 1, 0), V(0.f)); join(wall, b, id); }
    vector<Shot> sh = {{180, 8, V(12.5f, 0, 9), 17}, {28, 14, V(12.5f, 0, 9), 17}, {128, 30, V(12.5f, 0, 9), 18}, {180, 6, V(-4, 400, 0), 15}, {130, 18, V(2, 400, 0), 15}, {62, 10, V(4, 400, 0), 15}};
    picture(wall, inks(), sh, 860, 560, 3, O + "chain.ppm"); printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
