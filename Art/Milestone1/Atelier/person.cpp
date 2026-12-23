// Looks at the body that person.py fitted to the skeleton: tinted by its strongest bone, so that a wrong weight can be seen, with the joints as small balls.
//   build.sh person        reads Saved/Crew/person.body, writes Saved/Atelier/person.ppm and person_hand.ppm
#include "atelier.h"
int main() {
    Body B; if (!B.load("Saved/Crew/person.body")) return 1; Model M; vector<Paint> ink; vector<V> n(B.m.p.size());
    float vol = 0; for (auto& t : B.m.t) { V a = B.m.p[t[0]], b = B.m.p[t[1]], c = B.m.p[t[2]], f = cross(b - a, c - a); vol += dot(a, cross(b, c)) / 6000; for (int k : t) n[k] = n[k] + f; }
    for (size_t i = 0; i < B.bones.size(); i++) ink.push_back({V(.30f + .35f * Hash(int(i), 1, 2), .30f + .35f * Hash(int(i), 3, 4), .30f + .35f * Hash(int(i), 5, 6)), .6f}); ink.push_back({V(1, .15f, .1f), .4f});
    float s = vol > 0 ? 1.f : -1.f; for (size_t i = 0; i < n.size(); i++) { Vert x; x.p = B.m.p[i]; x.n = unit(n[i] * s); M.v.push_back(x); } for (auto& t : B.m.t) M.t.push_back({t[0], t[1], t[2], B.bi[t[0]][0]}); Model J = M;
    for (auto& b : B.bones) if (!strncmp(b.name, "ik", 2) || !strcmp(b.name, "root")) continue; else for (int a = 0; a < 8; a++) for (int c = 0; c < 4; c++) { int base = int(J.v.size()); for (int k = 0; k < 4; k++) { float u = (a + (k == 1 || k == 2)) * PI / 4, v = (c + (k > 1)) * PI / 4 - PI / 2; Vert x; x.n = V(std::cos(u) * std::cos(v), std::sin(u) * std::cos(v), std::sin(v)); x.p = b.p + x.n * .28f; J.v.push_back(x); } J.t.push_back({base, base + 1, base + 2, int(ink.size()) - 1}); J.t.push_back({base, base + 2, base + 3, int(ink.size()) - 1}); }
    printf("%zu points, %.1f litres\n", M.v.size(), vol);
    V h = B.at("hand_l"), m = B.at("middle_01_l"); vector<Shot> sh = {{0, 4, V(0, 0, 91), 188}, {90, 4, V(0, 0, 91), 188}, {180, 4, V(0, 0, 91), 188}, {-35, 12, V(0, 0, 160), 46}}; picture(M, ink, sh, 480, 700, 4, "Saved/Atelier/person.ppm");
    sh = {{-90, 10, mix(h, m, .9f), 27}, {90, 10, mix(h, m, .9f), 27}, {0, 10, mix(h, m, .9f), 27}, {180, 40, mix(h, m, .9f), 27}}; picture(M, ink, sh, 520, 560, 4, "Saved/Atelier/person_hand.ppm"); return 0;
}
