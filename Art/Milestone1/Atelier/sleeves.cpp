// The courier's own arms, cut from the finished suit for the first-person view.
#include "atelier.h"
#include "wear.inl"
#include "grip.inl"
int main() {
    for (int l = 0; l < 3; l++) {
        Model M, S; vector<string> b; string O = "Saved/Atelier/"; if (!load_model(O + "courier_" + char('0' + l) + ".mdl", M, b)) return 1;
        vector<char> is(b.size()); for (size_t i = 0; i < b.size(); i++) for (const char* k : {"upperarm", "lowerarm", "hand", "wrist", "thumb", "index", "middle", "ring", "pinky"}) if (b[i].find(k) == 0) is[i] = 1;
        vector<int> to(M.v.size(), -1); auto arm = [&](int v) { float w = 0; for (int k = 0; k < 4; k++) if (is[M.v[v].b[k]]) w += M.v[v].w[k]; return w > .93f && std::fabs(M.v[v].p.x) > 22; };
        for (auto t : M.t) { if (!arm(t[0]) || !arm(t[1]) || !arm(t[2])) continue; for (int k = 0; k < 3; k++) { int c = t[k]; if (to[c] < 0) { to[c] = int(S.v.size()); S.v.push_back(M.v[c]); } t[k] = to[c]; } S.t.push_back(t); }
        FILE* f = fopen((O + "sleeves_" + char('0' + l) + ".mdl").c_str(), "wb"); FILE* g = fopen((O + "courier_" + char('0' + l) + ".mdl").c_str(), "rb"); int h[4]; fread(h, 4, 4, g); fclose(g); h[1] = int(S.v.size()); h[2] = int(S.t.size()); fwrite(h, 4, 4, f); for (auto& n : b) { char s[32] = {}; strncpy(s, n.c_str(), 31); fwrite(s, 1, 32, f); }
        for (auto& x : S.v) { fwrite(&x.p, 4, 3, f); fwrite(&x.n, 4, 3, f); fwrite(x.c, 4, 4, f); fwrite(x.b, 4, 4, f); fwrite(x.w, 4, 4, f); } fwrite(S.t.data(), 16, S.t.size(), f); fclose(f); printf("sleeves %d: %zu verts %zu tris\n", l, S.v.size(), S.t.size());
    } return 0;
}
