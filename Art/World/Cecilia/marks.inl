// marks.inl: where people start, what they can find, who is in the way. Checked against the furniture, then written as a table the game compiles.
#pragma once
// True when a body of radius r and 180 cm can stand at p (metres) on this floor.
inline bool stands(V p, float r) {
    V q = p * 100.f; for (auto& s : spots) { if (soft(s.piece) || std::fabs(s.at.t.x - q.x) > 900 || std::fabs(s.at.t.y - q.y) > 900) continue; auto it = sizes.find(s.piece); if (it == sizes.end()) continue; V d = q + V(0, 0, 90) - s.at.t, l; for (int i = 0; i < 3; i++) { float k = len2(s.at.m[i]); (&l.x)[i] = dot(d, s.at.m[i]) / max(k, 1e-6f); } float R = r * 100; if (l.x > it->second.lo.x - R && l.x < it->second.hi.x + R && l.y > it->second.lo.y - R && l.y < it->second.hi.y + R && l.z > it->second.lo.z - 85 && l.z < it->second.hi.z + 85) return false; }
    for (auto& h : holes) { (void)h; } return true;
}
struct Mark { V at; float yaw; int a, b; };
static vector<Mark> caches, guards, starts, outs, relays, hatches, tales, perches, rounds;
inline bool settle(V& p, float r) { for (int ring = 0; ring < 9; ring++) for (int k = 0; k < (ring ? 10 : 1); k++) { V q = p + V(std::cos(k * .628f), std::sin(k * .628f), 0) * (ring * .35f); int id = room_at(q * 100.f + V(0, 0, 60)); if (id < 0) continue; auto& R = rooms[id]; if (q.x * 100 < R.lo.x + r * 100 || q.x * 100 > R.hi.x - r * 100 || q.y * 100 < R.lo.y + r * 100 || q.y * 100 > R.hi.y - r * 100) continue; if (stands(q, r)) { p = q; return true; } } return false; }
inline void loot(const char* n, int k, int tier, int seed) {  // against the walls, never in a doorway, apart from each other
    if (string(n) == "Theatre") {  // round: two in the pit, against the parapet, the third on the topmost tier. Everything between is a stair for giants
        for (int i = 0; i < k; i++) { float a = i == 0 ? .35f : i == 1 ? 2.75f : .6f, d = i < 2 ? 2.18f : 6.85f; caches.push_back({V(-52.21f + std::cos(a) * d, 12.4f + std::sin(a) * d, i < 2 ? 0.f : 4.8f), a * 180 / PI + 180, tier, 0}); } return; }
    Room& r = at(n); Rnd q(seed); int got = 0; for (int t = 0; t < 400 && got < k; t++) { float w = X1(r) - X0(r), h = Y1(r) - Y0(r), x, y, yaw; bool ns = q.chance(w / (w + h)); if (ns) { bool s = q.chance(.5f); x = q(X0(r) + .9f, X1(r) - .9f); y = s ? Y1(r) - .62f : Y0(r) + .62f; yaw = s ? -90.f : 90.f; } else { bool e = q.chance(.5f); y = q(Y0(r) + .9f, Y1(r) - .9f); x = e ? X1(r) - .62f : X0(r) + .62f; yaw = e ? 180.f : 0.f; } V p(x, y, r.lo.z * .01f); if (!free_(r, x, y, .8f) || !stands(p, .45f)) continue; V before = p + V(std::cos(yaw * PI / 180), std::sin(yaw * PI / 180), 0) * .80f; if (!stands(before, .36f)) continue;  /* somebody has to kneel in front of it: not behind the leaf of a door */ bool near_ = false; for (auto& c : caches) if (len(c.at - p) < min(5.f, max(w, h) * .3f)) near_ = true; if (near_) continue; caches.push_back({p, yaw + q(-9, 9), tier, 0}); got++; } if (got < k) printf("  %s: only %d of %d caches\n", n, got, k);
}
// What people search is the furniture that stands there anyway. The kind numbers are those of Source/Dustwake/Haul.h.
// side: where its front is, 1 towards +x, -1 towards -x, 0 whichever side has the most room in front of it. up: height of the tag, 0 = just below the top.
struct Holder { const char* piece; int kind, side; float up, front; };
static const Holder HOLDERS[] = {{"cabinet_file", 1, 1, 112, 0}, {"cabinet_glass", 2, 1, 138, 0}, {"cabinet_wood", 3, 1, 128, 0}, {"desk", 4, -1, 64, 0}, {"drawers", 4, 1, 74, 0},
    {"crate_a", 5, 0, 0, 0}, {"crate_b", 5, 0, 0, 0}, {"crate_c", 5, 0, 0, 0}, {"crate_mil", 5, 0, 0, 0}, {"tote", 6, 0, 0, 0}, {"trolley", 7, 0, 82, 0}, {"cart", 7, 0, 72, 0}, {"toolcart", 7, 0, 70, 0},
    {"carton", 8, 0, 0, 0}, {"h_station", 9, 1, 126, 0}, {"h_drawers", 10, 1, 124, 3}};
struct Wants { const char* room; int least, most, tier; };  // a room without enough furniture gets cases
static const Wants WANTS[] = {{"Bay", 1, 3, 1}, {"Admissions", 3, 6, 1}, {"Registry", 2, 5, 1}, {"Waiting", 1, 3, 1}, {"Matron", 3, 5, 3}, {"Porters", 2, 5, 1}, {"Throat", 2, 6, 1}, {"Court", 1, 2, 1},
    {"DayRoom", 2, 4, 1}, {"Kitchen", 2, 4, 1}, {"NightOffice", 2, 4, 2}, {"NorthWay", 2, 6, 1}, {"Ward1", 4, 6, 1}, {"Ward2", 4, 6, 2}, {"Ward3", 4, 6, 2}, {"Theatre", 2, 3, 3}, {"Scrub", 1, 3, 2},
    {"XRay", 2, 4, 2}, {"Records", 3, 9, 2}, {"Dispensary", 3, 6, 3}, {"Linen", 2, 4, 1}, {"LiftLobby", 1, 3, 1}, {"SouthWay", 2, 6, 1}, {"Mortuary", 3, 5, 2}, {"Autopsy", 1, 3, 3}, {"Laundry", 3, 5, 1},
    {"Boiler", 3, 5, 2}, {"MiddleUp", 1, 4, 2}, {"NorthUp", 3, 5, 2}, {"SouthUp", 3, 6, 2}, {"Nursery", 1, 2, 4}, {"QuietRoom", 1, 2, 3}, {"Labs", 3, 6, 3}, {"Chapel", 9, 12, 2}, {"Terrace", 5, 7, 2},
    {"Sorting", 6, 12, 2}, {"Stacks", 16, 32, 2}, {"Dock", 9, 14, 2}, {"CoalYard", 4, 6, 1}};
inline void holders() {
    struct Pick { V tag; float yaw; int kind, room; }; vector<Pick> all; Rnd q(4711);
    for (auto& s : spots) for (auto& h : HOLDERS) if (s.piece == h.piece) {
        auto it = sizes.find(s.piece); V up = s.at.m[2] / max(len(s.at.m[2]), 1e-6f); if (it == sizes.end() || up.z < .97f) continue;
        auto& z = it->second; float hold = h.up > 0 ? h.up : z.hi.z - 7; V mid = s.at.t + V(0, 0, hold); int r = room_at(mid); if (r < 0 || s.at.t.z - rooms[r].lo.z > 70) continue;
        float best = 0; Pick got; for (int k = 0; k < 4; k++) {
            if (h.side && k != (h.side > 0 ? 0 : 1)) continue; V n = s.at.m[k / 2] / max(len(s.at.m[k / 2]), 1e-6f) * (k % 2 ? -1.f : 1.f);
            float edge = k == 0 ? z.hi.x : k == 1 ? -z.lo.x : k == 2 ? z.hi.y : -z.lo.y, out = h.front ? h.front : edge, room = 0; V f = s.at.t + n * out;
            for (float d : {42.f, 65.f, 95.f, 140.f}) { V p = s.at.t + n * (edge + d); p.z = rooms[r].lo.z; auto& R = rooms[r]; if (room_at(p + V(0, 0, 60)) != r || p.x < R.lo.x + 38 || p.x > R.hi.x - 38 || p.y < R.lo.y + 38 || p.y > R.hi.y - 38 || !stands(p * .01f, .4f)) break; room = d; }
            if (room >= 65 && room > best) { best = room; got = {f + n * 1.4f + V(0, 0, hold), std::atan2(n.y, n.x) * 180 / PI, h.kind, r}; }
        }
        if (best > 0) all.push_back(got); break;
    }
    for (int i = int(all.size()) - 1; i > 0; i--) std::swap(all[i], all[min(i, int(q(0, float(i + 1))))]);
    vector<Wants> wants(std::begin(WANTS), std::end(WANTS)); int cells = 0;
    for (auto& r : rooms) if (r.name.rfind("Cell", 0) == 0 && std::find(locked.begin(), locked.end(), int(&r - &rooms[0])) == locked.end()) { bool good = cells++ % 2 == 0; wants.push_back({r.name.c_str(), 1, 1, !good ? 1 : cells > 5 ? 3 : 2}); }  // every open cell is worth a look; every other one more than that
    int seed = 100, kept = 0; for (auto& w : wants) {
        int id = -1; for (int i = 0; i < int(rooms.size()); i++) if (rooms[i].name == w.room) id = i; if (id < 0) { printf("  no room %s\n", w.room); continue; } int have = 0;
        for (float gap : {5.5f, 3.2f, 1.9f, 1.25f}) for (auto& c : all) { if (have >= w.most || c.room != id) continue; V at = c.tag * .01f; bool ok = true; for (auto& o : outs) ok = ok && len(o.at - at) > 9; for (auto& m : caches) ok = ok && len(m.at - at) > gap; if (!ok) continue;
            int tier = min(4, w.tier + (string(w.room) == "Stacks" && at.x > 60 && std::fabs(at.y) < 30)); for (auto& g : GATES) if (len(V(g[0], g[1], g[2]) - at) < 16) tier = 1;      // beside the door one comes in by there is only what nobody wanted
            caches.push_back({at, c.yaw, tier, c.kind}); have++; kept++; }
        if (have < w.least) loot(w.room, w.least - have, w.tier, ++seed);
    }
    if (rooms.size()) loot("Records", 1, 5, 999); printf("loot: %zu pieces of furniture could hold something, %d do, %zu places in all\n", all.size(), kept, caches.size());
}
inline void guard(float x, float y, float z, int grade, float yaw) { V p(x, y, z); if (!settle(p, grade >= 2 ? 1.2f : .4f)) { printf("  no room for a guard at %.1f %.1f\n", x, y); return; } guards.push_back({p, yaw, grade, 0}); }
// Where somebody who starts here looks: the way of the gate, or, when a wall is close in front, out of the door.
inline float outlook(V p, float yaw) {
    V q = p * 100.f; int r = room_at(q + V(0, 0, 30)); if (r < 0) return yaw; const Room& R = rooms[r]; float a = yaw * PI / 180, far_ = 1e9f; V d(std::cos(a), std::sin(a), 0); for (int k = 0; k < 2; k++) { if (d[k] > .01f) far_ = min(far_, (R.hi[k] - q[k]) / d[k]); if (d[k] < -.01f) far_ = min(far_, (R.lo[k] - q[k]) / d[k]); } if (far_ > 420) return yaw;
    float best = 75, out = yaw; for (auto& o : doors) { if (o.sill > 0 || (o.a != r && o.b != r)) continue; float m = (o.pa + o.pb) / 2, w = std::atan2((o.axis ? m : o.y) - q.y, (o.axis ? o.x : m) - q.x) * 180 / PI, e = std::fabs(std::remainder(w - yaw, 360.f)); if (e < best) best = e, out = w; } return out;
}
inline void crew(float x, float y, float z, float yaw) { float a = yaw * PI / 180; for (int i = 0; i < 4; i++) { V p = V(x, y, z) + V(-std::sin(a), std::cos(a), 0) * ((i % 2 ? 1.f : -1.f) * .65f) + V(-std::cos(a), -std::sin(a), 0) * (i / 2 * 1.2f); if (!settle(p, .38f)) printf("  crew at %.1f %.1f does not fit\n", x, y); starts.push_back({p, outlook(p, yaw), int(starts.size()) / 4, i}); } }
inline void place_marks() {
    load_sizes(); for (auto& g : GATES) crew(g[0], g[1], g[2], g[3]);
    // Every way out has to stand there and be taller than a person. The coal hoist was once a chain block that hung upside down under the floor, and nobody noticed for weeks.
    auto stands_there = [&](const char* piece, V where) { for (auto& s : spots) if (s.piece == piece && len(s.at.t - where * 100.f) < 60) { auto it = sizes.find(s.piece); return it != sizes.end() && s.at.t.z + it->second.hi.z > where.z * 100 + (piece[2] == 'h' && piece[3] == 'a' ? 1 : 200); } return false; };
    { const char* names[] = {"s_hoist", "s_rope", "s_pater", "s_lift"}; for (int i = 0; i < 4; i++) if (!stands_there(names[i], V(LOUDS[i][0], LOUDS[i][1], LOUDS[i][2]))) { printf("NO MODEL at way out %d: %s is missing\n", i + 1, names[i]); exit(1); } for (auto& h : HATCHES) if (!stands_there("s_hatch", V(h[0], h[1], h[2]))) { printf("NO MODEL at the hatch %.1f %.1f\n", h[0], h[1]); exit(1); } }
    for (int i = 0; i < 4; i++) outs.push_back({V(LOUDS[i][0], LOUDS[i][1], LOUDS[i][2]), 0, i + 1, 0}); for (int i = 0; i < 3; i++) relays.push_back({RELAYS[i], 0, i, 0}); for (int i = 0; i < 2; i++) hatches.push_back({V(HATCHES[i][0], HATCHES[i][1], HATCHES[i][2]), HATCHES[i][3], i, 0});
    holders();
    // people who were left here
    guard(-80, 5.5f, 0, 0, 180); guard(-57, .4f, 0, 0, 180); guard(-36, -.5f, 0, 0, 0); guard(-11, .5f, 0, 0, 180); guard(-70, -24, 0, 0, 0); guard(-31, -23.6f, 0, 0, 180); guard(-80, -31.8f, 0, 0, 90); guard(-30, -31.8f, 0, 1, 90); guard(-20, -12, 0, 0, 180); guard(-62.8f, 16.8f, 0, 0, -90); guard(-60, 24, 0, 0, 0); guard(-22, 24.3f, 0, 0, 180); guard(-53, 35.4f, 0, 0, 0); guard(-25, 33.4f, 0, 1, 180); guard(-22, 14, 0, 0, 0);
    guard(-86, -10.6f, UP, 0, 0); guard(-40, .3f, UP, 0, 180); guard(-60, -24, UP, 0, 0); guard(-60, 24, UP, 1, 0); guard(5, 20, 0, 0, -90); guard(10, -13.4f, 0, 2, 90); guard(44, -1, 0, 0, 180); guard(68, -13, 0, 3, 180); guard(90, -14, 0, 1, 180); guard(30.5f, 14, 0, 0, 0); guard(78, -19.4f, 0, 0, 0); guard(66, -39.8f, 0, 0, 180);
}
// Where the pipe with the lamp stands: at the end of a long line of sight in which no gate lies. One of each group a run, so that nobody knows which corridor it holds.
// x, y, the point it looks at when nothing happens (metres), group: 0 the hospital, 1 the warehouse.
static const float PERCHES[4][5] = {{-9.5f, 24, -60, 24, 0}, {-9.5f, -24, -60, -24, 0}, {103.4f, 21.8f, 80.4f, 2.5f, 1}, {36.3f, 5.8f, 66, .6f, 1}};
// What the drums roll: from one end to the other and back, more than twenty metres from every gate.
static const float ROUNDS[8][5] = {{-50.7f, 24.2f, -6.8f, 24.2f, 0}, {-50.7f, -23.8f, -6.8f, -23.8f, 0}, {-43.2f, .2f, -13.2f, .2f, 0}, {27.3f, -10.3f, 71.2f, -10.3f, 1}, {27.3f, 10.8f, 71.2f, 10.8f, 1}, {27.3f, -28.3f, 71.2f, -28.3f, 1}, {27.3f, 28.8f, 71.2f, 28.8f, 1}, {36.3f, -20.7f, 36.3f, 20.2f, 1}};
inline void place_engines() {
    for (int i = 0; i < int(std::size(PERCHES)); i++) { auto& q = PERCHES[i]; V p(q[0], q[1], 0); if (!settle(p, .9f)) { printf("  no room for the pipe at %.1f %.1f\n", q[0], q[1]); continue; } perches.push_back({p, float(std::atan2(q[3] - p.y, q[2] - p.x) * 180 / PI), int(q[4]), i}); }
    for (int i = 0; i < int(std::size(ROUNDS)); i++) { auto& q = ROUNDS[i]; V a(q[0], q[1], 0), b(q[2], q[3], 0); if (!settle(a, .56f) || !settle(b, .56f)) { printf("  no room for the drum at %.1f %.1f\n", q[0], q[1]); continue; } float yaw = std::atan2(b.y - a.y, b.x - a.x) * 180 / PI; rounds.push_back({a, yaw, int(q[4]), i}); rounds.push_back({b, yaw + 180, int(q[4]), i}); }
    printf("engines: %zu perches, %zu rounds\n", perches.size(), rounds.size() / 2);
}
// The places of the story, in the order of Tale::EPlace (Source/Dustwake/Story.h): a thing in a room, the point one looks at measured from it, and, where there are many, the one next to x, y (metres).
struct Told { const char* piece; const char* room; V look; float x, y; };
static const Told TALES[] = {{"bed", "Ward2", V(104, 0, 74), -51.6f, -36.3f}, {"h_lightbox", "XRay", V(9, 80, 4), -43.5f, 5.2f}, {"s_manifold", "Sorting", V(-212, 0, 112), 10, 0}, {"projector", "Theatre", V(0, 0, 24), -47, 15.6f},
    {"binder_open", "Matron", V(0, 0, 4), -85.4f, 16}, {"chalkboard", "Nursery", V(12, 0, 130), -40, -32}, {"tape", "QuietRoom", V(0, 0, 40), -85, 32}, {"h_organ", "Chapel", V(98, 0, 104), -29.4f, 48.7f}};
inline void place_tales() {
    for (int i = 0; i < int(std::size(TALES)); i++) { auto& t = TALES[i]; const Spot* best = nullptr; float near_ = 1e9f; for (auto& s : spots) { if (s.piece != t.piece || s.room < 0 || rooms[s.room].name != t.room) continue; float d = std::hypot(s.at.t.x - t.x * 100, s.at.t.y - t.y * 100); if (d < near_) near_ = d, best = &s; }
        if (!best) { printf("  the story misses %s in %s\n", t.piece, t.room); continue; } V p = best->at.out(t.look), n = best->at.m[0]; tales.push_back({p * .01f, std::atan2(n.y, n.x) * 180 / PI, i, 0}); }
    printf("story: %zu of %zu places\n", tales.size(), std::size(TALES));
}
inline void write_marks() {
    place_tales(); place_engines();
    FILE* f = fopen("Source/Dustwake/CeciliaMarks.inl", "wb"); fprintf(f, "// Written by Art/World/Cecilia/cecilia.sh export. Change marks.inl there, not this file. Centimetres, floor height.\n");
    auto list = [&](const char* n, const vector<Mark>& m) { fprintf(f, "inline const FMark %s[]={", n); for (size_t i = 0; i < m.size(); i++) fprintf(f, "%s{%.0f,%.0f,%.0f,%.0f,%d,%d}", i ? (i % 6 ? "," : ",\n    ") : "\n    ", m[i].at.x * 100, m[i].at.y * 100, m[i].at.z * 100, m[i].yaw, m[i].a, m[i].b); fprintf(f, "};\n"); }; list("Starts", starts); list("Ways", outs); list("Relays", relays); list("Hatches", hatches); list("Caches", caches); list("Guards", guards); list("Perches", perches); list("Rounds", rounds); list("Tales", tales);
    fprintf(f, "inline const FRoom Rooms[]={"); for (size_t i = 0; i < rooms.size(); i++) { auto& r = rooms[i]; int kind = r.roofless ? 0 : r.style == STACKS ? 3 : r.style == SORTING || r.style == HALL || r.style == CHAPEL || r.style == FURNACE ? 2 : r.style == CORRIDOR || r.style == DARKWAY || r.style == UPSTAIRS || r.style == PASSAGE ? 4 : 1; float light = 0; for (auto& l : lights) if (room_at(l.at) == int(i)) light += max(l.power.x, max(l.power.y, l.power.z)); const bool dark = !r.roofless && light / ((r.hi.x - r.lo.x) * (r.hi.y - r.lo.y) * 1e-4f) < .12f;
        fprintf(f, "%s{TEXT(\"%s\"),%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%d,%d,%d}", i ? ",\n    " : "\n    ", r.name.c_str(), r.lo.x, r.lo.y, r.lo.z, r.hi.x, r.hi.y, r.hi.z, kind, r.style, int(dark)); } fprintf(f, "};\n"); 
    // What crunches under a boot, and what makes a noise by itself. The game asks these tables, because nothing of the litter can be bumped into.
    struct Crumb { const char* piece; int kind; }; static const Crumb CRUMBS[] = {{"d_glass", 1}, {"d_plaster", 2}, {"d_tiles", 2}, {"d_rubble", 2}, {"d_snow", 3}, {"d_ice", 3}, {"d_board", 4}};
    fprintf(f, "inline const FLitter Litter[]={"); int n = 0; for (auto& q : spots) for (auto& c : CRUMBS) if (q.piece.rfind(c.piece, 0) == 0) {
        auto it = sizes.find(q.piece); int r = room_at(q.at.t + V(0, 0, 40)); if (it == sizes.end() || r < 0 || q.at.t.z > rooms[r].lo.z + 60) break; float wide = (max(it->second.hi.x, -it->second.lo.x) + max(it->second.hi.y, -it->second.lo.y)) * .42f * len(q.at.m[0]);
        fprintf(f, "%s{%.0f,%.0f,%.0f,%.0f,%d}", n ? (n % 10 ? "," : ",\n    ") : "\n    ", q.at.t.x, q.at.t.y, rooms[r].lo.z, min(240.f, wide), c.kind); n++; break; } fprintf(f, "};\n");
    static const Crumb HUMS[] = {{"h_drip", 1}, {"h_sink", 1}, {"h_bath", 1}, {"h_piano", 2}, {"radio", 3}, {"s_organ_console", 4}, {"h_organ", 4}, {"wheelchair", 5}, {"fan", 6}, {"c_glassroof", 7}, {"clock", 8}};
    fprintf(f, "inline const FHum Hums[]={"); int m = 0; auto hum = [&](V at, int kind) { fprintf(f, "%s{%.0f,%.0f,%.0f,%d}", m ? (m % 12 ? "," : ",\n    ") : "\n    ", at.x, at.y, at.z, kind); m++; };
    for (auto& l : lights) if (l.moving && l.kind == "tube") hum(l.at, 0);
    for (auto& q : spots) for (auto& c : HUMS) if (q.piece.rfind(c.piece, 0) == 0) { hum(q.at.t + V(0, 0, c.kind == 2 ? 90.f : c.kind == 5 ? 30.f : 0.f), c.kind); break; } fprintf(f, "};\n"); fclose(f); printf("sounds: %d pieces of litter, %d things that hum\n", n, m); printf("marks: %zu starts, %zu caches, %zu guards\n", starts.size(), caches.size(), guards.size());
}
