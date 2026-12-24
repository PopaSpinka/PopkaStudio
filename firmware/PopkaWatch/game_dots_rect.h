// game_dots_rect.h — Dot Snake on a rectangular screen (variant N2 of web/mockups/rect-apps.html): the whole screen is a
// matrix of big dots, 28 x 16, and a second, smaller game of its own lives in the Games gallery's card (14 px apart, as the
// mockup K1). The rules and the look are the watch's (game_dots.h): lit dots, a bigger head, a fading trail, a blinking red
// food with a cross round it; every dot's look is kept, so only the dots that changed are redrawn. Included from games.h.

struct DotGame {
  Snake *s;
  float *heat;                  // each cell: lit (1) -> unlit (0)
  uint8_t *drawn, *look;        // each cell's look: colour << 5 | big << 4 | brightness 0..15
  HaloMask dot[2];              // a dot and the bigger one (the head, the food)
  int cols, rows;
  float pitch, ox, oy, w, h;    // from the top-left of its area
};
static DotGame dt_full, dt_mini;
static float dt_t;
static const uint32_t DT_COL[3] = {0xFFF8EE, 0x9AA0A6, 0xFF4D4D};

static void dot_make(DotGame &g, int cols, int rows, float pitch, float w, float h, float tick, int cap, uint32_t seed, int mw0, int mw1) {
  g.s = (Snake *)heap_caps_calloc(1, sizeof(Snake), MALLOC_CAP_SPIRAM);
  g.heat = (float *)heap_caps_calloc(cols * rows, sizeof(float), MALLOC_CAP_SPIRAM);
  g.drawn = (uint8_t *)heap_caps_calloc(cols * rows, 2, MALLOC_CAP_SPIRAM);
  if (!g.s || !g.heat || !g.drawn) {
    g.s = nullptr;
    return;
  }
  g.look = g.drawn + cols * rows;
  g.cols = cols, g.rows = rows, g.pitch = pitch, g.w = w, g.h = h;
  g.ox = (w - (cols - 1) * pitch) / 2, g.oy = (h - (rows - 1) * pitch) / 2;
  sn_init_rect(*g.s, cols, rows, tick, cap, seed);
  gm_make_rrect(g.dot[0], mw0, pitch * 0.62f, pitch * 0.62f * 0.3f), gm_make_rrect(g.dot[1], mw1, pitch * 0.74f, pitch * 0.74f * 0.3f);
#ifdef HALO_GLASS_R  // the watch's glass hides the screen's corners (R114, 27 Nov 2026): on the whole-screen board a dot
                     // not wholly inside it is no cell — the snake turns there as at a wall, the food never falls there,
                     // it is not drawn (as the round watch's circle: sn_init). The food had fallen under the glass
  if (w == HALO_W && h == HALO_H) {
    const float q = pitch * 0.37f, R = HALO_GLASS_R;  // (the bigger dot's half)
    auto in = [R](float x, float y) {
      const float cx = x < R ? R : x > HALO_W - R ? HALO_W - R : x, cy = y < R ? R : y > HALO_H - R ? HALO_H - R : y;
      return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= R * R;
    };
    for (int c = 0; c < cols * rows; c++) {
      const float x = g.ox + (c % cols) * pitch, y = g.oy + (c / cols) * pitch;
      g.s->valid[c] = in(x - q, y - q) && in(x + q, y - q) && in(x - q, y + q) && in(x + q, y + q);
    }
    sn_spawn(*g.s), sn_place_food(*g.s);
  }
#endif
}

static void dots_build() {
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)  // a rectangular watch: the small rectangle's whole screen; in a pill's round window — 9 px apart
  dot_make(dt_full, HALO_W / 24, HALO_H / 24, 24, HALO_W, HALO_H, 0.12f, 40, 11, 18, 21);
#ifdef HALO_WATCH_WIDE  // (an 80 px window: ten dots 8 px apart — the snake starts in more than 8 columns, sn_spawn)
  dot_make(dt_mini, 10, 10, 8, RG_WIN, RG_WIN, 0.1f, 18, 7, 6, 8);
#elif defined(HALO_WATCH_SMALL)  // (a small watch's 53 px window: ten dots ~5 px apart, as held wide — 9 px left it 5)
  dot_make(dt_mini, 10, 10, RG_WIN / 10, RG_WIN, RG_WIN, 0.1f, 18, 7, 4, 5);
#else
  dot_make(dt_mini, (int)(RG_WIN / 9), (int)(RG_WIN / 9), 9, RG_WIN, RG_WIN, 0.1f, 18, 7, 7, 9);
#endif
#elif defined(HALO_BOARD_S3GEEK)  // 240 × 135 or 135 × 240: 12 px dots (20 × 11 or 11 × 20, safely > 8 cols for sn_spawn)
  dot_make(dt_full, HALO_W / 12, HALO_H / 12, 12, HALO_W, HALO_H, 0.12f, 36, 11, 9, 11);
  dot_make(dt_mini, 10, 10, 8, 80, 80, 0.1f, 18, 7, 6, 8);
#elif defined(HALO_COMPACT)  // a small rectangle: dots 24 px apart over the whole screen; in a card — 10 px
  dot_make(dt_full, HALO_W / 24, HALO_H / 24, 24, HALO_W, HALO_H, 0.12f, 40, 11, 18, 21);
  dot_make(dt_mini, (int)(RG_GAME_W / 10), (int)(RG_SCENE_H / 10), 10, RG_GAME_W, RG_SCENE_H, 0.1f, 24, 7, 8, 10);
#elif defined(HALO_P4_TALL)  // the 7″ board held tall: the same 36-px dots, the board turned — 16 across, 28 down; in the
                             // card's wide band (536 × 176) — 14 px apart (rect-tall.html 13A, 3A)
  dot_make(dt_full, 16, 28, 36, HALO_W, HALO_H, 0.11f, 48, 11, 26, 30);
  dot_make(dt_mini, (int)(RG_GAME_W / 14), (int)(RG_SCENE_H / 14), 14, RG_GAME_W, RG_SCENE_H, 0.1f, 30, 7, 12, 14);
#else
  dot_make(dt_full, 28, 16, 36, HALO_W, HALO_H, 0.11f, 48, 11, 26, 30);
  dot_make(dt_mini, 22, 25, 14, 309, 350, 0.1f, 30, 7, 12, 14);
#endif
}

static void dot_tick(DotGame &g, float dt) {
  if (!g.s) return;
  Snake &S = *g.s;
  sn_update(S, dt), S.ev_n = 0;
  const float k = expf(-dt * 4);
  const int N = g.cols * g.rows;
  for (int i = 0; i < N; i++) g.heat[i] *= k;
  for (int i = 0; i < S.n; i++) g.heat[S.body[i]] = fmaxf(g.heat[S.body[i]], 1 - 0.5f * i / S.n);
}

static void dots_tick(float dt) {
  dot_tick(dt_full, dt), dot_tick(dt_mini, dt);
  dt_t = fmodf(dt_t + dt, 2 * HALO_PI);  // (its waves turn 9 and 2 times in it)
}

// What each dot looks like now; rest — only the ones that changed are redrawn. (x0, y0) — its area on the page
static void dot_layout(DotGame &g, const HaloView &v, float x0, float y0, bool rest) {
  if (!g.s) return;
  const Snake &S = *g.s;
  const bool blink = sinf(dt_t * 9) > -0.3f;
  const int fx = S.food % g.cols, fy = S.food / g.cols, N = g.cols * g.rows;
  for (int c = 0; c < N; c++) {
    if (!S.valid[c]) continue;  // (under the glass: no cell)
    int col = 0, a = 1, big = 0;
    const int h = (int)(g.heat[c] * 15 + 0.5f);
    if (h > a) a = h;
    const int d = abs(c % g.cols - fx) + abs(c / g.cols - fy);
    if (d == 0) col = 2, a = blink ? 15 : 6, big = 1;
    else if (d == 1 && blink && a < 6) col = 2, a = 6;
    if (c == S.body[0]) big = 1;
    g.look[c] = col << 5 | big << 4 | a;
    if (rest && g.look[c] != g.drawn[c]) {
      const float x = x0 + g.ox + (c % g.cols) * g.pitch, y = y0 + g.oy + (c / g.cols) * g.pitch, r = g.pitch * 0.44f;
      halo_damage_f(halo_view_x(v, x - r), halo_view_y(v, y - r), halo_view_x(v, x + r), halo_view_y(v, y + r));
    }
    g.drawn[c] = g.look[c];
  }
}

static void dot_draw(const DotGame &g, const HaloView &v, float x0, float y0) {
  if (!g.s) return;
  const float s = v.s;
  const bool rest = s == 1 && v.a >= 0.999f;
  for (int cy = 0; cy < g.rows; cy++) {
    const float py = halo_view_y(v, y0 + g.oy + cy * g.pitch), half = g.pitch * 0.44f * s;
    if (py + half < hb.y || py - half >= hb.y + hb.rows) continue;
    for (int cx = 0; cx < g.cols; cx++) {
      if (!g.s->valid[cy * g.cols + cx]) continue;  // (under the glass: no cell, not drawn)
      const uint8_t L = g.look[cy * g.cols + cx];
      const HaloMask &m = g.dot[L >> 4 & 1];
      const float px = halo_view_x(v, x0 + g.ox + cx * g.pitch), hw = m.w * s / 2;
      if (px + hw < hb.x0 || px - hw > hb.x1 || !m.bits) continue;
      const uint32_t c = halo_dim(DT_COL[L >> 5], (int)(halo_clamp01((L & 15) / 15.0f * v.a) * 256));
      if (!rest && (L & 15) <= 1) {  // (in a transition: an unlit dot is too dim to show its corners)
        const float q = g.pitch * 0.31f * s;
        halo_rect((int)(px - q), (int)(py - q), (int)(px + q), (int)(py + q), c);
        continue;
      }
      halo_mask(m, px - hw, py - hw, c, 1, s, 0x000000);
    }
  }
}

static void dots_layout() {
  dot_layout(dt_full, gm_v, 0, 0, gm_rest());
}

static void dots_draw() {
  dot_draw(dt_full, gm_v, 0, 0);
}

static void dots_mini_layout(const HaloView &v, float x, float y) {
  dot_layout(dt_mini, v, x, y, v.s == 1 && v.a >= 0.999f);
}

static void dots_mini_draw(const HaloView &v, float x, float y) {
  dot_draw(dt_mini, v, x, y);
}
