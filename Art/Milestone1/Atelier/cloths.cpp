// Tileable surface textures for characters, guns and machines. RG = slope of the surface, B = height, A = a second mask.
//   build.sh cloths     writes Saved/Atelier/T_*.ppm + _a.pgm, turned into PNG by view/pack scripts
#include "atelier.h"
static const int N = 1024;
static float hash2(int x, int y, int s) { return Hash(x, y, s * 7919 + 13); }
static float value(float x, float y, int per, int s) { int i = int(std::floor(x)), j = int(std::floor(y)); float f = x - i, g = y - j; f = f * f * f * (f * (f * 6 - 15) + 10); g = g * g * g * (g * (g * 6 - 15) + 10); auto w = [&](int a) { return ((a % per) + per) % per; }; return mix(mix(hash2(w(i), w(j), s), hash2(w(i + 1), w(j), s), f), mix(hash2(w(i), w(j + 1), s), hash2(w(i + 1), w(j + 1), s), f), g); }
static float fbm(float u, float v, int per, int oct, int s, float gain = .5f) { float a = 1, t = 0, n = 0; for (int o = 0; o < oct; o++) { t += a * value(u * per, v * per, per, s + o); n += a; a *= gain; per *= 2; } return t / n; }
static void worley(float u, float v, int per, int s, float& a, float& b, float& id) { float x = u * per, y = v * per; int i = int(std::floor(x)), j = int(std::floor(y)); a = b = 9; for (int dj = -1; dj < 2; dj++) for (int di = -1; di < 2; di++) { int p = i + di, q = j + dj, pw = ((p % per) + per) % per, qw = ((q % per) + per) % per; float cx = p + .15f + .7f * hash2(pw, qw, s), cy = q + .15f + .7f * hash2(pw, qw, s + 1), d = len(x - cx, y - cy); if (d < a) { b = a; a = d; id = hash2(pw, qw, s + 2); } else if (d < b) b = d; } }
static void save(const char* n, const vector<float>& h, const vector<float>& m, float slope) {
    vector<uint8_t> o(size_t(N) * N * 4);
#pragma omp parallel for
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { auto H = [&](int i, int j) { return h[size_t((j + N) % N) * N + (i + N) % N]; }; float dx = (H(x + 1, y) - H(x - 1, y)) * slope, dy = (H(x, y + 1) - H(x, y - 1)) * slope; uint8_t* q = &o[(size_t(y) * N + x) * 4]; q[0] = uint8_t(clampf(.5f + dx, 0, 1) * 255 + .5f); q[1] = uint8_t(clampf(.5f + dy, 0, 1) * 255 + .5f); q[2] = uint8_t(sat(H(x, y)) * 255 + .5f); q[3] = uint8_t(sat(m[size_t(y) * N + x]) * 255 + .5f); }
    FILE* f = fopen((string("Saved/Atelier/") + n + ".rgba").c_str(), "wb"); fwrite(o.data(), 1, o.size(), f); fclose(f);
}
int main() {
    vector<float> h(N * N), m(N * N); auto each = [&](const function<void(float, float, float&, float&)>& f) {
#pragma omp parallel for
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) f((x + .5f) / N, (y + .5f) / N, h[size_t(y) * N + x], m[size_t(y) * N + x]); };
    // Twill: 2-up 1-down, yarns of uneven thickness, slubs, pulled fibres. One tile is 7 cm.
    each([](float u, float v, float& H, float& M) { const int K = 96; float wob = (fbm(u, v, 12, 3, 5) - .5f) * .9f; float x = u * K + wob, y = v * K + (fbm(v, u, 12, 3, 9) - .5f) * .9f; int i = int(std::floor(x)), j = int(std::floor(y)); float fx = x - i - .5f, fy = y - j - .5f; int k = (((i + j) % 3) + 3) % 3; bool warp = k != 0; float ti = .82f + .36f * hash2(((i % K) + K) % K, 0, 3), tj = .82f + .36f * hash2(0, ((j % K) + K) % K, 4); float a = std::sqrt(max(0.f, 1 - 3.6f * fx * fx)) * ti, b = std::sqrt(max(0.f, 1 - 3.6f * fy * fy)) * tj; float bend = warp ? .5f + .5f * std::cos((k == 1 ? fy + .5f : fy - .5f) * PI * .9f) : .5f + .5f * std::cos(fy * 0 + fx * PI * .9f); float top = warp ? a * (.55f + .45f * bend) : b * (.55f + .45f * bend) * .86f; float fib = value(x * 5 + y, y * 2.2f, 4096, 17) - .5f; H = .12f + .72f * top + .12f * fib; M = .5f + .5f * (fbm(u, v, 7, 5, 31) - .5f) * 2 + (warp ? .06f : -.10f); });
    save("T_Twill", h, m, 1.1f);
    // Webbing: chunky herringbone across the band. One tile is 5 cm.
    each([](float u, float v, float& H, float& M) { const int K = 40; float x = u * K, y = v * K * 1.5f + (fbm(u, v, 9, 3, 2) - .5f) * .5f; int i = int(std::floor(x)); float z = (i / 5 % 2 ? 1.f : -1.f) * (x - i); y += z * .8f + (i % 5) * .42f * (i / 5 % 2 ? 1 : -1); int j = int(std::floor(y)); float fx = x - i - .5f, fy = y - j - .5f; float r = std::sqrt(max(0.f, 1 - 2.2f * (fx * fx + 1.35f * fy * fy))); H = .08f + .8f * r * (.88f + .24f * hash2(i, ((j % 60) + 60) % 60, 7)); M = fbm(u, v, 6, 5, 77); });
    save("T_Webbing", h, m, .9f);
    // Leather: pebble grain broken by creases. One tile is 11 cm.
    each([](float u, float v, float& H, float& M) { float wx = u + (fbm(u, v, 6, 3, 61) - .5f) * .05f, wy = v + (fbm(u, v, 6, 3, 67) - .5f) * .05f, a, b, id, a2, b2, i2, a3, b3, i3; worley(wx, wy, 64, 11, a, b, id); worley(wx, wy, 24, 21, a2, b2, i2); worley(wx * 1.f, wy, 7, 27, a3, b3, i3); float peb = sat((b - a) * 2.6f), cre = sat((b2 - a2) * 4.5f), big = sat((b3 - a3) * 9.f); H = .18f + .44f * std::pow(peb, .55f) * (.8f + .4f * id) + .24f * cre + .16f * big; M = .55f * fbm(u, v, 5, 5, 71) + .45f * (1 - big) * fbm(u, v, 14, 3, 73); });
    save("T_Hide", h, m, 1.5f);
    // Enamel and painted steel: orange peel, hairline scratches and dents. Alpha is where it chips first. One tile is 36 cm.
    { vector<float> scr(N * N, 0); std::mt19937 r(5); std::uniform_real_distribution<float> U01(0, 1); for (int k = 0; k < 520; k++) { float x = U01(r) * N, y = U01(r) * N, a = (U01(r) < .6f ? .35f : 1.9f) + (U01(r) - .5f) * 1.6f, L = 20 + 260 * std::pow(U01(r), 3.f), w = .35f + .65f * U01(r), c = (U01(r) - .5f) * .004f; for (float t = 0; t < L; t += .6f) { a += c; x += std::cos(a) * .6f; y += std::sin(a) * .6f; int i = ((int(x) % N) + N) % N, j = ((int(y) % N) + N) % N; float s = w * std::sin(PI * t / L); scr[size_t(j) * N + i] = max(scr[size_t(j) * N + i], s); } }
      each([&](float u, float v, float& H, float& M) { int x = min(N - 1, int(u * N)), y = min(N - 1, int(v * N)); float peel = fbm(u, v, 90, 2, 3), wave = fbm(u, v, 5, 3, 8), a, b, id; float wx = u + (fbm(u, v, 10, 4, 41) - .5f) * .08f, wy = v + (fbm(u, v, 10, 4, 47) - .5f) * .08f; worley(wx, wy, 9, 51, a, b, id); float chip = sat(1.15f - a * (1.6f + 1.2f * id)) * .55f + .6f * fbm(wx, wy, 12, 6, 57, .62f); H = .62f + .10f * (peel - .5f) + .22f * (wave - .5f) - .34f * scr[size_t(y) * N + x]; M = chip; }); save("T_Enamel", h, m, 1.6f); }
    // Four independent weather masks: broad, blotchy, streaky, fine. One tile is 90 cm.
    { vector<uint8_t> o(size_t(N) * N * 4);
#pragma omp parallel for
      for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float u = (x + .5f) / N, v = (y + .5f) / N, wx = u + (fbm(u, v, 5, 4, 1) - .5f) * .16f, wy = v + (fbm(u, v, 5, 4, 2) - .5f) * .16f; float a = fbm(wx, wy, 3, 6, 3), b = fbm(wx, wy, 9, 6, 13, .6f), c = mix(value(wx * 48, v * 5, 240, 23), value(wx * 96, v * 9, 480, 24), .4f) * fbm(u, v, 6, 4, 29) * 1.7f, d = fbm(u, v, 40, 4, 33, .7f); uint8_t* q = &o[(size_t(y) * N + x) * 4]; auto S = [](float t) { return uint8_t(sat((t - .5f) * 1.9f + .5f) * 255); }; q[0] = S(a); q[1] = S(b); q[2] = uint8_t(sat(c) * 255); q[3] = S(d); }
      FILE* f = fopen("Saved/Atelier/T_Wear.rgba", "wb"); fwrite(o.data(), 1, o.size(), f); fclose(f); }
    puts("textures written"); return 0;
}
