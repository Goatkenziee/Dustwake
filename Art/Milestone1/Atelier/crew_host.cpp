// The borrowed: people the Choir walks in. Set `host`; with the word `stoker` the one with the boiler, set `stoker`.
//   forge.sh crew_host [stoker] [size=4096] [mesh bake paint look] [shot=front,back,head,...] [stance=stand|aimed|run|rest]
// Reads Saved/Crew/person.body (Art/Milestone1/person.py) and the poses of Bench/tests/pose.cpp; writes Saved/Forge/host or stoker. See host_wear.inl.
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"
#include "crew.inl"
#include "crew_wear.inl"
#include "crew_cloth.inl"
#include "crew_kit.inl"
#include "crew_gear.inl"
#include "wear_bits.inl"
#include "host_wear.inl"
int main(int argc, char** argv) {
    bool fire = false; for (int i = 1; i < argc; i++) if (string(argv[i]) == "stoker") fire = true;
    Forge f(fire ? "stoker" : "host", argc, argv); Person P; Stance stand; if (!P.load("Saved/Crew/person.body") || !P.stance("Saved/Crew/stand.pose", stand)) return 1;
    f.budget[0] = 76000; f.budget[1] = 19000; f.budget[2] = 5200; f.flame = V(1, .30f, .06f); for (auto& b : P.b.bones) f.bones.push_back(b.name); f.eyes = {V(0, 300, 130), V(0, -300, 130), V(300, 0, 130), V(-300, 0, 130)}; f.near_eye = 300;
    int skin = f.part("body"); f.soft[skin] = true; Kit K(P, stand, true); Habit H(f, skin, K, fire); Gear gear(f, skin, K, fire ? "stoker_" : "host_"); H.make(gear);
    auto bent = [](const Lin& l, const Held& h) { Bent b; b.x = l.x; b.y = l.y; b.z = l.z; b.t = l.t; for (int k = 0; k < 4; k++) { b.b[k] = h.b[k]; b.w[k] = h.w[k]; } return b; };
    string how = f.value("stance"); if (how.empty()) how = "stand"; Stance show = P.rest; if (how != "rest" && !P.stance("Saved/Crew/" + how + ".pose", show)) return 1; P.refresh(show);
    auto after = [](const Lin& a, const Lin& b) { Lin l; l.x = a.dir(b.x); l.y = a.dir(b.y); l.z = a.dir(b.z); l.t = a.at(b.t); return l; }; auto home = [&](int piece, const Held& h) { return f.pieces[piece].lone ? Person::undo(Person::blend(K.hold, h)) : Lin(); };
    f.bend = [&, home](int piece, V p) { Held h = K.held(piece, p); return bent(home(piece, h), h); }; f.stand = [&, home, after](int piece, V p) { Held h = K.held(piece, p); return bent(after(Person::blend(show, h), home(piece, h)), h); };
    V c = show.f[P.id("spine_03")].t, h = show.f[P.id("head")].t;
    f.shots = {{"front", V(c.x + 60, c.y + 360, 140), V(c.x, c.y, 102), 36, true, 900, 1400, 24}, {"back", V(c.x - 90, c.y - 350, 150), V(c.x, c.y, 102), 36, true, 900, 1400, 24}, {"side", V(c.x + 360, c.y + 20, 130), V(c.x, c.y, 102), 36, false, 900, 1400, 24},
        {"head", h + V(34, 92, 6), h + V(0, 4, 0), 34, false, 1200, 1000, 32}, {"face", h + V(-14, 72, -4), h + V(0, 6, 1), 30, false, 1200, 1000, 32}, {"chest", c + V(34, 120, 14), c + V(0, 6, 4), 44, false, 1200, 1000, 24}, {"organ", c + V(-70, -140, 50), c + V(0, -18, 34), 50, false, 1200, 1200, 24},
        {"hem", V(c.x + 80, c.y + 130, 70), V(c.x, c.y, 42), 40, false, 1200, 1000, 24}, {"hip", c + V(120, 40, -20), c + V(4, 4, -26), 42, false, 1200, 1000, 24}, {"hand", show.f[P.id("hand_l")].t + V(30, 52, 34), show.f[P.id("hand_l")].t, 34, false, 1200, 1000, 24}};
    string rest = "{"; for (size_t i = 0; i < P.b.bones.size(); i++) { const Pose& q = P.rest.f[i]; char line[400]; snprintf(line, sizeof line, "%s\n    \"%s\": [%.5f, %.5f, %.5f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f]", i ? "," : "", P.b.bones[i].name, q.t.x, q.t.y, q.t.z, q.m[0].x, q.m[0].y, q.m[0].z, q.m[1].x, q.m[1].y, q.m[1].z, q.m[2].x, q.m[2].y, q.m[2].z); rest += line; } f.note_raw("rest", rest + "}");
    return f.run();
}
