// export.inl: hands the finished building to Unreal (Art/World/world.py reads Saved/World/cecilia.json).
#pragma once
inline void quat(V x, V y, V z, float q[4]) {  // the same convention as FQuat(FMatrix): rows are the axes
    float M[3][3] = {{x.x, x.y, x.z}, {y.x, y.y, y.z}, {z.x, z.y, z.z}}, tr = M[0][0] + M[1][1] + M[2][2];
    if (tr > 0) { float s = std::sqrt(tr + 1); q[3] = s * .5f; s = .5f / s; q[0] = (M[1][2] - M[2][1]) * s; q[1] = (M[2][0] - M[0][2]) * s; q[2] = (M[0][1] - M[1][0]) * s; }
    else { int i = M[1][1] > M[0][0] ? 1 : 0; if (M[2][2] > M[i][i]) i = 2; int j = (i + 1) % 3, k = (j + 1) % 3; float s = std::sqrt(M[i][i] - M[j][j] - M[k][k] + 1); q[i] = s * .5f; s = .5f / s; q[3] = (M[j][k] - M[k][j]) * s; q[j] = (M[i][j] + M[j][i]) * s; q[k] = (M[i][k] + M[k][i]) * s; }
}
inline int room_at(V p) { int best = -1; float bv = 1e30f; for (int i = 0; i < int(rooms.size()); i++) { auto& r = rooms[i]; if (p.x < r.lo.x - 45 || p.y < r.lo.y - 45 || p.z < r.lo.z - 60 || p.x > r.hi.x + 45 || p.y > r.hi.y + 45 || p.z > r.hi.z + 60) continue; float v = (r.hi.x - r.lo.x) * (r.hi.y - r.lo.y) * (r.hi.z - r.lo.z); if (v < bv) { bv = v; best = i; } } return best; }
inline void export_json(const vector<Shell>& shells) {
    FILE* f = fopen("Saved/World/cecilia.json", "wb"); fprintf(f, "{\"rooms\":[\n");
    for (size_t i = 0; i < rooms.size(); i++) { auto& r = rooms[i]; fprintf(f, "{\"name\":\"%s\",\"lo\":[%.1f,%.1f,%.1f],\"hi\":[%.1f,%.1f,%.1f],\"map\":%d,\"open\":%s}%s\n", r.name.c_str(), r.lo.x, r.lo.y, r.lo.z, r.hi.x, r.hi.y, r.hi.z, shells[i].size, r.roofless ? "true" : "false", i + 1 < rooms.size() ? "," : ""); }
    fprintf(f, "],\"spots\":[\n"); bool first = true; int dead = 0;
    for (auto& s : spots) { V a[3]; float k[3]; for (int i = 0; i < 3; i++) { k[i] = len(s.at.m[i]); a[i] = s.at.m[i] / max(k[i], 1e-6f); } if (dot(cross(a[0], a[1]), a[2]) < 0) { a[2] = -a[2]; k[2] = -k[2]; } float q[4]; quat(a[0], a[1], a[2], q); int on = 1; if (s.piece.rfind("tube_", 0) == 0 || s.piece == "lamp_cage" || s.piece == "lamp_pendant" || s.piece == "desklamp" || s.piece == "s_lamp_high" || s.piece == "c_cage" || s.piece == "h_lightbox" || s.piece == "tv_b") { on = 0; for (auto& l : lights) if (l.kind != "day" && l.kind != "jars" && len2(l.at - s.at.t) < 240.f * 240.f) on = l.moving ? 2 : max(on, 1); dead += !on; }
        fprintf(f, "%s[\"%s\",%d,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f,%.4f,%d]", first ? "" : ",\n", s.piece.c_str(), room_at(s.at.t + V(0, 0, 20)), s.at.t.x, s.at.t.y, s.at.t.z, q[0], q[1], q[2], q[3], k[0], k[1], k[2], on); first = false; }
    fprintf(f, "],\"lights\":[\n"); first = true;
    for (auto& l : lights) { V y = unit(l.x), z = cross(l.n, y); float q[4]; quat(l.n, y, z, q); float c = max(l.power.x, max(l.power.y, l.power.z)); fprintf(f, "%s[\"%s\",%d,%.2f,%.2f,%.2f,%.5f,%.5f,%.5f,%.5f,%.1f,%.1f,%.4f,%.4f,%.4f,%.4f,%.0f,%d]", first ? "" : ",\n", l.kind.c_str(), room_at(l.at), l.at.x, l.at.y, l.at.z, q[0], q[1], q[2], q[3], len(l.x) * 2, len(l.y) * 2, l.power.x / c, l.power.y / c, l.power.z / c, c, l.reach, int(l.moving)); first = false; }
    fprintf(f, "],\"views\":[\n"); for (size_t i = 0; i < VIEWS.size(); i++) { auto& v = VIEWS[i]; fprintf(f, "{\"name\":\"%s\",\"eye\":[%.1f,%.1f,%.1f],\"yaw\":%.1f,\"pitch\":%.1f,\"fov\":%.1f,\"light\":%.3f}%s\n", v.name.c_str(), v.eye.x * 100, v.eye.y * 100, v.eye.z * 100, v.yaw, v.pitch, v.fov, v.light, i + 1 < VIEWS.size() ? "," : ""); }
    fprintf(f, "],\"sun\":[%.4f,%.4f,%.4f]}\n", sun_at.x, sun_at.y, sun_at.z); fclose(f);
    // The recipe table for the materials, one line each.
    f = fopen("Saved/World/surfaces.txt", "wb"); for (int i = 0; i < SURFACES; i++) { auto& s = SURF[i]; fprintf(f, "%d %s %s %g %g %g %g %g %d %s %g %g %g %g %g %g\n", i, s.name, s.a, s.sa, s.ta.x, s.ta.y, s.ta.z, s.ka, s.turn, s.b, s.sb, s.tb.x, s.tb.y, s.tb.z, s.kb, s.gloss); } fclose(f);
    printf("export: %zu rooms, %zu pieces (%d dead lamps), %zu lights\n", rooms.size(), spots.size(), dead, lights.size());
}
