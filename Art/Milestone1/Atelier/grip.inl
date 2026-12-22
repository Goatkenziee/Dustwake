// The courier standing in a real animation frame with both wrists solved onto a gun, step for step as UTransitMesh does it in the game.
// Gun space: x along the barrel, y to the right, z up, centimetres, origin at the receiver. The mannequin's own space has +X left, +Y forward.
struct Rig {
    vector<string> name; vector<Pose> f;
    bool load(const string& path) {
        FILE* h = fopen(path.c_str(), "rb"); if (!h) { printf("missing %s\n", path.c_str()); return false; } int k[2]; fread(k, 4, 2, h); name.resize(k[1]); f.resize(k[1]);
        for (int i = 0; i < k[1]; i++) { char n[33] = {}; float q[7]; fread(n, 1, 32, h); fread(q, 4, 7, h); name[i] = n; float X = q[0], Y = q[1], Z = q[2], W = q[3]; f[i].m[0] = {1 - 2 * (Y * Y + Z * Z), 2 * (X * Y + W * Z), 2 * (X * Z - W * Y)}; f[i].m[1] = {2 * (X * Y - W * Z), 1 - 2 * (X * X + Z * Z), 2 * (Y * Z + W * X)}; f[i].m[2] = {2 * (X * Z + W * Y), 2 * (Y * Z - W * X), 1 - 2 * (X * X + Y * Y)}; f[i].t = {q[4], q[5], q[6]}; }
        fclose(h); return true;
    }
    int id(const string& n) const { for (size_t i = 0; i < name.size(); i++) if (name[i] == n) return int(i); return -1; }
    V at(const string& n) const { int i = id(n); return i < 0 ? V() : f[i].t; }
};
inline V fromActor(V a) { return V(-a.y, a.x, a.z); }
inline float sqr2(float x) { return x * x; }
struct Turn { V m[3]; V operator()(V v) const { return m[0] * v.x + m[1] * v.y + m[2] * v.z; } };
inline Turn between(V a, V b) { V k = cross(a, b); float c = dot(a, b), s = 1 / (1 + c + 1e-6f); Turn t; V e[3] = {V(1, 0, 0), V(0, 1, 0), V(0, 0, 1)}; for (int i = 0; i < 3; i++) t.m[i] = e[i] * c + cross(k, e[i]) + k * (dot(k, e[i]) * s); return t; }
inline bool starts(const string& s, const char* p) { return s.rfind(p, 0) == 0; }
inline int arm(const string& n, int side) {  // 0 none, 1 upper, 2 lower, 3 hand
    if (n.size() < 3 || n.substr(n.size() - 2) != (side ? "_l" : "_r")) return 0; if (starts(n, "upperarm")) return 1; if (starts(n, "lowerarm")) return 2;
    for (const char* k : {"hand", "thumb", "index", "middle", "ring", "pinky", "wrist", "weapon"}) if (starts(n, k)) return 3; return 0;
}
inline Pose hold(Rig& r, V right, V left, V offset = V(22.24f, 18.8f, 22.5f), float pitch = -1.45f, float yaw = -2) {
    float P = pitch * PI / 180, Y = yaw * PI / 180; Pose g; g.m[0] = fromActor(V(std::cos(P) * std::cos(Y), std::cos(P) * std::sin(Y), std::sin(P))); g.m[1] = fromActor(V(-std::sin(Y), std::cos(Y), 0)); g.m[2] = fromActor(V(-std::sin(P) * std::cos(Y), -std::sin(P) * std::sin(Y), std::cos(P))); g.t = r.at("spine_04") + fromActor(offset);
    const char* s[2] = {"_r", "_l"}; V grip[2] = {right, left};
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < 2; k++) { V A = r.at(string("upperarm") + s[k]), B = r.at(string("lowerarm") + s[k]), C = r.at(string("hand") + s[k]); float reach = len(A - B) + len(B - C) - .56f; V d = g.out(grip[k]) - A; float L = len(d), ex = L - reach, soft = pass ? 0 : 2.7f; if (ex <= -soft) continue; g.t = g.t - d * ((ex >= soft ? ex : sqr2(ex + soft) / (4 * soft)) / L); }
    for (int k = 0; k < 2; k++) {
        V A = r.at(string("upperarm") + s[k]), B = r.at(string("lowerarm") + s[k]), C = r.at(string("hand") + s[k]), goal = g.out(grip[k]); float U = len(A - B), L = len(B - C); V ax = unit(goal - A); float D_ = clampf(len(goal - A), std::fabs(U - L) + .2f, U + L - .15f), al = (U * U + D_ * D_ - L * L) / (2 * D_);
        V pole = fromActor(V(-.28f, k ? -.63f : .38f, -1)), bend = unit(pole - ax * dot(ax, pole)), E = A + ax * al + bend * std::sqrt(max(0.f, U * U - al * al)), W = A + ax * D_; Turn up = between(unit(B - A), unit(E - A)), fo = between(unit(C - B), unit(W - E));
        for (size_t i = 0; i < r.f.size(); i++) { int a = arm(r.name[i], k); if (!a) continue; Pose& q = r.f[i]; q.t = a == 3 ? W + fo(q.t - C) : a == 2 ? E + fo(q.t - B) : A + up(q.t - A); for (V& m : q.m) m = a == 1 ? up(m) : fo(m); }
    }
    return g;
}
inline bool load_model(const string& path, Model& M, vector<string>& bones) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) { printf("missing %s\n", path.c_str()); return false; } int h[4]; fread(h, 4, 4, f); bones.resize(h[3]); for (auto& b : bones) { char n[33] = {}; fread(n, 1, 32, f); b = n; } M.v.resize(h[1]); M.t.resize(h[2]);
    for (auto& x : M.v) { fread(&x.p, 4, 3, f); fread(&x.n, 4, 3, f); fread(x.c, 4, 4, f); fread(x.b, 4, 4, f); fread(x.w, 4, 4, f); } fread(M.t.data(), 16, M.t.size(), f); fclose(f); return true;
}
inline void bend(Model& M, const vector<string>& bones, const Rig& rest, const Rig& pose) {
    vector<int> a, b; for (auto& n : bones) { a.push_back(rest.id(n)); b.push_back(pose.id(n)); }
#pragma omp parallel for
    for (int i = 0; i < int(M.v.size()); i++) { Vert& x = M.v[i]; V p, n; for (int k = 0; k < 4; k++) if (x.w[k] > 0 && a[x.b[k]] >= 0 && b[x.b[k]] >= 0) { const Pose &R = rest.f[a[x.b[k]]], &Q = pose.f[b[x.b[k]]]; p += Q.out(R.in(x.p)) * x.w[k]; V l(dot(x.n, R.m[0]), dot(x.n, R.m[1]), dot(x.n, R.m[2])); n += (Q.m[0] * l.x + Q.m[1] * l.y + Q.m[2] * l.z) * x.w[k]; } x.p = p; x.n = unit(n); }
}
inline void join(Model& M, const Model& s, const Pose& f) { int b = int(M.v.size()); for (auto x : s.v) { x.p = f.out(x.p); x.n = f.dir(x.n); M.v.push_back(x); } for (auto t : s.t) M.t.push_back({t[0] + b, t[1] + b, t[2] + b, t[3]}); }
// How the game carries a gun now: it hangs from the right hand exactly as in the aiming animation, and the left hand is solved onto the fore-end.
static const V WRIST_R(-8.2f, 1.6f, -3.2f), WRIST_L(28, -6.3f, 1.0f);
inline void limb(Rig& r, int k, V goal, const V rot[3]) {
    const char* s = k ? "_l" : "_r"; V A = r.at(string("upperarm") + s), B = r.at(string("lowerarm") + s), C = r.at(string("hand") + s); float U = len(A - B), L = len(B - C); V ax = unit(goal - A); float D_ = clampf(len(goal - A), std::fabs(U - L) + .2f, U + L - .15f), al = (U * U + D_ * D_ - L * L) / (2 * D_);
    V pole = B - A, bend = unit(pole - ax * dot(ax, pole)), E = A + ax * al + bend * std::sqrt(max(0.f, U * U - al * al)), W = A + ax * D_; Turn up = between(unit(B - A), unit(E - A)), fo = between(unit(C - B), unit(W - E)); int h = r.id(string("hand") + s); Pose was = r.f[h];
    for (size_t i = 0; i < r.f.size(); i++) { int a = arm(r.name[i], k); if (!a) continue; Pose& q = r.f[i]; if (a == 3) { V l = was.in(q.t), m[3]; for (int j = 0; j < 3; j++) m[j] = V(dot(q.m[j], was.m[0]), dot(q.m[j], was.m[1]), dot(q.m[j], was.m[2])); q.t = W + rot[0] * l.x + rot[1] * l.y + rot[2] * l.z; for (int j = 0; j < 3; j++) q.m[j] = rot[0] * m[j].x + rot[1] * m[j].y + rot[2] * m[j].z; } else { q.t = a == 2 ? E + fo(q.t - B) : A + up(q.t - A); for (V& m : q.m) m = a == 1 ? up(m) : fo(m); } }
}
inline Pose carry(Rig& r, V left = WRIST_L, V lift = V(0, 0, 0)) {
    Pose g; g.m[0] = V(0, 1, 0); g.m[1] = V(-1, 0, 0); g.m[2] = V(0, 0, 1); g.t = r.at("hand_r") + fromActor(V(8.2f, -1.6f, 3.2f) + lift); V R[3], L[3]; Pose a = r.f[r.id("hand_r")], b = r.f[r.id("hand_l")]; for (int k = 0; k < 3; k++) R[k] = a.m[k], L[k] = b.m[k]; limb(r, 0, g.out(WRIST_R), R); limb(r, 1, g.out(left), L); return g;
}
