// What the player sees of themselves: gloves, sleeves, and the chain winch on the left forearm.
//   forge.sh crew_arms [size=4096] [mesh bake paint look] [gun=timmy]
// Reads Saved/Crew/person.body (Art/Milestone1/person.py) and hold.pose (Bench/tests/pose.cpp); writes Saved/Forge/arms. The gloves are made on the hand
// at rest, the sleeves in the stance in which they are seen; `skin` goes to the game with bones (skin_N.fms), everything else is stiff.
#include "forge.inl"
#include "grip.inl"
using namespace forge;
#include "arms.inl"
#include "crew.inl"
#include "crew_wear.inl"
int main(int argc, char** argv) {
    Forge f("arms", argc, argv); Person P; Stance hold; if (!P.load("Saved/Crew/person.body") || !P.stance("Saved/Crew/hold.pose", hold)) return 1;
    f.budget[0] = 76000; f.budget[1] = 20000; f.budget[2] = 5000; for (auto& b : P.b.bones) f.bones.push_back(b.name);
    int skin = f.part("skin"); f.soft[skin] = true; Glove G(P); for (int side : {1, 0}) G.make(f, skin, side); const int gloves = int(f.pieces.size());
    Worn L, R; L.sew(P, hold, 1, "hold"); R.sew(P, hold, 0, "hold"); L.make(f, skin, V(.118f, .108f, .072f)); R.make(f, skin, V(.118f, .108f, .072f));
    // stiff parts, made beside the origin; the forearm carries them
    auto spot = [](V t) { Pose p; p.m[0] = X; p.m[1] = Y; p.m[2] = Z; p.t = t; return p; }; const V O1(0, 60, 0), O2(0, 90, 0); int winch = f.part("winch", spot(V())), drum = f.part("drum", spot(V(Winch::DX, Winch::DY, 0)), Z), claw = f.part("claw", spot(O1)), talon = f.part("talon", spot(O2), Z); Winch::make(f, winch, drum, claw, talon, O1, O2);
    const Pose arm = hold.f[P.id("lowerarm_l")]; auto on_arm = [&](Pose q) { Pose o; for (int k = 0; k < 3; k++) o.m[k] = arm.dir(q.m[k]); o.t = arm.out(q.t); return o; }; Pose seat = spot(V(Winch::CX, Winch::FY, 0));
    f.parts[winch].shown = {on_arm(spot(V()))}; f.parts[drum].shown = {on_arm(spot(V(Winch::DX, Winch::DY, 0)))}; f.parts[claw].shown = {on_arm(seat)}; for (int i = 0; i < 3; i++) { float a = i * 2 * PI / 3, open = -.05f; V o(0, std::cos(a), std::sin(a)); Pose t; t.m[0] = X * std::cos(open) + o * std::sin(open); t.m[1] = o * std::cos(open) - X * std::sin(open); t.m[2] = cross(t.m[0], t.m[1]); t.t = seat.t + X * 3.9f + o * .95f; f.parts[talon].shown.push_back(on_arm(t)); }
    f.note("axle", V(Winch::DX, Winch::DY, 0)); f.note("mouth", V(16.0f, Winch::FY, 0)); f.note("cradle", V(Winch::CX, Winch::FY, 0)); f.note("hinge", V(3.9f, .95f, 0)); f.flame = V(1, .07f, .03f); f.note("flame", f.flame);
    // which bones a point hangs on, and where it belongs when the body is at rest
    vector<Held> stiff(f.pieces.size()); vector<uint8_t> is(f.pieces.size(), 0); for (int i = 0; i < gloves; i++) if (f.pieces[i].name.find("buckle") != string::npos || f.pieces[i].name.find("keeper") != string::npos) { std::map<int, float> w; P.grip(P.b.tree, (f.pieces[i].lo + f.pieces[i].hi) * .5f, w); stiff[i] = Person::four(w); is[i] = 1; }
    auto held = [&, gloves](int piece, V p) { if (piece < gloves) { if (is[piece]) return stiff[piece]; std::map<int, float> w; P.grip(P.b.tree, p, w); return Person::four(w); } return (f.pieces[piece].name[0] == 'l' ? L : R).on_(p); };
    auto bent = [](const Lin& l, const Held& h) { Bent b; b.x = l.x; b.y = l.y; b.z = l.z; b.t = l.t; for (int k = 0; k < 4; k++) { b.b[k] = h.b[k]; b.w[k] = h.w[k]; } return b; };
    f.bend = [&, gloves](int piece, V p) { Held h = held(piece, p); return bent(piece < gloves ? Lin() : Person::undo(Person::blend(hold, h)), h); }; f.stand = [&, gloves](int piece, V p) { Held h = held(piece, p); return bent(piece < gloves ? Person::blend(hold, h) : Lin(), h); };
    string gun = f.value("gun"); if (gun.empty()) gun = "timmy"; if (gun != "none") f.guests = [&, gun](Room& r) { return guest(r, gun, hold.gun); };
    V eye(0, 8, 163), g = hold.gun.t; auto fore = [&](V q) { return arm.out(q); };
    f.shots = {{"mine", eye, eye + V(0, 60, 0), 66, true, 1600, 900, 24}, {"down", eye, eye + V(-3, 60, -38), 62, false, 1600, 900, 32}, {"winch", fore(V(-22, 15, -26)), fore(V(10, 6, 0)), 34, false, 1400, 1000, 40}, {"near", fore(V(9, 12, -34)), fore(V(10.5f, 5.5f, 0)), 38, false, 1400, 1000, 40}, {"above", fore(V(2, 40, -6)), fore(V(11, 5, 0)), 36, false, 1400, 1000, 32}, {"left", g + V(70, 30, 6), g + V(0, 16, -2), 44, false, 1400, 1000, 24}, {"right", g + V(-70, 10, 10), g + V(0, 8, -2), 44, false, 1400, 1000, 24}, {"far", fore(V(16, 12, 34)), fore(V(10.5f, 5.5f, 0)), 38, false, 1400, 1000, 32}};
    auto close = [&](const char* name, V at) { f.shots.push_back({name, at + unit(eye - at) * 30, at, 40, false, 1400, 1000, 24}); };
    close("cuffl", fore(V(21, 0, 0))); close("cuffr", hold.f[P.id("lowerarm_r")].out(V(-21, 0, 0))); close("elbow", fore(V(1, 0, 0)));
    // where the bones lie in this body at rest: a skeleton with other proportions gets the arms fitted by this (Art/Milestone1/forge.py)
    string rest = "{"; for (size_t i = 0; i < P.b.bones.size(); i++) { const Pose& q = P.rest.f[i]; char line[400]; snprintf(line, sizeof line, "%s\n    \"%s\": [%.5f, %.5f, %.5f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f, %.6f]", i ? "," : "", P.b.bones[i].name, q.t.x, q.t.y, q.t.z, q.m[0].x, q.m[0].y, q.m[0].z, q.m[1].x, q.m[1].y, q.m[1].z, q.m[2].x, q.m[2].y, q.m[2].z); rest += line; } f.note_raw("rest", rest + "}");
    return f.run();
}
