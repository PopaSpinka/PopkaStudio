// facepick.h — Watch faces: the faces picked in the studio (App → Watch faces), changed on the watch itself (24 Dec 2026,
// the user's pick: web/mockups/watch206-picker.html, look 3 — "the deck"; its motion is the mockup's, number for number).
// A card of the gallery opens it (a palette; the card's second line — the face that is on: fp_card_sub). The faces lie
// one behind another, the one in front at the left; a swipe turns them round and round; a tap on the front one — it is on:
// the ring and the tick come to it, then it grows over the whole glass and is the home. A tap beside it — the next one.
//
// What it is made of. Every face is a screen of the project (its layers — the studio's to change), the deck — a screen of
// its own with one layer over the whole glass (FL_FACEPICK); the layer's text is the list: a line a face — its screen,
// its number in the project (hex), its name (studio.py face_deck). The home's own face is the first of them, by its
// screen 0. Put on, a face is copied into face_scr[0] with what is the home's and not a face's — the quick settings, the
// Agent (fp_extra) —, so everything that looks at the home (Always On, the taps, the panel) finds it as any other home.
// The home's own layers stay where layers.h has them (fp->own): Live writes there (fp_screen, fp_live).
// The pick is kept in flash by the face's number till a Load that changes the home's own face (fp_load, fp_save_poll).
//
// The cards are pictures, made on the watch from the same layers: the face drawn at its full size off the screen, 32 rows
// at a time, and taken down to the front card's 312 × 256 px (fp_slice). Only what is lit of it is kept, 27–140 KB a face,
// in PSRAM. They are made while nothing moves — in the gallery already, once its card is there — a few ms a frame, and again
// when the minute, the weather or the battery changed. So a swipe costs the pictures only, not the faces (some are a
// thousand shapes each).
//
// The watch's core (docs/popkawatch-core.md): no timers, no wake-ups, nothing held awake; all of it lives in PSRAM (fp),
// the internal memory is the phone visits'. Commands: faces — what is there; faces N — face N on, as by a tap.
#pragma once
#include <new>
#ifndef __EMSCRIPTEN__
#include <Preferences.h>
#endif

extern const HaloFont gl_fp_t26, gl_fp_ic20;  // the name, the tick (studio.py: WATCH_APP_FONTS)

// ---------- The mockup's numbers (web/mockups/watch206-picker/src/watch.js, LOOKS[3], DECK) ----------
#define FP_K 0.62f       // the card in front: its size, its middle
#define FP_X 186.0f
#define FP_Y 204.0f
#define FP_STEP 300.0f   // the finger's way a card
#define FP_AWAY 400.0f   // how far a card goes to the left as it leaves
#define FP_GLASS 114.0f  // the glass's own corners
// The places: in front, behind it 1, 2, 3, not seen yet — the middle, the size, the light
static const float FP_DECK[5][3] = {{186, 0.62f, 1}, {257, 0.55f, 0.62f}, {321, 0.48f, 0.4f}, {374, 0.41f, 0.22f}, {414, 0.34f, 0}};
#define FP_ACC 0xFF9FC6
#define FP_EDGE 0x3D3F44
#define FP_DARK 0x181C20

#define FP_MAX 48    // faces (the project's screens: studio.py MAX_SCREENS)
#define FP_ARC 136   // rows of a corner at most: the glass's and the ring round it
#define FP_SHOW 6    // cards on the screen at once
#define FP_PW 312    // a picture, px: the front card one to one
#define FP_PH 256
#define FP_CHUNK 16  // it is kept by pieces of a row
#define FP_CW 20     // pieces in a row
#define FP_ROW (FP_CW * FP_CHUNK)  // px of a row of it with its last piece whole
#define FP_COLS ((HALO_W + FP_CHUNK - 1) / FP_CHUNK)  // the same for the big picture: the whole glass
#define FP_WORDS ((HALO_H + 31) / 32)                 // its rows, a bit each
#define FP_SLICE 32  // rows of the glass drawn at once for it

// A card's picture: only its lit pieces, column by column — held wide the screen is drawn by tall narrow bands, and a band
// goes down the few columns it needs, a cache line after a line (by rows each row was a leap through the PSRAM: 10 ms a frame)
struct FpPic {
  struct Col {
    uint32_t lit[FP_WORDS];    // the rows with a piece here: bit v & 31 of word v / 32
    uint32_t flat[FP_WORDS];   // … with a piece of one colour (a tile, a bar: between two such nothing is counted)
    uint32_t same[FP_WORDS];   // … and of the colour of the row above it: not read at all
    uint32_t at;               // where its pieces begin in px, one under another
  } col[FP_COLS];
  int w, h;                    // its size, px
  float k;                     // of the glass
  int gap;                     // px left for a black piece: 0, or a whole one's (the big picture: every piece has its place)
  uint32_t n;                  // px in all
  uint16_t px[1];              // FP_CHUNK + 1 each: the next piece's first too (a pixel of the screen lies between two)
};
struct FpFace {
  int16_t s;       // its screen; 0 — the home's own face
  uint32_t key;    // its number in the project
  char name[40];
  FpPic *pic;
  uint32_t of;     // the moment it shows (fp_moment)
  uint32_t ver;    // counts its pictures (another one — the card is drawn again)
  bool stale;      // its layers changed since
  float up;        // the first picture comes up out of the black
};
struct FpCard {    // a card of this frame, on the screen's own px
  const FpPic *pic;
  uint32_t ver;
  float cx, cy, k, hw, hh, r;  // its middle, size, half sides, corners
  float in, out;               // the ring: from … to, px out of the card's edge
  float open;                  // what it hides: so far out of its edge
  uint32_t ring;
  int lit, ring_a;             // the picture's light 0..32, the ring's 0..256
  const uint16_t *on_black;    // the ring's colour on black, by its light / 4
  const uint8_t (*arc)[2];     // a round corner of the ring, so many rows out of the straight side: where it begins and ends
  bool on, grow;               // the face that is on; the card that grows (the home itself draws it)
};
struct FpSpring {  // without a swing, its exact step (the mockup's Spring): x — to
  float x, to, v;
  void put(float q) { x = to = q, v = 0; }
  bool run(float dt, float resp) {
    if (x == to && v == 0) return false;
    const float w = 2 * HALO_PI / resp, y = x - to, b = v + w * y, e = expf(-w * dt);
    x = to + (y + b * dt) * e, v = (v - w * b * dt) * e;
    if (fabsf(x - to) < 0.0008f && fabsf(v) < 0.01f) x = to, v = 0;
    return x != to || v != 0;
  }
};
struct FpAll {
  FpFace face[FP_MAX];
  int n;                     // how many (the home's own first, if it has one)
  const FaceScreen *deck;    // the deck's screen, its number, its layer
  int deck_s, deck_i;
  FaceScreen own;            // the home's own layers, wherever the home is now
  FaceScreen put;            // the home with another face on it (n 0 — the home's own is on)
  FaceScreen next;           // … being built (n 0 — none)
  int next_at, next_f;       // its next layer; the face
  int next_n;                // how many of its layers are the face's
  int put_n;
  bool bare;                 // the home has no face of its own: the first of the others is on it
  int on, home;              // the face with the mark; the face the home shows (-1 — none: bare)
  // the motion
  FpSpring x, press;
  float g0;                  // where the finger found it
  uint8_t way;               // the finger: 0 — none, 1 — down, 2 — sideways (ours), 3 — someone else's
  float pop, wait, grow;     // the tick's jump 0..1; till the card grows, s; its growth 0..1 (each < 0 — none)
  int grow_j;                // the card that grows
  bool go;                   // to the home: next frame
  bool here;                 // the deck was on top in the last frame
  uint8_t rest;              // 1 — the gallery with the deck's card is still, 2 — the deck is
  // the frame
  FpCard card[FP_SHOW];
  int nc;
  int16_t cut[FP_SHOW + 1][HALO_H];  // a card's first column in this row the cards in front leave seen
  float box[4];              // where the cards were drawn
  uint32_t seen;             // what they showed (0 — nothing)
  float a;                   // how much of the deck is seen
  uint8_t arc[FP_SHOW][FP_ARC][2];   // (FpCard's)
  uint16_t ring[2][65];
  int tick[2];               // the cards with a tick (-1 — none): with three or four faces one of them is in the deck twice
  HaloItem *it;              // the name, the counter, the tick: its rim, its circle, its mark
  AppHead head;
  char count[24];
  float m26, m20, mic;       // the letters' middles
  // the picture being made
  int mk;                    // its face (-1 — none)
  int mk_y, mk_row;          // the next row of the glass; of the picture
  uint32_t mk_of, mk_n;      // the moment; px kept so far
  uint16_t *band, *out;      // the glass's rows; the pieces kept (as many as there can be)
  uint32_t *sum;             // the picture's rows being added up: red and blue, green — this row's, the next one's; a row's
  uint32_t lit[2];           // … their pieces with something in them
  uint32_t mask[FP_PH], at[FP_PH];
  // the front face's picture as big as the glass: made while the deck stands, for its growth (live it is drawn anew by its
  // layers every frame — 17 ms of both cores)
  FpPic *big;
  int big_f;                 // its face (-1 — none, or not whole yet)
  uint32_t big_of, big_ver;  // … the moment, and which small one it goes with
  int lively, by_pic;         // growths drawn by the layers, by the picture (`faces`)
  bool stir;                 // the cards were drawn anew in the last frame
  bool mk_big, grow_big;     // it is the one being made; the growth goes by it
  uint32_t made, made_us;    // (faces: how many, how long)
  uint32_t moment, moment_ms;
  // flash
  uint32_t stamp;            // the home's own face, folded: another — a Load changed it
  bool dirty;
  uint32_t dirty_ms;
};
static FpAll *fp;  // (the one word of internal memory)
static FaceScreen *fp_shot;  // face.h: laid out and drawn instead of the screen asked for — a card's picture is being made
static volatile int fp_cmd = -1;

enum { FPI_NAME, FPI_COUNT, FPI_RIM, FPI_DISC, FPI_MARK, FPI_TICK = 3, FPI_N = FPI_RIM + 2 * FPI_TICK };  // (a tick: three; two of them)

template <class T> static T *fp_alloc(size_t n) {
#ifdef __EMSCRIPTEN__
  return (T *)calloc(n, sizeof(T));
#else
  return (T *)heap_caps_calloc(n, sizeof(T), MALLOC_CAP_SPIRAM);  // (never the internal memory)
#endif
}
static inline int fp_round(float x) { return halo_floor(x + 0.5f); }
static inline int fp_mod(int i, int n) { return ((i % n) + n) % n; }
static inline float fp_inout(float p) {
  const float q = 2 - 2 * p;
  return p < 0.5f ? 4 * p * p * p : 1 - q * q * q * 0.5f;
}
static inline float fp_mix(float a, float b, float t) { return a + (b - a) * t; }
static inline uint32_t fp_hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t fp_hash(uint32_t h, const char *s) {
  for (; s && *s; s++) h = fp_hash(h, (uint8_t)*s);
  return fp_hash(h, (uint32_t)0);
}
// What of the home is not a face: it stays whatever face is on
static inline bool fp_extra(uint8_t k) { return k == FL_SHADE || k == FL_TALK || k == FL_KPART; }
static bool fp_growing() { return fp && fp->grow >= 0; }

// ---------- The faces ----------
static void fp_free(FaceScreen &S) {
  for (int i = 0; i < S.n; i++) face_layer_clear(S.run[i]), S.run[i].~FaceRun();
  free(S.run), free(S.layers);
  S.run = nullptr, S.layers = nullptr, S.n = 0;
}
// The home's layers are these now. The Agent finds its own among them again
static void fp_home_is(const FaceScreen &S) {
  FaceScreen &H = face_scr[0];
  H.layers = S.layers, H.run = S.run, H.n = S.n;
#if HAS_TALK
  if (tk && tk_scr == &H)
    for (int i = 0; i < H.n; i++)
      if (H.layers[i].kind == FL_TALK) tk_layer_build(H, i);
#endif
}
// The home's own face again, at once (its layers as they are)
static void fp_undo() {
  if (!fp) return;
  FpAll &P = *fp;
  if (P.next.n) fp_free(P.next);
  P.next.n = 0;
  if (P.put.n) fp_home_is(P.own), fp_free(P.put);
  P.put.n = 0, P.home = P.bare ? -1 : 0;
}

// The list: a line a face — its screen, its number, its name. A face that was there keeps its picture
static void fp_read(const char *s) {
  FpAll &P = *fp;
  bool own = false;
  for (int i = 0; i < P.own.n; i++) own |= !fp_extra(P.own.layers[i].kind) && !P.own.layers[i].hidden;
  FpFace *was = P.n ? fp_alloc<FpFace>(P.n) : nullptr;
  const int was_n = was ? P.n : 0;
  if (was) memcpy(was, P.face, P.n * sizeof(FpFace));
  P.n = 0, P.mk = P.big_f = -1, P.mk_big = false, P.bare = !own;
  while (s && *s && P.n < FP_MAX) {
    char *e;
    const long scr = strtol(s, &e, 10);
    const uint32_t key = strtoul(e, &e, 16);
    while (*e == ' ') e++;
    const char *end = strchr(e, '\n');
    const int len = end ? (int)(end - e) : (int)strlen(e);
    if (scr >= 0 && scr < face_scr_n && scr != P.deck_s && (scr || own)) {
      FpFace &f = P.face[P.n++];
      f = FpFace{};
      for (int i = 0; i < was_n; i++)
        if (was[i].key == key && was[i].pic) f = was[i], was[i].pic = nullptr;
      f.s = (int16_t)scr, f.key = key;
      const int m = len < (int)sizeof(f.name) - 1 ? len : (int)sizeof(f.name) - 1;
      memcpy(f.name, e, m), f.name[m] = 0;
    }
    s = end ? end + 1 : e + len;
  }
  for (int i = 0; i < was_n; i++) free(was[i].pic);
  free(was);
  if (!P.put.n) P.home = P.bare ? -1 : 0;
  if (P.on >= P.n) P.on = 0;
}
static int fp_find(uint32_t key) {
  for (int i = 0; i < fp->n; i++)
    if (fp->face[i].key == key) return i;
  return -1;
}
static void fp_layer_build(const FaceScreen &S, int i) {
  if (!fp) {
    fp = fp_alloc<FpAll>(1);
    if (!fp) return;
    FpAll &P = *fp;
    new (&P.own) FaceScreen(), new (&P.put) FaceScreen(), new (&P.next) FaceScreen();
    P.own.n = P.put.n = P.next.n = 0;
    P.it = gw_items(FPI_N), P.pop = P.wait = P.grow = -1, P.tick[0] = P.tick[1] = P.mk = -1;
    P.m26 = halo_text_mid(gl_fp_t26, "0"), P.m20 = halo_text_mid(gl_t20, "0"), P.mic = halo_text_mid(gl_fp_ic20, "\uf00c");
  }
  FpAll &P = *fp;
  P.deck = &S, P.deck_i = i, P.deck_s = (int)(&S - face_scr);
  if (!P.put.n) P.own.layers = face_scr[0].layers, P.own.run = face_scr[0].run, P.own.n = face_scr[0].n;
  fp_read(S.layers[i].text);
}
// A gallery card that opens the deck (gallery_wide.h; asked before the deck is built too)
static bool fp_opens(const FaceLayer &L) {
  if (L.tap <= 0 || L.tap >= face_scr_n) return false;
  const FaceScreen &T = face_scr[L.tap];
  for (int i = 0; i < T.n; i++)
    if (T.layers[i].kind == FL_FACEPICK) return true;
  return false;
}
// … its second line — the face that is on (nullptr — not such a card)
static const char *fp_card_sub(const FaceLayer &L) {
  return fp && fp->n && L.tap > 0 && L.tap == fp->deck_s && L.tap < face_scr_n ? fp->face[fp->on].name : nullptr;
}

// ---------- Another face on the home ----------
// Its layers and the home's extras, copied; built one a frame while the tick jumps (fp_next_step), then put in place
static bool fp_next_begin(int f) {
  FpAll &P = *fp;
  if (P.next.n) fp_free(P.next);
  P.next.n = 0, P.next_f = f, P.next_at = 0;
  if (f == P.home) return true;
  const int s = P.face[f].s;
  if (!s) return P.next_n = 0, true;  // (the home's own: its layers are there)
  const FaceScreen &F = face_scr[s];
  int n = F.n;
  for (int i = 0; i < P.own.n; i++) n += fp_extra(P.own.layers[i].kind);
  FaceLayer *l = fp_alloc<FaceLayer>(n);
  FaceRun *r = fp_alloc<FaceRun>(n);
  if (!l || !r) return free(l), free(r), false;
  int m = 0;
  for (int i = 0; i < F.n; i++) l[m++] = F.layers[i];
  P.next_n = m;
  for (int i = 0; i < P.own.n; i++)
    if (fp_extra(P.own.layers[i].kind)) l[m++] = P.own.layers[i];
  for (int i = 0; i < n; i++) new (r + i) FaceRun();
  P.next.layers = l, P.next.run = r, P.next.n = n;
  return true;
}
// One layer more; true — all are there
static bool fp_next_step(bool warm = true) {
  FpAll &P = *fp;
  if (P.next_f == P.home) return true;
  FaceScreen &S = P.face[P.next_f].s ? P.next : P.own;
  if (P.next_at >= S.n) return true;
  const int i = P.next_at++;
  if (fp_extra(S.layers[i].kind)) {  // (the panel, the Agent: one of a kind, built already)
    if (&S == &P.next) S.run[i].box[2] = S.run[i].box[3] = -1, S.run[i].ax = S.run[i].ay = NAN;
  } else {
    face_layer_build(S, i);  // (the home's own too: its rolling digits stood while it was away)
#if HAS_WFACE
    if (warm && S.layers[i].kind == FL_WFACE) {  // (its dots are counted now, not in the first frame of the growth)
      halo_damage_hold(true);
      wf_layout(S, i, S.layers[i].hidden ? 0 : 1, HaloView()), wf_layout(S, i, 0, HaloView());
      halo_damage_hold(false);
    }
#endif
  }
  return P.next_at >= S.n;
}
static void fp_next_put() {
  FpAll &P = *fp;
  if (P.next_f == P.home) return;
  FaceScreen old = {};
  old.layers = P.put.layers, old.run = P.put.run, old.n = P.put.n;
  P.put.layers = P.next.layers, P.put.run = P.next.run, P.put.n = P.next.n, P.put_n = P.next_n;
  P.next.layers = nullptr, P.next.run = nullptr, P.next.n = 0;
  fp_home_is(P.put.n ? P.put : P.own);
  if (old.n) fp_free(old);
  P.home = P.next_f;
}
// At once, without a move (the start; the studio's page after a change)
static void fp_put_now(int f) {
  if (!fp || f < 0 || f >= fp->n) return;
  fp->wait = fp->pop = -1, fp->go = false;
  if (!fp_next_begin(f)) return;
  while (!fp_next_step(false)) {}
  fp_next_put(), fp->on = f;
}

// ---------- Live (live.h): the project's layers, wherever the home is ----------
static const FaceScreen &fp_project(int s) { return s == 0 && fp ? fp->own : face_scr[s]; }  // (asked from another task too: own stays)
static FaceScreen &fp_screen(int s) { return s == 0 && fp && fp->put.n ? fp->own : face_scr[s]; }
// Layer i of screen s changed: its card is made again; on the home — there too
static void fp_live(int s, int i, const FaceLayer &was) {
  if (!fp) return;
  FpAll &P = *fp;
  for (int f = 0; f < P.n; f++)
    if (P.face[f].s == s) P.face[f].stale = true;
  if (!P.put.n) return;
  const FaceLayer &L = fp_screen(s).layers[i];
  int at = -1;
  if (s) {
    if (P.face[P.home].s == s && i < P.put_n) at = i;
  } else if (fp_extra(L.kind)) {
    at = P.put_n;
    for (int j = 0; j < i; j++) at += fp_extra(P.own.layers[j].kind);
  } else {
    fp_put_now(0);  // (the home's own face is being changed: it is shown)
    return halo_damage_all();
  }
  if (at < 0 || at >= P.put.n) return;
  P.put.layers[at] = L;
#if HAS_TALK
  if (L.kind == FL_TALK) tk_layer_build(face_scr[0], at);  // (it stays the home's)
#endif
  if (!fp_extra(L.kind) && face_layer_rebuild(was, L)) face_layer_build(face_scr[0], at);
  halo_damage_all();
}
#ifdef __EMSCRIPTEN__
// The editor's page: the project's layers come anew (studio_api.h: studio_set). Before — the home's own ones back; after —
// the list, the pictures of the faces that changed (a bit a screen), the face that was on. pinned — a copy that shows one
// screen of the map: the home there is always the project's
static uint32_t fp_kept, fp_front;
static void fp_page_before() {
  fp_kept = fp && fp->n && fp->put.n ? fp->face[fp->home].key : 0;
  fp_front = fp && fp->n ? fp->face[fp_mod(fp_round(fp->x.to), fp->n)].key : 0;
  fp_undo();
}
static void fp_page_after(uint64_t changed, bool pinned) {
  int at = -1;
  for (int s = 0; s < face_scr_n && at < 0; s++)
    for (int i = 0; i < face_scr[s].n; i++)
      if (face_scr[s].layers[i].kind == FL_FACEPICK) at = i, fp_layer_build(face_scr[s], i);
  for (int s = 0; s < face_scr_n; s++)  // (its card in a gallery: made before the deck was there)
    for (int i = 0; i < face_scr[s].n; i++)
      if (face_scr[s].layers[i].kind == FL_CARD && fp_opens(face_scr[s].layers[i])) gal_rebuild(face_scr[s]);
  if (!fp) return;
  if (at < 0) return (void)(fp->n = 0, fp->deck = nullptr, fp->deck_s = -1);
  for (int f = 0; f < fp->n; f++)
    if (changed >> fp->face[f].s & 1) fp->face[f].stale = true;
  if (pinned) {  // (the deck on the map: the face in front stays there; it is gone — the one in its place)
    const int f = fp_find(fp_front), i = f >= 0 ? f : fp->n ? fp_mod(fp_round(fp->x.to), fp->n) : 0;
    if (fp_mod(fp_round(fp->x.to), max(fp->n, 1)) != i || fp->n < 3) fp->x.put((float)i);
    return;
  }
  const int f = fp_kept ? fp_find(fp_kept) : -1;
  if (fp->n) fp_put_now(f < 0 ? 0 : f), fp->x.put((float)fp->on);
}
static void fp_pinned_update(float dt) {  // (the deck on the map turns to the face just picked: faces at …)
  if (fp && fp->n) fp->x.run(dt > 0.05f ? 0.05f : dt, 0.42f);
}
#endif

// ---------- The pick in flash ----------
static uint32_t fp_stamp() {  // the home's own face, folded: its numbers, its words, its fonts by their size
  uint32_t h = 2166136261u;
  for (int i = 0; i < fp->own.n; i++) {
    const FaceLayer &L = fp->own.layers[i];
    if (fp_extra(L.kind)) continue;
    const uint32_t v[] = {L.kind, fc_fbits(L.dx), fc_fbits(L.dy), fc_fbits(L.k), L.color, L.color2, L.color3, (uint32_t)(uint8_t)L.spacing,
                          fc_fbits(L.p), fc_fbits(L.p2), fc_fbits(L.p3), L.font ? (uint32_t)L.font->size : 0,
                          L.font2 ? (uint32_t)L.font2->size : 0};
    for (const uint32_t q : v) h = fp_hash(h, q);
    h = fp_hash(fp_hash(fp_hash(h, L.text), L.sub), L.icon);
  }
  return h;
}
#ifndef __EMSCRIPTEN__
static void fp_load() {  // (settings_load, in setup(): before the first frame)
  if (!fp || !fp->n) return;
  fp->stamp = fp_stamp();
  int f = -1;
  Preferences p;
  if (p.begin("faces", false)) {
    if (p.getUInt("def", 0) != fp->stamp) p.clear(), p.putUInt("def", fp->stamp);  // (a Load with another home: that one)
    else if (p.isKey("on")) f = fp_find(p.getUInt("on", 0));
    p.end();
  }
  fp_put_now(f < 0 ? 0 : f);  // (0 — the home's own: there already; a home without one — the first of the others)
  LOG("faces: %d, on %d (%s)\n", fp->n, fp->on, fp->face[fp->on].name);
}
static void fp_save_poll() {  // (settings_poll, in loop(): 0.8 s after the pick)
  if (!fp || !fp->dirty || millis() - fp->dirty_ms < 800) return;
  fp->dirty = false;
  Preferences p;
  if (!p.begin("faces", false)) return;
  p.putUInt("def", fp->stamp), p.putUInt("on", fp->face[fp->on].key);
  p.end();
  LOG("faces: saved — %s\n", fp->face[fp->on].name);
}
#endif

// ---------- A card's picture ----------
// What the faces show now, folded: another — their pictures are old
static uint32_t fp_moment() {
  wf_read();
  const struct tm &t = wf_now.t;
  uint32_t h = fp_hash(fp_hash(fp_hash(2166136261u, t.tm_min), t.tm_hour), t.tm_yday);
  h = fp_hash(fp_hash(fp_hash(fp_hash(h, wf_now.sky), wf_now.pct), wf_now.chg), wf_now.deg);
  return fp_hash(fp_hash(fp_hash(h, fc_h24), fc_kind), fc_temp) | 1;
}
static bool fp_rolling(const FaceScreen &S) {  // (digits on their way to the new minute)
  for (int i = 0; i < S.n; i++)
    if (S.run[i].roll.n && halo_roll_busy(S.run[i].roll)) return true;
  return false;
}
// Face f laid out (seen or not) as a still picture, nothing of it for the screen: the damage it asks for is dropped
struct FpStill {
  bool calm, hid[FP_CW];
  FaceScreen &S;
  explicit FpStill(FaceScreen &s) : S(s) {
    wf_read();  // (before the calm: it counts Always On's minutes by it)
    calm = fc_calm, fc_calm = true, fp_shot = &S;
    halo_damage_hold(true);
    for (int i = 0, m = 0; i < S.n && m < FP_CW; i++)
      if (fp_extra(S.layers[i].kind)) hid[m++] = S.layers[i].hidden, S.layers[i].hidden = true;
  }
  ~FpStill() {
    for (int i = 0, m = 0; i < S.n && m < FP_CW; i++)
      if (fp_extra(S.layers[i].kind)) S.layers[i].hidden = hid[m++];
    halo_damage_hold(false);
    fc_calm = calm, fp_shot = nullptr;
  }
};
#pragma GCC push_options
#pragma GCC optimize("O2")
// The picture's row j, added up: the glass's round corners cut out of it, its lit pieces kept
static void fp_row_out(FpAll &P, int j) {
  P.mask[j] = 0, P.at[j] = P.mk_n;
  if (!P.lit[0]) return;
  const uint32_t *rb = P.sum, *g = rb + FP_ROW;
  uint16_t *row = (uint16_t *)(P.sum + 6 * FP_ROW);  // (its px, and one more: the black after the last piece)
  const float r = FP_GLASS * FP_K, X = CX * FP_K - r, qy = fabsf(j + 0.5f - FP_PH / 2) - (CY * FP_K - r);
  int full = FP_PW;  // from the middle: so many px are whole
  if (qy > 0) {
    const float t = (r - 0.5f) * (r - 0.5f) - qy * qy;
    full = t > 0 ? (int)(X + halo_sqrt(t)) : 0;
  }
  memset(row, 0, (FP_ROW + 1) * sizeof(uint16_t));
  uint32_t lit = 0;
  for (uint32_t m = P.lit[0]; m; m &= m - 1) {
    const int i0 = __builtin_ctz(m) * FP_CHUNK;
    for (int i = i0; i < i0 + FP_CHUNK && i < FP_PW; i++) {
      uint32_t c = rb[i], d = g[i];
      if (!(c | d)) continue;
      const float dx = fabsf(i + 0.5f - FP_PW / 2);
      if (dx + 0.5f > full) {  // (at a corner's edge)
        const float qx = dx - X, s = qx > 0 ? halo_sqrt(qx * qx + qy * qy) - r : qy - r;
        const uint32_t w = (uint32_t)(halo_clamp01(0.5f - s) * 256);
        c = ((c >> 16) * w >> 8) << 16 | ((c & 0xFFFF) * w >> 8), d = d * w >> 8;
      }
      const uint32_t v = (((c >> 16) + 1024) >> 11) << 11 | ((d + 1024) >> 11) << 5 | (((c & 0xFFFF) + 1024) >> 11);
      if (v) row[i] = (uint16_t)v, lit |= 1u << (i >> 4);
    }
  }
  for (int c = 0; c < FP_CW - 1; c++)
    if (row[(c + 1) * FP_CHUNK]) lit |= 1u << c;  // (its last px lies next to a lit one)
  for (uint32_t m = lit; m; m &= m - 1) {
    memcpy(P.out + P.mk_n, row + __builtin_ctz(m) * FP_CHUNK, (FP_CHUNK + 1) * sizeof(uint16_t));
    P.mk_n += FP_CHUNK + 1;
  }
  P.mask[j] = lit;
}
// Row v's piece of a column, whole there: is it of one colour, and is the one above it too
static void fp_flat(FpPic::Col &K, const uint16_t *s, int v) {
  for (int i = 1; i <= FP_CHUNK; i++)
    if (s[i] != s[0]) return;
  K.flat[v >> 5] |= 1u << (v & 31);
  if (v && K.flat[(v - 1) >> 5] >> ((v - 1) & 31) & 1 && s[-(FP_CHUNK + 1)] == s[0]) K.same[v >> 5] |= 1u << (v & 31);
}
// The pieces kept row by row (which: mask; where a row's begin: at — moved on here) — column by column
static void fp_columns(FpPic &p, const uint32_t *mask, uint32_t *at, const uint16_t *out, uint32_t n) {
  uint16_t *to = p.px;
  p.n = n, p.w = FP_PW, p.h = FP_PH, p.k = FP_K, p.gap = 0;
  memset(p.col, 0, sizeof p.col);
  for (int c = 0; c < FP_CW; c++) {
    FpPic::Col &K = p.col[c];
    K.at = to - p.px;
    for (int v = 0; v < FP_PH; v++) {
      if (!(mask[v] >> c & 1)) continue;
      K.lit[v >> 5] |= 1u << (v & 31);
      memcpy(to, out + at[v], (FP_CHUNK + 1) * sizeof(uint16_t));
      fp_flat(K, to, v);
      to += FP_CHUNK + 1, at[v] += FP_CHUNK + 1;
    }
  }
}
static void fp_row_done(FpAll &P) {  // that row — out, the next one in its place
  fp_row_out(P, P.mk_row++);
  memcpy(P.sum, P.sum + 2 * FP_ROW, 2 * FP_ROW * sizeof(uint32_t));
  P.lit[0] = P.lit[1], P.lit[1] = 0;
}
// A row of the glass (y) into the picture's: each px goes to the one or two of the picture's it lies on, by how much
static void fp_shrink(FpAll &P, const uint16_t *src, int y) {
  uint32_t *rb = P.sum + 4 * FP_ROW, *g = rb + FP_ROW;  // (this row's, shrunk across)
  uint32_t lit = 0;
  // (px x of the glass: from (x − CX) · K + 156 on, K wide; its shares of 64 by where its ends fall — a whole px of the
  // picture gets 64 of them exactly)
  int w0 = fp_round((0 - CX) * FP_K * 64 + FP_PW * 32);
  const uint32_t *q = (const uint32_t *)src;
  for (int x = 0; x < HALO_W; x++) {
    if (!(x & 1) && !q[x >> 1]) {  // (two black ones)
      x++;
      w0 = fp_round((x + 1 - CX) * FP_K * 64 + FP_PW * 32);
      continue;
    }
    const int w1 = fp_round((x + 1 - CX) * FP_K * 64 + FP_PW * 32);
    const uint32_t v = HALO_PX(src[x]);
    if (v) {
      const uint32_t c = (v & 0xF800) << 5 | (v & 31), d = (v >> 5) & 63;
      const int i = w0 >> 6, e = (i + 1) << 6;
      const int a = (w1 < e ? w1 : e) - w0, b = w1 - w0 - a;
      if (!(lit >> (i >> 4) & 1)) lit |= 1u << (i >> 4), memset(rb + (i & ~15), 0, 64), memset(g + (i & ~15), 0, 64);
      rb[i] += c * a, g[i] += d * a;
      if (b) {
        const int j = i + 1;
        if (!(lit >> (j >> 4) & 1)) lit |= 1u << (j >> 4), memset(rb + (j & ~15), 0, 64), memset(g + (j & ~15), 0, 64);
        rb[j] += c * b, g[j] += d * b;
      }
    }
    w0 = w1;
  }
  // … and into the one or two rows it lies on
  const int v0 = fp_round((y - CY) * FP_K * 32 + FP_PH * 16), v1 = fp_round((y + 1 - CY) * FP_K * 32 + FP_PH * 16);
  const int j = v0 >> 5, e = (j + 1) << 5;
  const int share[2] = {(v1 < e ? v1 : e) - v0, v1 > e ? v1 - e : 0};
  for (int k = 0; k < 2; k++) {
    if (!share[k]) continue;
    uint32_t *to = P.sum + 2 * k * FP_ROW, *tg = to + FP_ROW;
    for (uint32_t m = lit; m; m &= m - 1) {
      const int c = __builtin_ctz(m), i0 = c * FP_CHUNK;
      const bool had = P.lit[k] >> c & 1;
      for (int i = i0; i < i0 + FP_CHUNK; i++) {
        to[i] = (had ? to[i] : 0) + rb[i] * share[k];
        tg[i] = (had ? tg[i] : 0) + g[i] * share[k];
      }
    }
    P.lit[k] |= lit;
  }
  if (v1 >= e) fp_row_done(P);  // (the picture's row j is whole)
}
// The big picture's row y: its lit pieces, the glass's round corners cut out
static void fp_big_begin(FpAll &P) {
  FpPic &p = *P.big;
  P.big_f = -1;
  p.w = HALO_W, p.h = HALO_H, p.k = 1, p.gap = FP_CHUNK + 1, p.n = FP_COLS * HALO_H * (FP_CHUNK + 1);
  memset(p.col, 0, sizeof p.col);
  for (int c = 0; c < FP_COLS; c++) p.col[c].at = c * HALO_H * (FP_CHUNK + 1);
}
static void fp_big_row(FpPic &p, uint16_t *src, int y) {
  const float r = FP_GLASS, qy = fabsf(y + 0.5f - CY) - (CY - r);
  if (qy > 0) {
    const float t = (r + 0.5f) * (r + 0.5f) - qy * qy, u = (r - 0.5f) * (r - 0.5f) - qy * qy;
    const int out = t > 0 ? halo_floor(r - halo_sqrt(t)) : (int)r, in = u > 0 ? halo_floor(r - halo_sqrt(u)) + 1 : (int)r;
    for (int x = 0; x < in; x++)
      for (int side = 0; side < 2; side++) {
        uint16_t &q = src[side ? HALO_W - 1 - x : x];
        if (!q) continue;
        const float qx = r - x - 0.5f;
        const uint32_t w = x < out ? 0 : (uint32_t)(halo_clamp01(r + 0.5f - halo_sqrt(qx * qx + qy * qy)) * 32 + 0.5f), v = HALO_PX(q);
        q = HALO_PX((uint16_t)((v >> 11) * w >> 5 << 11 | ((v >> 5 & 63) * w >> 5) << 5 | (v & 31) * w >> 5));
      }
  }
  for (int c = 0; c < FP_COLS; c++) {
    const uint16_t *s = src + c * FP_CHUNK;
    const int n = HALO_W - c * FP_CHUNK < FP_CHUNK + 1 ? HALO_W - c * FP_CHUNK : FP_CHUNK + 1;
    uint32_t any = 0;
    for (int i = 0; i < n; i++) any |= s[i];
    if (!any) continue;
    uint16_t *to = p.px + p.col[c].at + y * (FP_CHUNK + 1);
    for (int i = 0; i <= FP_CHUNK; i++) to[i] = i < n ? HALO_PX(s[i]) : 0;
    p.col[c].lit[y >> 5] |= 1u << (y & 31);
    fp_flat(p.col[c], to, y);
  }
}
#pragma GCC pop_options

static FaceScreen &fp_face_scr(const FpFace &f) { return f.s ? face_scr[f.s] : fp->own; }
static void fp_keep();
// The next rows of the picture being made; after the last ones — it is there. false — nothing to make it in
static bool fp_slice() {
  FpAll &P = *fp;
  if (!P.band) {  // (once: 32 KB of the glass's rows, 174 KB of pieces)
    P.band = fp_alloc<uint16_t>(HALO_W * FP_SLICE), P.out = fp_alloc<uint16_t>(FP_PH * FP_CW * (FP_CHUNK + 1));
    P.sum = fp_alloc<uint32_t>(7 * FP_ROW);
    if (!P.band || !P.out || !P.sum) return false;
  }
  if (P.mk_big && !P.big) {
    P.big = (FpPic *)fp_alloc<uint8_t>(sizeof(FpPic) + FP_COLS * HALO_H * (FP_CHUNK + 1) * sizeof(uint16_t));
    if (!P.big) return P.mk = -1, P.mk_big = false;
  }
  if (P.mk_y >= HALO_H) {
    if (P.mk_big) P.big_f = P.mk, P.big_of = P.mk_of, P.big_ver = P.face[P.mk].ver, P.mk = -1, P.mk_big = false;
    else fp_keep();
    return true;
  }
  FpFace &f = P.face[P.mk];
  FaceScreen &S = fp_face_scr(f);
  const uint32_t t0 = micros();
  const bool live = !f.s && !P.put.n;  // (the home's own layers, on the home now)
  {
    FpStill still(S);
    if (!P.mk_y) {
      P.mk_n = 0, P.mk_row = 0, P.lit[0] = P.lit[1] = 0, P.mk_of = fp_moment();
      if (P.mk_big) fp_big_begin(P);
      else f.stale = false;
      if (!f.s && P.put.n)  // (away from the home: its rolling digits stood — made as they are now)
        for (int i = 0; i < S.n; i++)
          if (!fp_extra(S.layers[i].kind) && S.layers[i].kind != FL_WFACE) face_layer_build(S, i);
    }
    screen_layout(1, HaloView());
    const HaloBand was = hb;
    const int rows = HALO_H - P.mk_y < FP_SLICE ? HALO_H - P.mk_y : FP_SLICE;
    memset(P.band, 0, HALO_W * rows * sizeof(uint16_t));
    hb.buf = P.band, hb.y = P.mk_y, hb.rows = rows, hb.x0 = 0, hb.x1 = HALO_W - 1, hb.bx = 0, hb.w = HALO_W;
    screen_draw(1);
    hb = was;
    for (int y = 0; y < rows; y++) P.mk_big ? fp_big_row(*P.big, P.band + y * HALO_W, P.mk_y + y) : fp_shrink(P, P.band + y * HALO_W, P.mk_y + y);
    P.mk_y += rows;
    if (live) screen_layout(1, HaloView{0, 0, 1, 0});
  }
  P.made_us += micros() - t0;
  return true;
}
// The rows are all there: kept by columns (a slice of its own: ~3 ms of leaps through the PSRAM)
static void fp_keep() {
  FpAll &P = *fp;
  FpFace &f = P.face[P.mk];
  const uint32_t t0 = micros();
  while (P.mk_row < FP_PH) fp_row_done(P);  // (the last one: a few rows of the glass' bottom)
  FpPic *p = (FpPic *)fp_alloc<uint8_t>(sizeof(FpPic) + P.mk_n * sizeof(uint16_t));
  if (p) {
    fp_columns(*p, P.mask, P.at, P.out, P.mk_n);
    free(f.pic), f.pic = p;
  }
  P.made_us += micros() - t0;
  f.of = P.mk_of, f.ver++, P.made++;  // (no room: the old one stays)
  P.mk = -1;
}
// The next face whose picture is wanted: the front one, those behind it, then the rest round. near — only what the deck
// opens with (the gallery: the others wait for the deck); -1 — all are there
static bool fp_big_of(int f);
static int fp_wanted(bool near) {
  FpAll &P = *fp;
  const uint32_t now = fp_moment();
  if (now != P.moment) P.moment = now, P.moment_ms = halo_ms();
  const int c = fp_mod(near ? P.on : fp_round(P.x.x), P.n);
  for (int pass = 0; pass < 2; pass++)  // (first those that have none)
    for (int i = 0; i < P.n; i++) {
      const int f = fp_mod(c + i, P.n);
      const FpFace &F = P.face[f];
      if (pass ? near && i > 3 : F.pic != nullptr) continue;
      if (F.of == now && !F.stale) continue;
      if (F.pic && halo_ms() - P.moment_ms < 1500 && fp_rolling(fp_face_scr(F))) continue;
      // (the front one is as it is now: its big picture before the others' new minute — it may be picked next)
      if (pass && !near && i && !P.mk_big && P.mk < 0 && P.face[c].of == now && !P.face[c].stale && !fp_big_of(c)) return -1;
      if (pass && !near && i && P.mk_big) return -1;
      return f;
    }
  return -1;
}
static bool fp_big_of(int f) {  // the big picture is this face's, as it is now
  const FpAll &P = *fp;
  return P.big && P.big_f == f && P.big_ver == P.face[f].ver && P.big_of == fp_moment() && !P.face[f].stale;
}
// Pictures for so long, µs
static void fp_make(bool near, uint32_t us) {
  FpAll &P = *fp;
  const uint32_t t0 = micros();
  do {
    if (P.mk_big && (near || P.mk != fp_mod(fp_round(P.x.x), P.n) || fp_wanted(false) >= 0)) P.mk = -1, P.mk_big = false;  // (another in front)
    if (P.mk < 0) {
      P.mk = fp_wanted(near), P.mk_y = 0;
      if (P.mk < 0) {  // (all the small ones are there)
        const int f = fp_mod(fp_round(P.x.x), P.n);
        if (near || fp_big_of(f)) return;
        P.mk = f, P.mk_big = true;
      }
    }
    if (!fp_slice()) return;
  } while (micros() - t0 < us);
}

// ---------- The deck's frame ----------
static void fp_place(float d, float &cx, float &k, float &a) {
  if (d < 0) return (void)(cx = FP_DECK[0][0] + d * FP_AWAY, k = FP_DECK[0][1], a = 1 + d);
  const int i = d >= 3 ? 3 : (int)d;
  const float *A = FP_DECK[i], *B = FP_DECK[i + 1];
  cx = fp_mix(A[0], B[0], d - i), k = fp_mix(A[1], B[1], d - i), a = fp_mix(A[2], B[2], d - i);
}
static bool fp_has(int j) { return fp->n > 2 || (j >= 0 && j < fp->n); }  // (round and round, when there is enough to turn)
static void fp_ring_table(uint16_t *to, uint32_t c) {
  for (int i = 0; i <= 64; i++)
    to[i] = HALO_PX((uint16_t)(((c >> 19 & 31) * i + 32) >> 6 << 11 | ((c >> 10 & 63) * i + 32) >> 6 << 5 | ((c >> 3 & 31) * i + 32) >> 6));
}
static FpCard &fp_card(float cx, float cy, float k, float a, float ring_a, int f, const HaloView &v) {
  FpAll &P = *fp;
  FpCard &C = P.card[P.nc++];
  const FpFace &F = P.face[f];
  const float u = k / 0.52f < 0.62f ? 0.62f : k / 0.52f > 1 ? 1 : k / 0.52f, S = k * v.s;
  C.on = f == P.on, C.grow = false, C.pic = F.pic, C.ver = F.ver;
  C.cx = halo_view_x(v, cx), C.cy = halo_view_y(v, cy), C.k = S, C.hw = CX * S, C.hh = CY * S, C.r = FP_GLASS * S;
  const float e = (C.on ? 6 * u : 1.5f) * v.s, w = (C.on ? 4.5f * u : 2) * v.s;
  C.in = e - w * 0.5f, C.out = e + w * 0.5f, C.open = C.out > 3 * v.s ? C.out : 3 * v.s;
  C.ring = C.on ? FP_ACC : FP_EDGE, C.on_black = P.ring[C.on];
  if (!P.ring[1][64]) fp_ring_table(P.ring[0], FP_EDGE), fp_ring_table(P.ring[1], FP_ACC);
  C.lit = (int)(a * F.up * 32 + 0.5f), C.ring_a = (int)(ring_a * 256 + 0.5f);
  return C;
}
// A ring's round corner row by row, px from the corner's middle — with room to spare: what a px gets is counted there
static void fp_arc(FpCard &C, uint8_t (*to)[2]) {
  const float R1 = C.r + C.out + 1, R0 = C.r + C.in - 1;
  for (int i = 0; i < FP_ARC && i < R1; i++) {
    const float a = R0 * R0 - (i + 1) * (i + 1), b = R1 * R1 - i * i;
    to[i][0] = R0 > 0 && a > 0 ? (uint8_t)halo_sqrt(a) : 0, to[i][1] = b > 0 ? (uint8_t)(halo_sqrt(b) + 1) : 0;
  }
  C.arc = to;
}
// Which columns each card leaves of those behind it: they only ever stick out at the right (their left edges lie further
// right, and they are smaller), so — the first one, row by row
static void fp_cuts() {
  FpAll &P = *fp;
  memset(P.cut[0], 0, sizeof P.cut[0]);
  for (int n = 0; n < P.nc; n++) {
    const FpCard &C = P.card[n];
    int16_t *to = P.cut[n + 1];
    memcpy(to, P.cut[n], sizeof P.cut[n]);
    const float o = C.open + 0.5f, R = C.r + o, X = C.cx + C.hw - C.r, Y = C.hh - C.r;
    int y0 = halo_floor(C.cy - C.hh - o + 0.5f), y1 = halo_floor(C.cy + C.hh + o - 0.5f);
    y0 = y0 < 0 ? 0 : y0, y1 = y1 > HALO_H - 1 ? HALO_H - 1 : y1;
    for (int y = y0; y <= y1; y++) {
      const float q = fabsf(y + 0.5f - C.cy) - Y, t = q <= 0 ? R * R : R * R - q * q;
      if (t <= 0) continue;
      const int x = halo_floor(X + (q <= 0 ? R : halo_sqrt(t))) + 1;
      if (x > to[y]) to[y] = (int16_t)(x > HALO_W ? HALO_W : x);
    }
  }
}
// The tick at a card's lower right corner; it comes with a small jump
static void fp_tick_put(int n, float cx, float cy, float k, float a, const HaloView &v) {
  FpAll &P = *fp;
  HaloItem *it = P.it + FPI_TICK * n;
  float j = 1;
  if (P.pop >= 0) {
    const float q = halo_clamp01(P.pop), e = 1 - q / 0.6f;
    j = q < 0.6f ? 1.28f * (1 - e * e * e) : 1.28f - 0.28f * fp_inout((q - 0.6f) / 0.4f);
  }
  const float in = FP_GLASS * k * (1 - 0.70710678f), x = cx + CX * k - in, y = cy + CY * k - in, r = 17 * k / FP_K * j;
  gw_circle(it[FPI_RIM], x, y, r + 3.5f * j, 1, 0x000000, a, false);
  gw_circle(it[FPI_DISC], x, y, r, 1, FP_ACC, a, false);
  gw_text(it[FPI_MARK], gl_fp_ic20, "\uf00c", P.mic, 1, x, y, r * 1.16f / 20, FP_DARK, a, nullptr);
  for (int i = FPI_RIM; i <= FPI_MARK; i++) halo_view_commit(it[i], v);
}
static void fp_box(float *b, const FpCard &C) {
  const float o = C.out + 1;
  b[0] = fminf(b[0], C.cx - C.hw - o), b[1] = fminf(b[1], C.cy - C.hh - o);
  b[2] = fmaxf(b[2], C.cx + C.hw + o), b[3] = fmaxf(b[3], C.cy + C.hh + o);
}
// Everything of the deck through the view; grow — the front card's way to the whole glass, 0..1 (< 0 — it stands)
static void fp_put(const HaloView &v, float al, float grow) {
  FpAll &P = *fp;
  const int c = fp_round(P.x.x), n = P.n;
  const float a = al * v.a;
  P.nc = 0, P.tick[0] = P.tick[1] = -1, P.a = a;
  float tx[2] = {}, ty[2] = {}, tk[2] = {}, ta[2] = {};
  const auto tick = [&](int card, float cx, float cy, float k, float ca) {
    const int t = P.tick[0] < 0 ? 0 : 1;
    if (P.tick[t] < 0) P.tick[t] = card, tx[t] = cx, ty[t] = cy, tk[t] = k, ta[t] = ca;
  };
  if (a > 0.004f && n) {
    if (grow >= 0) {  // (in front of all: the home itself, that big; its ring goes)
      const float k = fp_mix(FP_K, 1, grow), x = fp_mix(FP_X, CX, grow), y = fp_mix(FP_Y, CY, grow), ra = halo_clamp01(1 - grow * 1.8f);
      FpCard &C = fp_card(x, y, k, 0, k > 0.98f ? 0 : ra, P.on, v);
      C.grow = true, C.pic = P.grow_big ? P.big : nullptr, C.lit = P.grow_big ? 32 : 0;
      if (ra > 0) tick(0, x, y, k, ra);
    }
    const float da = grow >= 0 ? halo_clamp01(1 - grow * 2.4f) : 1;
    for (int j = c - 1; j <= c + 5 && P.nc < FP_SHOW && da > 0; j++) {
      const float d = j - P.x.x;
      if (d < -1 || d > 4 || (grow >= 0 && j == P.grow_j) || !fp_has(j)) continue;
      float cx, k, ca;
      fp_place(d, cx, k, ca);
      if (j == c) k *= 1 - 0.035f * P.press.x;
      if (ca < 0.01f) continue;
      const int f = fp_mod(j, n);
      const float q = ca * da * a;
      fp_card(cx, FP_Y, k, q, q, f, v);
      if (f == P.on) tick(P.nc - 1, cx, FP_Y, k, ca * da);
    }
  }
  // what is seen, folded: another — the cards' old place and the new one are drawn again
  float b[4] = {1e9f, 1e9f, -1e9f, -1e9f};
  uint32_t h = P.nc ? 2166136261u : 0;
  for (int i = 0; i < P.nc; i++) {
    const FpCard &C = P.card[i];
    const uint32_t q[] = {fc_fbits(C.cx), fc_fbits(C.cy), fc_fbits(C.k), (uint32_t)C.lit, (uint32_t)C.ring_a, C.on,
                          C.pic ? C.ver : 0, C.grow};
    for (const uint32_t w : q) h = fp_hash(h, w);
    fp_box(b, C);
  }
  if (h != P.seen) {
    P.stir = true;
    if (P.seen) halo_damage_f(P.box[0], P.box[1], P.box[2], P.box[3]);
    if (h) halo_damage_f(b[0], b[1], b[2], b[3]);
    P.seen = h, memcpy(P.box, b, sizeof b);
    if (P.nc) fp_cuts();
    for (int i = 0; i < P.nc; i++) fp_arc(P.card[i], P.arc[i]);
  }
  // the words: the name in front fades between two faces
  const float wa = grow >= 0 ? halo_clamp01(1 - grow * 2.4f) : 1, near = 1 - fminf(1, fabsf(P.x.x - c) * 2.4f);
  if (n) {
    const FpFace &F = P.face[fp_has(c) ? fp_mod(c, n) : c < 0 ? 0 : n - 1];
    snprintf(P.count, sizeof P.count, TR(FL_FACEPICK, "%d of %d", "%d из %d"), fp_mod(c, n) + 1, n);
    const float room = 452 - halo_text_width(gl_t20, P.count) - 18 - 50, w = halo_text_width(gl_fp_t26, F.name);
    gw_text(P.it[FPI_NAME], gl_fp_t26, F.name, P.m26, 0, 50, 360, w > room ? room / w : 1, GL_TEXT, near * wa * al, &halo_black);
    gw_text(P.it[FPI_COUNT], gl_t20, P.count, P.m20, 2, 452, 360, 1, GL_DIM, wa * al, &halo_black);
    P.it[FPI_NAME].on_black = P.it[FPI_COUNT].on_black = true;
    halo_view_commit(P.it[FPI_NAME], v), halo_view_commit(P.it[FPI_COUNT], v);
  }
  ah_layout(P.head, TR(FL_FACEPICK, "Watch faces", "Циферблаты"), 0, wa * al, v);
  for (int t = 0; t < 2; t++) fp_tick_put(t, tx[t], ty[t], tk[t], P.tick[t] >= 0 ? ta[t] * al : 0, v);
}
static void fp_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  if (!fp || fp->deck != &S || fp->deck_i != i || fp_shot) return;
  FpAll &P = *fp;
  FaceRun &Q = S.run[i];
  Q.ax = CX, Q.ay = CY;
  if (P.grow >= 0) return;  // (on its way to the home: the face's side shows it — fp_grow_layout)
  if (Q.box[2] <= Q.box[0]) P.seen = 0;  // (its screen made anew: drawn whatever was)
  Q.box[0] = Q.box[1] = 0, Q.box[2] = HALO_W, Q.box[3] = HALO_H;
#ifdef __EMSCRIPTEN__  // (the page: at once, those that are seen)
  if (a * v.a > 0.004f && P.n) {
    const uint32_t now = fp_moment();
    for (int d = -1; d < 6; d++) {
      const int j = fp_round(P.x.x) + d;
      if (!fp_has(j)) continue;
      FpFace &F = P.face[fp_mod(j, P.n)];
      if (F.of == now && !F.stale) continue;
      if (F.pic && fp_rolling(fp_face_scr(F))) continue;
      P.mk = fp_mod(j, P.n), P.mk_y = 0;
      while (P.mk >= 0 && fp_slice()) {}
      F.up = 1;
    }
  }
#endif
  fp_put(v, a, -1);
}
// The home while the picked face grows: laid out that big, the deck going out around it
static void fp_grow_layout() {
  const float h = fp_inout(halo_clamp01(fp->grow));
  HaloView v;
  v.s = fp_mix(FP_K, 1, h), v.x = fp_mix(FP_X, CX, h) - CX, v.y = fp_mix(FP_Y, CY, h) - CY;
  if (!fp->grow_big) screen_layout(0, v);
  fp_put(HaloView(), 1, h);
}

// ---------- Drawing ----------
#pragma GCC push_options
#pragma GCC optimize("O2", "fast-math", "no-tree-loop-distribute-patterns", "no-stack-protector")  // (small; no memcpy for six px)
#define FP_SP(p) (((p) | (uint32_t)(p) << 16) & 0x07E0F81Fu)  // a pixel's three colours apart, room above each
// Between four px of the picture: first across — a row of a piece at the screen's own px, its colours apart — then between
// two such rows. A row's across serves the next row of the screen too. Rounded, not cut off: cut off, green has a bit more,
// and dim greys turn green. The S3 does eight px at once (`faces check`: the same numbers); 16 px of the screen lie in a
// piece at most: a card is never bigger than its picture — fp_card_draw
struct alignas(16) FpAcross {  // two times eight px: red × 1024, green × 16, blue × 32 (a product and a sum of two fit 15 bits)
  struct { uint16_t r[8], g[8], b[8]; } of[2];
};
struct alignas(16) FpFetch {  // where the screen's px of a column lie in a piece (sixteen at most, eight and eight)
  struct { uint16_t near[8], far[8]; } k[2];  // the shares of 32 of a px of the piece and of the next one
  // little left out between them — eight px as they lie from the first one's place on, and the same a px further, two,
  // three: which of the eight go by which (else each is fetched by itself: twice as long)
  uint16_t of[2][4][8];
  int32_t most[2];           // the furthest of them
  int32_t n;
  bool fits;
  uint8_t at[16];
};
static void fp_fetch(FpFetch &F, int32_t U, int32_t dU, int n) {
  memset(&F, 0, sizeof F);
  F.n = n, F.fits = true;
  for (int i = 0; i < n; i++, U += dU) {
    const int b = i >> 3, j = i & 7, w = U >> 11 & 31, by = (U >> 16) - F.at[i - j] - j;
    F.at[i] = U >> 16, F.k[b].far[j] = w, F.k[b].near[j] = 32 - w;
    const int d = j ? by : 0;
    if (d > 3) F.fits = false;
    else {
      F.of[b][d][j] = 0xFFFF;
      if (d > F.most[b]) F.most[b] = d;
    }
  }
}
static void fp_across_c(FpAcross &h, const uint16_t *s, const FpFetch &F) {
  for (int i = 0; i < F.n; i++) {
    const uint32_t p = s[F.at[i]], q = s[F.at[i] + 1], u = F.k[i >> 3].near[i & 7], v = F.k[i >> 3].far[i & 7];
    auto &o = h.of[i >> 3];
    o.r[i & 7] = (uint16_t)(((p & 0xF800) * u >> 6) + ((q & 0xF800) * v >> 6));
    o.g[i & 7] = (uint16_t)(((p & 0x07E0) * u >> 6) + ((q & 0x07E0) * v >> 6));
    o.b[i & 7] = (uint16_t)((p & 31) * u + (q & 31) * v);
  }
}
static void fp_down_c(uint16_t *o, const FpAcross &ha, const FpAcross &hb_, uint32_t w0, uint32_t w1, int n) {
  for (int i = 0; i < n; i++) {
    const auto &a = ha.of[i >> 3], &b = hb_.of[i >> 3];
    const int j = i & 7;
    o[i] = HALO_PX((uint16_t)((a.r[j] * w0 + b.r[j] * w1 + 16384) >> 15 << 11 | (a.g[j] * w0 + b.g[j] * w1 + 256) >> 9 << 5 |
                              (a.b[j] * w0 + b.b[j] * w1 + 512) >> 10));
  }
}
#if CONFIG_IDF_TARGET_ESP32S3 && !defined(__EMSCRIPTEN__)
#define FP_EIGHT(v) {v, v, v, v, v, v, v, v}
alignas(16) static const uint16_t FP_MASK[3][8] = {FP_EIGHT(0xF800), FP_EIGHT(0x07E0), FP_EIGHT(0x001F)};
alignas(16) static const uint16_t FP_ROUND[3][8] = {FP_EIGHT(16384), FP_EIGHT(256), FP_EIGHT(512)};
// q0, q1 — the px and those next to them; a line's load is for the next ones: the unit waits for nothing
#define FP_ACROSS_8                                   \
  "ee.vld.128.ip q2, %[k], 16\n"                      \
  "ee.vld.128.ip q3, %[k], 16\n"                      \
  "ee.vld.128.ip q4, %[m], 16\n"                      \
  "ssai 6\n"                                          \
  "ee.andq q5, q0, q4\n"                              \
  "ee.andq q6, q1, q4\n"                              \
  "ee.vmul.u16.ld.incp q4, %[m], q5, q5, q2\n"        \
  "ee.vmul.u16 q6, q6, q3\n"                          \
  "ee.andq q7, q0, q4\n"                              \
  "ee.vadds.s16 q5, q5, q6\n"                         \
  "ee.andq q6, q1, q4\n"                              \
  "ee.vmul.u16.ld.incp q4, %[m], q7, q7, q2\n"        \
  "ee.vmul.u16.st.incp q5, %[o], q6, q6, q3\n"        \
  "ee.andq q0, q0, q4\n"                              \
  "ee.andq q1, q1, q4\n"                              \
  "ee.vadds.s16 q7, q7, q6\n"                         \
  "ssai 0\n"                                          \
  "ee.vmul.u16.st.incp q7, %[o], q0, q0, q2\n"        \
  "ee.vmul.u16 q1, q1, q3\n"                          \
  "addi %[m], %[m], -48\n"                            \
  "ee.vadds.s16 q0, q0, q1\n"                         \
  "ee.vst.128.ip q0, %[o], 16\n"
static inline __attribute__((always_inline)) void fp_across(FpAcross &h, const uint16_t *s, const FpFetch &F) {
  const uint16_t *m = FP_MASK[0], *kk = F.k[0].near;
  uint16_t *o = h.of[0].r;
  int n = F.n;
  if (F.fits) {
    for (int b = 0; n > 0; b++, n -= 8) {
      const uint16_t *p = s + F.at[b * 8], *w = F.of[b][0];
      const int most = F.most[b];
      asm volatile("ee.ld.128.usar.ip q5, %[p], 16\n"
                   "ee.vld.128.ip q6, %[p], 16\n"
                   "ee.vld.128.ip q7, %[p], 0\n"
                   "ee.src.q q5, q5, q6\n"
                   "ee.src.q q6, q6, q7\n"  // (q5, q6 — sixteen px on from there)
                   "ee.vld.128.ip q4, %[w], 16\n"
                   "wur.sar_byte %[x2]\n"
                   "ee.andq q0, q5, q4\n"
                   "ee.src.q q2, q5, q6\n"  // (a px further)
                   "ee.andq q1, q2, q4\n"
                   "beqz %[most], 1f\n"
                   "ee.vld.128.ip q4, %[w], 16\n"
                   "wur.sar_byte %[x4]\n"
                   "ee.andq q2, q2, q4\n"
                   "ee.src.q q3, q5, q6\n"
                   "ee.orq q0, q0, q2\n"
                   "ee.andq q2, q3, q4\n"
                   "ee.orq q1, q1, q2\n"
                   "beqi %[most], 1, 1f\n"
                   "ee.vld.128.ip q4, %[w], 16\n"
                   "wur.sar_byte %[x6]\n"
                   "ee.andq q3, q3, q4\n"
                   "ee.src.q q2, q5, q6\n"
                   "ee.orq q0, q0, q3\n"
                   "ee.andq q3, q2, q4\n"
                   "ee.orq q1, q1, q3\n"
                   "beqi %[most], 2, 1f\n"
                   "ee.vld.128.ip q4, %[w], 0\n"
                   "wur.sar_byte %[x8]\n"
                   "ee.andq q2, q2, q4\n"
                   "ee.src.q q3, q5, q6\n"
                   "ee.orq q0, q0, q2\n"
                   "ee.andq q3, q3, q4\n"
                   "ee.orq q1, q1, q3\n"
                   "1:\n" FP_ACROSS_8
                   : [p] "+r"(p), [w] "+r"(w), [k] "+r"(kk), [m] "+r"(m), [o] "+r"(o)
                   : [most] "r"(most), [x2] "r"(2), [x4] "r"(4), [x6] "r"(6), [x8] "r"(8)
                   : "memory");
    }
    return;
  }
  alignas(16) uint32_t two[16];  // (each px with its neighbour, from any address: the chip can)
  const uint8_t *at = F.at;
  for (int i = 0; i < n; i += 4) {
    const uint32_t a = *(const uint32_t *)(s + at[i]), b = *(const uint32_t *)(s + at[i + 1]), c = *(const uint32_t *)(s + at[i + 2]),
                   d = *(const uint32_t *)(s + at[i + 3]);
    two[i] = a, two[i + 1] = b, two[i + 2] = c, two[i + 3] = d;
  }
  const uint32_t *p = two;
  for (; n > 0; n -= 8)
    asm volatile("ee.vld.128.ip q0, %[p], 16\n"
                 "ee.vld.128.ip q1, %[p], 16\n"
                 "ee.vunzip.16 q0, q1\n" FP_ACROSS_8
                 : [p] "+r"(p), [k] "+r"(kk), [m] "+r"(m), [o] "+r"(o)
                 :
                 : "memory");
}
#define FP_DOWN_8(q) /* eight px into q; q0 — the first of a's */        \
  "ee.ldqa.u16.128.ip %[h], 16\n" /* halves, to round */                  \
  "ee.vmulas.u16.qacc.ld.ip q1, %[b], 16, q0, q6\n"                       \
  "ee.vmulas.u16.qacc.ld.ip q0, %[a], 16, q1, q7\n"                       \
  "ee.srcmb.s16.qacc " q ", %[r], 0\n"                                    \
  "ee.ldqa.u16.128.ip %[h], 16\n"                                         \
  "ee.vmulas.u16.qacc.ld.ip q1, %[b], 16, q0, q6\n"                       \
  "ee.vmulas.u16.qacc.ld.ip q0, %[a], 16, q1, q7\n"                       \
  "ssai 11\n"                                                             \
  "ee.srcmb.s16.qacc q2, %[g], 0\n"                                       \
  "ee.ldqa.u16.128.ip %[h], -32\n"                                        \
  "ee.vmulas.u16.qacc.ld.ip q1, %[b], 16, q0, q6\n"                       \
  "ee.vsl.32 " q ", " q "\n"                                              \
  "ee.vmulas.u16.qacc.ld.ip q0, %[a], 16, q1, q7\n"                       \
  "ssai 5\n"                                                              \
  "ee.vsl.32 q2, q2\n"                                                    \
  "ee.srcmb.s16.qacc q5, %[l], 0\n"                                       \
  "ee.orq " q ", " q ", q2\n"                                             \
  "ee.orq " q ", " q ", q5\n"
static inline __attribute__((always_inline)) void fp_down(uint16_t *out, const FpAcross &ha, const FpAcross &hb_, uint32_t w0, uint32_t w1, int n) {  // (out — at 16 bytes, 16 px)
  const uint16_t w[2] = {(uint16_t)w0, (uint16_t)w1}, *pw = w, *a = ha.of[0].r, *b = hb_.of[0].r, *h = FP_ROUND[0];
  uint16_t *to = out;
  asm volatile("ee.vldbc.16.ip q6, %[w], 2\n"
               "ee.vldbc.16.ip q7, %[w], 0\n"
               "ee.vld.128.ip q0, %[a], 16\n" FP_DOWN_8("q3")
               "blti %[n], 8, 1f\n" FP_DOWN_8("q4")
               "1:\n"
               "ee.vunzip.8 q3, q4\n"  // (the high byte first)
               "ee.vzip.8 q4, q3\n"
               "ee.vst.128.ip q4, %[o], 16\n"
               "ee.vst.128.ip q3, %[o], 0\n"
               : [w] "+r"(pw), [a] "+r"(a), [b] "+r"(b), [o] "+r"(to), [h] "+r"(h)
               : [n] "r"(n - 1), [r] "r"(15), [g] "r"(9), [l] "r"(10)
               : "memory");
}
#else
static inline void fp_across(FpAcross &h, const uint16_t *s, const FpFetch &F) { fp_across_c(h, s, F); }
static inline void fp_down(uint16_t *o, const FpAcross &a, const FpAcross &b, uint32_t w0, uint32_t w1, int n) { fp_down_c(o, a, b, w0, w1, n); }
#endif
// A row of the screen between two of the picture's, from its px i on (a card in front hides some); w — their shares of 32
static inline __attribute__((always_inline)) void fp_row(uint16_t *o, const FpAcross &a, const FpAcross &b, uint32_t w0, uint32_t w1, int n, int i) {
  alignas(16) uint16_t out[16];
  fp_down(out, a, b, w0, w1, n);
  const uint16_t *from = out + i;  // (two px at a time; across a word's border it takes three times as long: in step)
  uint16_t *t = o + i;
  int go = n - i;
  if ((uintptr_t)t & 2) *t++ = *from++, go--;
  if ((uintptr_t)from & 2) {
    uint32_t was = *(const uint32_t *)(from - 1);
    from++;
    for (int c = go >> 1; c > 0; c--, from += 2, t += 2) {
      const uint32_t p = *(const uint32_t *)from;
      *(uint32_t *)t = was >> 16 | p << 16, was = p;
    }
    if (go & 1) *t = was >> 16;
    return;
  }
  for (int c = go >> 1; c > 0; c--, from += 2, t += 2) *(uint32_t *)t = *(const uint32_t *)from;
  if (go & 1) *t = *from;
}
// … all of one colour p
static inline __attribute__((always_inline)) void fp_row_flat(uint16_t *t, uint32_t p, uint32_t lit, int n) {
  uint32_t c = HALO_PX((uint16_t)(((p >> 11) * lit + 16) >> 5 << 11 | (((p >> 5 & 63) * lit + 16) >> 5) << 5 | ((p & 31) * lit + 16) >> 5));
  c |= c << 16;
  if ((uintptr_t)t & 2) *t++ = (uint16_t)c, n--;
  for (int k = n >> 1; k > 0; k--, t += 2) *(uint32_t *)t = c;
  if (n & 1) *t = (uint16_t)c;
}
// Small functions, called: in one with the loop over the rows the compiler ran out of registers and kept everything in
// memory — 300 cycles a row beside the 180 of the work. Both cores run them at once: from one and the same place they wait
// for each other's instructions, so core 0 has its own copies in the internal memory (as the dots: docs/dot-flow.md)
#if CONFIG_IDF_TARGET_ESP32S3 && !defined(__EMSCRIPTEN__)
#define FP_TWICE(name, args, pass)                                      \
  static void IRAM_ATTR __attribute__((noinline)) name##_0 args { name pass; } \
  static void __attribute__((noinline)) name##_1 args { name pass; }
FP_TWICE(fp_across, (FpAcross & h, const uint16_t *s, const FpFetch &F), (h, s, F))
FP_TWICE(fp_row, (uint16_t * o, const FpAcross &a, const FpAcross &b, uint32_t w0, uint32_t w1, int n, int i), (o, a, b, w0, w1, n, i))
FP_TWICE(fp_row_flat, (uint16_t * t, uint32_t p, uint32_t lit, int n), (t, p, lit, n))
#define FP_ON(name) (core ? name##_1 : name##_0)
#else
#define FP_ON(name) name
#endif
// One column of the picture's pieces: px xa..xb (16 at most) of the rows ya..yb. U — where px xa lies in the piece, V — row
// ya in the picture (16 bits of a px), both dU a px; lit — the card's light, of 32. The pieces lie one under another
#define FP_COL_ARGS const FpPic &P, const FpPic::Col &K, int xa, int xb, int ya, int yb, int32_t U, int32_t V, int32_t dU, uint32_t lit, const int16_t *cut
static inline __attribute__((always_inline)) void fp_pic_col(const int core, FP_COL_ARGS) {
  int first = -1, last = -1;  // (its lit rows)
  for (int i = 0; i < FP_WORDS; i++) {
    const uint32_t b = K.lit[i];
    if (!b) continue;
    if (first < 0) first = i * 32 + __builtin_ctz(b);
    last = i * 32 + 31 - __builtin_clz(b);
  }
  if (first < 0) return;
  if ((V >> 16) + 1 < first) {  // (on to the screen's first row that reaches one)
    const int skip = (((first - 1) << 16) - V + dU - 1) / dU;
    ya += skip, V += skip * dU;
  }
  const int end = (int)(((int64_t)last << 16) + 65535 - V) / dU + ya;  // (… and to the last one)
  if (yb > end) yb = end;
  int left = yb - ya + 1;  // rows to go
  if (left <= 0) return;
  int cur = V >> 16;  // the picture's row a, b — the next one
  const uint16_t *s = P.px + K.at;
  const int gap = P.gap;
  if (cur > 0) {
    if (gap) s += gap * cur;
    else {
      int lit = __builtin_popcount(K.lit[cur >> 5] & ((1u << (cur & 31)) - 1));
      for (int i = 0; i < cur >> 5; i++) lit += __builtin_popcount(K.lit[i]);
      s += (FP_CHUNK + 1) * lit;
    }
  }
  const int n = xb - xa + 1, wide = hb.w;
  uint16_t *o = hb.buf + (ya - hb.y) * wide + (xa - hb.bx);
  if (cut) cut += ya;
  if (dU == 65536 && lit == 32 && !((U | V) >> 11 & 31)) {  // px for px: the front card at rest
    for (s += U >> 16; left > 0; left--, cur++, o += wide) {
      const int i = cut && *cut > xa ? *cut - xa : 0;
      if (cut) cut++;
      if (cur < 0) continue;
      if (!(K.lit[cur >> 5] >> (cur & 31) & 1)) {
        s += gap;
        continue;
      }
      for (int x = i; x < n; x++) o[x] = HALO_PX(s[x]);
      s += FP_CHUNK + 1;
    }
    return;
  }
  FpFetch F;
  fp_fetch(F, U, dU, n);
  struct Row {                   // a row of the picture
    FpAcross h;
    const uint16_t *s;           // its piece, till it is counted across
    int32_t flat;                // its one colour (-1 — it has more)
  } h[3];                        // two in turn; one of nothing
  memset(&h[2], 0, sizeof h[2]), h[2].flat = -1;
  Row *const none = &h[2], *a = none, *b = none, *free = &h[0];
  cur -= 2;
  for (;; V += dU, o += wide) {
    for (int go = (V >> 16) - cur; go > 0; go--) {  // (one or two rows on; the first time two)
      a = b, b = none;
      const int next = ++cur + 1;
      if (next < 0 || next > last) continue;
      const uint32_t w = (uint32_t)next >> 5, bit = 1u << (next & 31);
      if (!(K.lit[w] & bit)) {
        s += gap;
        continue;
      }
      b = free, free = free == &h[0] ? &h[1] : &h[0];
      b->s = s, s += FP_CHUNK + 1;
      b->flat = !(K.flat[w] & bit) ? -1 : (K.same[w] & bit) && a->flat >= 0 ? a->flat : b->s[0];
    }
    int i = 0;
    if (cut) i = *cut > xa ? *cut - xa : 0, cut++;  // (a card in front hides some)
    if (a != b && i < n) {
      if (a->flat >= 0 && a->flat == b->flat) FP_ON(fp_row_flat)(o + i, a->flat, lit, n - i);
      else {
        if (a->s) FP_ON(fp_across)(a->h, a->s, F), a->s = nullptr;
        if (b->s) FP_ON(fp_across)(b->h, b->s, F), b->s = nullptr;
        const uint32_t w1 = ((uint32_t)(V >> 11 & 31) * lit + 16) >> 5;
        FP_ON(fp_row)(o, a->h, b->h, lit - w1, w1, n, i);
      }
    }
    if (--left <= 0) return;
  }
}
#if CONFIG_IDF_TARGET_ESP32S3 && !defined(__EMSCRIPTEN__)
static void IRAM_ATTR __attribute__((noinline)) fp_pic_col_0(FP_COL_ARGS) { fp_pic_col(0, P, K, xa, xb, ya, yb, U, V, dU, lit, cut); }
static void __attribute__((noinline)) fp_pic_col_1(FP_COL_ARGS) { fp_pic_col(1, P, K, xa, xb, ya, yb, U, V, dU, lit, cut); }
#define FP_PIC_COL (xPortGetCoreID() ? fp_pic_col_1 : fp_pic_col_0)
#else
static void fp_pic_col_1(FP_COL_ARGS) { fp_pic_col(1, P, K, xa, xb, ya, yb, U, V, dU, lit, cut); }
#define FP_PIC_COL fp_pic_col_1
#endif
// A card's ring in columns bx0..bx1, rows ya..yb. How much of a px it covers goes by how far the px is from the ring's middle
// line; near it that takes no root: (d² − M²) / 2M less a square of the same
static void fp_ring_draw(const FpCard &C, int bx0, int bx1, int ya, int yb, const int16_t *cut) {
  const float cx = C.cx - 0.5f, cy = C.cy - 0.5f, X = C.hw - C.r, Y = C.hh - C.r;  // (px by their middles)
  const float mid = (C.in + C.out) * 0.5f, M = C.r + mid, wide = C.out - C.in, al = C.ring_a, most = wide < 1 ? wide * al : al;
  const float edge = (wide * 0.5f + 0.5f) * al, R1 = C.r + C.out + 0.5f, R0 = C.r + C.in - 0.5f, mm = M * M;
  // (z / 2M − z² / 8M³, × al; z — 16ths: in whole numbers, a px takes a few steps)
  const float k1 = 0.5f / M;
  const int a1 = (int)(k1 * al * 4096), a2 = (int)(k1 * k1 * k1 * al * 4194304 + 0.5f), edge_i = (int)(edge * 16), most_i = (int)(most * 16);
  const int r5 = C.ring >> 19 & 31, g6 = C.ring >> 10 & 63, b5 = C.ring >> 3 & 31;
  const uint16_t *on_black = C.on_black;
  const auto put = [&](uint16_t *p, int a) {
    if (*p) halo_blend(p, r5, g6, b5, a);
    else *p = on_black[(a + 2) >> 2];
  };
  const auto cover = [&](float t) {  // (t — how far from the middle line, × al)
    const float c = edge - fabsf(t);
    return (int)(c > most ? most : c);
  };
  // the straight sides: the same few px in every row
  int16_t px[16], w[16];
  int m = 0;
  for (int side = -1; side < 2; side += 2) {
    const float l = cx + side * (C.hw + mid);
    for (int x = halo_floor(l - wide * 0.5f), e = x + 7; x < e; x++) {
      if (x < bx0 || x > bx1) continue;
      const int c = cover((x - l) * al);
      if (c > 0) px[m] = (int16_t)x, w[m++] = (int16_t)c;
    }
  }
  const bool left = bx0 < cx - X, right = bx1 > cx + X;  // (the round corners' columns are here)
  const int top = halo_floor(cy - Y), low = halo_floor(cy + Y) + 1;  // (rows top + 1 … low − 1 are straight)
  uint16_t *const buf = hb.buf - hb.bx;
  const int y0 = hb.y, wide_ = hb.w;
  for (int y = ya; y <= yb; y++) {
    if (!m && y > top && y < low) y = low;
    if (y > yb) break;
    int xa = bx0;
    if (cut && cut[y] > xa) xa = cut[y];
    if (xa > bx1) continue;
    uint16_t *row = buf + (y - y0) * wide_;
    if (y > top && y < low) {
      for (int i = 0; i < m; i++)
        if (px[i] >= xa) put(row + px[i], w[i]);
      continue;
    }
    const float qy = fabsf(y - cy) - Y;
    if (qy <= 0) {
      for (int i = 0; i < m; i++)
        if (px[i] >= xa) put(row + px[i], w[i]);
      continue;
    }
    if (qy >= R1) continue;
    const float qq = qy * qy;
    if (qy > R0) {  // over the straight top, or below the bottom
      const int flat = cover((qy - M) * al);
      if (flat > 0) {
        int x = halo_floor(cx - X) + 1, e = halo_floor(cx + X);
        for (x = x < xa ? xa : x, e = e > bx1 ? bx1 : e; x <= e; x++) put(row + x, flat);
      }
    }
    if ((!left && !right) || qy >= FP_ARC) continue;
    const int x0 = C.arc[(int)qy][0], x1 = C.arc[(int)qy][1];
    for (int side = 0; side < 2; side++) {
      if (!(side ? right : left)) continue;
      const float c = side ? cx + X : cx - X;
      int a = halo_floor(side ? c + x0 : c - x1), b = halo_floor(side ? c + x1 : c - x0) + 1;
      if (side && a <= c) a = halo_floor(c) + 1;
      if (!side && b >= c) b = halo_floor(c), b -= b == c && X > 0 ? 1 : 0;
      a = a < xa ? xa : a, b = b > bx1 ? bx1 : b;
      const float d0 = a - c;
      int d = (int)(d0 * 2048) + 1024, zz = (int)((d0 * d0 + qq - mm) * 1024);  // (1024ths; d — twice, and a half on)
      for (int x = a; x <= b; x++, zz += d, d += 2048) {
        const int z = zz >> 6;
        int t = (z * a1 >> 12) - ((z * z >> 14) * a2 >> 12);
        t = edge_i - (t < 0 ? -t : t);
        if (t < 16) continue;
        put(row + x, (t > most_i ? most_i : t) >> 4);
      }
    }
  }
}
// A card in this core's part of the band, right of what the cards in front hide (cut: a row's first column)
static void fp_card_draw(const FpCard &C, const int16_t *cut) {
  const float o = C.out + 1;
  if (C.cx + C.hw + o < hb.x0 || C.cx - C.hw - o > hb.x1 + 1) return;
  int ya = halo_floor(C.cy - C.hh - o), yb = halo_floor(C.cy + C.hh + o);
  ya = ya < hb.y ? hb.y : ya, yb = yb > hb.y + hb.rows - 1 ? hb.y + hb.rows - 1 : yb;
  if (cut)  // (rows with nothing of it here: those in front hide them)
    while (ya <= yb && cut[ya] > hb.x1) ya++;
  if (cut)
    while (ya <= yb && cut[yb] > hb.x1) yb--;
  if (ya > yb) return;
  const int xl = halo_floor(C.cx - C.hw - o), xr = halo_floor(C.cx + C.hw + o);
  const int bx0 = hb.x0 > xl ? hb.x0 : xl, bx1 = hb.x1 < xr ? hb.x1 : xr;
  if (C.lit > 0 && C.pic) {
    const int w = C.pic->w << 16;
    const float q = C.pic->k / C.k;
    const int32_t dU = (int32_t)(q * 65536 + 0.5f);
    const int32_t U0 = (int32_t)((0.5f - C.cx) * q * 65536) + (int32_t)((C.pic->w * 0.5f - 0.5f) * 65536);
    const int32_t V0 = (int32_t)((0.5f - C.cy) * q * 65536) + (int32_t)((C.pic->h * 0.5f - 0.5f) * 65536);
    int x = bx0;
    int32_t U = U0 + x * dU;
    if (U < 0) x += (dU - 1 - U) / dU, U = U0 + x * dU;
    while (x <= bx1 && U < w) {  // (a piece's columns, then the next one's)
      const int c = U >> 20;
      const int32_t end = (c + 1) << 20 < w ? (c + 1) << 20 : w;
      int n = (end - U + dU - 1) / dU;
      if (n > bx1 - x + 1) n = bx1 - x + 1;
      if (n > 16) n = 16;
      FP_PIC_COL(*C.pic, C.pic->col[c], x, x + n - 1, ya, yb, U & 0xFFFFF, V0 + ya * dU, dU, C.lit, cut);
      x += n, U += n * dU;
    }
  }
  if (C.ring_a > 2) fp_ring_draw(C, bx0, bx1, ya, yb, cut);
}
// Everything outside a card's edge black, the edge itself soft (the home that grows: nothing of it past its glass)
static void fp_outside(const FpCard &C) {
  const float X = C.hw - C.r, Y = C.hh - C.r, R1 = C.r + 0.5f, R0 = C.r - 0.5f;
  for (int y = hb.y; y < hb.y + hb.rows; y++) {
    uint16_t *row = halo_row(y);
    const float qy = fabsf(y + 0.5f - C.cy) - Y;
    if (qy >= R1) {
      halo_span(row, hb.x0, hb.x1, 0);
      continue;
    }
    const float x1 = qy <= 0 ? C.hw + 0.5f : X + halo_sqrt(R1 * R1 - qy * qy);
    const float x0 = qy <= 0 ? C.hw - 0.5f : R0 > qy ? X + halo_sqrt(R0 * R0 - qy * qy) : 0;
    const int l1 = halo_floor(C.cx - x1), l0 = halo_floor(C.cx - x0), r0 = halo_floor(C.cx + x0), r1 = halo_floor(C.cx + x1);
    halo_span(row, hb.x0, l1 - 1 < hb.x1 ? l1 - 1 : hb.x1, 0), halo_span(row, r1 + 1 > hb.x0 ? r1 + 1 : hb.x0, hb.x1, 0);
    for (int side = 0; side < 2; side++) {
      int a = side ? r0 : l1, b = side ? r1 : l0;
      if (side && a <= l0) a = l0 + 1;
      a = a < hb.x0 ? hb.x0 : a, b = b > hb.x1 ? hb.x1 : b;
      for (int x = a; x <= b; x++) {
        if (!row[x]) continue;
        const float qx = fabsf(x + 0.5f - C.cx) - X;
        const float s = qy <= 0 ? qx - C.r : qx <= 0 ? qy - C.r : halo_sqrt(qx * qx + qy * qy) - C.r;
        const uint32_t w = (uint32_t)(halo_clamp01(0.5f - s) * 32 + 0.5f);
        if (w >= 32) continue;
        const uint32_t v = HALO_PX(row[x]), p = FP_SP(v) * w >> 5 & 0x07E0F81Fu;
        row[x] = HALO_PX((uint16_t)(p | p >> 16));
      }
    }
  }
}
#pragma GCC pop_options

// The cards, back to front, a tick with its own one
static void fp_cards_draw() {
  const FpAll &P = *fp;
  for (int n = P.nc - 1; n >= 0; n--) {
    fp_card_draw(P.card[n], P.cut[n]);
    if (n != P.tick[0] && n != P.tick[1]) continue;
    const HaloItem *it = P.it + (n == P.tick[0] ? 0 : FPI_TICK), &t = it[FPI_RIM];
    for (int i = FPI_RIM; i <= FPI_MARK; i++) halo_item_draw(it[i]);
    if (!n || !t.shown || !halo_hits(t.b[0], t.b[1], t.b[2], t.b[3])) continue;
    int y0 = halo_floor(t.b[1]), y1 = halo_floor(t.b[3]) + 1, x0 = halo_floor(t.b[0]), x1 = halo_floor(t.b[2]) + 1;
    y0 = y0 < hb.y ? hb.y : y0, y1 = y1 > hb.y + hb.rows - 1 ? hb.y + hb.rows - 1 : y1;
    x0 = x0 < hb.x0 ? hb.x0 : x0, x1 = x1 > hb.x1 ? hb.x1 : x1;
    for (int y = y0; y <= y1; y++) halo_span(halo_row(y), x0, P.cut[n][y] - 1 < x1 ? P.cut[n][y] - 1 : x1, 0);  // (under those in front)
  }
}
static void fp_draw(const FaceScreen &S, int i) {
  if (!fp || fp->deck != &S || fp->deck_i != i || fp->grow >= 0 || fp->a <= 0.004f || fp_shot) return;
  ah_draw(fp->head);
  fp_cards_draw();
  halo_item_draw(fp->it[FPI_NAME]), halo_item_draw(fp->it[FPI_COUNT]);
}
// The home that grows: itself, black round it, the rest of the deck there; the words — only outside it
static void fp_grow_draw() {
  FpAll &P = *fp;
  if (!P.grow_big) screen_draw(0);
  if (!P.nc) return;
  const FpCard &C = P.card[0];
  if (!P.grow_big) fp_outside(C);  // (the picture has its round corners)
  const HaloItem *w[4] = {&P.it[FPI_NAME], &P.it[FPI_COUNT], P.head.it, P.head.it ? P.head.it + 1 : nullptr};
  const HaloBand band = hb;
  for (const HaloItem *t : w) {
    if (!t || !t->shown || !halo_hits(t->b[0], t->b[1], t->b[2], t->b[3])) continue;
    int y0 = halo_floor(t->b[1]) - 1, y1 = halo_floor(t->b[3]) + 2;
    y0 = y0 < band.y ? band.y : y0, y1 = y1 > band.y + band.rows - 1 ? band.y + band.rows - 1 : y1;
    // (left of the card, right of it; rows with the same edges there — at once: a row at a time took 3 ms a frame)
    const int t0 = halo_floor(t->b[0]) - 2, t1 = halo_floor(t->b[2]) + 3;
    for (int y = y0, l = 0, r = 0, from = y0;; y++) {
      int nl = band.x1, nr = band.x1 + 1;  // (a row clear of the card: all of it is the left part)
      if (y <= y1) {
        const float qy = fabsf(y + 0.5f - C.cy) - (C.hh - C.r), R = C.r + 3;
        if (qy < R) {
          const float X = C.hw - C.r + (qy <= 0 ? R : halo_sqrt(R * R - qy * qy));
          nl = halo_floor(C.cx - X), nr = halo_floor(C.cx + X) + 1;
          nl = nl > band.x1 ? band.x1 : nl, nr = nr < band.x0 ? band.x0 : nr;
          if (nl < band.x0 || nl < t0) nl = band.x0 - 1;  // (nothing of the word there)
          if (nr > band.x1 || nr > t1) nr = band.x1 + 1;
          if (nl > t1) nl = band.x1;
          if (nr < t0) nr = band.x0;
        }
      }
      if (y > y0 && (y > y1 || nl != l || nr != r)) {
        hb.buf = band.buf + (from - band.y) * band.w, hb.y = from, hb.rows = y - from;
        if (l >= band.x0) hb.x1 = l, halo_item_draw(*t), hb.x1 = band.x1;
        if (r <= band.x1) hb.x0 = r, halo_item_draw(*t), hb.x0 = band.x0;
        from = y;
      }
      if (y > y1) break;
      l = nl, r = nr;
    }
    hb = band;
  }
  fp_cards_draw();
}

// ---------- The finger ----------
static void fp_enter(const FaceScreen &S) {
  if (!fp || fp->deck != &S) return;
  FpAll &P = *fp;
  P.x.put((float)P.on), P.press.put(0), P.way = 0, P.pop = P.wait = -1, P.go = false;
}
static void fp_step(int d) {
  const int j = fp_round(fp->x.to) + d;
  if (fp_has(j)) fp->x.to = (float)j, halo_heavy();
}
// This one is on now: the mark comes to it, then it grows over the whole glass
static void fp_pick(int j) {
  FpAll &P = *fp;
  const int f = fp_mod(j, P.n);
  if (!fp_next_begin(f)) return;  // (no room for it: the one that is on stays)
  P.on = f, P.pop = 0, P.wait = 0.2f, P.grow_j = j, P.x.to = (float)j;
  P.dirty = true, P.dirty_ms = millis();
}
// Still and on top. A swipe is ours from 7 px on (the mockup's) — but not one to the right from the left edge: back
static void fp_update(const FaceScreen &S, float dt) {
  if (!fp || !fp->n) return;
  FpAll &P = *fp;
  if (fp->deck != &S) {
    if (S.gal && S.gal->list.moving) return;
    for (int i = 0; i < S.n; i++)  // (the gallery with the deck's card: the pictures can be made)
      if (S.layers[i].kind == FL_CARD && S.layers[i].tap == P.deck_s && !S.layers[i].hidden && !halo_finger.down) P.rest = 1;
    return;
  }
  HaloFinger &f = halo_finger;
  P.here = true;
  if (P.wait >= 0) {  // (picked: nothing else till it is there)
    if (f.down) halo_finger_claim(fp);
  } else {
    if (f.pressed && !f.owner) P.way = 1, P.g0 = P.x.x, P.press.to = 1;
    const float dx = f.x - f.x0, dy = f.y - f.y0;
    if (P.way == 1 && dx * dx + dy * dy > 49) {
      P.press.to = 0;
      P.way = fabsf(dx) > fabsf(dy) && !(f.x0 < 60 && dx > 0) && halo_finger_claim(fp) ? 2 : 3;
      if (P.way == 2) halo_heavy();
    }
    if (P.way == 1 && f.owner && f.owner != fp) P.way = 3, P.press.to = 0;
    if (P.way == 2) {
      float to = P.g0 - dx / FP_STEP;
      const float max = P.n - 1;
      if (P.n < 3) to = to < 0 ? to * 0.35f : to > max ? max + (to - max) * 0.35f : to;  // (two: the ends give)
      P.x.put(to);
    }
    if (f.released || (!f.down && P.way)) {
      P.press.to = 0;
      if (P.way == 2) {  // let go: at least the next one by a short quick swipe, else the nearest
        const float v = -f.vx / FP_STEP;
        const int from = fp_round(P.g0), at = fp_round(P.x.x);
        const float by = P.x.x - from;
        int to = at != from ? at : by > 0.12f || v > 1.2f ? from + 1 : by < -0.12f || v < -1.2f ? from - 1 : from;
        if (!fp_has(to)) to = to < 0 ? 0 : P.n - 1;
        P.x.to = (float)to, P.x.v = v;
      } else if (P.way == 1 && !f.owner && (f.tap || (!fc_calm && halo_ms() - f.t0 >= 400))) {
        const float x = f.x0 - FP_X, y = fabsf(f.y0 - FP_Y);
        if (y < CY * FP_K) {
          if (fabsf(x) < CX * FP_K) fp_pick(fp_round(P.x.x));
          else fp_step(x > 0 ? 1 : -1);
        }
      }
      P.way = 0;
    }
  }
  if (dt > 0.05f) dt = 0.05f;
  bool moves = P.way == 2 || P.x.run(dt, 0.42f);
  moves |= P.press.run(dt, 0.2f);
  if (P.pop >= 0 && (P.pop += dt / 0.34f) >= 1) P.pop = -1;
  if (P.wait >= 0) {
    const bool built = fp_next_step();
    P.wait = fmaxf(0, P.wait - dt);
    if (built && P.wait <= 0) P.wait = -1, P.go = true;
    return;
  }
  // (moving: only what is seen and has none. Standing: all of them — but not in a frame drawn anew, a picture still coming
  // up: the two together were late)
  const bool still = !moves && !P.way;
  const int c = fp_round(P.x.x);
  bool none = false;
  for (int d = 0; d < 4; d++) none |= fp_has(c + d) && !P.face[fp_mod(c + d, P.n)].pic;
  if (none) P.rest = still ? 2 : 3;
  else if (still && !P.stir) P.rest = 2;
  P.stir = false;
}
// Every frame, before the panel and the navigation (PopkaWatch.ino): to the home, its growth, the pictures
static void fp_tick(float dt) {
  if (!fp || !fp->n) return;
  FpAll &P = *fp;
  if (fp_cmd >= 0) {  // (faces N)
    const int f = fp_cmd;
    fp_cmd = -1;
    if (f < P.n && P.grow < 0 && P.wait < 0) fp_put_now(f), P.x.put((float)f), P.dirty = true, P.dirty_ms = millis(), halo_damage_all();
  }
  if (dt > 0.05f) dt = 0.05f;
  const bool here = P.here;
  P.here = false;
  if ((P.go || P.wait >= 0) && (!here || fc_calm)) {  // (Always On, the lock … came in between: on at once)
    while (!fp_next_step(false)) {}
    fp_next_put(), P.go = false, P.wait = P.pop = -1, halo_damage_all();
  }
  if (P.go) {
    P.go = false;
    P.grow_big = fp_big_of(P.on), (P.grow_big ? P.by_pic : P.lively)++;
    fp_next_put();
    halo_nav_home_now(), halo_heavy();
    P.grow = 0, P.seen = 0, P.press.put(0);
  }
  if (P.grow >= 0) {
    if (halo_finger.down) halo_finger_claim(fp);
    P.grow += dt / 0.46f;
    if (P.pop >= 0 && (P.pop += dt / 0.34f) >= 1) P.pop = -1;
    if (P.grow >= 1 || fc_calm || !halo_nav_on_face()) {  // (there; or Always On came first)
      P.grow = P.pop = -1, P.seen = 0, P.a = 0, P.grow_big = false;
      fp_put(HaloView{0, 0, 1, 0}, 1, -1);  // (the deck: hidden)
      halo_damage_all();
    }
  }
  for (int i = 0; i < P.n; i++)
    if (P.face[i].pic && P.face[i].up < 1) P.face[i].up = fminf(1, P.face[i].up + dt / 0.18f);
  if (P.big && !here && P.grow < 0 && P.wait < 0 && !P.go) {  // (the deck is closed)
    if (P.mk_big) P.mk = -1, P.mk_big = false;
    free(P.big), P.big = nullptr, P.big_f = -1;
  }
  const int rest = P.rest;
  P.rest = 0;
#ifndef __EMSCRIPTEN__
  if (rest && !fc_calm && halo_display_is_on()) fp_make(rest == 1, rest == 3 ? 0 : 6000);
#else
  (void)rest;
#endif
}
static void fp_command(const char *a) {
  while (*a == ' ') a++;
  if (!fp) return (void)Serial.println("faces: none");
#ifdef __EMSCRIPTEN__
  // (the page: "s15" — the face of screen 15 on the home; "at s15" — the deck turns to it, a card's way; "now" — the
  // motion as it is, for the checks)
  if (!strcmp(a, "now")) {
    Serial.printf("x %.4f %.4f %.3f press %.4f pop %.4f wait %.4f grow %.4f on %d home %d |", fp->x.x, fp->x.to, fp->x.v, fp->press.x, fp->pop, fp->wait, fp->grow, fp->on, fp->home);
    for (int i = 0; i < fp->nc; i++) Serial.printf(" %.2f,%.2f,%.4f,%d,%d", fp->card[i].cx, fp->card[i].cy, fp->card[i].k, fp->card[i].lit, fp->card[i].on);
    return (void)Serial.println("");
  }
  const bool turn = !strncmp(a, "at ", 3);
  if (turn) a += 3;
  if (*a == 's' && fp->n) {
    int f = 0;
    for (int i = 0, s = atoi(a + 1); i < fp->n; i++)
      if (fp->face[i].s == s) f = i;
    if (!turn) return (void)(fp_cmd = f);
    fp->x.put((float)(f > 0 ? f - 1 : 0)), fp->x.to = (float)f;
    return;
  }
#endif
  if (!strcmp(a, "check")) {  // (eight px at once against one by one, over made-up rows)
    uint32_t bad = 0, seed = 1, quick = 0;
    const auto rnd = [&] { return (seed = seed * 1664525u + 1013904223u) >> 8; };
    for (int t = 0; t < 4000; t++) {
      uint16_t s[2][FP_CHUNK + 3];
      alignas(16) uint16_t q[2][16] = {};
      FpAcross h[2][2];
      const bool one = t & 1;
      const int by = one ? 65536 : 65600 + rnd() % 60000, off = rnd() & 1, w0 = rnd() % 33, w1 = rnd() % (33 - w0);
      int u = rnd() & 0x7FFF, n = one ? 1 + rnd() % 16 : ((15 << 16) - u) / by + 1;
      if (n > 16) n = 16;
      FpFetch F;
      fp_fetch(F, u, by, n);
      quick += !one && F.fits;
      for (int j = 0; j < 2; j++) {
        for (uint16_t &p : s[j]) p = (uint16_t)rnd();
        fp_across(h[0][j], s[j] + off, F), fp_across_c(h[1][j], s[j] + off, F);
      }
      fp_down(q[0], h[0][0], h[0][1], w0, w1, n), fp_down_c(q[1], h[1][0], h[1][1], w0, w1, n);
      bad += memcmp(q[0], q[1], n * 2) != 0;
    }
    return (void)Serial.printf("faces: check — %u rows of 4000 differ (%u fetched eight at a time)\n", (unsigned)bad, (unsigned)quick);
  }
  if (*a >= '0' && *a <= '9') return (void)(fp_cmd = atoi(a));
  const FpAll &P = *fp;
  uint32_t kb = 0;
  for (int i = 0; i < P.n; i++) {
    const FpFace &f = P.face[i];
    const uint32_t n = f.pic ? (sizeof(FpPic) + f.pic->n * 2) / 1024 : 0;
    kb += n;
    Serial.printf("  %2d %-16s screen %d, %u KB%s%s\n", i, f.name, f.s, (unsigned)n, i == P.on ? ", on" : "", i == P.home ? ", home" : "");
  }
  Serial.printf("  grown by a picture %d, by the layers %d\n", P.by_pic, P.lively);
  if (P.big) Serial.printf("  the big one: %s, %s, %u KB\n", P.big_f >= 0 ? P.face[P.big_f].name : "being made", P.big_f >= 0 && fp_big_of(P.big_f) ? "as it is now" : "old", (unsigned)((sizeof(FpPic) + P.big->n * 2) / 1024));
  Serial.printf("faces: %d, pictures %u KB, made %u, %u ms each\n", P.n, (unsigned)kb, (unsigned)P.made,
                (unsigned)(P.made ? P.made_us / P.made / 1000 : 0));
}
