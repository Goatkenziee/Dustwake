// Shared by every dressed character: the measured body, the draped garments and helpers that seat hard parts on them.
enum Slot { CANVAS, TROUSER, ENAMEL, BRASS, WEB, LEATHER, RUBBER, VISOR, LAMP, JAR, STEEL, PAINT, GLOVE, RAG, BONE, OXIDE, GUNMETAL, WALNUT, EMBER, SLOTS };
static Body body; static Mesh wrapMesh; static Field skinF, suit, smooth, handF;  // smooth: the dressed surface without its small folds, for webbing and plates
static float S(V p) { return suit(p); }
static float T(V p) { return smooth(p); }
// A raised or sunken patch on the dressed surface: region < 0 in plan, between two heights, all edges rounded.
inline float Slab(float region, float d, float a, float b, float r) { float m = (a + b) * .5f, h = (b - a) * .5f; return Ext(region, d - m, h, min(r, h * .98f)); }
// Finds the dressed surface from outside and returns a frame there: z out, y up the hint, x to the side.
inline Pose seat(const Field& f, V from, V dir, V up, float lift = 0) {
    V p = from; dir = unit(dir); for (int i = 0; i < 90; i++) { float d = f(p); if (d < .02f) break; p += dir * max(d * .8f, .02f); } V n; for (int i = 0; i < 9; i++) n += f.grad(p + V((i % 3 - 1) * .8f, (i / 3 % 3 - 1) * .8f, ((i * 5) % 3 - 1) * .8f)); n = unit(n);
    Pose r; r.m[2] = n; r.m[0] = unit(cross(up, n)); r.m[1] = cross(n, r.m[0]); r.t = p + n * lift; return r;
}
inline Pose mirror(Pose q) { q.t.x = -q.t.x; for (auto& m : q.m) m.x = -m.x; q.m[0] = -q.m[0]; return q; }
inline float Screw(V q, float r) { float d = Ext(len(q.x, q.y) - r, q.z, r * .42f, r * .22f); return D(d, max(std::fabs(q.x) - r * .16f, .1f * r - q.z)); }
inline float Buckle(V q, float w, float h) {  // ladder-lock buckle, z out
    float d = Ext(D(Box2(q.x, q.y, w, h, .45f), min(Box2(q.x, q.y - h * .36f, w - .55f, h * .24f, .15f), Box2(q.x, q.y + h * .36f, w - .55f, h * .24f, .15f))), q.z, .30f, .12f);
    return Us(d, Cap(q, V(-w + .4f, 0, .22f), V(w - .4f, 0, .22f), .30f), .15f);
}
static V elbow, wrist, fdir, dorsal, fside, shoulder, udir;
static void measure() {
    elbow = body.at("lowerarm_l"); wrist = body.at("hand_l"); shoulder = body.at("upperarm_l"); fdir = unit(wrist - elbow); udir = unit(elbow - shoulder); dorsal = unit(V(.66f, .11f, .75f)); dorsal = unit(dorsal - fdir * dot(dorsal, fdir)); fside = cross(fdir, dorsal);
}
inline V fore(V p) { V q = p - elbow; return {dot(q, dorsal), dot(q, fside), dot(q, fdir)}; }  // forearm frame: x back of the arm, z toward the wrist
inline V upper(V p) { V q = p - shoulder; V o = unit(V(.75f, 0, .66f) - udir * dot(V(.75f, 0, .66f), udir)); return {dot(q, o), dot(q, cross(udir, o)), dot(q, udir)}; }
inline V footf(V p) { V q = p - V(14.1f, -1.f, 0); float a = 6.5f * PI / 180; return {q.x * std::cos(a) - q.y * std::sin(a), q.x * std::sin(a) + q.y * std::cos(a), q.z}; }  // foot frame: y toward the toes
inline Bind other(Bind k) { static vector<string*> keep; for (auto& b : k) { string s = b.first; if (s.size() > 2 && s.substr(s.size() - 2) == "_l") { keep.push_back(new string(s.substr(0, s.size() - 1) + "r")); b.first = keep.back()->c_str(); } } return k; }
static void write_mesh(const Mesh& m, const string& path) { FILE* f = fopen(path.c_str(), "wb"); int h[2] = {int(m.p.size()), int(m.t.size())}; fwrite(h, 4, 2, f); for (size_t i = 0; i < m.p.size(); i++) { fwrite(&m.p[i], 4, 3, f); fwrite(&m.n[i], 4, 3, f); } fwrite(m.t.data(), 12, m.t.size(), f); fclose(f); }
static Mesh read_or(const string& path, bool fresh, const function<Mesh()>& mk) { if (!fresh) { FILE* f = fopen(path.c_str(), "rb"); if (f) { fclose(f); return load_wrap(path); } } Mesh m = mk(); write_mesh(m, path); return m; }

// Boot on the left foot: welted sole with lugs, leather upper with creases, brass toe cap line.
inline float sole2(V f) { float a = len(f.x + .3f, f.y + 3.6f) - 4.1f, b = len(f.x + .2f, f.y - 13.2f) - 5.5f, c = len(f.x - .7f, f.y - 18.4f) - 4.8f, w = Box2(f.x, f.y - 5, 3.4f, 9, 2); return Us(Us(b, c, 5), Us(a, w, 4), 5); }
inline float boot(V p) {
    V f = footf(p); float toe = Ell(f - V(.3f, 14.6f, 4.2f), V(5.1f, 9.3f, 5.0f)), mid = Taper(f, V(.1f, 11.5f, 5.2f), V(0, .4f, 11.5f), 4.5f, 5.0f), heel = Ell(f - V(-.2f, -3.2f, 6.4f), V(4.5f, 5.4f, 7.2f)); float d = Us(Us(toe, mid, 4.5f), heel, 4);
    float leg = skinF(p) - 1.25f - .5f * ease(12, 26, p.z); leg = max(leg, 9.5f - p.z); d = Us(d, leg, 3.2f); float cr = ease(7, 10, f.z) * (1 - ease(15, 19, f.z)); d += .22f * cr * std::sin(f.z * 2.1f + .5f * f.y + .8f * Noise(p * .5f)) + .14f * std::exp(-sqrtf(std::fabs(f.y - 11.2f)) * 1.4f) * std::sin(f.y * 2.6f);
    return max(max(d, 2.35f - p.z), p.z - 35.5f) + .06f * Noise(p * .9f);
}
inline float sole(V p) {
    V f = footf(p); float s = sole2(f); float heel = Ext(max(s - .15f, f.y + 1.2f), f.z - 1.55f, 1.55f, .25f), fore = Ext(max(s - .15f, 3.2f - f.y), f.z - 1.75f, 1.1f, .3f), welt = Ext(s - .42f, f.z - 2.45f, .42f, .2f); float d = Us(min(heel, fore), welt, .3f); d = Us(d, Ext(max(s + .9f, std::fabs(f.y - 1) - 3), f.z - 2.0f, .7f, .2f), .5f);
    float lug = max(std::fabs(Rep(f.y - .3f + .35f * std::fabs(f.x), 2.1f, -8, 12)) - .42f, f.z - .75f); return Ds(d, lug, .15f);
}

inline vector<Paint> inks() {
    vector<Paint> ink(SLOTS); ink[CANVAS] = {V(.072f, .118f, .128f), .78f}; ink[PAINT] = {V(.045f, .085f, .098f), .30f}; ink[GLOVE] = {V(.045f, .040f, .036f), .6f}; ink[TROUSER] = {V(.105f, .092f, .078f), .85f}; ink[ENAMEL] = {V(.62f, .56f, .45f), .34f};
    ink[BRASS] = {V(.66f, .43f, .19f), .36f, 1}; ink[WEB] = {V(.60f, .165f, .035f), .75f}; ink[LEATHER] = {V(.125f, .062f, .032f), .55f}; ink[RUBBER] = {V(.028f, .027f, .026f), .62f}; ink[VISOR] = {V(.030f, .012f, .003f), .06f}; ink[LAMP] = {V(.3f, .1f, .02f), .2f, 0, V(2.6f, 1.1f, .25f)};
    ink[JAR] = {V(.05f, .11f, .10f), .06f, 0, V(.10f, .42f, .36f)}; ink[STEEL] = {V(.13f, .13f, .13f), .42f, 1}; ink[RAG] = {V(.155f, .138f, .112f), .9f}; ink[BONE] = {V(.64f, .595f, .50f), .30f}; ink[OXIDE] = {V(.150f, .040f, .024f), .42f}; ink[GUNMETAL] = {V(.088f, .090f, .096f), .36f, 1};
    ink[WALNUT] = {V(.150f, .066f, .028f), .42f}; ink[EMBER] = {V(.3f, .03f, .01f), .3f, 0, V(3.4f, .85f, .14f)}; return ink;
}
struct Kit {  // the part list and its shorthands
    vector<Part> P; Skin soft, firm;
    Part& one(const char* n, int slot, int budget, float cell, V lo, V hi, Fn f, Skin s) { Part q; q.name = n; q.slot = slot; q.budget = budget; q.cell = cell; q.lo = lo; q.hi = hi; q.f = f; q.skin = s; P.push_back(q); return P.back(); }
    Part& two(const char* n, int slot, int budget, float cell, V lo, V hi, Fn f, Bind k) { Part& q = one(n, slot, budget, cell, lo, hi, f, rigid(body, k)); q.other = rigid(body, other(k)); return q; }
    Part& twos(const char* n, int slot, int budget, float cell, V lo, V hi, Fn f) { Part& q = one(n, slot, budget, cell, lo, hi, f, soft); q.other = soft; return q; }
};
// Sculpted gloves over the measured hand: thin leather, a gauntlet cuff and seams between the fingers.
inline float glove(V p) { V f = fore(p); float d = handF(p) - .16f; float gaunt = Slab(std::fabs(f.z - 26.2f) - 2.6f, skinF(p) - .40f * ease(26, 23.5f, f.z), -.6f, .55f, .3f); d = Us(d, gaunt, .7f); return max(d, 23.4f - f.z); }
static void hands() { Mesh hand; V d = fdir; for (auto& f : body.m.t) { bool k = true; for (int i : f) k &= body.m.p[i].x > 30 && dot(body.m.p[i] - wrist, d) > -7; if (k) hand.t.push_back(f); } hand.p = body.m.p; hand.n = body.m.n; hand.tidy(); handF.wrap(hand, .16f, 1.2f, .3f); handF.soften(1); }
// Shared by everything the Choir built: the violin hole and the bell.
inline float fhole(float x, float z) {
    static const vector<V> c = Spline({V(.95f, 2.65f, 0), V(.62f, 3.45f, 0), V(-.02f, 2.95f, 0), V(-.16f, 1.2f, 0), V(0, 0, 0), V(.16f, -1.2f, 0), V(.02f, -2.95f, 0), V(-.62f, -3.45f, 0), V(-.95f, -2.65f, 0)}, 4);
    float w = .17f + .27f * std::exp(-z * z * .16f), d = Curve(V(x, z, 0), c, w); d = min(d, len(x - .98f, z - 2.45f) - .60f); d = min(d, len(x + .98f, z + 2.45f) - .74f); return min(d, Box2(x, z, .92f, .10f, .05f));
}
inline float bellShape(V q, float r, float h) {  // mouth down at z=0, crown at z=h, hollow
    float t = sat(q.z / h), prof = r * (.50f + .50f * std::pow(1 - t, 2.6f)) * (t > .86f ? std::sqrt(max(1 - sqrtf(max(t - .86f, 0.f) / .14f) * .75f, .02f)) : 1.f), rr = len(q.x, q.y); float o = max((rr - prof) * .82f, max(-q.z, q.z - h)); return max(o, -max((rr - prof) * .82f + .09f * r, q.z - h * .86f));
}
