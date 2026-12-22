// Where every joint of the Vielle is, and how a stance becomes a placed set of parts.
// Source/Dustwake/Vielle.cpp does the same sums in the game. Change both together.
// Body space: x ahead, y right, z up, centimetres, origin in the middle of the sound box.
enum Part_ { BOX, RUMP, LID, WHEEL, CRANK, NECK, HEAD, JAW, ARMUPPER, ARMLOWER, ARMHAND, PALM, THIGH, SHIN, SPIKE, PEG, STRING, PARTS };
static const char* PART[PARTS] = {"box", "rump", "lid", "wheel", "crank", "neck", "head", "jaw", "armupper", "armlower", "armhand", "palm", "thigh", "shin", "spike", "peg", "string"};

namespace J {
static const V Axle(46, 0, -8), Hub(-13, 12, 1), Waist(-29, 0, 13), Neck(33, 0, 50), Shoulder(10, 12, 43);  // shoulder and hub: right side
static const V Fore(22, 35, 21), Hind(-24, 33, 4), Lid(-45, 0, 8);                                          // Hind and Lid are measured from the waist hinge
static const V Crown(-4.5f, 0, 9), JawAt(2.2f, 0, -6.6f), Chin(4.7f, 0, -5.75f), Palate(7, 0, -6.3f);                                // in the head; Chin in the jaw is where the strings cross the bridge
static const float Thigh = 86, Shin = 134, Spike = 44, Throat = 118, Upper = 52, Lower = 49, Grip = 9.5f, Throw = 17, Drum = 36;
static const float HandIn = 11, HandOut = 21;                                                               // the two hands along the crank handle, from the hub
static const int Bones = 13;                                                                                // vertebrae, each a little smaller than the one before
}

inline Pose spin(V at, float pitch, float yaw, float roll) {  // the engine's rotator: pitch lifts the nose, yaw turns right, roll leans right
    float p = pitch * PI / 180, y = yaw * PI / 180, r = roll * PI / 180, sp = std::sin(p), cp = std::cos(p), sy = std::sin(y), cy = std::cos(y), sr = std::sin(r), cr = std::cos(r);
    Pose o; o.t = at; o.m[0] = V(cp * cy, cp * sy, sp); o.m[1] = V(sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp); o.m[2] = V(-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp); return o;
}
inline Pose operator*(const Pose& a, const Pose& b) { Pose o; for (int k = 0; k < 3; k++) o.m[k] = a.dir(b.m[k]); o.t = a.out(b.t); return o; }
inline Pose shift(V at) { Pose o; o.t = at; return o; }
inline Pose bone(V at, V to, V side) { Pose o; o.t = at; o.m[0] = unit(to - at); o.m[1] = unit(side - o.m[0] * dot(side, o.m[0])); o.m[2] = cross(o.m[0], o.m[1]); return o; }  // x runs along the bone
inline V bend(V a, V b, float l1, float l2, V pole) {  // the middle joint of two bones
    V d = b - a; float D = clampf(len(d), std::fabs(l1 - l2) + .5f, l1 + l2 - .5f); V z = unit(d); pole = unit(pole - z * dot(pole, z)); float x = (l1 * l1 + D * D - l2 * l2) / (2 * D); return a + z * x + pole * std::sqrt(max(l1 * l1 - x * x, 0.f));
}

// The neck: a curve of fixed length from the chest to the crown. When the head comes closer it has to buckle like a heron's.
inline float vertebra(int i) { return 1 - .5f * i / (J::Bones - 1); }
inline vector<Pose> spine(V a, V b, V leave, V arrive, V side) {
    const int N = 40; V p[N + 1]; float lo = 2, hi = J::Throat * 1.6f, run[N + 1];
    auto lay = [&](float h) { V c = a + leave * h, d = b - arrive * h; run[0] = 0; for (int i = 0; i <= N; i++) { float t = i / float(N), u = 1 - t; p[i] = a * (u * u * u) + c * (3 * u * u * t) + d * (3 * u * t * t) + b * (t * t * t); if (i) run[i] = run[i - 1] + len(p[i] - p[i - 1]); } return run[N]; };
    for (int k = 0; k < 14; k++) { float h = (lo + hi) * .5f; if (lay(h) < J::Throat) lo = h; else hi = h; } lay((lo + hi) * .5f);
    vector<Pose> o; float all = 0, at = 0; for (int i = 0; i < J::Bones; i++) all += vertebra(i); auto on = [&](float s) { s *= run[N] / all; int i = 1; while (i < N && run[i] < s) i++; return mix(p[i - 1], p[i], (s - run[i - 1]) / max(run[i] - run[i - 1], 1e-4f)); };
    for (int i = 0; i < J::Bones; i++) { float s = vertebra(i); o.push_back(bone(on(at), on(at + s), side)); at += s; } return o;
}
inline float boneLength() { float all = 0; for (int i = 0; i < J::Bones; i++) all += vertebra(i); return J::Throat / all; }

struct Stance {
    V at = V(0, 0, 90); float pitch = 0, yaw = 0, roll = 0, flex = 0;      // flex: how far the case hinges at the waist; above 0 the hind part hangs lower
    V foot[4] = {V(44, 70, 0), V(24, -70, 0), V(-78, 64, 0), V(-100, -64, 0)};  // fore right, fore left, hind right, hind left
    float wide = 46;                                                       // how far the knees point out instead of back, degrees
    V crown = V(100, 0, 170); float nod = 0, face = 0, tilt = 0;           // where the neck holds the head, and the head's pitch, yaw and roll in the world
    float hood = .3f;                                                      // the neck leaves the chest leaning back (above 0) or ahead
    float crank = 40, wheel = 0, jaw = 6, lid = 8, out = 1;                // degrees; out: 1 while the crank is drawn out to wind
    V grab; float reach = 0;                                               // the left hand lets go and goes there
};
struct Placed { int part; Pose f; V grow = V(1.f); };

inline vector<Placed> stand(const Stance& s) {
    vector<Placed> o; Pose B = spin(s.at, s.pitch, s.yaw, s.roll), R = B * spin(J::Waist, -s.flex, 0, 0); V side = B.m[1], up = B.m[2], fwd = B.m[0];
    o.push_back({BOX, B}); o.push_back({RUMP, R}); o.push_back({LID, R * spin(J::Lid, s.lid, 0, 0)}); o.push_back({WHEEL, B * spin(J::Axle, s.wheel, 0, 0)});
    Pose C = B * spin(J::Hub + V(0, 3.5f * s.out, 0), s.crank, 0, 0); o.push_back({CRANK, C});
    // neck: rises off the chest, curls over and holds the head by its open crown
    Pose H = spin(V(), s.nod, s.face, s.tilt); H.t = s.crown - H.dir(J::Crown); V n0 = B.out(J::Neck), way = s.crown - n0; o.push_back({HEAD, H}); Pose Jw = H * spin(J::JawAt, -s.jaw, 0, 0); o.push_back({JAW, Jw});
    float each = boneLength(), level = sat(1.6f - 1.6f * way.z / 90); auto neck = spine(n0, s.crown, unit(up - fwd * s.hood), unit(H.m[2] * -mix(.95f, .35f, level) + H.m[0] * mix(.35f, .9f, level)), side);
    for (int i = 0; i < J::Bones; i++) { float g = vertebra(i) * each / 10, sy = i & 1 ? -1.f : 1.f; o.push_back({NECK, neck[i], V(g)}); if (i > 0 && i < 11) o.push_back({PEG, neck[i] * spin(V(5 * g, 0, 1.2f * g), 0, 0, -24 * sy), V(g, g * sy, g)}); }
    // arms: both hands stay on the one handle, whatever it costs the elbows
    for (int k = 0; k < 2; k++) {
        float sy = k ? -1.f : 1.f, loose = k ? s.reach : 0; V sh = B.out(V(J::Shoulder.x, J::Shoulder.y * sy, J::Shoulder.z)), grip = C.out(V(J::Throw, k ? J::HandOut : J::HandIn, 0)), pole = k ? up * .8f - fwd * .5f - side * .35f : up * .9f - fwd * .25f + side * .3f, along, wrist, el;
        if (loose > 0) { grip = mix(grip, s.grab, loose); pole = mix(pole, up * .5f - side * .8f, loose); }
        float most = J::Upper + J::Lower - 2, slide = 0; along = unit(grip - sh);
        for (int i = 0; i < 4; i++) { along = unit(loose > 0 ? along : along - side * dot(along, side)); wrist = grip - along * J::Grip; V to = wrist - sh; slide = max(len(to) - most, 0.f); el = bend(sh, slide > 0 ? sh + unit(to) * most : wrist, J::Upper, J::Lower, pole); along = grip - el; }
        V end = slide > 0 ? el + unit(wrist - el) * J::Lower : wrist, hinge = unit(cross(unit(end - el), unit(el - sh))); if (dot(hinge, side) < 0) hinge = -hinge;
        o.push_back({ARMUPPER, bone(sh, el, hinge), V(1, sy, 1)}); o.push_back({ARMLOWER, bone(el, end, hinge), V(1, sy, 1)});
        if (slide > 1) { V way2 = unit(wrist - end); o.push_back({STRING, bone(end - way2 * 6, wrist, side), V(len(wrist - end) + 6, 3.2f, 3.2f)}); }  // the hand slides out on a rod
        if (loose > .15f) o.push_back({PALM, bone(wrist, grip, unit(side - up * .4f)), V(1, sy, 1)}); else o.push_back({ARMHAND, bone(wrist, grip, side), V(1, sy, 1)});
    }
    for (int i = 0; i < 4; i++) {
        float sy = i & 1 ? -1.f : 1.f, w = s.wide * PI / 180; const Pose& P = i < 2 ? B : R; V h = P.out((i < 2 ? J::Fore : J::Hind) * V(1, sy, 1)), f = s.foot[i], k = bend(h, f, J::Thigh, J::Shin + J::Spike, up * .4f - fwd * std::cos(w) + side * (sy * std::sin(w)));
        V out = unit(cross(unit(f - k), unit(k - h))); if (dot(out, side) < 0) out = -out;  // the knee's hinge
        Pose T = bone(h, k, out), S = bone(k, f, out); o.push_back({THIGH, T, V(1, sy, 1)}); o.push_back({SHIN, S, V(1, sy, 1)}); o.push_back({SPIKE, S * shift(V(J::Shin, 0, 0)), V(1, sy, 1)});
    }
    // strings: from the bridge in the jaw to the wheel, a short run over the wheel, then under the top edge of the box
    for (int i = 0; i < 6; i++) {
        float y = (i < 3 ? i - 4.f : i - 1.f) * 1.0f; V chin = Jw.out(J::Chin + V(0, (i - 2.5f) * 1.2f, .06f * (i - 2.5f) * (i - 2.5f))), c = B.in(chin) - J::Axle; float D = len(c.x, c.z), a = std::atan2(c.z, c.x) + std::acos(clampf(J::Drum / D, 0, 1)); V t = B.out(J::Axle + V(J::Drum * std::cos(a), y, J::Drum * std::sin(a))), e = B.out(J::Axle + V(-9, y, J::Drum - .6f));
        V pin = H.out(J::Palate + V(0, (i - 2.5f) * .8f, 0)); o.push_back({STRING, bone(pin, chin, side), V(len(chin - pin), 1, 1)}); o.push_back({STRING, bone(chin, t, side), V(len(t - chin), 1, 1)}); o.push_back({STRING, bone(t, e, side), V(len(e - t), 1, 1)});
    }
    return o;
}

// The stances it is judged by.
inline Stance creeping() { Stance s; s.at = V(0, 0, 64); s.pitch = 4; s.flex = -4; s.foot[0] = V(74, 82, 0); s.foot[1] = V(6, -90, 0); s.foot[2] = V(-118, 76, 0); s.foot[3] = V(-52, -84, 0); s.wide = 52; s.crown = V(106, 38, 112); s.hood = .1f; s.nod = 6; s.face = -10; s.tilt = 26; s.crank = 70; s.jaw = 4; s.lid = 4; return s; }
inline Stance listening() { Stance s; s.at = V(0, 0, 106); s.pitch = 7; s.roll = -4; s.flex = 7; s.foot[0] = V(22, 68, 0); s.foot[1] = V(60, -56, 54); s.foot[2] = V(-70, 66, 0); s.foot[3] = V(-98, -64, 0); s.wide = 34; s.crown = V(84, 34, 196); s.hood = .2f; s.nod = -4; s.face = 30; s.tilt = 34; s.crank = 128; s.jaw = 0; s.lid = 3; return s; }
inline Stance winding() { Stance s; s.at = V(0, 0, 106); s.pitch = 15; s.flex = 14; s.foot[0] = V(52, 74, 0); s.foot[1] = V(38, -76, 0); s.foot[2] = V(-78, 66, 0); s.foot[3] = V(-92, -66, 0); s.crown = V(94, -26, 192); s.hood = .5f; s.nod = -10; s.face = 8; s.tilt = -30; s.crank = 250; s.jaw = 14; s.lid = 24; return s; }
inline Stance charging() { Stance s; s.at = V(0, 0, 112); s.pitch = -3; s.flex = -11; s.foot[0] = V(150, 58, 30); s.foot[1] = V(118, -58, 62); s.foot[2] = V(-176, 52, 8); s.foot[3] = V(-206, -52, 34); s.wide = 34; s.crown = V(104, 0, 180); s.hood = .8f; s.nod = -4; s.tilt = 9; s.crank = 15; s.out = 0; s.jaw = 24; s.lid = 38; return s; }
inline Stance shredding() { Stance s; s.at = V(0, 0, 118); s.pitch = 17; s.flex = 20; s.foot[0] = V(126, 78, 0); s.foot[1] = V(112, -82, 58); s.foot[2] = V(-66, 62, 0); s.foot[3] = V(-88, -62, 0); s.crown = V(98, 16, 218); s.hood = .35f; s.nod = -44; s.face = -4; s.tilt = 20; s.crank = 200; s.out = 0; s.jaw = 30; s.lid = 46; return s; }
inline Stance folded() { Stance s; s.at = V(0, 0, 74); s.pitch = 2; s.foot[0] = V(62, 62, 0); s.foot[1] = V(4, -64, 0); s.foot[2] = V(-112, 60, 0); s.foot[3] = V(-56, -62, 0); s.wide = 38; s.crown = V(116, 10, 122); s.hood = .3f; s.nod = 4; s.face = 5; s.tilt = 24; s.crank = 320; s.jaw = 2; s.lid = 2; return s; }
inline Stance reaching() { Stance s = folded(); s.at = V(0, 0, 84); s.pitch = 7; s.foot[0] = V(46, 64, 0); s.foot[1] = V(20, -64, 0); s.foot[2] = V(-86, 60, 0); s.foot[3] = V(-70, -62, 0); s.crown = V(110, 26, 168); s.hood = .3f; s.nod = -6; s.face = -8; s.tilt = 38; s.grab = V(212, -22, 96); s.reach = 1; return s; }
