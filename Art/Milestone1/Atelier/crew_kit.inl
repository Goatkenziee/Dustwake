// What a courier wears from head to foot, made on the body at rest. Cloth: trousers, a field coat, a hood with a cowl (crew_cloth.inl); the sleeves and
// gloves are those of the first person (crew_wear.inl). Everything stiff is built on the dressed body. x to the left, y ahead, z up, cm.
#pragma once
struct Kit {
    using Look = Glove::Look;
    const Person& P; Stance stand; Glove G; Worn arm[2], hung[2]; Stance hold; Robe legs, coat, hood; Field skin, calm, dressed; vector<function<Held(V)>> by; int sleeve[2] = {-1, -1}; V sh, dir;
    Held held(int piece, V p) const { return by[piece](p); }
    static uint64_t print(const vector<V>& p, uint64_t k = 7) { for (const V& q : p) for (float v : {q.x, q.y, q.z}) { uint32_t b; memcpy(&b, &v, 4); k = (k ^ b) * 1099511628211ull; } return k; }
    static void keep(Field& s, const string& name, uint64_t key, const function<void(Field&)>& make) {  // a distance grid takes a while: it is remembered
        string path = "Saved/Crew/" + name + ".field"; if (FILE* f = fopen(path.c_str(), "rb")) { uint64_t k = 0; bool ok = fread(&k, 8, 1, f) == 1 && k == key && fread(&s.lo, sizeof(V), 1, f) == 1 && fread(&s.h, 4, 1, f) == 1 && fread(s.n, 4, 3, f) == 3 && get(f, s.d); fclose(f); if (ok) return; }
        double t0 = omp_get_wtime(); make(s); printf("%s: %d x %d x %d (%.1fs)\n", name.c_str(), s.n[0], s.n[1], s.n[2], omp_get_wtime() - t0); if (FILE* f = fopen(path.c_str(), "wb")) { fwrite(&key, 8, 1, f); fwrite(&s.lo, sizeof(V), 1, f); fwrite(&s.h, 4, 1, f); fwrite(s.n, 4, 3, f); put(f, s.d); fclose(f); }
    }
    static V left(V p) { return V(std::fabs(p.x), p.y, p.z); }
    float along(V p) const { return dot(left(p) - sh, dir); }                                         // cm down the upper arm from its joint
    // ---- the cut of the clothes: smooth surfaces round the body, on which every seam is drawn
    static float hull(float x, float y, float ax, float ay) { return (len(x / ax, y / ay) - 1) * min(ax, ay); }
    float underCoat(V p) const {
        V q = left(p); float k = sat((101 - p.z) / 20); float d = calm(p) - mix(1.55f, 2.15f, ease(112, 132, p.z)); float e = max(hull(p.x, p.y - 2.6f, mix(17.4f, 20.6f, k), mix(12.0f, 15.4f, k)), max(p.z - 100.5f, 70 - p.z)); d = Us(d, e, 7);
        return Us(d, Cap(q, sh + dir * 1.5f, sh + dir * 15, 8.0f), 4);
    }
    float cutCoat(V p) const { V q = left(p); float t = along(p), arm = q.x > 15 ? min(t - 10.6f, 10.2f - len(q - sh - dir * t)) : -9.f, neck = q.x < 14 ? p.z - 151.2f - .14f * p.y : -9.f, slit = p.y > 0 ? (94.5f - p.z) * .17f - std::fabs(p.x - 3.0f) : (92 - p.z) * .12f - std::fabs(p.x); if (p.z > 95) slit = -9; return max(max(max(81.6f - p.z, arm), neck), slit); }
    float underLegs(V p) const { return calm(p) - (1.15f + .75f * ease(96, 82, p.z) + .55f * ease(62, 44, p.z) * ease(33, 38, p.z)); }
    static float cutLegs(V p) { return max(max(p.z - 102.f, 30.5f - p.z), std::fabs(p.x) > 21 && p.z > 86 ? 5.f : -9.f); }
    float underHood(V p) const {
        float d = Ell(p - V(0, 1.6f, 167.8f), V(11.0f, 13.4f, 13.6f)); d = Us(d, Ell(p - V(0, 7.5f, 171), V(9.2f, 8.5f, 9.6f)), 4); d = Us(d, Taper(p, V(0, -.4f, 160), V(0, .6f, 149), 10.6f, 14.2f), 6);
        return Us(d, calm(p) - 3.1f, 6);
    }
    // Above 0: the opening for the face. The cloth goes a little farther forward beside the cheeks than above the brow.
    static float mouth(V p) { float e = p.y - (9.4f + (p.z - 166) * .19f + 2.6f * ease(169, 178, p.z)), low = (p.z - 154.2f) * .9f; return min(low, max(min(e, 8.1f - std::fabs(p.x)), e - 2.4f)); }
    static float rimHood(V p) { return p.z > 162 ? -9.f : len(p - V(0, 1.2f, 158)) - 21.4f; }          // the lower edge, on the shoulders
    static float cutHood(V p) { return max(mouth(p), rimHood(p)); }
    static float packStrap(V p) { V q = left(p); float x = 10.2f + 4.5f * ease(128, 114, p.z); return p.y > 1 ? max(std::fabs(q.x - x) - 2.7f, 112 - p.z) : max(std::fabs(q.x - 9.8f) - 2.7f, 138 - p.z); }
    static float underPack(V p) { return p.y < -4 ? max(std::fabs(p.x) - 13.5f, max(97 - p.z, p.z - 146)) : 9.f; }
    static float girdle(V p) { return std::fabs(p.z - 99.6f) - 2.3f; }                               // the belt
    // ---- where the needle went: r is a place on the smooth surface
    static float U(V r) { return std::atan2(r.x, r.y - 2.6f) * 16.5f; }                               // cm round the body from the middle of the front, above 0 on the left
    struct Work { Look o; float horn = 9, hide = 0; };                                                // stitches; distance to a button's rim; 1 on leather
    static void row(Look& k, float over, float along, float fade = 1) { Look q; Glove::sew(q, over + .165f, along, 0, fade); k.thread = max(k.thread, q.thread); k.lift += q.lift; }
    static void knob(Work& w, float x, float y, float r) { float b = len(x, y); if (b > r + .3f) { w.horn = min(w.horn, b - r); return; } w.o.lift += .13f * std::sqrt(sat(1 - sq_(b / (r + .02f)))) - .06f * ramp(r * .55f, r * .45f, b); for (float a : {-.16f, .16f}) for (float c : {-.16f, .16f}) w.o.lift -= .07f * ramp(.09f, .06f, len(x - a, y - c)); w.horn = min(w.horn, b - r); w.o.edge = min(w.o.edge, std::fabs(b - r)); }
    static void patch(Look& k, float d, float along, float high) { if (d > 1.2f) return; Glove::sew(k, -d, along, high, 1); row(k, -d - .42f, along); }   // a second cloth on the first, sewn round twice. d: distance from its rim, below 0 on it
    Work lookCoat(V r) const {
        Work w; Look& k = w.o; float u = U(r), z = r.z, t = r.x * r.x > 225 ? along(r) : -9;
        if (t < 2) {
            if (std::fabs(u) < 9 && r.y > 0) { Glove::sew(k, 3.0f - u, z, .11f, ramp(-6.5f, -1.f, u)); row(k, 2.3f - u, z, ramp(-3.0f, 0, u)); row(k, u + 3.4f, z); for (float b : {90.f, 104.f, 116.5f, 129.f, 141.5f}) knob(w, u - 1.35f, z - b, .92f); }
            for (float s : {-1.f, 1.f}) { float e = s * u - 25.0f; if (std::fabs(e) < 2 && z < 134) { Glove::sew(k, e, z, .045f, ramp(1.9f, 1.f, std::fabs(e))); row(k, e - .75f, z); } }
            float yoke = r.y > 2 ? z - 141.5f + .10f * std::fabs(r.x) : z - 136.5f; if (std::fabs(yoke) < 3 && std::fabs(r.x) < 20) { Glove::sew(k, yoke, r.x, .06f, ramp(2.8f, 1.8f, std::fabs(yoke))); row(k, yoke - .7f, r.x); }
            if (r.y < 0 && std::fabs(r.x) < 2 && z < 137) { Glove::sew(k, r.x, z, .045f, ramp(1.9f, 1.f, std::fabs(r.x))); row(k, r.x - .75f, z); }
            for (float s : {-1.f, 1.f}) { float x = s * u - 14.2f; if (std::fabs(x) > 9 || z > 101) continue; patch(k, Box2(x, z - 90.6f, 6.0f, 6.0f, .8f), std::fabs(x) > 5 ? z : x, .10f); float e = Box2(x, z - 95.6f - .05f * std::fabs(x), 6.3f, 2.2f, .7f); patch(k, e, std::fabs(x) > 5.5f ? z : x, .13f); knob(w, x, z - 94.7f, .85f); }
        } else { row(k, 10.6f - t - .6f, r.y); row(k, 10.6f - t - 2.0f, r.y); if (t > 8.4f) k.lift += .05f * ramp(8.4f, 8.6f, t); }
        for (float h : {.7f, 2.3f}) row(k, z - 81.6f - h, u); if (z < 84.1f) k.lift += .035f * ramp(84.1f, 83.9f, z);
        if (r.x < 0 && r.y > -3) { float e = Box2(r.x + 14.6f, z - 140.5f + .35f * (r.x + 14.6f), 4.6f, 7.2f, 2.0f); if (e < 1.2f) { patch(k, e, std::fabs(r.x + 14.6f) > 4 ? z : r.x, .15f); w.hide = ramp(.03f, -.03f, e); if (e < -1) { float q = (z + .35f * r.x) / 2.1f; q = std::fabs(q - std::round(q)) * 2.1f; k.lift -= .09f * std::exp(-sq_(q / .22f)); } } }   // where the stock rests: quilted leather
        k.lift += k.thread * .030f; return w;
    }
    Work lookHood(V r) const {
        Work w; Look& k = w.o; float m = -mouth(r), low = -rimHood(r); if (std::fabs(r.x) < 2 && (r.y < 6 || r.z > 172)) { Glove::sew(k, r.x, r.y - r.z, .05f, ramp(1.9f, 1.f, std::fabs(r.x)) * ramp(.2f, 1.2f, m)); row(k, r.x - .75f, r.y - r.z); }
        if (r.z > 153) { row(k, m - .5f, r.z + r.x); row(k, m - 2.3f, r.z + r.x); if (m < 2.4f) k.lift += .10f * ramp(2.4f, 2.1f, m) * std::sqrt(sat(1 - sq_((m - 1.35f) / 1.1f))); }
        for (float h : {.7f, 2.4f}) row(k, low - h, std::atan2(r.x, r.y) * 18); if (r.z < 154 && r.y > 4 && std::fabs(r.x) < 7) { Glove::sew(k, 2.4f - r.x, r.z, .11f, ramp(-6, -1.5f, r.x)); row(k, 1.7f - r.x, r.z); for (float b : {147.2f, 152.0f}) knob(w, r.x - .9f, r.z - b, .85f); }
        for (float s : {-1.f, 1.f}) { float e = s * r.x - (8.2f + .10f * (r.z - 160)); if (std::fabs(e) < 2 && r.z > 154 && r.y < 4) { Glove::sew(k, -e, r.z, .045f, ramp(1.9f, 1.f, std::fabs(e)) * ramp(154, 157, r.z)); row(k, -e - .75f, r.z, ramp(154, 157, r.z)); } }
        k.lift += k.thread * .030f; return w;
    }
    Work lookLegs(V r) const {
        Work w; Look& k = w.o; float s = r.x > 0 ? 1.f : -1.f, z = r.z, cx = mix(12.4f, 9.6f, sat((z - 50) / 44)), a = std::atan2((s * r.x - cx), r.y - mix(-2.5f, 3.f, sat((z - 20) / 70))), u = a * 8.6f;   // round the leg from its front, above 0 outside
        for (float at : {13.5f, -13.5f}) { float e = u - at; if (std::fabs(e) < 2) { Glove::sew(k, e, z, .045f, ramp(1.9f, 1.f, std::fabs(e))); row(k, e - .75f, z); } }
        float e = Box2(u, z - 52, 6.8f, 11.5f, 2.6f); if (e < 1.2f) { patch(k, e, std::fabs(u) > 5 ? z : u, .16f); w.hide = .5f * ramp(.03f, -.03f, e); if (e < -.9f) { float q = z / 2.6f; q = std::fabs(q - std::round(q)) * 2.6f; k.lift += .16f * ramp(-.9f, -1.6f, e) * (1 - std::exp(-sq_(q / .38f))); row(k, q, u); } }
        float x = u - 13.8f; e = Box2(x, z - 72, 5.6f, 7.2f, .8f); patch(k, e, std::fabs(x) > 4 ? z : x, .12f); e = Box2(x, z - 78.4f - .05f * std::fabs(x), 5.9f, 2.2f, .7f); patch(k, e, std::fabs(x) > 5 ? z : x, .13f); knob(w, x, z - 77.4f, .8f);
        k.lift += k.thread * .030f; return w;
    }
    // ---- waxed canvas: r, n: where the cloth lay on the smooth surface, and which way that faced
    static void canvas(const Spot& s, Matter& m, V r, V n, const Work& w, V col, float dyed, const char* photo, int seed) {
        Spot t = s; t.p = r + V(seed * 3.7f); t.g = t.n = n; static const Photo A("canvas"), B("duck"), C("saddle"); const Photo& F = photo[0] == 'c' ? A : B; m = cloth(t, F, 6.5f, col, std::fabs(n.x) > .7f ? V(0, 0, 1) : V(0, 0, 1), .55f); m.mask = dyed;
        if (w.hide > .7f) { m = leather(s, V(.082f, .050f, .031f), .62f); m.mask = 0; } else if (w.hide > .1f) { m.col = m.col * .80f; m.rough = mix(m.rough, .62f, .4f); }
        float crease = ramp(.10f, .55f, s.bend) + ramp(.12f, .6f, s.edge), v = cloud(r * .35f, 4, 701 + seed); m.col = mix(m.col, m.col * 1.55f + V(.030f, .028f, .020f), sat(crease * .55f + .10f * v)); m.rough = mix(m.rough, .80f, sat(crease) * .5f);     // the wax breaks along the folds and turns pale
        float wax = ramp(-.1f, .6f, cloud(r * .13f, 4, 702 + seed)); m.rough = mix(m.rough, .50f, wax * .5f); m.col = m.col * (1 - .20f * wax); m.col = m.col * (1 - .45f * std::exp(-sq_(w.o.edge / .06f)));
        if (w.o.thread > .05f) { float k = m.mask; lay(m, matter(V(.20f, .165f, .105f), .85f), ramp(.05f, .35f, w.o.thread)); m.mask = k * .2f; } if (w.horn < 0) { m = matter(V(.050f, .037f, .026f) * (1 + .5f * grit(r * V(3, 3, 1), 703)), .34f); m.mask = 0; }
        float mud = ramp(96, 34, r.z) * ramp(-.25f, .75f, cloud(r * .30f, 4, 704)); lay(m, matter(V(.080f, .063f, .045f), .92f), mud * .42f); grime(m, s, .8f, .25f); rain(m, s, .35f); dusting(m, s, .55f);
    }
    void robe(Forge& f, int part, const char* name, const Robe& R, const function<int(V)>& panel, const function<Work(V)>& look, const Fn& under, V col, float dyed, const char* photo, float px, int seed) {
        V a(1e9f), b(-1e9f); for (V q : R.X) { a = mn(a, q); b = mx(b, q); } const Robe* r = &R; Fn body = [r](V p) { return r->veil.look(p); };
        f.add(part, name, a - V(.7f), b + V(.7f), .2f, body).detail([=](V p) { V q; float d = r->veil.look(p, &q); return d >= r->veil.band ? d : d - look(q).o.lift; }).sewn([=](Hull& h) { r->cut(h, panel); hem(h); }, r->key ^ 3).dense(px)
            .paint([=](const Spot& s, Matter& m) { V q = r->flat(s.p); canvas(s, m, q, unit(Grad(under, q, .4f)), look(q), col, dyed, photo, seed); });
        by.push_back([r](V p) { return r->on(p); });
    }
    // What one sees when one looks into a hood or under a coat: the same cloth from inside, a dark lining a little behind it.
    void lining(Forge& f, int part, const char* name, const Robe& R, const function<int(V)>& panel, V col, float px) {
        V a(1e9f), b(-1e9f); for (V q : R.X) { a = mn(a, q); b = mx(b, q); } const Robe* r = &R; const float in = .24f; Fn body = [=](V p) { return std::fabs(in + r->veil.look(p)) - .03f; };
        f.add(part, name, a - V(.7f), b + V(.7f), .2f, body).sewn([=](Hull& h) { r->cut(h, panel); vector<V> n = Robe::normals(h.p, h.t); for (size_t i = 0; i < h.p.size(); i++) h.p[i] -= n[i] * in; for (auto& t : h.t) std::swap(t[1], t[2]); for (auto& t : h.tu) std::swap(t[1], t[2]); for (auto& u : h.uv) u[0] = -u[0]; }, r->key ^ 11).dense(px)
            .paint([=](const Spot& s, Matter& m) { V q = r->flat(s.p); Spot t = s; t.p = q; static const Photo F("twill"); m = cloth(t, F, 4.5f, col, Z, .4f); float x = (q.x + q.z) / 5.2f, y = (q.x - q.z) / 5.2f; x = std::fabs(x - std::round(x)); y = std::fabs(y - std::round(y)); m.col = m.col * (1 - .35f * std::exp(-sq_(min(x, y) / .03f))); grime(m, s, .8f, .3f); dusting(m, s, .3f); });
        by.push_back([r](V p) { return r->on(p); });
    }
    // An open rim gets a hem that is turned in, or one would see that the cloth has no thickness.
    static void hem(Hull& h, float thick = .28f, float deep = 2.2f) {
        std::unordered_map<int64_t, array<int, 2>> e; auto key = [](int a, int b) { return int64_t(min(a, b)) << 32 | uint32_t(max(a, b)); }; for (auto& t : h.t) for (int k = 0; k < 3; k++) { auto& q = e[key(t[k], t[(k + 1) % 3])]; q[0]++; q[1] = t[(k + 2) % 3]; }
        vector<V> n = Robe::normals(h.p, h.t); std::unordered_map<int, V> in; std::unordered_map<int, int> next; for (auto& t : h.t) for (int k = 0; k < 3; k++) { int a = t[k], b = t[(k + 1) % 3]; auto& q = e[key(a, b)]; if (q[0] != 1) continue; V d = unit(h.p[q[1]] - (h.p[a] + h.p[b]) * .5f), l = unit(h.p[b] - h.p[a]); d = unit(d - l * dot(d, l)); in[a] += d; in[b] += d; next[a] = b; }
        int chart = 0; for (int c : h.chart) chart = max(chart, c + 1); std::unordered_map<int, int> made; std::unordered_map<int, uint8_t> seen;
        for (auto& s : vector<std::pair<int, int>>(next.begin(), next.end())) {
            if (seen[s.first]) continue; vector<int> line; int i = s.first; while (next.count(i) && !seen[i]) { seen[i] = 1; line.push_back(i); i = next[i]; } if (line.size() < 4) continue; line.push_back(line[0]); const int p0 = int(h.p.size()), u0 = int(h.uv.size()), N = int(line.size()); float at = 0;
            for (int k = 0; k < N; k++) { V p = h.p[line[k]], d = unit(in[line[k]]), o = n[line[k]]; if (k) at += len(p - h.p[line[k - 1]]); h.p.push_back(p - o * thick - d * .02f); h.p.push_back(p - o * (thick * 1.25f) + d * deep); h.uv.push_back({at * .5f, 0}); h.uv.push_back({at * .5f, thick}); h.uv.push_back({at * .5f, thick + deep * .6f}); }
            for (int k = 0; k + 1 < N; k++) { if (k % 60 == 0) chart++; int a = line[k], b = line[k + 1], c = p0 + k * 2, d = p0 + k * 2 + 2, u = u0 + k * 3; auto face = [&](int x, int y, int z, int ux, int uy, int uz) { h.t.push_back({x, y, z}); h.tu.push_back({ux, uy, uz}); h.chart.push_back(chart - 1); }; face(b, a, c, u + 3, u, u + 1); face(b, c, d, u + 3, u + 1, u + 4); face(d, c, c + 1, u + 4, u + 1, u + 2); face(d, c + 1, d + 1, u + 4, u + 2, u + 5); }
        }
        (void)made;
    }
    explicit Kit(const Person& P, const Stance& stand, bool plain = false) : P(P), stand(stand), G(P) {      // plain: without coat and hood, for whoever wears something else
        const uint64_t k0 = print(P.b.m.p); keep(skin, "body", k0 + 1, [&](Field& s) { s.wrap(P.b.m, .5f, 6, .5f); s.soften(1); }); keep(calm, "body_calm", k0 + 2, [&](Field& s) { s = skin; s.soften(9); });
        V a = P.rest.f[P.id("upperarm_l")].t, b = P.rest.f[P.id("lowerarm_l")].t; sh = a; dir = unit(b - a);
        { Pattern c; c.under = [this](V p) { return underLegs(p); }; c.cut = cutLegs; c.lo = V(-24, -14, 28); c.hi = V(24, 20, 105); c.extra = [](V m, V d) { float k = ease(84, 58, m.z); return len(d.z * (1 + mix(.03f, .085f, k)), len(d.x, d.y) * mix(1.01f, 1.05f, k)); };
          c.pin = [](V p) { return p.z < 34 ? 1.f : p.z > 100 ? .5f : 0.f; }; c.least = [](V p) { return .45f; }; c.most = [](V p) { return p.z < 37 ? .95f : p.z > 96 ? 1.0f : p.z > 80 ? mix(1.9f, 1.15f, ease(80, 90, p.z)) : 1e9f; }; c.gravity = 260; c.bend = .26f; c.salt = 1; legs.sew(P, stand, c, "legs"); }
        if (!plain) { Pattern c; c.under = [this](V p) { return underCoat(p); }; c.cut = [this](V p) { return cutCoat(p); }; c.lo = V(-37, -20, 78); c.hi = V(37, 24, 158); c.extra = [this](V m, V d) { float s = ease(96, 104, m.z) * ease(147, 138, m.z), a = m.x * m.x > 230 ? ease(-3, 4, along(m)) : 0; return len(d.z * (1 + .055f * s + .01f), len(d.x, d.y) * (1 + .020f + .02f * a)); };
          c.pin = [](V p) { return p.z > 149.6f && std::fabs(p.x) < 13 ? 1.f : 0.f; }; c.least = [this](V p) { float t = p.x * p.x > 200 ? along(p) : -9; float low = p.z < 101.5f ? 1.75f : .85f; return t > -2 ? mix(low, max(calm(p) - .35f, low), ease(-2, 4, t)) : low; };
          c.most = [](V p) { return girdle(p) < .4f ? 2.0f : min(packStrap(p), underPack(p)) < .4f ? 1.75f : 1e9f; }; c.gravity = 420; c.bend = .30f; c.salt = 2; coat.sew(P, stand, c, "coat"); }
        if (!plain) { Pattern c; c.under = [this](V p) { return underHood(p); }; c.cut = cutHood; c.lo = V(-24, -23, 134); c.hi = V(24, 24, 185); c.extra = [](V m, V d) { float s = ease(162, 154, m.z); return len(d.z * (1 + .10f * s + .015f), len(d.x, d.y) * (1 + .035f * s + .01f)); };
          c.pin = [](V p) { return mouth(p) > -1.4f && p.z > 155 ? .75f : p.z > 175 ? .3f : 0.f; }; c.least = [](V p) { return mix(2.55f, 1.5f, ease(152, 158, p.z)); }; c.weigh = [this](V p, std::map<int, float>& g) { float up = ease(151, 160, p.z); for (auto& q : g) q.second *= 1 - up; g[this->P.id("head")] += up; }; c.gravity = 500; c.bend = .26f; c.salt = 3; hood.sew(P, stand, c, "hood"); }
        hold = stand; for (int s : {0, 1}) { hung[s].sew(P, hold, s, "stand"); arm[s] = hung[s]; arm[s].rest(P, hold); }      // the folds of a bent elbow are cut and baked as they hang (hung), not flattened on a straight arm (arm: what the straps lie on)
    }
    void make(Forge& f, int part) {
        const V WAX(.118f, .108f, .072f); auto torso = [](V r) { return r.y > 2.6f ? (r.x > 3 ? 0 : 1) : (r.x > 0 ? 2 : 3); };
        robe(f, part, "trousers", legs, [](V r) { return (r.x > 0 ? 0 : 1) + (r.y > 1 ? 2 : 0) + (r.z > 84 ? 4 : 0); }, [this](V r) { return lookLegs(r); }, [this](V p) { return underLegs(p); }, V(.074f, .068f, .054f), 0, "duck", .9f, 1);
        robe(f, part, "coat", coat, [=, this](V r) { return r.x * r.x > 225 && along(r) > 0 ? (r.x > 0 ? 4 : 5) + (r.y > sh.y ? 2 : 0) : torso(r); }, [this](V r) { return lookCoat(r); }, [this](V p) { return underCoat(p); }, WAX, 1, "canvas", 1, 2);
        robe(f, part, "hood", hood, [](V r) { return (r.x > 0 ? 0 : 1) + (r.z < 153 ? 2 : 0) + (r.z < 153 && r.y > 1 ? 2 : 0); }, [this](V r) { return lookHood(r); }, [this](V p) { return underHood(p); }, WAX * .94f, 1, "canvas", 1.1f, 3);
        lining(f, part, "hood_lining", hood, [](V r) { return (r.x > 0 ? 0 : 1) + (r.z < 153 ? 2 : 0) + (r.z < 153 && r.y > 1 ? 2 : 0); }, V(.046f, .040f, .033f), .5f); lining(f, part, "coat_lining", coat, [=](V r) { return torso(r); }, V(.050f, .043f, .034f), .4f);
        for (int s : {1, 0}) { sleeve[s] = int(f.pieces.size()); hung[s].make(f, part, WAX); const Worn* w = &hung[s]; while (by.size() < f.pieces.size()) { f.pieces[by.size()].apart(1 + s); by.push_back([w](V p) { return w->on_(p); }); } }
        for (int s : {1, 0}) { size_t n = by.size(); G.make(f, part, s); for (; n < f.pieces.size(); n++) { bool stiff = f.pieces[n].name.find("buckle") != string::npos || f.pieces[n].name.find("keeper") != string::npos; V c = (f.pieces[n].lo + f.pieces[n].hi) * .5f; Held h = near(c); by.push_back([=, this](V p) { return stiff ? h : near(p); }); } }
    }
    Held near(V p) const { std::map<int, float> w; P.grip(P.b.tree, p, w); return Person::four(w); }
};
