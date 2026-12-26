// ways.inl: keeps the building passable. Nothing solid stands in a doorway, at the foot of a stair or where a crew arrives.
#pragma once
#include <fstream>
#include <sstream>
struct Size { V lo, hi; };
static std::map<string, Size> sizes;
inline void load_sizes() { if (sizes.size()) return; std::ifstream f("Saved/World/sizes.txt"); string l; while (std::getline(f, l)) { std::istringstream q(l); string n; Size s; q >> n >> s.lo.x >> s.lo.y >> s.lo.z >> s.hi.x >> s.hi.y >> s.hi.z; sizes[n] = s; } }
inline bool starts_with(const string& p, std::initializer_list<const char*> with) { for (const char* s : with) if (p.rfind(s, 0) == 0) return true; return false; }
// Hangs above people or lies flat under their boots: nobody bumps into it.
inline bool soft(const string& p) { return starts_with(p, {"d_", "c_lantern", "c_glass", "h_curtain", "h_tube", "tube_", "lamp_", "fan", "h_oplamp", "h_mobile", "s_truss", "s_purlin", "s_ridge", "s_lamp", "s_crane", "s_main", "s_brace", "s_ropeline", "s_ropecar", "s_hoistcage", "s_liftcage", "s_patercab", "s_hatchleaf", "c_rail", "s_rail", "clock", "camera", "alarm"}); }
// Part of the house. It stays where the plan put it.
inline bool built(const string& p) { return starts_with(p, {"c_", "h_leaf", "h_ward_", "h_cell_", "h_frame", "h_window", "h_sill", "h_lift", "h_station", "h_saint", "h_reception", "h_slab", "h_drawers", "hoist", "s_", "o_"}) && !starts_with(p, {"s_voicebox", "s_cradle", "s_scale", "s_stacker"}); }

// Where the six crews come in: middle of the group, and which way it looks. Metres.
// The ambulance bay, the ramp on the south side of the Stacks with its roller door, the end of Ward 3, the chapel, the dock and the coal yard: at least seventy metres on foot from one to the next.
// Three of them lie in the west and three in the east, as the ways out do. The second one used to be a cell upstairs: in 32 test raids 18 of 100 got home from there, against 34 to 52 from the others.
static const float GATES[6][4] = {{-101.5f, 0, 0, 0}, {58.2f, 36.0f, 0, 180}, {-20.6f, -31.9f, 0, 180}, {-32.4f, 52.6f, 6.0f, 180}, {43.4f, -41.4f, 0, 0}, {6.6f, 39.4f, 0, -90}};
// The three radio posts: where one stands. The wireless itself has its back to the wall behind them.
static const V RELAYS[3] = {V(-50.7f, 10.9f, 0), V(-84.6f, 10.9f, UP), V(35.0f, 1.6f, 0)};
// The four loud ways out: coal hoist, ropeway, paternoster, goods lift. They wake in pairs, 1 with 3 and 2 with 4, one at each end of the building: about 170 and 200 metres apart on foot.
static const float LOUDS[4][3] = {{-33.5f, 36.6f, 0}, {-57.5f, -13.0f, 0}, {98.5f, 34.2f, 0}, {97, -31, 0}};
// The porters' own way out: two hatches in the floor that need a key. x, y, floor, and where the post with the sign stands seen from the hatch.
static const float HATCHES[2][4] = {{-69.0f, 17.0f, 0, 180}, {30.0f, 35.0f, 0, -90}};

struct Clear { V lo, hi; };  // cm, stays free
static vector<Clear> clears;
struct Print { P2 c[4], a[2]; float z0, z1; };  // what a piece covers on the floor
inline Print print_of(const Spot& s, const Size& z, V by = V(0, 0, 0)) {
    Print p; p.z0 = 1e9f; p.z1 = -1e9f; P2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}; V ax = unit(V(s.at.m[0].x, s.at.m[0].y, 0)); if (len2(V(s.at.m[0].x, s.at.m[0].y, 0)) < 1e-4f) ax = V(1, 0, 0); V ay(-ax.y, ax.x, 0);
    for (int i = 0; i < 8; i++) { V q = s.at.t + by + s.at.m[0] * (i & 1 ? z.hi.x : z.lo.x) + s.at.m[1] * (i & 2 ? z.hi.y : z.lo.y) + s.at.m[2] * (i & 4 ? z.hi.z : z.lo.z); p.z0 = min(p.z0, q.z); p.z1 = max(p.z1, q.z); float u = q.x * ax.x + q.y * ax.y, v = q.x * ay.x + q.y * ay.y; lo.x = min(lo.x, u); lo.y = min(lo.y, v); hi.x = max(hi.x, u); hi.y = max(hi.y, v); }
    for (int i = 0; i < 4; i++) { float u = i == 0 || i == 3 ? lo.x : hi.x, v = i < 2 ? lo.y : hi.y; p.c[i] = {ax.x * u + ay.x * v, ax.y * u + ay.y * v}; } p.a[0] = {ax.x, ax.y}; p.a[1] = {ay.x, ay.y}; return p;
}
inline Print print_of(const Clear& c) { Print p; p.c[0] = {c.lo.x, c.lo.y}; p.c[1] = {c.hi.x, c.lo.y}; p.c[2] = {c.hi.x, c.hi.y}; p.c[3] = {c.lo.x, c.hi.y}; p.a[0] = {1, 0}; p.a[1] = {0, 1}; p.z0 = c.lo.z + 6; p.z1 = c.hi.z; return p; }
inline bool meet(const Print& a, const Print& b, float slack = 0) {
    if (a.z1 < b.z0 + 2 || b.z1 < a.z0 + 2) return false;
    for (auto* p : {&a, &b}) for (auto& n : p->a) { float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f; for (int i = 0; i < 4; i++) { float u = a.c[i].x * n.x + a.c[i].y * n.y, v = b.c[i].x * n.x + b.c[i].y * n.y; a0 = min(a0, u); a1 = max(a1, u); b0 = min(b0, v); b1 = max(b1, v); } if (a1 <= b0 + slack || b1 <= a0 + slack) return false; }
    return true;
}
inline void mark_ways() {
    clears.clear();
    for (auto& d : doors) { if (d.sill > 50 || (d.a < 0 && d.b < 0)) continue; float w = d.w / 2 + 20, lo = min(d.pa, d.pb) - 125, hi = max(d.pa, d.pb) + 125; clears.push_back(d.axis ? Clear{V(d.x - w, lo, d.z), V(d.x + w, hi, d.z + 200)} : Clear{V(lo, d.y - w, d.z), V(hi, d.y + w, d.z + 200)}); }
    for (auto& f : flights) for (int top = 0; top < 2; top++) { V side = cross(V(0, 0, 1), f.go) * (f.w / 2), a = f.foot + (top ? f.go * (f.n * f.run) + V(0, 0, f.n * f.rise) : V(0, 0, 0)), b = a + f.go * (top ? 130.f : -130.f), p = a - side, q = b + side; clears.push_back({V(min(p.x, q.x), min(p.y, q.y), a.z), V(max(p.x, q.x), max(p.y, q.y), a.z + 200)}); }
    for (auto& g : GATES) clears.push_back({V(g[0] - 1.6f, g[1] - 1.6f, g[2]) * 100.f, V(g[0] + 1.6f, g[1] + 1.6f, g[2] + 2) * 100.f});
    for (auto& r : RELAYS) clears.push_back({(r - V(.9f, .8f, 0)) * 100.f, (r + V(.9f, 1.1f, 2)) * 100.f});
    for (int i : {0, 1, 2}) { auto& o = LOUDS[i]; float back = i == 1 ? -6.4f : 1.6f, front = i == 1 ? 2.6f : i ? -3.0f : -2.4f; clears.push_back({V(o[0] - 3.2f, o[1] + min(back, front), o[2]) * 100.f, V(o[0] + 3.2f, o[1] + max(back, front), o[2] + 3) * 100.f}); }
    for (auto& h : HATCHES) clears.push_back({V(h[0] - 1.7f, h[1] - 1.7f, h[2]) * 100.f, V(h[0] + 1.7f, h[1] + 1.7f, h[2] + 2) * 100.f});
}
// Whatever stands in the way slides along its wall until it does not. What fits nowhere is left out. Things standing on it go with it.
inline void clear_ways() {
    load_sizes(); mark_ways(); int moved = 0, gone = 0, n = int(spots.size()); vector<Print> P(n); vector<char> on(n, 0), out(n, 0);
    for (int i = 0; i < n; i++) { auto it = sizes.find(spots[i].piece); if (it == sizes.end() || soft(spots[i].piece)) continue; P[i] = print_of(spots[i], it->second); on[i] = 1; }
    vector<Print> C; for (auto& c : clears) C.push_back(print_of(c));
    for (int i = 0; i < n; i++) {
        if (!on[i] || built(spots[i].piece)) continue; bool bad = false; for (auto& c : C) bad = bad || meet(P[i], c); if (!bad) continue; const Size& z = sizes[spots[i].piece]; vector<int> riders;
        for (int j = 0; j < n; j++) if (j != i && !out[j] && spots[j].at.t.z > spots[i].at.t.z + 20 && spots[j].at.t.z < P[i].z1 + 15 && !built(spots[j].piece)) { P2 q{spots[j].at.t.x, spots[j].at.t.y}; bool in = true; for (int k = 0; k < 2; k++) { float a = 1e9f, b = -1e9f; for (auto& c : P[i].c) { float u = c.x * P[i].a[k].x + c.y * P[i].a[k].y; a = min(a, u); b = max(b, u); } float u = q.x * P[i].a[k].x + q.y * P[i].a[k].y; in = in && u > a - 2 && u < b + 2; } if (in) riders.push_back(j); }
        int home = -1; V at = spots[i].at.t + V(0, 0, 30); for (int r = 0; r < int(rooms.size()); r++) { auto& R = rooms[r]; if (at.x > R.lo.x && at.x < R.hi.x && at.y > R.lo.y && at.y < R.hi.y && at.z > R.lo.z - 5 && at.z < R.hi.z) home = r; }
        V go(0, 0, 0); bool found = false; if (home >= 0) { auto& R = rooms[home]; float wx = min(at.x - R.lo.x, R.hi.x - at.x), wy = min(at.y - R.lo.y, R.hi.y - at.y); vector<V> ways; if (wy < 130 || wx > 130) ways.push_back(V(1, 0, 0)); if (wx < 130 || wy > 130) ways.push_back(V(0, 1, 0)); if (wx < 130 && wx < wy) std::reverse(ways.begin(), ways.end());
            for (float d = 15; d < 420 && !found; d += 15) for (auto& w : ways) for (float g : {-1.f, 1.f}) { if (found) break; V by = w * (g * d); Print q = print_of(spots[i], z, by); bool ok = true; for (auto& c : q.c) ok = ok && c.x > R.lo.x - 3 && c.x < R.hi.x + 3 && c.y > R.lo.y - 3 && c.y < R.hi.y + 3; for (auto& c : C) ok = ok && !meet(q, c); for (int j = 0; j < n && ok; j++) if (j != i && on[j] && !out[j] && std::find(riders.begin(), riders.end(), j) == riders.end() && std::fabs(spots[j].at.t.x - at.x) < 1700 && std::fabs(spots[j].at.t.y - at.y) < 1700) ok = !meet(q, P[j], 4); if (ok) { found = true; go = by; } } }
        riders.push_back(i); for (int j : riders) { if (found) { spots[j].at.t = spots[j].at.t + go; if (on[j]) P[j] = print_of(spots[j], sizes[spots[j].piece]); } else out[j] = 1, on[j] = 0; } (found ? moved : gone)++;
    }
    // Nobody lines up knee-deep in snow, and the camera that looks at them does not stand in it either.
    for (int i = 0; i < n; i++) if (!out[i] && starts_with(spots[i].piece, {"d_snow", "d_rubble"})) { auto it = sizes.find(spots[i].piece); if (it == sizes.end()) continue; Print q = print_of(spots[i], it->second); for (auto& g : GATES) if (meet(q, print_of(Clear{V(g[0] - 2.6f, g[1] - 2.6f, g[2]) * 100.f, V(g[0] + 2.6f, g[1] + 2.6f, g[2] + 2) * 100.f}))) { out[i] = 1; gone++; break; } }
    vector<Spot> keep; for (int i = 0; i < n; i++) if (!out[i]) keep.push_back(spots[i]); spots = keep; printf("ways: %zu places kept free, %d pieces moved aside, %d left out\n", clears.size(), moved, gone);
}
