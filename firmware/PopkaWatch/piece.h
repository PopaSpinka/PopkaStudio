// piece.h — pieces: what lives in a folder of its own, development/<name>/ (its code piece.h, its passport piece.json,
// its pictures), and in none of this firmware's files (20 Dec 2026, the user: "everything one makes — in one folder, so an
// update does not break it"). A new one needs no line here, in face.h or in the studio: studio.py finds the folder,
// takes it into the firmware of a project that has it (and into the page's engine) and shows its fields in the panel.
// How to make one — DEVELOPMENT.md; what a new one starts from — development/_starter.
//
//   struct Breath : Piece {
//     void frame(float dt) override {                            // every frame: what is on the screen now
//       circle(0, 0, 40 + 8 * sinf(ms() * 0.002f), color(dot));  // from its middle, px; color(dot) — a field of piece.json
//       text(small, "breathe", 0, 70, color(word));              // small — a font of piece.json
//     }
//   };
//   PIECE(Breath)
//
// The layer (FaceLayer, FL_PIECE): which piece — icon (its id); dx, dy — moved from the screen's middle; k — its size;
// color, color2, color3 — its colors; text, sub — its words; p, p2, p3 — its numbers, switches and choices packed, 24
// bits a word (studio/pieces.py numbers(), js/pieces.js — the same: here they are only read).
// pieces_in.h — written by studio.py beside layers.h (for the page's engine — into its build folder): the pieces of this
// firmware, each in a namespace of its own with its fonts and fields, and the table PIECES. None — no code at all.
// Included from face.h (HAS_PIECES: FN_PIECES in config.h; the editor's page always).

#define PIECE_ITEMS 32  // how much a piece shows at once (more: static constexpr int items = 64; in it)
#define PIECE_CHARS 48  // a text's room, bytes
#define PIECE_ROLLS 8   // and how many rolling ones

// Its fields by their names in piece.json: color(dot), number(speed), on(ticks), choice(style), words(title)
struct PieceColor {
  uint8_t i;
};
struct PieceWords {
  uint8_t i;
};
struct PieceNumber {
  uint8_t word, shift, bits;
  float from, step;
};
struct PieceSwitch {
  uint8_t word, shift;
};
struct PieceChoice {
  uint8_t word, shift, bits;
};

// The Dock (wface.h: Always On on the charger, the whole face in one colour): a piece's colours turn with the face's own
// parts; its pictures keep theirs
static inline uint32_t pc_tint(uint32_t rgb) {
#if HAS_WFACE
  return wf_tint(rgb);
#else
  return rgb;
#endif
}

#ifdef __EMSCRIPTEN__
extern "C" {
extern bool halo_web_demo;  // (halo_web.cpp: this copy of the engine draws the palette's pictures; as studio_api.h has it)
}
#endif

// The firmware's side of a piece: its layer, its place, what it showed this frame and the one before
struct PieceFw {
  const FaceLayer *L = nullptr;
  void *mem = nullptr;  // (its room: the piece, its items, their texts — piece_new)
  HaloView v;
  float ax = 0, ay = 0, a = 0, dt = 0;
  float fs = 1;  // its fonts and pictures are baked at this share of their sizes (studio.py: sharp at the layer's size)
  float box[4] = {0, 0, -1, -1};  // (what paint() covers: changed(), covers())
  HaloItem *it = nullptr;
  char *chars = nullptr;
  int cap = 0, n = 0, was = 0;
  uint32_t last = 0;
  bool told = false;
  HaloRoll *rolls[PIECE_ROLLS] = {}, *rolls_was[PIECE_ROLLS] = {};
  uint8_t roll_at[PIECE_ROLLS] = {}, rolls_n = 0, rolls_was_n = 0;
  const HaloFont *mid_font[6] = {};
  float mid_of[6] = {};
  uint8_t mid_n = 0;
  void (*work)(Piece &) = nullptr;  // later(): what the other core does for it
  volatile bool busy = false;       // it is not done yet

  uint32_t bits(uint8_t word, uint8_t shift, uint8_t n) const {
    const float f = word == 0 ? L->p : word == 1 ? L->p2 : L->p3;
    return ((uint32_t)(f > 0 ? f + 0.5f : 0) >> shift) & ((1u << n) - 1);
  }
  HaloItem &next(uint8_t kind, float x, float y, uint32_t rgb, float alpha) {
    if (n >= cap && !told) told = true, LOG("piece %s: more than %d things at once (static constexpr int items)\n", L->icon, cap);
    HaloItem &q = it[n < cap ? n++ : cap - 1];
    q.kind = kind, q.x = ax + x, q.y = ay + y, q.color = pc_tint(rgb), q.alpha = (alpha > 1 ? 1 : alpha > 0 ? alpha : 0) * a, q.scale = 1, q.color2 = 0;
    q.w = q.h = q.r = q.v = q.a0 = q.a1 = 0, q.spacing = 0, q.on = nullptr, q.on_black = false;
    q.font = nullptr, q.text = nullptr, q.mask = nullptr, q.image = nullptr, q.pixels = nullptr;
    return q;
  }
  void put(HaloItem &q) {
    halo_view_commit(q, v);
  }
  float mid(const HaloFont &f) {  // the middle of a font's digits (its capitals) from its line's top, measured once
    for (int i = 0; i < mid_n; i++)
      if (mid_font[i] == &f) return mid_of[i];
    const char *ref = halo_glyph(f, '0') ? "0" : halo_glyph(f, 'H') ? "H" : nullptr;
    const float m = ref ? halo_text_mid(f, ref) : f.line * 0.5f;
    if (mid_n < 6) mid_font[mid_n] = &f, mid_of[mid_n++] = m;
    return m;
  }
};

// A piece's heavy work (share(), later()) on the other core — it is idle while a frame is worked out. Two tasks, made when
// first asked for and kept: one above everything but Halo's own drawing (its share of a frame), one beneath all the rest.
// Their stacks are in PSRAM: the phone's visits need the internal memory. One core, the page — it is simply done at once
#if !defined(__EMSCRIPTEN__) && !CONFIG_FREERTOS_UNICORE
struct PieceShare {
  void (*one)(const void *, int, int);
  const void *of;
  int n;
  volatile int next, started, done;  // the next of them; the other core: 1 — it takes part, 2 — too late; it is through
};
static PieceShare pc_sh;
static TaskHandle_t pc_sh_task, pc_late_task;
static Piece *volatile pc_late[8];  // whose work waits: one puts it in (the frame's task), one takes it out
static volatile uint8_t pc_late_in, pc_late_out;
static inline void pc_task(void (*f)(void *), const char *name, int stack, int prio, TaskHandle_t &h) {
  if (!h && xTaskCreatePinnedToCoreWithCaps(f, name, stack, nullptr, prio, &h, 0, MALLOC_CAP_SPIRAM) != pdPASS) h = nullptr;
}
static inline void pc_sh_loop(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    int none = 0;
    if (!__atomic_compare_exchange_n(&pc_sh.started, &none, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) continue;
    for (int i; (i = __atomic_fetch_add(&pc_sh.next, 1, __ATOMIC_SEQ_CST)) < pc_sh.n;) pc_sh.one(pc_sh.of, i, 1);
    __atomic_store_n(&pc_sh.done, 1, __ATOMIC_SEQ_CST);
  }
}
static inline void pc_share(int n, void (*one)(const void *, int, int), const void *of) {
  if (n > 1) pc_task(pc_sh_loop, "piece_share", 6144, 9, pc_sh_task);
  const bool other = n > 1 && pc_sh_task;
  pc_sh.one = one, pc_sh.of = of, pc_sh.n = n, pc_sh.next = 0, pc_sh.done = 0;
  if (other) __atomic_store_n(&pc_sh.started, 0, __ATOMIC_SEQ_CST), xTaskNotifyGive(pc_sh_task);
  for (int i; (i = __atomic_fetch_add(&pc_sh.next, 1, __ATOMIC_SEQ_CST)) < n;) one(of, i, 0);
  int none = 0;  // (the radio held it up and it never began: nothing to wait for)
  if (other && !__atomic_compare_exchange_n(&pc_sh.started, &none, 2, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
    while (!__atomic_load_n(&pc_sh.done, __ATOMIC_SEQ_CST)) {}
}
static inline void pc_late_loop(void *);
#endif

struct Piece {
  // ---------- What a piece writes ----------
  virtual ~Piece() {}
  virtual void start() {}            // once, when it appears
  virtual void frame(float dt) = 0;  // every frame it is seen: circle, pill, text… — what is on the screen now
  virtual void paint() {}            // drawing of its own (halo_* calls, px(), py()) over the rest, in every band; where it
                                     // changed — changed() in frame()
  virtual bool tap(float, float) { return false; }  // a finger tapped it there (from its middle); true — it was for it
  virtual bool grabs() { return false; }            // true — it takes a drag that began on it: drag(x, y, the finger is down)
  virtual bool grabs_bottom() { return false; }     // true — one that began at the screen's very bottom too (else it is the
                                                    // watch's own swipe up)
  virtual void drag(float, float, bool) {}
  virtual void command(const char *) {}             // "piece <its name> <words>" from the cable (and the page)
  static constexpr int items = PIECE_ITEMS;

  // ---------- What it knows ----------
  uint32_t color(PieceColor f) const { return f.i == 0 ? fw.L->color : f.i == 1 ? fw.L->color2 : fw.L->color3; }
  float number(PieceNumber f) const { return f.from + f.step * fw.bits(f.word, f.shift, f.bits); }
  bool on(PieceSwitch f) const { return fw.bits(f.word, f.shift, 1); }
  int choice(PieceChoice f) const { return fw.bits(f.word, f.shift, f.bits); }  // 0 — the first of them
  const char *words(PieceWords f) const {
    const char *s = f.i ? fw.L->sub : fw.L->text;
    return s ? s : "";
  }
  uint32_t ms() const { return halo_ms(); }
  bool still() const { return fc_still; }  // Always On: one picture a minute — no seconds, nothing in motion
  struct tm now() const {                  // the wall clock (the studio's demo and time zone in it)
    const time_t t = time(nullptr) + fc_offset;
    struct tm m;
    localtime_r(&t, &m);
    return m;
  }
  const char *clock() const { return fc_time; }           // "08:28", as the project's clock has it (12 or 24 hours)
  int battery() const { return halo_battery().percent; }  // % (-1 — none)
  bool charging() const { return halo_battery().charging; }
  WxDay weather() const { return wx_day(0); }             // the first city: now, hi, lo, feels (WX_NONE — not known yet)
  uint32_t steps() const {                                // today's (0 — the project has no Steps layer)
#if HAS_STEPS
    return fc_steps;
#else
    return 0;
#endif
  }
  bool russian() const { return lang_ru(LANG_SYS); }  // System → Language of the project is Russian
  bool preview() const {  // it is drawn for its tile in the studio: the moment that tells best what it is
#ifdef __EMSCRIPTEN__
    return halo_web_demo;
#else
    return false;
#endif
  }
  float screen_w() const { return HALO_W / size(); }  // the screen in the piece's own px (at 100 % — the board's)
  float screen_h() const { return HALO_H / size(); }
  float size() const { return fw.L->k > 0.05f ? fw.L->k : 1; }
  static uint32_t mix(uint32_t a, uint32_t b, float t) {  // a color on the way from a to b: 0..1
    const int k = t <= 0 ? 0 : t >= 1 ? 256 : (int)(t * 256);
    uint32_t out = 0;
    for (int s = 0; s < 24; s += 8) out |= (uint32_t)((((a >> s) & 255) * (256 - k) + ((b >> s) & 255) * k) >> 8) << s;
    return out;
  }

  // ---------- What it shows: in frame(), bottom to top; x, y — from its middle, px; alpha 0..1 ----------
  enum { LEFT = 0, CENTER = 1, RIGHT = 2 };
  void circle(float x, float y, float r, uint32_t rgb, float alpha = 1) {
    HaloItem &q = fw.next(HI_CIRCLE, x, y, rgb, r > 0 ? alpha : 0);
    q.r = r, fw.put(q);
  }
  // A rounded rectangle, its middle in (x, y), its corners r
  void pill(float x, float y, float w, float h, float r, uint32_t rgb, float alpha = 1) {
    HaloItem &q = fw.next(HI_RRECT, x, y, rgb, w > 0 && h > 0 ? alpha : 0);
    q.w = w, q.h = h, q.r = fminf(r, fminf(w, h) * 0.5f), fw.put(q);
  }
  // A ring: part (0..1) of it from 12 o'clock in rgb, the rest in track (0 — nothing); r — to the middle of its line
  void ring(float x, float y, float r, float width, float part, uint32_t rgb, uint32_t track = 0, float alpha = 1) {
    HaloItem &q = fw.next(HI_RING, x, y, rgb, r > 0 ? alpha : 0);
    q.r = r, q.w = width, q.v = part > 1 ? 1 : part > 0 ? part : 0, q.color2 = pc_tint(track), fw.put(q);
  }
  // An arc with round ends from one angle to another, degrees clockwise from 12 o'clock
  void arc(float x, float y, float r, float width, float from, float to, uint32_t rgb, float alpha = 1) {
    HaloItem &q = fw.next(HI_ARC, x, y, rgb, r > 0 && to > from ? alpha : 0);
    const float turn = 360 * floorf(from * (1 / 360.0f));  // (an angle that only grows stays near 0)
    from -= turn, to = fminf(to - turn, from + 360);
    q.r = r, q.w = width, q.a0 = from * 0.0174532925f, q.a1 = to * 0.0174532925f, fw.put(q);
  }
  // Words: y — the middle of their capitals and digits; align — LEFT: from x, CENTER, RIGHT: up to x → how wide
  float text(const HaloFont &font, const char *s, float x, float y, uint32_t rgb, int align = CENTER, float alpha = 1) {
    HaloItem &q = fw.next(HI_TEXT, x, y, rgb, alpha);
    char *own = fw.chars + (&q - fw.it) * PIECE_CHARS;
    size_t n = 0;
    for (; s[n] && n < PIECE_CHARS - 1; n++) own[n] = s[n];
    while (n > 0 && s[n] && ((uint8_t)s[n] & 0xC0) == 0x80) n--;  // (cut between letters)
    own[n] = 0;
    q.font = &font, q.text = own, q.align = align, q.scale = 1 / fw.fs;
    q.y += (font.line * 0.5f - fw.mid(font)) * q.scale;
    fw.put(q);
    return width(font, own);
  }
  // Words whose letters roll when they change (HaloRoll r — the piece's own): a clock, a counter. Up to 16 letters
  void roll(HaloRoll &r, const HaloFont &font, const char *s, float x, float y, uint32_t rgb, int align = CENTER, float alpha = 1) {
    if (fw.rolls_n >= PIECE_ROLLS) return;
    if (r.font != &font || r.align != align) {
      r.tabular = true, r.rise = 0;
      halo_roll_init(r, font, halo_glyph(font, '0') ? "0123456789" : "H", align), halo_roll_set(r, s, false);
    } else {
      halo_roll_set(r, s, !fc_still);
    }
    halo_roll_update(r, fw.dt);
    HaloView w = fw.v;  // (its font is baked at fw.fs: the same view, larger by that much round its own place)
    w.s = fw.v.s / fw.fs;
    w.x += (fw.ax + x - HALO_W * 0.5f) * (fw.v.s - w.s), w.y += (fw.ay + y - HALO_H * 0.5f) * (fw.v.s - w.s);
    halo_roll_layout(r, fw.ax + x, fw.ay + y, pc_tint(rgb), alpha * fw.a, nullptr, w);
    fw.rolls[fw.rolls_n] = &r, fw.roll_at[fw.rolls_n++] = fw.n;
  }
  // A picture of piece.json, its middle in (x, y)
  void image(const HaloImage &im, float x, float y, float scale = 1, float alpha = 1) {
    HaloItem &q = fw.next(HI_IMAGE, x, y, 0, alpha);
    q.image = &im, q.scale = scale / fw.fs, fw.put(q);
  }
  float width(const HaloFont &font, const char *s) const { return halo_text_width(font, s) / fw.fs; }

  // ---------- For paint(): its own drawing, in every band, on both cores at once — it must change nothing ----------
  float px(float x) const { return halo_view_x(fw.v, fw.ax + x); }  // its own place → the screen's px
  float py(float y) const { return halo_view_y(fw.v, fw.ay + y); }
  float scale() const { return fw.v.s; }                            // and a length
  float shown() const { return fw.a * fw.v.a; }                     // how much of it is seen: 0..1
  uint32_t tinted(uint32_t rgb) const { return pc_tint(rgb); }      // a color as the screen has it now (the Dock: its own)
  void changed(float x0, float y0, float x1, float y1) {            // (in frame()) what paint() draws changed there
    halo_damage_f(px(x0) - 1, py(y0) - 1, px(x1) + 1, py(y1) + 1);
    covers(x0, y0, x1, y1);
  }
  void covers(float x0, float y0, float x1, float y1) {             // (in frame()) what paint() draws is there, changed or not:
    const float b[4] = {px(x0), py(y0), px(x1), py(y1)};            // a finger there is on the piece
    if (fw.box[2] < fw.box[0]) memcpy(fw.box, b, sizeof(b));
    fw.box[0] = fminf(fw.box[0], b[0]), fw.box[1] = fminf(fw.box[1], b[1]);
    fw.box[2] = fmaxf(fw.box[2], b[2]), fw.box[3] = fmaxf(fw.box[3], b[3]);
  }

  // ---------- For heavy work: the board has two cores ----------
  // (in frame()) f(i, side) for every i from 0 to n − 1, the two cores taking them one by one; side — which of them, 0 or
  // 1. It is back when all are done. An i must not touch what another one writes
  template <class F> static void share(int n, const F &f) {
#if !defined(__EMSCRIPTEN__) && !CONFIG_FREERTOS_UNICORE
    pc_share(n, [](const void *of, int i, int side) { (*(const F *)of)(i, side); }, &f);
#else
    for (int i = 0; i < n; i++) f(i, 0);
#endif
  }
  // (in frame()) f(*this) by the other core, beneath everything else, while the frames go on: what takes longer than one.
  // waits() — it is not done yet; finish() — wait for it. One at a time
  void later(void (*f)(Piece &)) {
#if !defined(__EMSCRIPTEN__) && !CONFIG_FREERTOS_UNICORE
    finish(), pc_task(pc_late_loop, "piece_later", 6144, 1, pc_late_task);
    if (pc_late_task) {
      while ((uint8_t)(pc_late_in - pc_late_out) >= 8) vTaskDelay(1);
      fw.work = f, fw.busy = true, pc_late[pc_late_in & 7] = this;
      __sync_synchronize();
      pc_late_in = pc_late_in + 1, xTaskNotifyGive(pc_late_task);
      return;
    }
#endif
    f(*this);
  }
  bool waits() const { return fw.busy; }
  void finish() const {
#if !defined(__EMSCRIPTEN__) && !CONFIG_FREERTOS_UNICORE
    while (fw.busy) vTaskDelay(1);
#endif
  }

  PieceFw fw;  // (the firmware's: not for a piece to touch)
};
#if !defined(__EMSCRIPTEN__) && !CONFIG_FREERTOS_UNICORE
static inline void pc_late_loop(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    while (pc_late_out != pc_late_in) {
      Piece *p = pc_late[pc_late_out & 7];
      p->fw.work(*p);
      __sync_synchronize();
      pc_late_out = pc_late_out + 1, p->fw.busy = false;  // (after this it may be gone)
    }
  }
}
#endif

// A piece of type T with its room, in PSRAM (PIECE(T) at the end of its piece.h)
template <class T> static Piece *piece_new(float share) {
  const size_t own = (sizeof(T) + 15) & ~(size_t)15, room = (sizeof(HaloItem) * T::items + 15) & ~(size_t)15;
  const size_t all = own + room + T::items * PIECE_CHARS;
#ifdef __EMSCRIPTEN__  // (from a line of the cache on — 32 bytes: a heavy piece minds which of its numbers lie in one)
  uint8_t *m = (uint8_t *)aligned_alloc(32, (all + 31) & ~(size_t)31);
  if (m) memset(m, 0, all);
#else
  uint8_t *m = (uint8_t *)heap_caps_aligned_calloc(32, 1, all, MALLOC_CAP_SPIRAM);
  if (!m) m = (uint8_t *)heap_caps_aligned_calloc(32, 1, all, MALLOC_CAP_DEFAULT);
#endif
  if (!m) return nullptr;
  T *p = new (m) T();
  p->fw.mem = m, p->fw.it = (HaloItem *)(m + own), p->fw.chars = (char *)(m + own + room), p->fw.cap = T::items, p->fw.fs = share;
  for (int i = 0; i < T::items; i++) new (p->fw.it + i) HaloItem();
  return p;
}
#define PIECE(T) \
  static Piece *make(float share) { return piece_new<T>(share); }

struct PieceDef {
  const char *id;
  Piece *(*make)(float);
  float share;
};
#if __has_include("pieces_in.h")
#include "pieces_in.h"  // (studio.py: this firmware's pieces and the table PIECES)
#else
static const PieceDef PIECES[] = {{nullptr, nullptr, 1}};
#endif

#ifdef __EMSCRIPTEN__
// A piece this engine was built without (one's own, and no Emscripten to build it; or it doesn't compile): its place and
// its name — on the board, after a Load, it is itself
struct PieceStub : Piece {
  void frame(float) override {
    char name[40];
    snprintf(name, sizeof(name), "%s", fw.L->icon);
    for (char *c = name; *c; c++)
      if (*c == '-') *c = ' ';
    const float k = fminf(1, (screen_w() - 72) / (width(gl_t20, name) + 1)) * 0.96f, w = width(gl_t20, name) * k + 56, h = 72;
    pill(0, 0, w, h, 24, 0x3A3E44), pill(0, 0, w - 4, h - 4, 22, 0x1B1C1F);
    fw.fs = 1 / k, text(gl_t20, name, 0, 0, 0x9A9A9F), fw.fs = 1;
  }
};
#endif

static Piece *pc_held;        // the piece a drag is for
static char pc_cmd_line[96];  // "piece <name> <words>": for the next frame
static volatile bool pc_cmd_on;

static void pc_layer_free(FaceRun &R) {
  Piece *p = R.pc;
  R.pc = nullptr;
  if (!p) return;
  if (pc_held == p) pc_held = nullptr;
  p->finish();
  void *mem = p->fw.mem;
  p->~Piece();
  free(mem);
}

static void pc_layer_build(const FaceScreen &S, int i) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  for (const PieceDef &d : PIECES)
    if (d.id && L.icon && !strcmp(d.id, L.icon)) R.pc = d.make(d.share);
#ifdef __EMSCRIPTEN__
  if (!R.pc && L.icon) R.pc = piece_new<PieceStub>(1);
#endif
  if (!R.pc) return;
  R.pc->fw.L = &L;
  R.pc->start();
}

// Its place and size, then what it shows now; what it showed before and does not any more goes
static void pc_layout(const FaceScreen &S, int i, float alpha, const HaloView &v0) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  R.ax = CX + L.dx, R.ay = CY + L.dy;
  Piece *p = R.pc;
  if (!p) return;
  PieceFw &w = p->fw;
  w.L = &L, w.ax = R.ax, w.ay = R.ay, w.a = alpha, w.v = v0;
  const float k = p->size();  // (its size: the screen's view scaled round its middle — all it shows grows from there)
  w.v.s = v0.s * k, w.v.x = v0.x + (R.ax - HALO_W * 0.5f) * (1 - k) * v0.s, w.v.y = v0.y + (R.ay - HALO_H * 0.5f) * (1 - k) * v0.s;
  const uint32_t now = halo_ms();
  w.dt = w.last ? fminf(0.05f, (now - w.last) * 0.001f) : 0, w.last = now;
  w.was = w.n, w.n = 0, w.rolls_was_n = w.rolls_n, w.rolls_n = 0;
  memcpy(w.rolls_was, w.rolls, sizeof(w.rolls));
  w.box[0] = w.box[1] = 0, w.box[2] = w.box[3] = -1;
  if (p->shown() > 0.004f) p->frame(w.dt);
  for (int j = w.n; j < w.was; j++)
    if (w.it[j].shown) w.it[j].alpha = 0, halo_item_commit(w.it[j]);
  for (int j = 0; j < w.rolls_was_n; j++) {
    bool here = false;
    for (int q = 0; q < w.rolls_n; q++) here |= w.rolls[q] == w.rolls_was[j];
    if (!here) halo_roll_layout(*w.rolls_was[j], 0, 0, 0, 0, nullptr, w.v);
  }
  for (int j = 0; j < w.n; j++) box_add(R.box, w.it[j]);
  for (int j = 0; j < w.rolls_n; j++)
    for (const HaloRollCell &c : w.rolls[j]->c) box_add(R.box, c.in);
  if (w.box[2] >= w.box[0]) {
    if (R.box[2] < R.box[0]) memcpy(R.box, w.box, sizeof(R.box));
    R.box[0] = fminf(R.box[0], w.box[0]), R.box[1] = fminf(R.box[1], w.box[1]);
    R.box[2] = fmaxf(R.box[2], w.box[2]), R.box[3] = fmaxf(R.box[3], w.box[3]);
  }
}

static void pc_draw(const FaceScreen &S, int i) {
  Piece *p = S.run[i].pc;
  if (!p || p->shown() <= 0.004f) return;
  const PieceFw &w = p->fw;
  for (int j = 0, r = 0; j <= w.n; j++) {
    for (; r < w.rolls_n && w.roll_at[r] <= j; r++) halo_roll_draw(*w.rolls[r]);
    if (j < w.n) halo_item_draw(w.it[j]);
  }
  p->paint();
}

// The finger of a screen that is still and on top: a drag that began on a piece that takes it — its; a tap — the top
// piece's under the finger that wants it (a layer with a link opens its screen instead: face_update)
static Piece *pc_under(const FaceScreen &S, float x, float y, bool grab, int &from) {
  for (int i = from; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    const FaceRun &R = S.run[i];
    if (L.kind != FL_PIECE || L.hidden || !R.pc || R.box[2] < R.box[0] || (grab && !R.pc->grabs())) continue;
    if (x < R.box[0] - 8 || x > R.box[2] + 8 || y < R.box[1] - 8 || y > R.box[3] + 8) continue;
    from = i - 1;
    return R.pc;
  }
  from = -1;
  return nullptr;
}
static inline float pc_x(const Piece &p, float x) { return (x - p.px(0)) / p.scale(); }
static inline float pc_y(const Piece &p, float y) { return (y - p.py(0)) / p.scale(); }
static bool pc_finger(const FaceScreen &S) {
  const HaloFinger &f = halo_finger;
  if (f.tap && !f.owner)
    for (int i = S.n - 1; i >= 0;)
      if (Piece *p = pc_under(S, f.x, f.y, false, i))
        if (p->tap(pc_x(*p, f.x), pc_y(*p, f.y))) return true;
  return false;
}
// Before Halo's navigation (face_tick): the drag on a piece that takes one — not from the very edge, where the gestures
// of the watch begin (from the bottom one — a piece that asks for it: a screen of its own is left by a swipe up)
static const FaceScreen *pc_top();  // (face.h: the screen on top, at rest — nullptr while one moves)
static void pc_tick() {
  if (pc_cmd_on) {
    char *rest = strchr(pc_cmd_line, ' ');
    if (rest) *rest++ = 0;
    for (int s = 0; s < face_scr_n; s++)
      for (int i = 0; i < face_scr[s].n; i++)
        if (face_scr[s].run && face_scr[s].run[i].pc && face_scr[s].layers[i].icon && !strcmp(face_scr[s].layers[i].icon, pc_cmd_line))
          face_scr[s].run[i].pc->command(rest ? rest : "");
    pc_cmd_on = false;
  }
  const HaloFinger &f = halo_finger;
  if (f.pressed) {
    const FaceScreen *S = pc_top();
    int i = S ? S->n - 1 : -1;
    const bool low = f.edge == HALO_EDGE_BOTTOM;
    pc_held = S && (low || f.edge == HALO_EDGE_NONE) ? pc_under(*S, f.x, f.y, true, i) : nullptr;
    if (low && pc_held && !pc_held->grabs_bottom()) pc_held = nullptr;
  }
  if (!pc_held) return;
  if (f.dragging && !halo_finger_claim(pc_held)) return void(pc_held = nullptr);
  if (f.dragging || (f.released && f.owner == pc_held)) pc_held->drag(pc_x(*pc_held, f.x), pc_y(*pc_held, f.y), f.down);
  if (!f.down) pc_held = nullptr;
}
static void pc_command(const char *a) {
  while (*a == ' ') a++;
  if (pc_cmd_on) return;
  snprintf(pc_cmd_line, sizeof(pc_cmd_line), "%s", a);
  pc_cmd_on = true;
}
