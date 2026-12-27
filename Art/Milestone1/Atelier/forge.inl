// Forge: turns sculpted distance fields into a finished game asset: clean meshes at three levels, one unwrap, one 4K texture
// set, and pictures of the result. How to use it: FORGE.md. The steps live in forge_mesh, forge_wrap, forge_bake, forge_paint
// and forge_look; this file keeps the parts together and runs the steps.
#pragma once
#include "atelier.h"
#include <deque>
#include <memory>
#include <sys/stat.h>
#include "../../host.h"
#include "xatlas.h"
#include "mikktspace.h"
#undef FAR  // Windows says FAR means far, and atelier.h has taken that word back: zlib brings its own
#include "zlib.h"
namespace forge {
#include "forge_mesh.inl"
#include "forge_wrap.inl"
#include "forge_bake.inl"
#include "forge_paint.inl"
#include "forge_kit.inl"

struct Part { string name; Pose joint; vector<Pose> seats; V axis = V(1, 0, 0); float travel = 0, angle = 0; vector<Pose> shown; };  // seats: where the game puts it (one pose, or one per copy). shown: where the pictures put it, if elsewhere
struct Piece {
    string name; int part = 0, slot = 0, lone = 0; V lo, hi, cut = V(0, 0, -1); float cell = .03f, err = .0035f, px = 1; bool solid = true, round = false; Fn base, fine; Coat coat; vector<V> spine; V flat;
    Piece& detail(Fn f) { fine = std::move(f); return *this; }                         // what only the bake sees
    Piece& paint(Coat c) { coat = std::move(c); return *this; }
    Piece& tube(vector<V> line, V hidden = V(0, 0, -1)) { spine = std::move(line); cut = hidden; return *this; }  // unroll it around this line, seam on the hidden side
    Piece& turned(V a, V b, V hidden = V(0, 0, -1), V shave = V()) { spine = {a, b}; cut = hidden; round = true; flat = shave; return *this; }  // a round part: exact rings around a-b. shave: the side on which the field has a flat
    Piece& apart(int group) { lone = group; return *this; }                            // made in a place and a pose of its own (Forge::bend brings it to the others): only its own group throws shadows on it
    Piece& dense(float k) { px = k; return *this; }                                    // more or fewer texels than its neighbours
    Piece& loose(float e) { err = e; return *this; }                                   // how far the game mesh may leave the field, cm
    Piece& glass() { slot = 1; solid = false; return *this; }
    function<void(Hull&)> made; uint64_t salt = 0;                                     // a piece that brings its own mesh and its own flat pattern (sewn cloth), instead of being cut out of the field
    Piece& sewn(function<void(Hull&)> f, uint64_t s) { made = std::move(f); salt = s; return *this; }
};
template <class T> void put(FILE* f, const vector<T>& v) { uint64_t n = v.size(); fwrite(&n, 8, 1, f); fwrite(v.data(), sizeof(T), v.size(), f); }
template <class T> bool get(FILE* f, vector<T>& v) { uint64_t n = 0; if (fread(&n, 8, 1, f) != 1 || n > 400000000) return false; v.resize(size_t(n)); return fread(v.data(), sizeof(T), size_t(n), f) == n; }
inline void put(FILE* f, const Hull& h) { put(f, h.p); put(f, h.t); put(f, h.n); put(f, h.tn); put(f, h.uv); put(f, h.tu); put(f, h.piece); put(f, h.chart); put(f, h.tan); }
inline bool get(FILE* f, Hull& h) { return get(f, h.p) && get(f, h.t) && get(f, h.n) && get(f, h.tn) && get(f, h.uv) && get(f, h.tu) && get(f, h.piece) && get(f, h.chart) && get(f, h.tan); }

// An 8 bit RGB picture, written as PNG row by row.
inline bool save_png(const string& path, const uint8_t* px, int w, int h, int level = 4) {
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; auto be = [](uint8_t* o, uint32_t v) { o[0] = v >> 24; o[1] = v >> 16; o[2] = v >> 8; o[3] = uint8_t(v); };
    auto chunk = [&](const char* tag, const uint8_t* d, uint32_t n) { uint8_t b[8]; be(b, n); memcpy(b + 4, tag, 4); fwrite(b, 1, 8, f); if (n) fwrite(d, 1, n, f); uint32_t c = crc32(crc32(0, b + 4, 4), d, n); be(b, c); fwrite(b, 1, 4, f); };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); uint8_t head[13] = {}; be(head, w); be(head + 4, h); head[8] = 8; head[9] = 2; chunk("IHDR", head, 13); z_stream z = {}; deflateInit(&z, level); vector<uint8_t> out(1 << 18), row(w * 3 + 1); z.next_out = out.data(); z.avail_out = uint32_t(out.size());
    for (int y = 0; y <= h; y++) {
        if (y < h) { const uint8_t *a = px + size_t(y) * w * 3, *u = y ? a - w * 3 : nullptr; row[0] = 4; for (int i = 0; i < w * 3; i++) { int l = i > 2 ? a[i - 3] : 0, up = u ? u[i] : 0, c = u && i > 2 ? u[i - 3] : 0, p = l + up - c, x = std::abs(p - l), v = std::abs(p - up), q = std::abs(p - c); row[i + 1] = uint8_t(a[i] - (x <= v && x <= q ? l : v <= q ? up : c)); } z.next_in = row.data(); z.avail_in = w * 3 + 1; }
        while (true) { int r = deflate(&z, y < h ? Z_NO_FLUSH : Z_FINISH); if (z.avail_out == 0 || r == Z_STREAM_END) { chunk("IDAT", out.data(), uint32_t(out.size() - z.avail_out)); z.next_out = out.data(); z.avail_out = uint32_t(out.size()); } if (r == Z_STREAM_END || (y < h && !z.avail_in)) break; }
    }
    deflateEnd(&z); chunk("IEND", nullptr, 0); fclose(f); return true;
}
// Fills the empty ground between charts with what lies next to it, so that nothing bleeds at any mip level.
inline void flood(vector<uint8_t>& px, const vector<uint8_t>& on, int W) {
    struct L { int w; vector<float> c; vector<float> a; }; vector<L> l; int w = W / 2; L q; q.w = w; q.c.assign(size_t(w) * w * 3, 0); q.a.assign(size_t(w) * w, 0);
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) if (on[size_t(y) * W + x]) { size_t o = size_t(y / 2) * w + x / 2; for (int k = 0; k < 3; k++) q.c[o * 3 + k] += px[(size_t(y) * W + x) * 3 + k]; q.a[o] += 1; } l.push_back(std::move(q));
    while (l.back().w > 1) { L& p = l.back(); int m = p.w / 2; L n; n.w = m; n.c.assign(size_t(m) * m * 3, 0); n.a.assign(size_t(m) * m, 0); for (int y = 0; y < p.w; y++) for (int x = 0; x < p.w; x++) { size_t i = size_t(y) * p.w + x, o = size_t(y / 2) * m + x / 2; if (p.a[i] <= 0) continue; for (int k = 0; k < 3; k++) n.c[o * 3 + k] += p.c[i * 3 + k] / p.a[i]; n.a[o] += 1; } l.push_back(std::move(n)); }
    for (int i = int(l.size()) - 1; i >= 0; i--) { L& p = l[i]; for (int y = 0; y < p.w; y++) for (int x = 0; x < p.w; x++) { size_t c = size_t(y) * p.w + x; if (p.a[c] > 0) { for (int k = 0; k < 3; k++) p.c[c * 3 + k] /= p.a[c]; } else if (i + 1 < int(l.size())) for (int k = 0; k < 3; k++) p.c[c * 3 + k] = l[i + 1].c[(size_t(y / 2) * l[i + 1].w + x / 2) * 3 + k]; } }
#pragma omp parallel for schedule(static, 64)
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) { size_t c = size_t(y) * W + x; if (on[c]) continue; int s[3] = {}, n = 0; for (int r = 1; r < 9 && !n; r++) for (int k = 0; k < 8 * r; k++) { int d = k % (2 * r), e = k / (2 * r), X = x + (e == 0 ? d - r : e == 1 ? r : e == 2 ? r - d : -r), Y = y + (e == 0 ? -r : e == 1 ? d - r : e == 2 ? r : r - d); if (X < 0 || Y < 0 || X >= W || Y >= W || on[size_t(Y) * W + X] != 1) continue; for (int j = 0; j < 3; j++) s[j] += px[(size_t(Y) * W + X) * 3 + j]; n++; }
        for (int k = 0; k < 3; k++) px[c * 3 + k] = n ? uint8_t(s[k] / n) : uint8_t(l[0].c[(size_t(y / 2) * l[0].w + x / 2) * 3 + k]); }
}
inline uint8_t srgb(float v, float shake = .5f) { v = sat(v); v = v < .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f; return uint8_t(clampf(v * 255 + shake, 0, 255)); }

// Where a point of something soft goes, and what it hangs on: up to four bones.
struct Bent { V x = V(1, 0, 0), y = V(0, 1, 0), z = V(0, 0, 1), t; int b[4] = {}; float w[4] = {1, 0, 0, 0}; V at(V p) const { return x * p.x + y * p.y + z * p.z + t; } V dir(V p) const { return x * p.x + y * p.y + z * p.z; } };
struct Maps { int W = 0; vector<uint8_t> bc, n, orm, e; };  // colour (sRGB), normal (green down), occlusion-roughness-metal, heat-glow-mask
#include "forge_look.inl"

struct Forge {
    string name, out, tmp; int size = 0; double t0 = omp_get_wtime(), limit = 50; vector<string> words; std::deque<Part> parts; std::deque<Piece> pieces; int budget[3] = {70000, 18000, 5000}; vector<V> eyes; float near_eye = 26; vector<string> notes; vector<Shot> shots; function<bool(Room&)> guests;
    // Gloves and cloth are made in whatever pose suits them. bend: from there to the pose of rest, with the bones; parts in `soft` are written a second time that way
    // (.fms). stand: from there to the pose of the pictures.
    function<Bent(int piece, V p)> bend, stand; vector<string> bones; std::map<int, bool> soft;
    Hull lod[3]; float density = 40; float clearance = .11f; bool more = false;

    Forge(const string& n, int argc, char** argv) : name(n) {
        host::polite(); omp_set_num_threads(3); setvbuf(stdout, nullptr, _IONBF, 0); for (int i = 1; i < argc; i++) { string w = argv[i]; if (w.rfind("size=", 0) == 0) size = atoi(w.c_str() + 5); else words.push_back(w); }
        out = "Saved/Forge/" + name; tmp = out + "/work"; for (string d : {string("Saved/Forge"), out, tmp, out + "/look"}) host::folder(d.c_str());
        if (!size) { size = 1024; bool work = said("bake") || said("paint") || (!said("mesh") && !said("look")); long long best = 0; for (int s : {1024, 2048, 4096}) { struct _stat64 st; if (!work && !_stat64((tmp + "/maps_" + std::to_string(s) + ".bin").c_str(), &st) && st.st_mtime > best) { best = st.st_mtime; size = s; } } }  // pictures show the newest maps
    }
    bool said(const string& w) const { for (auto& x : words) if (x == w) return true; return false; }
    string value(const string& w) const { for (auto& x : words) if (x.rfind(w + "=", 0) == 0) return x.substr(w.size() + 1); return ""; }
    double clock() const { return omp_get_wtime() - t0; }
    int part(const string& n, Pose joint = Pose(), V axis = V(1, 0, 0), float travel = 0, float angle = 0) { Part p; p.name = n; p.joint = joint; p.seats = {joint}; p.axis = axis; p.travel = travel; p.angle = angle; parts.push_back(p); return int(parts.size()) - 1; }
    Piece& add(int part, const string& n, V lo, V hi, float cell, Fn base) { Piece p; p.name = n; p.part = part; p.lo = lo; p.hi = hi; p.cell = cell; V d = hi - lo; p.solid = min(d.x, min(d.y, d.z)) > 1.2f; p.base = p.fine = std::move(base); p.coat = [](const Spot& s, Matter& k) { k = phosphate(s); }; pieces.push_back(std::move(p)); return pieces.back(); }
    V flame = V(.10f, 1, .36f);                                                    // colour of what glows, for the pictures
    void note(const string& key, V v) { char b[160]; snprintf(b, 160, "\"%s\": [%.3f, %.3f, %.3f]", key.c_str(), v.x, v.y, v.z); notes.push_back(b); }
    void note(const string& key, float v) { char b[160]; snprintf(b, 160, "\"%s\": %.3f", key.c_str(), v); notes.push_back(b); }
    void note_raw(const string& key, const string& json) { notes.push_back("\"" + key + "\": " + json); }

    // ---- step 1: every piece from field to unwrapped mesh, remembered on disk until its field changes
    vector<int> neighbours(int i, float gap, bool same) const { vector<int> r; auto& a = pieces[i]; for (int j = 0; j < int(pieces.size()); j++) { auto& b = pieces[j]; if (j == i || b.slot || b.lone != a.lone || (same && b.part != a.part)) continue; V g = mx(mx(a.lo - b.hi, b.lo - a.hi), V(0.f)); if (max(g.x, max(g.y, g.z)) <= gap) r.push_back(j); } return r; }
    uint64_t key(int i) const {
        auto& a = pieces[i]; uint64_t h = 1469598103934665603ull; auto eat = [&](float v) { uint32_t b; memcpy(&b, &v, 4); h = (h ^ b) * 1099511628211ull; }; eat(7); if (a.made) { h = (h ^ a.salt) * 1099511628211ull; return h; } eat(a.cell); eat(float(a.round)); eat(a.flat.x + 2 * a.flat.y + 4 * a.flat.z); eat(a.err); eat(float(a.solid)); eat(clearance); for (auto& v : a.spine) { eat(v.x); eat(v.y); eat(v.z); } if (a.spine.size()) { eat(a.cut.x); eat(a.cut.y); eat(a.cut.z); } vector<int> nb = neighbours(i, 0, true);
        float S = max(8 * a.cell, .12f); int n[3]; for (int k = 0; k < 3; k++) n[k] = int(std::ceil((a.hi[k] - a.lo[k]) / S)); for (int z = 0; z < n[2]; z++) for (int y = 0; y < n[1]; y++) for (int x = 0; x < n[0]; x++) { V p(a.lo.x + (x + .5f) * S, a.lo.y + (y + .5f) * S, a.lo.z + (z + .5f) * S); float d = a.base(p); eat(d); if (std::fabs(d) < S * 1.5f) for (int j : nb) { auto& b = pieces[j]; if (b.solid && p.x > b.lo.x && p.y > b.lo.y && p.z > b.lo.z && p.x < b.hi.x && p.y < b.hi.y && p.z < b.hi.z) eat(min(b.base(p), .3f)); } } return h;
    }
    bool shape_one(int i, uint64_t k, const string& file) {
        auto& a = pieces[i]; vector<int> nb = neighbours(i, 0, true); auto covered = [&](V p) { for (int j : nb) { auto& b = pieces[j]; if (b.solid && p.x > b.lo.x && p.y > b.lo.y && p.z > b.lo.z && p.x < b.hi.x && p.y < b.hi.y && p.z < b.hi.z && b.base(p) < -clearance) return true; } return false; };
        Mesh m; size_t raw = 0, w = 0; bool cutoff = false; Hull h;
        for (int k = 0; k < 3; k++) if (!(a.hi[k] > a.lo[k]) || !(a.hi[k] - a.lo[k] < 1e4f)) { printf("%s: its box is no box: %.1f %.1f %.1f to %.1f %.1f %.1f\n", a.name.c_str(), a.lo.x, a.lo.y, a.lo.z, a.hi.x, a.hi.y, a.hi.z); fflush(stdout); exit(1); }
        if (a.made) { a.made(h); raw = w = h.t.size(); }
        else if (a.round) { m = spin(a.base, a.spine[0], a.spine.back(), a.cut, a.flat, a.lo, a.hi, a.cell * .4f, a.err, covered, raw); w = m.t.size(); int off = 0; for (auto& t : m.t) off += std::fabs(a.base((m.p[t[0]] + m.p[t[1]] + m.p[t[2]]) / 3)) > a.err * 4 + .004f; if (off > int(w) / 20) printf("  NOT ROUND %s: %d of %d faces leave the field\n", a.name.c_str(), off, int(w)); }
        else {
            m = mill(a.base, a.lo, a.hi, a.cell); raw = m.t.size(); V e(a.cell * .6f); for (auto& v : m.p) cutoff |= v.x < a.lo.x + e.x || v.y < a.lo.y + e.y || v.z < a.lo.z + e.z || v.x > a.hi.x - e.x || v.y > a.hi.y - e.y || v.z > a.hi.z - e.z;
            vector<uint8_t> in(m.p.size()); for (size_t v = 0; v < m.p.size(); v++) in[v] = covered(m.p[v]); if (raw && std::all_of(in.begin(), in.end(), [](uint8_t c) { return c; })) for (int j : nb) { auto& b = pieces[j]; size_t by = 0; for (auto& p : m.p) by += b.solid && p.x > b.lo.x && p.y > b.lo.y && p.z > b.lo.z && p.x < b.hi.x && p.y < b.hi.y && p.z < b.hi.z && b.base(p) < -clearance; if (by) printf("  %s lies inside %s (%d of %d points)\n", a.name.c_str(), b.name.c_str(), int(by), int(in.size())); } for (auto& t : m.t) if (!(in[t[0]] && in[t[1]] && in[t[2]])) m.t[w++] = t; m.t.resize(w); m.tidy(); m = slim(m, a.base, a.err, clearance * .45f); unneedle(m);
        }
        if (!raw) { printf("  EMPTY %s\n", a.name.c_str()); return false; } size_t kept = w; if (!w) printf("  hidden %s\n", a.name.c_str());
        if (!a.made) { h.p = m.p; h.t = m.t; } h.piece.assign(h.t.size(), i); if (w) { Edges ed(h.t); shade(h, ed); if (a.made) {} else if (a.spine.size() > 1) roll(h, ed, a.spine, a.cut, 34); else cut_open(h); } int charts = 0; for (int c : h.chart) charts = max(charts, c + 1);
#pragma omp critical(say)
        printf("  %-18s %7d cut, %7d seen, %6d kept, %3d charts%s  %.1fs\n", a.name.c_str(), int(raw), int(kept), int(h.t.size()), charts, cutoff ? "  TOUCHES ITS BOX" : "", clock());
        FILE* f = fopen(file.c_str(), "wb"); fwrite(&k, 8, 1, f); put(f, h); fclose(f); return true;
    }
    string file_of(int i) const { return tmp + "/" + parts[pieces[i].part].name + "_" + pieces[i].name + ".piece"; }
    bool shape() {
        int n = int(pieces.size()); vector<int> todo; vector<uint64_t> keys(n); vector<uint8_t> ok(n);
#pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < n; i++) { keys[i] = key(i); uint64_t k = 0; if (FILE* f = fopen(file_of(i).c_str(), "rb")) { fread(&k, 8, 1, f); fclose(f); } ok[i] = k == keys[i] && !said("fresh"); }
        for (int i = 0; i < n; i++) if (!ok[i]) todo.push_back(i); auto cost = [&](int i) { V d = pieces[i].hi - pieces[i].lo; return (d.x * d.y + d.y * d.z + d.z * d.x) / (pieces[i].cell * pieces[i].cell); }; std::sort(todo.begin(), todo.end(), [&](int a, int b) { return cost(a) > cost(b); }); if (todo.size()) printf("shapes: %d of %d pieces to cut (%.1fs)\n", int(todo.size()), n, clock());
        int left = 0;
#pragma omp parallel for schedule(dynamic, 1) reduction(+ : left)
        for (int q = 0; q < int(todo.size()); q++) { if (clock() > limit) { left++; continue; } shape_one(todo[q], keys[todo[q]], file_of(todo[q])); }
        if (left) { printf("%d pieces left, run again\n", left); more = true; return false; } return true;
    }
    // ---- step 2: one hull, one layout, three levels
    float wish(const Hull& h, int f, float open) const {
        const Piece& a = pieces[h.piece[f]]; float w = a.px; V c = (h.p[h.t[f][0]] + h.p[h.t[f][1]] + h.p[h.t[f][2]]) / 3, n = unit(cross(h.p[h.t[f][2]] - h.p[h.t[f][0]], h.p[h.t[f][1]] - h.p[h.t[f][0]])); if (eyes.size()) { float best = 0; for (auto& e : eyes) { V d = e - c; float l = len(d); best = max(best, clampf(std::sqrt(near_eye / l), .55f, 1.3f) * (dot(d, n) > 0 ? 1.f : .66f)); } w *= best; } return w * (open < .12f ? .6f : 1.f);
    }
    bool join() {
        uint64_t all = 14695981039346656037ull; int n = int(pieces.size()); for (int i = 0; i < n; i++) { uint64_t k = 0; if (FILE* f = fopen(file_of(i).c_str(), "rb")) { fread(&k, 8, 1, f); fclose(f); } all = (all ^ k) * 1099511628211ull; uint32_t b; memcpy(&b, &pieces[i].px, 4); all = (all ^ b ^ uint64_t(pieces[i].slot) << 40) * 1099511628211ull; } for (int b : budget) all = (all ^ uint64_t(b)) * 1099511628211ull; for (auto& e : eyes) for (int k = 0; k < 3; k++) all = (all ^ uint64_t(int64_t(e[k] * 100))) * 1099511628211ull;
        string path = tmp + "/hull.bin"; if (FILE* f = fopen(path.c_str(), "rb")) { uint64_t k = 0; bool ok = fread(&k, 8, 1, f) == 1 && k == all && fread(&density, 4, 1, f) == 1; for (int l = 0; l < 3 && ok; l++) ok = get(f, lod[l]); fclose(f); if (ok && !said("fresh")) return true; }
        vector<Hull> per(parts.size()); for (int i = 0; i < n; i++) { Hull h; uint64_t k; FILE* f = fopen(file_of(i).c_str(), "rb"); if (!f) return false; fread(&k, 8, 1, f); get(f, h); fclose(f); for (int& q : h.piece) q = i; per[pieces[i].part].add(h); }
        Hull& h = lod[0]; h = Hull(); vector<float> open; int unseen = 0;
        for (auto& q : per) {  // what no ray can reach from outside is thrown away
            const vector<V> made_at = q.p; { vector<uint8_t> done(q.p.size()); for (size_t i = 0; i < q.t.size(); i++) if (pieces[q.piece[i]].lone && bend) for (int k : q.t[i]) if (!done[k]) { done[k] = 1; q.p[k] = bend(q.piece[i], q.p[k]).at(q.p[k]); } }      // where it will be worn
            int nt = int(q.t.size()); vector<Tri> hard; vector<int> from; for (int i = 0; i < nt; i++) if (!pieces[q.piece[i]].slot) { hard.push_back(q.t[i]); from.push_back(i); } Rays tree; tree.build(q.p, hard); vector<float> o(nt);
#pragma omp parallel for schedule(dynamic, 256)
            for (int i = 0; i < nt; i++) { V a = q.p[q.t[i][0]], b = q.p[q.t[i][1]], c = q.p[q.t[i][2]], N = unit(cross(c - a, b - a)); int hits = 0, rays = 0; for (int r = 0; r < 96 && (r < 24 || !hits); r++) { float u = Hash(i, r, 1), v = Hash(i, r, 2), s = std::sqrt(u); V O = pieces[q.piece[i]].lone && (r & 1) ? -N : N, p = a * (1 - s) + b * (s * (1 - v)) + c * (s * v) + O * .004f; float far = 1e6f; V way = bowl(O, Hash(i, r, 3), Hash(i, r, 4)); if (pieces[q.piece[i]].made) {      // straightened out, a fold may lie with its outside in: both sides count
                 int j = tree.hit(p, way, far); hits += j < 0 || (far < 5 && q.piece[from[j]] == q.piece[i]); } else hits += tree.hit(p, way, far, nullptr, nullptr, true) < 0; rays++; } o[i] = float(hits) / rays; }      // a fold that only hides itself opens up in another pose
            Edges ed(q.t); for (int pass = 0; pass < 4; pass++) {  // a hidden face beside a seen one gets a longer look, so that no hole is left there
                vector<float> n = o;
#pragma omp parallel for schedule(dynamic, 64)
                for (int i = 0; i < nt; i++) { if (o[i] > 0) continue; int near_ = 0; for (int e = 0; e < 3; e++) { int j = ed.across(q.t[i], e, i); near_ += j >= 0 && o[j] > 0; } if (!near_) continue; if (near_ > 1) { n[i] = .01f; continue; } V a = q.p[q.t[i][0]], b = q.p[q.t[i][1]], c = q.p[q.t[i][2]], N = unit(cross(c - a, b - a)); int hits = 0; for (int r = 0; r < 900 && !hits; r++) { float s = std::sqrt(Hash(i, r, 5)), v = Hash(i, r, 6); V p = a * (1 - s) + b * (s * (1 - v)) + c * (s * v) + N * .004f; float far = 1e6f; hits += tree.hit(p, bowl(N, Hash(i, r, 7), Hash(i, r, 8)), far, nullptr, nullptr, true) < 0; } if (hits) n[i] = .004f; }
                o.swap(n); }
            for (int pass = 0; pass < 9; pass++) {  // cloth: a fold goes on for a bit under what hides it, or its edge would be torn
                vector<float> n = o; for (int i = 0; i < nt; i++) if (o[i] <= 0 && pieces[q.piece[i]].made) for (int e = 0; e < 3; e++) { int j = ed.across(q.t[i], e, i); if (j >= 0 && o[j] > 0) n[i] = .002f; } o.swap(n); }
            Sets isle(nt); vector<float> land(nt); for (int i = 0; i < nt; i++) for (int e = 0; e < 3; e++) { int j = ed.across(q.t[i], e, i); if (j > i && o[i] > 0 && o[j] > 0 && q.chart[j] == q.chart[i]) isle.join(i, j); } for (int i = 0; i < nt; i++) land[isle.root(i)] += .5f * len(cross(q.p[q.t[i][2]] - q.p[q.t[i][0]], q.p[q.t[i][1]] - q.p[q.t[i][0]])) * ramp(0, .05f, o[i]); for (int i = 0; i < nt; i++) if (land[isle.root(i)] < .0012f) o[i] = 0;
            q.p = made_at; Hull k = q; k.t.clear(); k.tn.clear(); k.tu.clear(); k.piece.clear(); k.chart.clear(); for (int i = 0; i < nt; i++) { if (o[i] <= 0) { unseen++; continue; } k.t.push_back(q.t[i]); k.tn.push_back(q.tn[i]); k.tu.push_back(q.tu[i]); k.piece.push_back(q.piece[i]); k.chart.push_back(q.chart[i]); open.push_back(o[i]); } h.add(k); q = Hull();
        }
        split_charts(h); int before = *std::max_element(h.chart.begin(), h.chart.end()) + 1; stitch(h); printf("joined: %d triangles, %d hidden ones dropped, %d charts stitched to %d (%.1fs)\n", int(h.t.size()), unseen, before, *std::max_element(h.chart.begin(), h.chart.end()) + 1, clock()); density = lay_out(h, [&](int f) { return wish(h, f, open[f]); }); printf("  packed (%.1fs)\n", clock());
        if (int(h.t.size()) > budget[0]) { Hull s = thin(h, budget[0], density); Edges e(s.t); shade(s, e); h = std::move(s); } tangents(h);
        for (int l = 1; l < 3; l++) { lod[l] = thin(l == 2 ? without_crumbs(lod[1], 1.3f) : lod[l - 1], budget[l], density); Edges e(lod[l].t); shade(lod[l], e); tangents(lod[l]); } printf("levels: %d / %d / %d triangles (%.1fs)\n", int(lod[0].t.size()), int(lod[1].t.size()), int(lod[2].t.size()), clock());
        check(); FILE* f = fopen(path.c_str(), "wb"); fwrite(&all, 8, 1, f); fwrite(&density, 4, 1, f); for (auto& q : lod) put(f, q); fclose(f); return true;
    }
    static Hull without_crumbs(const Hull& h, float small) {  // screws and clips are not worth a triangle at the far level
        Sets s(h.p.size()); for (auto& t : h.t) { s.join(t[0], t[1]); s.join(t[1], t[2]); } std::unordered_map<int, array<V, 2>> box; for (size_t i = 0; i < h.p.size(); i++) { auto e = box.emplace(s.root(int(i)), array<V, 2>{h.p[i], h.p[i]}); e.first->second[0] = mn(e.first->second[0], h.p[i]); e.first->second[1] = mx(e.first->second[1], h.p[i]); }
        Hull o = h; o.t.clear(); o.tu.clear(); o.piece.clear(); o.chart.clear(); o.tn.clear(); o.tan.clear(); for (size_t i = 0; i < h.t.size(); i++) { auto& b = box[s.root(h.t[i][0])]; if (len(b[1] - b[0]) < small) continue; o.t.push_back(h.t[i]); o.tu.push_back(h.tu[i]); o.piece.push_back(h.piece[i]); o.chart.push_back(h.chart[i]); } return o;
    }
    static void split_charts(Hull& h) {  // dropping hidden faces can leave a chart in several islands; each gets its own place
        Sets s(h.t.size()); std::unordered_map<uint64_t, int> at; for (size_t i = 0; i < h.t.size(); i++) for (int k = 0; k < 3; k++) { auto e = at.emplace(pair(h.tu[i][k], h.tu[i][(k + 1) % 3]), int(i)); if (!e.second) s.join(int(i), e.first->second); } std::unordered_map<int, int> id; for (size_t i = 0; i < h.t.size(); i++) h.chart[i] = id.emplace(s.root(int(i)), int(id.size())).first->second;
        vector<double> turn(id.size()); for (size_t i = 0; i < h.t.size(); i++) { UV a = h.uv[h.tu[i][0]], b = h.uv[h.tu[i][1]], c = h.uv[h.tu[i][2]]; turn[h.chart[i]] += double(b[0] - a[0]) * (c[1] - a[1]) - double(b[1] - a[1]) * (c[0] - a[0]); }
        std::unordered_map<uint64_t, int> own; vector<UV> uv; for (size_t i = 0; i < h.t.size(); i++) for (int& k : h.tu[i]) { auto e = own.emplace(uint64_t(h.chart[i]) << 32 | uint32_t(k), int(uv.size())); if (e.second) uv.push_back({turn[h.chart[i]] < 0 ? -h.uv[k][0] : h.uv[k][0], h.uv[k][1]}); k = e.first->second; } h.uv.swap(uv);
    }
    void check() const {  // folded texture, dead triangles or crooked tangents would show up here
        for (int l = 0; l < 3; l++) { const Hull& h = lod[l]; int fold = 0, dead = 0, bad = 0; for (size_t i = 0; i < h.t.size(); i++) { UV a = h.uv[h.tu[i][0]], b = h.uv[h.tu[i][1]], c = h.uv[h.tu[i][2]]; double s = (double(b[0] - a[0]) * (c[1] - a[1]) - double(b[1] - a[1]) * (c[0] - a[0])) * 8388608.; V A = h.p[h.t[i][0]], n = cross(h.p[h.t[i][2]] - A, h.p[h.t[i][1]] - A); fold += s > .3; dead += len(n) < 1e-8f; for (int k = 0; k < 3; k++) { V N = h.n[h.tn[i][k]], T(h.tan[i][k][0], h.tan[i][k][1], h.tan[i][k][2]); bad += std::fabs(dot(N, T)) > .02f || dot(N, n) < 0; } } printf("  level %d: %d triangles, %d folded, %d dead, %d crooked corners\n", l, int(h.t.size()), fold, dead, bad); }
    }
    void export_meshes() const {
        for (int p = 0; p < int(parts.size()); p++) for (int l = 0; l < 3; l++) {
            const Hull& h = lod[l]; std::map<array<int, 6>, int> id; vector<array<float, 16>> v; vector<array<int, 4>> t; int slots = 1; const Pose& J = parts[p].joint;
            for (size_t i = 0; i < h.t.size(); i++) { const Piece& a = pieces[h.piece[i]]; if (a.part != p) continue; slots = max(slots, a.slot + 1); array<int, 4> q; q[3] = a.slot;
                for (int k = 0; k < 3; k++) { const Q4& T = h.tan[i][k]; array<int, 6> key = {h.t[i][k], h.tn[i][k], h.tu[i][k], int(std::lround(T[0] * 512)) * 4096 + int(std::lround(T[1] * 512)), int(std::lround(T[2] * 512)), T[3] > 0}; auto it = id.emplace(key, int(v.size())); if (it.second) { V P = J.in(h.p[h.t[i][k]]), N = h.n[h.tn[i][k]], n(dot(J.m[0], N), dot(J.m[1], N), dot(J.m[2], N)), g(T[0], T[1], T[2]), w(dot(J.m[0], g), dot(J.m[1], g), dot(J.m[2], g)); UV u = h.uv[h.tu[i][k]]; v.push_back({P.x, P.y, P.z, n.x, n.y, n.z, w.x, w.y, w.z, T[3], u[0], u[1], 1, float(a.slot), (h.piece[i] + .5f) / 256, 1}); } q[k] = it.first->second; } t.push_back(q); }
            string path = out + "/" + parts[p].name + "_" + std::to_string(l) + ".fmd"; FILE* f = fopen(path.c_str(), "wb"); int head[4] = {0x32544C46, int(v.size()), int(t.size()), slots}; fwrite(head, 4, 4, f); fwrite(v.data(), 64, v.size(), f); fwrite(t.data(), 16, t.size(), f); fclose(f); if (!l) printf("  %-10s %6d vertices %6d triangles\n", parts[p].name.c_str(), head[1], head[2]);
        }
    }
    // A mesh for a skeleton: the vertex of the stiff one, then four bones and their shares; in front the names of all bones.
    void export_soft() const {
        for (int p = 0; p < int(parts.size()); p++) if (soft.count(p)) for (int l = 0; l < 3; l++) {
            const Hull& h = lod[l]; std::map<array<int, 6>, int> id; vector<array<float, 24>> v; vector<array<int, 4>> t; int slots = 1; vector<std::pair<bool, Bent>> of(h.p.size());
            for (size_t i = 0; i < h.t.size(); i++) if (pieces[h.piece[i]].part == p) for (int k : h.t[i]) if (!of[k].first) of[k] = {true, bend(h.piece[i], h.p[k])};
            for (size_t i = 0; i < h.t.size(); i++) { const Piece& a = pieces[h.piece[i]]; if (a.part != p) continue; slots = max(slots, a.slot + 1); array<int, 4> q; q[3] = a.slot;
                for (int k = 0; k < 3; k++) { const Q4& T = h.tan[i][k]; array<int, 6> key = {h.t[i][k], h.tn[i][k], h.tu[i][k], int(std::lround(T[0] * 512)) * 4096 + int(std::lround(T[1] * 512)), int(std::lround(T[2] * 512)), T[3] > 0}; auto it = id.emplace(key, int(v.size())); if (it.second) { const Bent& B = of[h.t[i][k]].second; V P = B.at(h.p[h.t[i][k]]), n = unit(B.dir(h.n[h.tn[i][k]])), g = B.dir(V(T[0], T[1], T[2])); g = unit(g - n * dot(g, n)); UV u = h.uv[h.tu[i][k]]; v.push_back({P.x, P.y, P.z, n.x, n.y, n.z, g.x, g.y, g.z, T[3], u[0], u[1], 1, float(a.slot), (h.piece[i] + .5f) / 256, 1, float(B.b[0]), float(B.b[1]), float(B.b[2]), float(B.b[3]), B.w[0], B.w[1], B.w[2], B.w[3]}); } q[k] = it.first->second; } t.push_back(q); }
            string path = out + "/" + parts[p].name + "_" + std::to_string(l) + ".fms"; FILE* f = fopen(path.c_str(), "wb"); int head[5] = {0x33544C46, int(v.size()), int(t.size()), slots, int(bones.size())}; fwrite(head, 4, 5, f); for (auto& n : bones) { char c[32] = {}; strncpy(c, n.c_str(), 31); fwrite(c, 1, 32, f); } fwrite(v.data(), 96, v.size(), f); fwrite(t.data(), 16, t.size(), f); fclose(f); if (!l) printf("  %-10s %6d vertices %6d triangles on %d bones\n", parts[p].name.c_str(), head[1], head[2], head[4]);
        }
    }
    void info() const {
        FILE* f = fopen((out + "/info.json").c_str(), "wb"); auto v3 = [](V v) { char b[96]; snprintf(b, 96, "[%.4f, %.4f, %.4f]", v.x, v.y, v.z); return string(b); }; fprintf(f, "{\n  \"asset\": \"%s\",\n  \"units\": \"centimetres; x forward, y right, z up\",\n  \"texels_per_cm\": %.1f,\n  \"triangles\": [%d, %d, %d],\n  \"slots\": [\"set\", \"glass\"],\n  \"parts\": {\n", name.c_str(), density, int(lod[0].t.size()), int(lod[1].t.size()), int(lod[2].t.size()));
        for (size_t p = 0; p < parts.size(); p++) { auto& a = parts[p]; fprintf(f, "    \"%s\": {\"at\": %s, \"x\": %s, \"y\": %s, \"z\": %s, \"axis\": %s, \"travel\": %.3f, \"angle\": %.2f, \"seats\": [", a.name.c_str(), v3(a.joint.t).c_str(), v3(a.joint.m[0]).c_str(), v3(a.joint.m[1]).c_str(), v3(a.joint.m[2]).c_str(), v3(a.axis).c_str(), a.travel, a.angle); for (size_t s = 0; s < a.seats.size(); s++) fprintf(f, "%s{\"at\": %s, \"x\": %s, \"y\": %s, \"z\": %s}", s ? ", " : "", v3(a.seats[s].t).c_str(), v3(a.seats[s].m[0]).c_str(), v3(a.seats[s].m[1]).c_str(), v3(a.seats[s].m[2]).c_str()); fprintf(f, "]}%s\n", p + 1 < parts.size() ? "," : ""); }
        fprintf(f, "  },\n  \"pieces\": ["); for (size_t i = 0; i < pieces.size(); i++) fprintf(f, "%s\"%s\"", i ? ", " : "", pieces[i].name.c_str()); fprintf(f, "]"); for (auto& n : notes) fprintf(f, ",\n  %s", n.c_str()); fprintf(f, "\n}\n"); fclose(f);
    }
    // ---- step 3: the bake, in strips that survive an interruption
    int progress(const string& what, int set = -1) const { string p = tmp + "/" + what + "_" + std::to_string(size) + ".row"; int r = 0; if (set >= 0) { FILE* f = fopen(p.c_str(), "wb"); fprintf(f, "%d", set); fclose(f); return set; } if (FILE* f = fopen(p.c_str(), "rb")) { fscanf(f, "%d", &r); fclose(f); } return r; }
    string cells() const { return tmp + "/cells_" + std::to_string(size) + ".bin"; }
    bool bake() {
        const Hull& h = lod[0]; int S = size / 4; if (!said("resume") || !progress("bake")) { progress("bake", 0); remove(cells().c_str()); }
        string sky = tmp + "/sky_" + std::to_string(size) + ".bin"; int row = progress("bake");
        if (!row) { std::map<array<int, 2>, int> groups; for (auto& a : pieces) groups.emplace(array<int, 2>{a.part, a.lone}, 0); vector<Rays> tree(groups.size()); vector<const Rays*> of(h.t.size()); int p = -1; for (auto& g : groups) { p++; vector<Tri> t; for (size_t i = 0; i < h.t.size(); i++) if (pieces[h.piece[i]].part == g.first[0] && pieces[h.piece[i]].lone == g.first[1]) { of[i] = &tree[p]; if (!pieces[h.piece[i]].slot) t.push_back(h.t[i]); } tree[p].build(h.p, t); } auto who = [&](int f) { return of[f]; }; vector<uint8_t> a = skylight(h, S, size > 2048 ? 72 : 40, 26, who, who); FILE* f = fopen(sky.c_str(), "wb"); put(f, a); fclose(f); printf("open sky: %d px (%.1fs)\n", S, clock()); }
        struct Near { const Fn* f; V lo, hi; }; vector<vector<Near>> close(pieces.size()); for (int i = 0; i < int(pieces.size()); i++) for (int j : neighbours(i, .25f, true)) close[i].push_back({&pieces[j].base, pieces[j].lo, pieces[j].hi}); FILE* f = fopen(cells().c_str(), row ? "r+b" : "wb"); const int H = 128; int from = row;
        for (; row < size; row += H) {
            if (clock() > limit) { printf("baked to row %d of %d, run again\n", row, size); more = true; break; } int y1 = min(row + H, size); Owners o = own(h, size, row, y1); vector<Cell> c(o.id.size());
#pragma omp parallel for schedule(dynamic, 2)
            for (int y = row; y < y1; y++) for (int x = 0; x < size; x++) {
                int t = o.at(x, y); if (t < 0) continue; float w[3]; weights(h, t, x + .5f, y + .5f, size, w); const Piece& a = pieces[h.piece[t]]; V P = blend(h.p, h.t[t], w), N = unit(blend(h.n, h.tn[t], w)); const Fn* nb[24]; int n = 0; for (auto& q : close[h.piece[t]]) { V g = mx(mx(q.lo - P, P - q.hi), V(0.f)); if (n < 24 && len2(g) < .0625f) nb[n++] = q.f; }
                c[size_t(y - row) * size + x] = probe(a.fine, nb, n, P, N, 1 / texels(h, t), a.slot ? .02f : .12f);
            }
            // where the surface turns within a texel one look is not enough: four more, averaged, keep edges free of steps
            vector<uint8_t> sharp(c.size());
#pragma omp parallel for schedule(dynamic, 4)
            for (int y = row; y < y1; y++) for (int x = 0; x < size; x++) { int t = o.at(x, y); if (t < 0) continue; size_t i = size_t(y - row) * size + x; V n = unfold(c[i].n); for (int k = 0; k < 4 && !sharp[i]; k++) { int X = x + (k == 0) - (k == 1), Y = y + (k == 2) - (k == 3), g = o.at(X, Y); if (g < 0 || h.chart[g] != h.chart[t]) continue; const Cell& q = c[size_t(Y - row) * size + X]; sharp[i] = dot(n, unfold(q.n)) < .975f || std::abs(int(q.edge) - int(c[i].edge)) > 26; } }
#pragma omp parallel for schedule(dynamic, 2)
            for (int y = row; y < y1; y++) for (int x = 0; x < size; x++) {
                size_t i = size_t(y - row) * size + x; if (!sharp[i]) continue; int t = o.at(x, y); const Piece& a = pieces[h.piece[t]]; float w[3]; weights(h, t, x + .5f, y + .5f, size, w); V P = blend(h.p, h.t[t], w), N = unit(blend(h.n, h.tn[t], w)), sum; const Fn* nb[24]; int n = 0; for (auto& q : close[h.piece[t]]) { V g = mx(mx(q.lo - P, P - q.hi), V(0.f)); if (n < 24 && len2(g) < .0625f) nb[n++] = q.f; }
                V dx, dy; steps(h, t, dx, dy); float e = 0, b = 0, pit = 0, gap = 0, deep = 0; static const float O[4][2] = {{-.375f, -.125f}, {.125f, -.375f}, {.375f, .125f}, {-.125f, .375f}}; for (auto& q : O) { Cell k = probe(a.fine, nb, n, P + dx * q[0] + dy * q[1], N, 1 / texels(h, t), a.slot ? .02f : .12f); sum += unfold(k.n); e += unbow(k.edge); b += unbow(k.bend); pit += k.pit; gap += k.gap; deep += k.deep; }
                Cell& k = c[i]; fold(unit(sum), k.n); k.edge = bow(e / 4); k.bend = bow(b / 4); k.pit = uint8_t(pit / 4 + .5f); k.gap = uint8_t(gap / 4 + .5f); k.deep = int16_t(deep / 4);
            }
            _fseeki64(f, int64_t(row) * size * sizeof(Cell), SEEK_SET); fwrite(c.data(), sizeof(Cell), c.size(), f); fflush(f); progress("bake", y1);
        }
        fclose(f); if (!more) printf("baked %d rows (%.1fs)\n", size - from, clock()); return !more;
    }
    void steps(const Hull& h, int f, V& dx, V& dy) const { V p = h.p[h.t[f][0]], e = h.p[h.t[f][1]] - p, g = h.p[h.t[f][2]] - p; UV u = h.uv[h.tu[f][0]], v = h.uv[h.tu[f][1]], w = h.uv[h.tu[f][2]]; double a = v[0] - u[0], b = v[1] - u[1], c = w[0] - u[0], d = w[1] - u[1], det = a * d - b * c; if (std::fabs(det) < 1e-16) return; dx = (e * float(d / det) - g * float(b / det)) / float(size); dy = (g * float(a / det) - e * float(c / det)) / float(size); }  // one texel to the right and down, in cm
    float texels(const Hull& h, int f) const { V a = h.p[h.t[f][0]]; UV u = h.uv[h.tu[f][0]], v = h.uv[h.tu[f][1]], w = h.uv[h.tu[f][2]]; float s = std::fabs((v[0] - u[0]) * (w[1] - u[1]) - (v[1] - u[1]) * (w[0] - u[0])), g = len(cross(h.p[h.t[f][1]] - a, h.p[h.t[f][2]] - a)); return clampf(std::sqrt(s / max(g, 1e-9f)) * size, 2.f, 400.f); }
    // ---- step 4: paint
    Maps maps; vector<uint8_t> on;
    bool paint() {
        const Hull& h = lod[0]; int W = size, S = size / 4; vector<uint8_t> sky; { FILE* f = fopen((tmp + "/sky_" + std::to_string(size) + ".bin").c_str(), "rb"); if (!f || !get(f, sky)) { printf("bake first\n"); return false; } fclose(f); } FILE* f = fopen(cells().c_str(), "rb"); if (!f) return false;
        maps.W = W; size_t N = size_t(W) * W * 3; for (auto* m : {&maps.bc, &maps.n, &maps.orm, &maps.e}) m->assign(N, 0); on.assign(size_t(W) * W, 0); const int H = 128; struct Face { V a, b; }; vector<Face> face(h.t.size());
        for (size_t i = 0; i < h.t.size(); i++) { V p = h.p[h.t[i][0]], e = h.p[h.t[i][1]] - p, g = h.p[h.t[i][2]] - p; UV u = h.uv[h.tu[i][0]], v = h.uv[h.tu[i][1]], w = h.uv[h.tu[i][2]]; double a = v[0] - u[0], b = v[1] - u[1], c = w[0] - u[0], d = w[1] - u[1], det = a * d - b * c; if (std::fabs(det) < 1e-16) continue; face[i] = {(e * float(d / det) - g * float(b / det)) / float(W), (g * float(a / det) - e * float(c / det)) / float(W)}; }
        for (int row = 0; row < W; row += H) {
            int y0 = max(row - 1, 0), y1 = min(row + H + 1, W), y2 = min(row + H, W); Owners o = own(h, W, y0, y1); vector<Cell> c(o.id.size()); _fseeki64(f, int64_t(y0) * W * sizeof(Cell), SEEK_SET); fread(c.data(), sizeof(Cell), c.size(), f); vector<Matter> k(o.id.size());
#pragma omp parallel for schedule(dynamic, 2)
            for (int y = y0; y < y1; y++) for (int x = 0; x < W; x++) {
                size_t i = size_t(y - y0) * W + x; int t = o.id[i]; if (t < 0) continue; const Cell& q = c[i]; float w[3]; weights(h, t, x + .5f, y + .5f, W, w); const Piece& a = pieces[h.piece[t]]; Spot s; s.g = unit(blend(h.n, h.tn[t], w)); s.p = blend(h.p, h.t[t], w) + s.g * (q.deep / 32767.f * .3f); s.n = unfold(q.n); s.edge = unbow(q.edge); s.bend = unbow(q.bend); s.pit = q.pit / 255.f; s.gap = q.gap / 1020.f;
                float u = (x + .5f) / W, v = (y + .5f) / W; s.sky = smooth_read(sky, S, 0, u, v); s.thick = smooth_read(sky, S, 1, u, v); s.px = 1 / texels(h, t); s.piece = h.piece[t]; s.part = a.part; a.coat(s, k[i]);
            }
#pragma omp parallel for schedule(dynamic, 2)
            for (int y = row; y < y2; y++) for (int x = 0; x < W; x++) {
                size_t i = size_t(y - y0) * W + x, O = (size_t(y) * W + x) * 3; int t = o.id[i]; if (t < 0) continue; const Matter& q = k[i]; int chart = h.chart[t]; auto high = [&](int X, int Y, float& v) { int g = o.at(X, Y); if (g < 0 || h.chart[g] != chart) return false; v = k[size_t(Y - y0) * W + X].high; return true; };
                float l = q.high, r = q.high, u = q.high, d = q.high; int nx = high(x - 1, y, l) + high(x + 1, y, r), ny = high(x, y - 1, u) + high(x, y + 1, d); V a = face[t].a, b = face[t].b, g = a * ((r - l) / max(nx, 1) / max(len2(a), 1e-12f)) + b * ((d - u) / max(ny, 1) / max(len2(b), 1e-12f)); V n = unfold(c[i].n); g = g - n * dot(g, n); float steep = len(g); if (steep > 1.2f) g = g * (1.2f / steep); n = unit(n - g);
                float w[3]; weights(h, t, x + .5f, y + .5f, W, w); V N = blend(h.n, h.tn[t], w), T; float s = h.tan[t][0][3]; for (int j = 0; j < 3; j++) T += V(h.tan[t][j][0], h.tan[t][j][1], h.tan[t][j][2]) * w[j]; V B = cross(N, T) * s, bn = cross(B, N), nt = cross(N, T), tb = cross(T, B); float det = dot(T, bn); if (std::fabs(det) < 1e-6f) det = 1e-6f; V m = unit(V(dot(n, bn), dot(n, nt), dot(n, tb)) / det); if (m.z < .05f) m = unit(V(m.x, m.y, .05f));
                float j1 = Hash(x, y, 1), j2 = Hash(x, y, 2), j3 = Hash(x, y, 3); auto b8 = [](float v, float j) { return uint8_t(clampf(v * 255 + j, 0, 255)); }; maps.n[O] = b8(m.x * .5f + .5f, j1); maps.n[O + 1] = b8(m.y * .5f + .5f, j2); maps.n[O + 2] = b8(m.z * .5f + .5f, .5f); V col = mx(q.col, V(.012f)); maps.bc[O] = srgb(min(col.x, .92f), j1); maps.bc[O + 1] = srgb(min(col.y, .92f), j2); maps.bc[O + 2] = srgb(min(col.z, .92f), j3);
                float sk = smooth_read(sky, S, 0, (x + .5f) / W, (y + .5f) / W); maps.orm[O] = b8(sk * (.5f + .5f * c[i].pit / 255.f), .5f); maps.orm[O + 1] = b8(clampf(q.rough, .045f, 1), j2); maps.orm[O + 2] = b8(q.metal, .5f); maps.e[O] = b8(q.heat, j1); maps.e[O + 1] = b8(q.glow, j2); maps.e[O + 2] = b8(q.mask, .5f); on[size_t(y) * W + x] = 1;
            }
        }
        fclose(f); printf("painted (%.1fs)\n", clock()); for (auto* m : {&maps.bc, &maps.n, &maps.orm, &maps.e}) flood(*m, on, W); FILE* g = fopen((tmp + "/maps_" + std::to_string(W) + ".bin").c_str(), "wb"); for (auto* m : {&maps.bc, &maps.n, &maps.orm, &maps.e}) put(g, *m); fclose(g); printf("filled (%.1fs)\n", clock()); return true;
    }
    void save_maps() const {
        const vector<uint8_t>* m[4] = {&maps.bc, &maps.n, &maps.orm, &maps.e}; const char* n[4] = {"BC", "N", "ORM", "E"};
#pragma omp parallel for schedule(dynamic, 1)
        for (int i = 0; i < 4; i++) save_png(out + "/" + n[i] + ".png", m[i]->data(), maps.W, maps.W); printf("saved maps %d (%.1fs)\n", maps.W, clock());
    }
    bool load_maps() { if (maps.W == size) return true; FILE* g = fopen((tmp + "/maps_" + std::to_string(size) + ".bin").c_str(), "rb"); if (!g) return false; bool ok = true; for (auto* m : {&maps.bc, &maps.n, &maps.orm, &maps.e}) ok = ok && get(g, *m); fclose(g); maps.W = size; return ok; }

    int run() {
        bool all = !said("mesh") && !said("bake") && !said("paint") && !said("look"); if (!shape()) return 3; if (!join()) return 1; info();
        if (all || said("mesh")) { export_meshes(); if (bend) export_soft(); }
        if (all || said("bake")) if (!bake()) return more ? 3 : 1;
        if (all || said("paint")) { if (!paint()) return 1; save_maps(); }
        if (all || said("look")) { Room room; room.wire = said("wire"); room.clay = said("clay") || room.wire; if (!room.clay && !load_maps()) { printf("paint first\n"); return 1; } if (guests) guests(room); if (value("level").size()) room.level = atoi(value("level").c_str()); if (value("rays").size()) for (auto& s : shots) s.rays = atoi(value("rays").c_str()); room.flame = flame; room.build(*this); string which = value("shot"); for (auto& s : shots) if (which.empty() || ("," + which + ",").find("," + s.name + ",") != string::npos) { if (clock() > limit * 3) { printf("out of time before %s\n", s.name.c_str()); break; } room.shoot(s, out + "/look/" + s.name + ".png"); printf("  %s (%.1fs)\n", s.name.c_str(), clock()); } }
        printf("done (%.1fs)\n", clock()); return 0;
    }
};
template <class F> void Room::build(const F& f) {
    vector<Actor> a; for (size_t p = 0; p < f.parts.size(); p++) for (auto& s : f.parts[p].shown.size() ? f.parts[p].shown : f.parts[p].seats) a.push_back({int(p), f.parts[p].joint, s});
    if (f.stand) {                                                                                      // soft things are carried into the pose of the picture first
        Hull h = f.lod[level]; const Hull& o = f.lod[level]; vector<uint8_t> dp(h.p.size()), dn(h.n.size()); vector<Bent> of(h.p.size());
        for (size_t i = 0; i < h.t.size(); i++) { if (!f.soft.count(f.pieces[h.piece[i]].part)) continue; for (int k = 0; k < 3; k++) { int v = h.t[i][k], n = h.tn[i][k]; if (!dp[v]) { dp[v] = 1; of[v] = f.stand(h.piece[i], o.p[v]); h.p[v] = of[v].at(o.p[v]); } if (!dn[n]) { dn[n] = 1; h.n[n] = unit(of[v].dir(o.n[n])); } Q4& T = h.tan[i][k]; V g = unit(of[v].dir(V(T[0], T[1], T[2]))); T[0] = g.x; T[1] = g.y; T[2] = g.z; } }
        fill(h, [&](int face) { return f.pieces[h.piece[face]].part; }, [&](int face) { return f.pieces[h.piece[face]].slot; }, a, f.maps); return;
    }
    fill(f.lod[level], [&](int face) { return f.pieces[f.lod[level].piece[face]].part; }, [&](int face) { return f.pieces[f.lod[level].piece[face]].slot; }, a, f.maps);
}
}
