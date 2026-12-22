// The Vielle's game files: meshes at three levels and one set of maps, made by the Forge.
//   ./forge.sh vielle_forge size=4096        writes Saved/Forge/vielle
// Shapes come from vielle_form.inl. The Forge is tuned for things the size of a gun, so it gets the machine at a quarter of its
// size; the meshes and the numbers in info.json are brought back to full size at the end.
#include "forge.inl"
#include "vielle_pose.inl"
using namespace forge;
#include "vielle_skin.inl"
#include "vielle_form.inl"

// What the third level does without: things under five centimetres that nobody sees from thirty metres. The filament stays in it.
static const std::map<int, string> NEAR = {{HEAD, " socket pins hinge "}, {BOX, " tail drive rose irons hinge "}, {RUMP, " wisp curl saddles barrel comb irons hinge "}, {LID, " fittings "}, {CRANK, " pin "}, {PEG, " coil "}, {ARMUPPER, " strap "}, {ARMLOWER, " wrist "}, {ARMHAND, " pins cuff "}, {PALM, " pins cuff "}, {THIGH, " tuner knee "}, {SHIN, " grip frog "}, {SPIKE, " collar "}};
struct Fmd { vector<array<float, 16>> v; vector<array<int, 4>> t; int slots = 1;
    bool load(const string& path) { FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; int h[4]; fread(h, 4, 4, f); v.resize(h[1]); t.resize(h[2]); slots = h[3]; fread(v.data(), 64, v.size(), f); fread(t.data(), 16, t.size(), f); fclose(f); return true; }
    void save(const string& path) const { FILE* f = fopen(path.c_str(), "wb"); int h[4] = {0x32544C46, int(v.size()), int(t.size()), slots}; fwrite(h, 4, 4, f); fwrite(v.data(), 64, v.size(), f); fwrite(t.data(), 16, t.size(), f); fclose(f); }
    int piece(int i) const { return int(v[t[i][0]][14] * 256); }
    void take(const Fmd& o, const function<bool(int)>& want) { std::map<int, int> id; for (size_t i = 0; i < o.t.size(); i++) if (want(o.piece(int(i)))) { array<int, 4> q = o.t[i]; for (int k = 0; k < 3; k++) { auto it = id.emplace(q[k], int(v.size())); if (it.second) v.push_back(o.v[q[k]]); q[k] = it.first->second; } t.push_back(q); } } };
static void finish(const Forge& f) {  // back to full size, and the third level cleaned out
    for (int p = 0; p < PARTS; p++) { Fmd m[3]; string at = f.out + "/" + PART[p] + "_"; bool ok = true; for (int l = 0; l < 3; l++) ok &= m[l].load(at + std::to_string(l) + ".fmd"); if (!ok) continue; auto name = [&](int i) { return f.pieces[i].name; };
        Fmd low; auto n = NEAR.find(p); low.take(m[2], [&](int i) { return n == NEAR.end() || n->second.find(" " + name(i) + " ") == string::npos; }); if (p == HEAD) low.take(m[1], [&](int i) { return name(i) == "lamp"; }); m[2] = std::move(low);
        for (int l = 0; l < 3; l++) { for (auto& a : m[l].v) for (int k = 0; k < 3; k++) a[k] *= UNIT; m[l].save(at + std::to_string(l) + ".fmd"); } }
}
static void table(const string& dir) {  // what a whole machine costs on screen
    int copies[PARTS]; for (int& c : copies) c = 0; Stance s = reaching(); for (auto& p : stand(s)) copies[p.part]++; copies[PALM] = 0; copies[ARMHAND] = 2; int all[3] = {}; printf("%-10s copies   level 0   level 1   level 2\n", "part");
    for (int p = 0; p < PARTS; p++) { int t[3] = {}; for (int l = 0; l < 3; l++) if (FILE* f = fopen((dir + "/" + PART[p] + "_" + std::to_string(l) + ".fmd").c_str(), "rb")) { int h[4]; fread(h, 4, 4, f); fclose(f); t[l] = h[2]; all[l] += h[2] * copies[p]; } printf("%-10s %6d %9d %9d %9d\n", PART[p], copies[p], t[0], t[1], t[2]); } printf("whole machine on screen: %d / %d / %d triangles\n", all[0], all[1], all[2]);
}
static int count(Forge& f) {  // cuts every piece and lists what it costs, without laying out the map
    if (!f.shape()) return 3; vector<array<int, 3>> l; int all = 0, sum = 0; for (int i = 0; i < int(f.pieces.size()); i++) { Hull h; uint64_t k; FILE* o = fopen(f.file_of(i).c_str(), "rb"); if (!o) continue; fread(&k, 8, 1, o); get(o, h); fclose(o); int c = 0; for (int q : h.chart) c = max(c, q + 1); l.push_back({c, int(h.t.size()), i}); all += int(h.t.size()); sum += c; }
    std::sort(l.rbegin(), l.rend()); for (auto& a : l) printf("%-9s %-9s %5d charts %6d triangles\n", f.parts[f.pieces[a[2]].part].name.c_str(), f.pieces[a[2]].name.c_str(), a[0], a[1]); printf("all %d charts %d triangles (%.1fs)\n", sum, all, f.clock()); return 0;
}
int main(int argc, char** argv) {
    form(); Forge f("vielle", argc, argv); f.budget[0] = 38400; f.budget[1] = 11400; f.budget[2] = 4000; int id[PARTS]; for (int p = 0; p < PARTS; p++) id[p] = f.part(PART[p]);
    for (auto& s : shapes) { Twice g = s.f; auto& q = f.add(id[s.part], s.name, s.lo / UNIT, s.hi / UNIT, s.cell / UNIT, [g](V p) { return g(p * UNIT, false) / UNIT; }); q.detail([g](V p) { return g(p * UNIT, true) / UNIT; }).paint(s.coat).dense(s.px).loose(s.err / UNIT); if (s.spine.size()) { vector<V> c = s.spine; for (auto& v : c) v = v / UNIT; q.tube(c, s.cut); } }
    for (auto& p : f.parts) p.seats.clear(); for (auto& p : stand(listening())) { Pose q = p.f; q.t = q.t / UNIT; for (int k = 0; k < 3; k++) q.m[k] = q.m[k] * p.grow[k]; f.parts[p.part].seats.push_back(q); }  // photographed while it listens
    auto shot = [&](const char* n, V eye, V at, float wide, int w = 1500, int h = 1000) { f.shots.push_back({n, eye / UNIT, at / UNIT, wide, false, w, h, 40}); };
    shot("ahead", V(430, 210, 150), V(0, 0, 108), 32); shot("behind", V(-380, 330, 175), V(-20, 0, 95), 32); shot("face", V(175, 75, 205), V(80, 30, 188), 26, 1200, 1000); shot("flank", V(60, 330, 130), V(0, 0, 105), 40); shot("torn", V(260, 160, 118), V(45, 5, 96), 24);
    f.note("mesh_scale", 1.f); f.note_raw("space", "\"every part about its own joint, full size in centimetres\""); if (f.said("count")) return count(f); int r = f.run(); bool meshes = f.said("mesh") || !(f.said("bake") || f.said("paint") || f.said("look")); if (!r && meshes) finish(f); if (f.said("levels")) { std::map<int, array<int, 3>> w; for (int l = 0; l < 3; l++) for (int q : f.lod[l].piece) w[q][l]++; for (auto& k : w) printf("%-9s %-9s %6d %6d %6d\n", f.parts[f.pieces[k.first].part].name.c_str(), f.pieces[k.first].name.c_str(), k.second[0], k.second[1], k.second[2]); } if (f.said("folds")) { const Hull& h = f.lod[0]; std::map<int, array<float, 4>> w; for (size_t i = 0; i < h.t.size(); i++) { auto& a = h.uv[h.tu[i][0]]; auto& b = h.uv[h.tu[i][1]]; auto& c = h.uv[h.tu[i][2]]; double q = (double(b[0] - a[0]) * (c[1] - a[1]) - double(b[1] - a[1]) * (c[0] - a[0])) * 8388608.; if (q < -.3) { V p = h.p[h.t[i][0]] * UNIT; auto& e = w[h.piece[i]]; e[0]++; e[1] = p.x; e[2] = p.y; e[3] = p.z; } } for (auto& k : w) printf("folded %-9s %-9s %3.0f near %.1f %.1f %.1f\n", f.parts[f.pieces[k.first].part].name.c_str(), f.pieces[k.first].name.c_str(), k.second[0], k.second[1], k.second[2], k.second[3]); } if (!r) table(f.out); return r;
}
