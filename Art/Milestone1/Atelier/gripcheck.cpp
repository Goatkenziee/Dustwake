#include "atelier.h"
#include "wear.inl"
#include "grip.inl"
static V toActor(V c) { return V(c.y, -c.x, c.z); }
int main() {
    const string O = "Saved/Atelier/"; Rig rest; rest.load("Saved/Crew/rest.pose");
    for (const char* clip : {"aim", "run"}) {
        Rig a; if (!a.load(string("Saved/Crew/") + clip + ".pose")) continue; V h = a.at("hand_r"); printf("--- %s hand_r actor %.1f %.1f %.1f   spine_04 %.1f %.1f %.1f\n", clip, toActor(h).x, toActor(h).y, toActor(h).z, toActor(a.at("spine_04")).x, toActor(a.at("spine_04")).y, toActor(a.at("spine_04")).z);
        int i = a.id("hand_r"); for (int k = 0; k < 3; k++) { V m = toActor(a.f[i].m[k]); printf("hand_r axis %d  %.3f %.3f %.3f\n", k, m.x, m.y, m.z); }
        for (const char* n : {"thumb_01_r", "thumb_02_r", "thumb_03_r", "index_01_r", "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "pinky_01_r", "pinky_02_r", "pinky_03_r", "weapon_r", "hand_l", "thumb_01_l", "thumb_03_l", "index_01_l", "index_03_l", "middle_01_l", "middle_03_l", "pinky_01_l", "pinky_03_l", "head", "neck_01", "clavicle_r", "upperarm_r", "ik_hand_gun"}) { if (a.id(n) < 0) continue; V p = toActor(a.at(n) - h); printf("%-14s %6.1f %6.1f %6.1f\n", n, p.x, p.y, p.z); }
    }
    Rig aim; aim.load("Saved/Crew/aim.pose"); Model M; vector<string> b; load_model(O + "courier_1.mdl", M, b); bend(M, b, rest, aim); V c = aim.at("hand_r") + V(3, 12, 0);
    vector<Shot> sh = {{90, 0, c, 60}, {-90, 0, c, 60}, {0, 89, c, 60}, {180, 5, c, 90}}; picture(M, inks(), sh, 560, 560, 4, O + "gripcheck.ppm"); return 0;
}
