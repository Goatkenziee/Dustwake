// s_wheel.inl: the wheels that ropes run over, shared by the ways out.
#pragma once
#include "s_common.inl"

// A cast wheel with a groove for a rope. Its rim is hollow, so is the space between hub and rim.
static void sheave(Kit& k, V p, V axis, float r, float w, int spokes, float hub) {
    auto h = k.into(aim(p, axis, sideways(axis))); const float g = min(w * .34f, r * .16f), in = r - g * 2.6f; k.lathe({{in, -w * .36f}, {r - g * .9f, -w * .42f}, {r, -w * .5f}, {r - g * .1f, -w * .34f}, {r - g, 0}, {r - g * .1f, w * .34f}, {r, w * .5f}, {r - g * .9f, w * .42f}, {in, w * .36f}, {in, -w * .36f}}, k.sides(r > 40 ? 44 : 26), .12f); k.lathe({{0, -w * .74f}, {hub * .82f, -w * .74f}, {hub, -w * .6f}, {hub, w * .6f}, {hub * .82f, w * .74f}, {0, w * .74f}}, k.sides(18), .3f);
    for (int i = 0; i < spokes; i++) { float a = 2 * PI * (i + .5f) / spokes; V o(std::cos(a), std::sin(a), 0); if (r > 40) k.bar(rect(w * .5f, w * .22f), o * (hub * .8f), o * (in + .6f), .4f, EZ); else k.rod(o * (hub * .8f), o * (in + .5f), w * .16f, k.sides(8), 0, 0); }
}
