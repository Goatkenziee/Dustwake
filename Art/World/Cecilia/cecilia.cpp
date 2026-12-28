// cecilia.cpp: builds the hospital.   cecilia.sh build | export | look VIEW.. | map | bake | light | faces
#include "../Kit/mason.inl"
#include "surfaces.inl"
#include "shell.inl"
#include "rooms.inl"
#include "plan.inl"
#include "solid.inl"
#include "great.inl"
#include "ways.inl"
#include "dress.inl"
#include "scout.inl"
#include "lamps.inl"
static const vector<View> VIEWS = {{"throat", V(-65.6f, .35f, 1.68f), 1, 1.5f, 78, 1.f}, {"throat_mid", V(-30, -1.2f, 1.68f), 172, 2, 84, 1.f}, {"admissions", V(-92, 1.2f, 1.7f), -3, 9, 88, .7f}, {"north", V(-92, -24.6f, 1.68f), 1, 1, 80, 1.f}, {"south", V(-6.5f, 24.5f, 1.68f), 181, 1, 80, 1.6f}, {"ward2", V(-44, -27.6f, 1.68f), 196, 1, 84, .9f}, {"court", V(-31.5f, -5, 1.68f), 200, 9, 84, .16f}, {"sorting", V(24, 22, 1.7f), 218, 12, 88, .8f}, {"theatre", V(-52.2f, 6, 1.68f), 90, 12, 92, 1.f}, {"theatre_up", V(-52.2f, 19.4f, 6.5f), -90, -18, 92, 1.f}, {"stairs", V(-10.2f, 27.4f, 1.68f), 100, 10, 88, 1.f}, {"nave", V(27, 0, 1.7f), 0, 7, 84, .8f}, {"ward3", V(-20, -27.4f, 1.68f), 200, 4, 84, .9f}, {"gallery", V(-91.5f, -10.6f, 6.5f), 28, -6, 88, .7f}, {"boiler", V(-17.5f, 28, 1.7f), 145, 10, 88, .8f},
    {"bay", V(-104.2f, 7.6f, 1.7f), -34, 6, 86, .2f}, {"rope", V(-48.6f, -21.4f, 1.7f), 137, 11, 84, .16f}, {"records", V(-42.8f, 13.1f, 1.68f), 38, 2, 86, 1.f}, {"nursery", V(-31.2f, -32, 6.48f), 180, -3, 84, 1.f}, {"quiet", V(-81.2f, 27.6f, 6.48f), 138, -4, 86, 1.f},
    {"chapel", V(-54.2f, 48.7f, 7.65f), 0, 9, 84, .7f}, {"terrace", V(-43.6f, 28.4f, 7.65f), 146, 2, 84, .16f}, {"hoist", V(-37.6f, 30.2f, 1.7f), 54, 14, 88, .9f}, {"boilers", V(-29.6f, 36.0f, 1.7f), -26, 12, 88, .9f}, {"coal", V(9.5f, 40.4f, 1.7f), -112, 9, 84, .16f}, {"pater", V(90.6f, 28.2f, 1.7f), 37, 15, 84, .9f},
    {"goods", V(89.6f, -23.8f, 1.7f), -45, 11, 84, .9f}, {"dock", V(87.6f, -39.8f, 1.7f), 183, 3, 84, .5f}, {"lodge", V(-72.8f, 20.2f, 1.7f), -40, -14, 84, 1.f}, {"stackhatch", V(34.2f, 30.6f, 1.7f), 133, -10, 84, .9f}, {"cell7", V(-70.0f, -27.2f, 6.48f), -110, -4, 92, 1.f}, {"ramp", V(54.0f, 35.2f, 1.6f), 6, 3, 78, 1.f}};
#include "export.inl"
#include "marks.inl"
#include "bake.inl"
int main(int argc, char** argv) {
    polite(getenv("THREADS") ? atoi(getenv("THREADS")) : 3); double t0 = omp_get_wtime(); string what = argc > 1 ? argv[1] : "build"; lay_out(); int n = int(rooms.size()); vector<Shell> shells; for (int i = 0; i < n; i++) shells.emplace_back("", 1.f);
#pragma omp parallel for schedule(dynamic, 1)
    for (int i = 0; i < n; i++) shells[i] = raise(i);
    for (int i = 0; i < n; i++) enrich(shells[i], rooms[i]);
    printf("%d rooms, %zu openings, %.1fs\n", n, doors.size(), omp_get_wtime() - t0);
    if (what == "build") { size_t v = 0, t = 0, px = 0;
#pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < n; i++) shells[i].save();
        for (auto& s : shells) { v += s.v.size(); t += s.t.size(); px += size_t(s.size) * s.size; } printf("%zu corners, %zu triangles, light map %.1f million points, %.1fs\n", v, t, px * 1e-6, omp_get_wtime() - t0); return 0; }
    if (what == "faces") return faces(shells);
    furnish(); warehouse(); light_up(); printf("%zu pieces placed, %zu lights\n", spots.size(), lights.size());
    if (what == "export") { export_json(shells); place_marks(); write_marks(); return 0; }
    if (what == "bake" || what == "beams") { for (auto& s : shells) s.pack(); auto num = [](const char* k, float d) { return getenv(k) ? float(atof(getenv(k))) : d; }; bake(shells, int(num("PART", 2)), int(num("SPP", 20)), int(num("PROBE", 72)), num("STEP", 100), what == "beams"); }
    if (what == "light") { for (auto& s : shells) s.pack(); auto num = [](const char* k, float d) { return getenv(k) ? float(atof(getenv(k))) : d; }; light(shells, int(num("SPP", 14)), int(num("PROBE", 72)), num("STEP", 70), int(num("BALL", 20))); }
    if (what == "map") { Scene S; S.ready(); S.book(); for (auto& s : shells) S.add(s); S.furnish(spots, V(0, 0, 0), 1e9f); S.close(); chart(S, 3.0f, -108, -50, 108, 58, 1900, "Saved/World/look/map_ground.ppm"); chart(S, 8.0f, -108, -50, 108, 58, 1900, "Saved/World/look/map_upper.ppm"); }
    if (what == "look") { int W = getenv("WIDE") ? atoi(getenv("WIDE")) : 960, spp = getenv("SPP") ? atoi(getenv("SPP")) : 24; for (int i = 2; i < argc; i++) for (auto& v : VIEWS) if (v.name == argv[i]) { double t1 = omp_get_wtime(); Scene S; S.ready(); S.book(); V eye = v.eye * 100.f; for (int r = 0; r < n; r++) { V c = mx(rooms[r].lo, mn(rooms[r].hi, eye)); if (len(c - eye) < 9000) S.add(shells[r]); } S.furnish(spots, eye, 9000); S.close(); auto all = lights; vector<Light> near_; for (auto& l : all) if (len(l.at - eye) < 9500) near_.push_back(l); lights = near_; shoot(S, v, W, W * 9 / 16, spp, "Saved/World/look/" + v.name + ".ppm", Sky()); lights = all; printf("  %s %.1fs\n", v.name.c_str(), omp_get_wtime() - t1); } }
    printf("%.1fs\n", omp_get_wtime() - t0); return 0;
}
