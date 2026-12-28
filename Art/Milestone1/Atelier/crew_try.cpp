// The fitting room: the bare body in the pose of the game with a finished gun in its hands. For looking only.
//   forge.sh crew_try [gun=timmy] [shot=mine,left,...]
#include "forge.inl"
using namespace forge;
#include "crew.inl"
int main(int argc, char** argv) {
    Forge f("crew_try", argc, argv); Person P; Stance hold; if (!P.load("Saved/Crew/person.body") || !P.stance("Saved/Crew/hold.pose", hold)) return 1;
    int part = f.part("ball"); f.add(part, "ball", V(-1, 199, -1), V(1, 201, 1), .1f, [](V p) { return len(p - V(0, 200, 0)) - .5f; });
    vector<Sleeve> S(2); for (int k = 0; k < 2; k++) { Sleeve& s = S[k]; const char* e = k ? "_l" : "_r"; auto at = [&](const Stance& t, const char* n) { return t.f[P.id((string(n) + e).c_str())].t; }; s.to = {at(hold, "upperarm"), at(hold, "lowerarm"), at(hold, "hand")}; V d = unit(V(k ? .15f : -.15f, .8f, -.6f)); float lu = len(s.to.b - s.to.a), ll = len(s.to.c - s.to.b); s.from = {s.to.a, s.to.a + d * lu, s.to.a + d * (lu + ll)}; printf("upper arm %.1f, forearm %.1f cm\n", lu, ll);
        s.upper = [](float h) { return mix(4.9f, 6.0f, sat(h / 24)); }; s.lower = [](float h) { return h < 7 ? mix(4.9f, 4.5f, sat(h / 7)) : mix(4.5f, 2.95f, sat((h - 7) / 18)); }; s.length = (lu + ll - 7) * 1.19f; s.girth = [](float c) { return c < 5 ? 24.f : mix(27.f, 42.f, ease(5, 40, c)); }; if (k) s.press = [](float h) { return h > 4.5f && h < 20.5f ? mix(5.5f, 4.45f, sat((h - 4.5f) / 16)) : 0.f; }; s.seed = 7 + k; double t0 = omp_get_wtime(); s.run(); s.calm(1); printf("sleeve %d: %.1fs\n", k, omp_get_wtime() - t0); }
    string gun = f.value("gun"); if (gun.empty()) gun = "timmy"; V eye(0, 8, 163), g = hold.gun.t; f.guests = [&](Room& r) { Mesh m = P.limbs(P.posed(hold)); r.guests.push_back({m, V(.42f, .25f, .17f), .5f}); for (auto& s : S) r.guests.push_back({s.finer().mesh(), V(.115f, .105f, .070f), .82f}); return guest(r, gun, hold.gun); };
    f.shots = {{"mine", eye, eye + V(0, 60, 0), 66, true, 1600, 900, 24}, {"left", g + V(70, 30, 6), g + V(0, 16, -2), 44, false, 1200, 900, 24}, {"right", g + V(-70, 10, 10), g + V(0, 8, -2), 44, false, 1200, 900, 24}, {"top", g + V(8, 10, 80), g + V(0, 16, 0), 44, false, 1200, 900, 24}, {"below", g + V(30, 40, -60), g + V(0, 16, 0), 40, false, 1200, 900, 24}, {"front", g + V(30, 90, 10), g + V(0, 14, 0), 40, false, 1200, 900, 24}}; return f.run();
}
