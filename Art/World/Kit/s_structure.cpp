// s_structure.cpp: what holds the roof of the Stacks up. Riveted columns, trusses, purlins, corrugated roof, ridge glazing, girts and bracing.
//   kit.sh s_structure           writes every piece
//   kit.sh s_structure look NAME writes one piece and takes its pictures
#include "s_look.inl"
const int WORK = DARK;             // the colour of all ironwork
const float NAVE = 350.f / 800;    // slope of the nave roof
const float AISLE = 350.f / 3000;  // slope of the aisle roofs

static V xz(P2 p, float y = 0) { return V(p.x, y, p.y); }
static Pose flat(float y, float s) { return axes(V(0, y, 0), EX, EZ, EY * s); }  // draws in x and z, thickness along y
static Ring hull(Ring p) { std::sort(p.begin(), p.end(), [](P2 a, P2 b) { return a.x < b.x || (a.x == b.x && a.y < b.y); }); Ring h(p.size() * 2); int k = 0, n = int(p.size()); for (int i = 0; i < n; i++) { while (k > 1 && turnof(h[k - 1] - h[k - 2], p[i] - h[k - 1]) <= 0) k--; h[k++] = p[i]; } for (int i = n - 2, t = k + 1; i >= 0; i--) { while (k >= t && turnof(h[k - 1] - h[k - 2], p[i] - h[k - 1]) <= 0) k--; h[k++] = p[i]; } h.resize(k - 1); return h; }

// ---------------------------------------------------------------- column: x across the hall towards the nave, y along it
static void column(Kit& k, float high, bool crane, int seed) {
    Dice d(seed); const float X = 30, Y = 20; const bool fine = k.fine();
    k.use(STONE, 0, .75f).box(V(-52, -42, 0), V(52, 42, 11), 2.6f); if (k.level < 2) k.box(V(-44, -34, 11), V(44, 34, 13.4f), .9f);
    k.use(PAINT, BLACK, .8f).box(V(-41, -31, 13.2f), V(41, 31, 16.4f), .4f); const float F = 16.4f;
    k.use(STEEL, 0, .8f); for (float x : {-36.f, 36.f}) for (float y : {-26.5f, 26.5f}) hex(k, V(x, y, F), EZ, 5.4f, 4.2f, 1.75f, 5 + d(0, 2));
    // shaft: four corner angles, black below for the forklifts, a band, then the colour of the ironwork
    struct Coat { float a, b; int c; float dirt; }; for (Coat c : {Coat{F, 158, BLACK, .8f}, {158, 168, OCHRE, .7f}, {168, high - 2, WORK, .55f}}) { k.use(PAINT, c.c, c.dirt); for (float x : {-1.f, 1.f}) for (float y : {-1.f, 1.f}) angle(k, V(x * X, y * Y, c.a), V(x * X, y * Y, c.b), EX * -x, EY * -y, 10, 1.1f, .22f, 0); }
    // lacing, each bar on two rivets of its own
    for (int face = 0; face < 4; face++) {
        bool wide = face < 2; float s = face % 2 ? 1.f : -1.f; V n = wide ? EY * s : EX * s, u = wide ? EX : EY; float off = wide ? Y : X, half = wide ? 25.f : 15.f, rise = wide ? 43.f : 33.f, z = wide ? 92.f : 74.f, top = high - 46; int i = 0;
        while (z + rise < top) {
            if (crane && z + rise > 1186 && z < 1304) { z = 1304; if (z + rise > top) break; } float q = i % 2 ? 1.f : -1.f; V a = u * (half * q) + n * off + EZ * z, b = u * (-half * q) + n * off + EZ * (z + rise); bool low = z < 270; k.use(PAINT, z < 140 ? BLACK : WORK, low ? .75f : .55f);
            bool bent = fine && low && d.odds(.16f); float push = d(3, 8); if (bent) { V m = mix(a, b, .5f) - n * push, w = unit(b - a); k.sweep(rect(6.4f, .9f), {a - w * 3 + n * .45f, mix(a, m, .4f) + n * .45f, m + n * .45f, mix(b, m, .4f) + n * .45f, b + w * 3 + n * .45f}, false, .12f, n); } else strap(k, a, b, n, 6.4f, .9f, low, low ? .14f : 0);
            for (V p : {a, b}) stud(k, p + n * .9f, n, 1.55f, low ? 9 : 6); z += rise + 7; i++;
        }
    }
    // foot: gussets down to the plate, shoe angles, rivets
    for (float s : {-1.f, 1.f}) {
        k.use(PAINT, BLACK, .8f); { auto h = k.into(flat(s * Y, s)); k.prism({{-40, F}, {40, F}, {40, 36}, {31, 84}, {-31, 84}, {-40, 36}}, 0, 1.2f, .2f); } V n = EY * s; angle(k, V(-40, s * (Y + 1.2f), F), V(40, s * (Y + 1.2f), F), EZ, n, 8, 1, .16f);
        for (float x : {-25.f, 25.f}) studs(k, V(x, s * (Y + 1.2f), 34), V(x, s * (Y + 1.2f), 78), 11, n, 1.7f, 9); studs(k, V(-35, s * (Y + 2.2f), F + 4.6f), V(35, s * (Y + 2.2f), F + 4.6f), 14, n, 1.7f, 9);
        V m = EX * s; { auto h = k.into(axes(V(s * X, 0, 0), EY, EZ, m)); k.prism(span(-19.5f, F, 19.5f, 66), 0, 1.2f, .2f); } angle(k, V(s * (X + 1.2f), -19, F), V(s * (X + 1.2f), 19, F), EZ, m, 8, 1, .16f); for (float y : {-15.f, 15.f}) studs(k, V(s * (X + 1.2f), y, 32), V(s * (X + 1.2f), y, 60), 14, m, 1.7f, 9);
        if (fine) { k.use(STEEL, 0, .9f); k.weld({V(-40, s * (Y + 9.4f), F + .1f), V(40, s * (Y + 9.4f), F + .1f)}, .45f); }
    }
    k.use(PAINT, WORK, .55f); auto belt = [&](float a, float b, float pitch) { for (float s : {-1.f, 1.f}) { { auto h = k.into(flat(s * Y, s)); k.prism(span(-X, a, X, b), 0, 1.1f, .15f); } { auto h = k.into(axes(V(s * X, 0, 0), EY, EZ, EX * s)); k.prism(span(-Y - 1.1f, a, Y + 1.1f, b), 0, 1.1f, .15f); } for (float q : {-1.f, 1.f}) { studs(k, V(q * 25, s * (Y + 1.1f), a + 5), V(q * 25, s * (Y + 1.1f), b - 5), pitch, EY * s, 1.55f, 6); studs(k, V(s * (X + 1.1f), q * 15, a + 5), V(s * (X + 1.1f), q * 15, b - 5), pitch, EX * s, 1.55f, 6); } } };
    belt(high - 42, high - 2, 10); k.box(V(-37, -27, high - 2), V(37, 27, high), .25f); for (float x : {-20.f, 0.f, 20.f}) for (float s : {-1.f, 1.f}) { auto h = k.into(axes(V(x - .5f, s * (Y + 1.1f), high - 2), EY * s, EZ, EX)); k.prism({{0, 0}, {5.6f, 0}, {5.6f, -2}, {0, -22}}, 0, 1, .1f); }
    if (crane) {  // bracket for the crane rail, its axis 60 cm from the middle of the column
        belt(1190, 1298, 12); const float T = 1290; for (float s : {-1.f, 1.f}) { { auto h = k.into(flat(s * 13, s)); k.prism({{X + 1, T - 96}, {X + 12, T - 96}, {92, T - 24}, {92, T - 2}, {X + 1, T - 2}}, 0, 1.2f, .15f); } angle(k, V(X + 1.1f, s * 14.2f, T - 94), V(X + 1.1f, s * 14.2f, T - 3), EX, EY * s, 8, .9f, .12f); angle(k, V(X + 2, s * 14.2f, T - 2), V(91, s * 14.2f, T - 2), -EZ, EY * s, 7, .9f, .12f); studs(k, V(X + 5.6f, s * 15.1f, T - 88), V(X + 5.6f, s * 15.1f, T - 12), 12.6f, EY * s, 1.55f, 6); studs(k, V(X + 14, s * 15.1f, T - 5.5f), V(87, s * 15.1f, T - 5.5f), 12, EY * s, 1.55f, 6); { auto h = k.into(axes(V(60 - .5f, s * 14.2f, 0), EY * s, EZ, EX)); k.prism({{0, T - 54}, {3, T - 50}, {7.5f, T - 12}, {7.5f, T - 2.5f}, {0, T - 2.5f}}, 0, 1, .1f); } }
        k.box(V(X + 1, -21, T - 2), V(94, 21, T), .25f); k.bar(rect(28, 1), V(X + 11, 0, T - 97.5f), V(92.6f, 0, T - 25), .15f); k.box(V(91.5f, -14, T - 25), V(92.7f, 14, T - 2), .15f);
    }
    if (seed % 2 == 0) {  // conduit with a switch box, only on every other column
        float x = -14, y = Y + 1.2f; k.use(PAINT, GREY, .65f); { auto h = k.into(at(x, y + 5, 146)); k.prism(rounded(15, 9.4f, 1.4f, 4), -12, 12, .35f); } k.use(STEEL, 0, .6f); if (k.level < 2) { k.tube({V(x, y + 3, 158), V(x, y + 3, high - 60)}, 1.35f, 8, false, 0); k.tube(bend({V(x + 3, y + 3, 134), V(x + 3, y + 3, 60), V(x + 3, 6, 40)}, 6, k.steps(4)), 1.1f, 7, false, 0); }
        if (fine) { for (float z = 210; z < high - 80; z += 150) { k.box(V(x - 4, y + 1.2f, z), V(x + 4, y + 1.7f, z + 2.4f), .1f); k.sweep(rect(2.4f, .25f), {V(x - 1.6f, y + 1.7f, z + 1.2f), V(x - 1.6f, y + 3.8f, z + 1.2f), V(x, y + 4.7f, z + 1.2f), V(x + 1.6f, y + 3.8f, z + 1.2f), V(x + 1.6f, y + 1.7f, z + 1.2f)}, false, 0, EZ, 0); } k.use(RUBBER); { auto h = k.into(aim(V(x, y + 9.7f, 150), EY, EZ)); k.lathe({{2.6f, 0}, {2.6f, .5f}, {1.5f, .8f}, {1.3f, 2.4f}, {0, 2.5f}}, 14, .1f); k.box(V(-.3f, -2.6f, 2.3f), V(.3f, 2.6f, 3.1f), .1f); } k.use(STEEL); for (float a : {-1.f, 1.f}) for (float b : {-1.f, 1.f}) k.screw(V(x + a * 6, y + 9.7f, 146 + b * 10), EY, .45f); }
    }
}

// ---------------------------------------------------------------- trusses: drawn in x and z, double angles on both sides of 1.2 cm gussets
struct Truss {
    Kit& k; float leg = 9, web = 6.5f, gap = 1.2f; struct Joint { P2 p, chord; bool top; vector<P2> arms; }; vector<Joint> joints; struct Bar { int a, b; float leg; int side; }; vector<Bar> bars;  // side: 0 an angle on both faces, otherwise on one
    int joint(P2 p, P2 chord, bool top) { joints.push_back({p, unit(chord), top, {}}); return int(joints.size()) - 1; }
    void bar(int a, int b, float l = 0, int side = 0) { bars.push_back({a, b, l > 0 ? l : web, side}); }
    float trim(const Joint& j, P2 d, float l) { float s = std::fabs(turnof(j.chord, d)), c = std::fabs(dot(j.chord, d)); return s < .2f ? 12.f : min(30.f, (leg * .5f + .8f + l * .5f * c) / s); }
    void build() {
        for (auto& b : bars) {
            Joint &A = joints[b.a], &B = joints[b.b]; P2 d = unit(B.p - A.p), n{-d.y, d.x}, a = A.p + d * trim(A, d, b.leg), e = B.p - d * trim(B, d, b.leg); A.arms.push_back(d); B.arms.push_back(d * -1); P2 m = n * (b.leg / 2); if (!b.side) twin(k, xz(a - m), xz(e - m), EY, xz(n), b.leg, .8f, gap, .1f); else angle(k, xz(a - m, b.side * gap / 2), xz(e - m, b.side * gap / 2), xz(n), EY * float(b.side), b.leg, .8f, .1f);
            if (k.fine()) for (float s : {-1.f, 1.f}) if (!b.side || b.side == s) for (int i = 0; i < 3; i++) { float t = 3.5f + i * 6.5f; for (P2 p : {a + d * t, e - d * t}) stud(k, xz(p, s * (gap / 2 + .8f)), EY * s, 1.45f, 5); }
        }
        for (auto& j : joints) {
            Ring o; float r = 21; for (P2 d : j.arms) { P2 n{-d.y, d.x}; float t = trim(j, d, web) + 17.5f; for (float s : {-1.f, 1.f}) o.push_back(j.p + d * t + n * (s * 4.6f)); } P2 c = j.chord, n{-c.y, c.x}; float in = j.top ? -1.f : 1.f; if (n.y < 0) n = n * -1; for (float s : {-1.f, 1.f}) { o.push_back(j.p + c * (s * r) - n * (in * 3.6f)); o.push_back(j.p + c * (s * r) + n * (in * 3.2f)); }
            auto h = k.into(axes(V(0, -gap / 2, 0), EX, EZ, EY)); if (k.level < 2) k.prism(hull(o), 0, gap, 0); if (k.fine()) for (int i = -1; i < 3; i++) for (float s : {0.f, 1.f}) { P2 p = j.p + c * ((i - .5f) * 11.5f); stud(k, V(p.x, p.y, s > 0 ? gap + .9f : -.9f), EZ * (s > 0 ? 1.f : -1.f), 1.45f, 5); }
        }
    }
    // Chord along the outer corner line; in points from the flange into the truss.
    void chord(const Ring& c, float in) {
        for (size_t i = 0; i + 1 < c.size(); i++) { P2 d = unit(c[i + 1] - c[i]), n{-d.y, d.x}; if (n.y * in < 0) n = n * -1; twin(k, xz(c[i]), xz(c[i + 1]), EY, xz(n), leg, .9f, gap, .12f, 0); if (k.fine()) { float l = len(c[i + 1] - c[i]); for (float t = 38; t < l - 20; t += 52) for (float s : {-1.f, 1.f}) stud(k, xz(c[i] + d * t + n * (leg * .55f), s * (gap / 2 + .9f)), EY * s, 1.35f, 5); } }
    }
    void shoe(float x, float z, float s) {  // sole plate and bolts on the head of the column
        k.box(V(x - 12, -17, z), V(x + 12, 17, z + 2), .2f); k.use(STEEL, 0, .7f); for (float y : {-13.f, 13.f}) hex(k, V(x + s * 7, y, z + 2), EZ, 5, 3, 1.7f, 3); k.use(PAINT, WORK, .55f); if (k.level < 2) for (float y : {-1.f, 1.f}) angle(k, V(x - 11, y * (gap / 2 + .9f), z + 2), V(x + 11, y * (gap / 2 + .9f), z + 2), EZ, EY * y, 10, 1);
    }
    void knee(float x, float drop, float reach, const function<float(float)>& low) {  // curved bracket between the face of the column and the lower chord
        P2 a{x, -drop}, m{x + 5, low(x)}, e{x + reach, low(x + reach) + 1}; Ring c; int n = k.fine() ? 10 : k.level ? 3 : 5; for (int i = 0; i <= n; i++) { float t = float(i) / n; c.push_back(a * ((1 - t) * (1 - t)) + m * (2 * t * (1 - t)) + e * (t * t)); }
        if (k.level < 2) { Ring p = c; for (float q : {1.f, .5f, 0.f}) p.push_back({x + reach * q, low(x + reach * q) + 5}); auto h = k.into(axes(V(0, -gap / 2, 0), EX, EZ, EY)); k.prism(p, 0, gap, 0); }
        vector<V> w; for (auto& q : c) w.push_back(xz(q)); k.sweep(rect(17, 1), w, false, .12f, EX); for (float s : {-1.f, 1.f}) { angle(k, V(x, s * gap / 2, low(x)), V(x, s * gap / 2, -drop + 4), EX, EY * s, 7, .8f, .1f); studs(k, V(x + 4.5f, s * (gap / 2 + .8f), low(x) - 8), V(x + 4.5f, s * (gap / 2 + .8f), -drop + 10), 13, EY * s, 1.4f, 6); if (k.fine()) for (int i = 1; i < n; i++) { P2 d = unit(c[i + 1] - c[i - 1]); V o = xz(P2{d.y, -d.x}); stud(k, xz(c[i], s * 6) + o * .5f, o, 1.4f, 6); } }
    }
    void cleat(P2 p, P2 along) { P2 n = unit(P2{-along.y, along.x}); if (n.y < 0) n = n * -1; if (k.level == 2) return; angle(k, xz(p, -9), xz(p, 9), xz(n), xz(unit(along)), 9, .9f, .1f); if (k.fine()) { k.use(STEEL, 0, .7f); for (float y : {-5.f, 5.f}) hex(k, xz(p + n * 5.5f, y), xz(unit(along) * -1), 2.6f, 1.6f); k.use(PAINT, WORK, .55f); } }  // holds a purlin
};
static void truss_nave(Kit& k) {
    k.use(PAINT, WORK, .55f); Truss t{k}; auto top = [](float x) { return 125 + NAVE * min(x, 1600 - x); }; auto low = [](float x) { float q = (x - 800) / 800; return 200 * (1 - q * q); }; const float c = std::cos(std::atan(NAVE)); vector<float> X = {10, 200 * c, 400 * c, 600 * c, 800}; for (int i = 3; i >= 0; i--) X.push_back(1600 - X[i]); int n = int(X.size()); vector<int> T, B;
    for (int i = 0; i < n; i++) { float x = X[i], s = i < 4 ? 1.f : i > 4 ? -1.f : 0.f, e = 2; T.push_back(t.joint({x, top(x) - 5}, {1, s * NAVE}, true)); B.push_back(t.joint({x, low(x) + 5}, {1, (low(x + e) - low(x - e)) / (2 * e)}, false)); }
    for (int i = 0; i < n; i++) t.bar(T[i], B[i], i == 0 || i == n - 1 ? 8.f : i == 4 ? 7.f : 0); for (int i = 0; i + 1 < n; i++) t.bar(T[i], B[i + 1], 7, 1), t.bar(B[i], T[i + 1], 7, -1);
    t.chord({{3, top(3)}, {800, top(800)}}, -1); t.chord({{800, top(800)}, {1597, top(1597)}}, -1); Ring b; int seg = k.level == 2 ? 8 : 16; for (int i = 0; i <= seg; i++) { float x = 3 + 1594.f * i / seg; b.push_back({x, low(x)}); } t.chord(b, 1); t.build();
    t.shoe(16, 0, 1); t.shoe(1584, 0, -1); t.knee(31, 105, 130, low); { auto h = k.into(axes(V(1600, 0, 0), -EX, -EY, EZ)); t.knee(31, 105, 130, low); }
    for (float s : {10.f, 200.f, 400.f, 600.f, 859.f}) for (int m = 0; m < 2; m++) { float x = s * c; t.cleat({m ? 1600 - x : x, top(x)}, {m ? -1.f : 1.f, NAVE}); }
}
static void truss_aisle(Kit& k) {
    k.use(PAINT, WORK, .55f); Truss t{k}; auto top = [](float x) { return 125 - AISLE * x; }; auto low = [&](float x) { return top(x) - 125 - 62 * std::sin(PI * clampf(x / 2985, 0, 1)); }; const float c = std::cos(std::atan(AISLE)); const int n = 15; vector<int> T, B;
    for (int i = 0; i <= n; i++) { float x = i ? min(200.f * i * c, 2984.f) : 10; T.push_back(t.joint({x, top(x) - 5}, {1, -AISLE}, true)); float e = 2; B.push_back(i < n ? t.joint({x, low(x) + 5}, {1, (low(x + e) - low(x - e)) / (2 * e)}, false) : t.joint({x, -345}, {1, 0}, false)); }
    for (int i = 0; i <= n; i++) t.bar(T[i], B[i], i % n ? 0 : 8.f); for (int i = 0; i < n; i++) if (i < 8) t.bar(T[i], B[i + 1]); else t.bar(B[i], T[i + 1]);
    t.chord({{3, top(3)}, {1500, top(1500)}}, -1); t.chord({{1500, top(1500)}, {2996, top(2996)}}, -1); Ring b = {{3, low(3)}}; float last = 200.f * (n - 1) * c; int seg = k.level == 2 ? 6 : 14; for (int i = 1; i <= seg; i++) { float x = 3 + (last + 14) * i / seg; b.push_back({x, low(x)}); } t.chord(b, 1); t.build();
    t.shoe(16, 0, 1); t.shoe(2982, -350, -1); t.knee(31, 120, 110, low); for (int i = 1; i <= n; i++) { float x = 200 * i * c; t.cleat({min(x, 2990.f), top(x)}, {-1, AISLE}); }
}

// ---------------------------------------------------------------- roof
static void purlin(Kit& k) {  // y points up the slope, z away from the roof's inside
    k.use(PAINT, WORK, .6f); { Slip s(k, V(3, 0, 0)); auto h = k.into(axes(V(1, 0, 9), EY, EZ, EX)); k.prism(k.level == 2 ? rect(6, 18, {3, 0}) : channel(18, 7, .9f), 0, 798, .14f, {}, k.fine() ? 3 : 0); } if (k.level == 2) return;
    k.use(PAINT, PRIMER, .6f).box(V(-14, -.9f, 4), V(14, 0, 14), .1f); if (k.fine()) { k.use(STEEL, 0, .7f); for (float x : {-10.f, -4.f, 4.f, 10.f}) for (float z : {6.4f, 11.6f}) hex(k, V(x, -.9f, z), -EY, 2.4f, 1.5f); }
}
static const float PITCH = 800 / 55.f;
static void roof(Kit& k, bool torn) {  // sheets of six waves, five of them in view, each lying over its neighbour and over the panel below
    k.use(STEEL, 0, .85f); if (k.level == 2 && !torn) { for (float s : {-1.f, 1.f}) { int i = k.put(V(0, -12, 2.6f), EZ * s, 0, 0, 0); k.put(V(800, -12, 2.6f), EZ * s, 0, 0, 800); k.put(V(800, 200, 2.2f), EZ * s, 0, 212, 800); k.put(V(0, 200, 2.2f), EZ * s, 0, 212, 0); k.quad(i, i + 1, i + 2, i + 3); } return; }
    struct Hole { float x, y, a, b; }; const Hole holes[] = {{236, 38, 12, 24}, {262, 12, 8, 13}, {271, 146, 6, 19}, {686, 104, 13, 31}, {708, 66, 7, 12}, {672, 188, 9, 14}};
    for (int i = 0; i < 11; i++) {
        float x0 = i * 5 * PITCH - PITCH * .5f; bool lost = torn && i == 5, loose = torn && i == 8, any = false; if (torn) for (auto& h : holes) any |= h.x + h.a * 1.5f > x0 && h.x - h.a * 1.5f < x0 + 6 * PITCH; float lift = Hash(i, 3, 9) * .3f, skew = (Hash(i, 5, 2) - .5f) * 1.6f; size_t from = k.v.size();
        auto f = [=](float u, float v) { float x = x0 + u * 6 * PITCH, y = -12 + v * 212 + skew, z = 2 + 2 * std::cos(2 * PI * x / PITCH) + .55f * (1 - v) + .3f * u + lift * (1 - v); if (loose) { float q = max(0.f, 1 - v * 1.25f); z -= 62 * q * q * (1 + .35f * u); y += 14 * q * q; } if (torn) z += .8f * Noise(V(x * .03f, y * .03f, 1)); return V(clampf(x, 0, 800), y, z); };
        function<float(float, float)> keep; if (lost || any) keep = [=](float u, float v) { float x = x0 + u * 6 * PITCH, y = -12 + v * 212, r = lost ? (y - 74 - 16 * Noise(V(x * .05f, 1, 2)) - 9 * Noise(V(x * .17f, y * .1f, 4))) * -.05f : 1.f; for (auto& h : holes) r = min(r, len((x - h.x) / h.a, (y - h.y) / h.b) - 1 + .42f * Noise(V(x * .11f, y * .09f, 7)) + .2f * Noise(V(x * .4f, y * .3f, 3))); return r; };
        int nu = k.fine() ? 36 : k.level == 1 ? 12 : 6, nv = any ? (k.fine() ? 14 : k.level == 1 ? 7 : 4) : lost || loose ? (k.fine() ? 7 : 4) : 1; skin(k, nu, nv, f, keep, .2f); for (size_t j = from; j < k.v.size(); j++) std::swap(k.v[j].u, k.v[j].v), k.v[j].v += i * .7f;
    }
    if (k.level == 2) return; k.use(STEEL, 0, .7f); k.tube({V(400, 1, -8), V(400, 199, -8)}, .9f, 7, false, 0); if (!k.fine()) return; for (float y : {3.f, 197.f}) hex(k, V(400, y, -8), y > 9 ? -EY : EY, 3, 1.6f);
    for (int i = 1; i < 55; i += 3) if (!(torn && Hash(i, 1, 1) < .3f)) { float x = i * PITCH; k.use(STEEL, 0, .8f); auto h = k.into(at(x, 1, 4.7f)); k.lathe({{1.8f, 0}, {1.3f, .5f}, {.7f, .6f}, {.7f, 1.3f}, {0, 1.4f}}, 7); }
}
static void ridge(Kit& k) {  // 800 of ridge glazing over the apex of the trusses: bars, wired glass, a cap, snow that slid down and stayed
    const float a = std::atan(NAVE), C = std::cos(a), S = std::sin(a), L = 800 / C - 600, W = 800 / 13.f; struct Pane { int state; Ring hole; }; Pane pane[2][13][2]; Dice d(5);
    for (auto& s : pane) for (auto& c : s) for (int r = 0; r < 2; r++) { float q = d(); Pane& p = c[r]; p.state = q < .60f ? 0 : q < .76f ? 1 : q < .92f ? 2 : 3; P2 m{d(.3f, .7f), d(.3f, .7f)}; float w = d(0, 1); for (int i = 0; i < 9; i++) { float t = (i + w) * 2 * PI / 9, g = d(.12f, .52f); p.hole.push_back({clampf(m.x + g * std::cos(t), .015f, .985f), clampf(m.y + g * 1.2f * std::sin(t), .01f, .99f)}); } }
    for (int side = 0; side < 2; side++) {
        float s = side ? 1.f : -1.f; auto on = [=](float x, float down, float h) { return V(x, s * (down * C + h * S), -down * S + h * C); }; V n(0, s * S, C), down(0, s * C, -S);
        k.use(PAINT, WORK, .6f); { auto h = k.into(axes(on(0, 14, 9), down, n, EX)); k.prism(k.level == 2 ? rect(6, 18, {3, 0}) : channel(18, 7, .9f), 0, 800, .14f, {}, 0); }
        if (k.level < 2) { auto h = k.into(axes(on(0, L + 1, 22.6f), down, n, EX)); k.prism({{0, 0}, {.5f, 0}, {.5f, -5}, {1, -5}, {1, .5f}, {-5, .5f}, {-5, 0}}, 0, 800, 0, {}, 0); }
        k.use(STEEL, 0, .6f); for (int i = 0; i <= 13; i++) { float x = clampf(i * W, .1f, 799.9f); if (i == 13 && k.level) continue; auto h = k.into(axes(on(x, 5, 22.4f), EX, n, down)); k.prism(k.level == 2 ? Ring{{-2, 0}, {2, 0}, {0, 5}} : Ring{{-2.2f, 0}, {2.2f, 0}, {2.2f, .5f}, {.35f, .5f}, {.35f, 4.6f}, {.8f, 4.6f}, {.8f, 5.2f}, {-.8f, 5.2f}, {-.8f, 4.6f}, {-.35f, 4.6f}, {-.35f, .5f}, {-2.2f, .5f}}, 0, L - 5, 0, {}, k.fine() ? 2 : 0); }
        k.use(GLASS, 0, .7f); for (int i = 0; i < 13; i++) for (int r = 0; r < 2; r++) {
            const Pane& p = pane[side][i][r]; if (p.state == 1) continue; float x0 = i * W + .6f, x1 = (i + 1) * W - .6f, d0 = r ? L * .5f - 3 : 6, d1 = r ? L : L * .5f + 3, h = 23 + (r ? 0 : .5f); if (p.state == 3) d0 += 26, d1 += 26, h += r ? .8f : 1.4f; Ring q = {{x0, d0}, {x1, d0}, {x1, d1}, {x0, d1}}; vector<vector<int>> loops = {{0, 1, 2, 3}};
            if (p.state == 2) { loops.push_back({}); for (P2 c : p.hole) { loops[1].push_back(int(q.size())); q.push_back({mix(x0, x1, c.x), mix(d0, d1, c.y)}); } } auto f = Kit::ears(q, loops); for (float z : {1.f, -1.f}) { int b = int(k.v.size()); for (auto& c : q) k.put(on(c.x, c.y, h + z * .3f), n * z, 0, c.y, c.x); for (auto& t : f) k.tri(b + t[0], b + t[1], b + t[2]); }
        }
        k.use(STONE, 0, 0); auto deep = [&](float x, float g) { float t = 11 * (g - .34f * L) / (.66f * L) + 5.5f * Noise(V(x * .012f, g * .012f, 3 + s)) + 2 * Noise(V(x * .045f, g * .04f, 9)) - 1.5f; t = min(t, 13.f); t = min(t, (L + 2 - g) * 1.5f + 1.f); int i = min(12, int(x / W)); for (int q = max(0, i - 1); q <= min(12, i + 1); q++) for (int r = 0; r < 2; r++) if (pane[side][q][r].state) { float x0 = q * W, d0 = r ? L * .5f : 0, e = min(min(x - x0, x0 + W - x), min(g - d0, d0 + L * .5f - g)); if (pane[side][q][r].state < 3) t = min(t, -e * .5f + 1.5f); } return t; };
        int nu = k.fine() ? 52 : k.level == 1 ? 26 : 13, nv = k.fine() ? 11 : k.level == 1 ? 6 : 3; auto keep = [&](float u, float v) { return deep(clampf(u * 800, .1f, 799.9f), L * (.25f + .76f * v)); }; int out_ = side ? 1 : 2;
        skin(k, nu, nv, [&](float u, float v) { float x = u * 800, g = L * (.25f + .76f * v); return on(x, g, 24.4f + max(keep(u, v), 0.f)); }, keep, 0, out_); if (k.level < 2) skin(k, nu / 2, nv, [&](float u, float v) { return on(u * 800, L * (.25f + .76f * v), 24.2f); }, keep, 0, 3 - out_);
    }
    k.use(STEEL, 0, .75f); Ring c; float h0 = 27; c.push_back({-15 * C - h0 * S, -15 * S + h0 * C}); arc(c, {0, h0 / C + .6f}, 4.2f, 205, -25, k.fine() ? 9 : k.level ? 3 : 5); c.push_back({15 * C + h0 * S, -15 * S + h0 * C}); { auto h = k.into(axes(V(), EY, EZ, EX)); k.sheet(c, -3, 803, 30, 1, .2f); }
}

// ---------------------------------------------------------------- walls
static void girt(Kit& k) {  // wall rail between two columns, back on the wall plane, x along the wall, y into the hall
    k.use(PAINT, WORK, .6f); { auto h = k.into(axes(V(1, 0, 0), EY, EZ, EX)); k.prism(k.level == 2 ? rect(7.5f, 20, {3.75f, 0}) : channel(20, 7.5f, 1), 0, 798, .15f, {}, k.fine() ? 3 : 0); } if (k.level == 2) return;
    for (float x : {1.f, 799.f}) { float s = x < 400 ? 1.f : -1.f; angle(k, V(x, 1, -8), V(x, 1, 8), EX * s, EY, 9, 1, .12f); k.use(STEEL, 0, .7f); for (float z : {-4.5f, 4.5f}) hex(k, V(x + s * 5.4f, 2, z), EY, 2.6f, 1.6f); k.use(PAINT, WORK, .6f); }
    k.use(STEEL, 0, .7f); k.tube({V(400, 4, -200), V(400, 4, 200)}, .8f, 6, false, 0); if (k.fine()) for (float z : {-9.f, 9.f}) hex(k, V(400, 4, z), EZ * (z > 0 ? -1.f : 1.f), 2.6f, 1.4f);
}
static void brace(Kit& k) {  // crossed angles between two columns, with the strut above them
    k.use(PAINT, WORK, .6f); const float L = 800, H = 600; P2 a{26, 22}, b{L - 26, H - 26}; auto cross_ = [&](P2 p, P2 q, float y, bool whole) { P2 d = unit(q - p), n{-d.y, d.x}; P2 m = (p + q) * .5f; vector<std::pair<P2, P2>> r; if (whole) r.push_back({p, q}); else { r.push_back({p, m - d * 13}); r.push_back({m + d * 13, q}); } for (auto& s : r) angle(k, xz(s.first - n * 4, y), xz(s.second - n * 4, y), xz(n), EY * (y > 0 ? 1.f : -1.f), 8, .9f, .12f); for (float t : {5.f, 13.f, 21.f}) { studs(k, xz(p + d * t, y + (y > 0 ? .9f : -.9f)), xz(p + d * t, y + (y > 0 ? .9f : -.9f)), 1, EY * (y > 0 ? 1.f : -1.f), 1.6f, 7); stud(k, xz(q - d * t, y + (y > 0 ? .9f : -.9f)), EY * (y > 0 ? 1.f : -1.f), 1.6f, 7); } };
    cross_(a, b, .6f, true); cross_({26, H - 26}, {L - 26, 22}, .6f, false); { auto h = k.into(axes(V(0, -.6f, 0), EX, EZ, EY)); if (k.level < 2) { k.prism({{L / 2 - 26, H / 2 - 9}, {L / 2 - 10, H / 2 - 22}, {L / 2 + 10, H / 2 - 22}, {L / 2 + 26, H / 2 - 9}, {L / 2 + 26, H / 2 + 9}, {L / 2 + 10, H / 2 + 22}, {L / 2 - 10, H / 2 + 22}, {L / 2 - 26, H / 2 + 9}}, 0, 1.2f, .12f); for (int c = 0; c < 4; c++) { float x = c & 1 ? L : 0, sx = c & 1 ? -1.f : 1.f, z = c & 2 ? H : 0, sz = c & 2 ? -1.f : 1.f; k.prism({{x + sx * 14, z + sz * 4}, {x + sx * 52, z + sz * 4}, {x + sx * 60, z + sz * 34}, {x + sx * 38, z + sz * 54}, {x + sx * 14, z + sz * 54}}, 0, 1.2f, .12f); if (k.fine()) for (float q : {10.f, 24.f, 38.f, 50.f}) for (float s : {-.01f, 1.21f}) stud(k, V(x + sx * 18, z + sz * q, s), EZ * (s > 0 ? 1.f : -1.f), 1.6f, 7); } }
    if (k.fine()) for (float x : {-18.f, 18.f}) for (float z : {-13.f, 13.f}) stud(k, V(L / 2 + x * .8f, H / 2 + z, 1.2f), EZ, 1.6f, 7); }
    auto up = k.into(axes(V(0, 0, 0), EX, EZ, -EY)); for (float s : {-1.f, 1.f}) { auto g = k.into(axes(V(15, H - 9, s * 7 - .6f), EZ * s, EY, EX)); k.prism(k.level == 2 ? rect(5, 14) : channel(14, 5, .7f), 0, L - 30, .12f, {}, 0); }
    if (k.level < 2) for (int i = 0; i < 14; i++) { float x = 40 + i * 52; bool f = i % 2; strap(k, V(x, H - 16 + .4f, f ? 7.f : -7.f), V(x + 46, H - 16 + .4f, f ? -7.f : 7.f), -EY, 5, .7f); }
}

int main(int argc, char** argv) {
    Bench make_(argc, argv);
    make_("s_column", [](Kit& k) { column(k, 1600, true, 3); }, "nave column, x towards the nave, crane bracket at 1290, truss seat at 1600", {{{V(560, -420, 170), V(0, 0, 130), 50}, 900, 900, true, V(120, -110, 0)}, {{V(150, -120, 120), V(10, 0, 55), 60}, 900, 900, false}, {{V(420, -300, 1330), V(40, 0, 1270), 50}, 900, 700, false}, {{V(700, -600, 170), V(0, 0, 900), 95}, 700, 1100, false}});
    make_("s_column_b", [](Kit& k) { column(k, 1600, true, 6); }, "nave column with conduit and switch box", {{{V(-120, 330, 165), V(0, 0, 120), 60}, 900, 900, true, V(-60, 120, 0)}});
    make_("s_column_wall", [](Kit& k) { column(k, 1250, false, 9); }, "wall column, truss seat at 1250", {{{V(560, -420, 170), V(0, 0, 600), 95}, 700, 1100, true, V(120, -110, 0)}});
    make_("s_truss_nave", truss_nave, "x 0 and 1600 on the column axes, z 0 on the column heads", {{{V(800, -1900, 100), V(800, 0, 220), 52}, 1500, 640, false}, {{V(420, -330, 60), V(60, 0, 40), 60}, 1000, 700, false}, {{V(690, -320, 260), V(620, 0, 270), 60}, 1000, 700, false}, {{V(800, -700, -1400), V(800, 0, 150), 60}, 1000, 700, false}});
    make_("s_truss_aisle", truss_aisle, "x 0 on the nave column, x 3000 on the wall column, z 0 at 1600", {{{V(1500, -3000, -200), V(1500, 0, -130), 58}, 1700, 420, false}, {{V(2500, -420, -180), V(2850, 0, -290), 65}, 1000, 700, false}, {{V(400, -420, -120), V(120, 0, 20), 65}, 1000, 700, false}});
    make_("s_purlin", purlin, "lies on the trusses, y up the slope", {{{V(-120, -140, 60), V(60, 0, 5), 55}, 900, 500, false}});
    make_("s_roof", [](Kit& k) { roof(k, false); }, "800 along the hall, 200 up the slope, z 0 on the purlins", {{{V(-160, -260, 260), V(380, 100, 0), 60}, 1100, 600, false}, {{V(300, -120, -180), V(420, 100, 0), 80}, 1000, 600, false}});
    make_("s_roof_b", [](Kit& k) { roof(k, true); }, "the same with rust holes, half a sheet gone, one hanging", {{{V(-160, -260, 260), V(380, 100, 0), 60}, 1100, 600, false}, {{V(420, -260, -330), V(420, 100, 0), 90}, 1000, 700, false}});
    make_("s_ridge", ridge, "z 0 on the apex of the trusses, x along the hall", {{{V(-300, -700, 420), V(380, 0, -40), 62}, 1200, 700, false}, {{V(400, -260, -520), V(400, 0, -20), 95}, 1200, 800, false}});
    make_("s_girt", girt, "wall rail, 800 between columns, y into the hall", {{{V(-120, 200, 60), V(80, 0, 0), 55}, 900, 500, false}});
    make_("s_brace", brace, "crossed bracing between two columns, x along the wall", {{{V(400, -900, 170), V(400, 0, 290), 60}, 1100, 800, true, V(250, -60, 0)}, {{V(60, -160, 60), V(30, 0, 30), 60}, 800, 600, false}});
}
