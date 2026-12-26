// What a courier wears over the coat. First the four plates for the chest. Nothing of it was made to stop a bullet: the lead apron of a radiographer, the enamel sign of a ward,
// a door of one of the two boilers with a pressed iron cap for the shoulder, and a piece sawn out of a cracked bell.
//   forge.sh crew_plates [size=4096] [mesh bake paint look] [shot=front,side,...] [show=light|middle|heavy|bell] [stance=rest|stand|aimed|run]
// Reads the finished courier (Saved/Forge/courier/whole, tailor.py) and lies on its coat; writes Saved/Forge/plates. Everything is made on the body at rest:
// x to the left, y ahead, z up, cm. Each plate is one part of its own (SK_Plates_Light ...), the game shows one of them (Source/Dustwake/Garb.cpp).
// Then what one can tell a big pack by from fifty metres: a rolled mattress and a folded stretcher. show=heavy+mattress+stretcher puts several of them on.
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"
#include "crew.inl"
#include "crew_wear.inl"
#include "crew_cloth.inl"
#include "crew_kit.inl"
#include "crew_gear.inl"

struct Courier {                                                                                      // the finished courier as the page and the game know it
    vector<V> p, n; vector<array<float, 24>> raw; vector<array<int, 4>> tri; vector<string> names; Mesh cloth; vector<int> from; Tree near_; Field on_; const Person& P;
    explicit Courier(const Person& P) : P(P) {}
    static string text(const string& path) { string s; if (FILE* f = fopen(path.c_str(), "rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, 4096, f)) > 0) s.append(b, n); fclose(f); } return s; }
    bool load() {
        const string dir = "Saved/Forge/courier/"; FILE* f = fopen((dir + "whole/body_0.fms").c_str(), "rb"); if (!f) { printf("run Art/Milestone1/tailor.py first\n"); return false; }
        int h[5]; bool ok = fread(h, 4, 5, f) == 5 && h[0] == 0x33544C46; vector<char> bones(size_t(h[4]) * 32); raw.resize(size_t(h[1])); tri.resize(size_t(h[2])); ok = ok && fread(bones.data(), 1, bones.size(), f) == bones.size() && fread(raw.data(), 96, raw.size(), f) == raw.size() && fread(tri.data(), 16, tri.size(), f) == tri.size(); fclose(f); if (!ok) return false;
        string js = text(dir + "info.json"); size_t a = js.find("\"pieces\""), e = js.find(']', a); for (size_t i = js.find('[', a); i < e;) { size_t b = js.find('"', i + 1); if (b == string::npos || b > e) break; size_t c = js.find('"', b + 1); names.push_back(js.substr(b + 1, c - b - 1)); i = c; }
        for (auto& r : raw) { p.push_back(V(r[0], r[1], r[2])); n.push_back(V(r[3], r[4], r[5])); }
        Mesh all = P.b.m; vector<int> id(p.size(), -1); for (auto& t : tri) { const string& w = names[size_t(raw[t[0]][14] * 256)]; if (w != "coat" && w != "left_sleeve" && w != "right_sleeve" && w != "trousers") continue; Tri q; for (int k = 0; k < 3; k++) { if (id[t[k]] < 0) { id[t[k]] = int(cloth.p.size()); cloth.p.push_back(p[t[k]]); cloth.n.push_back(n[t[k]]); from.push_back(t[k]); } q[k] = id[t[k]]; } cloth.t.push_back(q); }
        near_.build(cloth.p, cloth.t); all.add(cloth); Kit::keep(on_, "plates_coat", Kit::print(all.p, 5), [&](Field& s) { s.wrap(all, .4f, 5, 1.0f, V(-32, -20, 74), V(32, 24, 156)); s.soften(3); }); return true;
    }
    float D(V q) const { return on_(q); }                                                             // cm from the coat
    Held on(V q) const { float w[3], far = 40; int t = near_.close(q, far, w); std::map<int, float> g; if (t >= 0) for (int k = 0; k < 3; k++) { auto& r = raw[size_t(from[size_t(cloth.t[size_t(t)][k])])]; for (int b = 0; b < 4; b++) if (r[20 + b] > 0) g[int(r[16 + b])] += r[20 + b] * w[k]; } return Person::four(g); }   // the bones the coat hangs on there
    // The whole courier as a guest in the picture, in any stance, with the pictures painted for it.
    void stand(Room& r, const Stance& s, bool wide = false) const {                                   // wide: with the mattress, so without the blanket
        Room::Extra e; e.maps = std::make_shared<Maps>(); for (int size : {4096, 1024}) { FILE* g = fopen(("Saved/Forge/courier/work/maps_" + std::to_string(size) + ".bin").c_str(), "rb"); if (!g) continue; bool ok = true; for (auto* m : {&e.maps->bc, &e.maps->n, &e.maps->orm, &e.maps->e}) ok = ok && get(g, *m); fclose(g); if (ok) { e.maps->W = size; break; } } if (!e.maps->W) return;
        e.flame = V(1, .45f, .13f); vector<Lin> l(raw.size()); for (size_t i = 0; i < raw.size(); i++) { Held h; for (int k = 0; k < 4; k++) { h.b[k] = int(raw[i][16 + k]); h.w[k] = raw[i][20 + k]; } l[i] = Person::blend(s, h); e.p.push_back(l[i].at(p[i])); }
        for (auto& t : tri) { if (wide && names[size_t(raw[t[0]][14] * 256)].rfind("blanket", 0) == 0) continue; array<Room::Corner, 3> k; for (int j = 0; j < 3; j++) { auto& x = raw[t[j]]; k[j] = {unit(l[t[j]].dir(V(x[3], x[4], x[5]))), unit(l[t[j]].dir(V(x[6], x[7], x[8]))), x[9], {x[10], x[11]}}; } e.t.push_back({t[0], t[1], t[2]}); e.c.push_back(k); e.slot.push_back(uint8_t(t[3])); } r.extras.push_back(std::move(e));
    }
};

struct Plates {
    Forge& f; const Courier& C; const Person& P; int part = 0; vector<function<Held(V)>> by;
    struct Seat {                                                                                     // where a stiff plate sits: x along its bend to the left, y off its inner face, z up
        Pose q; float R = 24;
        V flat(V p) const { V a = q.in(p); float s = a.y + R; return V(std::atan2(a.x, s) * R, len(a.x, s) - R, a.z); }
        V back(V a) const { float w = a.x / R, r = R + a.y; return q.out(V(std::sin(w) * r, std::cos(w) * r - R, a.z)); }
        Pose face(float s, float h, float v) const { V o = unit(back(V(s, h + 1, v)) - back(V(s, h, v))); return on(back(V(s, h, v)), o, q.m[2]); }
    };
    using Weigh = function<Held(V)>;
    Plates(Forge& f, const Courier& C) : f(f), C(C), P(C.P) { light(); middle(); heavy(); bell(); mattress(); stretcher(); }
    void begin(const char* name) { part = f.part(name); f.soft[part] = true; }
    void until(const Weigh& w) { while (by.size() < f.pieces.size()) { f.pieces[by.size()].apart(part + 1); by.push_back(w); } }     // the four lie in the same place: they know nothing of each other
    Weigh whole(V at) const { Held h = C.on(at); return [h](V) { return h; }; }                      // stiff: all of it hangs on what is behind its middle
    // The chest leans back a little and is turned: straps and sash lie thicker on the left. yaw, lean and roll in degrees, bend: radius in cm.
    static Seat chest(V at, float bend, float roll) { Seat S; Pose& q = S.q; const float t = 6.8f * PI / 180, y = 7 * PI / 180; V x(std::cos(y), std::sin(y), 0), up = V(0, -std::sin(t), std::cos(t)), out = unit(cross(up, x)); up = cross(x, out); float r = roll * PI / 180; q.m[0] = x * std::cos(r) + up * std::sin(r); q.m[2] = up * std::cos(r) - x * std::sin(r); q.m[1] = out; q.t = at; S.R = bend; return S; }
    Piece& slab(const Seat& S, const string& name, float w, float deep, float up, float cell, Fn g) { V lo(1e9f), hi(-1e9f); for (int i = 0; i < 27; i++) { V p = S.back(V((i % 3 - 1) * w, i / 3 % 3 * .5f * (deep + 1.6f) - .8f, (i / 9 - 1) * up)); lo = mn(lo, p); hi = mx(hi, p); } return f.add(part, name.c_str(), lo - V(.5f), hi + V(.5f), cell, std::move(g)); }
    static Coat with_(Coat base, float dirt = 1) { return [=](const Spot& s, Matter& m) { base(s, m); grime(m, s, .8f * dirt, .4f); rain(m, s, .4f * dirt); dusting(m, s, .4f * dirt); smear(m, s, .3f * dirt); }; }
    // A strip of paint in the colour of the crew, brushed on by hand.
    static void brush(const Spot& s, Matter& m, float across, float along, float half) { float e = std::fabs(across + .10f * std::sin(along * .9f)) - half + .12f * cloud(V(along * .35f, across * 3.2f, 7), 4, 951), a = ramp(.05f, -.05f, e) * ramp(.62f, .40f, cloud(V(along * .5f, across * 2.6f, 3), 4, 952) + max(s.edge, 0.f) * .7f + .15f * specks(s, .5f, .2f, 953)); if (a <= .02f) return; lay(m, matter(V(.50f, .48f, .44f) * (1 + .10f * cloud(V(along * .3f, across * 7, 1), 3, 954)), .62f), a * .95f); m.heat = max(m.heat, a); }
    // The band that holds a stiff plate: once round the body, under the straps of the pack.
    void band(const string& name, float z) {
        auto D_ = [this](V p) { return C.D(p); }; auto g = [=](V p) { return Gear::Over(max(std::fabs(p.z - z - .05f * p.x) - 1.35f, max(max(-18.6f - p.x, p.x - 12.2f), min(p.y - 3, min(p.x + 11, 7 - p.x)))), D_(p), -.25f, .44f, .12f); };
        f.add(part, name, V(-19, -17, z - 3), V(19, 20, z + 3), .11f, g).detail([=](V p) { float e = std::fabs(p.z - z - .05f * p.x) - .95f; return g(p) + .05f * std::exp(-sq_(e / .09f)); }).paint([=](const Spot& s, Matter& m) { Gear::hide_(V(.072f, .041f, .023f), .62f)(s, m); Gear::needle(m, std::fabs(s.p.z - z - .05f * s.p.x) - .95f, std::atan2(s.p.x, s.p.y) * 14); }).loose(.018f); until([this](V p) { return C.on(p); });
    }
    // Two tongues of leather, bolted to the plate, that go over its upper edge to the strap behind it.
    void tongues(const Seat S, const string& name, float s0, float h, float v, const Weigh& how) {
        for (float s : {-s0, s0}) {
            const vector<array<float, 2>> k = {{h, v - 2.4f}, {h + .05f, v + .25f}, {h - .35f, v + .85f}, {h - 1.1f, v + 1.05f}, {-2.2f, v + 1.25f}, {-3.2f, v + 3.4f}}; auto line = [=](V a, float* along) { float best = 9, l = 0; for (size_t i = 0; i + 1 < k.size(); i++) { float x = k[i + 1][0] - k[i][0], y = k[i + 1][1] - k[i][1], n = x * x + y * y, t = sat(((a.y - k[i][0]) * x + (a.z - k[i][1]) * y) / n), d = len(a.y - k[i][0] - x * t, a.z - k[i][1] - y * t); if (d < best) { best = d; if (along) *along = l + std::sqrt(n) * t; } l += std::sqrt(n); } return best; };
            auto g = [=](V p) { V a = S.flat(p); return Rnd(std::fabs(a.x - s) - 1.25f, line(a, nullptr) - .19f, .08f); }; V lo(1e9f), hi(-1e9f); for (auto& e : k) for (float x : {-1.8f, 1.8f}) for (float y : {-.6f, .6f}) { V p = S.back(V(s + x, e[0] + y, e[1] + (e[1] > v ? .6f : -.6f))); lo = mn(lo, p); hi = mx(hi, p); }
            const string n = name + (s < 0 ? "_a" : "_b"); f.add(part, n, lo - V(.2f), hi + V(.2f), .07f, g).detail([=](V p) { V a = S.flat(p); float l = 0; line(a, &l); return g(p) + .04f * std::exp(-sq_((std::fabs(a.x - s) - .92f) / .08f)); }).paint([=](const Spot& s_, Matter& m) { Gear::hide_(V(.066f, .036f, .021f), .65f)(s_, m); V a = S.flat(s_.p); float l = 0; line(a, &l); Gear::needle(m, std::fabs(a.x - s) - .92f, l); }).loose(.012f); until(how);
            screws(f, part, n + "_bolt", {S.face(s, h + .17f, v - 1.4f)}, .52f, ROUND, [](const Spot& s_, Matter& m) { m = raw_steel(s_, X, .6f); m.col = m.col * .75f; grime(m, s_, 1, .5f); }, 41 + int(s), false); until(how);
        }
    }

    // ------------------------------------------------------------------------------------------------ LIGHT: the lead apron of the X-ray room, cut short
    void light() {
        begin("light"); const Weigh lie = [this](V p) { return C.on(p); }; static const float FOOT = 80.6f;
        // Its outline on the body: u cm round it from the middle of the front, z high. A bib between the straps, wide at the waist, a skirt over the thighs.
        auto rim = [](V p) { float u = std::fabs(Kit::U(p) + .3f), z = p.z, half = mix(13.6f, 7.4f, ease(119, 133, z)) + 1.6f * ease(96, 82, z); float side = (u - half) * .93f, low = FOOT - z, corner = len(max(u - (half - 3), 0.f), max(FOOT + 3 - z, 0.f)) - 3; return max(max(side, z - 139.6f + .035f * u * u), z < FOOT + 3 && u > half - 3 ? corner : low); };
        auto lift = [](V p) { float z = p.z, x = std::fabs(Kit::left(p).x - 10.2f); float a = .56f; a = mix(a, .20f, ease(102.2f, 103.6f, z) * ease(121.4f, 119.8f, z)); a = mix(a, .24f, std::exp(-sq_((z - 99.6f) / 3.4f))); a = mix(a, .40f, ease(4.2f, 3.0f, x) * ease(118, 121, z)); return a + .85f * std::exp(-sq_((z - 134.9f) / 2.0f) - sq_((p.x + .4f) / 2.5f)); };      // under the magazines, the belt and the straps it is pressed flat
        auto g = [=, this](V p) { float d = C.D(p), b = lift(p); return Gear::Over(rim(p), d, -.55f, b, .16f); };
        auto low = [=, this](V p) { float e = rim(p); return Gear::Over(std::fabs(e + .55f) - .62f, C.D(p), -.5f, lift(p) + .10f, .12f); };
        const Ink room = mark(V(0, 20, 129.4f), X, Z, .52f), fold = mark(V(0, 20, 84.2f), X, Z, .20f); room->text("X-RAY", 0, 0, 2.75f, 1, true).press(.02f); fold->text("LEAD  DO NOT FOLD", 0, 4.9f, 1.25f, 1).press(.012f);
        auto put = [](const Ink& m, V p) { return p.y < 4 ? 1.f : (*m)(V(Kit::U(p) + .3f, m->at.t.y, p.z)); };      // read round the body
        auto crease = [](V p) { float d = 9; for (float z : {92.6f, 124.4f}) d = min(d, std::fabs(p.z - z - 1.1f * cloud(V(p.x * .16f, z, 1), 3, 961)) + .8f * ramp(-.35f, .4f, cloud(V(p.x * .25f, z, 5), 3, 962))); return d; };   // somebody did fold it
        if (f.said("tell")) { std::map<string, array<float, 5>> out; for (size_t i = 0; i < C.p.size(); i++) { V p = C.p[i]; if (p.y < 4 || p.z < 80 || p.z > 140 || rim(p) > -.4f) continue; float d = C.D(p) - lift(p); auto& o = out[C.names[size_t(C.raw[i][14] * 256)]]; if (d > .02f) { o[4]++; if (d > o[0]) o = {d, p.x, p.y, p.z, o[4]}; } } for (auto& o : out) if (o.second[4] > 0) printf("  through the apron: %-16s %5.2f cm at %6.1f %6.1f %6.1f, %d points\n", o.first.c_str(), o.second[0], o.second[1], o.second[2], o.second[3], int(o.second[4])); }
        f.add(part, "apron", V(-20, 3, 79), V(20, 25, 141.5f), .16f, g).detail([=](V p) { return g(p) - .035f * cloud(p * .22f, 3, 963) + .05f * std::exp(-sq_(crease(p) / .16f)) - .02f * std::exp(-sq_((crease(p) - .45f) / .3f)); }).paint([=](const Spot& s, Matter& m) {
            m = rubber(s, V(.088f, .041f, .027f), .7f); float n = cloud(s.p * .35f, 4, 964); m.col = m.col * (1 + .22f * n); m.rough = mix(m.rough, .50f, ramp(-.1f, .6f, n) * .5f); float c = crease(s.p); lay(m, matter(V(.19f, .115f, .090f), .9f), ramp(.24f, .03f, c) * .8f); lay(m, matter(V(.17f, .082f, .062f), .85f), rubbed(s, .55f, 1.6f) * .5f);
            if (s.p.y > 4) { ink(m, s, put(room, s.p), V(.50f, .46f, .37f), .62f); ink(m, s, put(fold, s.p), V(.46f, .42f, .34f), .55f); } brush(s, m, s.p.z - 83.3f, Kit::U(s.p), .85f); grime(m, s, .7f, .4f); rain(m, s, .6f); smear(m, s, .5f); dusting(m, s, .55f); }).loose(.03f); until(lie);
        f.add(part, "apron_tape", V(-20, 3, 79), V(20, 25, 141.8f), .10f, low).detail([=](V p) { float e = rim(p) + .98f; return low(p) + .03f * std::exp(-sq_(e / .08f)) - .02f * cloud(p * 1.4f, 3, 965); }).paint([=](const Spot& s, Matter& m) { Gear::rag(s, m, "twill", 4, V(.235f, .210f, .155f), .7f); Gear::needle(m, rim(s.p) + .98f, s.p.z + s.p.x, .38f, V(.10f, .07f, .05f)); }).loose(.022f); until(lie);
        // two loops at the top, tied to the straps of the pack
        for (float s : {-1.f, 1.f}) { auto loop_ = [=, this](V p) { V a(p.x - s * 6.1f, 0, p.z - 138.6f); return Gear::Over(max(std::fabs(a.x + s * -.18f * a.z) - .75f, In(p.z, 136.2f, 143.5f)), C.D(p), -.3f, .74f, .12f); }; const string n = s < 0 ? "apron_loop_a" : "apron_loop_b"; f.add(part, n, V(s * 6.1f - 3, 8, 135.8f), V(s * 6.1f + 3, 20, 144), .09f, loop_).paint([](const Spot& s_, Matter& m) { Gear::rag(s_, m, "twill", 4, V(.215f, .190f, .140f), .7f); }).loose(.018f); until(lie); }
    }

    // ------------------------------------------------------------------------------------------------ MIDDLE: the sign of a ward, bent over a knee
    void middle() {
        begin("middle"); const Seat S = chest(V(-1.9f, 17.5f, 129.0f), 24, -2.6f); const Weigh how = whole(S.back(V())); const float W = 9.7f, H = 8.3f;
        band("sign_band", 127.2f);
        auto pad = [=, this](V p) { V a = S.flat(p); return Rnd(Box2(a.x, a.z, W - .5f, H - .5f, 1.4f), In(a.y, -.55f, .86f), .42f); };
        slab(S, "sign_pad", W, 1, H, .13f, pad).detail([=, this](V p) { V a = S.flat(p); return pad(p) + .07f * std::exp(-sq_((a.y - .16f) / .12f)) - .03f * cloud(p * .8f, 3, 971); }).paint([](const Spot& s, Matter& m) { Gear::rag(s, m, "wool", 6, V(.050f, .046f, .040f), .6f); }).loose(.02f); until(how);
        auto dent = [](float x, float z) { return .62f * std::exp(-(sq_(x - 7.7f) + sq_(z + 2.2f)) / 1.7f) + .50f * std::exp(-(sq_(x + 4.9f) + sq_(z + 3.4f)) / 1.5f); };      // where it has been hit
        auto top = [=](V a) { return 1.10f + .34f * sat(1 - sq_(a.x / W)) * sat(1 - sq_(a.z / H)) - dent(a.x, a.z); }; auto edge = [=](V a) { return Box2(a.x, a.z, W, H, 1.1f); };
        auto g = [=, this](V p) { V a = S.flat(p); float h = top(a), e = edge(a); return min(Rnd(e, max(a.y - h, h - .30f - a.y), .07f), len(e + .22f, a.y - h + .06f) - .24f); };
        const Pose o = S.face(0, 1.4f, 0); const Ink w = mark(o.t, S.q.m[0], S.q.m[2], .66f, 0), l = mark(o.t, S.q.m[0], S.q.m[2], .19f, 0), b = mark(o.t, S.q.m[0], S.q.m[2], .22f, 0);
        w->text("WARD 2", 0, .5f, 3.05f, 1).press(.03f); l->text("VISITORS 2 TO 4", 0, -2.2f, 1.25f, 1).press(.014f); b->frame(-W + 1.0f, -H + 1.0f, W - 1.0f, H - 1.0f).press(.02f); w->reach = l->reach = b->reach = 1.2f;
        printf("  VIVOS VOCO is %.1f cm wide, X-RAY %.1f\n", Mark::width("VIVOS VOCO", 1.55f), Mark::width("X-RAY", 2.75f)); printf("  WARD 2 is %.1f cm wide, the second line %.1f\n", Mark::width("WARD 2", 3.05f), Mark::width("VISITORS 2 TO 4", 1.25f));
        auto read = [=, this](const Ink& m, V p) { V a = S.flat(p); return (*m)(o.t + S.q.m[0] * a.x + S.q.m[2] * a.z); };                       // along the bend, not across it
        slab(S, "sign", W + .3f, 2, H + .3f, .10f, g).detail([=](V p) { return g(p) + .012f * cloud(p * .7f, 3, 972); }).paint([=, this](const Spot& s, Matter& m) {
            V a = S.flat(s.p); const bool front = a.y > top(a) - .16f; m = enamel(s, V(.62f, .60f, .53f), .50f, V(.10f, .045f, .030f), .16f);
            if (front) { const V blue(.020f, .032f, .075f); ink(m, s, read(w, s.p), blue, .97f, .17f); ink(m, s, read(l, s.p), blue, .95f, .17f); ink(m, s, read(b, s.p), blue, .95f, .17f);
                // where a round has struck, the enamel is gone in flakes and the sheet rusts
                for (V c : {V(7.7f, 0, -2.2f), V(-4.9f, 0, -3.4f)}) { float r = len(a.x - c.x, a.z - c.z), t = std::atan2(a.z - c.z, a.x - c.x), e = r - 1.05f - .95f * cloud(V(std::cos(t) * 1.9f, std::sin(t) * 1.9f, c.x), 4, 973) - .35f * cloud(s.p * 2.2f, 3, 978), in = ramp(.04f, -.04f, e); if (in > 0) { Matter k = raw_steel(s, X, .7f); k.high = 0; lay(k, matter(mix(V(.060f, .030f, .018f), V(.150f, .062f, .028f), ramp(-.4f, .5f, cloud(s.p * 1.8f, 4, 974))), .88f), ramp(.55f, .1f, r) * .3f + ramp(.3f, 1.0f, r)); lay(m, k, in); m.high = mix(m.high, 0, in); } lay(m, matter(V(.20f, .100f, .052f), .8f), ramp(.35f, .0f, e) * (1 - in) * .45f + ramp(.5f, .1f, std::fabs(a.x - c.x + .15f * cloud(V(1, 2, a.z * .4f), 3, 979))) * ramp(-3.6f, -.6f, a.z - c.z) * (a.z < c.z ? .42f : 0.f)); }
                brush(s, m, a.z + 5.2f, a.x, .95f); } else { lay(m, matter(V(.12f, .055f, .030f), .85f), .6f); }
            float run = ramp(.30f, .75f, cloud(V(a.x * 1.1f, 3, a.z * .10f), 4, 976)); lay(m, matter(V(.24f, .135f, .070f), .7f), run * .22f); grime(m, s, .9f, .4f); rain(m, s, .7f); smear(m, s, .35f); dusting(m, s, .35f); }).loose(.022f).dense(1.25f); until(how);
        vector<Pose> k; for (float x : {-1.f, 1.f}) for (float z : {-1.f, 1.f}) k.push_back(S.face(x * (W - 1.7f), 1.12f, z * (H - 1.7f))); screws(f, part, "sign_bolts", k, .42f, HEX, [](const Spot& s, Matter& m) { m = raw_steel(s, X, .7f); lay(m, matter(V(.15f, .066f, .030f), .85f), ramp(-.1f, .5f, cloud(s.p * 2.4f, 4, 977)) * .7f); grime(m, s, 1, .5f); }, 51, false); until(how);
        tongues(S, "sign_tongue", 5.6f, 1.62f, H - .3f, how);
    }

    // ------------------------------------------------------------------------------------------------ HEAVY: a door of AGNES, and a cap of pressed boiler plate on the right shoulder
    void heavy() {
        begin("heavy"); const Seat S = chest(V(-2.1f, 17.55f, 128.9f), 32, 3.0f); const Weigh how = whole(S.back(V())); const float r1 = 9.9f;
        band("door_band", 125.6f);
        auto dish = [=](float r) { return r < 6.9f ? 1.55f + .75f * sat(1 - sq_(r / 6.9f)) : 1.55f; };
        const Pose o = S.face(0, 1.5f, 0); const Ink name = mark(o.t, S.q.m[0], S.q.m[2], .46f), chalk = mark(o.t, S.q.m[0], S.q.m[2], .17f), ring_ = mark(o.t, S.q.m[0], S.q.m[2], .20f); name->text("AGNES", 0, -.95f, 2.5f, 1).press(.02f); chalk->text("I DO", .4f, -4.3f, 1.35f, 1).press(.012f); ring_->text("No 2", 0, 3.4f, 1.15f, 1).press(.014f); name->reach = chalk->reach = ring_->reach = 1.0f;
        auto read = [=, this](const Ink& m, V a) { return (*m)(o.t + S.q.m[0] * a.x + S.q.m[2] * a.z); };
        auto g = [=, this](V p) {
            V a = S.flat(p); float r = len(a.x, a.z), d = Bev(r - r1, In(a.y, 0, 1.55f), .16f); d = Us(d, Ell(V(a.x, a.y - 1.2f, a.z), V(7.4f, 1.15f, 7.4f)), .5f);                                                       // the cast plate and its belly
            d = Us(d, Bev(std::fabs(r - 9.05f) - .72f, In(a.y, 0, 2.15f), .22f), .25f);                                                                                                                          // the rim that sits in the wall of the boiler
            for (float v : {-4.9f, 4.9f}) { V b(a.x + 10.6f, a.y - 1.05f, a.z - v); float e = Rnd(Box2(b.x - .9f, b.y, 1.9f, .85f, .3f), std::fabs(b.z) - 1.25f, .16f); e = min(e, Rnd(len(b.x + .55f, b.y) - 1.08f, std::fabs(b.z) - 1.25f, .14f)); e = Cut(e, len(b.x + .55f, b.y) - .50f, .05f); d = Us(d, e, .3f); }      // two lugs, where it once hung on its hinge
            { V b(a.x - 7.0f, a.y - 1.9f, a.z + 5.9f); float c = std::cos(.72f), s = std::sin(.72f); V k(b.x * c - b.z * s, b.y, b.x * s + b.z * c); d = Us(d, Rnd(Box2(k.x, k.y, 1.75f, .55f, .25f), std::fabs(k.z) - .62f, .2f), .3f); }                       // the nose the latch gripped
            return d; };
        slab(S, "door", 13.2f, 2.6f, 10.4f, .13f, g).detail([=, this](V p) { V a = S.flat(p); float d = g(p) + cast_skin(p) * 2.2f + dings(p, .03f, 1.3f); if (a.y > 1.2f) { d = raise(d, read(name, a), .17f); d = raise(d, read(ring_, a), .09f); } float r = len(a.x, a.z); return d + .05f * std::exp(-sq_((r - 7.55f) / .14f)); }).paint([=, this](const Spot& s, Matter& m) {
            V a = S.flat(s.p); float r = len(a.x, a.z); m = phosphate(s, .55f, Z); float n = cloud(s.p * .5f, 5, 981); m.col = mix(V(.046f, .042f, .039f), V(.072f, .058f, .048f), ramp(-.3f, .6f, n)) * (1 + .25f * cloud(s.p * 3, 3, 982)); m.rough = .62f + .12f * n; m.metal = .75f; m.high = 0;
            lay(m, matter(V(.150f, .062f, .029f), .9f), ramp(.12f, .7f, cloud(s.p * .9f, 5, 983) + .5f * hollow(s)) * .62f); lay(m, matter(V(.026f, .024f, .023f), .8f), ramp(7.2f, 2.0f, r + 2.2f * cloud(s.p * .3f, 3, 984)) * .5f);                    // rust in the corners, soot in the middle
            float up = a.y > 1.2f ? read(name, a) : 1.f; Matter b = raw_steel(s, X, .45f); b.high = 0; lay(m, b, max(ramp(.02f, -.05f, up) * ramp(.2f, .8f, .75f + .5f * cloud(s.p * 1.7f, 4, 985)), rubbed(s, .62f, 1.4f)) * .85f);
            if (a.y > 1.2f) { ink(m, s, read(chalk, a) - .02f + .05f * grit(s.p * 7, 986), V(.55f, .54f, .50f), .72f, .95f); float t = std::atan2(a.z, a.x); if (t > -2.75f && t < -.42f) brush(s, m, r - 9.05f, t * 9, .62f); }
            grime(m, s, .8f, .5f); rain(m, s, .5f); smear(m, s, .3f); dusting(m, s, .5f); }).loose(.03f).dense(1.1f); until(how);
        vector<Pose> k; for (int i = 0; i < 10; i++) { float t = (i + .5f) * PI / 5; k.push_back(S.face(std::cos(t) * 7.55f, 1.50f, std::sin(t) * 7.55f)); } screws(f, part, "door_rivets", k, .50f, RIVET, with_([](const Spot& s, Matter& m) { m = phosphate(s, .7f, Z); m.col = m.col * 1.2f; lay(m, matter(V(.15f, .062f, .029f), .9f), ramp(0, .6f, cloud(s.p * 1.6f, 4, 987)) * .5f); }), 61, false); until(how);
        tongues(S, "door_tongue", 4.6f, 2.40f, r1 - 1.3f, how);
        // the cap: a half shell round the shoulder, two pressed ribs, a rolled rim
        const V J = P.rest.f[size_t(P.id("upperarm_r"))].t, E = P.rest.f[size_t(P.id("lowerarm_r"))].t, A = unit(E - J), U = unit(Z - A * A.z); V F = cross(A, U); if (F.y < 0) F = -F; const float turn_ = -.10f;
        auto arm = [=](V p) { V d = p - J; float t = dot(d, A), u = dot(d, U), v = dot(d, F), r = len(u, v); return V((std::atan2(v, u) - turn_) * 8.6f, r, t); };      // round the arm from its top (cm), from its axis, down the arm
        auto wide = [](float t) { return 7.55f + 2.15f * (1 - std::exp(-max(t + 1.6f, 0.f) / 4.2f)); }; auto skirt = [](V a) { return Box2(a.x, a.z - 4.4f, 11.2f, 6.0f, 4.2f); };
        auto cap = [=](V p) { V a = arm(p); float e = max(skirt(a), 22.2f - len(p - V(0, 1.2f, 158))), h = a.y - wide(a.z); h -= .30f * (std::exp(-sq_((a.z - 3.1f) / .62f)) + std::exp(-sq_((a.z - 6.0f) / .62f))) * ramp(0, -1.6f, e); return min(Rnd(e, In(h, 0, .42f), .12f), len(e + .28f, h - .34f) - .34f); };
        const Weigh lift = whole(J + A * 4 + U * 8); f.add(part, "cap", J + A * 4 - V(15), J + A * 4 + V(15), .13f, cap).detail([=](V p) { return cap(p) + dings(p, .035f, 1.6f); }).paint([=](const Spot& s, Matter& m) { V a = arm(s.p); m = enamel(s, V(.52f, .49f, .40f), .74f, V(.13f, .048f, .028f), .38f); lay(m, matter(V(.16f, .068f, .031f), .88f), ramp(.18f, .75f, cloud(s.p * .8f, 5, 988) + .4f * hollow(s)) * .6f); if (a.y > wide(a.z)) brush(s, m, a.z - 8.55f, a.x, .60f); grime(m, s, .8f, .4f); rain(m, s, .7f); smear(m, s, .4f); dusting(m, s, .5f); }).loose(.028f); until(lift);
        vector<Pose> n; for (float x : {-8.8f, -3.0f, 3.0f, 8.8f}) for (float t : {-.15f, 9.05f}) { if (t < 1 && std::fabs(x) > 6) continue; float w = x / 8.6f + turn_; V d = U * std::cos(w) + F * std::sin(w); V p = J + A * t + d * (wide(t) + .42f); if (len(p - V(0, 1.2f, 158)) > 23.2f) n.push_back(on(p, d, A)); } screws(f, part, "cap_rivets", n, .34f, RIVET, with_([](const Spot& s, Matter& m) { m = phosphate(s, .7f, Z); }), 71, false); until(lift);
        auto strap = [=, this](V p) { V a = arm(p); return Gear::Over(max(std::fabs(a.z - 6.4f) - 1.1f, p.x + 14.8f), C.D(p), -.25f, .40f, .1f); }; f.add(part, "cap_strap", J + A * 6.4f - V(12), J + A * 6.4f + V(12), .11f, strap).paint(Gear::hide_(V(.066f, .037f, .021f), .6f)).loose(.018f); until([this](V p) { return C.on(p); });
    }

    // ------------------------------------------------------------------------------------------------ BELL: as thick as the door, at half the weight
    void bell() {
        begin("bell"); const Seat S = chest(V(-1.9f, 17.5f, 129.0f), 23, 1.5f); const Weigh how = whole(S.back(V())); const float T = 9.9f;
        band("bell_band", 128.6f);
        auto half = [=](float v) { return mix(9.7f, 7.1f, std::pow(sat((v + T) / (2 * T)), .75f)); };                                                                                                          // narrow at the waist of the bell, wide at its lip
        auto out = [=](float v) { return .95f + .95f * std::exp(-sq_((v + 7.4f) / 2.1f)) + .30f * ease(-3, -8, v) - .95f * (1 - std::sqrt(sat(1 - sq_(sat((1.3f - T - v) / 1.3f))))); };
        auto wires = [](float v) { float w = 0; for (V k : {V(-3.4f, .24f, .30f), V(-4.15f, .16f, .20f), V(6.9f, .22f, .28f), V(7.6f, .14f, .18f), V(2.1f, .13f, .16f)}) w += k.y * std::sqrt(sat(1 - sq_((v - k.x) / k.z))); return w; };
        auto saw = [=](V a) { float x = std::fabs(a.x) - half(a.z) + .16f * cloud(V(a.z * .5f, a.x > 0 ? 3 : 9, 1), 3, 991), up = a.z - T + .35f * cloud(V(a.x * .35f, 5, 1), 3, 992); return max(x, up); };      // the cut of a hacksaw is never quite straight
        const V hole(3.9f, 0, -.6f); auto crack = [=](V a) { float t = sat((a.z + T + .4f) / (hole.z + T)); float x = 2.6f + 1.3f * t + .45f * cloud(V(a.z * .55f, 2, 7), 4, 993); return a.z < hole.z ? std::fabs(a.x - x) - mix(.10f, .035f, t) : 9.f; };
        const Pose o = S.face(0, 1.0f, 0); const Ink say = mark(o.t, S.q.m[0], S.q.m[2], .215f); say->text("VIVOS VOCO", 0, 3.55f, 1.55f, 1).press(.02f); say->reach = 1.0f;
        auto read = [=, this](const Ink& m, V a) { return (*m)(o.t + S.q.m[0] * a.x + S.q.m[2] * a.z); };
        auto g = [=, this](V p) { V a = S.flat(p); float h = out(a.z); float d = Rnd(max(saw(a), -T - a.z), In(a.y, 0, h), .12f); return Cut(d, len(a.x - hole.x, a.z - hole.z) - .42f, .04f); };
        slab(S, "bell", 10, 2.4f, T + .3f, .12f, g).detail([=, this](V p) { V a = S.flat(p); float d = g(p) - (saw(a) < -.25f && a.y > .3f ? wires(a.z) : 0); if (a.y > .3f) { d = raise(d, read(say, a), .15f); float e = Gear::horn(a.x * .86f, (a.z + .85f) * .86f); d -= .12f * ramp(.09f, -.10f, e); } d = max(d, -max(crack(a), .30f - a.y)); if (saw(a) > -.10f) d += .025f * weave((a.y * .8f + a.z * .25f) / .16f); return d + cast_skin(p) * 1.2f + dings(p, .018f, 1.1f); }).paint([=, this](const Spot& s, Matter& m) {
            V a = S.flat(s.p); m = bronze(s, .55f, .62f); float n = cloud(V(s.p.x * .8f, s.p.y * .8f, s.p.z * .22f), 5, 994); lay(m, matter(mix(V(.085f, .19f, .145f), V(.20f, .35f, .28f), ramp(-.4f, .5f, cloud(s.p * 2.4f, 4, 995))), .88f), ramp(.10f, .55f, n + .35f * hollow(s)) * .72f);           // years in the rain on a tower
            if (a.y > .3f) { Matter b = matter(V(.60f, .40f, .20f), .30f, 1); lay(m, b, max(ramp(.02f, -.05f, read(say, a)) * .75f, rubbed(s, .55f, 1.2f) * .8f)); if (wires(a.z) > .10f) lay(m, b, .35f); }
            if (saw(a) > -.13f || (std::fabs(len(a.x - hole.x, a.z - hole.z) - .42f) < .07f && a.y < out(a.z) - .05f)) { Matter b = matter(V(.72f, .50f, .26f) * (1 + .15f * weave((a.y * .8f + a.z * .25f) / .16f)), .34f, 1); lay(m, b, .85f); }                                                      // fresh metal where it was cut
            float c = crack(a); if (c < .12f && a.y > .2f) lay(m, matter(V(.018f, .022f, .018f), .9f), ramp(.10f, .0f, c)); brush(s, m, a.z + 6.9f, a.x, .85f); grime(m, s, .8f, .4f); rain(m, s, .5f); smear(m, s, .4f); dusting(m, s, .3f); }).loose(.022f).dense(1.2f); until(how);
        vector<Pose> k; for (float x : {-1.f, 1.f}) k.push_back(S.face(x * 7.1f, 1.02f, -.9f)); screws(f, part, "bell_bolts", k, .46f, HEX, with_([](const Spot& s, Matter& m) { m = raw_steel(s, X, .6f); m.col = m.col * .8f; }), 81, false); until(how);
        tongues(S, "bell_tongue", 4.5f, 1.34f, T - .2f, how);
    }

    // ------------------------------------------------------------------------------------------------ BIG PACKS. From afar one has to see how much somebody can carry: with the third size a mattress from the wards lies
    // rolled up across the pack, wider than the shoulders; with the fourth a folded stretcher stands beside it, taller than the head. Both carry the colour of the crew where nothing hides it.
    Weigh pack() const { Held h; h.b[0] = P.id("spine_04"); return [h](V) { return h; }; }
    static constexpr float LONG = 32.5f, FAT = 7.6f, TIE = 13.5f;                                      // half its length, its radius, where the ropes are
    struct Coil { float x, r, t, w, R; };                                                             // along it, from its middle line, angle (0 ahead, PI/2 up), how far round from its free edge (0..1), radius there
    static Coil coil(V p) {
        V a = p - V(0, -22.6f, 150.2f); a.z += 1.7f * sq_(a.x / LONG); Coil c; c.x = a.x; c.r = len(a.y, a.z); c.t = std::atan2(a.z, a.y); float w = (-2.62f - c.t) / (2 * PI); c.w = w - std::floor(w);
        const float e = .028f; c.R = FAT + .55f - 1.1f * c.w; if (c.w > 1 - e) c.R = mix(c.R, FAT + .55f, (c.w - 1 + e) / e);                          // the free edge lies on the turn below it
        c.R += .45f * cloud(V(a.x * .11f, std::cos(c.t) * .9f, std::sin(c.t) * .9f), 3, 941) - 1.05f * std::exp(-sq_((std::fabs(a.x) - TIE) / 2.3f)); return c;
    }
    static float tuft(const Coil& c) { float x = c.x - 5.4f; x -= 10.8f * std::round(x / 10.8f); float y = (c.t + .4f) * FAT, k = 2 * PI * FAT / 6; y -= k * std::round(y / k); return len(x, y); }   // cm to the next button
    static float bed(V p, bool fine) {
        const Coil c = coil(p); const float e = std::fabs(c.x) - LONG + .7f * cloud(V(p.y * .16f, p.z * .16f, c.x > 0 ? 2 : 7), 3, 942), u = tuft(c); float R = c.R - .50f * std::exp(-sq_(u / 1.5f));
        float d = Rnd((c.r - R) * .8f, e, 2.2f);
        if (fine) {
            float q = (FAT + .7f - c.r) / 2.35f - c.w; q = std::fabs(q - std::round(q)) * 2.35f; d += ramp(-2.0f, -.5f, e) * (.55f * ramp(.50f, .04f, q) + .10f * sq_(q - 1.1f));                                              // its turns, seen from the end
            float edge = min(c.w, 1 - c.w) * 2 * PI * FAT; if (c.r > c.R - 1.4f) d -= .16f * std::exp(-sq_((edge - .5f) / .28f)) * (c.w < .5f ? 1 : 0);                                                                           // the welt along its free edge
            d -= .05f * std::exp(-sq_(u / .34f)) + .10f * cloud(V(c.x * .9f, std::cos(c.t) * 2.4f, std::sin(c.t) * 2.4f), 4, 943); float k = std::fabs(c.x) - TIE; d += .16f * std::exp(-sq_(k / 3.4f)) * cloud(V(c.x * .16f, c.t * 5.5f, 4), 3, 944);
        }
        return d;
    }
    static float twist(float across, float up, float along) { return std::fabs(std::sin(1.5f * (std::atan2(up, across) + along * 2.3f))); }                                                                                        // three strands
    static Coat hemp(function<float(V)> strand) { return [=](const Spot& s, Matter& m) { Gear::rag(s, m, "twill", 2.2f, V(.235f, .178f, .104f), .6f); m.col = m.col * (.50f + .62f * strand(s.p)); }; }
    void mattress() {
        begin("mattress"); const Weigh how = pack(); const float a = 24 * PI / 180; const V M(0, -22.6f, 150.2f), O(0, -std::cos(a), std::sin(a)), U(0, std::sin(a), std::cos(a));
        const Ink one = mark(M + O * FAT, -X, U, .27f), two = mark(M + O * FAT, -X, U, .17f); one->text("SAINT CECILIA", 0, .25f, 1.85f, 1, true).press(.012f); two->text("WARD 3   BED 14", 0, -2.0f, 1.25f, 1).press(.010f);
        auto label = [=](V p) { V a = p - M - O * FAT; return Box2(a.x + .1f * std::sin(a.z), dot(a, U), 9.6f, 2.9f, .25f); };                      // a strip of linen, sewn on
        printf("  SAINT CECILIA is %.1f cm wide, the bed %.1f\n", Mark::width("SAINT CECILIA", 1.85f), Mark::width("WARD 3   BED 14", 1.25f));
        f.add(part, "mattress", V(-LONG - 2, -33, 138), V(LONG + 2, -12, 161), .20f, [](V p) { return bed(p, false); }).detail([=](V p) { float d = bed(p, true), l = dot(p - M, O) > 3 ? label(p) : 9.f; return d - .07f * ramp(.05f, -.05f, l) + .05f * std::exp(-sq_((l + .32f) / .07f)); }).paint([=](const Spot& s, Matter& m) {
            const Coil c = coil(s.p); const float e = std::fabs(c.x) - LONG; const bool out = c.r > c.R - 1.6f && e < -1.3f; Gear::rag(s, m, "twill", 4.5f, V(.40f, .360f, .275f), .6f); m.col = m.col * (1 + .12f * cloud(s.p * .3f, 3, 945));
            if (out) { float x = c.x - 5.4f * std::round(c.x / 5.4f); x = std::fabs(x + .05f * cloud(V(c.t * 3, c.x, 2), 3, 946)); float k = max(ramp(.62f, .52f, x), max(ramp(.13f, .05f, std::fabs(x - 1.12f)), ramp(.11f, .04f, std::fabs(x - 1.55f)))); Matter blue = m; blue.col = V(.042f, .058f, .112f) * (1 + .3f * cloud(s.p * 1.4f, 3, 947)); lay(m, blue, k * .86f); }
            else { float q = (FAT + .7f - c.r) / 2.35f - c.w; q = std::fabs(q - std::round(q)) * 2.35f; m.col = m.col * (1 - .72f * ramp(.45f, .05f, q)); }
            float n = cloud(V(c.x * .085f, std::cos(c.t) * .8f, std::sin(c.t) * .8f + 5), 4, 948); lay(m, matter(V(.175f, .112f, .056f), .9f), ramp(.16f, .40f, n) * .45f + ramp(.045f, .0f, std::fabs(n - .17f)) * .55f);                              // what soaked in, and its rim
            if (out) brush(s, m, std::fabs(c.x) - 26.0f, c.t * FAT, 2.7f);
            if (float l = dot(s.p - M, O) > 3 ? label(s.p) : 9.f; l < .05f) { Matter k; Gear::rag(s, k, "canvas", 3, V(.47f, .445f, .375f), .55f); Gear::needle(k, l + .32f, s.p.x); lay(m, k, ramp(.03f, -.03f, l)); }
            float u = tuft(c); if (u < .5f && out && !(dot(s.p - M, O) > 3 && label(s.p) < .2f)) lay(m, matter(V(.12f, .10f, .075f), .8f), ramp(.42f, .30f, u)); if (dot(s.p - M, O) > 3) { ink(m, s, (*one)(s.p), V(.034f, .030f, .036f), .90f); ink(m, s, (*two)(s.p), V(.034f, .030f, .036f), .84f); } grime(m, s, 1, .45f); rain(m, s, .8f); smear(m, s, .4f); dusting(m, s, .6f); }).loose(.05f).dense(.95f); until(how);
        auto tie = [](V p, bool fine) { const Coil c = coil(p); float x = std::fabs(c.x) - TIE, y = c.r - c.R - .30f, d = len(x, y) - .52f; if (fine) d -= .10f * twist(x, y, c.t * FAT) - .05f; return d * .85f; };
        for (float s : {-1.f, 1.f}) {
            const string n = s < 0 ? "_a" : "_b"; f.add(part, "tie" + n, V(s * TIE - 1.2f, -32.5f, 140), V(s * TIE + 1.2f, -13, 160.5f), .10f, [=](V p) { return tie(p, false); }).detail([=](V p) { return tie(p, true); }).paint(hemp([](V p) { const Coil c = coil(p); return twist(std::fabs(c.x) - TIE, c.r - c.R - .30f, c.t * FAT); })).loose(.02f).dense(.8f); until(how);
            Pose k; { const float b = 20 * PI / 180; V o(0, -std::cos(b), std::sin(b)); k.m[0] = X; k.m[1] = o; k.m[2] = V(0, std::sin(b), std::cos(b)); V at = V(s * TIE, -22.6f, 150.2f - 1.7f * sq_(TIE / LONG)); float r = 10; while (r > 5 && tie(at + o * r, false) > 0) r -= .03f; k.t = at + o * r; }
            auto ends = std::make_shared<vector<Cord>>(); ends->push_back(Cord({V(.2f, .3f, .1f), V(1.1f, .75f, -.9f), V(1.7f, .55f, -2.8f), V(2.0f, -.1f, -5.0f)}, .40f)); ends->push_back(Cord({V(-.2f, .3f, .1f), V(-1.0f, .8f, -.8f), V(-1.3f, .7f, -2.4f), V(-2.2f, .3f, -3.9f)}, .40f));
            auto knot = [=](V p) { V b = k.in(p); float d = min(Cap(b, V(-1.05f, .05f, .25f), V(1.05f, .30f, -.25f), .55f), Cap(b, V(.05f, .15f, .95f), V(-.05f, .30f, -.95f), .55f)); for (auto& c : *ends) d = min(d, max(c(b), c.ends(b))); return d; };
            f.add(part, "knot" + n, k.t - V(4.2f, 4, 6), k.t + V(4.2f, 4, 3), .08f, knot).detail([=](V p) { V b = k.in(p); return knot(p) + .05f - .09f * std::fabs(std::sin((b.x * .7f + b.z) * 3.2f)); }).paint(hemp([=](V p) { V b = k.in(p); return std::fabs(std::sin((b.x * .7f + b.z) * 3.2f)); })).loose(.018f).dense(.8f); until(how);
        }
    }
    void stretcher() {
        begin("stretcher"); const Weigh how = pack(); const V F(-20.6f, -33.2f, 97.5f), T(-24.6f, -38.0f, 206.5f); const float H = len(T - F), G = 2.4f, A = 13, B = 97;      // foot, top; half the way between its poles; where the canvas begins and ends
        Pose q; q.t = F; q.m[2] = unit(T - F); { V k = unit(V(.80f, -.60f, 0)); q.m[0] = unit(k - q.m[2] * dot(k, q.m[2])); q.m[1] = cross(q.m[2], q.m[0]); }
        auto pole = [=](V a) { float x = std::fabs(a.x) - G, up = a.z - (H - 12.5f), lo = 11 - a.z, k = max(up, lo), r = 1.70f - .22f * ramp(0, .8f, k) + .24f * std::exp(-sq_((min(H - a.z, a.z) - 1.5f) / 1.3f)); return Rnd(len(x, a.y) - r, std::fabs(a.z - H * .5f) - H * .5f, .7f); };
        auto wood = [=](V p) { return pole(q.in(p)); };
        f.add(part, "poles", mn(F, T) - V(6, 6, 2), mx(F, T) + V(6, 6, 2), .14f, wood).detail([=](V p) { return wood(p) + dings(p, .025f, 1.2f); }).paint([=](const Spot& s, Matter& m) { V a = q.in(s.p); m = walnut(s, q.m[2], .6f); m.col = m.col * V(2.3f, 2.35f, 2.2f); float k = max(a.z - (H - 12.5f), 11 - a.z); m.col = m.col * mix(1, .55f, ramp(-.5f, 1.5f, k)); m.rough = mix(m.rough, .42f, ramp(0, 2, k) * .6f); grime(m, s, 1, .4f); rain(m, s, .6f); dusting(m, s, .4f); }).loose(.025f).dense(.8f); until(how);
        // the canvas, wound round both
        struct Wrap { float d, t, w; }; auto wrap = [=](V a) { Wrap k; float x = max(std::fabs(a.x) - G, 0.f); k.d = len(x, a.y); k.t = std::atan2(a.y * 1.5f, a.x); float w = (k.t - 2.2f - a.z * .006f) / (2 * PI); k.w = w - std::floor(w); float h = 2.95f + .32f - .64f * k.w; if (k.w > .955f) h = mix(h, 3.27f, (k.w - .955f) / .045f);
            h += .42f * cloud(V(std::cos(k.t + a.z * .012f) * 1.15f, std::sin(k.t + a.z * .012f) * 1.15f, a.z * .045f), 3, 951); for (float z : {27.f, 74.f}) h -= .60f * std::exp(-sq_((a.z - z) / 2.6f)); h += .22f * ramp(6, 0, min(a.z - A, B - a.z)); k.d -= h; return k; };
        auto cloth_ = [=](V p, bool fine) { V a = q.in(p); Wrap k = wrap(a); float e = In(a.z, A, B) + .55f * cloud(V(std::cos(k.t), std::sin(k.t), a.z > 50 ? 3 : 8), 3, 952), d = Rnd(k.d * .85f, e, .55f); if (fine) { float bend = k.t * 3.4f + a.z * .55f; d += .10f * cloud(V(bend * .42f, (k.t * 3.4f - a.z * .55f) * .16f, 1), 4, 953) + .07f * cloud(V(std::cos(k.t) * 2.2f, std::sin(k.t) * 2.2f, a.z * .16f), 4, 958) - .14f * std::exp(-sq_((k.w * 24 - .55f) / .30f)); float t = std::fabs(-k.d / .85f - std::round(-k.d / .85f)) * .85f; d += ramp(-.7f, -.1f, e) * .35f * ramp(.22f, .02f, t); for (float z : {27.f, 74.f}) d += .26f * std::exp(-sq_((a.z - z) / 5)) * cloud(V(std::cos(k.t) * 3.2f, std::sin(k.t) * 3.2f, a.z * .10f), 3, 954); } return d; };
        const V o = unit(V(-.34f, -.94f, 0)), left = unit(cross(q.m[2], o)) * (cross(q.m[2], o).x > 0 ? 1.f : -1.f); const Ink name = mark(q.out(V(0, 0, 50.5f)) + o * 3.4f, q.m[2], left, .44f); name->text("SAINT CECILIA", 0, 0, 2.9f, 1, true).press(.02f);
        f.add(part, "canvas", mn(F, T) - V(7, 7, 0), mx(F, T) + V(7, 7, 0), .16f, [=](V p) { return cloth_(p, false); }).detail([=](V p) { return cloth_(p, true); }).paint([=](const Spot& s, Matter& m) {
            V a = q.in(s.p); Wrap k = wrap(a); Gear::rag(s, m, "canvas", 5, V(.365f, .335f, .250f), .45f); m.col = m.col * (1 + .16f * cloud(s.p * .18f, 3, 955)); Gear::needle(m, k.w * 24 - 1.0f, a.z);
            float n = cloud(V(std::cos(k.t) * .9f, std::sin(k.t) * .9f, a.z * .055f), 4, 956) - .55f * sq_((a.z - 60) / 26); lay(m, matter(V(.074f, .029f, .018f), .85f), ramp(.02f, .16f, n) * .80f + ramp(.05f, 0, std::fabs(n - .03f)) * .18f);                                                      // somebody has lain on it
            if (dot(s.n, o) > .1f) ink(m, s, (*name)(s.p), V(.028f, .027f, .029f), .74f); brush(s, m, a.z - 91.6f + .25f * std::sin(k.t * 2 + 1), k.t * 4.6f, 3.4f); grime(m, s, .8f, .4f); rain(m, s, .22f); smear(m, s, .5f); dusting(m, s, .5f); }).loose(.035f).dense(.95f); until(how);
        // two belts round it, the irons that hold the poles apart, and the cup it stands in, riveted to the frame of the pack
        for (float z : {27.f, 74.f}) {
            auto belt = [=](V p) { V a = q.in(p); float d = wrap(a).d; return Rnd(max(d - .36f, -.25f - d) * .85f, std::fabs(a.z - z) - 1.35f, .1f); }; const string n = z < 50 ? "_a" : "_b"; V c = q.out(V(0, 0, z)); f.add(part, "belt" + n, c - V(6.5f, 6.5f, 2.6f), c + V(6.5f, 6.5f, 2.6f), .09f, belt).paint([=](const Spot& s, Matter& m) { Gear::hide_(V(.074f, .041f, .023f), .65f)(s, m); V a = q.in(s.p); Gear::needle(m, std::fabs(a.z - z) - 1.05f, wrap(a).t * 4); }).loose(.018f).dense(.8f); until(how);
            float r = 2; while (r < 8 && belt(c + o * r) > 0) r += .04f; while (r < 8 && belt(c + o * r) < 0) r += .04f; Pose b; b.t = c + o * r; b.m[1] = o; b.m[2] = q.m[2]; b.m[0] = cross(b.m[1], b.m[2]); auto ring = [=](V p) { V a = b.in(p); float d = len(Box2(a.x, a.z, 1.35f, 1.75f, .3f), a.y - .10f) - .19f; return min(d, Cap(a, V(-1.35f, .16f, 0), V(1.5f, .30f, 0), .13f)); };
            f.add(part, "buckle" + n, b.t - V(2.6f, 2.6f, 2.6f), b.t + V(2.6f, 2.6f, 2.6f), .05f, ring).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .6f); m.col = m.col * .8f; grime(m, s, 1, .5f); }).loose(.012f).dense(.8f); until(how);
        }
        auto iron = [=](V p) { V a = q.in(p); float d = 9; for (float z : {A - 2.6f, B + 2.4f}) { float h = std::fabs(a.z - z); d = min(d, Rnd(len(std::fabs(a.x) - G, a.y) - 2.02f, h - 1.0f, .1f)); d = min(d, Rnd(Box2(a.x, a.y - 1.9f, G + .6f, .28f, .1f), h - .8f, .1f)); d = min(d, Rnd(len(a.x, a.z - z) - .5f, In(a.y, 1.6f, 2.75f), .1f)); } return d; };
        f.add(part, "irons", mn(F, T) - V(7, 7, 0), mx(F, T) + V(7, 7, 0), .10f, iron).paint(with_([](const Spot& s, Matter& m) { m = phosphate(s, .7f, Z); lay(m, matter(V(.15f, .063f, .030f), .9f), ramp(.05f, .6f, cloud(s.p * 1.3f, 4, 957) + .4f * hollow(s)) * .7f); })).loose(.02f).dense(.8f); until(how);
        auto cup = [=](V p) { V a = q.in(p); float d = len(max(std::fabs(a.x) - G, 0.f), a.y), r = 2.15f + .10f * ease(2, 8, a.z); float in = Rnd(max(d - r - .38f, r - d), In(a.z, -1.2f, 8.6f), .12f); in = min(in, Rnd(d - r - .3f, In(a.z, -1.5f, -.6f), .15f)); return in; };
        f.add(part, "cup", F - V(7, 7, 3), F + V(7, 7, 11), .10f, cup).paint([=](const Spot& s, Matter& m) { Gear::hide_(V(.060f, .034f, .020f), .7f)(s, m); V a = q.in(s.p); Gear::needle(m, a.z - 8.0f, wrap(a).t * 4); Gear::needle(m, a.z + .4f, wrap(a).t * 4); }).loose(.02f).dense(.8f); until(how);
        { const V a(-13.3f, -29.4f, 95.6f), b(-18.3f, -31.6f, 101.5f), c(-18.0f, -31.4f, 97.2f); auto lug = [=](V p) { return min(Cap(p, a, b, .62f), Cap(p, a, c, .62f)); }; f.add(part, "lug", mn(a, mn(b, c)) - V(1), mx(a, mx(b, c)) + V(1), .09f, lug).paint(Gear::hide_(V(.066f, .037f, .021f), .7f)).loose(.02f).dense(.7f); until(how); }
        // and the rope that ties it to the mattress: the tightest loop round the two
        { const float at = (149.4f - F.z) / (T.z - F.z); const V m(0, -22.6f, 149.4f), c = mix(F, T, at); const float x = -22.3f; vector<V> k; for (int i = 0; i <= 19; i++) { float t = i * 2 * PI / 18; V n(0, std::cos(t), std::sin(t)); const float big = FAT + .80f, small = 3.2f + .42f + G * std::fabs(dot(q.m[0], n)); V p = dot(m, n) + big > dot(c, n) + small ? m + n * big : c + q.m[0] * (G * (dot(q.m[0], n) < 0 ? -1.f : 1.f)) + n * 3.62f; k.push_back(V(x + .5f * std::sin(t * .5f), p.y, p.z)); } auto r = std::make_shared<Cord>(k, .50f, 6);
          f.add(part, "loop", r->lo, r->hi, .10f, [=](V p) { return (*r)(p); }).detail([=](V p) { float l = 0, t = 0; float d = (*r)(p, &l, &t); return d + .05f - .10f * std::fabs(std::sin(1.5f * (t + l * 2.3f))); }).tube(r->c, X).paint(hemp([=](V p) { float l = 0, t = 0; (*r)(p, &l, &t); return std::fabs(std::sin(1.5f * (t + l * 2.3f))); })).loose(.02f).dense(.8f); until(how); }
    }
};

int main(int argc, char** argv) {
    Forge f("plates", argc, argv); Person P; if (!P.load("Saved/Crew/person.body")) return 1; Courier C(P); if (!C.load()) return 1;
    f.budget[0] = 46000; f.budget[1] = 11600; f.budget[2] = 3300; for (auto& b : P.b.bones) f.bones.push_back(b.name); f.eyes = {V(0, 300, 130), V(-150, 260, 130), V(150, 260, 130), V(-300, 0, 130)}; f.near_eye = 300;
    Plates K(f, C); string how = f.value("stance"); if (how.empty()) how = "rest"; Stance show = P.rest; P.refresh(show); if (how != "rest" && !P.stance("Saved/Crew/" + how + ".pose", show)) return 1; P.refresh(show);
    auto bent = [](const Lin& l, const Held& h) { Bent b; b.x = l.x; b.y = l.y; b.z = l.z; b.t = l.t; for (int k = 0; k < 4; k++) { b.b[k] = h.b[k]; b.w[k] = h.w[k]; } return b; };
    f.bend = [&, bent](int piece, V p) { return bent(Lin(), K.by[size_t(piece)](p)); }; f.stand = [&, bent](int piece, V p) { Held h = K.by[size_t(piece)](p); return bent(Person::blend(show, h), h); };
    string only = f.value("show"); if (only.empty()) only = "middle"; Pose away; away.t = V(0, 0, 900); for (auto& p : f.parts) p.shown = {("+" + only + "+").find("+" + p.name + "+") != string::npos ? Pose() : away};
    const bool wide = only.find("mattress") != string::npos;
    if (!f.said("alone")) f.guests = [&](Room& r) { C.stand(r, show, wide); if (how != "rest" && show.armed) return guest(r, f.value("gun").size() ? f.value("gun") : "vigil", show.gun); return true; };
    V c = show.f[size_t(P.id("spine_03"))].t; c.z = 128;
    f.shots = {{"front", c + V(8, 96, 6), c + V(-2, 6, 0), 40, false, 1100, 1100, 28}, {"close", c + V(14, 52, 4), c + V(-2, 10, 0), 36, false, 1200, 1100, 32}, {"side", c + V(-78, 44, 10), c + V(-4, 6, 0), 42, false, 1100, 1100, 24}, {"left", c + V(82, 40, 8), c + V(0, 6, 0), 42, false, 1100, 1100, 24},
        {"whole", V(c.x + 40, c.y + 330, 128), V(c.x, c.y, 90), 33, true, 800, 1200, 20}, {"back", V(c.x - 90, c.y - 320, 140), V(c.x, c.y, 90), 33, true, 800, 1200, 20}, {"low", V(c.x + 10, c.y + 120, 84), V(c.x - 1, c.y + 6, 98), 44, false, 1000, 1200, 24},
        {"load", V(c.x - 70, c.y - 190, 178), V(c.x - 2, c.y - 24, 142), 40, false, 1200, 1200, 28}, {"end", V(c.x + 120, c.y - 90, 168), V(c.x + 10, c.y - 22, 148), 36, false, 1200, 1000, 28}, {"tall", V(c.x - 110, c.y - 120, 150), V(c.x - 22, c.y - 34, 154), 46, false, 900, 1200, 28}};
    string rest = "{"; for (size_t i = 0; i < P.b.bones.size(); i++) { const Pose& q = P.rest.f[i]; char line[400]; snprintf(line, sizeof line, "%s\n    \"%s\": [%.5f, %.5f, %.5f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f]", i ? "," : "", P.b.bones[i].name, q.t.x, q.t.y, q.t.z, q.m[0].x, q.m[0].y, q.m[0].z, q.m[1].x, q.m[1].y, q.m[1].z, q.m[2].x, q.m[2].y, q.m[2].z); rest += line; } f.note_raw("rest", rest + "}");
    return f.run();
}
