// Two shapes that belong to everything the Choir built: the hole of a violin and a bell. (The old workshop has them in wear.inl.)
#pragma once
inline float fhole(float x, float z) {
    static const vector<V> c = Spline({V(.95f, 2.65f, 0), V(.62f, 3.45f, 0), V(-.02f, 2.95f, 0), V(-.16f, 1.2f, 0), V(0, 0, 0), V(.16f, -1.2f, 0), V(.02f, -2.95f, 0), V(-.62f, -3.45f, 0), V(-.95f, -2.65f, 0)}, 4);
    float w = .17f + .27f * std::exp(-z * z * .16f), d = Curve(V(x, z, 0), c, w); d = min(d, len(x - .98f, z - 2.45f) - .60f); d = min(d, len(x + .98f, z + 2.45f) - .74f); return min(d, Box2(x, z, .92f, .10f, .05f));
}
inline float bellShape(V q, float r, float h) {  // mouth down at z=0, crown at z=h, hollow
    float t = sat(q.z / h), prof = r * (.50f + .50f * std::pow(1 - t, 2.6f)) * (t > .86f ? std::sqrt(max(1 - sqrtf(max(t - .86f, 0.f) / .14f) * .75f, .02f)) : 1.f), rr = len(q.x, q.y); float o = max((rr - prof) * .82f, max(-q.z, q.z - h)); return max(o, -max((rr - prof) * .82f + .09f * r, q.z - h * .86f));
}
