// s_nave.cpp: a stretch of the Nave put together from the finished pieces, to judge them in place. Reads the .kit files, so write the pieces first.
//   kit.sh s_nave [VIEW [WIDTH [SECONDS]]]   views: nave, up, aisle, rack. A picture gets better every time it is run again; "s_nave VIEW 0" starts it afresh.
// x runs along the hall, y across, z up, as in the level.
#include "s_look.inl"
const float NAVE = 350.f / 800, AISLE = 350.f / 3000; const int BAYS = 6;  // of 800 each, one behind the eye

struct Hall : Scene {
    std::map<string, int> known; int missing = 0;
    void place(const string& name, int level, const Pose& p) { string key = name + char('0' + level); auto it = known.find(key); if (it == known.end()) { Kit k; bool ok = fetch(name, level, k); if (!ok) { printf("    no %s\n", name.c_str()); missing++; } it = known.emplace(key, ok ? form(k) : -1).first; } if (it->second >= 0) put(it->second, p); }
    void structure(int bay) {
        const float X = bay * 800.f; const int fine = bay < 2 ? 0 : 1; Dice d(bay + 40); float c = std::cos(std::atan(NAVE)), s = std::sin(std::atan(NAVE)), ca = std::cos(std::atan(AISLE)), sa = std::sin(std::atan(AISLE));
        for (float y : {-1.f, 1.f}) { place(bay % 2 ? "s_column" : "s_column_b", fine, turn(V(X, 800 * y, 0), -90 * y)); place("s_column_wall", 1, turn(V(X, 3800 * y, 0), -90 * y)); place("s_truss_aisle", fine, turn(V(X, 800 * y, 1600), 90 * y)); } place("s_truss_nave", fine, turn(V(X, -800, 1600), 90)); place("s_ridge", fine, at(X, 0, 2075));
        for (float y : {-1.f, 1.f}) {
            auto slope = [&](float co, float si, V p, float up) { return y < 0 ? axes(p + V(0, -si, co) * up, EX, V(0, co, si), V(0, -si, co)) : axes(p + V(800, 0, 0) + V(0, si, co) * up, -EX, V(0, -co, si), V(0, si, co)); }; auto roof = [&]() { return d.odds(.22f) ? "s_roof_b" : "s_roof"; };
            for (float t : {10.f, 200.f, 400.f, 600.f, 859.f}) place("s_purlin", fine, slope(c, s, V(X, y * (800 - t * c), 1725 + t * s), 0)); for (int i = 0; i < 3; i++) place(roof(), fine, slope(c, s, V(X, y * (800 - 200 * i * c), 1725 + 200 * i * s), 18));
            for (int i = 1; i <= 15; i++) { V p(X, y * (800 + 200 * i * ca), 1725 - 200 * i * sa); place("s_purlin", i < 6 ? fine : 1, slope(ca, sa, p, 0)); place(roof(), i < 6 ? fine : 1, slope(ca, sa, p, 18)); }
        }
    }
    void racks(float x0, float x1) {
        int row = 0; for (float y : {-1100.f, 1100.f, -1800.f, 1800.f, -2500.f, 2500.f}) { row++; int n = 0; for (float x = x0; x < x1 - 1; x += 400, n++) {
            Dice d(row * 100 + n); int fine = x < 1300 && row < 3 ? 0 : 1; const char* kinds[] = {"s_rack_bay", "s_rack_bay_c", "s_rack_bay_b"}; int kind = d.odds(.1f) && n ? 2 : d.odds(.5f); place(kinds[kind], fine, at(x, y, 0));
            for (int deck = 0; deck < 6; deck++) for (float s : {-1.f, 1.f}) { if (kind == 2 && deck < 2) continue; float q = d(), z = 30 + 200.f * deck; V p(x + 200, y + s * 62, z); float a = s < 0 ? 0.f : 180.f; string kind_ = q < .33f ? "" : q < .66f ? "_b" : "_c"; if (d.odds(.09f)) continue; if (d.odds(.1f)) { for (int i = -1; i < 2; i++) if (!d.odds(.15f)) place(d.odds(.2f) ? "s_cradle_b" : "s_cradle", fine, turn(p + V(i * 126.f + d(-3, 3), 0, 0), a + d(-2, 2))); continue; } place((fine == 0 && deck < 3 ? "s_shelf" : "s_row") + kind_, fine == 0 ? 0 : x < 2400 ? 0 : 1, turn(p, a)); }
        } place("s_rack_end_" + std::to_string((row + 1) / 2), 0, at(x1, y, 0)); place("s_rack_start_" + std::to_string((row + 1) / 2), 0, turn(V(x0, y, 0), 180)); }
    }
    void shell(float x0, float x1) {  // stand-ins for the parts that others make: floor, walls
        Kit k; k.use(SLOTS, 0, .55f); auto h = ground(x0, -3850, x1, 3850); put(form(h), Pose()); k.use(STONE, 0, .95f); for (float y : {-3850.f, 3850.f}) k.face(V(x0, y, 0), V(x1, y, 0), V(x1, y, 1400), V(x0, y, 1400), true); k.face(V(x1, -3850, 0), V(x1, 3850, 0), V(x1, 3850, 2300), V(x1, -3850, 2300), true); k.face(V(x0, -3850, 0), V(x0, 3850, 0), V(x0, 3850, 2300), V(x0, -3850, 2300), true); put(form(k), Pose());
    }
};

int main(int argc, char** argv) {
    polite(2); double t0 = omp_get_wtime(); string view = argc > 1 ? argv[1] : "nave"; int W = argc > 2 ? atoi(argv[2]) : 1200; float seconds = argc > 3 ? atof(argv[3]) : 40; string raw = "Saved/Kit/s_nave_" + view + ".sum"; if (W == 0) { remove(raw.c_str()); return 0; }
    struct Shot_ { string name; Eye e; float tall, light; }; const Shot_ shots[] = {{"nave", {V(-120, 90, 168), V(3000, -40, 560), 78}, .5625f, 1}, {"up", {V(500, -260, 168), V(1700, 160, 1500), 84}, .75f, 1}, {"aisle", {V(-60, -1450, 168), V(2400, -1450, 420), 74}, 1.2f, 1.3f}, {"rack", {V(560, -600, 168), V(860, -1100, 200), 66}, .7f, 1.2f}}; const Shot_* s = nullptr; for (auto& q : shots) if (q.name == view) s = &q; if (!s) return 1; int H = int(W * s->tall) / 4 * 4;
    Hall h; h.grain = 90; for (int b = -1; b < BAYS; b++) h.structure(b); h.racks(400, 4400); h.shell(-800, BAYS * 800.f); Mood& m = h.mood;
    m.sun = unit(V(.20f, -.16f, .95f)); m.beam = V(12, 14, 17); m.soft = .02f; m.top = V(5.2f, 6.4f, 8.4f); m.side = V(3.6f, 4.4f, 5.6f); m.below = V(.4f, .5f, .6f); m.dust = 5e-5f; m.jars = .62f; m.spill = 7; m.expose = 2.4f * s->light; m.air = V(.92f, .96f, 1.f);
    for (int b = -1; b < BAYS; b++) for (float y : {-1.f, 1.f}) h.windows.push_back({V(b * 800.f, y * 250, 2010), V(800, 0, 0), V(0, -y * 250, 130), m.top * .75f}); h.ready(); printf("    %d kinds, %d placed, %d lamps, %.1fs to load\n", int(h.forms.size()), int(h.items.size()), int(h.lamps.size()), omp_get_wtime() - t0);
    Scene::Sum f; size_t N = size_t(W) * H; int head[3] = {}; if (FILE* q = fopen(raw.c_str(), "rb")) { if (fread(head, 4, 3, q) == 3 && head[0] == W && head[1] == H) { f.light.resize(N); f.base = f.air = f.n = f.light; f.z.resize(N); f.n_ = head[2]; bool ok = true; for (auto* v : {&f.light, &f.base, &f.air, &f.n}) ok &= fread(v->data(), sizeof(V), N, q) == N; ok &= fread(f.z.data(), 4, N, q) == N; if (!ok) f = Scene::Sum(); } fclose(q); }
    h.gather(f, s->e, W, H, seconds, 400); h.save(f, W, H, view == "nave" ? "s_nave" : "s_nave_" + view); if (FILE* q = fopen(raw.c_str(), "wb")) { head[0] = W; head[1] = H; head[2] = f.n_; fwrite(head, 4, 3, q); for (auto* v : {&f.light, &f.base, &f.air, &f.n}) fwrite(v->data(), sizeof(V), N, q); fwrite(f.z.data(), 4, N, q); fclose(q); }
    printf("    %s: %d rays a dot, %.1fs\n", view.c_str(), f.n_, omp_get_wtime() - t0); return 0;
}
