// The forge's example and its material board: one sculpted tile in sixteen materials.
#include "forge.inl"
using namespace forge;

int main(int argc, char** argv) {
    Forge f("demo", argc, argv); f.budget[0] = 30000; f.budget[1] = 8000; f.budget[2] = 2500; int board = f.part("board");
    vector<std::pair<const char*, Coat>> all = {
        {"RAW STEEL", [](const Spot& s, Matter& k) { k = raw_steel(s); }}, {"PHOSPHATE", [](const Spot& s, Matter& k) { k = phosphate(s); }}, {"BLUED", [](const Spot& s, Matter& k) { k = blued(s); }}, {"HEAT", [](const Spot& s, Matter& k) { k = hot_steel(s, ramp(-1.9f, 1.9f, s.p.x - std::round(s.p.x / 5) * 5)); }},
        {"BRONZE", [](const Spot& s, Matter& k) { k = bronze(s); }}, {"COPPER", [](const Spot& s, Matter& k) { k = copper(s, .25f); }}, {"VERDIGRIS", [](const Spot& s, Matter& k) { k = copper(s, .75f); }}, {"ENAMEL", [](const Spot& s, Matter& k) { k = enamel(s, V(.42f, .37f, .28f), .5f); }},
        {"OLIVE", [](const Spot& s, Matter& k) { k = enamel(s, V(.085f, .088f, .050f), .4f, V(.16f, .05f, .03f), .45f); }}, {"WALNUT", [](const Spot& s, Matter& k) { k = walnut(s); }}, {"BAKELITE", [](const Spot& s, Matter& k) { k = bakelite(s); }}, {"RUBBER", [](const Spot& s, Matter& k) { k = rubber(s); }},
        {"LEATHER", [](const Spot& s, Matter& k) { k = leather(s); }}, {"TAPE", [](const Spot& s, Matter& k) { k = tape(s, V(0, 1, 0)); }}, {"CERAMIC", [](const Spot& s, Matter& k) { k = ceramic(s); }}, {"SOOT", [](const Spot& s, Matter& k) { k = hot_steel(s, .5f); soot(k, s, ramp(2, -1.5f, s.p.x - 15)); }}};
    for (int i = 0; i < 16; i++) {
        V c(i % 4 * 5.f, i / 4 * -5.f, 0); auto name = std::make_shared<Mark>(c + V(0, 0, .6f), V(-1, 0, 0), V(0, 1, 0), .055f); name->text(all[i].first, 0, -1.78f, .30f, 1).press();
        Fn base = [=](V p) { V q = p - c; float d = Box(q, V(2.1f, 2.1f, .6f), 0) ; d = max(d, (std::fabs(q.x) + std::fabs(q.y) - 3.7f) * .7071f); V b(q.x + .7f, q.y - .5f, q.z - .6f); d = Us(d, Cyl(b, .75f, .72f, .05f), .22f); d = D(d, len(b.x, b.y) - .30f); d = max(d, .22f - len(q.x - 1.15f, max(std::fabs(q.y - .35f) - .8f, 0.f)) + max(q.z * -1, 0.f)); return max(d, -(max(std::fabs(q.y + 1.15f) - .05f, .52f - q.z))); };
        Fn chamfered = [=](V p) { V q = p - c; float d = base(p); return max(d, max(max((std::fabs(q.x) + q.z - 2.66f) * .7071f, (std::fabs(q.y) + q.z - 2.66f) * .7071f), -5.f)); };
        string n = all[i].first; auto look = all[i].second; f.add(board, n, c - V(2.3f, 2.3f, .75f), c + V(2.3f, 2.3f, 1.5f), .03f, chamfered).detail([=](V p) { V q = p - c; float d = cut_in(chamfered(p), (*name)(p), .035f); V s(q.x + .7f, q.y - .5f, q.z - 1.35f); return d + .006f * grit(p * 1.1f) * sat(1 - std::fabs(q.z - .6f) * 8); }).paint([=](const Spot& s, Matter& k) { look(s, k); grime(k, s, .5f); ink(k, s, (*name)(s.p) + .012f, V(.55f, .50f, .40f), .7f); });
    }
    f.shots = {{"board", V(7.5f, -31, 20), V(7.5f, -8.6f, 0), 40}, {"metals", V(7.5f, -17, 8), V(7.5f, -3.6f, 0), 58}, {"others", V(7.5f, -27, 8), V(7.5f, -13.6f, 0), 58}};
    return f.run();
}
