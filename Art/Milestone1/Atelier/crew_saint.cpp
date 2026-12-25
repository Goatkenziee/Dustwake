// The saint in the entrance hall of the hospital: a marble woman who listens, one hand behind her ear, a small organ in her arm,
// and the dust sheet that somebody threw over her and tied round her neck, her waist and her knees.
//   forge.sh crew_saint        writes Saved/Kit/saint.cloth, which Art/World/Kit/h_rooms.cpp stands on its plinth
// Every body here is the free body of person.py; what one sees is only cloth, simulated over it.
#include "forge.inl"
using namespace forge;
#include "crew.inl"

static void aim_(const Person& P, Stance& s, const char* bone, const char* child, V to) {               // turns a bone so that the next joint lies in the direction of `to`
    int b = P.id(bone), c = P.id(child); V a = unit(s.f[c].t - s.f[b].t), d = unit(to - s.f[b].t), x = cross(a, d); float l = len(x); if (l < 1e-4f) return; P.bow(s, b, x / l, std::atan2(l, dot(a, d)) * 180 / PI);
}
static void arm(const Person& P, Stance& s, const string& e, V wrist, V pole) {                          // two bones to a wrist, the elbow towards the pole
    int a = P.id(("upperarm" + e).c_str()), b = P.id(("lowerarm" + e).c_str()), c = P.id(("hand" + e).c_str()); V S = s.f[a].t; float u = len(s.f[b].t - S), l = len(s.f[c].t - s.f[b].t); V d = wrist - S; float g = min(len(d), (u + l) * .995f); d = unit(d);
    float x = (u * u - l * l + g * g) / (2 * g), h = std::sqrt(max(0.f, u * u - x * x)); V up = pole - S; up = unit(up - d * dot(up, d)); aim_(P, s, ("upperarm" + e).c_str(), ("lowerarm" + e).c_str(), S + d * x + up * h); aim_(P, s, ("lowerarm" + e).c_str(), ("hand" + e).c_str(), wrist);
}

int main(int argc, char** argv) {
    host::polite(); double t0 = omp_get_wtime(); Person P; if (!P.load("Saved/Crew/person.body")) { printf("Saved/Crew/person.body is missing: python Art/Milestone1/person.py\n"); return 1; }
    Stance s = P.rest; const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
    // She stands on her right leg and leans a little to where the sound comes from: her left.
    P.bow(s, P.id("spine_02"), Y, 5); P.bow(s, P.id("spine_04"), Y, 4); P.bow(s, P.id("spine_04"), X, -4); P.bow(s, P.id("thigh_l"), X, 13); P.bow(s, P.id("calf_l"), X, -24);
    P.bow(s, P.id("neck_01"), X, -9); P.bow(s, P.id("neck_01"), Y, 8); P.bow(s, P.id("head"), X, -9); P.bow(s, P.id("head"), Z, 14); P.bow(s, P.id("head"), Y, 5);
    V head = s.f[P.id("head")].t; P.bow(s, P.id("clavicle_l"), Y, -12); arm(P, s, "_l", head + V(15.5f, -3.5f, 0), head + V(48, 10, -6)); aim_(P, s, "hand_l", "middle_01_l", head + V(10, 3.5f, 9)); arm(P, s, "_r", V(-13, 25, 117), V(-46, -10, 104)); aim_(P, s, "hand_r", "middle_01_r", V(4, 33, 117)); P.refresh(s);
    Mesh body = P.posed(s); V lo(1e9f), hi(-1e9f); for (V p : body.p) lo = mn(lo, p), hi = mx(hi, p); printf("body %.0f %.0f %.0f to %.0f %.0f %.0f\n", lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    Field skin; skin.wrap(body, 1.f, 9, 1.4f, lo - V(9), hi + V(9)); printf("skin %.1fs\n", omp_get_wtime() - t0); fflush(stdout);
    V foot = (s.f[P.id("foot_l")].t + s.f[P.id("foot_r")].t) * .5f, organ(-15, 31, 119);
    auto solid = [&](V p) {
        float d = skin(p);
        // her gown, down to the plinth, in heavy folds
        { V q = p - V(foot.x * .5f, 1, 0); float z = p.z, t = sat((104 - z) / 100), a = std::atan2(q.y, q.x), r = mix(17.f, 30.f, std::pow(t, .8f)) + 2.1f * t * std::cos(a * 9 + 1.3f * std::sin(a * 2)); float g = (std::sqrt(q.x * q.x + q.y * q.y * 1.25f) - r) * .8f; d = min(d, max(max(g, z - 106), -z)); }
        // the organ: a chest with nine pipes, the highest at her shoulder
        { V q = p - organ; d = min(d, Box(q, V(18, 8, 7), .8f)); for (int i = 0; i < 9; i++) { V c(-15 + i * 3.7f, 0, 7); float h = 41 - i * 3.6f; V o = q - c; float r = std::sqrt(o.x * o.x + o.y * o.y) - 1.75f; d = min(d, max(r, max(-o.z, o.z - h))); } }
        return d;
    };
    // The plinth she stands on: its top is at 0, 47 to every side.
    auto all = [&](V p) { float d = solid(p); V q(std::fabs(p.x) - 53, std::fabs(p.y) - 53, std::fabs(p.z + 6) - 6); V o(max(q.x, 0.f), max(q.y, 0.f), max(q.z, 0.f)); d = min(d, len(o) + min(max(q.x, max(q.y, q.z)), 0.f)); V e(std::fabs(p.x) - 47, std::fabs(p.y) - 47, 0); d = min(d, max(max(e.x, e.y), p.z)); return min(d, p.z + 100); };
    // The sheet: 5 by 5 metres, finest where it will lie on her face.
    int H = 92; for (int i = 1; i < argc; i++) if (string(argv[i]).rfind("half=", 0) == 0) H = atoi(argv[i] + 5); const float side = 250, fine = 1.15f; float grow; { float a = 1.0001f, b = 1.2f; for (int k = 0; k < 60; k++) { float m = (a + b) / 2, l = 0, c = fine; for (int i = 0; i < H; i++) l += c, c *= m; (l < side ? a : b) = m; } grow = (a + b) / 2; }
    vector<float> at(2 * H + 1); { float l = 0, c = fine; for (int i = 0; i <= H; i++) { at[H + i] = l; at[H - i] = -l; l += c; c *= grow; } } int N = 2 * H + 1;
    V top = head + V(0, 2, 16); Cloth c;
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { V r(at[i], at[j] + 13, 0); float l = std::sqrt(r.x * r.x + r.y * r.y); c.ref.push_back(r); float k = l < 1 ? 1.f : (.55f + 34 / (l + 76)); c.x.push_back(V(top.x + r.x * k, top.y + r.y * k, top.z + 9 - .52f * l + 5 * Noise(V(r.x * .02f, r.y * .02f, 4)))); }
    for (int j = 0; j + 1 < N; j++) for (int i = 0; i + 1 < N; i++) { int a = j * N + i, b = a + 1, d = a + N, e = d + 1; if ((i + j) & 1) c.t.push_back({a, b, e}), c.t.push_back({a, e, d}); else c.t.push_back({a, b, d}), c.t.push_back({b, e, d}); }
    c.solid = all; c.solid_n = [&](V p) { return Grad(all, p, .25f); }; c.rule.thick = .45f; c.rule.bend = .06f; c.rule.self_r = 1.3f; c.rule.iters = 18; c.rule.steps = 230; c.wire([](V, V d) { return len(d); }); c.run(); printf("fallen %.1fs\n", omp_get_wtime() - t0); fflush(stdout);
    // Then somebody came with a rope. Where it goes round, the cloth comes in; over the face it draws tight.
    V neck = (s.f[P.id("neck_01")].t * .4f + s.f[P.id("neck_02")].t * .6f); struct Rope { V o; float in, high, last; }; vector<Rope> ropes = {{neck + V(0, .5f, 1.5f), 8.2f, 2.6f, 0}, {V(1, 3, 96), 24, 3.2f, 0}, {V(1, 3, 44), 29, 3.2f, 0}};
    vector<float> tight(c.x.size(), 1e9f); vector<int> of(c.x.size(), -1);
    for (size_t i = 0; i < c.x.size(); i++) { V p = c.x[i]; for (size_t k = 0; k < ropes.size(); k++) if (std::fabs(p.z - ropes[k].o.z) < ropes[k].high && len(V(p.x - ropes[k].o.x, p.y - ropes[k].o.y, 0)) < (k ? 95 : 70)) of[i] = int(k); }
    V nose; { float best = -1e9f; for (V p : body.p) if (p.z > head.z - 4 && p.z < head.z + 8) { float a = p.y - std::fabs(p.x - head.x) * .4f; if (a > best) best = a, nose = p; } } printf("nose %.1f %.1f %.1f\n", nose.x, nose.y, nose.z);
    for (size_t i = 0; i < c.x.size(); i++) { float d = len(c.x[i] - nose - V(0, -3, 1)); if (d < 15) tight[i] = mix(.75f, 6.f, ease(8, 15, d)); }
    vector<V> x = c.x; const int R = 5; for (int round = 0; round < R; round++) {
        Cloth k; k.x = x; k.ref = c.ref; k.t = c.t; k.solid = c.solid; k.solid_n = c.solid_n; k.rule = c.rule; k.rule.steps = round + 1 < R ? 34 : 80; k.rule.self_r = 1.1f; k.pin = x; k.hold.assign(x.size(), 0);
        float g = min(1.f, (round + 1.f) / (R - 1)); for (size_t i = 0; i < x.size(); i++) if (of[i] >= 0) { auto& r = ropes[of[i]]; V p = x[i] - r.o; float q = std::sqrt(p.x * p.x + p.y * p.y), now = mix(max(q, r.in), r.in + min(max(q - r.in, 0.f) * .10f, 2.6f), g); if (q > now) { float m = now / q; k.pin[i] = V(r.o.x + p.x * m, r.o.y + p.y * m, mix(x[i].z, r.o.z, .3f * g)); k.hold[i] = .85f; } }
        k.press = [&, g](int i) { return tight[i] < 1e8f ? mix(9.f, tight[i], g) : 1e9f; }; k.wire([](V, V d) { return len(d); }); k.run(); x = k.x; printf("rope %d %.1fs\n", round, omp_get_wtime() - t0); fflush(stdout);
    }
    vector<V> ref = c.ref; vector<Tri> t = c.t; loop(t, {&x, &ref}); vector<V> px = x, pr = ref;
    FILE* o = fopen("Saved/Kit/saint.cloth", "wb"); int h[4] = {0x484C4353, int(px.size()), int(t.size()), int(ropes.size())}; fwrite(h, 4, 4, o); for (size_t i = 0; i < px.size(); i++) { float v[5] = {px[i].x, px[i].y, px[i].z, pr[i].x, pr[i].y}; fwrite(v, 4, 5, o); } for (auto& q : t) fwrite(&q, 4, 3, o); for (auto& r : ropes) { float v[4] = {r.o.x, r.o.y, r.o.z, r.in}; fwrite(v, 4, 4, o); } fclose(o);
    printf("saint.cloth: %zu points, %zu triangles, %.1fs\n", px.size(), t.size(), omp_get_wtime() - t0); return 0;
}
