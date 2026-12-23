// outside.inl: what the building looks like from outside, and what the broken floors look like where they broke.
// A room is only ever the inside of a box. Wherever somebody can look over a roof or through a hole, the other side has to be built as well.
#pragma once
inline float over(const Room& r, V p) {  // height of the ceiling above a place, vaults too
    float H = r.hi.z - r.lo.z; if (r.spring <= 0) return r.hi.z; bool alongx = r.hi.x - r.lo.x > r.hi.y - r.lo.y; float span_ = alongx ? r.hi.y - r.lo.y : r.hi.x - r.lo.x, rise = H - r.spring, rad = (span_ * span_ / 4 + rise * rise) / (2 * rise), t = (alongx ? p.y - r.lo.y : p.x - r.lo.x) - span_ / 2;
    return r.lo.z + H - rad + std::sqrt(max(rad * rad - t * t, 0.f));
}
// Rain on a wall: dark runs from the top, lighter where the wind keeps it dry.
inline Stain rained(const Room& R, float top) { return [&R, top](V p, V, float* c) { float a = fbm(p * .0023f + R.seed), b = fbm(V((p.x + p.y) * .021f, 0, p.z * .0016f) + R.seed * 2.f), d = max(0.f, top - p.z); c[0] = sat(.36f + a * .75f + .22f * std::exp(-d / 60)); c[1] = sat(.42f + b * .9f + .35f * std::exp(-d / 140)); c[2] = sat(.10f + b * .5f); c[3] = sat(.5f + a); }; }
// The outer face of one wall, `deep` behind the inner one, with the holes of its windows, and a stone coping that keeps the rain off.
inline void outer(Shell& M, const Room& R, int s, float z0, float z1, float deep, int slot, bool coping = true) {
    int id = int(&R - &rooms[0]); Side W = side(R, s); V o = W.o - W.n * deep - W.u * deep; o.z = 0; float L = W.L + 2 * deep; vector<Poly> cuts; vector<float> mu = {0, L}, mv = {z0, z1};
    for (auto& d : doors) { bool a = d.a == id && (d.axis ? s == 3 : s == 1), b = d.b == id && (d.axis ? s == 2 : s == 0); if (!a && !b) continue; Poly q = outline(d, EDGE); float u = (d.axis ? d.x - R.lo.x : d.y - R.lo.y) + deep, x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (auto& p : q) { p.x += u; p.y += d.z; x0 = min(x0, p.x); x1 = max(x1, p.x); y0 = min(y0, p.y); y1 = max(y1, p.y); } if (y1 < z0 || y0 > z1) continue; if (area(q) < 0) std::reverse(q.begin(), q.end()); cuts.push_back(q); for (float m : {x0, x1}) mu.push_back(m); for (float m : {y0, y1}) if (m > z0 + .5f && m < z1 - .5f) mv.push_back(m); }
    M.layer++; M.panel(M.sheet(L, z1 - z0), Shell::lines(mu, 130), Shell::lines(mv, 130), cuts, [&](float u, float v, V& p, V& n) { p = o + W.u * u + V(0, 0, v); n = W.n * -1.f; }, [slot](float, float) { return slot; }, rained(R, z1), [&](float u, float v) { return P2{(W.u.x > .5f ? R.lo.x : R.lo.y) + u, -v}; });
    if (coping) { V a = o + V(0, 0, z1); push(M, MARBLE, a, a + W.u * L, W.n * -1.f, {{-48, 9}, {6, 5}, {7, 4}, {7, -3}, {5, -6}, {0, -8}}, rained(R, z1), 130); }
}
// A bent rod, six-sided.
inline void rod(Shell& M, int slot, const vector<V>& path, float r, const Stain& stain) {
    vector<vector<V>> ring, nor; for (size_t i = 0; i < path.size(); i++) { V d = unit(path[min(i + 1, path.size() - 1)] - path[i ? i - 1 : 0]), a = unit(cross(d, std::fabs(d.z) < .8f ? V(0, 0, 1) : V(1, 0, 0))), b = cross(d, a); vector<V> p, n; for (int k = 0; k <= 6; k++) { float q = 2 * PI * k / 6; V m = a * std::cos(q) + b * std::sin(q); n.push_back(m); p.push_back(path[i] + m * r); } ring.push_back(p); nor.push_back(n); }
    for (size_t i = 0; i + 1 < ring.size(); i++) M.between(slot, ring[i], ring[i + 1], nor[i], nor[i + 1], stain, len(path[i + 1] - path[i]), true);
}
// The torn edge of a floor that fell in: plaster below, concrete in the middle, the finish on top, and the iron that still hangs on.
inline void rims(Shell& M, const Room& R) {
    int which = 0; for (auto& h : holes) { which++; if (h.z1 > 600 || R.lo.z < h.z0 || R.lo.z > h.z1) continue; P2 c; for (auto& p : h.shape) c = c + p * (1.f / h.shape.size()); if (c.x < R.lo.x || c.x > R.hi.x || c.y < R.lo.y || c.y > R.hi.y) continue;
        const Room* low = nullptr; for (auto& r : rooms) if (r.hi.z > h.z0 && r.hi.z < h.z1 && c.x > r.lo.x && c.x < r.hi.x && c.y > r.lo.y && c.y < r.hi.y) low = &r; if (!low) continue; size_t E = h.shape.size();
        vector<P2> ring; for (size_t i = 0; i < E; i++) { P2 a = h.shape[i], b = h.shape[(i + 1) % E]; int n = max(1, int(len(b - a) / 7)); for (int k = 0; k < n; k++) ring.push_back(a + (b - a) * (float(k) / n)); } size_t N = ring.size();
        const int K = 7; static const float F[K] = {0, .06f, .09f, .30f, .55f, .82f, 1}, Out[K] = {0, 1.5f, 5, 12, 9, 5, 0}; vector<vector<V>> row(K), nor(K);
        for (int k = 0; k < K; k++) for (size_t i = 0; i < N; i++) { P2 q = ring[i]; V in = unit(V(c.x - q.x, c.y - q.y, 0)); float z = mix(R.lo.z, over(*low, V(q.x, q.y, 0)), F[k]), j = fbm(V(q.x * .035f, q.y * .035f, z * .06f) + V(which * 3.7f, 0, 0)), f = fbm(V(q.x * .13f, q.y * .13f, z * .17f) + V(0, which * 5.1f, 0)); float o = Out[k] * sat(.55f + j * 1.4f) + (Out[k] > 2 ? f * 5 : 0); row[k].push_back(V(q.x, q.y, z + (k && k < K - 1 ? f * 1.6f : 0)) + in * o); }
        for (int k = 0; k < K; k++) for (size_t i = 0; i < N; i++) { V a = row[k][(i + 1) % N] - row[k][(i + N - 1) % N], b = row[min(k + 1, K - 1)][i] - row[max(k - 1, 0)][i], n = unit(cross(a, b)), in = unit(V(c.x, c.y, row[k][i].z) - row[k][i]); nor[k].push_back(dot(n, in) < 0 ? -n : n); } for (int k = 0; k < K; k++) row[k].push_back(row[k][0]), nor[k].push_back(nor[k][0]);
        Stain torn = [&](V p, V, float* q) { q[0] = 1; q[1] = sat(.34f + .5f * fbm(p * .03f)); q[2] = .35f; q[3] = sat(.5f + fbm(p * .05f)); }; for (int k = 0; k + 1 < K; k++) M.between(k ? CONCRETE_WALL : STYLE[R.style].floor, row[k], row[k + 1], nor[k], nor[k + 1], torn, len(row[k][0] - row[k + 1][0]) + 2, true);
        // reinforcement, both ways
        Stain rust = [&](V p, V, float* q) { q[0] = 1; q[1] = sat(.4f + fbm(p * .1f)); q[2] = .1f; q[3] = .5f; };
        for (int way = 0; way < 2; way++) for (int g = -12; g <= 12; g++) { float at = (way ? c.x : c.y) + g * 23.f + 4 * Hash(g, which, way); vector<float> x; for (size_t i = 0; i < E; i++) { P2 a = h.shape[i], b = h.shape[(i + 1) % E]; float s = way ? a.x : a.y, t = way ? b.x : b.y; if ((s < at) == (t < at)) continue; float k = (at - s) / (t - s); x.push_back(way ? mix(a.y, b.y, k) : mix(a.x, b.x, k)); } if (x.size() < 2) continue; float lo = min(x[0], x[1]), hi = max(x[0], x[1]);
            for (int e = 0; e < 2; e++) { float r1 = Hash(g, which * 7 + e, 11 + way), r2 = Hash(g, which * 5 + e, 23 + way), r3 = Hash(g, which * 3 + e, 41 + way); if (r1 < .18f) continue; float l = min(12 + 46 * r1 * r1, (hi - lo) * .42f), d = e ? -1.f : 1.f, from = (e ? hi : lo) - d * 9, z = R.lo.z - 7 - way * 2.f; vector<V> path; for (int k = 0; k <= 5; k++) { float t = k / 5.f, u = from + d * (9 + l) * t, side_ = (r3 - .5f) * 14 * t * t, drop = (r2 * 1.5f - .2f) * l * .8f * t * t; path.push_back(way ? V(at + side_, u, z - drop) : V(u, at + side_, z - drop)); } rod(M, ROOF_IRON, path, .85f, rust); } } }
}
// The big rooms stand higher than the roofs round them; the yards and the glass corridor look at their outsides. The old chimney is what one finds the way by.
inline void outsides(Shell& M, const Room& R) {
    auto all = [&](std::initializer_list<int> sides, float z0, float z1, float deep, int slot) { for (int s : sides) outer(M, R, s, z0 * 100, z1 * 100, deep, slot); }; const string& n = R.name; const vector<P2> cap = {{0, -40}, {3, -39}, {5, -34}, {6, -26}, {12, -22}, {20, -16}, {22, -8}, {22, 0}, {-60, 6}, {-60, -4}, {-30, -4}};
    if (n == "Court") { cornice(M, R, R.hi.z, cap, MARBLE); for (int s = 0; s < 4; s++) outer(M, R, s, 830, R.hi.z, 30, BRICK_RED, false); }
    else if (n == "Terrace" || n == "CoalYard") { cornice(M, R, R.hi.z, cap, MARBLE, n == "Terrace" ? 9 : 15); outer(M, R, 0, n == "Terrace" ? 480.f : 0.f, R.hi.z, 30, BRICK_RED, false); }   // boiler house and chapel stand higher than the terrace
    else if (n == "Nursery") all({0}, 4.8f, 9.2f, 30, BRICK_RED);
    else if (n == "Admissions") { all({0, 1}, 6.4f, 12.1f, 30, BRICK_RED); all({2, 3}, 4.4f, 12.1f, 30, BRICK_RED); }
    else if (n == "Sorting") { all({0}, 8.3f, 13.9f, 55, BRICK_WORKS); all({2, 3}, 0, 13.9f, 55, BRICK_WORKS); all({1}, 12, 13.9f, 30, BRICK_WORKS); }
    else if (n == "Stacks") { all({0, 1, 2, 3}, 0, 13.1f, 55, WALL_IRON); }
    else if (n == "Chapel") { all({2}, 6, 15.6f, 30, BRICK_RED); all({0, 1, 3}, 0, 15.6f, 30, BRICK_RED); }
    else if (n == "Boiler") { all({0, 1, 2, 3}, 0, 11.0f, 30, BRICK_WORKS);
        auto s = rained(R, 3400); turned(M, BRICK_WORKS, V(-1010, 4560, 0), {{255, 0}, {255, 560}, {238, 585}, {232, 600}, {196, 1700}, {168, 2900}, {171, 2905}, {178, 2930}, {178, 2985}, {168, 3000}, {166, 3120}, {186, 3150}, {192, 3165}, {192, 3225}, {180, 3240}, {120, 3240}, {120, 3100}}, s, 36); }
}
