// A person of our own measurements, sculpted. It stands in for the engine's mannequin wherever Epic's files must not go, so that the
// Courier and the Borrowed can be dressed anyway: the browser preview, and any machine without Unreal.
//   build.sh own_body      writes Saved/Crew/manny.body and Saved/Crew/core.bin, and a picture into Saved/Atelier/own_body.ppm
#include "atelier.h"
#include <filesystem>
#include "../../../Bench/bones.inl"
static V v3(Own::P3 p) { return V(float(p.x), float(p.y), float(p.z)); }
static const Own::Joint& J(const string& n) { for (auto& j : Own::joints()) if (j.name == n) return j; printf("no joint %s\n", n.c_str()); return Own::joints()[0]; }
static V at(const string& n) { return v3(J(n).p); }
static V SH, EL, WR, HI, KN, AN, UA, FA, OUT_, SIDE;   // the left side; the right one is its mirror
struct Oval { Pose f; V r; float operator()(V p) const { return Ell(f.in(p), r); } };
static Oval oval(V c, V along, V side, V r) { return {aim(c, unit(along), unit(side)), r}; }

// ------------------------------------------------------------------------------------------------ the three regions
static float trunk(V p) {
    V q(std::fabs(p.x), p.y, p.z);
    float d = Ell(q - V(0, -1.4f, 130), V(15.6f, 11.2f, 18));                                    // ribs
    d = Us(d, Ell(q - V(9.0f, -6.0f, 129), V(8.2f, 6.2f, 13.5f)), 5);                            // back
    d = Us(d, Ell(q - V(7.0f, 4.9f, 135.5f), V(8.6f, 4.0f, 8.2f)), 5);                           // chest
    d = Us(d, Ell(q - V(0, .8f, 112.5f), V(13.2f, 9.3f, 16)), 6);                                // belly
    d = Us(d, Ell(q - V(3.4f, 7.0f, 113), V(3.4f, 3.0f, 12)), 3);
    d = Us(d, Ell(q - V(0, -.3f, 97.5f), V(16.3f, 11.0f, 10.5f)), 7);                            // hips
    d = Us(d, Ell(q - V(7.4f, -6.0f, 92.5f), V(8.2f, 7.4f, 8.6f)), 4);
    d = Us(d, Taper(q, V(0, -5.2f, 152.5f), V(15.5f, -4.6f, 147.5f), 4.6f, 4.0f), 5);              // shoulders
    d = Us(d, Taper(q, V(2, .5f, 145.5f), V(15, -2.2f, 147.2f), 2.6f, 2.8f), 5);
    d = Us(d, Taper(q, V(0, -3.8f, 146), V(0, -.6f, 163), 6.3f, 5.7f), 4);                         // neck
    return d;
}
static float skullf(V p) { V q(std::fabs(p.x), p.y, p.z); float d = Ell(q - V(0, .9f, 173), V(7.5f, 9.6f, 9.6f)); d = Us(d, Ell(q - V(0, 4.0f, 165.5f), V(5.6f, 6.4f, 6.8f)), 4); d = Us(d, Ell(q - V(0, 11.0f, 169), V(1.5f, 2.4f, 2.7f)), 1.5f); return Us(d, Taper(q, V(0, -2.2f, 156), V(0, .2f, 166), 5.7f, 5.2f), 3); }
static float armf(V p) {  // left arm to the wrist
    static const Oval delt = oval(SH + UA * 3.4f + OUT_ * .9f, UA, OUT_, V(6.0f, 6.4f, 9.6f)), bic = oval(mix(SH, EL, .55f) + V(.2f, 2.0f, -.4f), UA, OUT_, V(4.1f, 4.5f, 8.8f)), tri = oval(mix(SH, EL, .48f) + V(-.4f, -2.0f, .3f), UA, OUT_, V(4.2f, 4.4f, 10)), brach = oval(EL + FA * 5.5f + OUT_ * .9f + SIDE * .6f, FA, OUT_, V(3.9f, 4.4f, 8.6f)), flex = oval(EL + FA * 6.5f - OUT_ * 1.0f - SIDE * .5f, FA, OUT_, V(3.7f, 4.1f, 8.8f));
    float d = Us(delt(p), Taper(p, SH, EL, 4.8f, 3.9f), 3); d = Us(d, bic(p), 2.5f); d = Us(d, tri(p), 2.5f); d = Us(d, Taper(p, EL, WR, 4.0f, 2.55f), 2.5f); d = Us(d, brach(p), 2.5f); d = Us(d, flex(p), 2.5f);
    static const Oval wrist = oval(WR, FA, OUT_, V(2.15f, 2.95f, 5)); return Us(d, wrist(p), 1.5f);
}
static float handf(V p) {
    static const V F = FA, S = SIDE, D = OUT_; static const Pose palm = aim(WR + F * 5.2f + D * .15f - S * .1f, D, S); V q = palm.in(p);   // local x to the thumb, y along the fingers (either way), z out of the back
    float w = 3.95f + .05f * q.y * (dot(palm.m[1], F) > 0 ? 1.f : -1.f), d = Box(V(q.x, q.y, q.z + .035f * q.x * q.x), V(w, 5.0f, 1.42f), 1.3f);
    static const Oval thenar = oval(WR + F * 3.6f + S * 2.3f - D * 1.0f, F, S, V(2.0f, 1.75f, 3.6f)), heel = oval(WR + F * 3.4f - S * 2.3f - D * .75f, F, S, V(1.9f, 1.5f, 3.6f)); d = Us(Us(d, thenar(p), 1.2f), heel(p), 1.2f); d = Us(d, Taper(p, WR - F * 3, WR + F * 1.8f, 2.6f, 2.5f), 1.6f);
    static const struct { const char* n; float r0, tip; } R[] = {{"index", .98f, 2.2f}, {"middle", 1.0f, 2.3f}, {"ring", .95f, 2.2f}, {"pinky", .84f, 1.9f}};
    float fingers = 1e9f; for (auto& r : R) { string n = r.n; static std::map<string, array<V, 4>> keep; array<V, 4> k;
#pragma omp critical(own_fingers)
        { auto i = keep.find(n); if (i == keep.end()) { V a = at(n + "_01_l"), b = at(n + "_02_l"), c = at(n + "_03_l"); i = keep.emplace(n, array<V, 4>{a, b, c, c + v3(J(n + "_03_l").x) * r.tip}).first; } k = i->second; }
        float f = Us(Us(Taper(p, k[0] - F * 1.6f, k[1], r.r0 * 1.06f, r.r0 * .92f), Taper(p, k[1], k[2], r.r0 * .95f, r.r0 * .84f), .35f), Taper(p, k[2], k[3], r.r0 * .86f, r.r0 * .74f), .3f); fingers = Us(fingers, f, .25f); }
    d = Us(d, fingers, .9f);
    static const V t0 = at("thumb_01_l"), t1 = at("thumb_02_l"), t2 = at("thumb_03_l"), t3 = t2 + v3(J("thumb_03_l").x) * 2.4f; float th = Us(Us(Taper(p, t0, t1, 1.55f, 1.2f), Taper(p, t1, t2, 1.2f, 1.02f), .4f), Taper(p, t2, t3, 1.05f, .86f), .3f); return Us(d, th, 1.0f);
}
static float legf(V p) {  // left leg and foot
    static const V T = unit(KN - HI), C = unit(AN - KN); static const Oval quad = oval(mix(HI, KN, .42f) + V(.6f, 2.6f, 0), T, V(1, 0, 0), V(7.2f, 6.4f, 17)), ham = oval(mix(HI, KN, .45f) + V(-.4f, -3.2f, 0), T, V(1, 0, 0), V(6.6f, 5.8f, 16)), calf = oval(mix(KN, AN, .27f) + V(.2f, -3.0f, 0), C, V(1, 0, 0), V(5.0f, 4.7f, 10.5f));
    float d = Us(Taper(p, HI + V(0, 0, 2), KN, 8.4f, 5.5f), quad(p), 4); d = Us(d, ham(p), 4); d = Us(d, Ell(p - KN - V(0, 1.4f, 0), V(5.2f, 5.1f, 6.2f)), 3); d = Us(d, Taper(p, KN, AN, 4.9f, 3.35f), 3); d = Us(d, calf(p), 3);
    d = Us(d, Ell(p - V(14.0f, -5.4f, 4.4f), V(3.4f, 4.2f, 4.4f)), 2.5f); d = Us(d, Taper(p, V(14, -1, 6.4f), V(14.7f, 12.5f, 3.1f), 3.6f, 2.8f), 3); d = Us(d, Ell(p - V(14.7f, 13, 2.6f), V(4.7f, 6.5f, 2.6f)), 2.5f); return max(d, .15f - p.z);
}
static float one(float (*f)(V), V p) { return f(V(std::fabs(p.x), p.y, p.z)); }
static float bodyf(V p) { float d = Us(trunk(p), one(armf, p), 4.5f); return Us(d, one(legf, p), 4); }

// ------------------------------------------------------------------------------------------------ which bone carries what
typedef vector<std::pair<int, float>> Load;
static int id(const string& n) { auto& a = Own::joints(); for (size_t i = 0; i < a.size(); i++) if (a[i].name == n) return int(i); return 0; }
// Along a chain every bone rules its own stretch and shares with its neighbour around the joint between them.
static void chain(Load& o, const vector<int>& b, const vector<float>& s, float t, float soft, float w) {
    for (size_t i = 0; i < b.size(); i++) { float a = i ? ease(s[i] - soft, s[i] + soft, t) : 1.f, z = i + 1 < b.size() ? 1 - ease(s[i + 1] - soft, s[i + 1] + soft, t) : 1.f; float k = a * z; if (k > .001f) o.push_back({b[i], k * w}); }
}
static Load carry(V p) {
    bool R = p.x < 0; V q(std::fabs(p.x), p.y, p.z); const string e = R ? "_r" : "_l"; float t = trunk(q), a = min(armf(q), handf(q)), l = legf(q); float A = ease(-3.2f, 3.2f, t - a), L = q.z < 104 ? ease(-3.4f, 3.4f, t - l) * ease(101, 90, q.z) : 0.f; if (q.z < 82) L = 1; if (q.x > 24) A = 1, L = 0; float T = max(0.f, 1 - A - L); Load o;
    static const vector<int> back = {id("pelvis"), id("spine_01"), id("spine_02"), id("spine_03"), id("spine_04"), id("spine_05"), id("neck_01"), id("neck_02"), id("head")}; static const vector<float> bz = {97, 101, 108, 116, 125, 138, 152, 158, 163.5f};
    if (T > .001f) chain(o, back, bz, q.z, 3.2f, T);
    if (A > .001f) {
        float u = dot(q - SH, UA), f = dot(q - EL, FA), U_ = len(EL - SH), F_ = len(WR - EL); float bend = ease(-3.2f, 3.2f, dot(q - EL, unit(UA + FA))), hand = ease(F_ - 2.0f, F_ + 1.8f, f) * bend;
        float up = 1 - bend, fo = bend * (1 - hand); if (up > .001f) chain(o, {id("clavicle" + e), id("upperarm" + e), id("upperarm_twist_01" + e), id("upperarm_twist_02" + e)}, {0, -1.5f, U_ * .28f, U_ * .60f}, u, 3.0f, A * up); if (fo > .001f) chain(o, {id("lowerarm" + e), id("lowerarm_twist_02" + e), id("lowerarm_twist_01" + e)}, {0, F_ * .30f, F_ * .66f}, f, 3.4f, A * fo);
        if (hand > .001f) {
            float best = 1e9f, second = 1e9f; int bi = 0; V tipDir; static const char* N[5] = {"index", "middle", "ring", "pinky", "thumb"}; static vector<array<V, 4>> K; static bool made = false;
#pragma omp critical(own_carry)
            if (!made) { for (auto n : N) { string s = n; V x = at(s + "_01_l"), y = at(s + "_02_l"), z = at(s + "_03_l"); K.push_back({x, y, z, z + v3(J(s + "_03_l").x) * 2.4f}); } made = true; }
            for (int i = 0; i < 5; i++) { float d = min(Cap(q, K[i][0], K[i][1], .9f), min(Cap(q, K[i][1], K[i][2], .85f), Cap(q, K[i][2], K[i][3], .8f))); if (d < best) { second = best; best = d; bi = i; } else second = min(second, d); }
            string n = N[bi]; float s1 = dot(q - K[bi][0], unit(K[bi][1] - K[bi][0])), s2 = dot(q - K[bi][1], unit(K[bi][2] - K[bi][1])), s3 = dot(q - K[bi][2], unit(K[bi][3] - K[bi][2])); float j1 = ease(-.9f, .9f, s1), j2 = ease(-.6f, .6f, s2) * j1, j3 = ease(-.5f, .5f, s3) * j2; if (best > 1.6f) j1 = j2 = j3 = 0; (void)second; (void)tipDir;
            float w = A * hand; o.push_back({id("hand" + e), w * (1 - j1)}); o.push_back({id(n + "_01" + e), w * (j1 - j2)}); o.push_back({id(n + "_02" + e), w * (j2 - j3)}); o.push_back({id(n + "_03" + e), w * j3});
        }
    }
    if (L > .001f) {
        float h = dot(q - HI, unit(KN - HI)), H = len(KN - HI), c = dot(q - KN, unit(AN - KN)), C = len(AN - KN), bend = ease(-3.6f, 3.6f, dot(q - KN, unit(unit(KN - HI) + unit(AN - KN)))), foot = ease(11.5f, 6.5f, q.z), toe = ease(8.5f, 12.5f, q.y);
        if (bend < .999f) chain(o, {id("thigh" + e), id("thigh_twist_01" + e), id("thigh_twist_02" + e)}, {0, H * .33f, H * .66f}, h, 5, L * (1 - bend)); if (bend > .001f) { float k = L * bend; if (foot < .999f) chain(o, {id("calf" + e), id("calf_twist_02" + e), id("calf_twist_01" + e)}, {0, C * .33f, C * .70f}, c, 4, k * (1 - foot)); o.push_back({id("foot" + e), k * foot * (1 - toe)}); o.push_back({id("ball" + e), k * foot * toe}); }
    }
    std::map<int, float> sum; for (auto& x : o) if (x.second > .002f) sum[x.first] += x.second; Load r(sum.begin(), sum.end()); std::sort(r.begin(), r.end(), [](auto& x, auto& y) { return x.second > y.second; }); if (r.size() > 8) r.resize(8); float s = 0; for (auto& x : r) s += x.second; for (auto& x : r) x.second /= s; return r;
}
static void quat(const Own::Joint& j, float q[4]) {
    double m[3][3] = {{j.x.x, j.y.x, j.z.x}, {j.x.y, j.y.y, j.z.y}, {j.x.z, j.y.z, j.z.z}}, t = m[0][0] + m[1][1] + m[2][2], x, y, z, w;
    if (t > 0) { double s = std::sqrt(t + 1) * 2; w = s / 4; x = (m[2][1] - m[1][2]) / s; y = (m[0][2] - m[2][0]) / s; z = (m[1][0] - m[0][1]) / s; } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) { double s = std::sqrt(1 + m[0][0] - m[1][1] - m[2][2]) * 2; w = (m[2][1] - m[1][2]) / s; x = s / 4; y = (m[0][1] + m[1][0]) / s; z = (m[0][2] + m[2][0]) / s; }
    else if (m[1][1] > m[2][2]) { double s = std::sqrt(1 + m[1][1] - m[0][0] - m[2][2]) * 2; w = (m[0][2] - m[2][0]) / s; x = (m[0][1] + m[1][0]) / s; y = s / 4; z = (m[1][2] + m[2][1]) / s; } else { double s = std::sqrt(1 + m[2][2] - m[0][0] - m[1][1]) * 2; w = (m[1][0] - m[0][1]) / s; x = (m[0][2] + m[2][0]) / s; y = (m[1][2] + m[2][1]) / s; z = s / 4; }
    q[0] = float(x); q[1] = float(y); q[2] = float(z); q[3] = float(w);
}
int main() {
    double t0 = omp_get_wtime(); SH = at("upperarm_l"); EL = at("lowerarm_l"); WR = at("hand_l"); HI = at("thigh_l"); KN = at("calf_l"); AN = at("foot_l"); UA = unit(EL - SH); FA = unit(WR - EL); OUT_ = V(.66f, .11f, .75f); OUT_ = unit(OUT_ - FA * dot(OUT_, FA)); SIDE = cross(OUT_, FA); if (dot(SIDE, at("thumb_02_l") - WR) < 0) SIDE = -SIDE;
    handf(V(50, 0, 100)); armf(V(50, 0, 100)); legf(V(10, 0, 50)); carry(V(58, 8, 104));
    // The clothes hug a closed skin without a head; weights and hands come from the full person.
    Fn whole = [](V p) { return Us(bodyf(p), one(handf, p), 1.2f); };
    Mesh core = carve([&](V p) { return max(whole(p), p.z - 160.5f); }, V(-75, -26, -2), V(75, 26, 164), .5f, 1.6f); core.face_normals();
    Mesh skin = carve([&](V p) { return min(bodyf(p), skullf(p)); }, V(-60, -26, -2), V(60, 26, 188), .55f, 1.6f), left = carve([&](V p) { return max(Us(armf(p), handf(p), 1.2f), 18.5f - dot(p - EL, FA)); }, V(42, -12, 82), V(76, 34, 124), .17f, 1.5f), right = flip_x(left);
    { Mesh k; for (auto& f : skin.t) { bool keep = true; for (int i : f) { V q = skin.p[i]; q.x = std::fabs(q.x); keep &= q.x < 40 || dot(q - EL, FA) < 20.5f; } if (keep) k.t.push_back(f); } k.p = skin.p; k.n = skin.n; k.tidy(); skin = k; } skin.add(left); skin.add(right); skin.face_normals();
    auto& B = Own::joints(); std::filesystem::create_directories("Saved/Crew"); FILE* f = fopen("Saved/Crew/manny.body", "wb"); int h[4] = {int(skin.p.size()), int(skin.t.size()), int(B.size()), 1}; fwrite(h, 4, 4, f);
    for (auto& b : B) { char n[32] = {}; strncpy(n, b.name.c_str(), 31); fwrite(n, 1, 32, f); fwrite(&b.up, 4, 1, f); float q[10] = {float(b.p.x), float(b.p.y), float(b.p.z), 0, 0, 0, 1, 1, 1, 1}; quat(b, q + 3); fwrite(q, 4, 10, f); }
    vector<array<int, 8>> bi(skin.p.size()); vector<array<float, 8>> bw(skin.p.size());
#pragma omp parallel for schedule(dynamic, 256)
    for (int i = 0; i < int(skin.p.size()); i++) { bi[i] = {}; bw[i] = {}; Load l = carry(skin.p[i]); for (size_t k = 0; k < l.size(); k++) { bi[i][k] = l[k].first; bw[i][k] = l[k].second; } }
    for (size_t i = 0; i < skin.p.size(); i++) { fwrite(&skin.p[i], 4, 3, f); fwrite(&bi[i], 4, 8, f); fwrite(&bw[i], 4, 8, f); } int none = 0; float uv[6] = {}; for (auto& t : skin.t) { fwrite(&t, 4, 3, f); fwrite(&none, 4, 1, f); fwrite(uv, 4, 6, f); } fclose(f);
    f = fopen("Saved/Crew/core.bin", "wb"); int c[2] = {int(core.p.size()), int(core.t.size())}; fwrite(c, 4, 2, f); for (size_t i = 0; i < core.p.size(); i++) { fwrite(&core.p[i], 4, 3, f); fwrite(&core.n[i], 4, 3, f); } fwrite(core.t.data(), 12, core.t.size(), f); fclose(f);
    printf("own body: skin %zu/%zu, core %zu/%zu  %.1fs\n", skin.p.size(), skin.t.size(), core.p.size(), core.t.size(), omp_get_wtime() - t0);
    // A picture: the skin tinted by its strongest bone, so that a wrong weight can be seen.
    Model M; vector<Paint> ink; for (size_t i = 0; i < B.size(); i++) ink.push_back({V(.25f + .5f * Hash(int(i), 1, 2), .25f + .5f * Hash(int(i), 3, 4), .25f + .5f * Hash(int(i), 5, 6)), .6f}); for (size_t i = 0; i < skin.p.size(); i++) { Vert x; x.p = skin.p[i]; x.n = skin.n[i]; M.v.push_back(x); } for (auto& t : skin.t) M.t.push_back({t[0], t[1], t[2], bi[t[0]][0]});
    vector<Shot> sh = {{0, 4, V(0, 0, 93), 196}, {90, 4, V(0, 0, 93), 196}, {180, 4, V(0, 0, 93), 196}, {-40, 25, WR + FA * 7, 34}}; picture(M, ink, sh, 480, 640, 4, "Saved/Atelier/own_body.ppm"); printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
