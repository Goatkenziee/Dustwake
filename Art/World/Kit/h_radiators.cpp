// h_radiators.cpp: cast iron radiators, four columns, 76 high.
//   kit.sh h_radiators [spp=8] [nolook] [tell]
#include "h_common.inl"

static const float PITCH = 6.1f, LOW = 14, TOP = 67.5f;  // from section to section; height of the two hubs
static void section(Kit& k, bool foot) {
    if (k.level == 2) { k.box(V(-2.2f, -10.2f, foot ? 0.f : 11.5f), V(2.2f, 10.2f, 70.8f), 0); return; } const int L = k.level;
    for (float y : {-8.5f, -2.85f, 2.85f, 8.5f}) {  // the outer columns grow out of the round ends of the hubs, the inner ones hardly show
        vector<Hoop> h; auto ring = [&](float z, float r) { h.push_back({V(0, y, z), V(2.15f * r, 0, 0), V(0, 1.72f * r, 0)}); }; const bool out = std::fabs(y) > 5;
        if (out && !L) { ring(LOW - 1.6f, 1.0f); ring(LOW + .4f, 1.42f); ring(LOW + 2.6f, 1.33f); ring(LOW + 6, 1.05f); ring(LOW + 11, 1); ring(TOP - 11, 1); ring(TOP - 6, 1.05f); ring(TOP - 2.6f, 1.33f); ring(TOP - .4f, 1.42f); ring(TOP + 1.6f, 1.0f); }
        else { ring(LOW + 1, out ? 1.3f : 1.45f); ring(LOW + 7, 1); ring(TOP - 7, 1); ring(TOP - 1, out ? 1.3f : 1.45f); } loft(k, h, out ? 9 : 6);
    }
    for (float z : {LOW, TOP}) { size_t n = k.v.size(); { auto h = k.into(aim(V(0, 0, z), Y, X)); const float r = z == TOP ? 3.2f : 2.9f; if (L) k.lathe({{0, -11}, {r * .8f, -10.4f}, {r, -8.6f}, {r, 8.6f}, {r * .8f, 10.4f}, {0, 11}}, 9); else k.lathe({{0, -11.5f}, {r * .45f, -11.2f}, {r * .75f, -10.5f}, {r * .94f, -9.4f}, {r, -8.1f}, {r, 8.1f}, {r * .94f, 9.4f}, {r * .75f, 10.5f}, {r * .45f, 11.2f}, {0, 11.5f}}, 11); } k.warp([=](V p) { return V(p.x * .84f, p.y, p.z); }, n); }
    for (float z : {LOW, TOP}) { auto h = k.into(axes(V(0, 0, z), Y, Z, X)); for (int s : {-1, 1}) { auto g = k.into(axes(V(), X, Y, Z * float(s))); k.lathe({{3.0f, 1.6f}, {2.75f, PITCH / 2 - .06f}}, L ? 7 : 9); } }
    if (foot) for (int s : {-1, 1}) { vector<Hoop> h; auto ring = [&](float y, float z, float x, float d) { h.push_back({V(0, s * y, z), V(x, 0, 0), V(0, d, 0)}); }; ring(8.4f, LOW, 2.5f, 2.6f); ring(8.5f, LOW - 4, 2.15f, 2.0f); ring(8.9f, 5.6f, 1.65f, 1.5f); ring(9.4f, 2.7f, 1.75f, 1.6f); ring(9.9f, 1.3f, 2.4f, 2.5f); ring(10.1f, .4f, 2.6f, 2.9f); ring(10.1f, 0, 2.4f, 2.7f); loft(k, h, 10); }
}
static void radiator(Kit& k, int n, int tint, bool wheel) {
    const int L = k.level; const float end = n * PITCH / 2; Kit mid(L), foot(L); mid.use(PAINT, tint, .35f); foot.use(PAINT, tint, .45f);
    section(mid, false); section(foot, true);
    for (int i = 0; i < n; i++) { bool e = i == 0 || i == n - 1; k.add(e ? foot : mid, axes(V(-end + (i + .5f) * PITCH, vary(0, .12f, i, n), vary(0, .06f, i, 3)), X * (i % 2 ? -1.f : 1.f), Y * (i % 2 ? -1.f : 1.f), Z)); }
    if (L == 2) { k.use(IRON).rod(V(end + 6, 0, 0), V(end + 6, 0, 19), 1.6f, 6); k.rod(V(-end - 6, 0, 0), V(-end - 6, 0, 17), 1.6f, 6); return; }
    auto nut = [&](V a, V b, float across, int n_ = 6) { auto h = k.into(lay(a, b)); k.prism(circle(across / std::sqrt(3.f), n_), 0, len(b - a), .14f); };
    for (int s : {-1, 1}) {  // plugs, unions, valve bodies, tails through the floor
        const float x = s * end; auto P = [&](float a, float z) { return V(x + s * a, 0, z); }; k.use(PAINT, tint, .5f); nut(P(-.1f, TOP), P(1.4f, TOP), 5.0f); if (s > 0) nut(P(1.4f, TOP), P(2.5f, TOP), 2.6f, 4); nut(P(-.1f, LOW), P(1.4f, LOW), 5.0f);
        k.use(BRASS, 0, .75f).rod(P(1.2f, LOW), P(4.5f, LOW), 1.5f, 12); nut(P(2.0f, LOW), P(3.7f, LOW), 4.2f); auto h = k.into(at(x + s * 6, 0, 0));
        k.lathe({{0, 9}, {2.1f, 9}, {2.1f, 10.4f}, {1.75f, 10.8f}, {2.2f, 12}, {2.3f, 14.2f}, {2.0f, 16}, {1.7f, 16.6f}, {1.7f, 17.3f}, {0, 17.3f}}, 16, .1f); nut(V(0, 0, 8.0f), V(0, 0, 9.4f), 4.4f); nut(V(0, 0, 16.9f), V(0, 0, 18.6f), 3.2f);
        k.use(PAINT, tint, .8f).rod(V(0, 0, .3f), V(0, 0, 8.2f), 1.35f, 12); k.use(IRON, 0, .8f).lathe({{3.6f, 0}, {3.4f, .35f}, {1.9f, 1.1f}, {1.4f, 1.15f}}, 18, .08f);
        k.use(STEEL, 0, .5f).rod(V(0, 0, 18.4f), V(0, 0, s > 0 ? 21.6f : 19.6f), .55f, 8); if (s < 0) { k.use(BRASS, 0, .6f).lathe({{1.25f, 18.4f}, {1.25f, 20.2f}, {.8f, 20.9f}, {0, 21}}, 14, .1f); continue; }
        if (!wheel) { k.box(V(-.33f, -.33f, 21.4f), V(.33f, .33f, 22.6f), .06f); continue; }  // only the square is left
        Ring r; const int N = L ? 20 : 40; for (int i = 0; i < N; i++) { float a = 2 * PI * i / N; float q = 3.5f + .32f * std::cos(a * 6); r.push_back({q * std::cos(a), q * std::sin(a)}); } auto g = k.into(at(0, 0, 21) * spin(V(), Z, 17)); vector<Ring> gaps; if (!L) for (int i = 0; i < 3; i++) { Ring w; arc(w, {}, 2.6f, i * 120 + 14.f, i * 120 + 106.f, 6); arc(w, {}, 1.25f, i * 120 + 98.f, i * 120 + 22.f, 3); gaps.push_back(w); }
        k.use(PAINT, BLACK, .4f).prism(r, 0, 1.35f, .28f, gaps); k.lathe({{1.15f, 1.3f}, {1.0f, 1.9f}, {0, 1.95f}}, 12, .1f); k.use(BRASS); k.bolt(V(0, 0, 1.9f), Z, 1.0f, .5f);
    }
    k.use(BRASS, 0, .6f); nut(V(-end - 1.3f, 0, TOP), V(-end - 2.3f, 0, TOP), 2.2f); k.rod(V(-end - 2.2f, 0, TOP), V(-end - 3.2f, 0, TOP), .75f, 10, .08f); k.box(V(-end - 4.0f, -.28f, TOP - .28f), V(-end - 3.1f, .28f, TOP + .28f), .05f); k.rod(V(-end - 2.7f, 0, TOP - .5f), V(-end - 2.7f, 0, TOP - 1.5f), .28f, 8);  // bleed screw
    k.use(IRON, 0, .7f); { float x = -end + PITCH * (n / 2); k.rod(V(x, -10.5f, TOP - 4.4f), V(x, -16, TOP - 4.4f), .5f, 8); auto h = k.into(aim(V(x, -16, TOP - 4.4f), Y, Z)); k.lathe({{2.2f, 0}, {2.0f, .4f}, {.8f, .7f}}, 14, .08f); auto g = k.into(at(0, 0, 5.4f)); k.box(V(-.7f, -2.2f, 0), V(.7f, 2.2f, .4f), .08f); }  // stay to the wall
}

int main(int argc, char** argv) {
    Shop shop(argc, argv); auto dust = [](V p, V n) { return .45f * ease(20, 0, p.z) + .6f * sat(n.z) * ease(55, 64, p.z) * (.4f + .6f * Noise(p * .3f)); }; auto rub = [](V p, V n) { return ease(58, 69, p.z) * sat(n.y * .8f + .45f) * sat(.25f + 1.6f * Noise(p * .22f)) + .8f * ease(8, 1, p.z) * sat(.2f + Noise(p * .4f)); };
    const string how = " x along the wall, origin on the floor in the middle, the wall is at y -16, front towards +y. Pipe tails go into the floor";
    shop.piece("h_radiator_8", [](Kit& k) { radiator(k, 8, CREAM, true); }, "cast iron radiator, 8 sections." + how, "", 14, dust, rub);
    shop.piece("h_radiator_14", [](Kit& k) { radiator(k, 14, GREY, false); }, "cast iron radiator, 14 sections, valve wheel gone." + how, "", 14, dust, rub);
    if (shop.has("h_radiator_8") && shop.has("h_radiator_14")) {
        Stage s; s.ground().wall_x(0, 40, -200, 200, 300, {}); s.put_in(shop.made["h_radiator_8"], at(-85, 16, 0)).put_in(shop.made["h_radiator_14"], at(45, 16, 0)).someone(V(120, 40, 0), 200);
        shop.photo("radiators", s, {{V(10, 270, 160), V(0, 0, 62), 52}, {V(-20, 95, 95), V(-75, 14, 38), 46}, {V(-25, 62, 45), V(-56, 16, 14), 44}, {V(-150, 70, 90), V(-105, 14, 60), 40}}, 760, 640);
    }
    return 0;
}
