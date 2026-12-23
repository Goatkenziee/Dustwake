// Forge, part 4: materials. A coat looks at a Spot (place, direction, curvature, hollows, sky) and answers with a Matter
// (colour, roughness, metal, height, heat, glow). Materials are laid over one another the way they get onto the real thing:
// bare metal, coating, wear, dirt, one repair. Lengths are centimetres, colours are linear light.

struct Spot {
    V p, n, g;                 // place in the asset's space, sculpted direction, direction of the game mesh
    float edge, bend;          // curvature felt at 0.4 mm and 1.9 mm: above 0 on edges, below 0 in corners, about -1..1
    float pit, sky;            // open air nearby (small hollows) and far (rays), 1 = open
    float gap, thick;          // distance to the next piece, up to 0.25 cm; thickness of the part, 0..1 for 0..2 cm
    float px;                  // size of a texel in cm
    int piece, part;
};
struct Matter { V col = V(.2f); float rough = .5f, metal = 0, high = 0, heat = 0, glow = 0, mask = 0; };
typedef function<void(const Spot&, Matter&)> Coat;
inline Matter matter(V col, float rough, float metal = 0) { Matter s; s.col = col; s.rough = rough; s.metal = metal; return s; }
inline void lay(Matter& s, const Matter& o, float a) { a = sat(a); s.col = mix(s.col, o.col, a); s.rough = mix(s.rough, o.rough, a); s.metal = mix(s.metal, o.metal, a); s.high += o.high * a; }
inline float ramp(float a, float b, float v) { return sat((v - a) / (b - a)); }
inline float gray(V c) { return c.x * .21f + c.y * .72f + c.z * .07f; }

// ---- noise. All of it lives in space, so nothing breaks at a seam of the unwrap.
inline __m256i hash8(int x, int y, int z, int seed) {
    const __m256i ox = _mm256_setr_epi32(0, 1, 0, 1, 0, 1, 0, 1), oy = _mm256_setr_epi32(0, 0, 1, 1, 0, 0, 1, 1), oz = _mm256_setr_epi32(0, 0, 0, 0, 1, 1, 1, 1);
    __m256i h = _mm256_add_epi32(_mm256_add_epi32(_mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(x), ox), _mm256_set1_epi32(374761393)), _mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(y), oy), _mm256_set1_epi32(668265263))), _mm256_add_epi32(_mm256_mullo_epi32(_mm256_add_epi32(_mm256_set1_epi32(z), oz), _mm256_set1_epi32(1274126177)), _mm256_set1_epi32(seed * 1911520717)));
    h = _mm256_mullo_epi32(_mm256_xor_si256(h, _mm256_srli_epi32(h, 15)), _mm256_set1_epi32(int(2246822519u))); h = _mm256_mullo_epi32(_mm256_xor_si256(h, _mm256_srli_epi32(h, 13)), _mm256_set1_epi32(int(3266489917u))); return _mm256_xor_si256(h, _mm256_srli_epi32(h, 16));
}
inline float grit(V p, int seed = 0) {  // smooth noise, about -1..1
    float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); V f(p.x - fx, p.y - fy, p.z - fz); __m256i h = hash8(int(fx), int(fy), int(fz), seed), k = _mm256_set1_epi32(1023); const __m256 s = _mm256_set1_ps(1 / 511.5f), one = _mm256_set1_ps(1);
    auto g = [&](__m256i v) { return _mm256_fmsub_ps(_mm256_cvtepi32_ps(_mm256_and_si256(v, k)), s, one); }; auto two = [](float a) { return _mm256_setr_ps(a, a - 1, a, a - 1, a, a - 1, a, a - 1); };
    __m256 d = _mm256_fmadd_ps(g(h), two(f.x), _mm256_fmadd_ps(g(_mm256_srli_epi32(h, 10)), _mm256_setr_ps(f.y, f.y, f.y - 1, f.y - 1, f.y, f.y, f.y - 1, f.y - 1), _mm256_mul_ps(g(_mm256_srli_epi32(h, 20)), _mm256_setr_ps(f.z, f.z, f.z, f.z, f.z - 1, f.z - 1, f.z - 1, f.z - 1))));
    auto q = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); }; float u = q(f.x), v = q(f.y), w = q(f.z), a = 1 - u, b = 1 - v, c = 1 - w;
    __m256 r = _mm256_mul_ps(d, _mm256_mul_ps(_mm256_setr_ps(a, u, a, u, a, u, a, u), _mm256_setr_ps(b * c, b * c, v * c, v * c, b * w, b * w, v * w, v * w))); __m128 t = _mm_add_ps(_mm256_castps256_ps128(r), _mm256_extractf128_ps(r, 1)); t = _mm_hadd_ps(t, t); return _mm_cvtss_f32(_mm_hadd_ps(t, t)) * 1.75f;
}
inline float cloud(V p, int octaves = 4, int seed = 0) { float s = 0, a = .55f; for (int i = 0; i < octaves; i++) { s += grit(p, seed + i) * a; a *= .52f; p = V(p.y * 1.21f + p.x * 1.63f + 3.1f, p.y * 1.61f - p.x * 1.23f + 1.7f, p.z * 2.03f + 5.3f); } return s; }
inline uint32_t rnd(int x, int y, int z) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 1274126177u; h = (h ^ h >> 15) * 2246822519u; h = (h ^ h >> 13) * 3266489917u; return h ^ h >> 16; }
inline float chance(uint32_t& h) { h = h * 1664525u + 1013904223u; return (h >> 8) / 16777216.f; }
struct Pebble { float a, b; uint32_t id; };  // distance to the nearest and second nearest seed, in cells
inline Pebble pebbles(V p, int seed = 0) {
    int x = int(std::floor(p.x)), y = int(std::floor(p.y)), z = int(std::floor(p.z)); Pebble r = {9, 9, 0}; for (int k = -1; k < 2; k++) for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { uint32_t h = rnd(x + i + seed * 57, y + j, z + k); float d = len2(V(x + i + (h & 1023) / 1023.f, y + j + (h >> 10 & 1023) / 1023.f, z + k + (h >> 20 & 1023) / 1023.f) - p); if (d < r.a) { r.b = r.a; r.a = d; r.id = h; } else r.b = min(r.b, d); }
    r.a = std::sqrt(r.a); r.b = std::sqrt(r.b); return r;
}
inline void flat_on(const Spot& s, float& u, float& v, int& face) { V a = ab(s.g); if (a.x >= a.y && a.x >= a.z) { u = s.p.y; v = s.p.z; face = s.g.x > 0 ? 0 : 1; } else if (a.y >= a.z) { u = s.p.x; v = s.p.z; face = s.g.y > 0 ? 2 : 3; } else { u = s.p.x; v = s.p.y; face = s.g.z > 0 ? 4 : 5; } }
// Hairlines and gouges: cell = spacing in cm, wide = line width in cm, share = how many cells hold one, lean/spread = direction in radians. 0..1
inline float scratch(const Spot& s, float cell, float wide, float share, float lean = .3f, float spread = 3, int seed = 0) {
    float u, v, best = 0; int face; flat_on(s, u, v, face); float X = u / cell, Y = v / cell; int i = int(std::floor(X)), j = int(std::floor(Y)); float w = max(wide, s.px * .8f) / cell, dim = min(1.f, wide / (s.px * .8f));
    for (int b = -1; b < 2; b++) for (int a = -1; a < 2; a++) { uint32_t h = rnd(i + a, j + b, face + seed * 13); if (chance(h) > share) continue; float cx = i + a + chance(h), cy = j + b + chance(h), g = lean + (chance(h) - .5f) * spread, l = .25f + .75f * chance(h), c = std::cos(g), n = std::sin(g), dx = X - cx, dy = Y - cy, t = dx * c + dy * n, o = dy * c - dx * n + (chance(h) - .5f) * .5f * t * t, e = 1 - std::fabs(t) / l; if (e <= 0) continue; best = max(best, sat(1.4f - std::fabs(o) / (w * (.4f + .6f * std::sqrt(e)))) * (.35f + .65f * chance(h)) * min(1.f, e * 3)); }
    return best * dim;
}
inline float specks(const Spot& s, float cell, float share, int seed = 0) { float u, v; int face; flat_on(s, u, v, face); Pebble q = pebbles(s.p / cell, seed); uint32_t h = q.id ^ 0x9e3779b9u; return chance(h) < share ? sat(1.3f - q.a / (.12f + .3f * chance(h))) : 0; }  // round spots, 0..1

// ---- photographs. Real surfaces, laid on from three sides in space, so that no seam of the unwrap shows in them. photos.py makes the files;
// on a machine without them everything is painted by the formulas alone.
inline float lum(V c) { return c.x * .3f + c.y * .6f + c.z * .1f; }
struct Photo {
    struct Level { int n; vector<float> px; }; vector<Level> l; float mean[6] = {1, 1, 1, 0, 0, 0};
    explicit Photo(const char* name) {
        FILE* f = fopen(("Saved/Forge/photo/" + string(name) + ".raw").c_str(), "rb"); if (!f) return; int n = 0; if (fread(&n, 4, 1, f) != 1 || fread(mean, 4, 6, f) != 6 || n < 2 || n > 8192) { fclose(f); return; } vector<uint8_t> b(size_t(n) * n * 6); bool all = fread(b.data(), 1, b.size(), f) == b.size(); fclose(f); if (!all) return;
        float lin[256]; for (int i = 0; i < 256; i++) lin[i] = std::pow(i / 255.f, 2.2f); Level a; a.n = n; a.px.resize(b.size()); for (size_t i = 0; i < b.size(); i++) a.px[i] = i % 6 < 3 ? lin[b[i]] : b[i] / 255.f; l.push_back(std::move(a));
        while (l.back().n > 16) { const Level& p = l.back(); Level q; q.n = p.n / 2; q.px.resize(size_t(q.n) * q.n * 6); for (int y = 0; y < q.n; y++) for (int x = 0; x < q.n; x++) for (int k = 0; k < 6; k++) { auto at = [&](int X, int Y) { return p.px[(size_t(Y) * p.n + X) * 6 + k]; }; q.px[(size_t(y) * q.n + x) * 6 + k] = (at(x * 2, y * 2) + at(x * 2 + 1, y * 2) + at(x * 2, y * 2 + 1) + at(x * 2 + 1, y * 2 + 1)) * .25f; } l.push_back(std::move(q)); }
    }
    void add(float u, float v, float w, int level, float* o) const {
        const Level& L = l[level]; u = (u - std::floor(u)) * L.n - .5f; v = (v - std::floor(v)) * L.n - .5f; int x = int(std::floor(u)), y = int(std::floor(v)); u -= x; v -= y; int m = L.n - 1; const float *a = &L.px[(size_t(y & m) * L.n + (x & m)) * 6], *b = &L.px[(size_t(y & m) * L.n + (x + 1 & m)) * 6], *c = &L.px[(size_t(y + 1 & m) * L.n + (x & m)) * 6], *d = &L.px[(size_t(y + 1 & m) * L.n + (x + 1 & m)) * 6];
        for (int k = 0; k < 6; k++) o[k] += w * ((a[k] * (1 - u) + b[k] * u) * (1 - v) + (c[k] * (1 - u) + d[k] * u) * v);
    }
};
struct Real { V col = V(1.f); float rough = 0, high = 0, metal = 0, lum_ = 1; };  // colour as a multiple of the picture's mean; the others around 0
// cm: how much of the world the picture covers. along: where its rows run.
inline Real real(const Photo& P, const Spot& s, float cm, V along = V(1, 0, 0), int seed = 0) {
    Real r; if (P.l.empty()) return r; V a = unit(along), b = std::fabs(a.z) < .9f ? unit(cross(V(0, 0, 1), a)) : V(0, 1, 0), c = cross(a, b); float w[3] = {std::fabs(dot(s.g, a)), std::fabs(dot(s.g, b)), std::fabs(dot(s.g, c))}, t = 0; for (float& x : w) { x = x * x * x; x *= x; t += x; }
    float o[6] = {}, x = dot(s.p, a) / cm + seed * .377f, y = dot(s.p, b) / cm + seed * .619f, z = dot(s.p, c) / cm + seed * .173f; int level = clampf(std::log2(max(1.f, s.px * P.l[0].n / cm)) + .3f, 0, float(P.l.size() - 1)); if (w[0] > .01f * t) P.add(y + .31f, z, w[0] / t, level, o); if (w[1] > .01f * t) P.add(x, z + .57f, w[1] / t, level, o); if (w[2] > .01f * t) P.add(x, y, w[2] / t, level, o);
    r.col = V(o[0] / max(P.mean[0], .004f), o[1] / max(P.mean[1], .004f), o[2] / max(P.mean[2], .004f)); r.rough = o[3] - P.mean[3]; r.high = o[4] - P.mean[4]; r.metal = o[5]; r.lum_ = lum(V(o[0], o[1], o[2])) / max(lum(V(P.mean[0], P.mean[1], P.mean[2])), .004f); return r;
}
inline V tone(V c, const Real& r, float much) { return V(c.x * mix(1.f, r.col.x, much), c.y * mix(1.f, r.col.y, much), c.z * mix(1.f, r.col.z, much)); }
inline V shade(V c, const Real& r, float much) { return c * mix(1.f, r.lum_, much); }          // only its light and dark
// Small cuts and wiped marks, as every hard thing has them after a week outside.
inline void handled(Matter& k, const Spot& s, float much = 1, V dir = V(1, 0, 0)) {
    static const Photo C("cut"), W("wipe"); if (C.l.empty()) return; Real c = real(C, s, 9.5f, dir, 3), c2 = real(C, s, 4.1f, dir, 11), w = real(W, s, 13, dir, 5); float a = sat(ramp(1.8f, 6, c.lum_) + .6f * ramp(2.2f, 6, c2.lum_)) * much, b = (min(w.lum_, 3.5f) - 1) * much;
    k.rough = clampf(k.rough + b * .052f + a * .13f, .05f, 1); k.col = k.col * (1 + a * .28f + b * .025f); k.high -= a * .0006f;
}

// ---- wear and dirt
inline float rubbed(const Spot& s, float much, float size = 1) {  // 0..1 where hands, straps and tables have worked: outer edges first, then high ground
    float n = cloud(s.p * (1.7f / size), 4, 11), f = grit(s.p * 9, 12); return ramp(.12f, .5f, max(s.edge, 0.f) * .95f + max(s.bend, 0.f) * .7f + n * .28f + f * .08f + (much - .5f) * .9f - (1 - s.pit) * .8f - ramp(.05f, 0, s.gap) * .3f);
}
inline float hollow(const Spot& s) { return sat(ramp(.92f, .35f, s.pit) * .75f + ramp(-.02f, -.45f, s.edge) * .5f + ramp(-.02f, -.4f, s.bend) * .5f + ramp(.09f, 0, s.gap) * .55f); }  // 0..1 where dirt gathers
inline void grime(Matter& k, const Spot& s, float much, float oily = .4f) {
    float n = cloud(s.p * 2.6f, 4, 21), a = sat(hollow(s) * (1.1f + .7f * n) + ramp(.7f, .25f, s.sky) * .35f + ramp(.15f, .7f, n) * .22f) * much; float wet = ramp(-.1f, .5f, grit(s.p * 1.3f, 22) + oily - .4f);
    lay(k, matter(mix(V(.060f, .046f, .033f), V(.020f, .015f, .011f), wet) * (1 + .4f * grit(s.p * 14, 23)), mix(.78f, .26f, wet)), a * .88f); k.high += a * (1 - wet) * .0016f * (1 + grit(s.p * 30, 24));
}
inline void dusting(Matter& k, const Spot& s, float much, V col = V(.33f, .27f, .20f)) {
    float up = ramp(.25f, .95f, s.n.z), lee = hollow(s), n = cloud(s.p * 1.1f, 4, 31) * .5f + grit(s.p * 17, 32) * .22f; float a = sat((up * .5f + lee * .45f * (.4f + up)) * (1 + n * 1.6f) - max(s.edge, 0.f) * .8f - .1f) * much; lay(k, matter(col * (1 + .15f * grit(s.p * 25, 33)), .93f), a * .8f);
}
inline void rain(Matter& k, const Spot& s, float much, V col = V(.10f, .075f, .052f)) {  // dried runs on upright faces
    float up = 1 - std::fabs(s.g.z); float a = ramp(.12f, .55f, grit(V(s.p.x * 3.7f + grit(s.p * .8f, 42) * .5f, s.p.y * 3.7f, s.p.z * .28f), 41) + .3f * grit(V(s.p.x * 11, s.p.y * 11, s.p.z * .5f), 43)) * up * up * much; lay(k, matter(col, .7f), a * .35f); k.rough = mix(k.rough, .62f, a * .4f);
}
inline void polish(Matter& k, const Spot& s, V at, float reach, float much) {  // where fingers rest: smoother, a little brighter
    float a = ramp(1, .25f, len(s.p - at) / reach + .22f * cloud(s.p * 1.9f, 3, 51)) * much * ramp(.3f, .9f, s.pit); k.rough = mix(k.rough, k.rough * .55f + .03f, a); k.col = k.col * (1 + .3f * a); }
inline void soot(Matter& k, const Spot& s, float a) { a = sat(a * (1 + .55f * cloud(s.p * 1.5f, 4, 61)) + a * hollow(s) * .5f); lay(k, matter(V(.022f, .020f, .019f) * (1 + .5f * grit(s.p * 8, 62)), .88f), a * .93f); k.metal *= 1 - .5f * a; }
inline void smear(Matter& k, const Spot& s, float much) { float a = ramp(.05f, .6f, cloud(V(s.p.x * .7f, s.p.y * 1.4f, s.p.z * 1.4f), 4, 71)) * much; k.rough = mix(k.rough, .24f, a * .7f); k.col = k.col * (1 - .22f * a); }  // a film of oil
inline V tint(float t) {  // colours of steel that has been hot: 0 none, .25 straw, .45 brown, .6 purple, .75 blue, 1 pale grey blue
    static const V c[8] = {V(.50f, .48f, .46f), V(.52f, .43f, .27f), V(.50f, .33f, .13f), V(.36f, .17f, .10f), V(.24f, .10f, .20f), V(.085f, .11f, .30f), V(.16f, .25f, .36f), V(.30f, .32f, .33f)}; t = sat(t) * 7; int i = min(int(t), 6); return mix(c[i], c[i + 1], t - i);
}
// Text and drawings: ink that has sat there for years. d = distance to the line in cm (below 0 inside)
inline void ink(Matter& k, const Spot& s, float d, V col, float keep = .75f, float rough = .62f) { float a = ramp(s.px * .6f, -s.px * .6f, d); if (a <= 0) return; float n = cloud(s.p * 5, 4, 81) * .6f + grit(s.p * 26, 82) * .3f - max(s.edge, 0.f) * .5f; a *= ramp(-.12f, .1f, keep - .5f + n * .75f); lay(k, matter(col * (1 + .1f * grit(s.p * 9, 83)), rough), a * .94f); k.high += a * .0014f; }

// ---- materials
// Bare steel, ground along `dir`. dull 0 = bright, 1 = brown and old.
inline Matter raw_steel(const Spot& s, V dir = V(1, 0, 0), float dull = .35f) {
    dir = unit(dir - s.g * dot(dir, s.g)); V o = cross(s.g, dir); float a = dot(s.p, dir), b = dot(s.p, o), c = dot(s.p, s.g); float line = grit(V(a * 1.1f, b * 62, c * 5), 101) * .6f + grit(V(a * 2.6f, b * 145, c * 5), 102) * .4f, n = cloud(s.p * 1.4f, 4, 103), age = sat(dull + n * .45f + hollow(s) * .4f);
    Matter k = matter(mix(V(.50f, .48f, .455f), V(.27f, .235f, .20f), age) * (1 + .07f * line), .27f + .20f * age + .05f * line + .06f * n, 1); float r = ramp(.45f, .95f, age + .3f * grit(s.p * 11, 104)); lay(k, matter(V(.17f, .085f, .042f) * (1 + .4f * grit(s.p * 19, 105)), .82f), r * .5f); float w = scratch(s, .9f, .006f, .5f, 0, 3, 3); k.rough += .1f * w; k.high = line * .00035f - w * .0006f;
    static const Photo P("bright"), Q("pits"); Real a1 = real(P, s, 8, dir, 1), q = real(Q, s, 12, dir, 2); k.col = shade(k.col, a1, .7f); k.rough += a1.rough * .6f; float pit = ramp(.75f, .35f, q.lum_) * sat(dull * 1.6f + hollow(s) * .5f - .2f); lay(k, matter(V(.085f, .060f, .045f), .72f, .3f), pit * .75f); k.high -= pit * .0010f; handled(k, s, .8f, dir); return k;
}
// Zinc or manganese phosphate: the dark, slightly greenish, fine-grained coat of service rifles.
inline Matter phosphate(const Spot& s, float worn = .4f, V dir = V(1, 0, 0)) {
    float n = cloud(s.p * 1.2f, 4, 111), g = grit(s.p * 48, 112), g2 = grit(s.p * 21, 113), hand = ramp(-.1f, .6f, n); Matter k = matter(V(.092f, .092f, .087f) * (1 + .20f * n + .14f * g), .56f + .07f * g2 + .06f * n - .10f * hand * worn, .55f); k.high = g * .0004f;
    static const Photo C_("coat"), D_("dull"); Real c0 = real(C_, s, 10, dir, 1), d0 = real(D_, s, 17, dir, 4); k.col = shade(shade(k.col, c0, .75f), d0, .45f); k.rough += c0.rough * .55f + d0.rough * .4f; k.high += c0.high * .0012f;
    float shine = sat(max(s.bend, 0.f) * 1.4f + max(s.edge, 0.f) + .35f * n) * worn; k.col = mix(k.col, V(.135f, .130f, .122f), shine * .8f); k.rough = mix(k.rough, .36f, shine * .7f); k.metal = mix(k.metal, .9f, shine);
    float a = rubbed(s, worn * .8f), l = max(scratch(s, 1.5f, .011f, .30f * worn, .2f, 2.4f, 1), scratch(s, .55f, .006f, .32f * worn, 1.1f, 3, 2) * .55f); Matter b = raw_steel(s, dir, .3f); b.high = 0; lay(k, b, max(a, l * .8f)); k.high -= max(a * .0008f, l * .0016f); handled(k, s, .9f, dir); return k;
}
// Rust blue, polished before it went in the tank.
inline Matter blued(const Spot& s, float worn = .35f, V dir = V(1, 0, 0)) {
    float n = cloud(s.p * .9f, 4, 121), m = cloud(s.p * 5.5f, 3, 122); V o = cross(s.g, dir); float line = grit(V(dot(s.p, dir) * .9f, dot(s.p, o) * 80, dot(s.p, s.g) * 6), 123); Matter k = matter(mix(V(.074f, .083f, .106f), V(.098f, .086f, .080f), ramp(-.3f, .6f, n)) * (1 + .1f * m), .30f + .07f * n + .05f * m + .035f * line, .88f); k.high = line * .0002f;
    static const Photo C_("coat"), D_("blue"); Real c0 = real(C_, s, 12, dir, 2), d0 = real(D_, s, 15, dir, 6); k.col = shade(shade(k.col, c0, .26f), d0, .30f); k.rough += c0.rough * .40f + d0.rough * .45f;
    float a = rubbed(s, min(worn, .52f + worn * .12f)), thin = sat(max(s.bend, 0.f) * 1.3f + max(s.edge, 0.f) * 1.1f + .10f * n) * worn; k.col = mix(k.col, V(.18f, .165f, .15f), thin * .7f); float l = max(scratch(s, 1.8f, .009f, .30f * worn, .1f, 2, 4), scratch(s, .6f, .005f, .35f * worn, .9f, 3, 5) * .5f); Matter b = raw_steel(s, dir, .25f); b.high = 0; lay(k, b, max(a, l * .75f)); k.high -= l * .0012f;
    float r = ramp(.45f, .8f, cloud(s.p * 3.1f, 4, 124) + hollow(s) * .35f) * .5f; lay(k, matter(V(.13f, .062f, .032f), .8f), r * (1 - a) * .55f); handled(k, s, 1, dir); return k;
}
// Steel coloured by heat; t as in tint().
inline Matter hot_steel(const Spot& s, float t, V dir = V(1, 0, 0)) { Matter k = raw_steel(s, dir, .25f); t += .10f * cloud(s.p * 1.1f, 4, 131) + .03f * grit(s.p * 7, 132); float a = ramp(.04f, .2f, t); k.col = mix(k.col, tint(t) * (.85f + .15f * grit(s.p * 3, 133)), a); k.rough = mix(k.rough, .33f + .22f * ramp(.6f, 1, t), a); return k; }
// Sand-cast bronze: brown skin, green in the corners, gold where it is touched.
inline Matter bronze(const Spot& s, float worn = .45f, float green = .3f) {
    float n = cloud(s.p * 1.3f, 4, 141), g = grit(s.p * 26, 142), m = cloud(s.p * 4.6f, 3, 143); Matter k = matter(mix(V(.175f, .105f, .052f), V(.095f, .060f, .036f), ramp(-.4f, .5f, n + .4f * m)) * (1 + .12f * g), .50f + .09f * n + .07f * g, .85f); k.high = g * .0010f + m * .0008f;
    float v = ramp(.30f, .85f, hollow(s) * .9f + cloud(s.p * 2.2f, 4, 144) * .5f + (green - .3f)) * green * 2; lay(k, matter(mix(V(.090f, .165f, .125f), V(.17f, .27f, .21f), ramp(-.3f, .6f, m)), .86f), v * .7f);
    float a = rubbed(s, worn + .05f); Matter b = matter(V(.56f, .37f, .185f) * (1 + .06f * n), .30f + .07f * m, 1); lay(k, b, a * .92f); float mid = sat(max(s.bend, 0.f) + .3f * n) * worn; k.col = mix(k.col, V(.34f, .21f, .10f), mid * (1 - a) * .7f); k.rough -= .1f * mid; float l = scratch(s, .8f, .007f, .3f * worn, .4f, 3, 6); lay(k, b, l * .6f); k.high -= l * .001f; static const Photo P("brass"); Real p = real(P, s, 9, V(1, 0, 0), 2); k.col = shade(k.col, p, .8f); k.rough += p.rough * .6f; k.high += p.high * .0010f; handled(k, s, .8f); return k;
}
// Copper: 0 = freshly turned, .5 = brown, 1 = eaten and green.
inline Matter copper(const Spot& s, float old = .4f) {
    float n = cloud(s.p * 1.6f, 5, 151), m = cloud(s.p * 6, 4, 152), g = grit(s.p * 34, 153), o = sat(old + n * .4f + hollow(s) * .25f - max(s.edge, 0.f) * .35f); Matter k = matter(mix(V(.72f, .36f, .215f), V(.20f, .088f, .050f), ramp(.12f, .6f, o)) * (1 + .1f * m), .24f + .30f * o + .05f * g, mix(1.f, .85f, o)); k.high = g * .0003f * o;
    static const Photo P("copper"), G("patina"); Real p = real(P, s, 9, V(1, 0, 0), 3), g0 = real(G, s, 11, V(1, 0, 0), 5); k.col = shade(k.col, p, .8f); k.rough += p.rough * .6f; float eat = G.l.empty() ? 0 : (1 - g0.metal) * .30f - .10f;
    float v = ramp(.66f, .92f, o + .22f * m + ramp(.5f, 1, old) * hollow(s) * .3f + eat * sat(old * 1.8f)); V green = mix(V(.075f, .235f, .185f), V(.27f, .46f, .37f), ramp(-.45f, .55f, m + .3f * g)); lay(k, matter(green, .90f), v * .95f); k.high += v * (.0045f + .0035f * m + .002f * g); float ring = v * (1 - v) * 4; k.col = k.col * (1 - .35f * ring); handled(k, s, .7f * (1 - v)); return k;
}
// Stoving enamel over red primer over steel. Every chip has a wall of real height; primer shows as a rim, old chips rust.
inline Matter enamel(const Spot& s, V col, float chipped = .4f, V primer = V(.16f, .050f, .030f), float gloss = .30f) {
    float n = cloud(s.p * 1.2f, 4, 161), m = cloud(s.p * 5, 4, 162), f = grit(s.p * 21, 163), orange = grit(s.p * 11, 164); Matter k = matter(col * (1 + .10f * n + .04f * m), gloss + .12f * ramp(-.2f, .7f, n) + .04f * f, 0); k.high = .0130f + orange * .0007f; k.col = k.col * (1 - .18f * hollow(s));
    float e = max(s.edge, 0.f) * 1.05f + max(s.bend, 0.f) * .55f + m * .30f + f * .10f + n * .16f - .72f + chipped * .75f, spot = specks(s, .55f, .10f * chipped, 7); e = max(e, spot * .5f - .22f + f * .1f); static const Photo F_("flakes"), D_("dull"); Real fl = real(F_, s, 13, V(1, 0, 0), 7), dl = real(D_, s, 19, V(1, 0, 0), 2); if (!F_.l.empty()) { e = max(e, (fl.metal - .5f) * .5f + (chipped - .45f) * .9f + max(s.bend, 0.f) * .5f + m * .2f - .1f); k.col = shade(k.col, dl, .5f); k.rough += fl.rough * .5f + dl.rough * .4f; } float edge_ = max(s.px * 1.1f, .006f) * 6; float bare = ramp(0, edge_, e - .045f), prim = ramp(0, edge_, e);
    float l = scratch(s, 1.6f, .012f, .35f * chipped, .3f, 2.6f, 8), l2 = scratch(s, .5f, .006f, .4f, .8f, 3, 9); k.col = k.col * (1 + .12f * l2); k.rough += .14f * l2; prim = max(prim, l > .55f ? 1.f : 0.f); if (l > .82f) bare = 1;
    Matter p = matter(primer * (1 + .2f * f), .72f); p.high = 0; float h = k.high; lay(k, p, prim); h = mix(h, .0062f, prim); Matter b = raw_steel(s, V(1, 0, 0), .55f + .3f * n); b.high = 0; lay(k, b, bare); h = mix(h, 0, bare); k.high = h; float r = bare * ramp(-.1f, .5f, m + .25f); lay(k, matter(V(.15f, .066f, .030f), .85f), r * .55f); float halo = ramp(-.10f, 0, e) * (1 - prim); k.col = k.col * (1 - .22f * halo); handled(k, s, .9f); return k;
}
// Oiled walnut with the grain along `along`. Rings, figure, open pores, dents that shine.
inline Matter walnut(const Spot& s, V along = V(1, 0, 0), float worn = .4f) {
    V a = unit(along), b = unit(cross(a, V(.2f, .35f, 1))), c = cross(a, b); float x = dot(s.p, a), y = dot(s.p, b), z = dot(s.p, c); float w = cloud(V(x * .16f, y * .45f, z * .45f), 3, 171), w2 = cloud(V(x * .5f, y * 1.6f, z * 1.6f), 3, 172); float r = len(y + 5 + w * 1.6f + w2 * .22f, z - 2 + w * 1.2f) * 2.9f, t = r - std::floor(r), ring = t < .82f ? std::pow(t / .82f, 2.2f) : (1 - t) / .18f;
    float fine = grit(V(x * 1.4f, y * 34, z * 34), 173), fig = grit(V(x * .9f + w * 3, y * .7f, z * .7f), 174); V col = mix(V(.205f, .105f, .052f), V(.078f, .037f, .019f), sat(ring * .72f + .16f * fine + .1f)); col = col * (1 + .20f * fig + .10f * w2);
    Pebble q = pebbles(V(x * 1.7f, y * 21, z * 21), 5); float pore = sat(1.2f - q.a / (.16f + .12f * ring)) * (q.id & 3 ? 1.f : 0.f); Matter k = matter(col * (1 - .62f * pore), .40f + .07f * fig + .05f * fine + .25f * pore, 0); k.high = -pore * .0035f + fine * .0005f - ring * .0004f;
    static const Photo P("walnut"), R("rosewood"); if (!P.l.empty()) { Real p = real(P, s, 24, a, 1), q = real(R, s, 13, a, 4); V c = shade(tone(V(.128f, .060f, .029f), p, .85f), q, .42f) * (1 - .45f * pore); k.col = mix(k.col, c, .78f); k.rough += p.rough * .5f + q.rough * .3f; k.high += q.high * .0022f; }
    float rub = rubbed(s, worn * .8f); k.col = mix(k.col, V(.27f, .155f, .082f) * (1 - .4f * pore), rub * .55f); k.rough = mix(k.rough, .52f, rub * .6f); float dark = ramp(.15f, .7f, cloud(s.p * .8f, 3, 175) + hollow(s) * .5f); k.col = k.col * (1 - .42f * dark); float d = scratch(s, 1.7f, .016f, .35f * worn, .5f, 3, 10); k.high -= d * .004f; k.col = k.col * (1 - .3f * d); handled(k, s, .7f, a); return k;
}
inline Matter bakelite(const Spot& s, V col = V(.085f, .026f, .013f), float worn = .3f) {
    float n = cloud(s.p * 1.1f, 4, 181), sw = cloud(V(s.p.x * .9f + n, s.p.y * 2.6f + n * .8f, s.p.z * 2.6f), 4, 182), g = grit(s.p * 40, 183); Matter k = matter(col * (1 + .55f * sw + .10f * g), .27f + .10f * ramp(-.2f, .6f, n), 0); float a = rubbed(s, worn * .7f); k.col = mix(k.col, col * 1.9f + V(.02f), a * .5f); k.rough = mix(k.rough, .55f, a * .7f); float l = max(scratch(s, 1.1f, .008f, .5f * worn, .4f, 3, 11), scratch(s, .4f, .005f, .5f, 1, 3, 12) * .5f); k.rough += .22f * l; k.col = k.col * (1 + .35f * l); k.high = -l * .0012f; handled(k, s, 1.1f); return k;
}
inline Matter rubber(const Spot& s, V col = V(.030f, .029f, .028f), float old = .4f) { float n = cloud(s.p * 1.5f, 4, 191), g = grit(s.p * 32, 192); Matter k = matter(col * (1 + .15f * g), .74f + .08f * n, 0); float b = ramp(-.1f, .7f, n + max(s.bend, 0.f) + max(s.edge, 0.f) * .6f) * old; k.col = mix(k.col, V(.105f, .100f, .093f), b * .6f); k.rough += .1f * b; k.high = g * .0008f; Pebble q = pebbles(s.p * 3.3f, 6); float crack = ramp(.05f, 0, q.b - q.a) * ramp(.25f, .6f, n + old * .4f); k.high -= crack * .003f; k.col = k.col * (1 - .4f * crack); return k; }
inline Matter leather(const Spot& s, V col = V(.115f, .056f, .028f), float worn = .45f) {
    float n = cloud(s.p * 1.1f, 4, 201), g = grit(s.p * 30, 202); Pebble q = pebbles(s.p * 8.5f + V(grit(s.p * 5, 203) * .4f), 7); float crease = ramp(.16f, 0, q.b - q.a), big = ramp(.06f, 0, std::fabs(grit(V(s.p.x * 1.2f, s.p.y * 2.5f, s.p.z * 2.5f), 204))) * ramp(0, .5f, n); Matter k = matter(col * (1 + .35f * n + .1f * g) * (1 - .45f * crease), .56f + .1f * n + .14f * crease, 0);
    float a = rubbed(s, worn); k.col = mix(k.col, V(.27f, .165f, .092f) * (1 - .25f * crease), a * .65f); k.rough = mix(k.rough, .46f, a * .5f); float dark = ramp(0, .7f, hollow(s) + n * .3f); k.col = k.col * (1 - .5f * dark); k.high = -crease * .0040f - big * .005f + g * .0008f; k.col = k.col * (1 - .35f * big); static const Photo P("saddle"), Q("hide"); if (!P.l.empty()) { Real p = real(P, s, 15, V(1, 0, 0), 2), q = real(Q, s, 9, V(1, 0, 0), 5); k.col = tone(shade(k.col, q, .5f), p, .55f); k.rough += p.rough * .6f; k.high += p.high * .0045f; } handled(k, s, .6f); return k;
}
// Cotton tape wound round `axis`; threads follow the winding.
inline Matter tape(const Spot& s, V axis = V(1, 0, 0), V col = V(.040f, .040f, .037f), float worn = .4f) {
    V a = unit(axis); float x = dot(s.p, a); V r = s.p - a * x; V u, v; side(a, u, v); float ang = std::atan2(dot(s.g, v), dot(s.g, u)), arc = ang * max(len(r) < .4f ? .4f : 1.6f, .4f); float t1 = std::sin(x * 2 * PI / .072f), t2 = std::sin(arc * 2 * PI / .072f), w = t1 * t2 > 0 ? max(std::fabs(t1), std::fabs(t2)) : min(std::fabs(t1), std::fabs(t2)); float n = cloud(s.p * 1.4f, 4, 211), g = grit(s.p * 40, 212); Matter k = matter(col * (.75f + .45f * w) * (1 + .25f * n + .15f * g), .84f, 0); k.high = w * .0035f + g * .001f; float b = rubbed(s, worn); k.col = mix(k.col, col * 2.4f + V(.03f), b * .5f); float shine = ramp(.1f, .7f, n) * worn; k.rough -= .22f * shine; k.high *= 1 - .5f * shine; return k;
}
inline Matter ceramic(const Spot& s, V col = V(.50f, .45f, .36f)) { float n = cloud(s.p * 1.4f, 4, 221), g = grit(s.p * 24, 222); Pebble q = pebbles(s.p * 2.6f + V(.3f * n), 8); float craze = ramp(.035f, 0, q.b - q.a); Matter k = matter(col * (1 + .10f * n + .03f * g) * (1 - .55f * craze), .30f + .10f * ramp(-.2f, .5f, n) + .2f * craze, 0); k.high = -craze * .0008f; return k; }
inline Matter glass(const Spot& s, V col = V(.035f, .050f, .043f)) { float n = cloud(s.p * 1.6f, 4, 231); Matter k = matter(col, .06f + .10f * ramp(.1f, .7f, n), 0); float l = scratch(s, 1.0f, .005f, .35f, .3f, 3, 13); k.rough += .25f * l; float d = sat(hollow(s) * .9f + ramp(.3f, .8f, n) * .25f); lay(k, matter(V(.10f, .085f, .065f), .8f), d * .5f); k.mask = d; return k; }
// Cloth of any kind: a photographed weave, sun on the high places, dirt in the folds. cm: width of cloth the picture shows.
inline Matter cloth(const Spot& s, const Photo& P, float cm, V col, V along = V(1, 0, 0), float worn = .4f) {
    float n = cloud(s.p * .9f, 4, 251), n2 = cloud(s.p * 4.1f, 3, 252); Real p = real(P, s, cm, along, 1); Matter k = matter(shade(col * (1 + .22f * n + .08f * n2), p, .85f), clampf(.90f + p.rough * .4f, .6f, 1), 0); k.high = p.high * .0060f; float up = sat(max(s.bend, 0.f) * .8f + max(s.edge, 0.f) * .6f + .35f * n) * worn; k.col = mix(k.col, V(lum(k.col)) * 1.7f + k.col * .3f + V(.02f), up * .5f); float low = ramp(0, .8f, hollow(s) * .9f + n * .3f); k.col = k.col * (1 - .45f * low); return k;
}
// Steel hardened in bone charcoal: clouds of straw, blue and grey under a clear skin.
inline Matter case_hard(const Spot& s, float worn = .35f) {
    float a = cloud(s.p * .62f, 4, 261), b = cloud(s.p * .95f + V(7), 4, 262), t = sat(.52f + .62f * a + .30f * b); V c = mix(tint(t), V(.225f, .220f, .215f), .46f + .26f * ramp(-.3f, .5f, b)); c = mix(V(gray(c)), c, .72f); float rim = ramp(.10f, 0, std::fabs(a + .12f * b)); Matter k = matter(c * (.70f - .30f * rim), .27f + .08f * b, 1); static const Photo P("dull"); Real p = real(P, s, 14, V(1, 0, 0), 9); k.col = shade(k.col, p, .5f); k.rough += p.rough * .5f; float r = rubbed(s, worn); Matter w = raw_steel(s, V(1, 0, 0), .3f); w.high = 0; lay(k, w, r); handled(k, s, 1); return k;
}
// Lime and glue brushed over a whole gun for the winter: thick in the corners, gone where it is held.
inline void whitewash(Matter& k, const Spot& s, float much, V dir = V(1, 0, 0)) {
    static const Photo F_("flakes"), P_("plaster"), W("wipe"); Real f = real(F_, s, 16, dir, 3), p = real(P_, s, 21, dir, 1), w = real(W, s, 10, cross(dir, V(0, 1, .02f)), 8); float n = cloud(s.p * .7f, 4, 271), n2 = cloud(s.p * 3.3f, 4, 272); float hold = much + .34f * n + .20f * n2 - max(s.edge, 0.f) * 1.0f - max(s.bend, 0.f) * .75f + hollow(s) * .35f - (F_.l.empty() ? 0 : f.metal * .55f) + (p.lum_ - 1) * .25f + (min(w.lum_, 3.f) - 1) * .06f, a = ramp(.40f, .62f, hold); float l = max(scratch(s, 1.3f, .02f, .4f, .2f, 2.6f, 14), scratch(s, .5f, .008f, .4f, .9f, 3, 15) * .8f); a *= 1 - l; float thin = ramp(.2f, .5f, hold) * .35f; float t = max(a, thin * (1 - l)); V c = V(.50f, .485f, .445f) * (.90f + .16f * n2) * mix(1.f, p.lum_, .35f); lay(k, matter(c, .90f), t * .94f); k.high += a * (.0045f + .0015f * n2);
}
inline Matter paint_coat(const Spot& s, V col, float rough = .55f) { float n = cloud(s.p * 1.3f, 4, 241); return matter(col * (1 + .12f * n), rough + .1f * n); }

// ---- lettering: a draughtsman's single-stroke alphabet on a grid 8 wide and 12 high. Points are x then y (0-9, a = 10, b = 11, c = 12);
// | starts a new stroke, ~ makes it a curve.
inline const char* glyph(char c) {
    static const char* az[26] = {"004c80|1373", "000c|0c4c|0646|0040|~4c6b796746|~4675837140", "~8a6c3c1a0612306082", "000c|0c3c|0030|~3c6b88846130", "7c0c0070|0656", "7c0c00|0656", "~8a6c3c1a0612306082|828656", "000c|808c|0686", "000c", "6c63|~6351301103", "000c|8c04|3780", "0c0070", "000c458c80",
        "000c808c", "~4c1a06124072867a4c", "000c|0c4c|0545|~4c7b887645", "~4c1a06124072867a4c|5380", "000c|0c4c|0545|~4c7b887645|4580", "~7a5c3c1b0917467583715030" "02", "0c8c|4c40", "0c04|~0411407184|848c", "0c408c", "0c2049608c", "008c|0c80", "0c468c|4640", "0c8c0080"};
    static const char* nr[10] = {"~3c1a06123052665a3c", "1a3c30", "~0a2c5c7a785500|0070", "~0a2c5c7a6836|~366573502002", "5c0373|5750", "6c1c06|~06376673502002", "~6b4c190411306174573704", "0c7c20", "~3c1b1836585b3c|~361503113051635536", "~11306378" "6b4c1b08254578"};
    if (c >= 'A' && c <= 'Z') return az[c - 'A']; if (c >= '0' && c <= '9') return nr[c - '0'];
    switch (c) { case '-': return "0656"; case '.': return "1010"; case '/': return "006c"; case '+': return "0666|3933"; case ':': return "1313|1919"; case 'o': return "~1c0b1a2b1c"; case '>': return "0686|588654"; case '*': return "3a32|0864|0468"; case '(': return "~3c0906033" "0"; case ')': return "~0c3936330" "0"; default: return ""; }
}
struct Mark {  // a flat drawing on a surface: at.m[0] reads right, at.m[1] is up, at.m[2] points out. Gives the distance to the line's edge in cm.
    Pose at; float half = .02f, reach = .35f, round = 0; vector<array<float, 4>> seg; vector<array<float, 4>> cut; float lo[2] = {}, step = .008f; int n[2] = {}; vector<float> d;
    Mark(V where, V right, V up, float line, float wrap = 0) { at.t = where; at.m[0] = unit(right); at.m[1] = unit(up - at.m[0] * dot(up, at.m[0])); at.m[2] = cross(at.m[1], at.m[0]); half = line * .5f; round = wrap; }
    Mark& line(const vector<array<float, 2>>& p) { for (size_t i = 0; i + 1 < p.size(); i++) seg.push_back({p[i][0], p[i][1], p[i + 1][0], p[i + 1][1]}); if (p.size() == 1) seg.push_back({p[0][0], p[0][1], p[0][0], p[0][1]}); return *this; }
    Mark& ring(float x, float y, float r, float from = 0, float to = 360) { vector<array<float, 2>> p; int k = 8 + int(r * 40); for (int i = 0; i <= k; i++) { float a = (from + (to - from) * i / k) * PI / 180; p.push_back({x + r * std::cos(a), y + r * std::sin(a)}); } return line(p); }
    Mark& frame(float x0, float y0, float x1, float y1) { return line({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}, {x0, y0}}); }
    static float width(const string& t, float high) { float w = 0; for (char c : t) w += advance(c); return (w - 3) * high / 12; }
    static float advance(char c) { if (c == ' ') return 6; int w = 0; const char* g = glyph(c); for (int i = 0, k = 0; g[i]; i++) { if (g[i] == '|' || g[i] == '~') { k = 0; continue; } if (!(k++ & 1)) w = max(w, g[i] <= '9' ? g[i] - '0' : g[i] - 'a' + 10); } return w + 3.f; }
    Mark& text(const string& t, float x, float y, float high, int align = 0, bool stencil = false) {  // align 0 left, 1 middle, 2 right; y is the foot of the letters
        float u = high / 12; x -= width(t, high) * .5f * align;
        for (char c : t) { const char* g = glyph(c); vector<V> p; bool soft = false; auto done = [&] { if (p.size()) { if (soft && p.size() > 2) p = Spline(p, 4); vector<array<float, 2>> q; for (auto& v : p) q.push_back({x + v.x * u, y + v.y * u}); line(q); } p.clear(); soft = false; };
            for (int i = 0; g[i]; i++) { if (g[i] == '|') { done(); continue; } if (g[i] == '~') { soft = true; continue; } auto num = [](char q) { return float(q <= '9' ? q - '0' : q - 'a' + 10); }; p.push_back(V(num(g[i]), num(g[i + 1]), 0)); i++; } done();
            if (stencil && c != ' ' && strchr("ABCDGOPQRS04689", c)) cut.push_back({x + (advance(c) - 3) * .5f * u, y - high * .1f, y + high * 1.1f, high * .045f}); x += advance(c) * u; }
        return *this;
    }
    Mark& press(float fine = .008f) {  // draws it into a grid once, so that asking is cheap
        step = fine; float hi[2] = {-1e9f, -1e9f}; lo[0] = lo[1] = 1e9f; for (auto& s : seg) for (int k = 0; k < 4; k++) { lo[k & 1] = min(lo[k & 1], s[k]); hi[k & 1] = max(hi[k & 1], s[k]); } for (int k = 0; k < 2; k++) { lo[k] -= half + .08f; hi[k] += half + .08f; n[k] = int((hi[k] - lo[k]) / step) + 2; } d.assign(size_t(n[0]) * n[1], .2f);
        for (auto& s : seg) { int x0 = max(int((min(s[0], s[2]) - lo[0] - half - .1f) / step), 0), x1 = min(int((max(s[0], s[2]) - lo[0] + half + .1f) / step) + 1, n[0] - 1), y0 = max(int((min(s[1], s[3]) - lo[1] - half - .1f) / step), 0), y1 = min(int((max(s[1], s[3]) - lo[1] + half + .1f) / step) + 1, n[1] - 1); float ex = s[2] - s[0], ey = s[3] - s[1], l = max(ex * ex + ey * ey, 1e-12f);
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float qx = lo[0] + x * step - s[0], qy = lo[1] + y * step - s[1], h = sat((qx * ex + qy * ey) / l); float& o = d[size_t(y) * n[0] + x]; o = min(o, len(qx - ex * h, qy - ey * h) - half); } }
        for (auto& c : cut) for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) { float X = lo[0] + x * step, Y = lo[1] + y * step; if (Y > c[1] && Y < c[2]) { float& o = d[size_t(y) * n[0] + x]; o = max(o, c[3] - std::fabs(X - c[0])); } } return *this;
    }
    float operator()(V p) const {
        V q = at.in(p); if (round > 0) { float r = len(q.x, q.z + round); q.x = std::atan2(q.x, q.z + round) * round; q.z = r - round; } if (std::fabs(q.z) > reach) return .2f; float x = (q.x - lo[0]) / step, y = (q.y - lo[1]) / step; if (x < 0 || y < 0 || x >= n[0] - 1 || y >= n[1] - 1) return .2f;
        int i = int(x), j = int(y); x -= i; y -= j; const float* a = &d[size_t(j) * n[0] + i]; return (a[0] * (1 - x) + a[1] * x) * (1 - y) + (a[n[0]] * (1 - x) + a[n[0] + 1] * x) * y;
    }
};
inline float cut_in(float a, float mark, float deep) { return max(a, min(a + deep, -mark)); }   // engraves a drawing into a shape
inline float raise(float a, float mark, float high) { return min(a, max(a - high, mark)); }      // casts it on
