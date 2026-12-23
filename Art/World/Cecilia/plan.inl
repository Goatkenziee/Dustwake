// plan.inl: the building, in metres. x east, y south, z up. The map and its reasons are in LEVEL_SAINT_CECILIA.md
#pragma once
const float UP = 4.8f;    // upper floor
const float ROOF = 6.0f;  // the terrace over the laundry, and the chapel behind it
inline float B(int k) { return -64.373f + 4.05333f * k; }  // middle of a bay: the whole house stands on one grid, ribs and columns lie between the bays
inline void lay_out() {
    // ---- ground floor, west to east
    room("Bay", -105, -10, -93.6f, 10, 0, 6.4f, BAY); at("Bay").open = 1;
    room("Admissions", -93, -12, -67, 12, 0, 11.6f, HALL); at("Admissions").texel = 9;
    room("Registry", -93, -21.6f, -80, -12.4f, 0, 4.2f, OFFICE); room("Waiting", -79.6f, -21.6f, -67, -12.4f, 0, 4.2f, WARD);
    room("Matron", -93, 12.4f, -81, 21.6f, 0, 4.2f, OFFICE); room("Porters", -80.6f, 12.4f, -67, 21.6f, 0, 4.2f, OFFICE);
    room("Throat", -66.4f, -2.2f, -5.6f, 2.2f, 0, 4.2f, CORRIDOR, 3.4f); at("Throat").texel = 5.5f;
    room("Court", -66.2f, -21.6f, -30, -2.8f, 0, 10.6f, COURT); at("Court").texel = 13;
    room("DayRoom", -29.4f, -21.6f, -13, -2.6f, 0, 4.2f, WARD); room("Kitchen", -12.6f, -12, -5.6f, -2.6f, 0, 4.2f, CLINIC); room("NightOffice", -12.6f, -21.6f, -5.6f, -12.4f, 0, 4.2f, OFFICE);
    room("NorthWay", -93, -26, -5.6f, -22, 0, 4.2f, CORRIDOR, 3.4f); room("Ward1", -92.6f, -37.4f, -68, -26.4f, 0, 4.2f, WARD); room("Ward2", -67.6f, -37.4f, -43, -26.4f, 0, 4.2f, WARD); room("Ward3", -42.6f, -37.4f, -18, -26.4f, 0, 4.2f, WARD);
    room("StairNW", -99.4f, -33, -93.4f, -22, 0, 9, STAIRS); room("StairNE", -15.68f, -36.6f, -7.68f, -26.4f, 0, 9, STAIRS);
    room("PassN", B(3) - 1.2f, 2.6f, B(3) + 1.2f, 4.95f, 0, 2.6f, PASSAGE); room("PassS", B(3) - 1.2f, 19.85f, B(3) + 1.2f, 21.6f, 0, 2.6f, PASSAGE); at("PassN").open = 8; at("PassS").open = 4;
    room("Theatre", B(3) - 7.6f, 4.8f, B(3) + 7.6f, 20, 0, 10.9f, THEATRE); at("Theatre").open = 15; at("Theatre").bare = 3;
    room("Scrub", -66.4f, 2.6f, -60.4f, 21.6f, 0, 4.2f, CLINIC); room("XRay", -43.6f, 2.6f, -32, 12, 0, 4.2f, CLINIC); room("Records", -43.6f, 12.4f, -32, 21.6f, 0, 4.2f, OFFICE);
    room("Dispensary", -31.6f, 2.6f, -13, 21.6f, 0, 4.2f, CLINIC); room("Linen", -12.6f, 2.6f, -5.6f, 12, 0, 4.2f, OFFICE); room("LiftLobby", -12.6f, 12.4f, -5.6f, 21.6f, 0, 4.2f, STAIRS);
    room("SouthWay", -93, 22, -5.6f, 26, 0, 4.2f, DARKWAY, 3.4f); room("Mortuary", -92.6f, 26.4f, -76, 38, 0, 4, MORGUE); room("Autopsy", -75.6f, 26.4f, -65, 38, 0, 4, MORGUE);
    room("Laundry", -64.6f, 26.4f, -42, 41, 0, 5.4f, WASHROOM); room("Boiler", -41.6f, 26.4f, -16.1f, 41, 0, 10.4f, FURNACE); at("Boiler").texel = 9; room("StairSE", -15.68f, 26.4f, -7.68f, 36.6f, 0, 9, STAIRS);
    // ---- upper floor
    room("MiddleUp", -66.4f, -2.2f, -5.6f, 2.2f, UP, 4, UPSTAIRS); at("MiddleUp").bare = 2; room("LinkN", B(-4) - 2, -21.6f, B(-4) + 2, -12.4f, UP, 3.2f, UPSTAIRS); room("LinkS", B(-4) - 2, 12.4f, B(-4) + 2, 21.6f, UP, 3.2f, UPSTAIRS);
    room("NorthUp", -93, -26, -5.6f, -22, UP, 4, UPSTAIRS); room("SouthUp", -93, 22, -5.6f, 26, UP, 4, UPSTAIRS);
    for (int i = 0; i < 12; i++) { float x = -92.6f + 3.4f * i; room(("Cell" + std::to_string(i + 1)).c_str(), x, -31, x + 3, -26.4f, UP, 3.2f, CELL); }
    room("Nursery", -51.6f, -37.4f, -28, -26.4f, UP, 4, NURSERY); room("QuietRoom", -92.6f, 26.4f, -80, 38, UP, 5.6f, QUIET); room("Labs", -79.6f, 26.4f, -65, 36, UP, 4, LAB);
    room("RingN", B(3) - 1, 2.6f, B(3) + 1, 4.95f, UP, 2.4f, PASSAGE); room("RingS", B(3) - 1, 19.85f, B(3) + 1, 21.6f, UP, 2.4f, PASSAGE); at("RingN").open = 8; at("RingS").open = 4;
    room("Terrace", -64.6f, 26.4f, -42, 41, ROOF, 3.4f, ROOFTOP); at("Terrace").texel = 13; room("Chapel", -55.6f, 41.4f, -28, 56, ROOF, 9, CHAPEL);
    // ---- the halls
    room("Sorting", -5, -28, 25, 28, 0, 13, SORTING); at("Sorting").texel = 13;
    room("Stacks", 25.6f, -38, 105, 38, 0, 12.5f, STACKS); at("Stacks").texel = 16;
    room("Dock", 40, -47, 90, -38.6f, 0, 6, BAY); at("Dock").open = 4; at("Dock").texel = 14; room("CoalYard", -4, 28.6f, 14, 42, 0, 9, COURT); at("CoalYard").texel = 14;

    // ---- openings: where a wall is, both rooms beside it are cut
    door(ARCH, -93.3f, 0, 0, 3.0f, 3.2f); door(COURTWIN, -93.3f, -7); door(COURTWIN, -93.3f, 7); for (float y : {-7.f, 0.f, 7.f}) door(COURTWIN, -93.3f, y, 6.2f, 2.0f, 3.6f);  // bay and the tall west windows
    door(ARCH, -66.7f, 0); for (float y : {-12.2f, 12.2f}) for (int k : {-5, -3}) door(DOUBLE, B(k), y);                                                                      // admissions
    for (int k : {0, 1, 2, 3, 5, 6, 7, 8}) { door(COURTWIN, B(k), -2.5f); door(COURTWIN, B(k), -21.8f); door(COURTWIN, B(k), -2.5f, UP); door(COURTWIN, B(k), -21.8f, UP); }     // round the court
    door(DOUBLE, B(4), -2.5f); door(DOUBLE, B(4), -21.8f); door(COURTWIN, B(4), -2.5f, UP); door(COURTWIN, B(4), -21.8f, UP);
    door(DOUBLE, B(11), -2.4f); door(SINGLE, B(14), -2.4f); door(DOUBLE, B(0), 2.4f); door(DOUBLE, B(3), 2.4f, 0, 2.0f, 2.5f); door(DOUBLE, B(7), 2.4f); door(DOUBLE, B(10), 2.4f); door(SINGLE, B(14), 2.4f); door(ARCH, -5.3f, 0);  // the Throat
    door(DOUBLE, B(-5), -21.8f); door(DOUBLE, B(-2), -21.8f); door(DOUBLE, B(10), -21.8f); door(SINGLE, B(14), -21.8f); door(DOUBLE, B(-4), -26.2f); door(DOUBLE, B(2), -26.2f); door(DOUBLE, B(8), -26.2f); door(DOUBLE, B(13), -26.2f); door(DOUBLE, -93.2f, -24); door(ARCH, -5.3f, -24);  // north corridor
    for (int w = 0; w < 3; w++) for (int i = 0; i < 7; i++) door(WARDWIN, -92.6f + 25 * w + 1.9f + 3.47f * i, -37.7f);
    door(DOUBLE, -67.8f, -32); door(DOUBLE, -42.8f, -32); door(SINGLE, -16.8f, -28.2f); door(COURTWIN, -99.7f, -29.4f, 2.7f, 1.7f, 4.4f); door(COURTWIN, B(13), -36.9f, 2.7f, 2.0f, 4.4f); door(COURTWIN, B(13), 36.9f, 2.7f, 2.0f, 4.4f);  // tall windows light the stairs
   
    for (float y : {-18.5f, -13.5f, -8.5f}) door(WARDWIN, -29.7f, y); for (float y : {-19.5f, -14.6f}) door(WARDWIN, -66.6f, y); door(SINGLE, -12.8f, -6); door(SINGLE, -12.8f, -17); door(SINGLE, -9, -12.2f); door(SINGLE, -79.8f, -17);
    door(DOUBLE, B(-5), 21.8f); door(DOUBLE, B(-2), 21.8f); door(DOUBLE, B(0), 21.8f); door(DOUBLE, B(3), 21.8f, 0, 2.0f, 2.5f); door(DOUBLE, B(7), 21.8f); door(DOUBLE, B(11), 21.8f); door(SINGLE, B(14), 21.8f);  // south corridor
    door(DOUBLE, B(-5), 26.2f); door(DOUBLE, B(-2), 26.2f); door(ARCH, B(2), 26.2f); door(ARCH, B(9), 26.2f); door(DOUBLE, B(13), 26.2f); door(ARCH, -5.3f, 24); door(SINGLE, -80.8f, 17); door(SINGLE, -37.8f, 12.2f); door(SINGLE, -12.8f, 17); door(SINGLE, -9.2f, 12.2f);
    door(DOUBLE, -75.8f, 32); door(DOUBLE, -64.8f, 32); door(ARCH, -41.8f, 34); door(GOODS, -92.9f, 32, 0, 3.0f, 3.2f);
    door(ARCH, B(-4), -12.2f, UP, 2.4f, 2.6f); door(ARCH, B(-4), 12.2f, UP, 2.4f, 2.6f); door(DOUBLE, B(-4), -21.8f, UP, 2.0f, 2.5f); door(DOUBLE, B(-4), 21.8f, UP, 2.0f, 2.5f); door(ARCH, -66.7f, 0, UP, 2.6f, 2.8f);  // upstairs
    door(DOUBLE, B(3), 2.4f, UP, 1.8f, 2.4f); door(DOUBLE, B(3), 21.8f, UP, 1.8f, 2.4f); door(ARCH, -5.3f, 0, UP, 2.6f, 2.8f);
    for (int i = 0; i < 12; i++) { float x = -92.6f + 3.4f * i + 1.5f; door(CELLDOOR, x, -26.2f, UP); door(HATCH, x, -31.3f, UP, .8f, .7f)->sill = 200; }
    door(DOUBLE, B(6), -26.2f, UP); door(DOUBLE, B(13), -26.2f, UP); door(DOUBLE, -93.2f, -24, UP); door(ARCH, -5.3f, -24, UP, 2.6f, 2.8f); for (int i = 0; i < 6; i++) door(WARDWIN, -51.6f + 2.3f + 3.8f * i, -37.7f, UP);
    door(DOUBLE, B(-5), 26.2f, UP); door(DOUBLE, B(-2), 26.2f, UP); door(DOUBLE, B(13), 26.2f, UP); door(ARCH, -5.3f, 24, UP, 2.6f, 2.8f); for (int i = 0; i < 4; i++) door(WARDWIN, -77.4f + 3.4f * i, 36.3f, UP); door(DOUBLE, B(2), 26.2f, ROOF, 1.8f, 2.4f); door(ARCH, -49, 41.2f, ROOF, 2.0f, 2.8f);
    door(GOODS, 25.3f, -17); door(GOODS, 25.3f, 0, 0, 6, 6.4f); door(GOODS, 25.3f, 17); door(GOODS, 5, 28.3f, 0, 3.6f, 4); door(GAP, 25.3f, -4, 6, 1.6f, 2.4f); door(GAP, 25.3f, 4, 6, 1.6f, 2.4f);  // halls
    for (float x : {48.f, 62.f, 76.f}) door(GOODS, x, -38.3f); door(GOODS, 105.3f, 34.5f, 0, 4.2f, 4.6f); for (int i = 0; i < 7; i++) { door(HIGHWIN, -3 + 4.f * i, -28.3f); if (i > 4) door(HIGHWIN, -3 + 4.f * i, 28.3f); } for (float y : {-20.f, -14.f, -8.f, 8.f, 14.f, 20.f}) door(HIGHWIN, -5.3f, y, 1.2f);
    for (float x : {-25.6f, -21.3f, -17.9f}) door(HIGHWIN, x, 41.3f, -2, 1.9f); for (int i = 0; i < 5; i++) door(COURTWIN, -53 + 5.6f * i, 56.3f, ROOF + 1, 1.5f, 4.2f);

    for (auto& d : doors) for (const char* n : {"Boiler", "Chapel"}) { bool lo = d.a < 0 && d.b >= 0 && rooms[d.b].name == n, hi = d.b < 0 && d.a >= 0 && rooms[d.a].name == n; if (hi) d.pb = d.pa + 30; if (lo) d.pa = d.pb - 30; }  // these two have thinner walls: other rooms stand close
    // ---- broken floors: middle corridor into the Throat, nursery into ward 3
    auto ragged = [](float x, float y, float a, float b, int seed) { Poly p; for (int i = 0; i < 13; i++) { float t = 2 * PI * i / 13, k = .82f + .30f * Hash(i, seed, 5); p.push_back({(x + a * k * std::cos(t)) * 100, (y + b * k * std::sin(t)) * 100}); } Poly h; for (size_t i = 0; i < p.size(); i++) h.push_back(p[i]); for (bool go = true; go;) { go = false; for (size_t i = 0; i < h.size(); i++) { size_t n = h.size(); if (turnof(h[i] - h[(i + n - 1) % n], h[(i + 1) % n] - h[i]) <= 0) { h.erase(h.begin() + i); go = true; break; } } } return h; };
    holes.push_back({ragged(-46.6f, .2f, 2.0f, 1.45f, 3), 300, 500}); holes.push_back({ragged(-18.4f, -.3f, 1.8f, 1.35f, 8), 300, 500}); holes.push_back({ragged(-33.5f, -32.6f, 3.0f, 2.5f, 12), 300, 500});
    holes.push_back({span(-86.5f * 100, -550, -73.5f * 100, 550), 1100, 1200}); holes.push_back({span(400, -900, 1600, 900), 1250, 1350});  // lanterns
    // ---- where water comes in
    for (auto& r : rooms) { float a = (r.hi.x - r.lo.x) * (r.hi.y - r.lo.y) * 1e-4f; int n = r.style == QUIET ? 0 : min(26, int(1.5f + a / (r.style == DARKWAY || r.style == UPSTAIRS || r.style == MORGUE ? 14 : r.style == STACKS || r.style == SORTING ? 90 : 26))); for (int i = 0; i < n; i++) { int q = int(r.seed.x * 7 + r.seed.y * 3); float u = Hash(i, q, 1), v = Hash(i, q, 2), k = Hash(i, q, 3), g = Hash(i, q, 4); if (k < .55f) { if (g < .25f) u = .01f; else if (g < .5f) u = .99f; else if (g < .75f) v = .02f; else v = .98f; } r.leaks.push_back({mix(r.lo.x, r.hi.x, u), mix(r.lo.y, r.hi.y, v), 45 + 95 * Hash(i, q, 5), .35f + .65f * Hash(i, q, 6)}); } }
    for (auto& h : holes) if (h.z1 < 600) { P2 c; for (auto& p : h.shape) c = c + p * (1.f / h.shape.size()); for (auto& r : rooms) if (c.x > r.lo.x && c.x < r.hi.x && c.y > r.lo.y && c.y < r.hi.y && r.lo.z < h.z1 && r.hi.z > h.z0) r.leaks.push_back({c.x, c.y, 210, 1}); }
}
