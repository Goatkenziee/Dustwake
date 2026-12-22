// What the Vielle is made of. Coats for the Forge: each looks at a spot and answers with colour, roughness, metal and height.
// The Forge is tuned for things the size of a gun, so the machine is handed over at a quarter of its size: one unit is UNIT cm.
const float UNIT = 4;
inline float frac(float v) { return v - std::floor(v); }

// Straight-grained softwood or figured maple. `along` is the way the fibres run. fresh 1: broken yesterday, 0: grey with age.
inline Matter timber(const Spot& s, V along, V light, V dark, float fresh = .4f, float flame = 0) {
    V p = s.p * UNIT, a = unit(along), b = unit(cross(a, V(.23f, .31f, 1))), c = cross(a, b); float x = dot(p, a), y = dot(p, b), z = dot(p, c), bow_ = cloud(V(x * .035f, y * .16f, z * .16f), 3, 321);
    float t = frac(z * 2.7f + y * .35f + bow_ * 2.2f), line = t < .8f ? std::pow(t / .8f, 2.6f) : (1 - t) / .2f, fine = grit(V(x * .30f, y * 9, z * 9), 322), m = cloud(p * .32f, 4, 323);
    float curl = flame * (.5f + .5f * std::sin(x * 3.1f + 2.2f * grit(V(x * .2f, y * .55f, z * .55f), 324) + y * .4f)); Matter k = matter(mix(light, dark, sat(line * .62f + .22f * fine + .12f)) * (1 + .16f * m) * (1 - .34f * curl), .56f + .10f * fine - .14f * curl + .06f * m, 0);
    k.high = -line * .0022f + fine * .0010f; float old = sat(1 - fresh + .35f * m); k.col = mix(k.col, V(.115f, .098f, .080f) * (1 - .4f * line), old * .62f); return k;
}
// Black lacquer over a red ground over wood. A hundred years have shrunk it into plates; the plates curl, and some are gone.
inline Coat lacquer(V along = V(1, 0, 0), float hurt = .45f, float gloss = .15f) {
    return [=](const Spot& s, Matter& k) {
        V p = s.p * UNIT, w = p + V(grit(p * .42f, 304), grit(p * .42f, 305), grit(p * .42f, 306)) * .9f; float n = cloud(p * .085f, 4, 301), m = cloud(p * .5f, 4, 302), f = grit(p * 5.2f, 303), tired = ramp(-.42f, .52f, n + (hurt - .45f) * 1.7f), px = s.px * UNIT;
        Pebble a = pebbles(w / 3.3f, 31), b = pebbles(w / .82f, 32); float da = (a.b - a.a) * 1.65f, db = (b.b - b.a) * .41f, t = max(px * .75f, .026f), wide = ramp(t * 2.1f, t * .5f, da) * ramp(.08f, .42f, tired), hair_ = ramp(t * 1.7f, t * .3f, db) * ramp(.38f, .8f, tired + .35f * m) * .85f; wide *= min(1.f, .055f / t); hair_ *= min(1.f, .030f / t); float crack = max(wide, hair_);
        k = matter(mix(V(.0170f, .0152f, .0146f), V(.036f, .027f, .021f), ramp(-.25f, .75f, n + .5f * m)), gloss + .10f * ramp(-.3f, .6f, n + .3f * m) + .05f * max(m, 0.f) + .02f * f, 0); k.high = .0115f + ramp(.55f, .04f, da) * ramp(.3f, .85f, tired) * .0045f + ramp(.2f, .03f, db) * ramp(.5f, .9f, tired) * .0016f + .0009f * grit(p * 1.6f, 307);
        float cut = max(scratch(s, 1.1f, .010f, .45f, .15f, 2.2f, 31), scratch(s, .42f, .007f, .4f, 1.1f, 3, 32) * .55f); k.rough += .20f * cut; k.col = mix(k.col, V(.085f, .072f, .062f), .45f * cut); k.high -= .0012f * cut;
        uint32_t h = b.id ^ 0x5bd1e995u; float flake = chance(h) < .22f * ramp(.80f, 1.25f, tired + .35f * m) ? ramp(t * .2f, t * 1.1f, db) : 0, wear = max(s.edge, 0.f) * .80f + max(s.bend, 0.f) * .55f + m * .34f + f * .07f + (tired - .5f) * .34f + (hurt - .45f) * .5f;
        float lost = max(max(ramp(.60f, .67f, wear), flake), crack * .85f), bare = max(ramp(.80f, .88f, wear), flake * ramp(.62f, .5f, chance(h) + .35f * m));
        Matter red = matter(V(.155f, .036f, .021f) * (1 + .30f * m + .16f * f) * (1 - .5f * crack), .72f); float hi = k.high; lay(k, red, lost); hi = mix(hi, .0052f, lost); Matter wood = timber(s, along, V(.36f, .235f, .135f), V(.17f, .095f, .050f), .25f); lay(k, wood, bare); k.high = mix(hi, wood.high, bare) - crack * .0035f;
        float rim = ramp(.46f, .60f, wear) * (1 - lost); k.rough += .12f * rim; k.col = mix(k.col, V(.060f, .030f, .022f), .4f * rim); grime(k, s, .55f, .35f); dusting(k, s, .10f + .5f * ramp(-.15f, .5f, cloud(p * .11f, 4, 308)), V(.21f, .185f, .155f));
    };
}
// Forged iron: hammer facets, scale, rust in the corners, bright where parts rub.
inline Coat wrought(float rust = .35f, float worn = .35f, V along = V(1, 0, 0)) {
    return [=](const Spot& s, Matter& k) {
        V p = s.p * UNIT; float n = cloud(p * .16f, 4, 331), m = cloud(p * .7f, 4, 332), f = grit(p * 4.1f, 333), g = grit(p * 11.f, 334); k = matter(V(.088f, .080f, .074f) * (1 + .28f * n + .14f * f), .50f + .10f * m + .07f * g, .82f); k.high = m * .0030f + g * .0007f;
        float red = ramp(.32f, .95f, rust + .55f * m + .3f * n + hollow(s) * .4f - max(s.edge, 0.f) * .3f); lay(k, matter(mix(V(.155f, .066f, .030f), V(.070f, .034f, .021f), ramp(-.3f, .5f, f + m)) * (1 + .3f * g), .86f), red * .85f); k.high += red * (.0022f * f + .0012f * g);
        float a = rubbed(s, worn), l = scratch(s, .8f, .008f, .3f * worn, .3f, 2.8f, 33); Matter b = raw_steel(s, along, .4f); b.high = 0; lay(k, b, max(a * .9f, l * .6f)); grime(k, s, .5f, .7f); dusting(k, s, .4f, V(.24f, .20f, .165f));
    };
}
inline Coat brassy(float worn = .35f, float green = .28f) { return [=](const Spot& s, Matter& k) { k = bronze(s, worn, green); k.col = k.col * V(1.08f, 1.02f, .80f); grime(k, s, .6f, .5f); dusting(k, s, .35f, V(.24f, .20f, .165f)); }; }
inline Coat steely(float dull = .3f, V along = V(1, 0, 0)) { return [=](const Spot& s, Matter& k) { k = raw_steel(s, along, dull); grime(k, s, .55f, .7f); }; }
inline Coat wooden(V along, V light, V dark, float fresh = .4f, float flame = 0, float dirt = .6f) { return [=](const Spot& s, Matter& k) { k = timber(s, along, light, dark, fresh, flame); grime(k, s, dirt, .2f); dusting(k, s, dirt * .7f, V(.27f, .235f, .195f)); }; }
inline Coat ebony(V along) { return [=](const Spot& s, Matter& k) { k = timber(s, along, V(.036f, .027f, .022f), V(.013f, .011f, .010f), 1); V p = s.p * UNIT; k.rough = .30f + .12f * ramp(-.3f, .6f, cloud(p * .4f, 4, 341)); k.high *= .5f; float a = rubbed(s, .4f); k.rough = mix(k.rough, .2f, a * .6f); k.col = k.col * (1 + .8f * a); grime(k, s, .5f, .3f); dusting(k, s, .5f, V(.27f, .235f, .195f)); }; }

// Glazed porcelain with a hundred years of hairlines in it. `ink_` paints on top of the clay and under the glaze.
inline Coat china(function<void(V, const Spot&, Matter&)> ink_ = nullptr, V clay = V(.665f, .622f, .560f), float gloss = .17f, float hurt = .5f) {
    return [=](const Spot& s, Matter& k) {
        V p = s.p * UNIT; float n = cloud(p * .16f, 4, 351), m = cloud(p * .75f, 4, 352), px = s.px * UNIT, t = max(px * .6f, .010f); k = matter(clay * (1 + .05f * n + .03f * m), gloss + .09f * ramp(-.2f, .6f, n) + .03f * m, 0); k.high = .0010f * grit(p * .8f, 353);
        if (ink_) ink_(p, s, k); V w = p + V(grit(p * .9f, 354), grit(p * .9f, 355), grit(p * .9f, 356)) * .45f; Pebble a = pebbles(w / 1.9f, 35), b = pebbles(w / .55f, 36); float da = (a.b - a.a) * .95f, db = (b.b - b.a) * .27f, tired = ramp(-.35f, .5f, n + .3f * m + hurt - .5f);
        float line = max(ramp(t * 1.9f, t * .3f, da) * ramp(.15f, .5f, tired), ramp(t * 1.5f, t * .2f, db) * ramp(.45f, .85f, tired) * .6f * min(1.f, .012f / t)) * min(1.f, .022f / t); line *= ramp(-.15f, .5f, cloud(p * .24f, 3, 359) + (hurt - .5f)) * .85f + .15f; k.col = mix(k.col, V(.125f, .090f, .062f), line * .58f); k.rough += .20f * line; k.high -= .0010f * line;
        float stain = ramp(.10f, .62f, m + n * .5f + hollow(s) * .55f) * .5f; k.col = mix(k.col, k.col * V(.62f, .52f, .40f), stain); float chip = ramp(.80f, .86f, max(s.edge, 0.f) * .95f + max(s.bend, 0.f) * .4f + m * .3f + grit(p * 3.4f, 357) * .12f); lay(k, matter(V(.60f, .565f, .51f) * (1 + .06f * grit(p * 9, 358)), .78f), chip * .9f); k.high -= chip * .003f;
        grime(k, s, .5f, .25f); dusting(k, s, .30f, V(.25f, .215f, .175f)); float cut = scratch(s, .7f, .006f, .25f, .8f, 3, 35); k.col = mix(k.col, V(.20f, .17f, .14f), .3f * cut);
    };
}
// Rosin: a white crust that turns to amber where it has melted, over whatever is underneath.
inline Coat rosin(function<Matter(const Spot&)> under, function<float(V)> much) {
    return [=](const Spot& s, Matter& k) { V p = s.p * UNIT; k = under(s); float m = cloud(p * .9f, 4, 361), f = grit(p * 6.5f, 362), n = cloud(p * .25f, 3, 363), a = ramp(-.12f, .22f, much(p) - .5f + .42f * m + .16f * f + .2f * n), melt = ramp(.25f, .6f, n + .4f * m); lay(k, matter(mix(V(.66f, .62f, .545f), V(.36f, .20f, .075f), melt * .8f) * (1 + .10f * f), mix(.90f, .34f, melt)), a * .92f); k.high += a * (.0035f + .0030f * f + .0018f * m); };
}
// White kid leather, stuffed and sewn, gone the colour of old teeth.
inline Coat kid(V col = V(.36f, .285f, .205f), float worn = .4f) {
    return [=](const Spot& s, Matter& k) { V p = s.p * UNIT; Spot q = s; q.p = p * .55f; k = leather(q, col, worn); k.high *= .8f; float n = cloud(p * .3f, 4, 371); k.col = mix(k.col, k.col * V(.45f, .36f, .28f), ramp(.05f, .6f, n + hollow(s) * .5f) * .7f); k.rough = .58f + .1f * n; grime(k, s, .7f, .3f); };
}
inline Coat hideblack(float worn = .5f) { return [=](const Spot& s, Matter& k) { Spot q = s; q.p = s.p * UNIT * .6f; k = leather(q, V(.040f, .026f, .019f), worn); grime(k, s, .5f, .4f); dusting(k, s, .6f, V(.27f, .235f, .195f)); }; }
inline Coat ember(V col, float core) { return [=](const Spot& s, Matter& k) { k = matter(col, .4f, 0); k.glow = core; }; }
