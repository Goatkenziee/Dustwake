// proof.cpp: one of everything mason.inl can do, to look at after changing it.   kit.sh proof
#include "mason.inl"
int main() {
    polite(4); auto t0 = omp_get_wtime();
    Kit k = finish("proof", [](Kit& k) {
        k.use(PAINT, GREEN).box(V(-60, -40, 0), V(60, 40, 6), .4f); k.use(STEEL).bar(ibeam(20, 10, .7f, 1.1f), V(-50, -25, 16), V(50, -25, 16), .15f);
        k.use(PAINT, RED).prism(rounded(30, 22, 5, 6), 6, 12, .3f, {circle(4, k.sides(24), {-6, 0}), rounded(8, 10, 2, 3, {8, 0})}); k.use(CHROME).tube(bend({V(-40, 20, 6), V(-40, 20, 40), V(0, 20, 40), V(0, 0, 60), V(40, 0, 60)}, 8, k.steps(8)), 1.6f, 14);
        { auto h = k.into(at(40, 20, 6)); k.use(ENAMEL, WHITE).lathe({{8, 0}, {8, 2}, {5, 4}, {4, 12}, {9, 20}, {12, 22}, {12, 23}, {11, 23}, {8, 20.5f}, {0, 18}}, 36, .2f); }
        k.use(STEEL); for (int i = -2; i <= 2; i++) { k.bolt(V(i * 20.f, -36, 6), V(0, 0, 1), 3, 1.3f); k.rivet(V(i * 20.f, -14, 6), V(0, 0, 1), 1.2f); k.screw(V(i * 20.f + 10, -36, 6), V(0, 0, 1), 1.2f); }
        k.weld({V(-50, -19.6f, 6.3f), V(50, -19.6f, 6.3f)}, .5f); k.use(PAINT, CREAM).sweep(channel(6, 3, .6f), {V(-55, 35, 8), V(55, 35, 8), V(55, 35, 50)}, false, .1f); k.use(OAK).box(V(10, 26, 6), V(50, 32, 8.5f), .3f);
        Ring w; for (int i = 0; i <= 40; i++) w.push_back({-56 + i * 1.f, -38 + 1.2f * std::sin(i * .9f)}); k.use(LINEN).sheet(w, 6, 40);
    }, "test piece");
    show(k, "proof", {{35, 24, V(0, 0, 25), 120}, {200, 30, V(0, 0, 25), 120}, {40, 35, V(-6, 0, 10), 46}, {20, 30, V(30, -33, 8), 34}}, 900, 640, 2); printf("%.1fs\n", omp_get_wtime() - t0); return 0;
}
