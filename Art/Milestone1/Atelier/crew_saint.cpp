// The saint in the entrance hall of the hospital: a marble woman who listens, her head on one side, one hand where the voice begins,
// a small organ in the other arm, and the dust sheet that somebody threw over her and tied round her throat, her waist and her knees.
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
    P.bow(s, P.id("neck_01"), X, -6); P.bow(s, P.id("neck_01"), Y, 8); P.bow(s, P.id("head"), X, -5); P.bow(s, P.id("head"), Z, 14); P.bow(s, P.id("head"), Y, 5);
    V head = s.f[P.id("head")].t; arm(P, s, "_l", V(13, 19, 133), V(60, 0, 112)); aim_(P, s, "hand_l", "middle_01_l", V(1, 20, 141)); arm(P, s, "_r", V(-14, 25, 110), V(-52, -8, 100)); aim_(P, s, "hand_r", "middle_01_r", V(4, 32, 109)); P.refresh(s);
    Mesh body = P.posed(s); V lo(1e9f), hi(-1e9f); for (V p : body.p) lo = mn(lo, p), hi = mx(hi, p); printf("body %.0f %.0f %.0f to %.0f %.0f %.0f\n", lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    Field skin, fine_; skin.wrap(body, 1.f, 9, 1.4f, lo - V(9), hi + V(9)); const V fa = head + V(-16, -16, -10), fb = head + V(16, 20, 18); fine_.wrap(body, .32f, 3, 1.4f, fa, fb); printf("skin %.1fs\n", omp_get_wtime() - t0); fflush(stdout);

    printf("in the head %.1f, in the chest %.1f, far away %.1f\n", skin(head + V(0, 1, 6)), skin(V(0, 0, 130)), skin(V(90, 0, 130)));
    V foot = (s.f[P.id("foot_l")].t + s.f[P.id("foot_r")].t) * .5f, organ(-21, 26, 112);
    auto solid = [&](V p) {
        float d = skin(p); if (d < 2.2f && d > -1.6f && p.x > fa.x + 1 && p.y > fa.y + 1 && p.z > fa.z + 1 && p.x < fb.x - 1 && p.y < fb.y - 1 && p.z < fb.z - 1) d = fine_(p);   // her face, finer than the rest
        // her gown, down to the plinth, in heavy folds
        { V q = p - V(foot.x * .5f, 1, 0); float z = p.z, t = sat((104 - z) / 100), a = std::atan2(q.y, q.x), r = mix(17.f, 30.f, std::pow(t, .8f)) + 2.1f * t * std::cos(a * 9 + 1.3f * std::sin(a * 2)); float g = (std::sqrt(q.x * q.x + q.y * q.y * 1.25f) - r) * .8f; d = min(d, max(max(g, z - 106), -z)); }
        // the organ: a chest with six pipes, the highest beside her throat
        { V q = p - organ; d = min(d, Box(q, V(18, 8, 7), .8f)); for (int i = 0; i < 6; i++) { V c(14 - i * 5.6f, 0, 7); float h = 29 - i * 4.6f; V o = q - c; float r = std::sqrt(o.x * o.x + o.y * o.y) - 1.9f; d = min(d, max(r, max(-o.z, o.z - h))); } }
        return d;
    };
    // The plinth she stands on: its top is at 0, 47 to every side.
    auto all = [&](V p) { float d = solid(p); V q(std::fabs(p.x) - 53, std::fabs(p.y) - 53, std::fabs(p.z + 6) - 6); V o(max(q.x, 0.f), max(q.y, 0.f), max(q.z, 0.f)); d = min(d, len(o) + min(max(q.x, max(q.y, q.z)), 0.f)); V e(std::fabs(p.x) - 47, std::fabs(p.y) - 47, 0); d = min(d, max(max(e.x, e.y), p.z)); d = min(d, max(max(e.x - 7, e.y - 7), p.z + 86)); d = min(d, max(max(e.x - 12, e.y - 12), p.z + 86)); return min(d, p.z + 100); };
    // The sheet: 5 by 5 metres, finest where it will lie on her face.
    int H = 100; for (int i = 1; i < argc; i++) if (string(argv[i]).rfind("half=", 0) == 0) H = atoi(argv[i] + 5); const float side = 250, fine = .95f; float grow; { float a = 1.0001f, b = 1.2f; for (int k = 0; k < 60; k++) { float m = (a + b) / 2, l = 0, c = fine; for (int i = 0; i < H; i++) l += c, c *= m; (l < side ? a : b) = m; } grow = (a + b) / 2; }
    vector<float> at(2 * H + 1); { float l = 0, c = fine; for (int i = 0; i <= H; i++) { at[H + i] = l; at[H - i] = -l; l += c; c *= grow; } } int N = 2 * H + 1;
    V top(0, 0, -1e9f); for (V p : body.p) if (p.z > top.z) top = p; Cloth c;
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { V r(at[i], at[j] + 13, 0); float l = std::sqrt(r.x * r.x + r.y * r.y); c.ref.push_back(r); float k = l < 1 ? 1.f : min(1.f, 104 * (1 - std::exp(-l / 104)) / l); V q(top.x + r.x * k, top.y + r.y * k, top.z + .5f - (l < 9 ? l * l / 24 : 3.375f) - .20f * max(0.f, l - 9) + 5 * Noise(V(r.x * .02f, r.y * .02f, 4)) * sat(l * .03f)); if (l < 9) { q.z = top.z + 3; for (int n = 0; n < 16; n++) q.z -= solid(q) - .5f; } c.x.push_back(q); c.hold.push_back(l < 5 ? 1.f : l < 9 ? .3f : 0.f); }   // it lies on her crown and does not slip
    for (int j = 0; j + 1 < N; j++) for (int i = 0; i + 1 < N; i++) { int a = j * N + i, b = a + 1, d = a + N, e = d + 1; if ((i + j) & 1) c.t.push_back({a, b, e}), c.t.push_back({a, e, d}); else c.t.push_back({a, b, d}), c.t.push_back({b, e, d}); }
    c.solid = all; c.solid_n = [&](V p) { return Grad(all, p, .25f); }; c.pin = c.x; c.rule.grip = .30f; c.rule.thick = .45f; c.rule.bend = .06f; c.rule.self_r = 1.3f; c.rule.iters = 18; c.rule.steps = 300; c.wire([](V, V d) { return len(d); }); function<void(int)> watch = [&](int s) { if (s % 23) return; float z = -1e9f; for (V p : c.x) z = max(z, p.z); V m = c.x[c.x.size() / 2]; printf("  step %d highest %.1f, middle %.1f %.1f %.1f, there the body is %.1f away\n", s, z, m.x, m.y, m.z, all(m)); }; c.run(&watch); printf("fallen %.1fs\n", omp_get_wtime() - t0); fflush(stdout);
    // Then somebody came with a rope. Where it goes round, the cloth comes in; over the face it draws tight.
    // The one round her throat lies across the neck, so in front it is lower: level, it would run over her mouth and pull the cloth into the face.
    V n1 = s.f[P.id("neck_01")].t, up = unit(head - n1), neck = n1 * .45f + head * .55f; struct Rope { V o, n; float in, high; V out(V p) const { V q = p - o; return q - n * dot(q, n); } }; vector<Rope> ropes = {{neck - up * 1.6f + V(0, 1.2f, 0), up, 7.6f, 2.2f}, {V(1, 3, 96), Z, 24, 3.2f}, {V(1, 3, 44), Z, 29, 3.2f}};
    printf("neck %.1f %.1f %.1f, leans %.2f %.2f %.2f\n", neck.x, neck.y, neck.z, up.x, up.y, up.z);
    vector<float> tight(c.x.size(), 1e9f); vector<int> of(c.x.size(), -1);
    for (size_t i = 0; i < c.x.size(); i++) { V p = c.x[i]; for (size_t k = 0; k < ropes.size(); k++) if (std::fabs(dot(p - ropes[k].o, ropes[k].n)) < ropes[k].high && len(ropes[k].out(p)) < (k ? 95 : 30)) of[i] = int(k); }
    V nose; { float best = -1e9f; for (V p : body.p) if (p.z > head.z - 4 && p.z < head.z + 8) { float a = p.y - std::fabs(p.x - head.x) * .4f; if (a > best) best = a, nose = p; } } printf("nose %.1f %.1f %.1f\n", nose.x, nose.y, nose.z);
    for (size_t i = 0; i < c.x.size(); i++) { float d = len(c.x[i] - nose - V(0, -3, 1)); if (d < 16) tight[i] = mix(.42f, 6.f, ease(10, 16, d)); }
    vector<V> x = c.x; const int R = 5; for (int round = 0; round < R; round++) {
        Cloth k; k.x = x; k.ref = c.ref; k.t = c.t; k.solid = c.solid; k.solid_n = c.solid_n; k.rule = c.rule; k.rule.steps = round + 1 < R ? 34 : 80; k.rule.self_r = 1.1f; k.pin = x; k.hold = c.hold;
        float g = min(1.f, (round + 1.f) / (R - 1)); for (size_t i = 0; i < x.size(); i++) if (of[i] >= 0) { auto& r = ropes[of[i]]; V p = r.out(x[i]); float q = len(p), now = mix(max(q, r.in), r.in + min(max(q - r.in, 0.f) * .10f, 2.6f), g); if (q > now) { k.pin[i] = r.o + p * (now / q) + r.n * (dot(x[i] - r.o, r.n) * (1 - .3f * g)); k.hold[i] = .85f; } }
        k.least = [&](int i) { return tight[i] < 1 ? .22f : .45f; }; k.press = [&, g](int i) { return tight[i] < 1e8f ? mix(9.f, tight[i], g) : 1e9f; }; k.wire([](V, V d) { return len(d); }); k.run(); x = k.x; printf("rope %d %.1fs\n", round, omp_get_wtime() - t0); fflush(stdout);
    }
    vector<V> ref = c.ref; vector<Tri> t = c.t; loop(t, {&x, &ref}); vector<V> px = x, pr = ref;
    // Cloth that has hung in the damp for years: it clings to brow, nose, lips and chin.
    for (V& p : px) { float w = 1 - ease(9, 13.5f, len(p - nose - V(0, -3, 1))); if (w <= 0) continue; for (int n = 0; n < 3; n++) { float d = all(p), to = d < .16f ? .16f : d > .34f ? .34f + (d - .34f) * .12f : d; if (d < 3) p += Grad(all, p, .16f) * ((to - d) * w); } }
    FILE* o = fopen("Saved/Kit/saint.cloth", "wb"); int h[4] = {0x484C4353, int(px.size()), int(t.size()), int(ropes.size())}; fwrite(h, 4, 4, o); for (size_t i = 0; i < px.size(); i++) { float v[5] = {px[i].x, px[i].y, px[i].z, pr[i].x, pr[i].y}; fwrite(v, 4, 5, o); } for (auto& q : t) fwrite(&q, 4, 3, o); for (auto& r : ropes) { float v[7] = {r.o.x, r.o.y, r.o.z, r.in, r.n.x, r.n.y, r.n.z}; fwrite(v, 4, 7, o); } fclose(o);
    printf("saint.cloth: %zu points, %zu triangles, %.1fs\n", px.size(), t.size(), omp_get_wtime() - t0); return 0;
}
