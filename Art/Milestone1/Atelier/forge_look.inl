// Forge, part 5: the viewing room. A small path tracer that shows the finished game mesh with its finished maps, using the same
// surface model as Unreal: a real sky, one sun, one warm bounce, a filmic curve.

struct Shot { string name; V eye, at; float wide = 40; bool world = false; int w = 1600, h = 900; int rays = 40; };  // wide: horizontal field of view in degrees; world: sky and ground behind instead of a studio backdrop
struct Actor { int part; Pose from, to; };
struct Dice { uint32_t s; float operator()() { s = s * 747796405u + 2891336453u; uint32_t w = ((s >> ((s >> 28) + 4)) ^ s) * 277803737u; return ((w >> 22 ^ w) >> 8) / 16777216.f; } };

struct Sky {
    int w = 0, h = 0; vector<V> c; vector<float> row, col; float total = 0; V ground;
    bool load(const char* path) {
        FILE* f = fopen(path, "rb"); if (!f) return false; char line[256]; while (fgets(line, 256, f) && line[0] != '\n') {} fgets(line, 256, f); sscanf(line, "-Y %d +X %d", &h, &w); c.resize(size_t(w) * h); vector<uint8_t> b(w * 4);
        for (int y = 0; y < h; y++) { uint8_t q[4]; if (fread(q, 1, 4, f) != 4) break; if (q[0] == 2 && q[1] == 2 && !(q[2] & 128)) { for (int k = 0; k < 4; k++) for (int x = 0; x < w;) { int n = fgetc(f); if (n > 128) { int v = fgetc(f); for (n -= 128; n--;) b[(x++) * 4 + k] = uint8_t(v); } else while (n--) b[(x++) * 4 + k] = uint8_t(fgetc(f)); } } else { memcpy(b.data(), q, 4); fread(b.data() + 4, 1, w * 4 - 4, f); }
            for (int x = 0; x < w; x++) { float e = b[x * 4 + 3] ? std::ldexp(1.f, b[x * 4 + 3] - 136) : 0; c[size_t(y) * w + x] = V(b[x * 4] * e, b[x * 4 + 1] * e, b[x * 4 + 2] * e); } } fclose(f); settle(); return true;
    }
    void plain() { w = 64; h = 32; c.resize(w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) c[y * w + x] = V(1.2f - y / 32.f); settle(); }
    void settle() {  // average light of the upper half becomes 1; the lower half becomes dusty ground; then tables for drawing directions
        V s; float a = 0; for (int y = 0; y < h / 2; y++) { float q = std::sin((y + .5f) * PI / h); for (int x = 0; x < w; x++) { s += c[size_t(y) * w + x] * q; a += q; } } float k = a / max(gray(s), 1e-6f); ground = V(.30f, .225f, .155f);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { V& v = c[size_t(y) * w + x]; float up = std::cos((y + .5f) * PI / h); v = mn(v * k, V(30.f)); v = mix(ground * (.55f + .45f * ramp(-1, 0, up)), v, ramp(-.06f, .03f, up)); }
        row.assign(h + 1, 0); col.assign(size_t(w + 1) * h, 0); for (int y = 0; y < h; y++) { float q = std::sin((y + .5f) * PI / h); for (int x = 0; x < w; x++) col[size_t(y) * (w + 1) + x + 1] = col[size_t(y) * (w + 1) + x] + gray(c[size_t(y) * w + x]) * q; row[y + 1] = row[y] + col[size_t(y) * (w + 1) + w]; } total = row[h];
    }
    void at(V d, int& x, int& y) const { x = clamp_(int((std::atan2(d.y, d.x) / (2 * PI) + .5f) * w), w); y = clamp_(int(std::acos(clampf(d.z, -1, 1)) / PI * h), h); }
    static int clamp_(int v, int n) { return v < 0 ? 0 : v >= n ? n - 1 : v; }
    V look(V d) const { float X = (std::atan2(d.y, d.x) / (2 * PI) + .5f) * w - .5f, Y = std::acos(clampf(d.z, -1, 1)) / PI * h - .5f; int i = int(std::floor(X)), j = int(std::floor(Y)); float a = X - i, b = Y - j; auto g = [&](int x, int y) { return c[size_t(clamp_(y, h)) * w + (x + w) % w]; }; return mix(mix(g(i, j), g(i + 1, j), a), mix(g(i, j + 1), g(i + 1, j + 1), a), b); }
    float odds(V d) const { int x, y; at(d, x, y); return gray(c[size_t(y) * w + x]) / total * w * h / (2 * PI * PI); }
    V draw(float a, float b, float& p) const {
        a *= total; int y = int(std::upper_bound(row.begin(), row.end(), a) - row.begin()) - 1; y = clamp_(y, h); const float* r = &col[size_t(y) * (w + 1)]; b *= r[w]; int x = clamp_(int(std::upper_bound(r, r + w + 1, b) - r) - 1, w); float fx = (b - r[x]) / max(r[x + 1] - r[x], 1e-9f), fy = (a - row[y]) / max(row[y + 1] - row[y], 1e-9f);
        float t = (y + fy) * PI / h, u = ((x + fx) / w - .5f) * 2 * PI; V d(std::sin(t) * std::cos(u), std::sin(t) * std::sin(u), std::cos(t)); p = odds(d); return d;
    }
};

struct Surface { V p, n, g, col, glow; float rough, metal, dirt; int slot; };
struct Room {
    struct Corner { V n, t; float w; UV uv; }; vector<V> p; vector<Tri> t; vector<array<Corner, 3>> c; vector<uint8_t> slot; vector<V> plain; Rays all, solid; const Maps* m = nullptr; Sky sky; float lin[256]; V flame = V(.10f, 1, .36f); float charge = 1; int level = 0; bool clay = false, wire = false;
    struct Guest { Mesh m; V col; float rough; }; vector<Guest> guests;
    struct Extra { vector<V> p; vector<Tri> t; vector<array<Corner, 3>> c; vector<uint8_t> slot; std::shared_ptr<Maps> maps; V flame = V(.10f, 1, .36f); }; vector<Extra> extras; vector<uint8_t> whose;  // finished assets with maps of their own, standing beside this one
    template <class F> void build(const F& f);
    template <class P, class S> void fill(const Hull& h, const P& part, const S& slots, const vector<Actor>& actors, const Maps& maps) {
        m = &maps; p.clear(); t.clear(); c.clear(); slot.clear(); plain.clear(); whose.clear(); for (int i = 0; i < 256; i++) { float v = i / 255.f; lin[i] = v < .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); }
        for (auto& a : actors) { vector<int> id(h.p.size(), -1); auto put = [&](V v) { return a.to.out(a.from.in(v)); }; auto dir = [&](V v) { return a.to.dir(V(dot(a.from.m[0], v), dot(a.from.m[1], v), dot(a.from.m[2], v))); };
            for (size_t i = 0; i < h.t.size(); i++) { if (part(int(i)) != a.part) continue; Tri q; array<Corner, 3> k; for (int j = 0; j < 3; j++) { int v = h.t[i][j]; if (id[v] < 0) { id[v] = int(p.size()); p.push_back(put(h.p[v])); } q[j] = id[v]; auto& T = h.tan[i][j]; k[j] = {dir(h.n[h.tn[i][j]]), dir(V(T[0], T[1], T[2])), T[3], h.uv[h.tu[i][j]]}; } t.push_back(q); c.push_back(k); slot.push_back(uint8_t(slots(int(i)))); } }
        for (auto& g : guests) { int b = int(p.size()), id = int(plain.size()); plain.push_back(g.col); plain.push_back(V(g.rough)); p.insert(p.end(), g.m.p.begin(), g.m.p.end()); for (auto& q : g.m.t) { t.push_back({q[0] + b, q[1] + b, q[2] + b}); array<Corner, 3> k; for (int j = 0; j < 3; j++) k[j] = {g.m.n[q[j]], V(1, 0, 0), 1, {float(id), 0}}; c.push_back(k); slot.push_back(2); } }
        whose.assign(t.size(), 0); for (size_t e = 0; e < extras.size(); e++) { auto& x = extras[e]; int b = int(p.size()); p.insert(p.end(), x.p.begin(), x.p.end()); for (auto& q : x.t) t.push_back({q[0] + b, q[1] + b, q[2] + b}); c.insert(c.end(), x.c.begin(), x.c.end()); slot.insert(slot.end(), x.slot.begin(), x.slot.end()); whose.resize(t.size(), uint8_t(e + 1)); }
        all.build(p, t); vector<Tri> s; for (size_t i = 0; i < t.size(); i++) if (slot[i] != 1) s.push_back(t[i]); solid.build(p, s); if (!sky.load("Supply/sky/kloofendal_28d_misty_puresky.hdr")) { printf("Supply/sky/kloofendal_28d_misty_puresky.hdr is missing: the pictures use a plain grey sky\n"); sky.plain(); }
    }
    V tap(const vector<uint8_t>& a, int W, UV u, bool colour) const { float x = clampf(u[0] * W - .5f, 0, W - 1.01f), y = clampf(u[1] * W - .5f, 0, W - 1.01f); int i = int(x), j = int(y); x -= i; y -= j; V r; for (int k = 0; k < 4; k++) { const uint8_t* q = &a[(size_t(j + (k >> 1)) * W + i + (k & 1)) * 3]; float w = (k & 1 ? x : 1 - x) * (k >> 1 ? y : 1 - y); r += (colour ? V(lin[q[0]], lin[q[1]], lin[q[2]]) : V(q[0], q[1], q[2]) / 255.f) * w; } return r; }
    Surface read(int f, float u, float v, V o, V d, float far) const {
        Surface s; auto& k = c[f]; float w = 1 - u - v; s.p = o + d * far; s.g = unit(cross(p[t[f][2]] - p[t[f][0]], p[t[f][1]] - p[t[f][0]])); V N = k[0].n * w + k[1].n * u + k[2].n * v; s.slot = slot[f]; if (s.slot == 2) { int id = int(k[0].uv[0]); s.col = plain[id]; s.rough = plain[id + 1].x; s.metal = 0; s.dirt = 0; s.n = unit(N); return s; }
        UV q = {k[0].uv[0] * w + k[1].uv[0] * u + k[2].uv[0] * v, k[0].uv[1] * w + k[1].uv[1] * u + k[2].uv[1] * v}; V T = k[0].t * w + k[1].t * u + k[2].t * v, B = cross(N, T) * k[0].w; const Maps& M = whose[f] ? *extras[whose[f] - 1].maps : *m; if (clay || !M.W) { s.col = V(.32f); if (wire) { V a = p[t[f][0]], b = p[t[f][1]], q2 = p[t[f][2]]; float A = len(cross(b - a, q2 - a)), e = min(w * A / len(q2 - b), min(u * A / len(q2 - a), v * A / len(b - a))); if (e < far * .0006f) s.col = V(.9f, .25f, .05f); } s.rough = .42f; s.metal = 0; s.dirt = 0; s.n = unit(N); return s; }
        V n = tap(M.n, M.W, q, false) * 2 - V(1.f), orm = tap(M.orm, M.W, q, false), e = tap(M.e, M.W, q, false); s.n = unit(T * n.x + B * n.y + N * n.z); s.col = tap(M.bc, M.W, q, true) * (.55f + .45f * orm.x); s.rough = max(orm.y, .05f); s.metal = orm.z; s.dirt = e.z; s.glow = (whose[f] ? extras[whose[f] - 1].flame : flame) * (e.y * e.y * charge * 9); return s;
    }
    static float D_(float a, float h) { float d = h * h * (a * a - 1) + 1; return a * a / (PI * d * d); }
    static float G_(float a, float x) { return 2 * x / (x + std::sqrt(a * a + (1 - a * a) * x * x)); }
    static V F_(V f0, float x) { float k = 1 - x, q = k * k; return f0 + (V(1.f) - f0) * (q * q * k); }
    static V answer(const Surface& s, V f0, V v, V l, float& pdf, float ps) {  // light from l toward v, times the cosine
        float nl = dot(s.n, l), nv = max(dot(s.n, v), 1e-3f); pdf = 0; if (nl <= 0) return V(); V h = unit(l + v); float nh = max(dot(s.n, h), 0.f), vh = max(dot(v, h), 1e-4f), a = s.rough * s.rough, D = D_(a, nh); V F = F_(f0, vh); pdf = ps * D * G_(a, nv) / (4 * nv) + (1 - ps) * nl / PI; return F * (D * G_(a, nv) * G_(a, nl) / (4 * nv)) + (V(1.f) - F) * s.col * ((1 - s.metal) * nl / PI);
    }
    static V facet(V n, V v, float a, float u1, float u2) {  // a visible microfacet, so rough and smooth metal converge equally well
        V x, y; side(n, x, y); V q = unit(V(a * dot(v, x), a * dot(v, y), max(dot(v, n), 1e-3f))), T1 = q.z < .9999f ? unit(V(-q.y, q.x, 0)) : V(1, 0, 0), T2 = cross(q, T1); float r = std::sqrt(u1), f = 2 * PI * u2, t1 = r * std::cos(f), t2 = r * std::sin(f), s = .5f * (1 + q.z); t2 = (1 - s) * std::sqrt(max(0.f, 1 - t1 * t1)) + s * t2; V h = T1 * t1 + T2 * t2 + q * std::sqrt(max(0.f, 1 - t1 * t1 - t2 * t2)); h = unit(V(a * h.x, a * h.y, max(h.z, 1e-4f))); return unit(x * h.x + y * h.y + n * h.z);
    }
    struct Lamp { V dir, col; float cone; }; vector<Lamp> lamps; V tilt[3] = {V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)}; float power = 1;  // tilt: how the sky is turned; in the studio it leans over the camera like a large soft light
    V in_sky(V d) const { return V(dot(d, tilt[0]), dot(d, tilt[1]), dot(d, tilt[2])); }
    V trace(V o, V d, Dice& r, const function<V(V)>& back, V* first = nullptr) const {
        V sum, w(1.f); float odds = -1; bool seen = false;
        for (int bounce = 0; bounce < 7; bounce++) {
            float far = 1e6f, u, v; int f = all.hit(o, d, far, &u, &v); if (f < 0) { if (!seen) return sum + w * back(d); V z = in_sky(d), e = sky.look(z) * power; if (odds > 0) e = e * (odds * odds / (odds * odds + sq(sky.odds(z)))); return sum + w * e; }
            Surface s = read(f, u, v, o, d, far); V view = -d; if (dot(s.g, view) < 0) s.g = -s.g; if (dot(s.n, view) < .03f) s.n = unit(s.n + view * (.04f - dot(s.n, view))); V off = s.p + s.g * 2e-3f; if (first && !seen) { first[0] = s.n; first[1] = s.col; }
            if (s.slot == 1 && r() > s.dirt * .55f) { float x = std::fabs(dot(s.n, view)), k = 1 - x, F = .04f + .96f * k * k * k * k * k; F = 2 * F / (1 + F); if (r() < max(F, .12f)) { w = w * (F / max(F, .12f)); d = unit(d - s.n * (2 * dot(d, s.n))); o = s.p + (dot(d, s.g) > 0 ? s.g : -s.g) * 2e-3f; seen = true; odds = -1; } else { w = w * V(.90f, .955f, .925f) * ((1 - F) / (1 - max(F, .12f))); o = s.p + d * 2e-3f; bounce -= bounce > 0 && r() < .8f; } continue; }
            if (s.slot == 1) { s.metal = 0; s.col = V(.13f, .11f, .085f); s.rough = .8f; } seen = true; sum += w * s.glow * (bounce ? .5f : 1.f); V f0 = mix(V(.04f), s.col, s.metal); float ps = clampf(max(gray(F_(f0, max(dot(s.n, view), 0.f))), .08f) / (gray(f0) + gray(s.col) * (1 - s.metal) + .08f), .15f, 1); if (s.metal > .97f) ps = 1; float pdf, cap = bounce ? 6.f : 60.f;
            for (auto& l : lamps) { V x, y; side(l.dir, x, y); float a = 2 * PI * r(), q = l.cone * std::sqrt(r()); V e = unit(l.dir + x * (q * std::cos(a)) + y * (q * std::sin(a))); if (dot(e, s.g) <= 0) continue; V b = answer(s, f0, view, e, pdf, ps) * l.col; if (gray(b) < 1e-5f) continue; float g = 1e6f; if (solid.hit(off, e, g, nullptr, nullptr, true) < 0) sum += mn(w * b, V(cap)); }
            { float q; V z = sky.draw(r(), r(), q), e = tilt[0] * z.x + tilt[1] * z.y + tilt[2] * z.z; if (dot(e, s.g) > 0 && q > 0) { V b = answer(s, f0, view, e, pdf, ps); if (gray(b) > 1e-6f) { float g = 1e6f; if (solid.hit(off, e, g, nullptr, nullptr, true) < 0) sum += mn(w * b * sky.look(z) * (power * q / (q * q + pdf * pdf)), V(cap)); } } }
            V e; if (r() < ps) { V h = facet(s.n, view, s.rough * s.rough, r(), r()); e = unit(h * (2 * dot(view, h)) - view); } else e = bowl(s.n, r(), r()); if (dot(e, s.g) <= 0) return sum; V b = answer(s, f0, view, e, pdf, ps); if (pdf < 1e-7f) return sum; w = w * (b / pdf); odds = pdf; if (bounce > 1) { float q = clampf(gray(w) * 1.4f, .05f, 1); if (r() > q) return sum; w = w / q; } if (gray(w) < 1e-4f) return sum; o = off; d = e;
        }
        return sum;
    }
    static float sq(float v) { return v * v; }
    static V film(V c) {  // the filmic curve used by most engines
        V a(c.x * .59719f + c.y * .35458f + c.z * .04823f, c.x * .07600f + c.y * .90834f + c.z * .01566f, c.x * .02840f + c.y * .13383f + c.z * .83777f); for (int k = 0; k < 3; k++) a[k] = (a[k] * (a[k] + .0245786f) - .000090537f) / (a[k] * (.983729f * a[k] + .4329510f) + .238081f);
        return V(a.x * 1.60475f - a.y * .53108f - a.z * .07367f, -a.x * .10208f + a.y * 1.10813f - a.z * .00605f, -a.x * .00327f - a.y * .07276f + a.z * 1.07602f);
    }
    float exposure = .82f;
    void shoot(const Shot& s, const string& path) {
        V F = unit(s.at - s.eye), R = unit(cross(V(0, 0, 1), F)), U = cross(F, R); float tx = std::tan(s.wide * PI / 360), ty = tx * s.h / s.w; int W = s.w, H = s.h; lamps.clear();
        if (s.world) { lamps = {{unit(V(-.42f, .50f, .76f)), V(3.1f, 2.75f, 2.3f), .02f}}; tilt[0] = V(1, 0, 0); tilt[1] = V(0, 1, 0); tilt[2] = V(0, 0, 1); power = 1; }
        else { lamps = {{unit(U * .80f - R * .62f - F * .45f), V(2.6f, 2.45f, 2.25f), .10f}, {unit(R * .92f + U * .30f + F * .55f), V(1.9f, 1.55f, 1.15f), .22f}, {unit(U * .70f - R * .45f + F * .80f), V(1.7f, 2.0f, 2.3f), .16f}}; tilt[2] = unit(U * .80f - F * .62f - R * .22f); tilt[0] = unit(cross(R, tilt[2])); tilt[1] = cross(tilt[2], tilt[0]); power = 1.35f; }
        V glare = unit(V(-.42f, .50f, .76f)); auto back = [&](V d) {
            if (s.world) {  // a dusty plain under a hazy sky
                V haze(.50f, .445f, .365f), top(.245f, .285f, .325f), c = mix(haze, top, ramp(0, .42f, d.z)) * (1 + .10f * cloud(V(d.x, d.y, d.z * 4) * 3.f, 4, 901)); c += V(1, .82f, .58f) * (std::pow(max(dot(d, glare), 0.f), 9.f) * .30f); if (d.z >= -.002f) return c;
                float t = -(s.eye.z + 118) / d.z; V p = s.eye + d * t; float a = cloud(p * .0032f, 5, 902), b = cloud(p * .021f, 4, 903), e = cloud(p * .16f, 3, 904); V g = mix(V(.150f, .108f, .070f), V(.235f, .180f, .122f), sat(.5f + .7f * a + .35f * b)) * (1 + .30f * e * ramp(900, 200, t)); return mix(g * 1.25f, haze, 1 - std::exp(-t / 5200)); }
            float x = dot(d, R) / max(dot(d, F), .01f) / tx, y = dot(d, U) / max(dot(d, F), .01f) / ty, g = std::exp(-(x * x * .8f + (y - .12f) * (y - .12f) * 1.2f)); return mix(V(.030f, .031f, .033f), V(.175f, .172f, .166f), g); };
        vector<V> pic(size_t(W) * H), nor(size_t(W) * H), alb(size_t(W) * H); vector<float> var(size_t(W) * H);
#pragma omp parallel for schedule(dynamic, 1)
        for (int tile = 0; tile < ((W + 31) / 32) * ((H + 31) / 32); tile++) { int tx0 = tile % ((W + 31) / 32) * 32, ty0 = tile / ((W + 31) / 32) * 32;
            for (int y = ty0; y < min(ty0 + 32, H); y++) for (int x = tx0; x < min(tx0 + 32, W); x++) {
                Dice r = {rnd(x, y, 77)}; V a, n, al; float l2 = 0, l1 = 0; int S = s.rays, q = max(int(std::sqrt(float(S))), 1); for (int k = 0; k < S; k++) { float jx = k < q * q ? (k % q + r()) / q : r(), jy = k < q * q ? (k / q + r()) / q : r(), X = ((x + jx) / W * 2 - 1) * tx, Y = (1 - (y + jy) / H * 2) * ty; V g[2]; V c = trace(s.eye, unit(F + R * X + U * Y), r, back, g); c = mn(c, V(24.f)); float l = gray(c) / (1 + gray(c)); a += c; l1 += l; l2 += l * l; n += g[0]; al += g[1]; }
                size_t i = size_t(y) * W + x; pic[i] = a / float(S); nor[i] = n / float(S); alb[i] = al / float(S); var[i] = max(l2 / S - sq(l1 / S), 0.f) / S; } }
        calm(pic, nor, alb, var, W, H); vector<uint8_t> o(size_t(W) * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; V c = pic[i]; float vx = float(x) / W * 2 - 1, vy = float(y) / H * 2 - 1; c = c * (exposure * (1 - .16f * (vx * vx + vy * vy))); c = film(c); for (int k = 0; k < 3; k++) o[i * 3 + k] = srgb(c[k], Hash(x, y, k)); } save_png(path, o.data(), W, H, 6);
    }
    // Takes out what noise is left: averages neighbours that show the same surface, more where the picture is less certain.
    static void calm(vector<V>& c, const vector<V>& n, const vector<V>& a, const vector<float>& var, int W, int H) {
        vector<V> o(c.size()); vector<float> v = var, v2(var.size()); for (int pass = 0; pass < 3; pass++) { int st = 1 << pass;
#pragma omp parallel for schedule(dynamic, 8)
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = size_t(y) * W + x; float l0 = gray(c[i]) / (1 + gray(c[i])), sd = 0, sw0 = 0; for (int k = 0; k < 9; k++) { int X = x + (k % 3 - 1), Y = y + (k / 3 - 1); if (X < 0 || Y < 0 || X >= W || Y >= H) continue; sd += v[size_t(Y) * W + X]; sw0 += 1; } sd = std::sqrt(sd / sw0) * 2.2f + 1e-4f; V s = c[i]; float w0 = 1, vs = v[i];
                for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { int X = x + dx * st, Y = y + dy * st; if ((!dx && !dy) || X < 0 || Y < 0 || X >= W || Y >= H) continue; size_t j = size_t(Y) * W + X; float l = gray(c[j]) / (1 + gray(c[j])), w = std::exp(-std::fabs(l - l0) / sd - len2(n[i] - n[j]) * 90 - len2(a[i] - a[j]) * 900 / (gray(a[i]) + .02f)) * (dx && dy ? .5f : .8f); s += c[j] * w; w0 += w; vs += w * w * v[j]; } o[i] = s / w0; v2[i] = vs / (w0 * w0); }
            c.swap(o); v.swap(v2); }
    }
};
