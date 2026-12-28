// What a courier wears on the arms: leather gloves, waxed sleeves, and the bracer with the chain winch. Include after forge.inl, arms.inl and
// crew.inl. A hand is described once, in the space of the left one: x to the fingertips, y out of its back, z away from the thumb. The right
// one is its mirror image.
#pragma once
static const char* SIDE[2] = {"_r", "_l"};
struct Glove {
    struct Finger { V j[4], up[3], along[3]; float s[4] = {}; };                                       // joints and tip, the back and the run of every bone, the way out to each joint
    struct At { int f = -1; float t = 0, d = 9, a = 0, r = 1; };                                      // whose finger a place belongs to, how far out, the angle round it (0 = its back, above 0 = away from the thumb), distance from its middle
    struct Look { float lift = 0, thread = 0, edge = 9; };                                            // what the needle did there
    const Person& P; Pose hand[2]; Finger fin[5]; Field skin;
    V to(V p, int side) const { return hand[side].in(p) * (side ? 1.f : -1.f); }
    V from(V q, int side) const { return hand[side].out(q * (side ? 1.f : -1.f)); }
    V way(V d, int side) const { return hand[side].dir(d * (side ? 1.f : -1.f)); }
    explicit Glove(const Person& P) : P(P) {
        for (int k = 0; k < 2; k++) hand[k] = P.rest.f[P.id((string("hand") + SIDE[k]).c_str())]; static const char* N[5] = {"thumb", "index", "middle", "ring", "pinky"}; static const float TIP[5] = {2.55f, 2.25f, 2.35f, 2.25f, 1.9f};
        auto turned = [&](V d) { return V(dot(hand[1].m[0], d), dot(hand[1].m[1], d), dot(hand[1].m[2], d)); };
        for (int f = 0; f < 5; f++) { Finger& q = fin[f]; for (int j = 0; j < 3; j++) { const Pose& b = P.rest.f[P.id((string(N[f]) + "_0" + char('1' + j) + "_l").c_str())]; q.j[j] = to(b.t, 1); q.up[j] = turned(b.m[1]); if (j == 2) q.j[3] = q.j[2] + turned(b.m[0]) * TIP[f]; }
            for (int j = 0; j < 3; j++) { V d = q.j[j + 1] - q.j[j]; q.s[j + 1] = q.s[j] + len(d); q.along[j] = unit(d); q.up[j] = unit(q.up[j] - q.along[j] * dot(q.up[j], q.along[j])); } }
        const char* path = "Saved/Crew/hand.field"; uint64_t key = 3; for (auto& b : P.b.m.p) { uint32_t w; memcpy(&w, &b.x, 4); key = (key ^ w) * 1099511628211ull; }
        if (FILE* f = fopen(path, "rb")) { uint64_t k = 0; bool ok = fread(&k, 8, 1, f) == 1 && k == key && fread(&skin.lo, sizeof(V), 1, f) == 1 && fread(&skin.h, 4, 1, f) == 1 && fread(skin.n, 4, 3, f) == 3 && get(f, skin.d); fclose(f); if (ok) return; }
        Mesh m = P.b.m; for (V& p : m.p) p = to(p, 1); m.face_normals(); double t0 = omp_get_wtime(); skin.wrap(m, .085f, .9f, .25f, V(-9, -5.5f, -9.5f), V(18.5f, 4.2f, 7)); skin.soften(1); printf("the hand's skin: %d x %d x %d (%.1fs)\n", skin.n[0], skin.n[1], skin.n[2], omp_get_wtime() - t0);
        if (FILE* f = fopen(path, "wb")) { fwrite(&key, 8, 1, f); fwrite(&skin.lo, sizeof(V), 1, f); fwrite(&skin.h, 4, 1, f); fwrite(skin.n, 4, 3, f); put(f, skin.d); fclose(f); }
    }
    At where(V q) const {
        static const float R[5][3] = {{1.35f, 1.05f, .95f}, {.95f, .85f, .75f}, {.95f, .85f, .75f}, {.92f, .82f, .72f}, {.85f, .72f, .65f}}; At o; float best = 1e9f;
        for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) { const Finger& F = fin[f]; float l = F.s[j + 1] - F.s[j], h = dot(q - F.j[j], F.along[j]), c = clampf(h, j || !f ? 0.f : -9.f, l), d = len(q - F.j[j] - F.along[j] * c); if (d - R[f][j] >= best) continue; best = d - R[f][j]; o.f = f; o.t = F.s[j] + (j == 2 ? h : c); o.d = d; V v = q - F.j[j] - F.along[j] * h; o.r = len(v); o.a = std::atan2(dot(v, cross(F.along[j], F.up[j])), dot(v, F.up[j])); }
        return o;
    }
    static float knuckles(float z) { return z < -.75f ? mix(9.3f, 9.7f, (z + 2.9f) / 2.15f) : z < 1.35f ? mix(9.7f, 9.1f, (z + .75f) / 2.1f) : mix(9.1f, 8.3f, (z - 1.35f) / 1.95f); }      // where the first joints lie
    static float pad(V q) { return Box2(q.x - knuckles(q.z) + .15f, q.z - .15f, 1.25f, 3.85f, .55f); }                                                                                    // the padded strip over them, below 0 inside
    static float back(V q) { return ramp(-.35f, .15f, q.y - .10f * q.z * (q.z > 0 ? -1.f : 1.f)); }                                                                                        // 1 on the back of the hand
    float base(V q) const {
        float d = skin(q) - .155f; if (d > .8f) return max(d, -5.2f - q.x); At w = where(q); float n = cloud(q * .42f, 3, 501);
        d -= (.05f + .06f * n) * ease(9.2f, 6.8f, q.x) * ease(-2.2f, .8f, q.x); if (w.f >= 0 && w.t > .5f) d -= .05f * ease(fin[w.f].s[3] - 1.1f, fin[w.f].s[3] - .2f, w.t) + .02f * n;                                       // loose over the hand, room at the tips
        if (q.x > 6 && q.x < 12) { float e = pad(q); if (e < .1f) { float g = 0; for (float z : {-1.85f, .30f, 2.32f}) g = max(g, std::exp(-sq_((q.z - z) / .15f))); d -= back(q) * ease(.05f, -.45f, e) * (.17f - .11f * g); } }
        d += .055f * folds(q, w); return max(d, -5.2f - q.x);
    }
    float folds(V q, const At& w) const {                                                              // 0 on the leather, up to 1 in a fold. Leather folds across the way it is bent
        float o = 0; float wrist = std::exp(-sq_((q.x - 1.3f) / 1.3f)), root = std::exp(-len2(q - V(4.2f, -1.6f, -3.9f)) / 5.f); float n = grit(V(q.x * 1.25f + .45f * grit(q * .8f, 511), q.y * .42f, q.z * .42f), 512), n2 = grit(V(q.x * .7f + q.z * .75f, q.y * .55f, q.z * .30f - q.x * .3f), 513);
        o = max(ramp(.20f, 0, std::fabs(n)) * wrist, ramp(.18f, 0, std::fabs(n2)) * root * .9f); if (w.f < 0 || w.t < .4f) return o;
        for (int j = w.f ? 1 : 1; j < 3; j++) { float x = w.t - fin[w.f].s[j] + .10f * grit(q * 1.7f, 514 + w.f); float in = std::fabs(w.a) > 1.9f ? 1.f : .5f; for (float k : {-.36f, 0.f, .33f}) o = max(o, in * std::exp(-sq_((x - k) / (in > .6f ? .095f : .07f))) * (k == 0 ? 1.f : .7f)); } return o;
    }
    // A seam: one leather lies over the other, and a row of waxed thread runs beside the edge. over: distance from that edge, above 0 on the upper leather.
    static void sew(Look& o, float over, float along, float high, float fade = 1, float pitch = .34f) {
        if (fade <= .02f || std::fabs(over) > 2) { o.lift += high * (over > 0 ? fade : 0); return; } o.edge = min(o.edge, std::fabs(over) + (1 - fade)); o.lift += high * ramp(-.030f, .035f, over) * fade;
        float row = over - .165f, u = along / pitch; u = (u - std::floor(u) - .5f) * pitch; float k = 1 - sq_(u / (pitch * .37f)) - sq_(row / .043f); o.lift -= .022f * std::exp(-sq_(row / .075f)) * fade * (.6f + .4f * std::cos(along / pitch * 2 * PI)); if (k > 0) o.thread = max(o.thread, std::sqrt(k) * fade);
    }
    Look look(V q, const At& w) const {
        Look o; float up = back(q);
        if (w.f >= 0 && w.t > -.2f) {                                                                 // fingers: a back, a front, and a strip between them on both sides
            float open = ramp(.25f, 1.0f, w.t), a = std::fabs(w.a); if (!w.f) open = ramp(2.4f, 3.2f, w.t); float r = min(w.r, 1.05f); sew(o, (1.12f - a) * r, w.t + .1f * w.f, .034f, open); sew(o, (a - 2.02f) * r, w.t + .15f, .034f, open);
            if (!w.f) sew(o, w.t - 2.3f, w.a * w.r, .04f, ramp(1.9f, 1.4f, w.r) * ramp(1.2f, 2.0f, w.t));
        }
        if (q.x > 6 && q.x < 12 && up > .02f) { float e = pad(q); if (e < .4f) sew(o, -e - .02f, q.z + q.x * .3f, .03f, up); }
        if (q.x > 3 && q.x < 9 && up > .3f) for (float z : {-1.85f, .30f, 2.32f}) {                    // three raised lines on the back, as on every old work glove
            float t = (q.x - 3.9f) / 4.1f, off = std::fabs(q.z - z * mix(.62f, .98f, t)); if (t < 0 || t > 1 || off > .3f) continue; float fade = ramp(0, .06f, t) * ramp(1, .94f, t) * up; o.lift += .062f * fade * std::sqrt(max(0.f, 1 - sq_(off / .105f))); o.edge = min(o.edge, std::fabs(off - .11f) + 1 - fade);
            float u = q.x / .27f; u = (u - std::floor(u) - .5f) * .27f; float k = 1 - sq_(u / .042f) - sq_(off / .135f); if (k > 0) o.thread = max(o.thread, std::sqrt(k) * fade); }
        { V c = q - V(6.3f, -.55f, -3.75f); float e = len(c * V(1, .8f, 1)) + .12f * grit(q * .9f, 521); if (e < 3.2f && w.f != 2) sew(o, 2.15f - e, std::atan2(c.y, c.x) * 2.15f, .035f, 1); }  // a second leather where the thumb parts from the hand: that is where a chain and a barrel wear it through
        if (q.x < 8 && q.x > -5.5f && q.z > 1.4f) sew(o, q.y + .55f, q.x, .034f, ramp(1.5f, 2.2f, q.z) * ramp(8, 7, q.x));  // the long seam under the little finger
        o.lift += o.thread * .034f; return o;
    }
    float fine(V q) const { At w = where(q); Look o = look(q, w); return base(q) - o.lift + .012f * ramp(.13f, 0, std::fabs(grit(V(q.x * 2.3f, q.y * 1.5f, q.z * 1.5f) + V(.3f * grit(q * 2, 531)), 532))); }
    // The strap that keeps it on: over the wrist, with a steel buckle on the side the eye sees.
    static float strapX(V q) { return q.x + .28f + .05f * q.z; }
    float strap(V q) const { float g = skin(q) - .20f; return Rnd(std::fabs(g - .10f) - .085f, In(strapX(q), -.72f, .72f), .05f); }
    Coat coat(int side, V col = V(.096f, .060f, .037f)) const {
        return [=, this](const Spot& s, Matter& m) {
            V q = to(s.p, side); At w = where(q); Look o = look(q, w); float up = back(q), n = cloud(q * .9f, 4, 541); float work = up * ramp(.9f, 0, std::fabs(pad(q) + .6f) - .5f) * .35f + (w.f >= 0 && w.t > fin[w.f].s[3] - 1.4f ? .25f : 0) + (w.f == 0 || w.f == 1 ? .12f : 0);
            m = leather(s, col * (1 + .25f * n), .42f + work); float grip = ramp(1.7f, 2.3f, std::fabs(w.a)) * (w.t > -6 ? 1 : 0) * (1 - up); m.col = m.col * (1 - .42f * grip); m.rough = mix(m.rough, .40f, grip * .7f);       // the inside is dark and polished by everything it has held
            float dry = ramp(.15f, .8f, n + work * .8f) * (1 - grip); m.col = mix(m.col, V(.235f, .180f, .125f) * (.8f + .3f * grit(q * 6, 542)), dry * .34f); m.rough = mix(m.rough, .80f, dry * .5f);
            float in = std::exp(-sq_(o.edge / .055f)); m.col = m.col * (1 - .55f * in); if (o.thread > .05f) { Matter t = matter(V(.30f, .235f, .145f) * (.75f + .35f * grit(q * 9, 543)) * (1 - .35f * grip), .82f); lay(m, t, ramp(.05f, .35f, o.thread)); }
            m.high += .0025f * grit(q * 22, 544); grime(m, s, .75f, .3f); smear(m, s, .5f); dusting(m, s, .35f); if (q.x < -.9f) { float dark = ramp(-.9f, -1.6f, q.x); m.col = m.col * (1 - .6f * dark); }
        };
    }
    void make(Forge& f, int part, int side) const {
        string e = side ? "left_" : "right_"; auto box = [&](V a, V b, V& lo, V& hi) { lo = V(1e9f); hi = V(-1e9f); for (int k = 0; k < 8; k++) { V p = from(V(k & 1 ? b.x : a.x, k & 2 ? b.y : a.y, k & 4 ? b.z : a.z), side); lo = mn(lo, p); hi = mx(hi, p); } }; V lo, hi;
        box(V(-5.5f, -5.3f, -9.2f), V(18.3f, 3.4f, 6), lo, hi); f.add(part, e + "glove", lo, hi, .055f, [=, this](V p) { return base(to(p, side)); }).detail([=, this](V p) { return fine(to(p, side)); }).paint(coat(side)).loose(.010f).dense(1.35f);
        box(V(-1.6f, -4, -4.4f), V(1.1f, 4, 4.4f), lo, hi); f.add(part, e + "strap", lo, hi, .035f, [=, this](V p) { return strap(to(p, side)); }).detail([=, this](V p) { V q = to(p, side); float x = std::fabs(strapX(q)); float u = q.z + q.y; u = u / .30f; u = (u - std::floor(u) - .5f) * .30f; float k = 1 - sq_(u / .11f) - sq_((x - .54f) / .040f); return strap(q) - (k > 0 ? .024f * std::sqrt(k) : 0) + .014f * std::exp(-sq_((x - .54f) / .07f)); })
            .paint([=, this](const Spot& s, Matter& m) { V q = to(s.p, side); m = leather(s, V(.060f, .034f, .021f), .6f); float x = std::fabs(strapX(q)), u = (q.z + q.y) / .30f; u = (u - std::floor(u) - .5f) * .30f; if (1 - sq_(u / .11f) - sq_((x - .54f) / .040f) > .05f) lay(m, matter(V(.26f, .20f, .125f), .82f), .9f); grime(m, s, .7f, .4f); smear(m, s, .5f); dusting(m, s, .3f); }).loose(.006f).dense(1.35f);
        // the buckle sits on the thumb's side of the back of the wrist
        V out = unit(V(.02f, .80f, -.60f)), at = V(-.30f, 0, 0) + out * 5; for (int i = 0; i < 60; i++) { float d = skin(at) - .20f - .19f; if (d < .001f) break; at = at - out * d; } V run = unit(cross(V(1, 0, 0), out)); Pose b; b.m[0] = way(run, side); b.m[1] = way(V(1, 0, 0) - out * out.x, side); b.m[1] = unit(b.m[1]); b.m[2] = way(out, side); b.m[0] = unit(b.m[0] - b.m[1] * dot(b.m[0], b.m[1])); b.t = from(at, side);
        auto frame = [=](V p) { V q = b.in(p); q.z += .055f * q.x * q.x; float r = Box2(q.x, q.y, .82f, 1.0f, .22f); float d = len(r, q.z - .02f) - .105f; d = min(d, Cap(q, V(-.02f, -1.0f, .02f), V(-.02f, 1.0f, .02f), .085f)); return min(d, Cap(q, V(-.02f, 0, .09f), V(.86f, 0, .15f), .075f)); };
        f.add(part, e + "buckle", b.t - V(1.6f), b.t + V(1.6f), .022f, frame).detail([=](V p) { return frame(p) + dings(p, .006f, .4f); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .55f); grime(m, s, .8f, .4f); smear(m, s, .4f); }).loose(.004f).dense(1.2f);
        auto keeper = [=, this](V p) { V q = to(p, side); float g = skin(q) - .20f; V k = b.in(p); return Rnd(std::fabs(g - .235f) - .055f, max(std::fabs(k.x + 1.55f) - .26f, std::fabs(k.y) - .92f), .04f); }; f.add(part, e + "keeper", b.t - V(2.6f), b.t + V(2.6f), .025f, keeper).paint([](const Spot& s, Matter& m) { m = leather(s, V(.060f, .034f, .021f), .6f); grime(m, s, .7f, .4f); }).loose(.005f);
    }
};

// The chain winch. Its frame: x towards the hand, y out of the back of the forearm, z across; the eye of whoever wears it is at -z, behind and above.
// A leather pad and a steel plate on the arm, two cheeks with the drum between them, a spring barrel on the far side, a ratchet on the near one.
struct Winch {
    static constexpr float DX = 7.2f, DY = 7.35f, FY = 6.95f, CX = 16.2f;                             // the drum, the height at which the chain leaves, where the claw's eye rests
    static float arm(float x) { return mix(4.55f, 3.65f, sat((x - 4) / 13)); }                       // the arm in its sleeve
    static float round(V p) { return std::atan2(-p.z, p.y); }                                          // 0 on top, above 0 towards the eye
    static V at(float x, float a, float r) { return V(x, std::cos(a) * r, -std::sin(a) * r); }
    static Pose place(float x, float a, float r) { return on(at(x, a, r), at(0, a, 1), X); }
    static Coat black(float worn = .52f, V dir = X) { return [=](const Spot& s, Matter& m) { m = phosphate(s, worn, dir); grime(m, s, .8f, .5f); rain(m, s, .25f); smear(m, s, .5f); dusting(m, s, .5f); }; }
    static Coat shiny(float dull = .42f, V dir = X) { return [=](const Spot& s, Matter& m) { m = raw_steel(s, dir, dull); grime(m, s, 1, .7f); smear(m, s, .8f); dusting(m, s, .25f); }; }
    static Coat strap_(V col = V(.066f, .037f, .022f)) { return [=](const Spot& s, Matter& m) { m = leather(s, col, .62f); grime(m, s, .8f, .4f); smear(m, s, .4f); dusting(m, s, .45f); }; }
    static float stitch(float along, float off, float pitch = .32f) { float u = along / pitch; u = (u - std::floor(u) - .5f) * pitch; float k = 1 - sq_(u / (pitch * .36f)) - sq_(off / .042f); return k > 0 ? std::sqrt(k) : 0; }
    // Links of one round of chain on the drum.
    struct Wound { vector<Pose> at; float half, wide, wire; float operator()(V p) const { float d = 1e9f; for (auto& q : at) { V v = p - q.t; if (len2(v) > 2.6f) continue; v = V(dot(v, q.m[0]), dot(v, q.m[1]), dot(v, q.m[2])); d = min(d, len(len(max(std::fabs(v.x) - half, 0.f), v.y) - wide, v.z) - wire); } return d < 1e8f ? d : 1.2f; } };
    static Wound wound(float R, float z0, float z1, int rounds, float pitch) { Wound w; w.half = pitch * .5f - .02f; w.wide = .34f; w.wire = .135f; int n = int(rounds * 2 * PI * R / pitch); for (int i = 0; i < n; i++) { float a = i * pitch / R, z = mix(z0, z1, float(i) / max(1, n - 1)); V o(std::cos(a), std::sin(a), 0), t(-std::sin(a), std::cos(a), 0); Pose q; q.t = V(DX, DY, z) + o * R; q.m[0] = t; V side = i & 1 ? o : Z; side = unit(side + (i & 1 ? Z : o) * (.22f * std::sin(i * 2.4f))); q.m[1] = side; q.m[2] = cross(t, side); w.at.push_back(q); } return w; }
    static float claw_(V p) {                                                                          // the forged body of the claw: it flies along +x, its eye is the origin
        float r = len(p.y, p.z); static const vector<V> k = {V(-9, 0, 0), V(.75f, 0, 0), V(.80f, .42f, 0), V(1.25f, .56f, 0), V(1.62f, .92f, 0), V(1.95f, 1.0f, 0), V(3.75f, 1.0f, 0), V(4.45f, .88f, 0), V(5.05f, .55f, 0), V(5.25f, 0, 0), V(5.25f, -9, 0), V(-9, -9, 0)}; float d = Poly2(p.x, r, k);
        V q = Around(V(p.y, p.z, p.x), 3); V o = Around(V(-p.y, -p.z, 0), 3); d = Cut(d, max(Rnd(std::fabs(p.x - 2.85f) - .80f, std::fabs(o.y) - .40f, .3f), .52f - r), .05f);      // three windows between the flukes
        d = min(d, Rnd(std::fabs(std::fabs(q.y) - .36f) - .115f, Box2(p.x - 3.75f, q.x - .95f, .62f, .62f, .5f), .04f));                                                    // three pairs of ears
        return min(d, len(len(p.x, p.y) - .62f, p.z) - .215f);
    }
    static float fluke(V p, bool fine) {                                                               // one talon, from its hinge: x ahead, y outward
        static const vector<V> top = Spline({V(-.62f, -.05f, 0), V(-.35f, .36f, 0), V(.5f, .52f, 0), V(1.7f, .50f, 0), V(2.9f, .16f, 0), V(3.9f, -.52f, 0), V(4.45f, -1.02f, 0), V(3.7f, -.92f, 0), V(2.7f, -.45f, 0), V(1.6f, -.16f, 0), V(.5f, -.18f, 0), V(-.3f, -.42f, 0), V(-.62f, -.05f, 0), V(-.35f, .36f, 0)}, 5);
        float half = mix(.235f, .10f, sat(p.x / 4.2f)); if (p.x > 1.5f) half = min(half, .42f * sat((4.6f - p.x) / 3.2f) + .03f); float d = Rnd(Poly2(p.x, p.y, top), std::fabs(p.z) - half, .05f); d = min(d, Rnd(len(p.x, p.y) - .43f, std::fabs(p.z) - .235f, .04f));
        if (fine) { float g = Cap(V(p.x, p.y, 0), V(.8f, .19f, 0), V(2.5f, -.02f, 0), .10f); d = max(d, min(d + .05f, -g)); d += .012f * std::max(0.f, grit(p * 5, 611)); } return d;
    }
    static void make(Forge& f, int winch, int drum, int claw, int talon, V O1, V O2) {
        auto pad = [](V p, float out) { float r = len(p.y, p.z), a = round(p) * 4.6f; return Rnd(std::fabs(r - arm(p.x) - .19f - out * .5f) - .17f, Box2(p.x - 10.1f, a, 7.35f, 6.5f, 1.5f), .09f); };
        f.add(winch, "pad", V(2.4f, -1.2f, -5.3f), V(17.8f, 5.4f, 5.3f), .06f, [=](V p) { return pad(p, 0); }).detail([=](V p) { float a = round(p) * 4.6f, e = Box2(p.x - 10.1f, a, 7.35f, 6.5f, 1.5f), k = stitch(p.x + a, e + .36f); return pad(p, 0) - .03f * k + .022f * std::exp(-sq_((e + .36f) / .07f)) + .014f * std::max(0.f, cloud(p * 1.3f, 3, 621)); })
            .paint([=](const Spot& s, Matter& m) { m = leather(s, V(.078f, .045f, .027f), .55f); float a = round(s.p) * 4.6f, e = Box2(s.p.x - 10.1f, a, 7.35f, 6.5f, 1.5f); if (stitch(s.p.x + a, e + .36f) > .1f) lay(m, matter(V(.28f, .215f, .135f), .82f), .9f); grime(m, s, .9f, .5f); smear(m, s, .5f); dusting(m, s, .5f); }).dense(.8f);
        auto plate = [](V p) { float r = len(p.y, p.z), a = round(p) * 4.8f, e = Box2(p.x - 10.0f, a, 6.45f, 4.75f, .7f); return Rnd(std::fabs(r - arm(p.x) - .47f - .05f * ease(-.4f, -.05f, e)) - .105f, e, .05f); };
        f.add(winch, "plate", V(3, 0, -4.9f), V(17, 5.6f, 4.9f), .045f, plate).detail([=](V p) { float a = round(p) * 4.8f, e = Box2(p.x - 10, a, 6.45f, 4.75f, .7f); return plate(p) + dings(p, .018f, 1.3f) + .02f * std::exp(-sq_((e + .42f) / .05f)); }).paint(black(.62f));
        { vector<Pose> k; for (float x : {4.3f, 8.2f, 11.9f, 15.7f}) for (float a : {-.90f, .90f}) k.push_back(place(x, a, arm(x) + .565f)); screws(f, winch, "plate_rivets", k, .21f, RIVET, shiny(.55f), 11, false); }
        // the two cheeks, one drawing for both
        auto line = soft({{3.5f, 3.9f}, {3.05f, 5.4f}, {3.5f, 7.4f}, {4.7f, 9.0f}, {6.4f, 9.75f}, {8.2f, 9.72f}, {9.7f, 9.15f}, {10.9f, 8.55f}, {12.5f, 8.45f}, {14.1f, 8.45f}, {14.75f, 7.9f}, {14.8f, 6.3f}, {14.5f, 4.6f}, {14.1f, 3.6f}, {9, 3.5f}}, 4);
        auto holes = [](float d, V p) { for (V h : {V(11.35f, 5.55f, .52f), V(4.45f, 5.35f, .42f), V(13.45f, 7.35f, .40f)}) d = max(d, h.z - len(p.x - h.x, p.y - h.y)); return max(d, -Rnd(std::fabs(p.x - 12.95f) - .62f, std::fabs(p.y - 5.4f) - .42f, .3f)); };
        auto cheek = [=](V p) { return Bev(holes(Poly2(p.x, p.y, *line), p), std::fabs(std::fabs(p.z) - 1.74f) - .15f, .045f); };
        Ink arrow = mark(V(7.2f, 9.33f, -1.89f), X, Y, .055f, 0), no = mark(V(9.05f, 5.05f, -1.89f), X, Y, .050f), out = mark(V(12.4f, 6.72f, -1.96f), X, Y, .036f); arrow->ring(0, -1.98f, 2.05f, 58, 122).line({{-1.30f, -.62f}, {-1.10f, -.38f}, {-.82f, -.52f}}).press(); no->text("7", 0, 0, .62f, 1).ring(0, .31f, .52f).press(); out->text("22 M", -.02f, .06f, .36f, 1).text("160 KG", 0, -.36f, .27f, 1).press();
        f.add(winch, "cheeks", V(2.6f, 3.2f, -2.1f), V(15.2f, 10.1f, 2.1f), .05f, cheek).detail([=](V p) { float d = cheek(p) + dings(p, .010f, .8f); if (p.z < -1.6f) d = max(d, min(d + .03f, -min((*arrow)(p), (*no)(p)))); return d; })
            .paint([=](const Spot& s, Matter& m) { black(.50f)(s, m); float r = len(s.p.x - DX, s.p.y - DY); float w = ramp(1.62f, 1.72f, r) * ramp(1.96f, 1.86f, r); if (w > 0) lay(m, raw_steel(s, Y, .5f), w * .7f); if (s.p.z < -1.7f) { ink(m, s, (*arrow)(s.p), V(.42f, .37f, .28f), .5f); ink(m, s, (*no)(s.p), V(.42f, .37f, .28f), .5f); } });
        auto feet = [=](V p) { float r = len(p.y, p.z), z = std::fabs(p.z), x = min(std::fabs(p.x - 5.1f), std::fabs(p.x - 12.7f)); float flat = Bev(std::fabs(r - arm(p.x) - .67f) - .10f, max(In(z, 1.70f, 2.95f), x - .85f), .04f); return min(flat, Bev(std::fabs(z - 1.96f) - .09f, max(x - .85f, In(p.y, 3.4f, 5.25f)), .03f)); };
        f.add(winch, "feet", V(4, 2.8f, -3.2f), V(13.8f, 5.5f, 3.2f), .035f, feet).detail([=](V p) { return feet(p) + dings(p, .010f, .7f); }).paint(black(.6f));
        { vector<Pose> k; for (float x : {4.65f, 5.55f, 12.25f, 13.15f}) for (float s : {-1.f, 1.f}) { float a = s * .555f; k.push_back(place(x, a, arm(x) + .765f)); } screws(f, winch, "feet_screws", k, .20f, HEX, shiny(.6f), 12, false); vector<Pose> n; for (V c : {V(3.95f, 6.75f, 0), V(10.75f, 7.55f, 0), V(14.15f, 7.7f, 0), V(9.9f, 4.55f, 0)}) for (float s : {-1.f, 1.f}) n.push_back(on(V(c.x, c.y, s * 1.88f), V(0, 0, s), Y)); screws(f, winch, "cheek_nuts", n, .27f, NUT, shiny(.55f), 13, false); }
        f.add(winch, "bars", V(3.6f, 4.2f, -1.8f), V(14.5f, 8.1f, 1.8f), .035f, [](V p) { float d = 9; for (V c : {V(3.95f, 6.75f, 0), V(10.75f, 7.55f, 0), V(14.15f, 7.7f, 0), V(9.9f, 4.55f, 0)}) d = min(d, len(p.x - c.x, p.y - c.y) - .21f); return Bev(d, std::fabs(p.z) - 1.65f, .02f); }).paint(black(.5f, Z));
        // drum: two rims, a core, the chain on it, and the ratchet wheel outside the near cheek
        f.add(drum, "rims", V(DX - 2.1f, DY - 2.1f, -1.55f), V(DX + 2.1f, DY + 2.1f, 1.55f), .045f, [](V p) { float r = len(p.x - DX, p.y - DY), d = Bev(r - 1.86f, std::fabs(std::fabs(p.z) - 1.36f) - .09f, .03f); float a = std::atan2(p.y - DY, p.x - DX), w = std::fabs(std::remainder(a, PI / 3)) * r; d = max(d, -max(len(max(std::fabs(r - 1.38f) - .10f, 0.f), max(w - .12f, 0.f)) - .16f, -9.f)); return min(d, Bev(r - .92f, std::fabs(p.z) - 1.4f, .02f)); }).detail([](V p) { float r = len(p.x - DX, p.y - DY); float d = Bev(r - 1.86f, std::fabs(std::fabs(p.z) - 1.36f) - .09f, .03f); float a = std::atan2(p.y - DY, p.x - DX), w = std::fabs(std::remainder(a, PI / 3)) * r; d = max(d, -(len(max(std::fabs(r - 1.38f) - .10f, 0.f), max(w - .12f, 0.f)) - .16f)); return min(d, Bev(r - .92f, std::fabs(p.z) - 1.4f, .02f)) + dings(p, .008f, .5f); }).paint(shiny(.6f, Y)).loose(.008f);
        auto w0 = std::make_shared<Wound>(wound(1.24f, -.92f, .92f, 3, .98f)), w1 = std::make_shared<Wound>(wound(1.60f, .86f, -.80f, 3, 1.02f)); auto pack = [=](V p) { return min((*w0)(p), (*w1)(p)); };
        f.add(drum, "chain", V(DX - 2.5f, DY - 2.5f, -1.5f), V(DX + 2.5f, DY + 2.5f, 1.5f), .036f, pack).detail([=](V p) { return pack(p) + .006f * grit(p * 9, 631); }).paint([](const Spot& s, Matter& m) { m = raw_steel(s, X, .62f); m.col = m.col * .82f; grime(m, s, 1, .8f); smear(m, s, .9f); }).loose(.012f).dense(.85f);
        auto wheel = [](V p, bool fine) { float x = p.x - DX, y = p.y - DY, r = len(x, y), a = std::atan2(y, x), t = a / (2 * PI) * 16; t -= std::floor(t); float rim = 1.38f + .27f * (1 - t); float d = Bev((r - rim) * .8f, In(p.z, -2.40f, -2.14f), .025f); float w = std::fabs(std::remainder(a + .3f, 2 * PI / 5)) * r; d = max(d, .235f - len(r - .90f, w)); d = min(d, Bev(r - .50f, In(p.z, -2.56f, -1.4f), .03f)); if (fine) d += machined(r, .05f, .006f); return d; };
        f.add(drum, "ratchet", V(DX - 1.8f, DY - 1.8f, -2.65f), V(DX + 1.8f, DY + 1.8f, -1.3f), .028f, [=](V p) { return wheel(p, false); }).detail([=](V p) { return wheel(p, true); }).paint(shiny(.36f, Y)).loose(.006f);
        screws(f, drum, "axle_nut", {on(V(DX, DY, -2.55f), V(0, 0, -1), Y)}, .30f, NUT, shiny(.5f), 14, true);
        // the pawl that clicks, and its spring
        auto pawl = [](V p) { V q = p - V(9.72f, 8.62f, 0); float z = std::fabs(p.z + 2.27f); float d = Us(len(q.x, q.y) - .30f, Taper(V(q.x, q.y, 0), V(0, 0, 0), V(-1.18f, .06f, 0), .24f, .11f), .15f); d = Rnd(d, z - .13f, .03f); d = min(d, Bev(len(q.x, q.y) - .13f, In(p.z, -2.52f, -1.7f), .02f)); float sp = Curve(V(p.x, p.y, 0), {V(10.95f, 9.0f, 0), V(10.4f, 9.16f, 0), V(9.7f, 9.12f, 0), V(8.98f, 8.88f, 0)}, .028f); d = min(d, max(sp, z - .11f)); return min(d, Bev(len(p.x - 10.95f, p.y - 8.92f) - .15f, In(p.z, -2.44f, -1.7f), .02f)); };
        f.add(winch, "pawl", V(8, 8.1f, -2.7f), V(11.4f, 9.5f, -1.6f), .022f, pawl).detail([=](V p) { return pawl(p) + dings(p, .005f, .4f); }).paint(shiny(.45f)).loose(.005f);
        // the spring that winds it in lives in a barrel on the far side, painted the way the works paints everything
        auto barrel = [](V p, bool fine) { float x = p.x - DX, y = p.y - DY, r = len(x, y); float d = Rnd(r - 2.08f, In(p.z, 1.86f, 3.10f), .16f); float a = std::atan2(y, x), w = std::fabs(std::remainder(a, 2 * PI / 22)) * r; if (r > 1.6f) d += .060f * ramp(.11f, .06f, w) * ramp(1.95f, 2.10f, p.z) * ramp(2.98f, 2.86f, p.z); d = min(d, Bev(r - 1.42f, In(p.z, 3.0f, 3.24f), .05f)); if (fine) d += cast_skin(p) * .8f; return d; };
        f.add(winch, "barrel", V(DX - 2.3f, DY - 2.3f, 1.7f), V(DX + 2.3f, DY + 2.3f, 3.4f), .045f, [=](V p) { return barrel(p, false); }).detail([=](V p) { return barrel(p, true) + dings(p, .015f); }).paint([](const Spot& s, Matter& m) { m = enamel(s, V(.098f, .106f, .070f), .55f); grime(m, s, 1, .4f); rain(m, s, .5f); smear(m, s, .3f); dusting(m, s, .6f); });
        { vector<Pose> k; for (int i = 0; i < 6; i++) { float a = i * PI / 3 + .3f; k.push_back(on(V(DX + 1.74f * std::cos(a), DY + 1.74f * std::sin(a), 3.09f), Z, Y)); } screws(f, winch, "barrel_screws", k, .15f, CHEESE, shiny(.6f), 15, true); }
        // where the chain comes out: a block with four rollers
        auto lead = [](V p) { V q = p - V(15.0f, FY, 0); float d = Bev(std::fabs(q.x) - .36f, Box2(q.y, q.z, 1.42f, 1.80f, .35f), .05f); d = Cut(d, Box2(q.y, q.z, .74f, .98f, .25f), .05f); float ears = Bev(std::fabs(std::fabs(q.z) - 1.45f) - .14f, Box2(q.x - .72f, q.y, .55f, 1.38f, .4f), .03f); return min(d, ears); };
        f.add(winch, "lead", V(14.4f, 5.3f, -2), V(16.4f, 8.6f, 2), .035f, lead).detail([=](V p) { return lead(p) + dings(p, .012f, .7f) + cast_skin(p) * .4f; }).paint([](const Spot& s, Matter& m) { black(.62f)(s, m); float w = ramp(1.0f, .7f, len((s.p.y - FY) * 1.2f, s.p.z)) * ramp(14.6f, 14.9f, s.p.x); lay(m, raw_steel(s, X, .4f), w * .8f); });
        f.add(winch, "rollers", V(15.2f, 5.5f, -1.4f), V(16.1f, 8.4f, 1.4f), .026f, [](V p) { float d = 9; for (float s : {-1.f, 1.f}) d = min(d, Bev(len(p.x - 15.72f, p.y - FY - s * .90f) - (.31f - .05f * std::exp(-sq_(p.z / .45f))), std::fabs(p.z) - 1.28f, .03f)); return d; }).paint(shiny(.22f, Z)).loose(.006f);
        { vector<Pose> k; for (float u : {-.90f, .90f}) for (float s : {-1.f, 1.f}) k.push_back(on(V(15.72f, FY + u, s * 1.59f), V(0, 0, s), Y)); screws(f, winch, "roller_pins", k, .17f, CHEESE, shiny(.5f), 16, false); }
        // the cradle of the claw, lined with rubber
        auto cradle = [](V p, float in, float out_) { float r = len(p.y - FY, p.z), a = std::atan2(p.z, -(p.y - FY)); return Rnd(max(in - r, r - out_), max(In(p.x, 17.75f, 19.35f), (std::fabs(a) - 1.15f) * 1.1f), .04f); };
        auto shoe = [=](V p) { float d = cradle(p, 1.15f, 1.30f), y = p.y - FY + 1.28f; float arm_ = Rnd(Rect(y, std::fabs(p.z) - .62f, .085f, .20f), In(p.x, 15.1f, 19.0f), .03f); return min(d, arm_); };
        f.add(winch, "cradle", V(14.9f, 5.3f, -1.5f), V(19.6f, 7.6f, 1.5f), .032f, shoe).detail([=](V p) { return shoe(p) + dings(p, .008f, .6f); }).paint(black(.66f)); f.add(winch, "lining", V(17.6f, 5.5f, -1.4f), V(19.5f, 7.6f, 1.4f), .032f, [=](V p) { return cradle(p, 1.03f, 1.17f); }).detail([=](V p) { return cradle(p, 1.03f, 1.17f) + .02f * weave(p.x / .22f); }).paint([](const Spot& s, Matter& m) { m = rubber(s, V(.028f, .026f, .025f), .6f); dusting(m, s, .6f); }).loose(.008f);
        // the fuse: when it glows, the chain is live
        V F0(10.75f, 8.98f, -2.28f), F1(14.2f, 8.62f, -2.28f), D = unit(F1 - F0); float L = len(F1 - F0); Pose fp = aim(F0, D, Y); auto glassy = [=](V p, float r, float a, float b, float e) { V q = fp.in(p); return Rnd(len(q.x, q.y) - r, In(q.z, a, b), e); };
        auto caps = [=](V p, bool fine) { V q = fp.in(p); float r = len(q.x, q.y), s = q.z < L * .5f ? q.z : L - q.z; float d = Bev(r - .43f, In(s, -.18f, .44f), .05f); if (fine) d += .025f * (1 - weave(std::atan2(q.x, q.y) * 20 / (2 * PI))) * ramp(.42f, .36f, s) * ramp(-.12f, -.04f, s); d = min(d, Bev(r - .16f, In(s, -.42f, 0), .02f)); d = min(d, Bev(std::fabs(s - .13f) - .11f, max(std::fabs(q.x) - .14f, max(p.z - -1.8f, -2.3f - p.z)), .02f)); return d; };
        f.add(winch, "fuse_caps", mn(F0, F1) - V(.8f), mx(F0, F1) + V(.8f, .8f, .6f), .026f, [=](V p) { return caps(p, false); }).detail([=](V p) { return caps(p, true); }).paint([](const Spot& s, Matter& m) { m = bronze(s, .5f, .25f); grime(m, s, 1, .5f); }).loose(.006f).dense(1.3f);
        f.add(winch, "fuse_heart", mn(F0, F1) - V(.4f), mx(F0, F1) + V(.4f), .020f, [=](V p) { V q = fp.in(p); q.z -= .42f; return Helix(q, .155f, .050f, .21f, (L - .84f) / .21f); }).paint([=](const Spot& s, Matter& m) { V q = fp.in(s.p); m = matter(V(.40f, .045f, .02f), .5f); m.glow = mix(.35f, 1, ramp(0, .9f, min(q.z - .3f, L - .3f - q.z))) * (.85f + .15f * grit(s.p * 11, 641)); }).loose(.006f);
        f.add(winch, "fuse", mn(F0, F1) - V(.5f), mx(F0, F1) + V(.5f), .026f, [=](V p) { V q = fp.in(p); float r = len(q.x, q.y); return Bev(max(r - .355f, .285f - r), In(q.z, .36f, L - .36f), .012f); }).tube({fp.out(V(0, 0, .3f)), fp.out(V(0, 0, L - .3f))}, V(0, 0, 1)).glass().dense(1.5f).paint([](const Spot& s, Matter& m) { m = glass(s, V(.046f, .030f, .026f)); m.mask *= .5f; });
        auto cable = [&](const char* name, const vector<V>& k, float r, V col) { auto c = std::make_shared<Cord>(k, r); f.add(winch, name, c->lo, c->hi, .028f, [=](V p) { return max((*c)(p), c->ends(p)); }).tube(c->c, Z).detail([=](V p) { float a, t, d = (*c)(p, &a, &t); return d - .016f * Cord::braid(a, t, r, .15f); }).paint([=](const Spot& s, Matter& m) { float a, t; (*c)(s.p, &a, &t); m = matter(col * (.62f + .5f * Cord::braid(a, t, r, .15f)) * (1 + .2f * cloud(s.p * 1.4f, 3, 651)), .86f); grime(m, s, 1, .6f); smear(m, s, .5f); dusting(m, s, .4f); }).loose(.006f); };
        cable("cable_back", {F0 - D * .38f, F0 - D * .95f + V(0, .10f, .02f), V(8.8f, 9.85f, -1.95f), V(7.6f, 10.15f, -.9f), V(7.0f, 10.15f, .5f), V(6.8f, 9.85f, 1.8f), V(6.85f, 9.25f, 2.45f)}, .15f, V(.20f, .15f, .085f)); cable("cable_front", {F1 + D * .38f, F1 + D * .9f + V(0, -.05f, .05f), V(15.35f, 8.62f, -1.8f), V(15.3f, 8.35f, -1.2f)}, .13f, V(.20f, .15f, .085f));
        // what it is and what it carries, on brass
        auto tag = [](V p) { return Bev(Box2(p.x - 12.4f, p.y - 6.74f, 1.18f, .52f, .12f), In(p.z, -1.965f, -1.86f), .015f); };
        f.add(winch, "tag", V(11, 6, -2.1f), V(13.8f, 7.5f, -1.8f), .024f, tag).detail([=](V p) { return max(tag(p), min(tag(p) + .016f, -(*out)(p))); }).paint([=](const Spot& s, Matter& m) { m = bronze(s, .62f, .18f); ink(m, s, (*out)(s.p), V(.03f, .026f, .022f), .9f); grime(m, s, 1, .4f); }).dense(1.6f);
        screws(f, winch, "tag_pins", {on(V(11.38f, 6.74f, -1.96f), -Z, Y), on(V(13.42f, 6.74f, -1.96f), -Z, Y)}, .075f, ROUND, shiny(.6f), 17, false);
        // two straps with buckles hold it on the arm
        for (int k = 0; k < 2; k++) {
            float c = k ? 15.6f : 5.3f, wide = .80f; auto belt = [=](V p) { float r = len(p.y, p.z), a = std::fabs(round(p)); return Rnd(max(std::fabs(r - arm(p.x) - .31f - .16f * ease(1.75f, 1.25f, a)) - .095f, (1.08f - a) * 3.5f), std::fabs(p.x - c) - wide, .05f); };
            f.add(winch, k ? "strap_front" : "strap_back", V(c - 1.2f, -5.5f, -5.5f), V(c + 1.2f, 3.2f, 5.5f), .05f, belt).detail([=](V p) { float a = round(p) * 4.5f; return belt(p) - .024f * stitch(a, std::fabs(p.x - c) - wide + .20f) + .014f * std::exp(-sq_((std::fabs(p.x - c) - wide + .20f) / .06f)); }).paint([=](const Spot& s, Matter& m) { strap_()(s, m); if (stitch(round(s.p) * 4.5f, std::fabs(s.p.x - c) - wide + .20f) > .1f) lay(m, matter(V(.26f, .20f, .125f), .82f), .85f); });
            Pose b = place(c, 1.95f, arm(c) + .46f); { V x = b.m[0]; b.m[0] = b.m[1]; b.m[1] = -x; } auto frame = [=](V p) { V q = b.in(p); q.z += .10f * q.x * q.x; float r = Box2(q.x, q.y, .78f, 1.06f, .20f); float d = len(r, q.z - .03f) - .11f; d = min(d, Cap(q, V(-.02f, -1.05f, .03f), V(-.02f, 1.05f, .03f), .09f)); return min(d, Cap(q, V(-.02f, 0, .11f), V(.84f, 0, .20f), .08f)); };
            f.add(winch, k ? "buckle_front" : "buckle_back", b.t - V(1.7f), b.t + V(1.7f), .024f, frame).detail([=](V p) { return frame(p) + dings(p, .006f, .4f); }).paint(shiny(.55f)).loose(.005f); vector<Pose> v; for (float a : {-1.17f, 1.17f}) v.push_back(place(c, a, arm(c) + .575f)); screws(f, winch, k ? "strap_rivets_front" : "strap_rivets_back", v, .20f, RIVET, shiny(.6f), 18 + k, false);
        }
        // claw and talon, made beside it
        auto body = [=](V p) { return claw_(p - O1); }; f.add(claw, "claw", O1 + V(-1.1f, -1.9f, -1.9f), O1 + V(5.6f, 1.9f, 1.9f), .036f, body).detail([=](V p) { V q = p - O1; return body(p) + dings(q, .012f, .6f) + cast_skin(q) * .35f; }).paint([=](const Spot& s, Matter& m) { black(.72f)(s, m); float x = s.p.x - O1.x; lay(m, raw_steel(s, X, .35f), ramp(4.4f, 5.0f, x) * .85f); float h = ramp(1.5f, 2.2f, x) * ramp(4.6f, 3.6f, x); heated(m, s, .55f + .2f * grit(s.p, 661), h * .35f); });
        f.add(claw, "claw_heart", O1 + V(1.4f, -.7f, -.7f), O1 + V(4.4f, .7f, .7f), .03f, [=](V p) { V q = p - O1; return Rnd(len(q.y, q.z) - .46f, In(q.x, 1.7f, 4.1f), .08f); }).detail([=](V p) { V q = p - O1; return Rnd(len(q.y, q.z) - .46f, In(q.x, 1.7f, 4.1f), .08f) + .03f * weave(q.x / .30f); }).paint([=](const Spot& s, Matter& m) { V q = s.p - O1; m = matter(V(.34f, .055f, .030f) * (1 + .2f * grit(s.p * 6, 662)), .5f); m.glow = .35f + .65f * ramp(.35f, .75f, weave(q.x / .30f)); });
        { vector<Pose> k; for (int i = 0; i < 3; i++) { float a = i * 2 * PI / 3; V o(0, std::cos(a), std::sin(a)), t(0, -std::sin(a), std::cos(a)); for (float s : {-1.f, 1.f}) k.push_back(on(O1 + V(3.9f, 0, 0) + o * 1.18f + t * (s * .475f), t * s, X)); } screws(f, claw, "claw_pins", k, .19f, ROUND, shiny(.5f), 19, false); }
        f.add(talon, "talon", O2 + V(-1, -1.4f, -.6f), O2 + V(4.8f, .9f, .6f), .028f, [=](V p) { return fluke(p - O2, false); }).detail([=](V p) { return fluke(p - O2, true); }).paint([=](const Spot& s, Matter& m) { black(.66f)(s, m); V q = s.p - O2; float edge = ramp(2.2f, 3.6f, q.x + .8f * std::fabs(q.z) * 3); lay(m, raw_steel(s, X, .28f), edge * .9f); }).loose(.006f);
    }
};

// A sleeve of waxed canvas as it hangs on an arm in one stance: the cloth of the simulation, and what one wants to know at a place on it.
struct Worn {
    struct At { float u = 0, v = 0, d = 9, turn = 0; int i = 0, j = 0; };                              // cm round the arm from the seam (0 = on it), cm from the edge of the cuff, distance from the cloth
    Sleeve s, c; Tree tree; Mesh m; Field f; vector<Held> held; int side = 1; float elbowU = 0, elbowV = 0; uint64_t key = 0; vector<float> along;
    static float grow(float v) { return mix(1.f, .42f, ease(16, 40, v)); }                             // the upper arm gets fewer texels: its owner never sees it closely
    void sew(const Person& P, const Stance& hold, int k, const string& tag, float fall = 1.22f) {
        side = k; const char* e = SIDE[k]; auto at = [&](const Stance& t, const char* n) { return t.f[P.id((string(n) + e).c_str())].t; }; s.nu = 144; s.nv = 232; s.to = {at(hold, "upperarm"), at(hold, "lowerarm"), at(hold, "hand")}; V d = unit(V(k ? .15f : -.15f, .8f, -.6f)); float lu = len(s.to.b - s.to.a), ll = len(s.to.c - s.to.b); s.from = {s.to.a, s.to.a + d * lu, s.to.a + d * (lu + ll)};
        s.upper = [](float h) { return mix(4.7f, 6.0f, sat(h / 24)); }; s.lower = [](float h) { return h < 7 ? mix(4.6f, 4.2f, h / 7) : h < 14 ? mix(4.2f, 3.5f, (h - 7) / 7) : h < 18 ? mix(3.5f, 3.1f, (h - 14) / 4) : mix(3.1f, 2.6f, sat((h - 18) / 7)); }; s.length = (lu + ll - 7) * fall; s.cuffR = 3.75f; s.girth = [](float c) { return c < 4 ? 24.6f : mix(26.f, 37.f, ease(4, 40, c)); }; s.stiff = .62f; s.seed = 17 + k;
        if (k) s.press = [](float h) { float a = std::fabs(h - 5.3f), b = std::fabs(h - 15.6f); if (h < 2.4f || h > 17.9f) return 0.f; return Winch::arm(h) - .02f - (min(a, b) < 1 ? .10f : 0.f); };
        uint64_t q = 5; auto eat = [&](float v) { uint32_t b; memcpy(&b, &v, 4); q = (q ^ b) * 1099511628211ull; }; for (V p : {s.to.a, s.to.b, s.to.c, d}) { eat(p.x); eat(p.y); eat(p.z); } eat(s.length); eat(s.stiff); eat(float(s.nu * 1000 + s.nv)); eat(s.cuffR); for (float h = 0; h < 40; h += 2.5f) { eat(s.upper(h)); eat(s.lower(h)); eat(s.girth(h)); if (k) eat(s.press(h)); } key = q;
        string file = "Saved/Crew/sleeve_" + tag + e + ".cloth"; double t0 = omp_get_wtime(); if (!s.load(file, q)) { s.run(2.8f); s.save(file, q); printf("sleeve %s: %.1fs\n", e, omp_get_wtime() - t0); } iron(); c = s.finer(); m = c.mesh(); tree.build(m.p, m.t); along.assign(c.nv, 0); for (int j = 1; j < c.nv; j++) along[j] = along[j - 1] + c.cloth(1) * grow(c.cloth(j)); cloud_(); hang(P, hold);
        V a = s.to.a, b = s.to.b, w = s.to.c, away = unit(b - (a + w) * .5f); At o = where(b + away * 6.5f); elbowU = o.turn; elbowV = o.v;
    }
    // A bent elbow crushes the cloth finer than its threads can fold. What lies there in jags is pressed flat; the folds stay.
    void iron() {
        const int nu = s.nu, nv = s.nv, N = nu * nv; int turned[2] = {0, 0}; vector<float> w, u; vector<V> o; auto look = [&](bool last) { s.shade_(); w.assign(N, 0); int bad = 0; for (int j = 0; j + 1 < nv; j++) for (int i = 0; i < nu; i++) { int a = s.at(i, j), b = s.at(i + 1, j), c_ = s.at(i, j + 1), d = s.at(i + 1, j + 1); for (int k = 0; k < 2; k++) { const int f[3] = {k ? d : a, k ? c_ : b, k ? b : c_}; V n = unit(cross(s.x[f[1]] - s.x[f[0]], s.x[f[2]] - s.x[f[0]])); float worst = 1; for (int q : f) { float e = dot(n, s.n[q]); worst = min(worst, e); w[q] = max(w[q], ramp(.80f, .35f, e)); } bad += worst < 0; } } turned[last] = bad; };
        look(false); for (int r = 0; r < 40; r++) { u = w; for (int j = 0; j < nv; j++) for (int i = 0; i < nu; i++) { float& k = u[s.at(i, j)]; for (int q : {s.at(i - 1, j), s.at(i + 1, j), s.at(i, max(j - 1, 0)), s.at(i, min(j + 1, nv - 1))}) k = max(k, .8f * w[q]); } o = s.x;
            for (int j = 2; j + 1 < nv; j++) for (int i = 0; i < nu; i++) { int q = s.at(i, j); if (u[q] < .02f) continue; V m = (o[s.at(i - 1, j)] + o[s.at(i + 1, j)] + o[s.at(i, j - 1)] + o[s.at(i, j + 1)]) * .25f, p = mix(o[q], m, .6f * u[q]), out; float d = s.skin(p, s.to, out); if (d < .12f) p += out * (.12f - d); s.x[q] = p; } look(true); }
        printf("sleeve %s pressed: %d of its faces lay inside out, now %d\n", SIDE[side], turned[0], turned[1]); key ^= 0x1207;
    }
    float around(int j) const { return c.girth(c.cloth(j)); }
    void rest(const Person& P, const Stance& hold) {                                                    // the same sleeve on the arm at rest: for clothes that are made there (crew_kit.inl)
        for (size_t i = 0; i < s.x.size(); i++) s.x[i] = Person::undo(Person::blend(hold, held[i])).at(s.x[i]); const char* e = SIDE[side]; auto at = [&](const char* n) { return P.rest.f[P.id((string(n) + e).c_str())].t; }; s.to = {at("upperarm"), at("lowerarm"), at("hand")}; s.shade_(); c = s.finer(); m = c.mesh(); tree.build(m.p, m.t); cloud_(); key ^= 0x5e57;
    }
    At where(V p, float far = 3) const { At o; float w[3]; int t = tree.close(p, far, w); if (t < 0) return o; int cell = t / 2, j = cell / c.nu, i = cell % c.nu; float fi = 0, fj = 0; V q; for (int k = 0; k < 3; k++) { int n = m.t[t][k], a = n % c.nu, b = n / c.nu; if (a < i) a += c.nu; fi += w[k] * a; fj += w[k] * b; q += m.p[n] * w[k]; } o.i = i; o.j = j; o.v = fj * c.cloth(1); o.turn = fi / c.nu; float g = c.girth(o.v), u = o.turn * g; o.u = u > g * .5f ? u - g : u; V n = out(m, m.t[t]); o.d = dot(p - q, n) >= 0 ? far : -far; return o; }
    void cloud_() {                                                                                    // the distance around it, on a grid, for the bake
        f.h = .13f; f.band = .39f; V a(1e9f), b(-1e9f); for (V& v : m.p) { a = mn(a, v); b = mx(b, v); } f.lo = a - V(.55f); for (int k = 0; k < 3; k++) f.n[k] = int(std::ceil((b[k] - a[k] + 1.1f) / f.h)) + 1; size_t N = size_t(f.n[0]) * f.n[1] * f.n[2]; f.d.assign(N, .39f); vector<uint8_t> near_(N, 0);
        for (auto& t : m.t) { V l = mn(m.p[t[0]], mn(m.p[t[1]], m.p[t[2]])) - V(.33f), h = mx(m.p[t[0]], mx(m.p[t[1]], m.p[t[2]])) + V(.33f); int x0[3], x1[3]; for (int k = 0; k < 3; k++) { x0[k] = max(0, int((l[k] - f.lo[k]) / f.h)); x1[k] = min(f.n[k] - 1, int((h[k] - f.lo[k]) / f.h) + 1); } for (int z = x0[2]; z <= x1[2]; z++) for (int y = x0[1]; y <= x1[1]; y++) memset(&near_[(size_t(z) * f.n[1] + y) * f.n[0] + x0[0]], 1, size_t(x1[0] - x0[0] + 1)); }
#pragma omp parallel for schedule(dynamic, 2)
        for (int z = 0; z < f.n[2]; z++) for (int y = 0; y < f.n[1]; y++) for (int x = 0; x < f.n[0]; x++) { size_t i = (size_t(z) * f.n[1] + y) * f.n[0] + x; if (near_[i]) f.d[i] = where(f.lo + V(float(x), float(y), float(z)) * f.h, .39f).d; }
    }
    void hang(const Person& P, const Stance& hold) {                                                   // which bones carry which thread
        Mesh b = P.posed(hold); Tree skin; skin.build(b.p, b.t); const int N = s.nu * s.nv; vector<std::map<int, float>> a(N), o; int fore = P.id((string("lowerarm") + SIDE[side]).c_str()); const Pose& F = hold.f[fore]; const int palm = P.id((string("hand") + SIDE[side]).c_str()); vector<uint8_t> finger; for (auto& q : P.b.bones) { string n = q.name; finger.push_back(n.rfind("upperarm", 0) && n.rfind("lowerarm", 0) && n.rfind("hand", 0)); }      // the cuff lies on the hand, but no finger pulls at it
#pragma omp parallel for schedule(dynamic, 256)
        for (int i = 0; i < N; i++) { std::map<int, float> g; P.grip(skin, s.x[i], g); for (auto& q : g) if (P.arm(q.first, side)) a[i][finger[q.first] ? palm : q.first] += q.second; if (a[i].empty()) a[i][P.id((string("upperarm") + SIDE[side]).c_str())] = 1; }
        // Cloth that lies on cloth moves with it. So the bones are evened out in space first, not along the thread: where the sleeve is folded, two points a
        // finger's breadth apart may be a hand apart on the cloth, and in another stance one fold would come up through the next.
        {
            std::map<int, int> slot; for (auto& g : a) for (auto& q : g) slot.emplace(q.first, 0); vector<int> name; for (auto& q : slot) { q.second = int(name.size()); name.push_back(q.first); } const int B = int(name.size()); vector<float> w(size_t(N) * B, 0.f), n; for (int i = 0; i < N; i++) for (auto& q : a[i]) w[size_t(i) * B + slot[q.first]] = q.second;
            const float R = 2.6f; V lo(1e9f), hi(-1e9f); for (V& p : s.x) { lo = mn(lo, p); hi = mx(hi, p); } int d[3]; for (int k = 0; k < 3; k++) d[k] = int((hi[k] - lo[k]) / R) + 1; auto cell = [&](V p, int k) { return min(d[k] - 1, max(0, int((p[k] - lo[k]) / R))); }; vector<vector<int>> box(size_t(d[0]) * d[1] * d[2]); for (int i = 0; i < N; i++) box[(size_t(cell(s.x[i], 2)) * d[1] + cell(s.x[i], 1)) * d[0] + cell(s.x[i], 0)].push_back(i);
            for (int r = 0; r < 3; r++) { n.assign(w.size(), 0.f);
#pragma omp parallel for schedule(dynamic, 128)
                for (int i = 0; i < N; i++) { V p = s.x[i]; float all = 0, *to = &n[size_t(i) * B]; for (int z = max(0, cell(p, 2) - 1); z <= min(d[2] - 1, cell(p, 2) + 1); z++) for (int y = max(0, cell(p, 1) - 1); y <= min(d[1] - 1, cell(p, 1) + 1); y++) for (int x = max(0, cell(p, 0) - 1); x <= min(d[0] - 1, cell(p, 0) + 1); x++) for (int j : box[(size_t(z) * d[1] + y) * d[0] + x]) { float g = 1 - len2(s.x[j] - p) / (R * R); if (g <= 0) continue; g *= g; all += g; const float* from = &w[size_t(j) * B]; for (int k = 0; k < B; k++) to[k] += from[k] * g; } for (int k = 0; k < B; k++) to[k] /= all; }
                w.swap(n); }
            for (int i = 0; i < N; i++) { a[i].clear(); for (int k = 0; k < B; k++) if (w[size_t(i) * B + k] > .002f) a[i][name[k]] = w[size_t(i) * B + k]; }
        }
        for (int r = 0; r < 14; r++) { o = a;
#pragma omp parallel for schedule(static)
            for (int j = 0; j < s.nv; j++) for (int i = 0; i < s.nu; i++) { std::map<int, float> g; for (int dj : {-1, 0, 1}) for (int di : {-2, 0, 2}) for (auto& q : o[s.at(i + di, Sleeve::clamp_(j + dj, s.nv))]) g[q.first] += q.second / 9; a[s.at(i, j)] = g; } }
        held.resize(N); for (int i = 0; i < N; i++) { if (side) { float x = F.in(s.x[i]).x, k = ease(1.2f, 3.4f, x) * ease(20.5f, 17.6f, x); for (auto& q : a[i]) q.second *= 1 - k; a[i][fore] += k; } held[i] = Person::four(a[i]); }
    }
    // Between the four threads round it. The nearest one alone would move the cloth in steps, and one would see them in every bent elbow.
    Held between(float turn, float v) const { float x = turn * s.nu, y = v / s.cloth(1); int i = int(std::floor(x)), j = int(std::floor(y)); x -= i; y -= j; std::map<int, float> g; for (int q = 0; q < 4; q++) { float k = (q & 1 ? x : 1 - x) * (q & 2 ? y : 1 - y); if (k <= 0) continue; const Held& h = held[s.at(i + (q & 1), Sleeve::clamp_(j + (q >> 1), s.nv))]; for (int n = 0; n < 4; n++) if (h.w[n] > 0) g[h.b[n]] += h.w[n] * k; } return Person::four(g); }
    Held on_(V p) const { At a = where(p, 6); return between(a.turn, a.v); }
    // The mesh for the game: a flat pattern with its seam under the arm, the hem of the cuff turned in and closed around the glove.
    void cut(Hull& h) const {
        const int nu = s.nu, nv = s.nv; static const float IN[7][2] = {{0, 0}, {.06f, -.07f}, {.16f, -.03f}, {.20f, .35f}, {.19f, 1.4f}, {.22f, 2.4f}, {1.7f, 2.7f}}; vector<float> al(nv, 0); for (int j = 1; j < nv; j++) al[j] = al[j - 1] + s.cloth(1) * grow(s.cloth(j));
        auto uv = [&](int i, int j) { float v = s.cloth(j), g = s.girth(v) * grow(v); return UV{(float(i) / nu - .5f) * g + 20, al[j] + 1}; }; h.p = s.x; for (int j = 0; j < nv; j++) for (int i = 0; i <= nu; i++) h.uv.push_back(uv(i, j));
        auto face = [&](int a, int b, int c_, int d, int ua, int ub, int uc, int ud, int chart) { h.t.push_back({a, b, c_}); h.tu.push_back({ua, ub, uc}); h.t.push_back({b, d, c_}); h.tu.push_back({ub, ud, uc}); h.chart.push_back(chart); h.chart.push_back(chart); };
        for (int j = 0; j + 1 < nv; j++) for (int i = 0; i < nu; i++) face(s.at(i, j), s.at(i, j + 1), s.at(i + 1, j), s.at(i + 1, j + 1), j * (nu + 1) + i, (j + 1) * (nu + 1) + i, j * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i + 1, 0);
        V mid; for (int i = 0; i < nu; i++) mid += s.x[s.at(i, 0)] / float(nu); V ax = unit(s.to.b - s.to.c); int p0 = int(h.p.size()), t0 = int(h.uv.size()); for (int r = 1; r < 7; r++) { float at = max(IN[r][1], 0.f) / s.cloth(1); int j = int(at); at -= j; V m; for (int i = 0; i < nu; i++) m += mix(s.x[s.at(i, j)], s.x[s.at(i, j + 1)], at) / float(nu); for (int i = 0; i < nu; i++) { V q = mix(s.x[s.at(i, j)], s.x[s.at(i, j + 1)], at), o = q - m; h.p.push_back(q - o * (IN[r][0] / len(o)) + ax * min(IN[r][1], 0.f)); } } float w = 0; for (int r = 0; r < 7; r++) { if (r) w += len(IN[r][0] - IN[r - 1][0], IN[r][1] - IN[r - 1][1]) * .5f; for (int i = 0; i <= nu; i++) h.uv.push_back({float(i) / nu * 12, w}); }
        auto row = [&](int r, int i) { return r ? p0 + (r - 1) * nu + (i % nu) : s.at(i, 0); }; for (int r = 0; r < 6; r++) for (int i = 0; i < nu; i++) face(row(r + 1, i), row(r, i), row(r + 1, i + 1), row(r, i + 1), t0 + (r + 1) * (nu + 1) + i, t0 + r * (nu + 1) + i, t0 + (r + 1) * (nu + 1) + i + 1, t0 + r * (nu + 1) + i + 1, 1);
        // outward is where the cloth's own normals point
        if (dot(cross(h.p[h.t[0][2]] - h.p[h.t[0][0]], h.p[h.t[0][1]] - h.p[h.t[0][0]]), s.n[h.t[0][0]]) < 0) for (size_t i = 0; i < h.t.size(); i++) { std::swap(h.t[i][1], h.t[i][2]); std::swap(h.tu[i][1], h.tu[i][2]); }
    }
    struct Needle { float lift = 0, thread = 0, edge = 9; };
    Needle look(const At& a) const {
        Glove::Look k; float g = c.girth(a.v), pu = (a.turn - elbowU) * g; pu -= g * std::round(pu / g); float pv = a.v - elbowV;
        Glove::sew(k, a.u > 0 ? a.u : a.u + 9, a.v, .045f, ramp(2.4f, 1.2f, std::fabs(a.u))); { Glove::Look q; Glove::sew(q, a.u - .55f, a.v + .15f, 0, ramp(2.4f, 1.6f, std::fabs(a.u))); k.thread = max(k.thread, q.thread); k.lift += q.lift; }            // the long seam, sewn twice
        for (float x : {.45f, 2.15f}) { Glove::Look q; Glove::sew(q, a.v - x + .165f, a.u, 0, 1); k.thread = max(k.thread, q.thread); k.lift += q.lift; } if (a.v < 2.35f) k.lift += .03f * ramp(2.35f, 2.28f, a.v);                                       // the hem
        float e = Box2(pu, pv, 4.6f, 6.2f, 2.2f); Glove::sew(k, -e, std::fabs(pu) > std::fabs(pv) ? pv : pu, .060f, 1); { Glove::Look q; Glove::sew(q, -e - .40f, std::fabs(pu) > std::fabs(pv) ? pv : pu, 0, 1); k.thread = max(k.thread, q.thread); k.lift += q.lift; }   // a second canvas over the elbow
        float t = Box2(a.u - 5.4f, a.v - 4.0f, 4.0f, 1.25f, .5f); if (std::fabs(t) < 2 || t < 0) Glove::sew(k, -t, std::fabs(a.v - 4) > 1 ? a.u : a.v, .070f, 1); float b = len(a.u - 8.3f, a.v - 4.0f); if (b < .75f) { k.lift += .075f * std::sqrt(sat(1 - sq_(b / .72f))) - .05f * ramp(.36f, .30f, b); for (float x : {-.11f, .11f}) for (float y : {-.11f, .11f}) k.lift -= .05f * ramp(.06f, .04f, len(a.u - 8.3f - x, a.v - 4 - y)); k.edge = min(k.edge, std::fabs(b - .72f)); }      // a tab that closes the cuff, with a horn button
        k.lift += k.thread * .030f; return {k.lift, k.thread, k.edge};
    }
    static float button(const At& a) { return len(a.u - 8.3f, a.v - 4.0f) - .70f; }
    void make(Forge& f_, int part, V col) {
        const char* n = side ? "left_sleeve" : "right_sleeve"; V a(1e9f), b(-1e9f); for (V& v : s.x) { a = mn(a, v); b = mx(b, v); } auto self = this; auto body = [=](V p) { return self->f(p); };
        f_.add(part, n, a - V(.6f), b + V(.6f), .13f, body).detail([=](V p) { At q = self->where(p, .6f); return self->f(p) - self->look(q).lift; }).sewn([=](Hull& h) { self->cut(h); }, key ^ 13).dense(.72f)
            .paint([=](const Spot& s_, Matter& m_) {
                At q = self->where(s_.p, 2); Needle k = self->look(q); Spot t = s_; t.p = V(q.u, q.v, float(self->side) * 40); t.g = t.n = Z; static const Photo P("canvas"); m_ = cloth(t, P, 6.5f, col, X, .55f);
                float crease = ramp(.10f, .55f, s_.bend) + ramp(.12f, .6f, s_.edge), n_ = cloud(t.p * .35f, 4, 701); m_.col = mix(m_.col, V(.225f, .205f, .150f), sat(crease * .55f + .10f * n_)); m_.rough = mix(m_.rough, .80f, sat(crease) * .5f);              // the wax breaks along the folds and turns pale
                float wax = ramp(-.1f, .6f, cloud(t.p * .16f, 4, 702)); m_.rough = mix(m_.rough, .50f, wax * .55f); m_.col = m_.col * (1 - .16f * wax);
                m_.col = m_.col * (1 - .45f * std::exp(-sq_(k.edge / .05f))); m_.mask = 1; if (k.thread > .05f) { lay(m_, matter(V(.20f, .165f, .105f), .85f), ramp(.05f, .35f, k.thread)); m_.mask = .2f; } if (button(q) < 0) { m_ = matter(V(.055f, .040f, .028f) * (1 + .5f * grit(t.p * V(6, 2, 1), 703)), .34f); m_.mask = 0; }
                float mud = ramp(9, 0, q.v) * ramp(-.4f, .6f, cloud(t.p * .5f, 4, 704)); lay(m_, matter(V(.085f, .066f, .046f), .9f), mud * .45f); grime(m_, s_, .8f, .25f); dusting(m_, s_, .55f);
            });
    }
};
