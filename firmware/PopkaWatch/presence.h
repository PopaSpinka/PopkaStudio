// presence.h — who is home (Layers → Presence, 3 Dec 2026): two people and where each is — Bedroom, Kitchen, Living
// room or Away — as a small widget for the home screen beside the clock, in Vacuum's look (pills #26292D, warm white,
// the rooms' colors). The user picked three ways from web/mockups/square-presence.html (3, 4, 9), one layer kind with a
// look each (p2):
//   List  (PR_LIST)   two rows: a dot with the initial, the name, "since 21:54"; at the right the room's word rolls in
//                     (HaloRoll) and its icon swaps in a tinted circle; away — the row dims, "away · 21:54"
//   Rails (PR_RAILS)  Vacuum's slider: each person's track with four stops (bed, kitchen, couch, door), a knob of the
//                     person's color slides to the place and shows its icon; the name and the room's word above
//   Table (PR_TABLE)  rows — people, columns — places (icons on top, Away behind a line); the person's dot stretches
//                     like a drop into the new column; under the name — the room's word
// The layer (FaceLayer): dx, dy — moved from its place (the middle, 3/4 down the screen); k — its size (1 as made, from
// its middle; 7 Dec 2026); color, color2 — the first and
// the second person's color; text, sub — their names; p2 — the look; p3 1 — the demo (people move by themselves every
// few seconds: there is no real source yet). The people are the board's, not a layer's: every Presence layer shows the
// same two. The command "who": who <1|2|name> <bed|kitchen|living|away|0..3> · who demo on|off · who stat.
// Fonts: studio.py SQUARE_APP_FONTS["presence"] (gl_pr_*). Its items are Halo's: only what changed goes to the panel.
// Included from face.h (HAS_PRESENCE: FN_PRESENCE in config.h — a project with the layer; the editor's page always).

#define PR_LIST 0
#define PR_RAILS 1
#define PR_TABLE 2
#define PR_PLACES 4
#define PR_AWAY 3
#define PR_ITEMS 40
#define PR_Y (HALO_H * 0.75f)  // its middle on the screen (st_bases)

static const uint32_t PR_TXT = 0xFFF8EE, PR_DIM = 0x9A9A9F, PR_PILL = 0x26292D, PR_BTN = 0x3A3E44, PR_INK = 0x1B1B1F,
                      PR_DEEP = 0x5E5F64;
static const uint32_t PR_COL[PR_PLACES] = {0xC6B6FF, 0xFFB547, 0x6DD58C, 0x5E5F64};  // bedroom, kitchen, living, away
static const char *const PR_WORD[PR_PLACES] = {"Bedroom", "Kitchen", "Living room", "Away"};
#if HAS_LANG
static const char *const PR_WORD_RU[PR_PLACES] = {"Спальня", "Кухня", "Гостиная", "Нет дома"};
#define PR_WORD_AT(p) (lang_ru(FL_PRESENCE) ? PR_WORD_RU[p] : PR_WORD[p])
#else
#define PR_WORD_AT(p) (PR_WORD[p])
#endif
// Font Awesome (gl_pr_ic*): bed, kitchen-set, couch, door-open — Vacuum's rooms' icons
static const char *const PR_ICON[PR_PLACES] = {"\xEF\x88\xB6", "\xEE\x94\x9A", "\xEF\x92\xB8", "\xEF\x94\xAB"};
static const char *const PR_KEYS[PR_PLACES] = {"bed", "kitchen", "living", "away"};
extern const HaloFont gl_pr_t24, gl_pr_t22, gl_pr_t17, gl_pr_t15, gl_pr_ic26, gl_pr_ic22;  // (studio.py SQUARE_APP_FONTS)

// The two people (the board's): where they were and are, since when (ms; "HH:MM")
struct PrPerson {
  uint8_t from, to;
  uint32_t t0;
  char since[6];
};
static PrPerson pr_p[2] = {{1, 1, 0, "08:40"}, {0, 0, 0, "22:16"}};
static bool pr_off[2];  // no tracker for this person (receiver.h): away reads "Offline"
static inline const char *pr_word(int k) { return pr_off[k] && pr_p[k].to == PR_AWAY ? TR(FL_PRESENCE, "Offline", "Офлайн") : PR_WORD_AT(pr_p[k].to); }
static inline uint8_t pr_shown(int k) { return pr_p[k].to | (pr_off[k] ? 0x80 : 0); }  // (Away and Offline: one place, two words)
static int8_t pr_demo_cmd = -1;  // the command's demo: -1 — the layer's, 0 off, 1 on
static uint32_t pr_demo_next, pr_seed = 0x9E3779B9u;

struct PrRun {
  HaloItem it[PR_ITEMS];
  HaloRoll roll[2];
  uint8_t shown[2];  // what each roll shows (pr_shown)
  char sub[2][40], ini[2][5];  // (Russian: 2 bytes a letter; the initial — one UTF-8 letter)
  float mid[4];
  uint32_t last;     // the last frame (its rolls' step)      // the middle of the letters: t24, t22, t17, t15
  bool vis;
  uint8_t look;
};

static inline float pr_c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float pr_lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline float pr_out(float u) { const float v = 1 - u; return 1 - v * v * v; }
static inline float pr_inout(float u) { return u < 0.5f ? 4 * u * u * u : 1 - 4 * (1 - u) * (1 - u) * (1 - u); }
static inline float pr_back(float u) { const float v = u - 1; return 1 + 2.25f * v * v * v + 1.25f * v * v; }  // (ends still)
static inline uint32_t pr_rand() { pr_seed ^= pr_seed << 13, pr_seed ^= pr_seed >> 17, pr_seed ^= pr_seed << 5; return pr_seed; }

static void pr_now(char *out) {
  time_t t = time(nullptr);
  struct tm m;
  localtime_r(&t, &m);
  snprintf(out, 6, "%02d:%02d", m.tm_hour, m.tm_min);
}
static void pr_set(int who, int place) {
  PrPerson &q = pr_p[who & 1];
  if (place < 0 || place >= PR_PLACES || q.to == place) return;
  q.from = q.to, q.to = place, q.t0 = halo_ms();
  pr_now(q.since);
  LOG("who: %d → %s\n", who + 1, PR_KEYS[place]);
}
// The person's move now: u 0..1 over dur seconds
static inline float pr_u(const PrPerson &q, float dur) {
  return q.from == q.to ? 1 : pr_c01((halo_ms() - q.t0) * 0.001f / dur);
}
// How "away" the person looks (0 home .. 1 away), through its move
static inline float pr_away(const PrPerson &q, float u) {
  if (q.from == q.to) return q.to == PR_AWAY;
  return q.to == PR_AWAY ? pr_inout(u) : q.from == PR_AWAY ? 1 - pr_inout(u) : 0;
}
static void pr_command(const char *a) {
  while (*a == ' ') a++;
  if (!strncmp(a, "demo", 4)) return (void)(pr_demo_cmd = strstr(a, "off") ? 0 : 1);
  if (!strncmp(a, "stat", 4) || !*a) {
    for (int k = 0; k < 2; k++) LOG("who: %d %s since %s\n", k + 1, PR_KEYS[pr_p[k].to], pr_p[k].since);
    return;
  }
  int who = -1;
  if (*a == '1' || *a == 's' || *a == 'S') who = 0;
  else if (*a == '2' || *a == 'n' || *a == 'N') who = 1;
  while (*a && *a != ' ') a++;
  while (*a == ' ') a++;
  int place = -1;
  if (*a >= '0' && *a <= '3') place = *a - '0';
  for (int k = 0; k < PR_PLACES; k++)
    if (!strncmp(a, PR_KEYS[k], 3)) place = k;
  if (who >= 0) pr_set(who, place);
}
// The demo: someone moves every 2.6–4 s (away now and then, back home later)
static void pr_demo() {
  const uint32_t now = halo_ms();
  if (!pr_demo_next) pr_demo_next = now + 1500;
  if ((int32_t)(now - pr_demo_next) < 0) return;
  pr_demo_next = now + 2600 + pr_rand() % 1400;
  const int who = pr_rand() & 1;
  const PrPerson &q = pr_p[who];
  int place;
  if (q.to == PR_AWAY) place = pr_rand() % 2 ? 2 : pr_rand() % 3;
  else if (pr_rand() % 100 < 22) place = PR_AWAY;
  else do place = pr_rand() % 3; while (place == q.to);
  pr_set(who, place);
}

// A name's first letter, whole (UTF-8: a Cyrillic one is 2 bytes)
static void pr_initial(char (&out)[5], const char *name) {
  const char *e = name;
  if (*e) halo_utf8_next(e);
  const size_t n = min((size_t)(e - name), sizeof(out) - 1);
  memcpy(out, name, n), out[n] = 0;
}
static void pr_layer_free(FaceRun &R) {
  PrRun *P = R.pr;
  if (!P) return;
  P->~PrRun();
  free(P);
  R.pr = nullptr;
}
static void pr_layer_build(const FaceScreen &S, int i) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
#ifdef __EMSCRIPTEN__
  void *m = calloc(1, sizeof(PrRun));
#else
  void *m = heap_caps_calloc(1, sizeof(PrRun), MALLOC_CAP_SPIRAM);
  if (!m) m = calloc(1, sizeof(PrRun));
#endif
  if (!m) return;
  PrRun &P = *(R.pr = new (m) PrRun());
  P.look = L.p2 > 1.5f ? PR_TABLE : L.p2 > 0.5f ? PR_RAILS : PR_LIST;
  const char *ref = "ABCDEFGHIKLMNOPRSTUVWYbdhklt";
  P.mid[0] = halo_text_mid(gl_pr_t24, ref), P.mid[1] = halo_text_mid(gl_pr_t22, ref);
  P.mid[2] = halo_text_mid(gl_pr_t17, ref), P.mid[3] = halo_text_mid(gl_pr_t15, ref);
  const HaloFont &rf = P.look == PR_LIST ? gl_pr_t22 : P.look == PR_RAILS ? gl_pr_t17 : gl_pr_t15;
  for (int k = 0; k < 2; k++) {
    P.roll[k].ink = true, P.roll[k].stagger = 0.03f;
    halo_roll_init(P.roll[k], rf, ref, P.look == PR_LIST ? 2 : 0);
    P.shown[k] = pr_shown(k);
    halo_roll_set(P.roll[k], pr_word(k), false);
  }
}

// ---------- Items (through the view) ----------
static void pr_hide(PrRun &P, int from, const HaloView &v) {
  for (int j = from; j < PR_ITEMS; j++)
    if (P.it[j].shown || P.it[j].alpha > 0) P.it[j].alpha = 0, halo_view_commit(P.it[j], v);
}
static void pr_circle(HaloItem &it, float x, float y, float r, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_CIRCLE, it.x = x, it.y = y, it.r = r, it.scale = 1, it.color = col, it.alpha = a, it.on_black = false;
  it.on = nullptr;
  halo_view_commit(it, v);
}
static void pr_rrect(HaloItem &it, float x0, float y0, float x1, float y1, float r, uint32_t col, float a, const HaloView &v) {
  it.kind = HI_RRECT, it.x = (x0 + x1) * 0.5f, it.y = (y0 + y1) * 0.5f, it.w = x1 - x0, it.h = y1 - y0, it.r = r;
  it.scale = 1, it.color = col, it.alpha = x1 > x0 ? a : 0, it.on_black = false, it.on = nullptr;
  halo_view_commit(it, v);
}
static void pr_text(HaloItem &it, const HaloFont &f, float mid, const char *s, float x, float y, int align, uint32_t col,
                    float a, const HaloView &v) {
  wx_text(it, f, s, mid, align, x, y, 1, col, a, nullptr);
  it.on_black = false;
  halo_view_commit(it, v);
}
static void pr_icon(HaloItem &it, const HaloFont &f, int place, float x, float y, float sc, uint32_t col, float a,
                    const HaloView &v) {
  it.kind = HI_TEXT, it.font = &f, it.text = PR_ICON[place], it.align = 1, it.x = x, it.y = y, it.scale = sc;
  it.color = col, it.alpha = sc > 0.05f ? a : 0, it.on = nullptr, it.on_black = false, it.spacing = 0;
  halo_view_commit(it, v);
}
// An icon swapping from place a to place b while u runs 0..1: the old one shrinks away, the new one grows in
static void pr_swap(HaloItem &o, HaloItem &n, const HaloFont &f, const PrPerson &q, float u, float x, float y,
                    uint32_t ca, uint32_t cb, float a, const HaloView &v) {
  if (q.from == q.to || u >= 1) {
    pr_icon(n, f, q.to, x, y, 1, cb, a, v);
    o.alpha = 0, halo_view_commit(o, v);
    return;
  }
  const float k = pr_c01(u * 2), j = pr_c01(u * 2 - 1);
  pr_icon(o, f, q.from, x, y, 1 - pr_out(k) * 0.6f, ca, a * (1 - k), v);
  pr_icon(n, f, q.to, x, y, 0.4f + 0.6f * pr_back(j), cb, a * j, v);
}
static inline uint32_t pr_word_col(int place) { return place == PR_AWAY ? PR_DIM : PR_COL[place]; }
// The roll of a person's room word: a new place — the letters roll in
static void pr_roll(PrRun &P, int k, float x, float y, uint32_t col, float a, float dt, const HaloView &v) {
  const uint8_t now = pr_shown(k);
  if (P.shown[k] != now) P.shown[k] = now, halo_roll_set(P.roll[k], pr_word(k));
  halo_roll_update(P.roll[k], dt);
  halo_roll_layout(P.roll[k], x, y, col, a, nullptr, v);
}

static void pr_layout(const FaceScreen &S, int i, float a, const HaloView &v0) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  const float ax = CX + L.dx, ay = PR_Y + L.dy, s = L.k > 0.05f ? L.k : 1;
  R.ax = ax, R.ay = ay;
  // Its size (k, the panel's Size): the screen's view scaled round the layer's middle — every item, letter and roll
  // grows from (ax, ay); the layout below stays in its own px
  HaloView v = v0;
  v.s = v0.s * s, v.x = v0.x + (ax - HALO_W * 0.5f) * (1 - s) * v0.s, v.y = v0.y + (ay - HALO_H * 0.5f) * (1 - s) * v0.s;
  PrRun *Pp = R.pr;
  if (!Pp) return;
  PrRun &P = *Pp;
  if (pr_demo_cmd > 0 || (pr_demo_cmd < 0 && L.p3 > 0.5f)) pr_demo();
  const uint32_t now = halo_ms();
  const float dt = P.last ? fminf(0.05f, (now - P.last) * 0.001f) : 0;
  P.last = now;
  a *= v.a;
  if (a <= 0.004f) {
    if (P.vis) {
      pr_hide(P, 0, v);
      for (HaloRoll &r : P.roll) halo_roll_layout(r, 0, 0, 0, 0, nullptr, v);
      P.vis = false;
    }
    return;
  }
  P.vis = true;
  const char *name[2] = {L.text && *L.text ? L.text : "Slava", L.sub && *L.sub ? L.sub : "Nastya"};
  const uint32_t pc[2] = {L.color, L.color2};
  int n = 0;
  if (P.look == PR_LIST) {
    // two rows 84 px apart, a line between them (square-presence.html 3)
    pr_rrect(P.it[n++], ax - 184, ay - 1, ax + 184, ay + 1, 1, PR_PILL, a, v);
    for (int k = 0; k < 2; k++) {
      const PrPerson &q = pr_p[k];
      const float y = ay + (k ? 42 : -42), u = pr_u(q, 0.8f), aw = pr_away(q, u), ra = a * (1 - 0.5f * aw);
      pr_initial(P.ini[k], name[k]);
      pr_circle(P.it[n++], ax - 158, y, 24, pc[k], ra * (1 - aw * 0.84f), v);
      pr_text(P.it[n++], gl_pr_t24, P.mid[0], P.ini[k], ax - 158, y, 1, aw > 0.5f ? pc[k] : PR_INK, ra, v);
      pr_text(P.it[n++], gl_pr_t24, P.mid[0], name[k], ax - 120, y - 11, 0, PR_TXT, ra, v);
      if (pr_off[k] && q.to == PR_AWAY) snprintf(P.sub[k], sizeof(P.sub[k]), "%s", TR(FL_PRESENCE, "no tracker", "нет трекера"));
      else snprintf(P.sub[k], sizeof(P.sub[k]), q.to == PR_AWAY ? TR(FL_PRESENCE, "away \xC2\xB7 %s", "вне дома \xC2\xB7 %s")
                                                                : TR(FL_PRESENCE, "since %s", "с %s"), q.since);
      pr_text(P.it[n++], gl_pr_t15, P.mid[3], P.sub[k], ax - 120, y + 17, 0, PR_DIM, ra, v);
      pr_circle(P.it[n++], ax + 164, y, 22, PR_COL[u < 0.5f ? q.from : q.to], ra * 0.2f, v);
      pr_swap(P.it[n], P.it[n + 1], gl_pr_ic26, q, u, ax + 164, y, pr_word_col(q.from), pr_word_col(q.to), ra, v);
      n += 2;
      pr_roll(P, k, ax + 122, y, pr_word_col(q.to), ra, dt, v);
    }
  } else if (P.look == PR_RAILS) {
    // two tracks 104 px apart, the name and the room's word above each (square-presence.html 4)
    for (int k = 0; k < 2; k++) {
      const PrPerson &q = pr_p[k];
      const float y = ay + (k ? 52 : -52), u = pr_u(q, 0.85f);
      const float kx = ax + pr_lerp(-172 + q.from * 114.667f, -172 + q.to * 114.667f, pr_back(u));
      pr_rrect(P.it[n++], ax - 200, y - 28, ax + 200, y + 28, 28, PR_PILL, a, v);
      pr_rrect(P.it[n++], ax - 200, y - 28, kx + 28, y + 28, 28, pc[k], a * 0.16f, v);
      for (int p = 0; p < PR_PLACES; p++) pr_icon(P.it[n++], gl_pr_ic22, p, ax - 172 + p * 114.667f, y, 1, PR_DEEP, a, v);
      pr_circle(P.it[n++], kx, y, 24, pc[k], a, v);
      pr_swap(P.it[n], P.it[n + 1], gl_pr_ic22, q, u, kx, y, PR_INK, PR_INK, a, v);
      n += 2;
      pr_text(P.it[n++], gl_pr_t17, P.mid[2], name[k], ax - 198, y - 46, 0, PR_TXT, a, v);
      const float nw = halo_text_width(gl_pr_t17, name[k]);
      pr_roll(P, k, ax - 198 + nw + 10, y - 46, pr_word_col(q.to), a, dt, v);
    }
  } else {
    // a table: the places' icons on top, a row a person (square-presence.html 9)
    static const float CXS[PR_PLACES] = {-32, 28, 88, 170};
    for (int p = 0; p < PR_PLACES; p++) {
      bool lit = false;
      for (const PrPerson &q : pr_p) lit |= q.to == p && pr_u(q, 0.9f) > 0.5f;
      pr_icon(P.it[n++], gl_pr_ic22, p, ax + CXS[p], ay - 62, 1, lit && p < PR_AWAY ? PR_COL[p] : PR_DEEP, a, v);
    }
    pr_rrect(P.it[n++], ax + 127, ay - 74, ax + 129, ay + 86, 1, PR_PILL, a, v);
    for (int k = 0; k < 2; k++) {
      const PrPerson &q = pr_p[k];
      const float y = ay + (k ? 62 : -4), u = pr_u(q, 0.9f), aw = pr_away(q, u);
      pr_text(P.it[n++], gl_pr_t22, P.mid[1], name[k], ax - 196, y - 10, 0, PR_TXT, a, v);
      for (int p = 0; p < PR_PLACES; p++) pr_circle(P.it[n++], ax + CXS[p], y, 4, PR_BTN, a, v);
      const float xa = CXS[q.from], xb = CXS[q.to];
      const float lead = ax + pr_lerp(xa, xb, pr_out(pr_c01(u / 0.7f))), tail = ax + pr_lerp(xa, xb, pr_inout(pr_c01((u - 0.2f) / 0.8f)));
      const float h = q.from == q.to ? 15 : 15 - 3 * sinf(u * HALO_PI);
      const uint32_t dc = aw > 0.5f ? halo_dim(pc[k], 64) : pc[k];
      pr_rrect(P.it[n++], fminf(lead, tail) - h, y - h, fmaxf(lead, tail) + h, y + h, h, dc, a, v);
      pr_initial(P.ini[k], name[k]);
      pr_text(P.it[n++], gl_pr_t15, P.mid[3], P.ini[k], lead, y, 1, aw > 0.5f ? pc[k] : PR_INK, a, v);
      pr_roll(P, k, ax - 196, y + 16, pr_word_col(q.to), a, dt, v);
    }
  }
  pr_hide(P, n, v);
  for (int j = 0; j < n; j++) box_add(R.box, P.it[j]);
  for (const HaloRoll &r : P.roll)
    for (int c = 0; c < r.n; c++) box_add(R.box, r.c[c].in);
}

static void pr_draw(const FaceScreen &S, int i) {
  const PrRun *P = S.run[i].pr;
  if (!P || !P->vis) return;
  for (const HaloItem &it : P->it) halo_item_draw(it);
  for (const HaloRoll &r : P->roll) halo_roll_draw(r);
}
