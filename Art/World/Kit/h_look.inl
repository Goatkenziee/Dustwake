// h_look.inl: a small ray tracer that shows a piece the way a player meets it: on a floor, in a room, beside a person.
// Glass is clear, chrome mirrors, paint chips where the wear channel says so. Nothing in here ends up in the game.
#pragma once
#include "mason.inl"

static const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
enum { FLOOR = SLOTS, WALL, FIGURE, SNOW };  // stage materials
struct Eye { V from, at; float fov = 40; };

inline float fbm(V p, int octaves = 4) { float s = 0, a = .5f; for (int i = 0; i < octaves; i++) { s += a * Noise(p); p = p * 2.03f + V(1.7f, 9.2f, 3.1f); a *= .5f; } return s; }

// Bounding tree over a kit's triangles, nearest child first.
struct Rays {
    struct Node { V lo, hi; int a, n; };
    struct Face { V a, e1, e2; int id, slot; };
    vector<Node> node; vector<Face> face;
    void build(const Kit& k) {
        int n = int(k.t.size()); vector<V> lo(n), hi(n), mid(n); vector<int> id(n);
        for (int i = 0; i < n; i++) { V a = k.v[k.t[i][0]].p, b = k.v[k.t[i][1]].p, c = k.v[k.t[i][2]].p; lo[i] = mn(a, mn(b, c)); hi[i] = mx(a, mx(b, c)); mid[i] = (lo[i] + hi[i]) * .5f; id[i] = i; }
        node.clear(); node.reserve(n * 2); node.push_back({}); vector<array<int, 3>> todo = {{0, 0, n}};
        auto area = [](V a, V b) { V d = mx(b - a, V(0.f)); return d.x * d.y + d.y * d.z + d.z * d.x; };
        while (todo.size()) {
            auto [me, from, to] = todo.back(); todo.pop_back(); V a(1e9f), b(-1e9f), ca(1e9f), cb(-1e9f);
            for (int i = from; i < to; i++) a = mn(a, lo[id[i]]), b = mx(b, hi[id[i]]), ca = mn(ca, mid[id[i]]), cb = mx(cb, mid[id[i]]);
            node[me] = {a - V(1e-3f), b + V(1e-3f), from, to - from}; if (to - from <= 3) continue;
            const int B = 14; float best = 1e30f; int axis = -1, cut = 0; V ext = cb - ca;
            for (int x = 0; x < 3; x++) {
                if (ext[x] < 1e-5f) continue; V bl[B], bh[B]; int bn[B] = {}; for (int i = 0; i < B; i++) bl[i] = V(1e9f), bh[i] = V(-1e9f);
                for (int i = from; i < to; i++) { int q = min(B - 1, int((mid[id[i]][x] - ca[x]) / ext[x] * B)); bn[q]++; bl[q] = mn(bl[q], lo[id[i]]); bh[q] = mx(bh[q], hi[id[i]]); }
                float right[B]; V l(1e9f), h(-1e9f); int c = 0; for (int i = B - 1; i > 0; i--) { l = mn(l, bl[i]); h = mx(h, bh[i]); c += bn[i]; right[i] = c ? area(l, h) * c : 0; }
                l = V(1e9f); h = V(-1e9f); c = 0; for (int i = 0; i + 1 < B; i++) { l = mn(l, bl[i]); h = mx(h, bh[i]); c += bn[i]; float cost = (c ? area(l, h) * c : 0) + right[i + 1]; if (c && c < to - from && cost < best) best = cost, axis = x, cut = i; }
            }
            int m; if (axis < 0) m = (from + to) / 2; else m = int(std::partition(id.begin() + from, id.begin() + to, [&](int i) { return min(B - 1, int((mid[i][axis] - ca[axis]) / ext[axis] * B)) <= cut; }) - id.begin());
            if (m == from || m == to) m = (from + to) / 2;
            int kid = int(node.size()); node.push_back({}); node.push_back({}); node[me].a = kid; node[me].n = 0; todo.push_back({kid, from, m}); todo.push_back({kid + 1, m, to});
        }
        face.resize(n); for (int i = 0; i < n; i++) { auto& f = k.t[id[i]]; V a = k.v[f[0]].p; face[i] = {a, k.v[f[1]].p - a, k.v[f[2]].p - a, id[i], f[3]}; }
    }
    // Nearest hit in (0, far), or any hit. clear: look straight through glass and mesh.
    int hit(V o, V d, float& far, float* u = nullptr, float* v = nullptr, bool any = false, bool clear = false) const {
        V inv(1 / (std::fabs(d.x) < 1e-8f ? 1e-8f : d.x), 1 / (std::fabs(d.y) < 1e-8f ? 1e-8f : d.y), 1 / (std::fabs(d.z) < 1e-8f ? 1e-8f : d.z)); int st[64], n = 0, best = -1; float dist[64];
        auto gate = [&](const Node& q) { V a = (q.lo - o) * inv, b = (q.hi - o) * inv, l = mn(a, b), h = mx(a, b); float t0 = max(max(l.x, l.y), max(l.z, 0.f)), t1 = min(min(h.x, h.y), min(h.z, far)); return t0 <= t1 ? t0 : 1e30f; };
        float g = gate(node[0]); if (g > 1e29f) return -1; st[n] = 0; dist[n++] = g;
        while (n) {
            n--; if (dist[n] >= far) continue; const Node* q = &node[st[n]];
            while (!q->n) { int a = q->a, b = a + 1; float ga = gate(node[a]), gb = gate(node[b]); if (gb < ga) std::swap(a, b), std::swap(ga, gb); if (ga > 1e29f) { q = nullptr; break; } if (gb < 1e29f) { st[n] = b; dist[n++] = gb; } q = &node[a]; }
            if (!q) continue;
            for (int i = q->a; i < q->a + q->n; i++) {
                const Face& f = face[i]; if (clear && (f.slot == GLASS || f.slot == MESH)) continue; V p = cross(d, f.e2); float det = dot(f.e1, p); if (std::fabs(det) < 1e-12f) continue;
                float w = 1 / det; V s = o - f.a; float a = dot(s, p) * w; if (a < 0 || a > 1) continue; V r = cross(s, f.e1); float b = dot(d, r) * w; if (b < 0 || a + b > 1) continue; float z = dot(f.e2, r) * w;
                if (z > 1e-3f && z < far) { far = z; best = f.id; if (u) *u = a, *v = b; if (any) return best; }
            }
        }
        return best;
    }
};

struct Surface { V c, n, glow; float rough, metal; };
inline Surface surface(int slot, int tint, V p, V n, float open, float wear, float grime, float u, float v) {
    static const vector<Paint> ink = inks(); Surface s; s.n = n; const V soot(.055f, .043f, .032f); float a = fbm(p * .04f), b = fbm(p * .33f + V(7.f)), c = Noise(p * 2.3f);
    float dirt = sat(grime * (.55f + 1.1f * a + .5f * b) + (1 - open) * .6f - .14f); auto wobble = [&](float freq, float amount) { V q = p * freq; s.n = unit(n + V(Noise(q), Noise(q + V(31.f)), Noise(q + V(77.f))) * amount); };
    if (slot == FLOOR) {
        int i = int(std::floor(p.x / 30)), j = int(std::floor(p.y / 30)); float x = p.x / 30 - i, y = p.y / 30 - j, g = min(min(x, 1 - x), min(y, 1 - y)) * 30; s.c = (i + j) & 1 ? V(.42f, .39f, .31f) : V(.045f, .062f, .05f); s.c = s.c * (.8f + .4f * Hash(i, j, 5));
        s.c = mix(s.c, V(.13f, .11f, .085f), sat(.35f + 1.2f * a + .5f * b) * .75f); if (g < .15f) s.c = V(.05f, .045f, .04f); s.rough = .32f + .4f * sat(.5f + a + b); s.metal = 0; wobble(.06f, .012f); return s;
    }
    if (slot == WALL) {
        V m = ab(n); float x = m.x > m.y ? p.y : p.x; s.metal = 0;
        if (p.z < 150 && m.z < .5f) { float r = std::floor(p.z / 10), h = x / 20 + (int(r) & 1) * .5f, i = std::floor(h), e = min(min(h - i, 1 - h + i) * 20, min(p.z / 10 - r, 1 - p.z / 10 + r) * 10); s.c = V(.12f, .21f, .13f) * (.75f + .5f * Hash(int(i), int(r), 2)); s.rough = .13f; if (e < .16f) s.c = V(.10f, .095f, .08f), s.rough = .9f; s.c = mix(s.c, soot, sat(.1f + .9f * a + .4f * b) * .7f); s.n = unit(n + (V(Hash(int(i), int(r), 7), Hash(int(i), int(r), 8), Hash(int(i), int(r), 9)) - V(.5f)) * .03f); }
        else { float peel = sat((fbm(p * .07f + V(3.f)) - .13f) * 14); s.c = mix(V(.56f, .52f, .41f), V(.40f, .39f, .35f), peel); s.c = s.c * (.75f + .5f * sat(.5f + a + .5f * b)); s.rough = .8f; }
        return s;
    }
    if (slot == FIGURE) { s.c = V(.23f, .24f, .26f); s.rough = .7f; s.metal = 0; return s; }
    if (slot == SNOW) { s.c = V(.85f, .88f, .93f); s.rough = .9f; s.metal = 0; return s; }
    const Paint& q = ink[slot * 16 + tint]; s.c = q.col; s.rough = q.rough; s.metal = q.metal; s.glow = q.glow; float U = u * 100, W = v * 100, chip;
    switch (slot) {
    case PAINT: chip = sat((wear * 1.1f + .55f * b + .3f * c - .72f) * 6); s.c = s.c * (.86f + .3f * (a + .5f)); wobble(1.1f, .012f); s.c = mix(s.c, V(.17f, .155f, .14f), chip); s.metal = chip * .85f; s.rough = mix(.40f, .5f, chip); break;
    case STEEL: s.c = s.c * (.86f + .10f * Noise(V(U * .15f, W * 9, 3)) + .22f * b); s.rough = .33f + .22f * sat(.4f + b); { float rust = sat((b + .6f * a + grime * .5f - wear * .3f - .52f) * 3.5f); s.c = mix(s.c, V(.16f, .065f, .025f), rust); s.metal = 1 - rust; s.rough = mix(s.rough, .9f, rust); } break;
    case CHROME: { float pit = sat((c + b - .62f + grime * .25f) * 5); s.rough = .10f + .16f * sat(.4f + a + b); s.c = mix(s.c, V(.12f, .07f, .04f), pit); s.metal = 1 - pit; s.rough = mix(s.rough, .8f, pit); } break;
    case IRON: wobble(2.6f, .10f); s.c = s.c * (.8f + .5f * b); s.c = mix(s.c, V(.15f, .065f, .03f), sat((b + .5f * a + grime * .3f - .22f) * 2.2f) * .8f); s.c = mix(s.c, V(.24f, .23f, .22f), wear * .4f); break;
    case BRASS: case COPPER: { float tar = sat(.42f + grime * .5f - wear * .75f + 1.1f * a + .5f * b); s.c = mix(s.c, s.c * V(.36f, .30f, .24f), tar); s.rough = .22f + .30f * tar; } break;
    case ENAMEL: chip = sat((wear * .85f + .7f * b + .3f * c - .80f) * 7); s.c = mix(s.c, V(.045f, .035f, .03f), chip); s.rough = mix(.10f + .25f * dirt, .8f, chip); wobble(.35f, .010f); break;
    case RUBBER: s.c = s.c * (1 + .6f * b) + V(.03f, .028f, .025f) * wear; break;
    case LINEN: { float th = std::sin(U * 40) * std::sin(W * 40); s.c = s.c * (.9f + .1f * th + .18f * a); s.c = mix(s.c, V(.22f, .15f, .07f), sat((grime - .3f) * 1.1f + 1.3f * a + .6f * b - .25f) * .75f); wobble(6, .06f); } break;
    case LEATHER: wobble(2.4f, .11f); s.c = s.c * (.8f + .7f * b) + V(.10f, .06f, .035f) * sat(wear + .8f * c - .5f); break;
    case OAK: case PINE: { float g = fbm(V(U * .035f, W * .75f, 5), 5), ring = std::sin((W * .9f + g * 5) * 2.2f); s.c = s.c * (.80f + .55f * g + .12f * ring); s.n = unit(n + V(Noise(V(U * .1f, W * 6, 1)), Noise(V(U * .1f, W * 6, 9)), 0) * .03f); s.c = mix(s.c, V(.34f, .25f, .15f), sat((wear * .9f + .5f * b + .4f * c - .7f) * 4) * .8f); if (slot == OAK) s.rough = .30f + .3f * sat(.5f + a + b); } break;
    case STONE: s.c = s.c * (.82f + .3f * a + .22f * b + .12f * c); wobble(1.6f, .04f); break;
    case PAPER: s.c = s.c * (.9f + .3f * a); break;
    }
    if (slot != BULB && slot != JAR) { s.c = mix(s.c, soot, dirt * (slot == LINEN ? .35f : .72f)); s.rough = mix(s.rough, .85f, dirt * .8f); s.metal *= 1 - .8f * dirt; } return s;
}

struct Film { int spp = 4; float expose = 1; bool dark = false; };  // dark: night, only the piece's own lamps and a little sky
inline V studio(V d, V sun, V side, bool dark, bool lamps = true) {
    V c = d.z > 0 ? mix(V(.34f, .36f, .385f), V(.50f, .55f, .62f), std::sqrt(d.z)) : mix(V(.34f, .345f, .35f), V(.13f, .12f, .11f), sat(-d.z * 2.5f)); c = c * (dark ? .07f : .80f);
    if (!dark && lamps) { c += V(4.6f, 4.4f, 4.0f) * ease(.93f, .965f, dot(d, sun)); float e = std::fabs(dot(d, unit(cross(side, Z)))); c += V(1.5f, 1.65f, 1.85f) * (ease(.86f, .93f, dot(d, side)) * ease(.16f, .10f, e)) + V(.9f) * ease(.90f, .93f, d.z) * ease(.28f, .22f, std::fabs(d.x)); } return c;
}
inline void shoot(const Kit& k, const string& name, const vector<Eye>& eyes, int W, int H, int cols, Film film = {}) {
    Rays tree; tree.build(k); int rows = (int(eyes.size()) + cols - 1) / cols, FW = W * cols, FH = H * rows; vector<uint8_t> img(size_t(FW) * FH * 3, 20); static const vector<Paint> ink = inks();
    auto plain = [&](int slot, int tint) { return slot == FLOOR ? V(.2f, .19f, .16f) : slot == WALL ? V(.3f, .33f, .25f) : slot == FIGURE ? V(.23f, .24f, .26f) : slot == SNOW ? V(.85f, .88f, .93f) : ink[slot * 16 + tint].col; };
    for (size_t s = 0; s < eyes.size(); s++) {
        Eye e = eyes[s]; V f = unit(e.at - e.from), r = unit(cross(Z, f)), up = cross(f, r), sun = unit(r * -.55f + V(0, 0, .95f) - unit(V(f.x, f.y, 0)) * .55f), side = unit(r * .95f - unit(V(f.x, f.y, 0)) * .15f + V(0, 0, .15f)); float px = 2 * std::tan(e.fov * PI / 360) / H; int X0 = int(s) % cols * W, Y0 = int(s) / cols * H;
        // What a ray sees when it is not worth a full look: colour under a plain light.
        auto glance = [&](V o, V d, float reach, bool lamps = true) { float far = reach; int h = tree.hit(o, d, far, nullptr, nullptr, false, true); if (h < 0) return studio(d, sun, side, film.dark, lamps); auto& t = k.t[h]; const auto& A = k.v[t[0]]; V c = plain(t[3], int(A.c[3] * 15 + .5f)); if (t[3] == BULB) return V(6.f, 6.4f, 6.0f); if (t[3] == JAR) return V(1.6f, .7f, .14f); V n = A.n; if (dot(n, d) > 0) n = -n; return c * (film.dark ? .03f : .30f + .22f * n.z + .75f * max(dot(n, sun), 0.f)) * (.4f + .6f * A.c[0]); };
#pragma omp parallel for schedule(dynamic, 4)
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            uint32_t seed = uint32_t(y * W + x) * 2654435761u ^ uint32_t(s * 77777); auto rnd = [&]() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (seed & 0xffffff) / 16777216.f; }; rnd(); V sum;
            for (int q = 0; q < film.spp; q++) {
                float sx = (x + (q + rnd()) / film.spp - W * .5f) * px, sy = (H * .5f - y - std::fmod(q * .618f + rnd() / film.spp, 1.f)) * px; V d = unit(f + r * sx + up * sy), o = e.from, pass(1.f), got;
                for (int step = 0; step < 14; step++) {
                    float far = 1e5f, bu = 0, bv = 0; int h = tree.hit(o, d, far, &bu, &bv); if (h < 0) { got += pass * studio(d, sun, side, film.dark) * (step ? 1.f : .55f); break; }
                    auto& t = k.t[h]; const auto &A = k.v[t[0]], &B = k.v[t[1]], &C = k.v[t[2]]; float w = 1 - bu - bv; V p = o + d * far, n = unit(A.n * w + B.n * bu + C.n * bv), g = unit(cross(C.p - A.p, B.p - A.p)); if (dot(g, d) > 0) g = -g; if (dot(n, g) < 0) n = -n;
                    auto I = [&](float a, float b, float c) { return a * w + b * bu + c * bv; }; float open = I(A.c[0], B.c[0], C.c[0]), wear = I(A.c[1], B.c[1], C.c[1]), grime = I(A.c[2], B.c[2], C.c[2]), U = I(A.u, B.u, C.u), Vv = I(A.v, B.v, C.v); int slot = t[3], tint = int(A.c[3] * 15 + .5f);
                    if (slot == MESH) { float a = std::fabs(std::fmod(std::fabs(U * 100) + 50, 1.f) - .5f), b = std::fabs(std::fmod(std::fabs(Vv * 100) + 50, 1.f) - .5f); if (max(a, b) < .42f) { o = p + d * .01f; continue; } slot = STEEL; }
                    if (slot == GLASS) {
                        float fr = .045f + .955f * std::pow(1 - std::fabs(dot(n, d)), 5.f), dirt = sat(grime * (.45f + 1.2f * fbm(p * .05f) + .8f * fbm(p * .4f)) + (1 - open) * .5f); V m = d - n * (2 * dot(d, n)); got += pass * glance(p + g * .05f, m, 600) * fr + pass * V(.21f, .22f, .20f) * (dirt * .55f * (film.dark ? .1f : 1.f));
                        pass = pass * V(.90f, .935f, .915f) * ((1 - fr) * (1 - dirt * .62f)); o = p + d * .01f; if (step == 13) got += pass * V(.2f); continue;
                    }
                    Surface m = surface(slot, tint, p, n, open, wear, grime, U, Vv); n = m.n; if (dot(n, d) > -.02f) n = unit(n - d * (dot(n, d) + .02f)); V spot = p + g * .04f, f0 = mix(V(.04f), m.c, m.metal), dif = m.c * (1 - m.metal); float nv = max(-dot(n, d), 0.f), fr = std::pow(1 - nv, 5.f) * (1 - m.rough) * .8f;
                    V l = unit(sun + V(rnd() - .5f, rnd() - .5f, rnd() - .5f) * .22f), light; float nl = dot(n, l);
                    if (!film.dark && nl > 0) { float reach = 900; if (tree.hit(spot, l, reach, nullptr, nullptr, true, true) < 0) { V hv = unit(l - d); float al = m.rough * m.rough, dn = std::pow(max(dot(n, hv), 0.f), 2.f) * (al * al - 1) + 1, sp = min(al * al / (PI * dn * dn), 30.f) * .25f; light += (dif * .95f + f0 * (sp * 2.2f)) * V(1.25f, 1.17f, 1.05f) * nl; } }
                    for (auto& a : k.lamps) { V to = a.at - spot; float far2 = len(to), q2; V lt = to / far2; q2 = dot(n, lt); if (q2 <= 0 || (a.kind == "spot" && dot(-lt, unit(a.aim)) < .72f)) continue; float reach = far2 - 6; if (tree.hit(spot, lt, reach, nullptr, nullptr, true, true) < 0) light += dif * V(1, 1.05f, .98f) * (q2 * (film.dark ? 26000.f : 9000.f) / (far2 * far2 + 900)); }
                    V tx = unit(cross(std::fabs(n.z) < .9f ? Z : X, n)), ty = cross(n, tx); for (int a = 0; a < 2; a++) { float an = 2 * PI * rnd(), rr = std::sqrt((a + rnd()) * .5f); V dir = tx * (rr * std::cos(an)) + ty * (rr * std::sin(an)) + n * std::sqrt(1 - rr * rr); light += dif * glance(spot, dir, 260, false) * .5f; }
                    if (m.metal > .1f || m.rough < .62f) { V j = V(rnd() - .5f, rnd() - .5f, rnd() - .5f) * (m.rough * m.rough * 1.9f), mir = unit(d - n * (2 * dot(d, n)) + j); if (dot(mir, g) < .01f) mir = unit(mir + g * (.02f - dot(mir, g))); light += (f0 + V(fr)) * glance(spot, mir, 900) * (1 - .45f * m.rough); }
                    got += pass * (light + m.glow); break;
                }
                for (int c = 0; c < 3; c++) got[c] = min(got[c], 6.f); sum += got;
            }
            for (int c = 0; c < 3; c++) { float g = sum[c] / film.spp * film.expose * .62f; g = g * (2.51f * g + .03f) / (g * (2.43f * g + .59f) + .14f); img[(size_t(Y0 + y) * FW + X0 + x) * 3 + c] = uint8_t(clampf(std::pow(sat(g), 1 / 2.2f) * 255 + .5f, 0, 255)); }
        }
    }
    string part = "Saved/Kit/h_part_" + name + ".tmp", path = "Saved/Kit/look/" + name + ".ppm"; FILE* o = fopen(part.c_str(), "wb"); if (!o) return; fprintf(o, "P6\n%d %d\n255\n", FW, FH); fwrite(img.data(), 1, img.size(), o); fclose(o); remove(path.c_str()); rename(part.c_str(), path.c_str());
}

// ------------------------------------------------------------------------------------------------ the stage
inline const Kit& person() {  // 180 cm, for scale
    static Kit k; if (k.t.size()) return k; Mesh m; const char* cache = "Saved/Kit/h_person.bin"; FILE* f = fopen(cache, "rb");
    if (f) { int h[2]; fread(h, 4, 2, f); m.p.resize(h[0]); m.t.resize(h[1]); fread(m.p.data(), 12, h[0], f); fread(m.t.data(), 12, h[1], f); fclose(f); }
    else { Body b; if (!b.load("Saved/Crew/manny.body")) return k; m = reduce(b.m, 7000); f = fopen(cache, "wb"); int h[2] = {int(m.p.size()), int(m.t.size())}; fwrite(h, 4, 2, f); fwrite(m.p.data(), 12, h[0], f); fwrite(m.t.data(), 12, h[1], f); fclose(f); }
    m.face_normals(); k.use(FIGURE); for (size_t i = 0; i < m.p.size(); i++) k.put(m.p[i], m.n[i], 0, 0, 0); for (auto& t : m.t) k.t.push_back({t[0], t[1], t[2], FIGURE}); return k;
}
struct Stage : Kit {
    Stage() { use(FLOOR, 0, 0); }
    Stage& ground(float z = 0, float r = 900) { use(FLOOR, 0, 0); face(V(-r, -r, z), V(r, -r, z), V(r, r, z), V(-r, r, z)); return *this; }
    // A wall along x with its room side at y = at_ and its body towards -y (thick < 0: towards +y). doors run from bottom left over the top to bottom right, in x,z; windows are closed rings.
    Stage& wall_x(float at_, float thick, float x0, float x1, float high, const vector<Ring>& doors = {}, const vector<Ring>& windows = {}) { return wall(axes(V(0, at_, 0), X, Z, Y * (thick < 0 ? 1.f : -1.f)), std::fabs(thick), x0, x1, high, doors, windows); }
    Stage& wall_y(float at_, float thick, float y0, float y1, float high, const vector<Ring>& doors = {}, const vector<Ring>& windows = {}) { return wall(axes(V(at_, 0, 0), Y, Z, X * (thick < 0 ? 1.f : -1.f)), std::fabs(thick), y0, y1, high, doors, windows); }  // room side at x = at_, body towards -x
    Stage& wall(const Pose& p, float thick, float a, float b, float high, const vector<Ring>& doors, const vector<Ring>& windows) { use(WALL, 0, 0); auto h = into(p); Ring o = {{a, 0}}; for (auto& d : doors) o.insert(o.end(), d.begin(), d.end()); o.push_back({b, 0}); o.push_back({b, high}); o.push_back({a, high}); prism(o, 0, thick, 0, windows); return *this; }
    Stage& someone(V p, float yaw) { add(person(), turn(p, yaw)); return *this; }
    Stage& put_in(const Kit& k, const Pose& p = Pose()) { add(k, p); return *this; }
};
