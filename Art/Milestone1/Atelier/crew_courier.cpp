// The courier: whoever goes in there for other people's things. A hooded field coat of waxed canvas, a rubber mask with one dark pane, webbing, a frame pack.
//   forge.sh crew_courier [size=4096] [mesh bake paint look] [shot=front,back,head,...] [stance=stand|aimed|run|rest]
// Reads Saved/Crew/person.body (Art/Milestone1/person.py) and the poses of Bench/tests/pose.cpp; writes Saved/Forge/courier. Everything is made on the body at
// rest, the sleeves on arms that hold a gun; the cloth was hung on it in the stance with a gun across the chest (crew_cloth.inl). The winch on the left arm belongs to the set `arms`.
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"
#include "crew.inl"
#include "crew_wear.inl"
#include "crew_cloth.inl"
#include "crew_kit.inl"
#include "crew_gear.inl"
int main(int argc, char** argv) {
    Forge f("courier", argc, argv); Person P; Stance stand; if (!P.load("Saved/Crew/person.body") || !P.stance("Saved/Crew/stand.pose", stand)) return 1;
    f.budget[0] = 96000; f.budget[1] = 24000; f.budget[2] = 6500; f.flame = V(1, .45f, .13f); for (auto& b : P.b.bones) f.bones.push_back(b.name); f.eyes = {V(0, 300, 130), V(0, -300, 130), V(300, 0, 130), V(-300, 0, 130)}; f.near_eye = 300;
    int skin = f.part("body"); f.soft[skin] = true; Kit K(P, stand); K.make(f, skin); Gear gear(f, skin, K);
    auto bent = [](const Lin& l, const Held& h) { Bent b; b.x = l.x; b.y = l.y; b.z = l.z; b.t = l.t; for (int k = 0; k < 4; k++) { b.b[k] = h.b[k]; b.w[k] = h.w[k]; } return b; };
    string how = f.value("stance"); if (how.empty()) how = "stand"; Stance show = P.rest; if (how != "rest" && !P.stance("Saved/Crew/" + how + ".pose", show)) return 1; P.refresh(show);
    auto after = [](const Lin& a, const Lin& b) { Lin l; l.x = a.dir(b.x); l.y = a.dir(b.y); l.z = a.dir(b.z); l.t = a.at(b.t); return l; }; auto home = [&](int piece, const Held& h) { return f.pieces[piece].lone ? Person::undo(Person::blend(K.hold, h)) : Lin(); };      // the sleeves were made on the arms that hold the gun
    f.bend = [&, home](int piece, V p) { Held h = K.held(piece, p); return bent(home(piece, h), h); }; f.stand = [&, home, after](int piece, V p) { Held h = K.held(piece, p); return bent(after(Person::blend(show, h), home(piece, h)), h); };
    string gun = f.value("gun"); if (gun.empty()) gun = "timmy"; if (gun != "none" && show.armed) f.guests = [&, gun](Room& r) { return guest(r, gun, show.gun); };
    V c = show.f[P.id("spine_03")].t, h = show.f[P.id("head")].t;
    f.shots = {{"front", V(c.x + 60, c.y + 330, 130), V(c.x, c.y, 88), 33, true, 900, 1300, 24}, {"back", V(c.x - 90, c.y - 320, 140), V(c.x, c.y, 88), 33, true, 900, 1300, 24}, {"side", V(c.x + 330, c.y + 20, 120), V(c.x, c.y, 88), 33, false, 900, 1300, 24}, {"right", V(c.x - 330, c.y + 40, 120), V(c.x, c.y, 88), 33, false, 900, 1300, 24},
        {"rhip", c + V(-100, -52, -6), c + V(-12, -2, -26), 34, false, 1200, 1000, 24}, {"cuff", show.f[P.id("hand_l")].t + V(50, 62, 30), show.f[P.id("hand_l")].t + V(2, -6, 2), 34, false, 1200, 1000, 24}, {"elbow", show.f[P.id("lowerarm_l")].t + V(-6, 52, 26), show.f[P.id("lowerarm_l")].t + V(-2, 0, 3), 30, false, 1200, 1000, 24}, {"arm", c + V(-90, 50, 24), c + V(-20, 2, 10), 34, false, 1200, 1000, 24},
        {"head", h + V(38, 82, 6), h + V(0, 4, 0), 34, false, 1200, 1000, 32}, {"face", h + V(-10, 70, -2), h + V(0, 6, 0), 32, false, 1200, 1000, 32}, {"chest", c + V(34, 120, 14), c + V(0, 6, 4), 42, false, 1200, 1000, 24}, {"pack", c + V(-60, -130, 40), c + V(0, -14, 14), 46, false, 1200, 1000, 24}, {"feet", V(c.x + 60, c.y + 110, 50), V(c.x, c.y, 22), 40, false, 1200, 1000, 24}, {"hip", c + V(120, 30, -20), c + V(4, 4, -26), 42, false, 1200, 1000, 24}};
    string rest = "{"; for (size_t i = 0; i < P.b.bones.size(); i++) { const Pose& q = P.rest.f[i]; char line[400]; snprintf(line, sizeof line, "%s\n    \"%s\": [%.5f, %.5f, %.5f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f]", i ? "," : "", P.b.bones[i].name, q.t.x, q.t.y, q.t.z, q.m[0].x, q.m[0].y, q.m[0].z, q.m[1].x, q.m[1].y, q.m[1].z, q.m[2].x, q.m[2].y, q.m[2].z); rest += line; } f.note_raw("rest", rest + "}");
    return f.run();
}
