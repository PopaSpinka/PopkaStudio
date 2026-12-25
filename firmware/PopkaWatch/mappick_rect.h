// mappick_rect.h — the GPS map's look and theme picked on the 7-inch board (24 Dec 2026): one screen, everything at once —
// the three looks above, the eight themes below, round pictures (mappick.h's). A swipe up on the map opens it, a tap puts
// it on and the map comes back. What is on — a blue ring and a tick. The layer's p2 is not read here: always both.
// Included from gpsmap.h's end on a rectangle (HAS_MAPPICK).
#define MP_S 282  // a picture's side

extern const uint8_t mp_night_px[], mp_day_px[], mp_neon_px[], mp_roadster_px[], mp_fallout_px[], mp_cyber_px[], mp_gtanight_px[],
    mp_gtaday_px[], mp_wide_px[], mp_tilt_px[];
extern const uint16_t mp_night_pal[256], mp_day_pal[256], mp_neon_pal[256], mp_roadster_pal[256], mp_fallout_pal[256],
    mp_cyber_pal[256], mp_gtanight_pal[256], mp_gtaday_pal[256], mp_wide_pal[256], mp_tilt_pal[256];
extern const HaloFont mp_t22;
struct MpPic { const uint8_t *px; const uint16_t *pal; };  // (native 565)
static const MpPic MP_THEME[gm::TH_N] = {{mp_night_px, mp_night_pal}, {mp_day_px, mp_day_pal}, {mp_neon_px, mp_neon_pal},
    {mp_roadster_px, mp_roadster_pal}, {mp_fallout_px, mp_fallout_pal}, {mp_cyber_px, mp_cyber_pal},
    {mp_gtanight_px, mp_gtanight_pal}, {mp_gtaday_px, mp_gtaday_pal}};
static const uint8_t MP_LOOKS[3] = {gm::LK_ROAD, gm::LK_WIDE, gm::LK_TILT};
static const char *const MP_LOOK_NAME[3] = {"Road", "Wide", "Tilt"};
#define MP_N (3 + gm::TH_N)  // the looks, then the themes

struct MpRun { float a, s, vx, vy; uint32_t seen; };
static MpRun mp_run;
static bool mp_go = false;
static uint32_t mp_go_at = 0;
PW_COLD(uint16_t, mp_pal, [MP_N][256]);  // (the pictures' colours as bright as the screen is now: made as that changes)
static int mp_pal_a = -1, mp_pal_road = -1;

static float mp_x(int i) { return i < 3 ? CX + (i - 1) * 270 : CX + (i - 3 - (gm::TH_N - 1) / 2.0f) * 122; }
static float mp_y(int i) { return i < 3 ? 158 : 446; }
static float mp_r(int i) { return i < 3 ? 102 : 50; }
static bool mp_on(int i) { return i < 3 ? !gm::nfs && MP_LOOKS[i] == gm::look_pick : gm::th_pick[gm::look_pick] == i - 3; }
static const MpPic &mp_pic(int i) {
  static const MpPic wide = {mp_wide_px, mp_wide_pal}, tilt = {mp_tilt_px, mp_tilt_pal};
  return i >= 3 ? MP_THEME[i - 3] : i == 1 ? wide : i == 2 ? tilt : MP_THEME[gm::th_pick[0]];  // (Road — in the theme it has)
}
static void mp_sync() {  // (the map may not have been shown yet: its project's picks)
  for (int s = 0; s < face_scr_n; s++)
    for (int i = 0; i < face_scr[s].n; i++)
      if (face_scr[s].layers[i].kind == FL_GPSMAP) return gm_picks(face_scr[s].layers[i]);
}
static bool mp_has(const FaceScreen &S) {
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_MAPPICK && !S.layers[i].hidden) return true;
  return false;
}
// A gallery's card that opens it (a project with a gallery; gallery.h): its second line — the look on now; its icon as it is
static const char *mp_card_sub(const FaceLayer &L) {
  if (L.tap <= 0 || L.tap >= face_scr_n || !mp_has(face_scr[L.tap])) return nullptr;
  mp_sync();
  for (int i = 0; i < 3; i++)
    if (MP_LOOKS[i] == gm::look_pick) return MP_LOOK_NAME[i];
  return nullptr;
}
static void mp_card_draw(const FaceLayer &, const HaloItem &) {}
static void mp_enter(const FaceScreen &S) {
  if (mp_has(S)) mp_sync();
}
static void mp_update(const FaceScreen &S, float) {
  const HaloFinger &f = halo_finger;
  if (!f.tap || f.owner || !mp_has(S)) return;
  for (int i = 0; i < MP_N; i++) {
    const float hw = i < 3 ? 130 : 61, up = mp_r(i) + 12, dn = mp_r(i) + 56;  // (its name too)
    if (fabsf(f.x0 - mp_x(i)) > hw || f.y0 < mp_y(i) - up || f.y0 > mp_y(i) + dn) continue;
    if (i < 3) gm_pick_look(MP_LOOKS[i]);
    else gm_pick_theme(i - 3);
    mp_go = true, mp_go_at = halo_ms();
    return;
  }
}
static void mp_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  FaceRun &Q = S.run[i];
#ifdef __EMSCRIPTEN__
  mp_sync();  // (the editor: shown without being opened)
#endif
  if (Q.box[2] <= Q.box[0]) mp_run.seen = 0;
  Q.box[0] = Q.box[1] = 0, Q.box[2] = HALO_W, Q.box[3] = HALO_H, Q.ax = CX, Q.ay = CY;
  mp_run.a = a * v.a, mp_run.s = v.s, mp_run.vx = v.x, mp_run.vy = v.y;
  const int m = (int)(mp_run.a * 256);
  if (m > 0 && (m != mp_pal_a || mp_pal_road != gm::th_pick[0])) {
    mp_pal_a = m, mp_pal_road = gm::th_pick[0];
    for (int k = 0; k < MP_N; k++)
      for (int t = 0; t < 256; t++) {
        const uint32_t c = mp_pic(k).pal[t];
        mp_pal[k][t] = HALO_PX((uint16_t)((((c >> 11) * m >> 8) << 11) | ((((c >> 5) & 63) * m >> 8) << 5) | ((c & 31) * m >> 8)));
      }
  }
  uint32_t h = 2166136261u;
  const auto mix = [&](float f) { h = (h ^ (uint32_t)(int32_t)(f * 64)) * 16777619u; };
  mix(mp_run.a), mix(v.x), mix(v.y), mix(v.s), mix(gm::look_pick), mix(gm::nfs), mix(gm::th_pick[0]), mix(gm::th_pick[gm::look_pick]);
  if (h != mp_run.seen) mp_run.seen = h, halo_damage_all();
}
// One picture's rows of the band: it is brought down to less than its size — two by two pixels are mixed, or it ripples
static void __attribute__((optimize("O2"))) mp_disc(const uint8_t *px, const uint16_t *pal, float x, float y, float r) {
  const float st = MP_S / (2 * r);
  const int32_t dU = (int32_t)(st * 65536), half = (int32_t)(st * 32768);
  const auto mean = [](uint32_t a, uint32_t b) { return ((a & 0xF7DE) >> 1) + ((b & 0xF7DE) >> 1); };
  const auto at = [](int32_t u) { const int k = u >> 16; return k < 0 ? 0 : k >= MP_S ? MP_S - 1 : k; };
  for (int row = hb.y; row < hb.y + hb.rows; row++) {
    const float dy = row + 0.5f - y;
    if (dy * dy >= r * r) continue;
    const float hw = sqrtf(r * r - dy * dy), vf = (row - y + r) * st;
    const int a = max((int)ceilf(x - hw - 0.5f), (int)hb.x0), b = min((int)floorf(x + hw - 0.5f), (int)hb.x1);
    const uint8_t *s0 = px + at((int32_t)(vf * 65536)) * MP_S, *s1 = px + at((int32_t)(vf * 65536) + half) * MP_S;
    uint16_t *o = hb.buf + (row - hb.y) * hb.w - hb.bx;
    int32_t U = (int32_t)((a - x + r) * st * 65536);
    for (int c = a; c <= b; c++, U += dU) {
      const int u = at(U), w = at(U + half);
      o[c] = (uint16_t)mean(mean(pal[s0[u]], pal[s0[w]]), mean(pal[s1[u]], pal[s1[w]]));
    }
  }
}
static void mp_draw(const FaceScreen &, int) {
  const MpRun &R = mp_run;
  if (R.a <= 0) return;
  const uint32_t ACC = 0x62C2FF;
  HaloView v;
  v.s = R.s, v.x = R.vx, v.y = R.vy;
  const auto in = [&](float y0, float y1) { return y1 >= hb.y && y0 <= hb.y + hb.rows; };
  for (int i = 0; i < MP_N; i++) {
    const bool on = mp_on(i);
    const float x = halo_view_x(v, mp_x(i)), y = halo_view_y(v, mp_y(i)), r = mp_r(i) * R.s, q = (i < 3 ? 1 : 0.62f) * R.s;
    if (in(y - r - 9, y + r + 9)) {
      mp_disc(mp_pic(i).px, mp_pal[i], x, y, r);
      halo_ring(x, y, r + (on ? 4 : 2) * q, (on ? 5 : 2.5f) * q, 1, on ? ACC : 0x3A3C40, 0, R.a);
      if (on) {  // the tick
        const float t = 20 * q, tx = x + r * 0.71f, ty = y + r * 0.71f, k1 = t / 21;
        halo_circle(tx, ty, t + 3 * q, 0x000000, R.a), halo_circle(tx, ty, t, ACC, R.a);
        for (int k = 0; k <= 12; k++) {  // (two strokes of round dots)
          const float u = k < 4 ? -8 + k * 1.75f : -1 + (k - 4) * 1.25f, w = k < 4 ? 0.5f + k * 1.75f : 7 - (k - 4) * 1.6f;
          halo_circle(tx + u * k1, ty + w * k1, 2.3f * k1, 0x021226, R.a);
        }
      }
    }
    const HaloFont &f = i < 3 ? gm_t28 : mp_t22;
    const float ty = halo_view_y(v, mp_y(i) + mp_r(i) + (i < 3 ? 46 : 34));
    const char *name = i < 3 ? MP_LOOK_NAME[i] : i == 3 + gm::TH_DAY ? "Day" : gm::THEME[i - 3].name;  // (its room is 122 px)
    if (in(ty - 40, ty + 12)) halo_text(f, name, x, ty - f.ascent * R.s, on ? ACC : i < 3 ? 0xFFF8EE : 0xB9B6B0, R.a, 1, R.s);
  }
}
static void mp_tick() {  // the finger picked: to the map
  // (the tick is there at once; the map — when its new picture is drawn: it comes back already new)
  if (mp_go && (!gm_aside_busy() || halo_ms() - mp_go_at > 1500)) mp_go = false, halo_nav_to_face(true);
}
