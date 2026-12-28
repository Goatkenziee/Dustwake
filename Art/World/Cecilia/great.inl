// great.inl: the rooms that are more than a box. Each adds its stairs, galleries, columns and roof to the walls that rooms.inl put up.
#pragma once
struct Spot { string piece; Pose at; int room; };  // a kit piece or scan standing in the world
static vector<Spot> spots;
inline void stand(const string& piece, V m, float yaw = 0, float pitch = 0, float roll = 0, float scale = 1) {  // metres, degrees. yaw 0: front looks east
    float a = yaw * PI / 180, b = pitch * PI / 180, c = roll * PI / 180; V x(std::cos(a) * std::cos(b), std::sin(a) * std::cos(b), std::sin(b)), y0(-std::sin(a), std::cos(a), 0), z0 = cross(x, y0); V y = y0 * std::cos(c) + z0 * std::sin(c), z = z0 * std::cos(c) - y0 * std::sin(c); Pose p; p.t = m * 100.f; p.m[0] = x * scale; p.m[1] = y * scale; p.m[2] = z * scale; int r = -1; V q = p.t + V(0, 0, 30); for (int i = 0; i < int(rooms.size()); i++) { auto& R = rooms[i]; if (q.x > R.lo.x - 40 && q.x < R.hi.x + 40 && q.y > R.lo.y - 40 && q.y < R.hi.y + 40 && q.z > R.lo.z - 30 && q.z < R.hi.z + 30 && (r < 0 || (R.hi.x - R.lo.x) * (R.hi.y - R.lo.y) < (rooms[r].hi.x - rooms[r].lo.x) * (rooms[r].hi.y - rooms[r].lo.y))) r = i; }
    spots.push_back({piece, p, r});
}
inline Stain weather(const Room& R) { return [&R](V p, V n, float* c) { age(R, p, n, c); }; }
static const vector<P2> CORNICE = {{0, -34}, {1.5f, -33}, {2.5f, -30}, {2.6f, -24}, {5, -22}, {9, -19}, {12, -14}, {13, -9}, {16, -8}, {21, -5}, {24, -1.5f}, {24.5f, 0}};
// The lines are written from the wall outwards, but push() has its outside on the left of the walk: from the ceiling back to the wall.
inline vector<P2> back(vector<P2> line) { std::reverse(line.begin(), line.end()); return line; }
inline void cornice(Shell& M, const Room& R, float z, const vector<P2>& way = CORNICE, int slot = MARBLE, int sides = 15) {   // sides: 1 -y, 2 +x, 4 +y, 8 -x
    const vector<P2> line = back(way); V a(R.lo.x, R.lo.y, z), b(R.hi.x, R.lo.y, z), c(R.hi.x, R.hi.y, z), d(R.lo.x, R.hi.y, z); auto s = weather(R); if (sides & 1) push(M, slot, a, b, V(0, 1, 0), line, s, 120); if (sides & 2) push(M, slot, b, c, V(-1, 0, 0), line, s, 120); if (sides & 4) push(M, slot, c, d, V(0, -1, 0), line, s, 120); if (sides & 8) push(M, slot, d, a, V(1, 0, 0), line, s, 120); }
// Railing pieces from a to b, 2 m each, stretched a little to fit.
inline void rail(V a, V b, const char* piece = "c_rail", float unit_ = 2, float climbs = 0) { float L = len(b - a); int n = max(1, int(L / unit_ + .5f)); V d = (b - a) / float(n); float yaw = std::atan2(d.y, d.x) * 180 / PI; for (int i = 0; i < n; i++) { stand(piece, a + d * float(i) + V(0, 0, climbs * i), yaw); spots.back().at.m[0] = spots.back().at.m[0] * (L / n / unit_); } }

inline void admissions(Shell& M, const Room& R) {
    auto s = weather(R); const float Z = UP * 100; Faces slab{TERRAZZO, MARBLE, CEILING}; float g = 900;  // gallery edge at y = 9 m
    block(M, V(-9300, -1200, Z - 34), V(-6700, -g, Z), slab, s, 2, NO_W | NO_E | NO_N, 90); block(M, V(-9300, g, Z - 34), V(-6700, 1200, Z), slab, s, 2, NO_W | NO_E | NO_S, 90); block(M, V(-6950, -g, Z - 34), V(-6700, g, Z), slab, s, 2, NO_E | NO_N | NO_S, 90);
    vector<P2> lip = {{0, -44}, {3, -43}, {4, -39}, {4.5f, -34}, {8, -31}, {12, -27}, {13, -22}, {13.5f, -9}, {16, -7}, {17, -3}, {15.5f, .4f}, {0, .5f}}; lip = back(lip);
    for (int k : {-1, 1}) { V a(-9300, k * (g + 1.f), Z), b(-7205, k * (g + 1.f), Z); push(M, MARBLE, k < 0 ? a : b, k < 0 ? b : a, V(0, float(-k), 0), lip, s, 110, 3, MARBLE); }
    push(M, MARBLE, V(-6949, 175, Z), V(-6949, -175, Z), V(-1, 0, 0), lip, s, 110, 3, MARBLE);
    for (int k : {-1, 1}) flight(M, V(-7080, k * 171.f, 0), V(0, float(k), 0), 240, 27, Z / 27, 27, TERRAZZO, MARBLE, CEILING, s, 18);
    for (int k : {-1, 1}) { block(M, V(-7212, k > 0 ? 140.f : -175.f, 0), V(-7172, k > 0 ? 175.f : -140.f, 128), {MARBLE, MARBLE, -1}, s, 2, NO_DOWN); turned(M, MARBLE, V(-7192, k * 157.5f, 128), {{9, 0}, {14, 4}, {17, 12}, {17, 20}, {13, 29}, {6, 35}, {0, 36}}, s, 16); }  // newel posts
    float xs[] = {-9072, -8667, -8261, -7856, -7451}; for (float x : xs) for (int k : {-1, 1}) { pillar(M, V(x, k * 938.f, 0), Z - 34, 24, TILE_GREEN, s); pillar(M, V(x, k * 938.f, Z), R.hi.z - Z - 46, 19, PAINT_CREAM, s); }
    for (int k : {-1, 1}) { pillar(M, V(-6922, k * 205.f, 0), Z - 34, 22, TILE_GREEN, s); pillar(M, V(-6922, k * 205.f, Z), R.hi.z - Z - 46, 17, PAINT_CREAM, s); pillar(M, V(-7170, k * 938.f, 0), Z - 34, 24, TILE_GREEN, s); pillar(M, V(-7170, k * 938.f, Z), R.hi.z - Z - 46, 19, PAINT_CREAM, s); }
    for (int k : {-1, 1}) block(M, V(-9300, k * 938.f - 24, R.hi.z - 46), V(-6700, k * 938.f + 24, R.hi.z), {-1, PLASTER, PLASTER}, s, 1.6f, NO_W | NO_E | NO_UP, 90);  // beams on the columns
    cornice(M, R, R.hi.z); vector<P2> frame = {{0, -46}, {4, -45}, {5, -41}, {6, -36}, {12, -31}, {17, -24}, {18, -16}, {23, -13}, {25, -8}, {25, 0}}; float X0 = -8650, X1 = -7350, Y = 550, H = R.hi.z;
    vector<P2> up = {{0, -14}, {-3, -13}, {-4, -8}, {-4, 0}, {0, 0}, {0, 95}, {-10, 96}, {-10, 100}, {30, 100}}; push(M, MARBLE, V(X1, -Y, H), V(X0, -Y, H), V(0, -1, 0), up, s, 130); push(M, MARBLE, V(X0, Y, H), V(X1, Y, H), V(0, 1, 0), up, s, 130); push(M, MARBLE, V(X0, -Y, H), V(X0, Y, H), V(-1, 0, 0), up, s, 130); push(M, MARBLE, V(X1, Y, H), V(X1, -Y, H), V(1, 0, 0), up, s, 130);  // upstand of the lantern
    stand("c_lantern", V(-80, 0, 12.6f)); stand("h_saint", V(-80.6f, 0, 0), 180);
    float r = Z * .01f; rail(V(-93, -9.12f, r), V(-72.05f, -9.12f, r)); rail(V(-72.05f, 9.12f, r), V(-93, 9.12f, r)); rail(V(-69.38f, 1.75f, r), V(-69.38f, -1.75f, r));
}

inline void theatre(Shell& M, const Room& R) {
    auto s = weather(R); V c(-5221, 1240, 0); const float W = 760, H = R.hi.z; vector<Way> way = {{-PI / 2, 120, 275}, {PI / 2, 120, 275}}; vector<Way> none; float half = std::asin(120 / W) * W; auto gate = [&](float a, float w, float z0, float z1) { vector<Poly> o; for (int k = -1; k < 2; k++) { float u = (a + k * 2 * PI) * W; o.push_back({{u - w, z0}, {u + w, z0}, {u + w, z1}, {u - w, z1}}); } return o; };
    vector<Poly> cuts; for (float a : {-PI / 2, PI / 2}) { for (auto& q : gate(a, half, -5, 260)) cuts.push_back(q); for (auto& q : gate(a, 100, 480, 720)) cuts.push_back(q); }
    annulus(M, TILE_WHITE, c, 1, 290, true, none, s, 48); drum(M, [](float, float v) { return v < 720 ? int(TILE_GREEN) : int(PAINT_CREAM); }, c, W, 800, true, cuts, {260, 480, 720}, s, 96); turned(M, MARBLE, c, {{W, 716}, {W - 3, 717}, {W - 4, 721}, {W - 2.5f, 725}, {W, 726}}, s, 96, 0, 2 * PI, true);
    { vector<P2> dome; float R0 = W, rise = 290; for (int i = 0; i <= 10; i++) { float t = i * .1f; dome.push_back({R0 * std::cos(t * 1.22f), 800 + rise * std::sin(t * 1.22f) / std::sin(1.22f)}); } turned(M, CEILING, c, dome, s, 72, 0, 2 * PI, true); turned(M, MARBLE, c, {{W, 772}, {W - 5, 773}, {W - 7, 780}, {W - 14, 785}, {W - 18, 793}, {W - 18, 800}, {W, 803}}, s, 96, 0, 2 * PI, true); }
    float r0[] = {298, 385, 470, 555, 640}, r1[] = {385, 470, 555, 640, 760}, z[] = {0, 100, 200, 300, 400, 480}, tops[] = {100, 200, 300, 400, 480};
    for (int i = 0; i < 5; i++) { auto cut = [&](float r, float lo, float hi) { vector<Poly> o; for (auto& w : way) { float u = std::asin(w.half / r) * r; for (int k = -1; k < 2; k++) { float m = (w.a + k * 2 * PI) * r; if (lo < 262) o.push_back({{m - u, lo - z[i] - 1}, {m + u, lo - z[i] - 1}, {m + u, 262 - z[i]}, {m - u, 262 - z[i]}}); } } return o; };
        float back = i ? 0.f : 0.f; drum(M, [](float, float) { return int(TERRAZZO); }, c + V(0, 0, z[i]), r0[i] + back, tops[i] - z[i] - 2.5f, true, cut(r0[i], z[i], tops[i]), {}, s, 84, 60); (void)back;
        annulus(M, TERRAZZO, c + V(0, 0, tops[i]), r0[i] - 2.5f, r1[i], true, way, s, 84);
        for (int k : {-1, 1}) { float gap = tops[i] < 275 ? std::asin(120 / r0[i]) : 0, b0 = -PI / 2 + gap + (k < 0 ? PI : 0), b1 = PI / 2 - gap + (k < 0 ? PI : 0); turned(M, TERRAZZO, c, {{r0[i], tops[i] - 4.5f}, {r0[i] - 2.2f, tops[i] - 4}, {r0[i] - 3, tops[i] - 2}, {r0[i] - 2.5f, tops[i]}}, s, 42, b0, b1, true); } }  // the noses stop where people walk in under the tiers
    // the drum and the dome from outside
    turned(M, BRICK_RED, c, {{W + 50, 730}, {W + 50, 806}}, s, 72); { vector<P2> dome = {{W + 50, 806}, {W + 58, 808}, {W + 62, 814}, {W + 62, 826}, {W + 52, 830}}; for (int i = 1; i <= 9; i++) { float t = i / 9.f * 1.22f; dome.push_back({(W + 50) * std::cos(t), 830 + 300 * std::sin(t) / std::sin(1.22f)}); } dome.push_back({284, 1131}); dome.push_back({284, 1146}); dome.push_back({261, 1150}); turned(M, ROOF_IRON, c, dome, s, 72); turned(M, MARBLE, c, {{262, 1086}, {262, 1150}}, s, 72, 0, 2 * PI, true); }
    // The ways in stand up through the lowest steps like two short tunnels: their outsides, and a stone frame round each mouth.
    for (int k : {-1, 1}) { auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1, Faces f, int skip) { V a = c + V(x0, k * y0, z0), b = c + V(x1, k * y1, z1); block(M, mn(a, b), mx(a, b), f, s, 1.4f, skip); }; const Faces stone{MARBLE, MARBLE, MARBLE}; const int far_ = k > 0 ? NO_S : NO_N;
        for (int g : {-1, 1}) { box(g * 114.f, g * 137.f, 246, 277, 0, 257, stone, NO_DOWN | NO_UP); box(g * 121.f, g * 135.f, 276, 480, 90, 280, {TERRAZZO, TILE_WHITE, -1}, far_ | NO_DOWN | (g > 0 ? NO_W : NO_E)); }
        box(-137, 137, 246, 277, 256, 283, stone, 0); box(-122, 122, 276, 480, 264, 280, {TERRAZZO, TILE_WHITE, -1}, far_ | NO_DOWN | NO_W | NO_E); }
    // parapet of the pit
    { float a = std::asin(120 / 290.f) + .03f; for (int k : {-1, 1}) { float b0 = -PI / 2 + a, b1 = PI / 2 - a; if (k < 0) b0 += PI, b1 += PI; turned(M, TILE_WHITE, c, {{278, 0}, {278, 104}}, s, 34, b0, b1, true); turned(M, TILE_WHITE, c, {{298, 0}, {298, 104}}, s, 34, b0, b1); turned(M, MARBLE, c, {{298, 104}, {301, 105}, {301.5f, 110}, {299, 113}, {277, 113}, {274.5f, 110}, {275, 105}, {278, 104}}, s, 34, b0, b1); } }
    // the two ways in run under the tiers
    for (int k : {-1, 1}) { V n(0, float(k), 0); for (int g : {-1, 1}) { V a = c + V(g * 120.f, k * 262.f, 0), b = c + V(g * 120.f, k * 757.f, 0); vector<P2> w = {{0, 262}, {0, 0}}; if (g * k > 0) push(M, TILE_WHITE, a, b, V(float(-g), 0, 0), w, s, 60); else push(M, TILE_WHITE, b, a, V(float(-g), 0, 0), w, s, 60); }
        V f = c + V(-120, k * 262.f, 0); M.panel(M.sheet(240, 500), Shell::lines({0, 240}, 60), Shell::lines({0, 500}, 60), {}, [&](float u, float v, V& p, V& q) { p = f + V(u, k * v, 0); q = V(0, 0, 1); }, [](float, float) { return int(FLOOR_WHITE); }, s, [](float u, float v) { return P2{u, v}; }); M.layer++;
        M.panel(M.sheet(240, 500), Shell::lines({0, 240}, 60), Shell::lines({0, 500}, 60), {}, [&](float u, float v, V& p, V& q) { p = f + V(u, k * v, 262); q = V(0, 0, -1); }, [](float, float) { return int(CEILING); }, s, [](float u, float v) { return P2{u, v}; }); M.layer++; }
}

// Two flights with a half landing. door: which end the landings with doors are at (-1 low y, +1 high y).
inline void tower(Shell& M, const Room& R, int door) {
    auto s = weather(R); float x0 = R.lo.x, x1 = R.hi.x, W = x1 - x0, Z = UP * 100, w = min(270.f, W / 2 - 30), run = 29, going = run * 14, y0 = door < 0 ? R.lo.y : R.hi.y, g = float(-door), land = 390; auto y = [&](float d) { return y0 + g * d; }; Faces f{TERRAZZO, MARBLE, CEILING}; float far = R.hi.y - R.lo.y;
    auto slab = [&](float a, float b, float z, float xa, float xb, int skip) { V lo(xa, min(y(a), y(b)), z - 24), hi(xb, max(y(a), y(b)), z); block(M, lo, hi, f, s, 1.6f, skip, 80); };
    slab(0, land, Z, x0, x1, NO_W | NO_E | (door < 0 ? NO_N : NO_S)); slab(land + going, far, Z / 2, x0, x1, NO_W | NO_E | (door < 0 ? NO_S : NO_N));
    flight(M, V(x0 + w / 2, y(land), 0), V(0, g, 0), w, 14, Z / 28, run, TERRAZZO, MARBLE, CEILING, s, 16); flight(M, V(x1 - w / 2, y(land + going), Z / 2), V(0, -g, 0), w, 14, Z / 28, run, TERRAZZO, MARBLE, CEILING, s, 16);
}
inline void sorting(Shell& M, const Room& R) {
    auto s = weather(R); const float Z = UP * 100; for (int i = 0; i < 8; i++) for (int k : {-1, 1}) { float x = -480 + 400.f * i + (i ? 0 : 20), y = k * 2800.f; bool gate = false; for (auto& d : doors) gate = gate || (d.kind == GOODS && d.axis && std::fabs(d.y - y) < 60 && std::fabs(d.x - x) < d.w / 2 + 30); if (gate) continue; block(M, V(x - 26, k < 0 ? y : y - 30, 0), V(x + 26, k < 0 ? y + 30 : y, R.hi.z), {-1, BRICK_WHITE, -1}, s, 1.4f, NO_DOWN | NO_UP | (k < 0 ? NO_N : NO_S), 120); }
    block(M, V(-500, -2800, Z - 30), V(-160, 2800, Z), {SCREED, CONCRETE_WALL, CONCRETE_WALL}, s, 2, NO_W | NO_N | NO_S, 110); for (int i = 0; i < 9; i++) { float y = -2600 + 650.f * i; block(M, V(-206, y - 24, 0), V(-166, y + 24, Z - 30), {-1, CONCRETE_WALL, -1}, s, 2.5f, NO_DOWN | NO_UP, 110); block(M, V(-500, y - 20, Z - 72), V(-166, y + 20, Z - 30), {-1, CONCRETE_WALL, CONCRETE_WALL}, s, 2, NO_W | NO_UP, 110); }
    for (int k : {-1, 1}) flight(M, V(55, k * 1130.f, 0), V(0, float(k), 0), 160, 27, Z / 27, 29, SCREED, CONCRETE_WALL, CONCRETE_WALL, s, 18); for (int k : {-1, 1}) block(M, V(-162, k > 0 ? 1913.f : -2093.f, Z - 24), V(135, k > 0 ? 2093.f : -1913.f, Z), {SCREED, CONCRETE_WALL, CONCRETE_WALL}, s, 2, NO_W, 90);
    for (int i = 0; i < 8; i++) { float y = -2450 + 700.f * i; block(M, V(-500, y - 28, R.hi.z - 95), V(2500, y + 28, R.hi.z), {-1, CONCRETE_WALL, CONCRETE_WALL}, s, 3, NO_W | NO_E | NO_UP, 150); } float z = UP; rail(V(-1.68f, -28, z), V(-1.68f, -20.95f, z), "s_railing", 4); rail(V(-1.68f, -19.1f, z), V(-1.68f, 19.1f, z), "s_railing", 4); rail(V(-1.68f, 20.95f, z), V(-1.68f, 28, z), "s_railing", 4);
}
const float BRIDGE = 71.6f;  // where the footbridge crosses the nave
inline bool no_rack(int row, int bay) { return (row == 1 && bay == 7) || (row == 4 && bay == 3) || ((row == 2 || row == 3) && bay == 8); }  // gaps: two to slip through, and one street across the nave under the bridge
inline void stacks(Shell& M, const Room& R) {
    auto s = weather(R); float x0 = R.lo.x, x1 = R.hi.x, L = x1 - x0; auto slope = [&](float ya, float za, float yb, float zb, int m, vector<Poly> gone = {}) { float w = len(yb - ya, zb - za); V n = unit(cross(V(0, (yb - ya) / w, (zb - za) / w), V(1, 0, 0))); if (n.z > 0) n = -n; M.layer++; M.panel(M.sheet(L, w), Shell::lines({0, L}, 200), Shell::lines({0, w}, 200), gone, [&](float u, float v, V& p, V& q) { p = V(x0 + u, mix(ya, yb, v / w), mix(za, zb, v / w)); q = n; }, [m](float, float) { return m; }, s, [](float u, float v) { return P2{u, v}; }); };
    vector<Poly> torn; for (int i = 0; i < 5; i++) { float x = 900 + 1500.f * i + 500 * Hash(i, 3, 3), y = 500 + 1800 * Hash(i, 5, 3), a = 130 + 160 * Hash(i, 7, 3); torn.push_back({{x - a, y - 100}, {x + a * .8f, y - 100}, {x + a, y + 100}, {x - a * .7f, y + 100}}); }
    for (int k : {-1, 1}) { slope(k * 800.f, 1600, k * 3800.f, 1250, ROOF_IRON, k > 0 ? torn : vector<Poly>()); slope(k * 160.f, 2100, k * 800.f, 1850, ROOF_IRON); V y(0, float(-k), 0); M.layer++; M.panel(M.sheet(L, 250), Shell::lines({0, L}, 200), Shell::lines({0, 70, 220, 250}, 200), {}, [&](float u, float v, V& p, V& q) { p = V(x0 + u, k * 800.f, 1600 + v); q = y; }, [](float, float v) { return v > 70 && v < 220 ? -1 : int(WALL_IRON); }, s, [](float u, float v) { return P2{u, -v}; }); }
    for (int k : {-1, 1}) { float x = BRIDGE * 100, y = k * 716.7f; Faces f{CONCRETE, CONCRETE_WALL, CONCRETE_WALL}; for (int g : {-1, 1}) block(M, V(x + g * 72 - 14, y - 14, 0), V(x + g * 72 + 14, y + 14, 482), f, s, 2, NO_DOWN | NO_UP, 110); block(M, V(x - 100, y - 18, 482), V(x + 100, y + 18, 511), f, s, 2, 0, 110); }  // two frames carry the bridge
    for (int e = 0; e < 2; e++) { float x = e ? x1 : x0; V n(e ? -1.f : 1.f, 0, 0); Poly g = {{0, 1250}, {3000, 1250}, {4600, 1250}, {7600, 1250}, {4600, 1600}, {4600, 1850}, {3960, 2100}, {3640, 2100}, {3000, 1850}, {3000, 1600}}; Poly a = {{0, 1250}, {3000, 1250}, {3000, 1600}}, b = {{4600, 1250}, {7600, 1250}, {4600, 1600}}, c = {{3000, 1250}, {4600, 1250}, {4600, 1850}, {3960, 2100}, {3640, 2100}, {3000, 1850}}; int ch = M.sheet(7600, 860); (void)g; int co = M.sheet(7600, 860); for (int out : {0, 1}) for (auto* q : {&a, &b, &c}) { M.layer++; M.panel(out ? co : ch, Shell::lines({0, 3000, 4600, 7600}, 250), Shell::lines({1250, 2110}, 215), {}, [&](float u, float v, V& p, V& m) { p = V(x - n.x * out * 55, -3800 + u, v); m = out ? -n : n; }, [](float, float) { return int(WALL_IRON); }, s, [](float u, float v) { return P2{u, -v}; }, q); } }
}
// Two short flights in the corridor, up to the door that leads out on the laundry roof.
inline void roof_steps(Shell& M, const Room& R) {
    auto s = weather(R); const float x = B(2) * 100, z = R.lo.z, H = (ROOF - UP) * 100, rise = H / 7, run = 29, half = 107.5f; block(M, V(x - half, 2460, z), V(x + half, R.hi.y, z + H), {TERRAZZO, MARBLE, -1}, s, 1.6f, NO_W | NO_E | NO_S | NO_DOWN, 80);
    for (int k : {-1, 1}) flight(M, V(x + k * (half + 7 * run), 2530, z), V(float(-k), 0, 0), 140, 7, rise, run, TERRAZZO, MARBLE, CEILING, s, 100);
}
inline void court(Shell& M, const Room& R) {
    auto s = weather(R); vector<P2> band = {{0, -16}, {3, -15}, {4, -11}, {9, -8}, {10, -3}, {8, 0}, {0, 2}}; cornice(M, R, UP * 100 - 20, band, MARBLE);
}
#include "outside.inl"
inline void enrich(Shell& M, const Room& R) {
    rims(M, R); outsides(M, R);
    if (R.name == "Admissions") admissions(M, R); else if (R.name == "Theatre") theatre(M, R); else if (R.name == "StairNW") tower(M, R, 1); else if (R.name == "StairNE") tower(M, R, 1); else if (R.name == "StairSE") tower(M, R, -1); else if (R.name == "Sorting") sorting(M, R); else if (R.name == "Stacks") stacks(M, R); else if (R.name == "Court") court(M, R); else if (R.name == "SouthUp") { roof_steps(M, R); cornice(M, R, R.hi.z, {{0, -13}, {1.5f, -12}, {2, -9}, {5, -7}, {8, -3}, {8.5f, 0}}, CEILING); }
    else if (R.style == OFFICE || R.style == NURSERY || R.style == LAB || R.style == UPSTAIRS || R.style == WARD || R.style == CLINIC) cornice(M, R, R.hi.z, {{0, -13}, {1.5f, -12}, {2, -9}, {5, -7}, {8, -3}, {8.5f, 0}}, CEILING);
}
