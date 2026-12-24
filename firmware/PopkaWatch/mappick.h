// mappick.h — the GPS map's two pickers on the board (22 Dec 2026, the user's pick: web/mockups/navpick.html, variant 3):
// Interface (Road, Wide, Tilt) and Theme (gpsmap.h THEME). A carousel: the picture of what is picked, big and round, the
// next ones look in from the sides; a swipe — the next, round and round; a tap — it is on, and the map opens. It opens on
// what is on now (a blue ring, a tick). A layer of a screen of its own (FL_MAPPICK; p2: 0 — Interface, 1 — Theme), opened
// by a card of the gallery; that card's second line says what is on (mp_card_sub).
//
// The pictures (assets: mappick/*.png, made by tools/map_pictures.py): 282 × 282, a byte a pixel and 256 colours each,
// read from flash as they are drawn; the side ones — smaller and dimmer (their colours dimmed once a frame, not a pixel).
// Included from gpsmap.h's end (HAS_GPSMAP).
#define MP_S 282      // a picture's side
#define MP_R 141.0f   // its radius in the middle
#define MP_Y 204.0f   // its row
#define MP_STEP 272.0f

extern const uint8_t mp_night_px[], mp_day_px[], mp_neon_px[], mp_roadster_px[], mp_fallout_px[], mp_cyber_px[], mp_gtanight_px[],
    mp_gtaday_px[], mp_wide_px[], mp_tilt_px[];
extern const uint16_t mp_night_pal[256], mp_day_pal[256], mp_neon_pal[256], mp_roadster_pal[256], mp_fallout_pal[256],
    mp_cyber_pal[256], mp_gtanight_pal[256], mp_gtaday_pal[256], mp_wide_pal[256], mp_tilt_pal[256];
struct MpPic { const uint8_t *px; const uint16_t *pal; };  // (native 565)
static const MpPic MP_THEME[gm::TH_N] = {{mp_night_px, mp_night_pal}, {mp_day_px, mp_day_pal}, {mp_neon_px, mp_neon_pal},
    {mp_roadster_px, mp_roadster_pal}, {mp_fallout_px, mp_fallout_pal}, {mp_cyber_px, mp_cyber_pal},
    {mp_gtanight_px, mp_gtanight_pal}, {mp_gtaday_px, mp_gtaday_pal}};
static const uint8_t MP_LOOKS[3] = {gm::LK_ROAD, gm::LK_WIDE, gm::LK_TILT};  // (their order here)
static const char *const MP_LOOK_NAME[3] = {"Road", "Wide", "Tilt"};

struct MpRun {
  HaloSpring x;     // where it stands: a card a unit, without end either way
  float g0;
  bool drag, set;
  uint32_t seen;    // what the last frame drew (nothing new — nothing drawn again)
  struct { float x, y, r, dim; const MpPic *p; bool on; } pic[3];
  int n;
  float a, s, vx, vy;  // the view's
};
static MpRun mp_run[2];
PW_COLD(uint16_t, mp_pal, [2][3][256]);  // (each kind's pictures of this frame: their colours as bright as they are now)
static bool mp_go = false;

static int mp_count(int th) { return th ? gm::TH_N : 3; }
static int mp_wrap(int i, int n) { return ((i % n) + n) % n; }
static int mp_now(int th) {
  if (th) return gm::th_pick[gm::look_pick];
  for (int i = 0; i < 3; i++)
    if (MP_LOOKS[i] == gm::look_pick) return i;
  return 0;
}
static const MpPic &mp_pic(int th, int i) {
  static const MpPic wide = {mp_wide_px, mp_wide_pal}, tilt = {mp_tilt_px, mp_tilt_pal};
  return th ? MP_THEME[i] : i == 1 ? wide : i == 2 ? tilt : MP_THEME[gm::th_pick[0]];  // (Road — in the theme it has)
}
static const char *mp_name(int th, int i) { return th ? gm::THEME[i].name : MP_LOOK_NAME[i]; }
// The map may not have been shown yet (a picker's page in the editor; another screen first): its project's picks
static void mp_sync() {
  for (int s = 0; s < face_scr_n; s++)
    for (int i = 0; i < face_scr[s].n; i++)
      if (face_scr[s].layers[i].kind == FL_GPSMAP) return gm_picks(face_scr[s].layers[i]);
}
static int mp_kind(const FaceScreen &S) {  // which picker the screen is (-1 — none)
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_MAPPICK && !S.layers[i].hidden) return S.layers[i].p2 >= 1 ? 1 : 0;
  return -1;
}
// A gallery card that opens a picker: its second line — what is on now (gallery.h; nullptr — not such a card)
static const char *mp_card_sub(const FaceLayer &L) {
  const int th = L.tap > 0 && L.tap < face_scr_n ? mp_kind(face_scr[L.tap]) : -1;
  if (th < 0) return nullptr;
  mp_sync();
  return mp_name(th, mp_now(th));
}
static void mp_enter(const FaceScreen &S) {
  const int th = mp_kind(S);
  if (th < 0) return;
  mp_sync();
  MpRun &R = mp_run[th];
  halo_spring_set(R.x, (float)mp_now(th)), R.drag = false, R.set = true;
}
// Still and on top: a swipe moves it, a tap on the middle one picks it, on a side one — brings it to the middle
static void mp_update(const FaceScreen &S, float dt) {
  const int th = mp_kind(S);
  if (th < 0) return;
  static const HaloSpringK K = halo_spring(HALO_M3_DEFAULT);
  MpRun &R = mp_run[th];
  HaloFinger &f = halo_finger;
  if (f.drag_start && f.horiz && !f.owner && halo_finger_claim(&R)) R.g0 = R.x.x, R.drag = true;
  if (R.drag) {
    if (f.down && f.owner == &R) R.x.x = R.g0 - (f.x - f.x0) / MP_STEP, R.x.v = -f.vx / MP_STEP;
    else {  // (let go: at least the next one by a short quick swipe, else the nearest)
      const int from = (int)lroundf(R.g0), at = (int)lroundf(R.x.x);
      const float by = R.x.x - from;
      int to = at;
      if (at == from) to = by > 0.12f || R.x.v > 1.2f ? from + 1 : by < -0.12f || R.x.v < -1.2f ? from - 1 : from;
      R.x.target = (float)to, R.drag = false;
    }
  } else if (f.tap && !f.owner) {
    const float dy = f.y0 - MP_Y, dx = f.x0 - CX;
    const int at = (int)lroundf(R.x.x);
    if (fabsf(R.x.x - at) < 0.25f && dy * dy + dx * dx < MP_R * MP_R) {
      const int i = mp_wrap(at, mp_count(th));
      if (th) gm_pick_theme(i);
      else gm_pick_look(MP_LOOKS[i]);
      mp_go = true;
    } else if (fabsf(dy) < MP_R && fabsf(dx) >= MP_R) R.x.target = (float)(at + (dx > 0 ? 1 : -1));
  }
  if (!R.drag) halo_spring_run(R.x, K, dt);
}
static void mp_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  FaceRun &Q = S.run[i];
  const int th = S.layers[i].p2 >= 1 ? 1 : 0, n = mp_count(th);
  MpRun &R = mp_run[th];
#ifdef __EMSCRIPTEN__
  mp_sync();  // (the editor: shown without being opened; the panel's choice changes it in place)
  static int now[2] = {-1, -1};
  if (now[th] != mp_now(th)) now[th] = mp_now(th), R.set = R.drag;
#endif
  if (!R.set) halo_spring_set(R.x, (float)mp_now(th)), R.set = true;
  if (Q.box[2] <= Q.box[0]) R.seen = 0;  // (its screen made anew: drawn whatever was)
  Q.box[0] = Q.box[1] = 0, Q.box[2] = HALO_W, Q.box[3] = HALO_H, Q.ax = CX, Q.ay = CY;
  R.a = a * v.a, R.s = v.s, R.vx = v.x, R.vy = v.y, R.n = 0;
  uint32_t h = 2166136261u;
  const auto mix = [&](float f) { h = (h ^ (uint32_t)(int32_t)(f * 64)) * 16777619u; };
  mix(R.a), mix(v.x), mix(v.y), mix(v.s), mix(R.x.x), mix(mp_now(th)), mix(gm::th_pick[0]);
  if (R.a > 0) {
    const int c = (int)lroundf(R.x.x);
    for (int j = c - 1; j <= c + 1; j++) {
      const float d = j - R.x.x, e = fminf(fabsf(d), 1), k = 1 - 0.26f * e;
      auto &P = R.pic[R.n];
      P.x = halo_view_x(v, CX + d * MP_STEP), P.y = halo_view_y(v, MP_Y), P.r = MP_R * k * v.s, P.dim = (1 - 0.5f * e) * R.a;
      if (P.x + P.r + 9 < 0 || P.x - P.r - 9 > HALO_W) continue;
      const int q = mp_wrap(j, n);
      P.p = &mp_pic(th, q), P.on = q == mp_now(th);
      const int m = (int)(P.dim * 256);
      uint16_t *o = mp_pal[th][R.n];
      for (int t = 0; t < 256; t++) {
        const uint32_t s = P.p->pal[t];
        o[t] = HALO_PX((uint16_t)((((s >> 11) * m >> 8) << 11) | ((((s >> 5) & 63) * m >> 8) << 5) | ((s & 31) * m >> 8)));
      }
      R.n++;
    }
  }
  if (h != R.seen) R.seen = h, halo_damage_all();
}
// One picture's rows of the band: a byte a pixel, the nearest one; its rim softened by how much of the pixel is inside
// (u0, v0, side — the piece of the picture shown: all of it, or a card's closer look)
static void __attribute__((optimize("O2"))) mp_disc(const uint8_t *px, const uint16_t *pal, float x, float y, float r, int u0 = 0, int v0 = 0, int side = MP_S) {
  const float st = side / (2 * r);
  const int32_t dU = (int32_t)(st * 65536);
  for (int row = hb.y; row < hb.y + hb.rows; row++) {
    const float dy = row + 0.5f - y;
    if (dy * dy >= r * r) continue;
    const int v = v0 + (int)((dy + r) * st);
    if (v < 0 || v >= MP_S) continue;
    const float hw = sqrtf(r * r - dy * dy), xl = x - hw, xr = x + hw;
    int a = (int)ceilf(xl - 0.5f), b = (int)floorf(xr - 0.5f);
    a = a < hb.x0 ? hb.x0 : a, b = b > hb.x1 ? hb.x1 : b;
    if (a > b) continue;
    const uint8_t *s = px + v * MP_S;
    uint16_t *o = hb.buf + (row - hb.y) * hb.w - hb.bx;
    int32_t U = (int32_t)((u0 + (a + 0.5f - x + r) * st) * 65536);
    for (int c = a; c <= b; c++, U += dU) {
      const int u = U >> 16;
      o[c] = pal[s[u < 0 ? 0 : u >= MP_S ? MP_S - 1 : u]];
    }
  }
}
// The card's round mark: the picture of what is on, over its icon's circle (gallery.h gal_draw)
static void mp_card_draw(const FaceLayer &L, const HaloItem &c) {
  const int th = L.tap > 0 && L.tap < face_scr_n ? mp_kind(face_scr[L.tap]) : -1;
  const float r = 36 * c.scale;
  if (th < 0 || c.alpha <= 0.01f || c.y + r + 2 < hb.y || c.y - r - 2 > hb.y + hb.rows) return;
  const MpPic &P = mp_pic(th, mp_now(th));
  const int m = (int)(c.alpha * 256);
  uint16_t pal[256];
  for (int t = 0; t < 256; t++) {
    const uint32_t s = P.pal[t];
    pal[t] = HALO_PX((uint16_t)((((s >> 11) * m >> 8) << 11) | ((((s >> 5) & 63) * m >> 8) << 5) | ((s & 31) * m >> 8)));
  }
  if (th) mp_disc(P.px, pal, c.x, c.y, r, 97, 103, 142);
  else mp_disc(P.px, pal, c.x, c.y, r);
  halo_ring(c.x, c.y, r, 2.5f * c.scale, 1, 0x5A5D63, 0, c.alpha);
}
static void mp_draw(const FaceScreen &S, int i) {
  const int th = S.layers[i].p2 >= 1 ? 1 : 0, n = mp_count(th);
  const MpRun &R = mp_run[th];
  if (R.a <= 0) return;
  const uint32_t ACC = 0x62C2FF;
  const auto in = [&](float y0, float y1) { return y1 >= hb.y && y0 <= hb.y + hb.rows; };
  for (int j = 0; j < R.n; j++) {
    const auto &P = R.pic[j];
    if (!in(P.y - P.r - 9, P.y + P.r + 9)) continue;
    mp_disc(P.p->px, mp_pal[th][j], P.x, P.y, P.r);
    const float w = (P.on ? 5 : 2.5f) * R.s;
    halo_ring(P.x, P.y, P.r + (P.on ? 4 : 2) * R.s, w, 1, P.on ? ACC : 0x3A3C40, 0, P.dim);  // (over the picture's rim)
    if (P.on) {  // the tick
      const float t = 21 * R.s * P.r / (MP_R * R.s), tx = P.x + P.r * 0.71f, ty = P.y + P.r * 0.71f;
      halo_circle(tx, ty, t + 3 * R.s, 0x000000, R.a), halo_circle(tx, ty, t, ACC, P.dim);
      const float q = t / 21;
      for (int k = 0; k <= 12; k++) {  // (two strokes of round dots)
        const float u = k < 4 ? -8 + k * 1.75f : -1 + (k - 4) * 1.25f, v = k < 4 ? 0.5f + k * 1.75f : 7 - (k - 4) * 1.6f;
        halo_circle(tx + u * q, ty + v * q, 2.3f * q, 0x021226, P.dim);
      }
    }
  }
  // the name and the dots
  const int at = (int)lroundf(R.x.x), q = mp_wrap(at, n);
  const float fade = 1 - fminf(1, fabsf(R.x.x - at) * 2.4f);
  HaloView v;
  v.s = R.s, v.x = R.vx, v.y = R.vy;
  const float ox = R.vx, ty = halo_view_y(v, 396), dy = halo_view_y(v, 424);
  if (in(ty - 40, ty + 20)) halo_text(gm_t28, mp_name(th, q), CX + ox, ty - gm_t28.ascent * 1.1f * R.s, GL_TEXT, fade * R.a, 1, 1.1f * R.s);
  if (in(dy - 7, dy + 7))
    for (int j = 0; j < n; j++) halo_circle(CX + ox + (j - (n - 1) / 2.0f) * 15 * R.s, dy, (j == q ? 5 : 3.5f) * R.s, j == q ? GL_TEXT : 0x55534F, R.a);
}
// The finger picked: to the map (face.h, after the screens' updates)
static void mp_tick() {
  if (mp_go) mp_go = false, halo_nav_to_face(true);
}
