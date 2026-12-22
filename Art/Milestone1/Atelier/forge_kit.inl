// Forge kit: the edges a machinist makes, and the hardware every machine needs. Centimetres.

inline float sq_(float x) { return x * x; }
// ---- edges. c is the width of a chamfer, r of a rounding.
inline float In(float x, float a, float b) { return max(a - x, x - b); }                                                             // between a and b
inline float Bev(float a, float b, float c) { return max(max(a, b), (a + b + c) * .70711f); }                                        // both, chamfered where they meet
inline float Rnd(float a, float b, float r) { return min(max(a + r, b + r), 0.f) + len(max(a + r, 0.f), max(b + r, 0.f)) - r; }      // both, rounded where they meet
inline float Cut(float a, float b, float c) { return Bev(a, -b, c); }                                                                // a without b, with a broken rim
inline float Rect(float x, float y, float bx, float by) { x = std::fabs(x) - bx; y = std::fabs(y) - by; return min(max(x, y), 0.f) + len(max(x, 0.f), max(y, 0.f)); }
inline float Cube(V p, V b, float c) { V q = ab(p) - b; return max(max(q.x, max(q.y, q.z)), (max(q.x + q.y, max(q.y + q.z, q.x + q.z)) + c) * .70711f); }
inline float RodX(V p, float y, float z, float r, float a, float b, float c) { return Bev(len(p.y - y, p.z - z) - r, In(p.x, a, b), c); }
inline float RodY(V p, float x, float z, float r, float a, float b, float c) { return Bev(len(p.x - x, p.z - z) - r, In(p.y, a, b), c); }
inline float RodZ(V p, float x, float y, float r, float a, float b, float c) { return Bev(len(p.x - x, p.y - y) - r, In(p.z, a, b), c); }
inline float Rod(V p, V a, V b, float r, float c) { V d = b - a; float l = len(d); d = d / l; V q = p - a; float h = dot(q, d); return Bev(len(q - d * h) - r, std::fabs(h - l * .5f) - l * .5f, c); }
inline float Slab(V p, const vector<V>& outline, float half, float c) { return Bev(Poly2(p.x, p.z, outline), std::fabs(p.y) - half, c); }  // a plate seen from the side, outline in x and z
inline float Six(float x, float y, float r) { x = std::fabs(x); y = std::fabs(y); return max(x * .866025f + y * .5f, y) - r; }           // hexagon, r = half the spanner width
inline float Helix(V p, float R, float wire, float pitch, float turns) {  // a wound wire along z, starting at z = 0
    float a = std::atan2(p.y, p.x) / (2 * PI), z = p.z / pitch - a, k = clampf(std::round(z), a < 0 ? 1.f : 0.f, std::floor(turns - a)); float s = 1 / std::sqrt(1 + sq_(pitch / (2 * PI * R))); return len(len(p.x, p.y) - R, (z - k) * pitch * s) - wire;
}
inline vector<V> helix_line(const Pose& f, float R, float pitch, float turns, int steps = 24) { vector<V> o; int n = int(turns * steps); for (int i = 0; i <= n; i++) { float a = i * 2 * PI / steps; o.push_back(f.out(V(R * std::cos(a), R * std::sin(a), pitch * i / steps))); } return o; }
inline float weave(float x) { x = x - std::floor(x); return std::fabs(x * 2 - 1); }                                                    // 0..1..0 triangle wave
inline float knurl(float along, float around, float pitch) { return max(weave((along + around) / pitch), weave((along - around) / pitch)); }  // 1 in the grooves
inline float cast_skin(V p) { return grit(p * 13, 301) * .0045f + cloud(p * 2.7f, 3, 302) * .010f; }                                    // add to a cast shape's detail
inline float dings(V p, float much, float size = 1) { float n = grit(p * (1.15f / size), 311) + .45f * grit(p * (2.7f / size), 312); return ramp(.55f, .95f, n) * much; }  // add to any detail: soft dents
inline float machined(float x, float pitch, float deep) { return (weave(x / pitch) - .5f) * deep; }                                   // tool marks across x

// ---- hardware. Local z points out of the surface, which lies at z = 0.
enum Head { ROUND, CHEESE, NUT, HEX, RIVET, SOCKET };
inline float head(V q, float r, int kind, bool fine) {
    float rho = len(q.x, q.y);
    if (kind == ROUND || kind == RIVET) { float h = r * (kind == ROUND ? .62f : .5f), R = (r * r + h * h) / (2 * h); float d = max(len(q - V(0, 0, h - R)) - R, -.12f - q.z); d = Bev(d, rho - r, r * .06f); if (fine && kind == ROUND) d = Cut(d, max(std::fabs(q.y) - r * .13f, h * .42f - q.z), .008f); return d; }
    if (kind == CHEESE || kind == SOCKET) { float h = r * (kind == CHEESE ? .72f : 1.05f), d = Bev(rho - r, In(q.z, -.12f, h), r * .11f); if (kind == CHEESE) { if (fine) d = Cut(d, max(std::fabs(q.y) - r * .14f, h * .45f - q.z), .008f); } else { d = Cut(d, max(Six(q.x, q.y, r * .50f), h * .38f - q.z), .012f); if (fine) d += .010f * (1 - knurl(q.z, std::atan2(q.y, q.x) * r, .07f)) * sat((h * .85f - q.z) * 40) * sat((rho - r * .9f) * 60); } return d; }
    float h = r * (kind == NUT ? 1.0f : .72f), d = max(Six(q.x, q.y, r), In(q.z, .07f, h)); d = max(d, (rho - r * 1.10f + (q.z - h) * 1.7f) * .507f); d = max(d, (rho - r * 1.13f - (q.z - .07f) * 1.7f) * .507f); d = min(d, Bev(rho - r * 1.32f, In(q.z, -.10f, .075f), .015f));
    if (kind == NUT) { float s = Bev(rho - r * .52f, In(q.z, -.1f, h * 1.42f), .035f); if (fine) s += .012f * weave(q.z / .05f + std::atan2(q.y, q.x) / (2 * PI)) * sat((q.z - h) * 30); d = min(d, s); } return d;
}
struct Screws {
    vector<Pose> at; float r; int kind; V lo, hi;
    Screws(vector<Pose> a, float r, int kind, uint32_t seed = 1) : at(std::move(a)), r(r), kind(kind) { lo = V(1e9f); hi = V(-1e9f); for (auto& q : at) { float t = chance(seed) * 2 * PI; V x = q.m[0] * std::cos(t) + q.m[1] * std::sin(t); q.m[1] = cross(q.m[2], x); q.m[0] = x; lo = mn(lo, q.t - V(r * 1.9f + .1f)); hi = mx(hi, q.t + V(r * 1.9f + .1f)); } }
    int near_(V p) const { int b = 0; float d = 1e18f; for (size_t i = 0; i < at.size(); i++) { float e = len2(p - at[i].t); if (e < d) { d = e; b = int(i); } } return b; }
    float operator()(V p, bool fine = false) const { return head(at[near_(p)].in(p), r, kind, fine); }
};
inline Pose on(V at, V out, V up = V(0, 0, 1)) { return aim(at, out, std::fabs(dot(unit(out), unit(up))) > .95f ? V(1, 0, 0) : up); }        // a place on a surface facing `out`

struct Cord {  // a cable or hose along a smooth line; asks where on it a point lies
    vector<V> c, u; vector<float> l; float r; V lo, hi;
    Cord(const vector<V>& keys, float r, int steps = 8, bool smooth = true) : r(r) { c = smooth ? Spline(keys, steps) : keys; l.assign(c.size(), 0); u.resize(c.size()); V up(.3f, .2f, 1); lo = V(1e9f); hi = V(-1e9f); for (size_t i = 0; i < c.size(); i++) { if (i) l[i] = l[i - 1] + len(c[i] - c[i - 1]); V t = unit(c[min(i + 1, c.size() - 1)] - c[i ? i - 1 : 0]); up = unit(up - t * dot(up, t)); u[i] = up; lo = mn(lo, c[i] - V(r * 1.4f + .1f)); hi = mx(hi, c[i] + V(r * 1.4f + .1f)); } }
    float length() const { return l.back(); }
    float operator()(V p, float* along = nullptr, float* turn_ = nullptr) const {
        float best = 1e18f, h = 0; size_t b = 0; for (size_t i = 0; i + 1 < c.size(); i++) { V d = c[i + 1] - c[i], q = p - c[i]; float t = sat(dot(q, d) / len2(d)), e = len2(q - d * t); if (e < best) { best = e; b = i; h = t; } }
        if (along) *along = mix(l[b], l[b + 1], h); if (turn_) { V d = unit(c[b + 1] - c[b]), q = p - mix(c[b], c[b + 1], h), x = unit(mix(u[b], u[b + 1], h)); x = unit(x - d * dot(x, d)); *turn_ = std::atan2(dot(q, cross(d, x)), dot(q, x)); } return std::sqrt(best) - r;
    }
    float ends(V p) const { return max(dot(p - c[0], unit(c[0] - c[1])), dot(p - c.back(), unit(c.back() - c[c.size() - 2]))); }          // cut it square: max(cord, ends)
    static float braid(float along, float turn, float r, float pitch) { float a = along / pitch, t = turn / (2 * PI) * std::round(2 * PI * r / pitch), s = a + t, d = a - t; float over = std::sin(PI * s) * std::sin(PI * d) > 0 ? 1.f : 0.f; return mix(1 - sq_(weave(s) * 1.0f), 1 - sq_(weave(d) * 1.0f), over) * .5f + .5f * over; }
};
inline float bead(V p, const vector<V>& line, float r) { float a, d = Curve(p, line, 0, &a); return d - r * (.82f + .30f * std::fabs(std::sin(a * PI / (r * 1.15f))) + .1f * grit(p * 9, 321)); }   // a weld laid by hand
