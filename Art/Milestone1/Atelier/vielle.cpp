// The Vielle: a hurdy-gurdy that hunts. Joints and stances in vielle_pose.inl, shapes in vielle_form.inl, materials in
// vielle_skin.inl, the viewing room in vielle_look.inl. This program only looks at it; vielle_forge.cpp makes the game files.
#include "atelier.h"
#include <deque>
#include <intrin.h>
namespace forge {
#include "forge_mesh.inl"
#include "forge_bake.inl"
#include "forge_paint.inl"
}
using namespace forge;
#include "vielle_look.inl"
#include "vielle_pose.inl"
#include "vielle_skin.inl"
#include "vielle_form.inl"
extern "C" __declspec(dllimport) void* __stdcall GetCurrentProcess();
extern "C" __declspec(dllimport) int __stdcall SetPriorityClass(void*, unsigned long);
using view::World; using view::Lens; using view::Studio; using view::Finish; using view::Actor; using view::Painter; using view::expose; using view::outline;

struct Solid { Mesh m; vector<uint16_t> sub; };
static Solid solid[PARTS];
static vector<Fn> quarter;  // every fine field at the Forge's size
static void sculpt(float coarse, const string& only = "") {
    for (size_t i = 0; i < shapes.size(); i++) {
        auto& s = shapes[i]; quarter.push_back([&s](V p) { return s.f(p * UNIT, true) / UNIT; }); if (only.size() && only != PART[s.part]) continue; double t = omp_get_wtime(); Mesh m = carve([&](V p) { return s.f(p, false); }, s.lo, s.hi, s.cell * coarse); if (m.t.empty()) { printf("EMPTY %s %s\n", PART[s.part], s.name.c_str()); continue; }
        V e(s.cell * coarse * .6f); for (auto& v : m.p) if (v.x < s.lo.x + e.x || v.y < s.lo.y + e.y || v.z < s.lo.z + e.z || v.x > s.hi.x - e.x || v.y > s.hi.y - e.y || v.z > s.hi.z - e.z) { printf("%s %s TOUCHES ITS BOX at %.1f %.1f %.1f\n", PART[s.part], s.name.c_str(), v.x, v.y, v.z); break; }
        m.n.resize(m.p.size());
#pragma omp parallel for schedule(static, 256)
        for (int k = 0; k < int(m.p.size()); k++) m.n[k] = unit(Grad([&](V p) { return s.f(p, false); }, m.p[k], .03f));
        solid[s.part].m.add(m); solid[s.part].sub.resize(solid[s.part].m.t.size(), uint16_t(i)); t = omp_get_wtime() - t; if (t > .6) printf("  %s %s %.1fs %d\n", PART[s.part], s.name.c_str(), t, int(m.t.size()));
    }
}
// What the finished maps will show at one spot, worked out on the way.
static Finish show(const Actor& a, int sub, V p, V n, float foot) {
    const Shape& s = shapes[sub]; V P = p / UNIT; float texel = max(foot, .06f) / UNIT; Spot q; q.piece = sub; q.part = a.part; q.g = n; Finish f; Matter k;
    if (foot <= 0) { q.p = P; q.n = n; q.edge = q.bend = 0; q.pit = q.sky = 1; q.gap = .25f; q.thick = 1; q.px = .1f; s.coat(q, k); f.col = k.col; f.rough = max(k.rough, .3f); f.metal = k.metal; f.n = n; f.glow = k.col * (k.glow * 14); return f; }
    const Fn* nb[24]; int c = 0; float sky = 1; for (size_t i = 0; i < shapes.size(); i++) if (shapes[i].part == s.part) { auto& o = shapes[i]; V g = mx(mx(o.lo - p, p - o.hi), V(0.f)); float d = len(g); if (int(i) != sub && c < 24 && d < 1) nb[c++] = &quarter[i]; if (d < 8) for (float t : {1.2f, 3.f, 7.f}) sky = min(sky, sat(o.f(p + n * t, false) / t * 1.15f + .1f)); }
    Cell cell = probe(quarter[sub], nb, c, P, n, texel, .12f); q.n = unfold(cell.n); q.edge = unbow(cell.edge); q.bend = unbow(cell.bend); q.pit = cell.pit / 255.f; q.gap = cell.gap / 1020.f; q.sky = sky; q.thick = 1; q.px = texel; q.p = P + n * (cell.deep / 32767.f * .3f); s.coat(q, k);
    V x, y; view::basis(q.n, x, y); Matter u, v; Spot w = q; w.p = q.p + x * texel; s.coat(w, u); w.p = q.p + y * texel; s.coat(w, v); V g = (x * (u.high - k.high) + y * (v.high - k.high)) / texel; float steep = len(g); if (steep > 1.2f) g = g * (1.2f / steep);
    f.n = unit(q.n - g); f.col = mx(k.col, V(.012f)); f.rough = clampf(k.rough, .045f, 1); f.metal = k.metal; f.glow = V(1, .085f, .03f) * (k.glow * 16); return f;
}
static Mesh floor_;
static void build(World& w, const Stance& s, bool ground = true) { for (auto& p : stand(s)) if (solid[p.part].m.t.size()) w.add({&solid[p.part].m, &solid[p.part].sub, p.part, p.f, p.grow}); if (ground) w.add({&floor_, nullptr, -1, Pose()}); w.build(); }

static Stance stance(const string& n) { return n == "listening" ? listening() : n == "winding" ? winding() : n == "charging" ? charging() : n == "shredding" ? shredding() : n == "folded" ? folded() : n == "reaching" ? reaching() : creeping(); }

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), 0x4000); omp_set_num_threads(3); setvbuf(stdout, nullptr, _IONBF, 0); double t0 = omp_get_wtime(); string mode = argc > 1 ? argv[1] : "poses"; auto num = [&](int i, float d) { return argc > i ? float(atof(argv[i])) : d; };
    form(); floor_.p = {V(-4000, -4000, 0), V(4000, -4000, 0), V(4000, 4000, 0), V(-4000, 4000, 0)}; floor_.n.assign(4, V(0, 0, 1)); floor_.t = {{0, 1, 2}, {0, 2, 3}};
    Painter paint = [](const Actor& a, int sub, V p, V n, float foot) { if (a.part < 0) { Finish f; float g = .16f + .02f * grit(p * .05f); f.col = V(g, g * .97f, g * .92f); f.rough = .7f; f.n = n; return f; } return show(a, sub, p, n, foot); };
    if (mode == "part") {  // part NAME yaw pitch fov x y z wide high rays: one part close up in plain light
        string name = argv[2]; sculpt(num(12, 1), name); printf("sculpt %.1fs\n", omp_get_wtime() - t0); int part = 0; while (part < PARTS && name != PART[part]) part++; auto& S0 = solid[part]; V lo(1e9f), hi(-1e9f); for (auto& v : S0.m.p) { lo = mn(lo, v); hi = mx(hi, v); }
        float yaw = num(3, 30) * PI / 180, pitch = num(4, 10) * PI / 180, fov = num(5, 0); V at(num(6, (lo.x + hi.x) * .5f), num(7, (lo.y + hi.y) * .5f), num(8, (lo.z + hi.z) * .5f)); int W = int(num(9, 900)), H = int(num(10, 700)), rays = int(num(11, 24)); float size = len(hi - lo), far = size * 4; if (fov <= 0) fov = 2 * std::atan(size * .56f / far) * 180 / PI;
        Studio S; S.paint = paint; S.world.add({&S0.m, &S0.sub, part, Pose()}); S.world.build(); V e(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)), r = unit(cross(V(0, 0, 1), -e)), u = cross(-e, r); auto lamp = [&](V dir, float dist, float half, V col) { V d = unit(e * dir.x + r * dir.y + u * dir.z), a, b; view::basis(d, a, b); S.room.lamps.push_back({at + d * (size * dist), a * (size * half), b * (size * half), col}); };
        lamp(V(.6f, -1, .9f), 2.2f, .55f, V(11, 10.4f, 9.6f)); lamp(V(-.7f, 1, .5f), 2.4f, .4f, V(12, 8.6f, 5.6f)); lamp(V(-.8f, -.9f, 1.2f), 2.4f, .3f, V(8, 9.5f, 12)); S.room.sky = [](V d) { return mix(V(.035f), V(.16f, .17f, .19f), sat(d.z * .5f + .5f)); }; S.room.vignette = .1f;
        auto im = expose(S, {at + e * far, at, fov}, W, H, rays, 4); view::Sheet page(W, H, 1, 1); page.put(im); page.save("Saved/Atelier/vielle.ppm");
    }
    static const char* NAMES[7] = {"creeping", "listening", "winding", "charging", "shredding", "folded", "reaching"};
    if (mode == "size") {  // how much room every stance takes
        sculpt(1.5f); for (auto n : NAMES) { V lo(1e9f), hi(-1e9f); float body = 0; for (auto& p : stand(stance(n))) { if (p.part == STRING) continue; for (size_t i = 0; i < solid[p.part].m.p.size(); i += 3) { V v = p.f.out(solid[p.part].m.p[i] * p.grow); lo = mn(lo, v); hi = mx(hi, v); if (p.part == BOX) body = max(body, v.z); } } printf("%-10s long %.0f  wide %.0f (%.0f to %.0f)  high %.0f  case top %.0f\n", n, hi.x - lo.x, hi.y - lo.y, lo.y, hi.y, hi.z, body); }
    }
    if (mode == "shape") {  // black against white: side, three quarters and front from a player's eyes, and the last row as it is seen sixty metres away
        sculpt(1.3f); const int W = 400, H = 380; view::Sheet page(W, H, 7, 4); auto put = [&](int row, int col, const vector<uint8_t>& im) { page.next = row * 7 + col; page.put(im); };
        for (int i = 0; i < 7; i++) { World w; build(w, stance(NAMES[i]), false); int row = 0; for (float yaw : {90.f, 38.f, 4.f}) { float a = yaw * PI / 180; put(row++, i, outline(w, {V(std::cos(a) * 1100 + 10, std::sin(a) * 1100, 165), V(10, 0, 112), 24}, W, H)); } float a = 24 * PI / 180; put(3, i, outline(w, {V(std::cos(a) * 6000, std::sin(a) * 6000, 165), V(0, 0, 150), 2 * std::atan(std::tan(PI / 4) * W / 1920.f) * 180 / PI}, W, H)); }
        page.save("Saved/Atelier/vielle.ppm");
    }
    if (mode == "see") {  // see STANCE part yaw pitch distance fov wide high rays: the machine in a stance, looking at one part of it (yaw 0: from ahead)
        sculpt(num(11, 1)); printf("sculpt %.1fs\n", omp_get_wtime() - t0); Stance s = stance(argc > 2 ? argv[2] : "creeping"); string name = argc > 3 ? argv[3] : "head"; V at; int n = 0; for (auto& p : stand(s)) if (name == PART[p.part]) { at += p.f.t; n++; } at = n ? at / float(n) : s.at;
        float yaw = num(4, 30) * PI / 180, pitch = num(5, 5) * PI / 180, far = num(6, 120), fov = num(7, 30); int W = int(num(8, 1000)), H = int(num(9, 800)), rays = int(num(10, 20)); Studio S; S.paint = paint; build(S.world, s); V e(std::cos(yaw) * std::cos(pitch), std::sin(yaw) * std::cos(pitch), std::sin(pitch)), r = unit(cross(V(0, 0, 1), -e)), u = cross(-e, r); float size = far * std::tan(fov * PI / 360) * 2;
        auto lamp = [&](V dir, float dist, float half, V col) { V d = unit(e * dir.x + r * dir.y + u * dir.z), a, b; view::basis(d, a, b); S.room.lamps.push_back({at + d * (size * dist), a * (size * half), b * (size * half), col}); };
        lamp(V(.6f, -1, .9f), 2.2f, .55f, V(11, 10.4f, 9.6f)); lamp(V(-.7f, 1, .5f), 2.4f, .4f, V(12, 8.6f, 5.6f)); lamp(V(-.8f, -.9f, 1.2f), 2.4f, .3f, V(8, 9.5f, 12)); S.room.sky = [](V d) { return mix(V(.035f), V(.16f, .17f, .19f), sat(d.z * .5f + .5f)); }; S.room.vignette = .1f;
        auto im = expose(S, {at + e * far, at, fov}, W, H, rays, 4); view::Sheet page(W, H, 1, 1); page.put(im); page.save("Saved/Atelier/vielle.ppm");
    }
    printf("done %.1fs\n", omp_get_wtime() - t0); return 0;
}
