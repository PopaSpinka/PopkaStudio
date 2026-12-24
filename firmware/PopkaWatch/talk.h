// talk.h — Agent: talk to the agent right on the watch face (App → Agent; the 2.06, 6 Dec 2026, the user's pick:
// web/mockups/watch206-agentchat-below.html — look 6 of watch206-agentchat10.html without its voice thread, the question
// coming as "Наливается", variant 4). Hold a finger on the face (~0.45 s, still) — the face fades out, a soft blue light
// rises from under the bottom frame and breathes with the voice, the words heard appear in the middle, each one thin
// first and filling to its full weight. Let go — the question goes small and grey to the top, a bright spot walks slowly
// along the light while the agent thinks; then the answer is typed letter by letter, each new letter flashing blue and
// cooling to white. A tap — back to the face (16 s after the answer — by itself); a hold again — a new question.
// With the phone (System → App, 7 Dec 2026 — voice.h): the hold turns the microphones on and the voice goes to the
// PopkaWatch app over Bluetooth, the app to Soniox; the words heard come back as they are guessed and fill on the screen;
// let go — the last words, then the app's answer, typed as below. Without the app's link (the page, a project without
// App) — a demo: a question of TK_QA is "dictated" (a random one, another each time) and its answer comes back in
// chunks, as an agent's streamed reply does.
//
// One layer kind (FL_TALK) on the home screen: it draws nothing until the finger holds. Then it is drawn over the
// face's layers (face.h: screen_draw), and once the face has faded out whole they are not drawn at all — only it.
// Drawing (60 fps on the 2.06): the light is two ellipses of colour added into the band — per row its own term, per
// pixel one multiply and a table look-up (the table — the gradient with its brightness, made once a frame); no square
// roots per pixel. Only what changed is redrawn: the light's rows while it moves, the question while its words fill
// and glide, the answer's lines while their letters flash; the face's fade — the whole screen.
// Fonts (studio.py WATCH_APP_FONTS["talk"]): the question in five weights (110 … 620: a word fills from the thin one to
// the bold one, the next weight laid over the one below, so it only thickens), the answer at 620 and the same letters
// with their glow baked (the flash).
// Commands: talk hold (as a finger held; let go by itself after the question), talk up (let go), talk tap, talk stat.
// Included from face.h.
#pragma once

extern const HaloFont gl_tk_q0, gl_tk_q1, gl_tk_q2, gl_tk_q3, gl_tk_q4, gl_tk_a, gl_tk_ag;
// Its fonts: the question in five weights, the answer, the answer's flash. Their sizes are the project's (studio.py
// talk_fonts: the Agent's Question size and Answer size); the page's engine puts the ones the editor sent here
// (studio_api.h: the layer's "tf")
static const HaloFont *const TK_F0[7] = {&gl_tk_q0, &gl_tk_q1, &gl_tk_q2, &gl_tk_q3, &gl_tk_q4, &gl_tk_a, &gl_tk_ag};
static const HaloFont *tk_f[7] = {&gl_tk_q0, &gl_tk_q1, &gl_tk_q2, &gl_tk_q3, &gl_tk_q4, &gl_tk_a, &gl_tk_ag};
#define TK_QF (*tk_f[4])  // the question, bold (its full weight)
#define TK_AF (*tk_f[5])
#define TK_AG (*tk_f[6])

// The demo: what is "said" and what comes back (the Agent's language: English, or Russian — TK_QA_RU, tk_qa)
static const char *const TK_QA[][2] = {
    {"What's the weather like this evening?", "Cloudy and calm tonight, about 6 degrees. Rain is unlikely before midnight, so a light jacket is enough for your walk."},
    {"What's next on my calendar?", "Next up is a call with Max at 8:30. After that your evening is free, a good moment to charge the watch."},
    {"How did I sleep last night?", "You slept 7 hours 20 minutes, with almost two hours of deep sleep. That's better than your weekly average."},
    {"Start the vacuum in the living room", "Done. The vacuum is heading to the living room now. It takes about 25 minutes, and I'll tell you when it's back on the dock."},
    {"Set a timer for twenty minutes", "Timer set for 20 minutes. I'll tap your wrist when it's done, even if the screen is off."},
    {"How many steps have I done today?", "6,280 steps so far, about 4 kilometres. A short walk after dinner gets you to your goal."},
    {"Remind me to water the plants", "Okay, I'll remind you to water the plants at 8 this evening, when you're usually home."},
    {"What's a good name for a cat?", "How about Pixel? It's short, easy to call across the room, and it suits a cat that loves screens."},
    {"Translate good morning to Spanish", "Good morning in Spanish is \"buenos dias\". For a warmer hello, say \"buen dia\" with a smile."},
    {"Tell me something interesting", "Octopuses have three hearts, and two of them stop beating while they swim. That's why they prefer to crawl."},
};
#define TK_NQA (int)(sizeof TK_QA / sizeof TK_QA[0])
static const char *const TK_QA_RU[TK_NQA][2] = {
    {"Какая погода будет вечером?", "Вечером облачно и тихо, около 6 градусов. До полуночи дождя почти наверняка не будет, для прогулки хватит лёгкой куртки."},
    {"Что у меня дальше в календаре?", "Дальше звонок с Максом в 8:30. После него вечер свободен, самое время зарядить часы."},
    {"Как я спал этой ночью?", "Сон 7 часов 20 минут, из них почти два часа глубокого. Это лучше, чем в среднем за неделю."},
    {"Запусти пылесос в гостиной", "Готово. Пылесос уже едет в гостиную. Уборка займёт около 25 минут, а когда он вернётся на базу, я скажу."},
    {"Поставь таймер на двадцать минут", "Таймер на 20 минут запущен. В конце часы коснутся запястья, даже если экран погас."},
    {"Сколько шагов я прошёл сегодня?", "Пока 6280 шагов, это около 4 километров. Короткая прогулка после ужина, и цель достигнута."},
    {"Напомни полить цветы", "Хорошо, напомню полить цветы сегодня в 8 вечера, когда ты обычно уже дома."},
    {"Как назвать кота?", "Может, Пиксель? Коротко, легко позвать через всю комнату, и подходит коту, который любит экраны."},
    {"Как сказать доброе утро по-испански?", "По-испански доброе утро - \"buenos dias\". А потеплее - \"buen dia\" с улыбкой."},
    {"Расскажи что-нибудь интересное", "У осьминога три сердца, и два из них замирают, когда он плывёт. Поэтому осьминоги предпочитают ползать."},
};
static const char *tk_qa(int k, int i) { return TR(FL_TALK, TK_QA[k][i], TK_QA_RU[k][i]); }

// The layout. Laid out for the 2.06 held wide (502 × 410, the mockup's numbers); another screen — its places and widths
// in proportion (the letters keep their sizes): the round 1.75 G's rect inside the circle is 420 × 342 (0.84). The
// studio's Agent screen sets the margins and the top question's size (the layer's numbers, px; -1 — these defaults):
// p — the question's sides (Question page), p2, p3 — the answer's left and right, dx, dy — the top and the bottom,
// k — the question at the top (Answer page). The two big sizes come with the fonts
struct TkCfg { float qside, left, right, top, bottom, tsz, edge, gap; };
static TkCfg tk_c = {-1, -1, -1, -1, -1, -1, -1, -1};
// A round screen (21 Dec 2026, the user's pick: web/mockups/round-agent-fit.html layout 8, "the answer from the
// middle"): every line is as wide as the circle is at its rows, a margin kept to the glass (TK_EDGE; the layer's
// color + 1); the question — centred lines in the middle, then small at the top; the answer — in the middle of the room
// between the question and its bottom line, but not farther from the question than TK_GAP (color2 + 1). An answer
// longer than the room goes up a line at a time as its letters come (its lines are the screen's: a line that moves
// is another width, so the words are laid again). His numbers are the defaults
#ifdef HALO_ROUND
#define TK_FIT 1
#else
#define TK_FIT 0
#endif
#define TK_EDGE (tk_c.edge >= 0 ? tk_c.edge : 10.0f)
#define TK_GAP (tk_c.gap >= 0 ? tk_c.gap : 30.0f)
#define TK_K (HALO_W / 502.0f)
#define TK_KH (HALO_H / 410.0f)
#define TK_QSZ ((float)TK_QF.size)  // the question while listening: its size, its lines (39 for 31)
#define TK_QLH (TK_QSZ * (39.0f / 31))
#define TK_QW_MAX (tk_c.qside >= 0 ? HALO_W - 2 * tk_c.qside : 400.0f * TK_K)
#define TK_QMID (CY - 27 * TK_KH)  // its block's middle (the mockup: 178 of 410)
#define TK_TSZ (tk_c.tsz > 0 ? tk_c.tsz : TK_FIT ? 18.0f : 20.0f)  // the question at the top, after letting go (26 lines for 20)
#define TK_TLH (TK_TSZ * 1.3f)
#define TK_TTOP (tk_c.top >= 0 ? tk_c.top : TK_FIT ? 23.0f : 30.0f * TK_KH)  // its first line's top of the em (baseline − size)
#define TK_ASZ ((float)TK_AF.size)  // the answer: its letters, its lines (35 for 26), left at TK_AX, not lower than TK_ALIM
#define TK_ALH (TK_ASZ * (35.0f / 26))
#define TK_AX (tk_c.left >= 0 ? tk_c.left : CX - 195 * TK_K)
#define TK_AW_MAX (HALO_W - TK_AX - (tk_c.right >= 0 ? tk_c.right : HALO_W - (CX - 195 * TK_K) - 392 * TK_K))
#define TK_TW_MAX (TK_AW_MAX * (360.0f / 392))
#define TK_ALIM (HALO_H - (tk_c.bottom >= 0 ? tk_c.bottom : TK_FIT ? 85.0f : 88.0f * TK_KH))
#define TK_QWORDS 40
#define TK_AWORDS 160
#define TK_ACHARS 1400  // the answer's bytes (UTF-8: a Cyrillic letter is two)
#define TK_QBUF 640
#if (FN_WXBLE || HAS_AGENT_NET || HAS_AGENT_USB) && !defined(__EMSCRIPTEN__)
#define TK_VOICE 1  // the question by voice through the phone (voice.h — included later, from wxble.h)
static bool wxv_start();
static bool wxv_arm();
static void wxv_disarm();
static void wxv_agent();
static void wxv_letgo();
static void wxv_stop();
static int wxv_failed();
static bool wxv_read(uint16_t &qseq, char *q, int &qn, bool &qdone, uint16_t &aseq, char *a, int &an, bool &adone);
#else
#define TK_VOICE 0
#endif
#define TK_WARM 0xFFF8EE
#define TK_GREY 0x9B9EA7

enum : uint8_t { TP_FACE, TP_PRESS, TP_LISTEN, TP_THINK, TP_ANSWER, TP_DONE, TP_LEAVE };

struct TkWord {
  uint16_t at, len;  // in its text
  float born;        // when it came (the question: heard; the answer: arrived)
  float gx, gy;      // the question's: where it stands while listening, gliding to its place (no line jumps)
  float x, y;        // its place now: left, baseline (layout)
  float w;           // its width at the bold weight / the answer's font
  float s;           // the question's size now (1 — 31 px)
  bool placed;
};
struct TkRun {
  uint8_t ph, qa, last_qa;
  float t;                    // its own clock, s
  float v, qm, G, lv, th, bump, press, scroll;
  float press_t;              // when the finger came down (t)
  bool held, demo, auto_up;   // the finger holds; the demo dictation; let go by itself (talk hold)
  bool lifted;                // this press held a question: its release is no tap, no swipe
  bool armed;                 // this press woke the microphones and the phone at 0.12 s (voice.h wxv_arm)
  int8_t cmd;                 // a command waiting for the frame: 1 hold, 2 up, 3 tap
  const char *q, *a;          // the texts
  TkWord qw[TK_QWORDS], aw[TK_AWORDS];
  TkWord qall[TK_QWORDS], aall[TK_AWORDS];  // the texts split (not on the frame task's small stack)
  float ax[TK_QWORDS], ay[TK_QWORDS], bx[TK_QWORDS], by[TK_QWORDS];  // the question's places: listening, at the top
  int nq, na;                 // words heard; words arrived
  int qheard_to;              // demo: how many of the question's words are dictated so far
  float qword_at[TK_QWORDS];  // demo: when each word is said
  int nqs;                    // the question's words in all
  float stream_at;            // the next chunk of the answer
  int a_total;                // the answer's words in all
  float crev;                 // letters revealed (the answer's string, spaces counted)
  float ct[TK_ACHARS];        // when each letter was revealed
  float done_t;
  int8_t pose_was;            // the studio's pose laid out (tk_pose)
  int16_t astart, astart_was, atotal_was;  // a round screen: the answer's first word shown (a long one went up); what was laid
  float adim_y;               // its first line's baseline when words above it are gone (drawn dim); 0 — none
  // light: per row of the screen its ellipse term, and the gradient tables (natural 565, brightness applied)
  int32_t e1[HALO_H], e2[HALO_H];
  int16_t x1a[HALO_H], x1b[HALO_H], x2a[HALO_H], x2b[HALO_H];
  int32_t k1x, k2x;           // per pixel: dx² × k → the table's index × 65536
  int16_t c1x, c2x;
  int16_t n1, n2;             // the tables' first index that is black for good (the ellipses are cut there)
  bool l1, l2;                // the ellipses drawn at all
  int glow_top, glow_top_was; // its first row now and in the last frame (damage)
  float G_drawn, th_drawn, on_drawn, sx_drawn;
  float veil;                 // the face under it: 1 — as it is, 0 — gone (black)
  float veil_drawn;
  int q_y0, q_y1, a_y0, a_y1; // rows the text took last frame (damage)
  float scroll_drawn;
  uint32_t us_layout, us_draw, n_frames, us_draw_max;
  // the voice (TK_VOICE): this talk is the phone's, not the demo's
  bool live, qdone, adone;
  uint16_t qseq, aseq;
  float up_t;                 // let go then
  char *qb, *ab;              // the words heard, the answer (PSRAM)
};
static TkRun *tk;
// An answer letter's blue flash lasts TK_FLASH s (then its line is drawn whole, as plain text): e^(−0.6/0.28) = TK_FL0
#define TK_FLASH 0.6f
#define TK_FL0 0.1173f
// Where a frame's time goes while the face fades (talk stat): the face's layers, the veil, the light, the words —
// per core, summed over the frames since the last stat
static uint32_t tk_acc[3][4][2], tk_acc_frames[3];
static uint8_t tk_meas;  // this frame: 0 — not measured, 1 — the face fades, 2 — the question moves to the top
static inline int tk_core() {
#if defined(ESP_PLATFORM)
  return xPortGetCoreID() & 1;
#else
  return 0;
#endif
}
static inline void tk_note(int what, uint32_t us) {
  if (tk_meas) tk_acc[tk_meas - 1][what][tk_core()] += us;
}

static int tk_layer = -1;              // its index on its screen
static const FaceScreen *tk_scr;       // its screen: the home (as it was first), or the studio's Agent screen — over the home all the same
static int8_t tk_pose = -1;            // the studio's Agent screen pinned: its page, still (0 — the question heard, 1 — thinking, 2 — the answer given)
// Its layer is there and shown (a project changed in the studio: it may have gone)
static bool tk_alive() {
  if (!tk || tk_layer < 0 || !tk_scr || tk_scr < face_scr || tk_scr >= face_scr + face_scr_n || tk_layer >= tk_scr->n) return false;
  const FaceLayer &L = tk_scr->layers[tk_layer];
  return L.kind == FL_TALK && !L.hidden;
}
// It lives on a screen of its own (the studio's Agent screen): the home asks it to lay out and draw over it
static bool tk_away() { return tk_alive() && tk_scr != &face_scr[0]; }
// This screen draws it: the home (the hold over the face), or the Agent screen in the studio (still, on a page)
static bool tk_here(const FaceScreen &S) { return &S == &face_scr[0] || (tk_pose >= 0 && &S == tk_scr); }
// Its parts (21 Dec 2026, the user's word: every element of every Agent screen his to move, size and color): a layer
// of its own each on the Agent's screen (FL_KPART; studio.py TALK_KPARTS, state.js TALK_KPARTS — the same order; its
// p2, + 256 — hidden): moved (dx, dy), the light and the spot sized (k), its colors. None on the screen — each at its
// place, in its colors (the talk as it was). The texts' sizes stay the Agent layer's (its fonts)
enum : uint8_t { TKP_LIGHT, TKP_Q, TKP_TOPQ, TKP_SPOT, TKP_A, TKP_N };
#define TK_C_LIGHT 0x5AD2FF  // the light's and the spot's own colors: the gradients as they were drawn
#define TK_C_SPOT 0x6ED7FF
#define TK_C_FLASH 0x6ED7FF  // a new letter's flash
static const uint32_t TKP_COL[TKP_N][2] = {{TK_C_LIGHT, 0}, {TK_WARM, 0}, {TK_GREY, 0}, {TK_C_SPOT, 0}, {TK_WARM, TK_C_FLASH}};
struct TkPart {
  float dx, dy, k;
  uint32_t c[2];
  bool on;
  int8_t layer;
};
static TkPart tkp[TKP_N];
static uint32_t tk_parts_sig = 1;  // what the parts say, folded: another — everything is drawn again
static void tk_parts_read() {
  for (int q = 0; q < TKP_N; q++) tkp[q] = {0, 0, 1, {TKP_COL[q][0], TKP_COL[q][1]}, true, -1};
  uint32_t sig = 2166136261u;
  for (int j = 0; j < tk_scr->n; j++) {
    const FaceLayer &Q = tk_scr->layers[j];
    if (Q.kind != FL_KPART) continue;
    const int code = (int)(Q.p2 + 0.5f), q = code & 255;
    if (q < 0 || q >= TKP_N) continue;
    TkPart &p = tkp[q];
    p.dx = Q.dx, p.dy = Q.dy, p.k = Q.k > 0.05f ? Q.k : 1, p.c[0] = Q.color, p.c[1] = Q.color2;
    p.on = !Q.hidden && code < 256, p.layer = (int8_t)j;
    const uint32_t v[6] = {(uint32_t)(int32_t)(p.dx * 8), (uint32_t)(int32_t)(p.dy * 8), (uint32_t)(p.k * 256), p.c[0], p.c[1],
                           (uint32_t)(q * 2 + p.on)};
    for (int i = 0; i < 6; i++) sig = (sig ^ v[i]) * 16777619u;
  }
  if (sig != tk_parts_sig) tk_parts_sig = sig, halo_damage_all();
}
// A part's box into its layer's run: the studio's editor picks and drags it by that (none — not on this page)
static void tk_part_box(int q, float x0, float y0, float x1, float y1) {
  const TkPart &p = tkp[q];
  if (p.layer < 0 || p.layer >= tk_scr->n) return;
  FaceRun &R = tk_scr->run[p.layer];
  if (x1 < x0 || !p.on) {  // (its place all the same: the editor counts from it)
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1, R.ax = CX + p.dx, R.ay = CY + p.dy;
    return;
  }
  x0 = fmaxf(x0, 0), y0 = fmaxf(y0, 0), x1 = fminf(x1, HALO_W - 1), y1 = fminf(y1, HALO_H - 1);
  R.box[0] = x0, R.box[1] = y0, R.box[2] = x1, R.box[3] = y1, R.ax = (x0 + x1) * 0.5f, R.ay = (y0 + y1) * 0.5f;
}
static void tk_cfg_read() {
  if (!tk_alive()) return;
  const FaceLayer &L = tk_scr->layers[tk_layer];
  tk_c = {L.p, L.p2, L.p3, L.dx, L.dy, L.k, L.color ? (float)L.color - 1 : -1, L.color2 ? (float)L.color2 - 1 : -1};
  tk_parts_read();
}

static inline float tk_eout(float x) { x = halo_clamp01(x); const float u = 1 - x; return 1 - u * u * u; }
static inline float tk_ease(float x) { x = halo_clamp01(x); return x < .5f ? 4 * x * x * x : 1 - (-2 * x + 2) * (-2 * x + 2) * (-2 * x + 2) * 0.5f; }
static inline uint32_t tk_rand() {
#ifdef __EMSCRIPTEN__
  return (uint32_t)rand();
#else
  return esp_random();
#endif
}
static inline uint32_t tk_mix(uint32_t a, uint32_t b, float k) {
  const int ra = a >> 16 & 255, ga = a >> 8 & 255, ba = a & 255;
  const int r = ra + (int)(((int)(b >> 16 & 255) - ra) * k), g = ga + (int)(((int)(b >> 8 & 255) - ga) * k),
            bb = ba + (int)(((int)(b & 255) - ba) * k);
  return (uint32_t)r << 16 | (uint32_t)g << 8 | (uint32_t)bb;
}
static inline float tk_frand() { return (tk_rand() & 0xFFFF) / 65536.0f; }

// The face, kept while it fades (in or out): its lit pixels as the first frame of the fade drew them — the face is
// mostly black, ~10 % of it lit — then every next frame writes only them, darker, instead of drawing the face's
// layers again and darkening the whole screen (that was ~4 ms + ~6 ms a core: the fade fell to ~40 fps). One list a
// core (the cores draw their halves at once), in PSRAM: read in order, it is cheap. Too many lit pixels — drawn as
// before. Not while the finger is only pressing (TP_PRESS: it may still become a swipe that moves the face)
#define TK_SNAP_PX 65536   // lit pixels a core
#define TK_SNAP_RUNS 16384  // their runs along a row
#define TK_SNAP_SEGS 128    // bands
struct TkSnapSeg { int16_t x0, x1, y0, y1; uint32_t at, n, px; };  // its runs: [at, at + n); its first pixel
struct TkSnap {
  uint32_t *run;  // y << 18 | x << 9 | length (to 511)
  uint16_t *col;  // the runs' pixels one after another, as in the band (the display's order)
  uint32_t nrun, npx;
  int nseg;
  bool over;
  TkSnapSeg seg[TK_SNAP_SEGS];
};
static TkSnap *tk_snap[2];
static uint8_t tk_snap_st;  // 0 — none, 1 — taking it this frame, 2 — ready, 3 — too big: draw the face
static void *tk_ps(size_t n) {
#ifdef __EMSCRIPTEN__
  return calloc(1, n);
#else
  void *p = heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM);
  return p ? p : calloc(1, n);
#endif
}
static bool tk_snap_alloc() {
  for (int c = 0; c < 2; c++) {
    if (tk_snap[c]) continue;
    TkSnap *P = (TkSnap *)tk_ps(sizeof(TkSnap));
    if (!P) return false;
    P->run = (uint32_t *)tk_ps(TK_SNAP_RUNS * 4), P->col = (uint16_t *)tk_ps(TK_SNAP_PX * 2);
    if (!P->run || !P->col) { free(P->run), free(P->col), free(P); return false; }
    tk_snap[c] = P;
  }
  return true;
}
static bool tk_replay() { return tk_snap_st == 2; }
static void HALO_HOT tk_snap_take() {
  TkSnap &P = *tk_snap[tk_core()];
  if (P.over) return;
  if (P.nseg >= TK_SNAP_SEGS) { P.over = true; return; }
  TkSnapSeg &g = P.seg[P.nseg++];
  g.x0 = (int16_t)hb.x0, g.x1 = (int16_t)hb.x1, g.y0 = (int16_t)hb.y, g.y1 = (int16_t)(hb.y + hb.rows - 1), g.at = P.nrun, g.px = P.npx;
  uint32_t r = P.nrun, u = P.npx;
  for (int y = hb.y; y < hb.y + hb.rows; y++) {
    const uint16_t *px = halo_row(y);
    for (int x = hb.x0; x <= hb.x1;) {
      if (!px[x]) { x++; continue; }
      const int x0 = x;
      while (x <= hb.x1 && px[x] && x - x0 < 511) x++;
      const int n = x - x0;
      if (r >= TK_SNAP_RUNS || u + n > TK_SNAP_PX) { P.over = true; return; }
      P.run[r++] = (uint32_t)y << 18 | (uint32_t)x0 << 9 | (uint32_t)n;
      memcpy(P.col + u, px + x0, n * 2), u += n;
    }
  }
  g.n = r - g.at, P.nrun = r, P.npx = u;
}
static void HALO_HOT tk_snap_put(float k) {  // (the band is black: the runs written as they are, darker)
  const uint32_t k5 = (uint32_t)(halo_clamp01(k) * 32 + 0.5f);
  if (!k5) return;
  static const uint8_t BY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const int x0 = hb.x0, x1 = hb.x1, y0 = hb.y, y1 = hb.y + hb.rows - 1;
  for (int c = 0; c < 2; c++) {
    const TkSnap &P = *tk_snap[c];
    for (int i = 0; i < P.nseg; i++) {
      const TkSnapSeg &g = P.seg[i];
      if (g.x1 < x0 || g.x0 > x1 || g.y1 < y0 || g.y0 > y1) continue;
      uint32_t u = g.px;
      for (uint32_t j = g.at, e = g.at + g.n; j < e; j++) {
        const uint32_t rr = P.run[j];
        const int n = rr & 511;
        const int y = rr >> 18, xa = rr >> 9 & 511;
        if (y < y0 || y > y1) { u += n; continue; }
        uint16_t *row = halo_row(y);
        const uint16_t *src = P.col + u;
        u += n;
        const uint8_t *t = BY[y & 3];
        for (int q = 0; q < n; q++) {
          const int x = xa + q;
          if (x < x0 || x > x1) continue;
          if (k5 >= 32) { row[x] = src[q]; continue; }
          uint32_t d = (uint16_t)HALO_PX(src[q]);
          d = (d | d << 16) & 0x07E0F81F;
          d = ((d * k5 + (t[x & 3] * 2 + 1) * 0x00200801u) >> 5) & 0x07E0F81F;
          row[x] = (uint16_t)HALO_PX((uint16_t)(d | d >> 16));
        }
      }
    }
  }
}

static void tk_layer_free(FaceRun &) {}
static void tk_layer_build(const FaceScreen &S, int i) {
  tk_scr = &S, tk_layer = i;
  if (tk) return;
#ifdef __EMSCRIPTEN__
  tk = (TkRun *)calloc(1, sizeof(TkRun));
#else
  tk = (TkRun *)heap_caps_calloc(1, sizeof(TkRun), MALLOC_CAP_SPIRAM);
  if (!tk) tk = (TkRun *)calloc(1, sizeof(TkRun));
#endif
  if (tk) tk->last_qa = 255, tk->veil = tk->veil_drawn = 1, tk->glow_top = tk->glow_top_was = HALO_H, tk->pose_was = -1;
}

// ---------- The talk ----------
static void tk_words(const char *s, TkWord *w, int &n, int max) {  // split by spaces (positions only)
  n = 0;
  for (int i = 0; s[i] && n < max;) {
    while (s[i] == ' ') i++;
    if (!s[i]) break;
    const int a = i;
    while (s[i] && s[i] != ' ') i++;
    w[n].at = (uint16_t)a, w[n].len = (uint16_t)(i - a), w[n].placed = false, n++;
  }
}
static float tk_wwidth(const HaloFont &f, const char *s, int len) {
  float w = 0;
  for (const char *p = s; p < s + len;) {
    const HaloMask *g = halo_glyph(f, halo_utf8_next(p));
    if (g) w += g->adv;
  }
  return w;
}
// The studio's still page (tk_pose): a question all heard and filled, or the answer all typed — as a frame of the talk
static void tk_pose_frame(TkRun &M) {
  const float t = M.t;
  if (M.pose_was != tk_pose) {
    M.pose_was = tk_pose;
    M.qa = 0, M.q = tk_qa(0, 0), M.a = tk_qa(0, 1);
    int n;
    tk_words(M.q, M.qall, n, TK_QWORDS);
    M.nqs = M.nq = M.qheard_to = n;
    for (int j = 0; j < n; j++) M.qw[j] = M.qall[j], M.qw[j].born = t - 10, M.qw[j].placed = false;
    M.na = M.a_total = 0, M.crev = 0, M.scroll = 0;
    if (tk_pose == 2) {
      tk_words(M.a, M.aall, M.a_total, TK_AWORDS);
      for (int j = 0; j < M.a_total; j++) M.aw[j] = M.aall[j], M.aw[j].born = t - 10;
      M.na = M.a_total;
      M.crev = (float)strlen(M.a);
      for (int c = 0; c < TK_ACHARS; c++) M.ct[c] = t - 10;
    }
    halo_damage_all();
  }
  M.ph = tk_pose == 2 ? TP_DONE : tk_pose == 1 ? TP_THINK : TP_LISTEN, M.done_t = t, M.v = 1, M.press = 0, M.qm = tk_pose ? 1 : 0;
  M.th = tk_pose == 1 ? 1 : 0, M.lv = tk_pose ? 0 : 0.5f, M.G = tk_pose == 2 ? 0.2f : tk_pose == 1 ? 0.5f : 0.69f, M.bump = 0;
  M.held = M.auto_up = M.demo = false, M.cmd = 0;
}

static void tk_live(TkRun &M);
static void tk_listen(TkRun &M) {
#if TK_VOICE
  if (!M.qb) M.qb = (char *)tk_ps(TK_QBUF + 1), M.ab = (char *)tk_ps(TK_ACHARS + 1);
  if (M.qb && M.ab && wxv_start()) {
    M.live = true, M.qdone = M.adone = false, M.qb[0] = M.ab[0] = 0, M.q = M.qb, M.a = M.ab;
    M.ph = TP_LISTEN, M.nq = M.na = M.nqs = M.a_total = 0, M.qheard_to = 0, M.qm = 0, M.scroll = 0, M.crev = 0, M.th = 0;
    M.demo = false, M.up_t = 0;  // (talk hold: held till talk up)
    LOG("talk: listening — the voice to the phone\n");
    return;
  }
#endif
  M.live = false;
  int k = (int)(tk_rand() % TK_NQA);
  if (k == M.last_qa) k = (k + 1) % TK_NQA;
  M.qa = M.last_qa = (uint8_t)k, M.q = tk_qa(k, 0), M.a = tk_qa(k, 1);
  M.ph = TP_LISTEN, M.nq = M.na = 0, M.qheard_to = 0, M.qm = 0, M.scroll = 0, M.crev = 0, M.th = 0, M.demo = true;
  int n;
  tk_words(M.q, M.qall, n, TK_QWORDS);
  M.nqs = n;
  float at = M.t + 0.35f;
  for (int j = 0; j < n; j++) M.qword_at[j] = at, at += 0.2f + 0.045f * M.qall[j].len;
  LOG("talk: listening — \"%s\"\n", M.q);
}
static void tk_letgo(TkRun &M) {
  if (M.ph != TP_LISTEN) return;
#if TK_VOICE
  if (M.live) {  // (the words may still be coming: thinking till the phone's answer — tk_live)
    wxv_letgo();
    M.ph = TP_THINK, M.held = false, M.up_t = M.t, M.stream_at = 1e9f;
    LOG("talk: let go (%d words heard so far)\n", M.nq);
    return;
  }
#endif
  if (M.nq == 0) { M.ph = TP_LEAVE; return; }  // (nothing heard yet: back to the face)
  M.ph = TP_THINK, M.held = false;
  tk_words(M.a, M.aall, M.a_total, TK_AWORDS);
  M.stream_at = M.t + 1.2f + 0.5f * tk_frand();
  LOG("talk: thinking (%d words heard)\n", M.nq);
}
static void tk_leave(TkRun &M) {
#if TK_VOICE
  if (M.live) wxv_stop(), M.live = false, LOG("talk: left (phase %d, held %d)\n", M.ph, M.held);
#endif
  if (M.ph == TP_FACE) return;
  M.ph = TP_LEAVE, M.held = false, M.auto_up = false;
}

// The finger on the home (before Halo's navigation takes it): held still ~0.45 s — listen; while it talks, every gesture
// is its own (a tap or a swipe — back to the face; a hold — a new question)
static void tk_input() {
  if (!tk_alive()) return;
  TkRun &M = *tk;
  HaloFinger &f = halo_finger;
  if (fc_calm || !halo_nav_on_face() || halo_nav_over()) {  // (Always On, another screen: the face as it is)
#if TK_VOICE
    // (8 Dec 2026, the 2.06: twice a question was dropped with no "let go" — which of the three, said)
    if (M.live) wxv_stop(), M.live = false, LOG("talk: dropped — %s (phase %d, held %d)\n",
        fc_calm ? "Always On" : halo_nav_over() ? "a screen over the face" : "the face moved", M.ph, M.held);
#endif
    if (M.ph != TP_FACE) M.ph = TP_FACE, M.v = 0, M.press = 0, M.held = false, M.G = 0, M.th = 0, halo_damage_all();
#if TK_VOICE
    // (9 Dec 2026, the firmware's review: a hold past 0.12 s woke the microphones and the phone; the face gone before
    // 0.45 s — Always On, the cable's Charge screen — and nobody let them go: the voice's task, the codec and the
    // stay-awake held till a restart, every visit after it stuck waiting for the voice)
    if (M.armed) wxv_disarm();
#endif
    M.armed = false;
    return;
  }
#if TK_VOICE
  wxv_agent();  // (the Agent on the screen, awake: the phone's link is kept ready — voice.h)
#endif
  const bool busy = M.ph != TP_FACE && M.ph != TP_PRESS;
  if (busy && (f.pressed || f.drag_start)) halo_finger_claim(&M);
  if (f.pressed && !f.owner) M.press_t = M.t;
  if (f.pressed && busy) M.press_t = M.t;
  // still and held: listen (from the face, or over an answer — a new question)
  const bool still = f.down && !f.dragging && (!f.owner || f.owner == &M);
  if (still && !M.held && M.ph != TP_LISTEN && M.ph != TP_THINK) {
    const float held = M.t - M.press_t;
    if (M.ph == TP_FACE && held > 0.12f) M.ph = TP_PRESS;
#if TK_VOICE
    // (7 Dec 2026, the user: "start the microphones and the phone at the press, not at the hold" — the voice from
    // 0.12 s; a tap or a swipe after all drops it unheard)
    if (held > 0.12f && !M.armed) M.armed = true, wxv_arm();
#endif
    if (held >= 0.45f) halo_finger_claim(&M), M.held = true, M.armed = false, tk_listen(M);
  }
#if TK_VOICE
  if (M.armed && (!f.down || f.dragging)) M.armed = false, wxv_disarm();
#endif
  if (M.ph == TP_PRESS && (!f.down || f.dragging)) M.ph = TP_FACE;  // (a tap or a swipe after all: the face's)
  // (the finger that held the question lets go: never a tap or a swipe — 7 Dec 2026, the user's finger drifted while
  // speaking, the release counted as a swipe and the question was dropped with its words on the screen)
  if (f.pressed) M.lifted = false;
  if (M.held && !f.down && !M.auto_up) M.lifted = true, tk_letgo(M);
  const bool up = M.lifted;
  if (!up && f.released && f.owner == &M && !M.held && (M.ph == TP_ANSWER || M.ph == TP_DONE || M.ph == TP_THINK) &&
      M.t - M.press_t < 0.45f)
    tk_leave(M);
  if (!up && f.released && f.owner == &M && f.dragging) tk_leave(M);
}

#if TK_VOICE
// The agent's text made fit for the screen, in place (never longer). 21 Dec 2026, the user: the chat said "20–21,
// 22–23 degrees" and the watch showed "2021, 2223" — a sign the font has not was just left out. So: a sign the answer's
// font has stays (the fonts carry the dashes, the degree, the quotes — studio.py talk_font); every kind of dash without
// one — a hyphen, of quote — a plain one, the ellipsis — three dots, odd spaces and line ends — a space; the markdown's
// marks (* ` and # before a heading) go; the rest the font has not (emoji) goes too
static void tk_tidy(char *s) {
  char *o = s;
  for (const char *p = s; *p;) {
    const char *a = p;
    const uint32_t c = halo_utf8_next(p);
    if (!c || p <= a) break;
    if (c == '\n' || c == '\r' || c == '\t' || c == 0xA0 || (c >= 0x2000 && c <= 0x200A) || c == 0x202F) { *o++ = ' '; continue; }
    if (c == '*' || c == '`' || (c == '#' && (*p == ' ' || *p == '#'))) continue;
    if (c < 0x80 || halo_glyph(TK_AF, c)) {
      while (a < p) *o++ = *a++;
      continue;
    }
    if ((c >= 0x2010 && c <= 0x2015) || c == 0x2212) *o++ = '-';
    else if (c == 0x201C || c == 0x201D || c == 0x201E || c == 0xAB || c == 0xBB) *o++ = '"';
    else if (c == 0x2018 || c == 0x2019) *o++ = '\'';
    else if (c == 0x2026) *o++ = '.', *o++ = '.', *o++ = '.';
    else if (c == 0xB0) *o++ = ' ';
  }
  *o = 0;
}
// The phone's words: the question as guessed so far (a word already on the screen keeps its place and its filling —
// only its letters change), the answer as it streams; no phone, no words — said as the answer
static void tk_live(TkRun &M) {
  const float t = M.t;
  int qn = 0, an = 0;
  if (wxv_read(M.qseq, M.qb, qn, M.qdone, M.aseq, M.ab, an, M.adone)) {
    int n;
    tk_tidy(M.qb), tk_tidy(M.ab);
    tk_words(M.qb, M.qall, n, TK_QWORDS);
    for (int j = 0; j < n; j++)
      if (j < M.nq) M.qw[j].at = M.qall[j].at, M.qw[j].len = M.qall[j].len;
      else M.qw[j] = M.qall[j], M.qw[j].born = t, M.qw[j].placed = false;
    M.nq = M.nqs = M.qheard_to = n;
    tk_words(M.ab, M.aall, M.a_total, TK_AWORDS);
    if (M.na > M.a_total) M.na = M.a_total;
    for (int j = 0; j < M.na; j++) M.aw[j].at = M.aall[j].at, M.aw[j].len = M.aall[j].len;  // (a word cut by a chunk grows)
    halo_damage_all();
  }
  if (M.ph != TP_LISTEN && M.ph != TP_THINK) return;
  const char *why = nullptr, *say = nullptr;  // (the log's words; the screen's — the Agent's language)
#define TK_WHY(en, ru) (why = en, say = TR(FL_TALK, en, ru))
  const int f = wxv_failed();
#if HAS_AGENT_NET  // (the 4B on Wi-Fi: the Mac's relay — agentnet.h)
  if (f && M.a_total == 0 && M.ph == TP_THINK) {
    if (f == 1) TK_WHY("No Mac found. Run tools/agent_relay.py on the Mac, same Wi-Fi.",
                       "Mac не найден. На Mac нужен tools/agent_relay.py и та же сеть Wi-Fi.");
    else if (f == 4) TK_WHY("The microphones didn't start.", "Микрофоны не включились.");
    else TK_WHY("The Mac went away before the answer.", "Mac пропал до ответа.");
  } else if (M.ph == TP_THINK && !M.adone && t - M.up_t > 32) TK_WHY("No answer from the Mac.", "Mac не ответил.");
#else
  if (f && M.a_total == 0 && M.ph == TP_THINK) {
    if (f == 1) TK_WHY("No phone came. Open the PopkaWatch app on your phone.",
                       "Телефон не отозвался. Нужно открыть PopkaWatch на телефоне.");
    else if (f == 3) TK_WHY("No room for Bluetooth right now. Try again in a moment.",
                            "Bluetooth сейчас занят. Ещё раз чуть позже.");
    else if (f == 4) TK_WHY("The microphones didn't start.", "Микрофоны не включились.");
    else TK_WHY("The phone went away before the answer.", "Телефон пропал до ответа.");
#ifndef TK_PHONE_S
#define TK_PHONE_S 32
#endif
  } else if (M.ph == TP_THINK && !M.adone && t - M.up_t > TK_PHONE_S) TK_WHY("No answer from the phone.", "Телефон не ответил.");
#endif
#undef TK_WHY
  if (why) {
    strncpy(M.ab, say, TK_ACHARS), M.ab[TK_ACHARS] = 0;
    tk_words(M.ab, M.aall, M.a_total, TK_AWORDS);
    M.na = 0, M.crev = 0, M.adone = true, M.stream_at = t;
    wxv_stop();
    LOG("talk: %s\n", why);
  } else if (M.ph == TP_THINK && M.a_total > M.na && M.stream_at > t + 1) M.stream_at = t;
}
#endif

// The clock of it: phases, the voice, the light's height, the words coming
static void tk_tick(float dt) {
  if (!tk_alive()) return;  // (none, hidden, or gone from the project)
  TkRun &M = *tk;
  M.t += dt;
  if (tk_pose >= 0) return tk_pose_frame(M);
  if (M.cmd) {
    const int c = M.cmd;
    M.cmd = 0;
    if (c == 1 && !fc_calm) M.held = true, M.auto_up = true, M.press_t = M.t - 0.45f, tk_listen(M);
    if (c == 2 && M.ph == TP_LISTEN) M.auto_up = false, tk_letgo(M);
    if (c == 3) tk_leave(M);
  }
  tk_input();
  const float t = M.t;
  if (M.ph == TP_FACE && M.v <= 0 && M.press <= 0 && M.G <= 0.001f) {
    if (M.t > 3600 && !halo_finger.down) M.t = 0;  // (a float: after days awake a frame's share is too small to add — it stood still)
    return;
  }
#if TK_VOICE
  if (M.live) tk_live(M);
#endif
  // the demo dictates
  if (M.ph == TP_LISTEN && !M.live) {
    while (M.qheard_to < M.nqs && M.qword_at[M.qheard_to] <= t) M.qheard_to++;
    if (M.qheard_to != M.nq) {
      for (int j = M.nq; j < M.qheard_to; j++) M.qw[j] = M.qall[j], M.qw[j].born = t, M.qw[j].placed = false;
      M.nq = M.qheard_to;
    }
    if (M.auto_up && M.nq == M.nqs && t > M.qword_at[M.nqs - 1] + 0.9f) M.auto_up = false, tk_letgo(M);
  }
  // the answer streams in, a few words at a time
  if ((M.ph == TP_THINK || M.ph == TP_ANSWER) && M.na < M.a_total && t >= M.stream_at) {
    if (M.ph == TP_THINK) M.ph = TP_ANSWER, LOG("talk: answering\n");
    const int k = 1 + (int)(tk_rand() % 3);
    for (int j = 0; j < k && M.na < M.a_total; j++) M.aw[M.na] = M.aall[M.na], M.aw[M.na].born = t, M.na++;
    M.stream_at = t + 0.07f + 0.12f * tk_frand(), M.bump = 1;
  }
  // its letters, revealed at ~40 a second (faster when behind)
  const int arrived = M.na ? M.aw[M.na - 1].at + M.aw[M.na - 1].len : 0;
  if (M.crev < arrived) {
    const int was = (int)M.crev;
    M.crev = fminf((float)arrived, M.crev + (40 + 8 * (arrived - M.crev)) * dt);
    for (int j = was; j < (int)M.crev && j < TK_ACHARS; j++) M.ct[j] = t;
  }
  if (M.ph == TP_ANSWER && M.na >= M.a_total && M.crev >= arrived && (!M.live || M.adone)) M.ph = TP_DONE, M.done_t = t, LOG("talk: answered\n");
  if (M.ph == TP_DONE && t - M.done_t > 16) tk_leave(M);
  // the voice (a soft demo voice while words are said)
  float lvT = 0;
  if (M.ph == TP_LISTEN && M.live) {
    lvT = halo_clamp01((halo_mic_db() + 56) / 34);  // (the room ~−60 dB, a voice near the watch −35…−20)
  } else if (M.ph == TP_LISTEN) {
    const float end = M.nqs ? M.qword_at[M.nqs - 1] + 0.4f : 0;
    lvT = t < end ? 0.3f + 0.55f * fabsf(sinf(t * 9.3f)) * (0.6f + 0.4f * sinf(t * 2.3f)) : 0.03f;
  }
  M.lv += (lvT - M.lv) * (1 - expf(-dt / (lvT > M.lv ? 0.06f : 0.2f)));
  M.bump = fmaxf(0, M.bump - dt * 2.5f);
  // the look comes and goes on its own clock (linear here, eased where drawn: it arrives and stops)
  const bool on = M.ph == TP_LISTEN || M.ph == TP_THINK || M.ph == TP_ANSWER || M.ph == TP_DONE;
  M.v = on ? fminf(1, M.v + dt / 0.55f) : fmaxf(0, M.v - dt / 0.6f);
  if (M.ph == TP_PRESS) M.press = halo_clamp01((t - M.press_t - 0.12f) / 0.33f);
  else M.press = fmaxf(0, M.press - dt * 4);
  if (M.ph == TP_LEAVE && M.v <= 0) M.ph = TP_FACE, M.nq = M.na = 0;
  if (M.ph == TP_THINK || M.ph == TP_ANSWER || M.ph == TP_DONE) M.qm = fminf(1, M.qm + dt / 0.5f);
  else if (M.ph == TP_LISTEN) M.qm = 0;
  M.th = M.ph == TP_THINK ? fminf(1, M.th + dt / 0.4f) : fmaxf(0, M.th - dt / 0.5f);
  const float GT = M.ph == TP_PRESS ? 0.1f * M.press : M.ph == TP_LISTEN ? 0.38f + 0.62f * M.lv
                 : M.ph == TP_THINK ? 0.5f + 0.06f * sinf(t * 2) : M.ph == TP_ANSWER ? 0.24f + 0.14f * M.bump
                 : M.ph == TP_DONE ? 0.2f : 0;
  M.G += (GT - M.G) * (1 - expf(-dt / (GT > M.G ? 0.16f : 0.45f)));
  if (GT == 0 && M.G < 0.002f) M.G = 0;
}

// ---------- Layout: the light's tables, the words' places, what to draw again ----------
struct TkStop { float p; uint8_t r, g, b; float a; };
// The tables in internal RAM (every pixel reads one; PSRAM would miss the cache): natural 565, and the first one in
// the display's byte order too — written as it is where the band is still black
PW_COLD(uint16_t, tk_lut1, [256]);
PW_COLD(uint16_t, tk_lut2, [256]);
PW_COLD(uint16_t, tk_lut1d, [256]);
PW_COLD(uint16_t, tk_lut2d, [256]);
static int tk_lut(uint16_t *lut, const TkStop *st, int n, float bright) {  // → the first index after the last lit one
  int last = 0;
  for (int i = 0; i < 256; i++) {
    const float r = sqrtf(i / 256.0f);  // (the table is by r², 0..1)
    int k = 0;
    while (k < n - 2 && r > st[k + 1].p) k++;
    const float u = halo_clamp01((r - st[k].p) / (st[k + 1].p - st[k].p));
    const float R = st[k].r + (st[k + 1].r - st[k].r) * u, Gc = st[k].g + (st[k + 1].g - st[k].g) * u,
                B = st[k].b + (st[k + 1].b - st[k].b) * u;
    const float A = (st[k].a + (st[k + 1].a - st[k].a) * u) * bright;
    const int r5 = (int)(R * A * 31 / 255 + 0.5f), g6 = (int)(Gc * A * 63 / 255 + 0.5f), b5 = (int)(B * A * 31 / 255 + 0.5f);
    lut[i] = (uint16_t)((r5 > 31 ? 31 : r5) << 11 | (g6 > 63 ? 63 : g6) << 5 | (b5 > 31 ? 31 : b5));
    if (lut[i]) last = i + 1;
  }
  return last;
}
// An ellipse's rows: e[y] — (dy/ry)² × 256 × 65536, the columns it covers; per pixel + dx² × kx. lit — its table's
// first black index: the ellipse ends there (the rest of it adds nothing)
static int tk_rows(float cx, float cy, float rx, float ry, int lit, int32_t *e, int16_t *xa, int16_t *xb, int32_t &kx) {
  kx = (int32_t)(256.0f * 65536.0f / (rx * rx) + 0.5f);
  const float cut = lit / 256.0f;
  int top = HALO_H;
  for (int y = 0; y < HALO_H; y++) {
    const float dy = (y + 0.5f - cy) / ry, q = dy * dy;
    if (q >= cut) { xa[y] = 1, xb[y] = 0; continue; }
    e[y] = (int32_t)(q * 256 * 65536);
    const float hw = rx * sqrtf(cut - q);
    int a = (int)(cx - hw), b = (int)(cx + hw);
    xa[y] = (int16_t)(a < 0 ? 0 : a), xb[y] = (int16_t)(b > HALO_W - 1 ? HALO_W - 1 : b);
    if (y < top) top = y;
  }
  return top;
}

static void tk_place(const TkWord *w, int n, const HaloFont &f, float scale, float maxw, int align, float ax, float base0,
                     float lh, int &lines, float *xs, float *ys) {  // align 0 — left from ax, 1 — centred; base0 — the first baseline
  const float sp = tk_wwidth(f, " ", 1) * scale;
  int i = 0;
  lines = 0;
  while (i < n) {
    float lw = 0;
    int j = i;
    while (j < n) {
      const float ww = w[j].w * scale;
      if (j > i && lw + sp + ww > maxw) break;
      lw += (j > i ? sp : 0) + ww, j++;
    }
    float x = align == 1 ? ax - lw / 2 : ax;
    for (int k = i; k < j; k++) xs[k] = x, ys[k] = base0 + lines * lh, x += w[k].w * scale + sp;
    lines++, i = j;
  }
}

#if TK_FIT
// Half of the circle's width for the rows y0…y1, the margin kept
static float tk_half(float y0, float y1) {
  const float r = HALO_W * 0.5f - TK_EDGE, a = fabsf(y0 - CY), b = fabsf(y1 - CY), d = a > b ? a : b;
  return d >= r ? 0 : sqrtf(r * r - d * d);
}
// Words from start into centred lines from top down, each as wide as the circle there; not below bottom, not more than
// maxl lines (0 — any). → the first word that found no place (n — all placed); end — under the last line
static int tk_fit(const TkWord *w, int n, int start, float sp, float scale, float size, float lh, float top, float bottom,
                  int maxl, float cx, float *xs, float *ys, int &lines, float &end) {
  int i = start;
  float y = top;
  lines = 0;
  while (i < n) {
    if (y + lh > bottom + 0.5f || (maxl && lines >= maxl)) break;
    const float room = 2 * tk_half(y + lh * 0.08f, y + lh * 0.92f);
    float lw = 0;
    int j = i;
    while (j < n) {
      const float ww = w[j].w * scale + (j > i ? sp : 0);
      if (lw + ww > room) break;
      lw += ww, j++;
    }
    if (j == i) {  // (too narrow up here for the word: the next rows)
      y += lh;
      if (y > HALO_H) break;
      continue;
    }
    float x = cx - lw * 0.5f;
    for (int k = i; k < j; k++) xs[k] = x, ys[k] = y + size, x += w[k].w * scale + sp;
    lines++, i = j, y += lh;
  }
  end = y;
  return i;
}
// A block centred on mid: as many lines as it takes
static void tk_fit_mid(const TkWord *w, int n, float sp, float size, float lh, float mid, float cx, float *xs, float *ys, int &lines) {
  float e;
  for (int k = 1; k <= 12; k++)
    if (tk_fit(w, n, 0, sp, 1, size, lh, mid - k * lh * 0.5f, HALO_H, k, cx, xs, ys, lines, e) >= n) return;
  const int got = tk_fit(w, n, 0, sp, 1, size, lh, mid - 6 * lh, HALO_H, 0, cx, xs, ys, lines, e);
  for (int k = got; k < n; k++) xs[k] = 0, ys[k] = -1000;
}
#endif

static void tk_layout(const FaceScreen &S, int i, float, const HaloView &) {
  if (!tk || !tk_here(S)) return;
  tk_cfg_read();
  TkRun &M = *tk;
  const uint32_t t0 = micros();
  const float t = M.t;
  const float ve = tk_ease(M.v), on = fmaxf(ve, M.press * 0.6f);
  // the face under it
  M.veil = 1 - tk_ease(fmaxf(M.v, M.press * 0.35f));
  tk_meas = M.veil > 0 && M.veil < 1 ? 1 : M.qm > 0 && M.qm < 1 ? 2 : M.ph >= TP_ANSWER && M.ph != TP_LEAVE ? 3 : 0;
  if (tk_meas) tk_acc_frames[tk_meas - 1]++;
  if (M.veil != M.veil_drawn) halo_damage_all();
  {  // the face kept while it fades (tk_snap): taken in one whole frame, then only written
    const bool fading = M.veil > 0 && M.veil < 1 && M.ph != TP_FACE && M.ph != TP_PRESS && halo_nav_on_face();
    if (!fading || !tk_snap_alloc()) tk_snap_st = 0;
    else if (tk_snap_st == 0) {
      for (int c = 0; c < 2; c++) tk_snap[c]->nrun = tk_snap[c]->npx = 0, tk_snap[c]->nseg = 0, tk_snap[c]->over = false;
      tk_snap_st = 1;
      halo_damage_all();
    } else if (tk_snap_st == 1) tk_snap_st = tk_snap[0]->over || tk_snap[1]->over ? 3 : 2;
  }
  M.veil_drawn = M.veil;
  // the light: the big ellipse from under the bottom frame, and while thinking — a bright spot walking along it
  {
    static const TkStop ST1_0[5] = {{0, 210, 248, 255, .8f}, {.3f, 90, 210, 255, .48f}, {.6f, 70, 120, 255, .2f},
                                    {.85f, 120, 90, 255, .06f}, {1, 120, 90, 255, 0}};
    static const TkStop ST2_0[3] = {{0, 235, 252, 255, .6f}, {.5f, 110, 215, 255, .24f}, {1, 90, 200, 255, 0}};
    // (a part's own color: the same gradient of it — its middle nearly white, its edge the color)
    TkStop ST1[5], ST2[3];
    memcpy(ST1, ST1_0, sizeof ST1), memcpy(ST2, ST2_0, sizeof ST2);
    const TkPart &pLi = tkp[TKP_LIGHT], &pSp = tkp[TKP_SPOT];
    if (pLi.c[0] != TK_C_LIGHT)
      for (int k = 0; k < 5; k++) {
        const uint32_t c = k ? pLi.c[0] : tk_mix(pLi.c[0], 0xFFFFFF, 0.7f);
        ST1[k].r = (uint8_t)(c >> 16), ST1[k].g = (uint8_t)(c >> 8), ST1[k].b = (uint8_t)c;
      }
    if (pSp.c[0] != TK_C_SPOT)
      for (int k = 0; k < 3; k++) {
        const uint32_t c = k ? pSp.c[0] : tk_mix(pSp.c[0], 0xFFFFFF, 0.7f);
        ST2[k].r = (uint8_t)(c >> 16), ST2[k].g = (uint8_t)(c >> 8), ST2[k].b = (uint8_t)c;
      }
    // (the studio's Thinking page: the spot stands in the middle — picked and dragged there)
    const float sx = CX + pSp.dx + (tk_pose >= 0 ? 0 : 150 * TK_K * sinf(t * 1.0f));
    static uint32_t sig_was;
    const bool changed = fabsf(M.G - M.G_drawn) > 0.0015f || fabsf(on - M.on_drawn) > 0.002f || M.th > 0 || M.th_drawn > 0 ||
                         sig_was != tk_parts_sig;
    sig_was = tk_parts_sig;
    if (changed) {
      M.l1 = on > 0.003f && M.G + on > 0 && pLi.on;
      int top = HALO_H;
      if (M.l1) {
        M.n1 = (int16_t)tk_lut(tk_lut1, ST1, 5, on);
        for (int k = 0; k < 256; k++) tk_lut1d[k] = (uint16_t)HALO_PX(tk_lut1[k]);
        top = tk_rows(CX + pLi.dx, HALO_H + 22 * TK_KH + pLi.dy, 280 * TK_K * pLi.k, (34 + 160 * M.G) * TK_KH * pLi.k, M.n1, M.e1, M.x1a, M.x1b, M.k1x);
        M.c1x = (int16_t)(CX + pLi.dx);
      }
      M.l2 = M.th > 0.01f && on > 0.003f && pSp.on;
      if (M.l2) {
        M.n2 = (int16_t)tk_lut(tk_lut2, ST2, 3, M.th * on);
        for (int k = 0; k < 256; k++) tk_lut2d[k] = (uint16_t)HALO_PX(tk_lut2[k]);
        const int t2 = tk_rows(sx, HALO_H + 12 * TK_KH + pSp.dy, 120 * TK_K * pSp.k, (60 + 50 * M.G) * TK_KH * pSp.k, M.n2, M.e2, M.x2a, M.x2b, M.k2x);
        M.c2x = (int16_t)sx;
        if (t2 < top) top = t2;
      }
      M.glow_top = top;
      const int y0 = top < M.glow_top_was ? top : M.glow_top_was;
      if (y0 < HALO_H) halo_damage(0, y0, HALO_W - 1, HALO_H - 1);
      M.glow_top_was = top, M.G_drawn = M.G, M.on_drawn = on, M.th_drawn = M.th, M.sx_drawn = sx;
    }
    if (tk_pose >= 0) {  // (the studio: the light's and the spot's boxes — what of them is on the screen)
      const float ry1 = (34 + 160 * M.G) * TK_KH * pLi.k, cy1 = HALO_H + 22 * TK_KH + pLi.dy;
      const float ry2 = (60 + 50 * M.G) * TK_KH * pSp.k, cy2 = HALO_H + 12 * TK_KH + pSp.dy;
      tk_part_box(TKP_LIGHT, CX + pLi.dx - 150 * TK_K * pLi.k, cy1 - ry1 * 0.62f, CX + pLi.dx + 150 * TK_K * pLi.k, cy1 + ry1 * 0.62f);
      if (tk_pose == 1) tk_part_box(TKP_SPOT, sx - 62 * TK_K * pSp.k, cy2 - ry2 * 0.62f, sx + 62 * TK_K * pSp.k, cy2 + ry2 * 0.62f);
      else tk_part_box(TKP_SPOT, 0, 0, -1, -1);
    }
  }
  if (M.ph == TP_FACE && M.v <= 0) { M.us_layout = micros() - t0; return; }
  // the question: big in the middle while listening (its words glide to new places), then small and grey at the top
  const float qe = tk_ease(M.qm), sB = TK_TSZ / TK_QSZ, QSZ = TK_QSZ, QLH = TK_QLH, ASZ = TK_ASZ, ALH = TK_ALH;
  bool qmove = M.qm > 0 && M.qm < 1;
  for (int j = 0; j < M.nq; j++) M.qw[j].w = tk_wwidth(TK_QF, M.q + M.qw[j].at, M.qw[j].len);
  int nA = 0, nB = 0;
#if TK_FIT
  float qEnd = TK_TTOP + tkp[TKP_TOPQ].dy;
  {
    const float sp = tk_wwidth(TK_QF, " ", 1);
    tk_fit_mid(M.qw, M.nq, sp, QSZ, QLH, TK_QMID + tkp[TKP_Q].dy, CX + tkp[TKP_Q].dx, M.ax, M.ay, nA);
    const int got = tk_fit(M.qw, M.nq, 0, sp * sB, sB, TK_TSZ, TK_TLH, qEnd, HALO_H, 0, CX + tkp[TKP_TOPQ].dx, M.bx, M.by, nB, qEnd);
    for (int j = got; j < M.nq; j++) M.bx[j] = 0, M.by[j] = -1000;
  }
#else
  {
    tk_place(M.qw, M.nq, TK_QF, 1, TK_QW_MAX, 1, CX + tkp[TKP_Q].dx, 0, QLH, nA, M.ax, M.ay);
    const float base0 = TK_QMID + tkp[TKP_Q].dy - nA * QLH / 2 + QSZ;
    for (int j = 0; j < M.nq; j++) M.ay[j] += base0;
    tk_place(M.qw, M.nq, TK_QF, sB, TK_TW_MAX, 1, CX + tkp[TKP_TOPQ].dx, TK_TTOP + tkp[TKP_TOPQ].dy + TK_TSZ, TK_TLH, nB, M.bx, M.by);
  }
#endif
  const float kG = 1 - expf(-1.0f / 60 / 0.14f);
  for (int j = 0; j < M.nq; j++) {
    TkWord &w = M.qw[j];
    if (!w.placed) w.gx = M.ax[j], w.gy = M.ay[j], w.placed = true;
    else if (M.ph == TP_LISTEN) {
      const float nx = w.gx + (M.ax[j] - w.gx) * kG, ny = w.gy + (M.ay[j] - w.gy) * kG;
      if (fabsf(nx - w.gx) > 0.02f || fabsf(ny - w.gy) > 0.02f) qmove = true;
      w.gx = fabsf(M.ax[j] - nx) < 0.05f ? M.ax[j] : nx, w.gy = fabsf(M.ay[j] - ny) < 0.05f ? M.ay[j] : ny;
    }
    if (t - w.born < 0.85f) qmove = true;
  }
  // the answer: under the question, left; its letters' lines scroll up past TK_ALIM
#if TK_FIT
  // (a round screen: the whole answer known so far is laid — its place does not move while its letters come)
  const int nall = M.na ? M.a_total : 0;  // (no word has come: the split may be an older answer's — not measured)
  for (int j = 0; j < nall; j++) M.aall[j].w = tk_wwidth(TK_AF, M.a + M.aall[j].at, M.aall[j].len);
  for (int j = 0; j < M.na; j++) M.aw[j].w = M.aall[j].w;
  {
    PW_COLD(float, xs, [TK_AWORDS]);
    PW_COLD(float, ys, [TK_AWORDS]);  // (not on the frame task's small stack)
    const float sp = tk_wwidth(TK_AF, " ", 1), gap = TK_GAP, dy = tkp[TKP_A].dy, top0 = qEnd + (gap < 12 ? gap : 12) + dy,
                top1 = qEnd + gap + dy, bottom = TK_ALIM, cx = CX + tkp[TKP_A].dx, mid = (top0 + bottom) * 0.5f;
    int nC = 0, got = 0;
    float e;
    bool whole = false;
    if (M.na == 0) M.astart = 0;
    for (int k = 1; k <= 12 && !whole && M.astart == 0; k++) {  // in the middle of its room, not farther than the gap
      float top = mid - k * ALH * 0.5f;
      top = top < top0 ? top0 : top > top1 ? top1 : top;
      got = tk_fit(M.aall, nall, 0, sp, 1, ASZ, ALH, top, bottom, 0, cx, xs, ys, nC, e);
      whole = got >= nall && nC <= k;
    }
    M.adim_y = 0;
    if (!whole) {  // longer than the room: from the top of it; the letters reach what has no place — a line up
      for (int g = 0; g < 12; g++) {
        got = tk_fit(M.aall, nall, M.astart, sp, 1, ASZ, ALH, top0, bottom, 0, cx, xs, ys, nC, e);
        if (got >= nall || got <= M.astart || M.na <= got || (int)M.crev < M.aall[got].at) break;
        int k = M.astart;
        while (k < got && ys[k] == ys[M.astart]) k++;
        M.astart = (int16_t)k;
      }
      for (int j = 0; j < M.astart; j++) xs[j] = 0, ys[j] = -1000;
      for (int j = got; j < nall; j++) xs[j] = 0, ys[j] = -1000;
      if (M.astart > 0 && M.astart < nall) M.adim_y = ys[M.astart];
    }
    for (int j = 0; j < M.na; j++) M.aw[j].x = xs[j], M.aw[j].y = ys[j];
    if (M.astart != M.astart_was || nall != M.atotal_was) M.astart_was = M.astart, M.atotal_was = (int16_t)nall, halo_damage_all();
  }
  const float sT = 0;
#else
  const float aTop = TK_TTOP + nB * TK_TLH + 16 + tkp[TKP_A].dy;
  for (int j = 0; j < M.na; j++) M.aw[j].w = tk_wwidth(TK_AF, M.a + M.aw[j].at, M.aw[j].len);
  int nC = 0;
  {
    PW_COLD(float, xs, [TK_AWORDS]);
    PW_COLD(float, ys, [TK_AWORDS]);  // (not on the frame task's small stack)
    tk_place(M.aw, M.na, TK_AF, 1, TK_AW_MAX, 0, TK_AX + tkp[TKP_A].dx, aTop + ASZ, ALH, nC, xs, ys);
    for (int j = 0; j < M.na; j++) M.aw[j].x = xs[j], M.aw[j].y = ys[j];
  }
  const float sT = fmaxf(0, aTop + nC * ALH - TK_ALIM + 8);
#endif
  const float sc_was = M.scroll;
  M.scroll += (sT - M.scroll) * (1 - expf(-1.0f / 60 / 0.25f));
  if (fabsf(sT - M.scroll) < 0.05f) M.scroll = sT;
  const float sc = M.scroll * qe;
  for (int j = 0; j < M.nq; j++) {
    TkWord &w = M.qw[j];
    w.x = w.gx + (M.bx[j] - w.gx) * qe, w.y = w.gy + (M.by[j] - w.gy) * qe - sc, w.s = 1 + (sB - 1) * qe;
  }
  for (int j = 0; j < M.na; j++) M.aw[j].y -= sc;
  if (tk_pose >= 0) {  // (the studio: the texts' boxes)
    float b[4] = {1e9f, 1e9f, -1e9f, -1e9f};
    for (int j = 0; j < M.nq; j++) {
      const TkWord &w = M.qw[j];
      b[0] = fminf(b[0], w.x), b[1] = fminf(b[1], w.y - QSZ * w.s), b[2] = fmaxf(b[2], w.x + w.w * w.s), b[3] = fmaxf(b[3], w.y + QSZ * 0.3f * w.s);
    }
    const bool q = M.nq > 0;
    tk_part_box(TKP_Q, q && tk_pose == 0 ? b[0] : 0, b[1], q && tk_pose == 0 ? b[2] : -1, b[3]);
    tk_part_box(TKP_TOPQ, q && tk_pose > 0 ? b[0] : 0, b[1], q && tk_pose > 0 ? b[2] : -1, b[3]);
    b[0] = b[1] = 1e9f, b[2] = b[3] = -1e9f;
    for (int j = 0; j < M.na; j++) {
      const TkWord &w = M.aw[j];
      if (w.y < -500) continue;  // (a round screen: a word with no place now)
      b[0] = fminf(b[0], w.x), b[1] = fminf(b[1], w.y - ASZ), b[2] = fmaxf(b[2], w.x + w.w), b[3] = fmaxf(b[3], w.y + ASZ * 0.3f);
    }
    tk_part_box(TKP_A, M.na ? b[0] : 0, b[1], M.na ? b[2] : -1, b[3]);
  }
  // what to draw again
  // (the question going up: only the rows it passes — the light's rows are its own damage, above)
  if (fabsf(sc_was - M.scroll) > 0.01f) halo_damage_all();
  else {
    if (qmove && M.nq) {  // (the question's rows, now and before)
      int y0 = HALO_H, y1 = 0;
      for (int j = 0; j < M.nq; j++) {
        const int a = (int)(M.qw[j].y - QSZ * M.qw[j].s - 4), b = (int)(M.qw[j].y + QSZ * 0.4f * M.qw[j].s);
        if (a < y0) y0 = a;
        if (b > y1) y1 = b;
      }
      const int d0 = y0 < M.q_y0 ? y0 : M.q_y0, d1 = y1 > M.q_y1 ? y1 : M.q_y1;
      halo_damage(0, d0 < 0 ? 0 : d0, HALO_W - 1, d1 > HALO_H - 1 ? HALO_H - 1 : d1);
      M.q_y0 = y0, M.q_y1 = y1;
    }
    for (int j = 0; j < M.na; j++) {  // (an answer line with a letter still flashing: its row)
      const TkWord &w = M.aw[j];
      const int end = w.at + w.len;
      bool live = false;
      for (int c = w.at; c < end && c < TK_ACHARS; c++)
        if (c < (int)M.crev && t - M.ct[c] < TK_FLASH) { live = true; break; }
      if (!live && (int)M.crev > w.at && (int)M.crev < end) live = true;
      if (live) halo_damage(0, (int)(w.y - ASZ * 1.31f), HALO_W - 1, (int)(w.y + ASZ * 0.54f));
    }
  }
  M.us_layout = micros() - t0;
}

// ---------- Drawing ----------
// The light in the band: per pixel its table's colour by r² — the row's term plus dx² × kx, grown step by step (no
// multiply). black — the band is still black there (the face is gone, nothing drawn yet): the colour is just written;
// otherwise added, saturating
static void HALO_HOT tk_glow(const int32_t *e, const int16_t *xa, const int16_t *xb, int32_t kx, int cx,
                             const uint16_t *lut, const uint16_t *lutd, bool black) {
  const int y0 = hb.y, y1 = hb.y + hb.rows - 1;
  for (int y = y0; y <= y1; y++) {
    int a = xa[y], b = xb[y];
    if (a > b) continue;
    if (a < hb.x0) a = hb.x0;
    if (b > hb.x1) b = hb.x1;
    if (a > b) continue;
    uint16_t *px = halo_row(y);
    const int dx = a - cx;
    int32_t v = e[y] + dx * dx * kx, d = (2 * dx + 1) * kx;
    const int32_t k2 = 2 * kx;
    if (black) {  // (two pixels a word, one colour: the light is smooth — half the table reads and stores)
      int x = a;
      if ((uintptr_t)(px + x) & 2) {
        const uint32_t idx = (uint32_t)v >> 16;
        px[x++] = lutd[idx > 255 ? 255 : idx];
        v += d, d += k2;
      }
      for (; x + 1 <= b; x += 2) {
        const uint32_t idx = (uint32_t)v >> 16, c = lutd[idx > 255 ? 255 : idx];
        *(uint32_t *)(px + x) = c | c << 16;
        v += d, d += k2, v += d, d += k2;
      }
      if (x <= b) {
        const uint32_t idx = (uint32_t)v >> 16;
        px[x] = lutd[idx > 255 ? 255 : idx];
      }
      continue;
    }
    for (int x = a; x <= b; x++) {
      const uint32_t idx = (uint32_t)v >> 16;
      v += d, d += k2;
      const uint32_t i = idx > 255 ? 255 : idx, cd = lutd[i];
      if (!cd) continue;
      const uint32_t p = px[x];
      if (!p) { px[x] = (uint16_t)cd; continue; }  // (over black — as it is: most of the face is black)
      const uint32_t c = lut[i], q = (uint16_t)HALO_PX((uint16_t)p);
      uint32_t R = (q >> 11) + (c >> 11), G = ((q >> 5) & 63) + ((c >> 5) & 63), B = (q & 31) + (c & 31);
      R = R > 31 ? 31 : R, G = G > 63 ? 63 : G, B = B > 31 ? 31 : B;
      px[x] = (uint16_t)HALO_PX((uint16_t)(R << 11 | G << 5 | B));
    }
  }
}
// The face's veil (the first frame of a fade only — then tk_snap): the whole band darker by k (1 — as it is). Not
// halo_fade_circle (its circle's roots per row, ~7 ms a core on the 2.06): most of the face is black — eight pixels
// tested a step. A pixel 565 spread to 32 bits — three channels in one multiply; 32 steps, a 4×4 pattern's threshold
// instead of cutting (the mean colour exact, no bands on a slow fade)
static inline uint16_t tk_dim(uint32_t c, uint32_t k5, uint32_t bias) {
  uint32_t d = (uint16_t)HALO_PX((uint16_t)c);
  d = (d | d << 16) & 0x07E0F81F;
  d = ((d * k5 + bias) >> 5) & 0x07E0F81F;
  return (uint16_t)HALO_PX((uint16_t)(d | d >> 16));
}
static void HALO_HOT tk_veil(float k) {
  const uint32_t k5 = (uint32_t)(halo_clamp01(k) * 32 + 0.5f);
  if (k5 >= 32) return;
  static const uint8_t BY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  const int x0 = hb.x0, x1 = hb.x1, y0 = hb.y, y1 = hb.y + hb.rows;
  for (int y = y0; y < y1; y++) {
    uint16_t *px = halo_row(y);
    const uint8_t *t = BY[y & 3];
    uint32_t bias[4];
    for (int i = 0; i < 4; i++) bias[i] = (t[i] * 2 + 1) * 0x00200801u;
    int x = x0;
    if (x <= x1 && ((uintptr_t)(px + x) & 2)) {  // (to a 32-bit word: the buffer is 16-aligned, a row may not be)
      if (px[x]) px[x] = k5 ? tk_dim(px[x], k5, bias[x & 3]) : 0;
      x++;
    }
    // eight pixels a step, four words: most of the face is black — one test for all of them
    for (; x + 7 <= x1; x += 8) {
      uint32_t *w = (uint32_t *)(px + x);
      if (!(w[0] | w[1] | w[2] | w[3])) continue;
      for (int i = 0; i < 8; i++)
        if (px[x + i]) px[x + i] = k5 ? tk_dim(px[x + i], k5, bias[(x + i) & 3]) : 0;
    }
    for (; x <= x1; x++)
      if (px[x]) px[x] = k5 ? tk_dim(px[x], k5, bias[x & 3]) : 0;
  }
}
#if TK_FIT
static inline float tk_fade_top(float y, float) { return y < -500 ? 0 : 1; }  // (a round screen: nothing scrolls; no place — not drawn)
#else
static inline float tk_fade_top(float y, float top) { return halo_clamp01((y - top - 4) / 22); }  // (scrolled past the top margin)
#endif

// Over the face's layers: its veil, its light, its words. covered — the face is gone: nothing else was drawn
static bool tk_covers() { return tk && tk_layer >= 0 && tk->veil <= 0; }
static void tk_draw(const FaceScreen &S, int) {
  if (!tk || !tk_here(S)) return;
  TkRun &M = *tk;
  if (M.ph == TP_FACE && M.v <= 0 && M.press <= 0 && !M.l1) return;
  const uint32_t t0 = micros();
  if (M.veil < 1 && M.veil > 0) {
    if (tk_snap_st == 2) tk_snap_put(M.veil);
    else {
      if (tk_snap_st == 1) tk_snap_take();
      tk_veil(M.veil);
    }
  }
  const uint32_t t1 = micros();
  if (M.l1) tk_glow(M.e1, M.x1a, M.x1b, M.k1x, M.c1x, tk_lut1, tk_lut1d, M.veil <= 0);  // (over the kept face: added)
  if (M.l2) tk_glow(M.e2, M.x2a, M.x2b, M.k2x, M.c2x, tk_lut2, tk_lut2d, false);
  const uint32_t t2 = micros();
  tk_note(1, t1 - t0), tk_note(2, t2 - t1);
  const float ve = tk_ease(M.v), qe = tk_ease(M.qm), t = M.t;
  if (ve > 0.003f) {
    // the question
    // (the question: the Question part in the middle, the Question at the top part there — its place, color and show
    // go from one to the other with it)
    const TkPart &pQu = tkp[TKP_Q], &pTo = tkp[TKP_TOPQ], &pAn = tkp[TKP_A];
    const uint32_t qcol = tk_mix(pQu.c[0], pTo.c[0], qe);
    const float qa = ve * (1 - 0.6f * sinf(3.14159265f * qe)) * ((pQu.on ? 1 - qe : 0) + (pTo.on ? qe : 0));
    const float qtop = TK_TTOP + pQu.dy * (1 - qe) + pTo.dy * qe, atop = TK_TTOP + pAn.dy;
    const uint32_t acol = pAn.c[0], aglow = pAn.c[1], ahot = aglow == TK_C_FLASH ? 0xAAEBFF : tk_mix(aglow, 0xFFFFFF, 0.4f);
    for (int j = 0; j < M.nq; j++) {
      const TkWord &w = M.qw[j];
      const float A = qa * tk_fade_top(w.y, qtop);
      if (A <= 0.003f || !halo_hits(w.x - 4, w.y - TK_QSZ * w.s - 4, w.x + w.w * w.s + 4, w.y + TK_QSZ * 0.4f * w.s)) continue;
      const char *s = M.q + w.at;
      const float k = tk_eout((t - w.born) / 0.8f), a0 = A * halo_clamp01(k * 2.5f);
      if (k >= 0.999f || qe > 0) {  // (filled: the bold one, scaled as it goes to the top)
        const HaloFont &f = TK_QF;
        char buf[72];
        const int n = w.len < 71 ? w.len : 71;
        memcpy(buf, s, n), buf[n] = 0;
        halo_text(f, buf, w.x, w.y - f.ascent * w.s, qcol, a0, 0, w.s);
        continue;
      }
      // filling: the weight below at full, the one above over it as far as it got; every letter at the bold one's place
      const float wf = k * 4;
      const int lo = wf >= 4 ? 4 : (int)wf, hi = lo < 4 ? lo + 1 : 4;
      const float fr = wf - lo;
      float pen = w.x;
      for (const char *p = s; p < s + w.len;) {
        const uint32_t code = halo_utf8_next(p);
        const HaloMask *gb = halo_glyph(TK_QF, code);
        if (!gb) continue;
        const HaloMask *g0 = halo_glyph(*tk_f[lo], code), *g1 = halo_glyph(*tk_f[hi], code);
        const float top = w.y - TK_QF.ascent;
        if (g0) halo_mask(*g0, pen + (gb->adv - g0->adv) * 0.5f + g0->ox, top + g0->oy, qcol, a0);
        if (g1 && fr > 0.01f && hi != lo) halo_mask(*g1, pen + (gb->adv - g1->adv) * 0.5f + g1->ox, top + g1->oy, qcol, a0 * fr);
        pen += gb->adv;
      }
    }
    // the answer: letter by letter, each new one flashing blue (its glow baked in gl_tk_ag) and cooling to white
    for (int j = 0; j < M.na; j++) {
      const TkWord &w = M.aw[j];
      const float A = (pAn.on ? ve * tk_fade_top(w.y, atop) : 0) * (TK_FIT && M.adim_y > 0 && fabsf(w.y - M.adim_y) < 0.5f ? 0.35f : 1);
      if (A <= 0.003f || !halo_hits(w.x - 12, w.y - TK_ASZ * 1.54f, w.x + w.w + 12, w.y + TK_ASZ * 0.62f)) continue;
      const int n = (int)M.crev - w.at;
      if (n <= 0) continue;
      const int shown = n < w.len ? n : w.len;
      const char *s = M.a + w.at;
      const float top = w.y - TK_AF.ascent;
      bool settled = shown == w.len;
      for (int c = 0; c < shown && settled; c++) settled = t - M.ct[w.at + c] > TK_FLASH;
      if (settled) {
        char buf[72];
        const int m = w.len < 71 ? w.len : 71;
        memcpy(buf, s, m), buf[m] = 0;
        halo_text(TK_AF, buf, w.x, top, acol, A);
        continue;
      }
      float pen = w.x;
      int c = 0;
      for (const char *p = s; (c = (int)(p - s)) < shown && p < s + w.len;) {  // (c: the letter's byte in the word)
        const uint32_t code = halo_utf8_next(p);
        const HaloMask *g = halo_glyph(TK_AF, code);
        if (!g) continue;
        // (the flash: e^(−age/0.28), lowered to end at 0 by TK_FLASH — no step when the line settles)
        const float age = t - M.ct[w.at + c], fl = fmaxf(0, (expf(-age / 0.28f) - TK_FL0) * (1 / (1 - TK_FL0))),
                    a = A * tk_eout(age / 0.12f);
        if (fl > 0.003f) {
          const HaloMask *gg = halo_glyph(TK_AG, code);
          if (gg) halo_mask(*gg, pen + gg->ox, top + gg->oy, aglow, a * fl * 0.9f);
        }
        halo_mask(*g, pen + g->ox, top + g->oy, tk_mix(acol, ahot, fl), a);
        pen += g->adv;
      }
    }
  }
  const uint32_t us = micros() - t0;
  tk_note(3, micros() - t2);
  M.us_draw += us;
  if (us > M.us_draw_max) M.us_draw_max = us;
}

static void tk_command(const char *a) {
  while (*a == ' ') a++;
  if (!tk) { Serial.println("talk: no Agent layer"); return; }
  if (!strcmp(a, "hold")) tk->cmd = 1;
  else if (!strcmp(a, "up")) tk->cmd = 2;
  else if (!strcmp(a, "tap")) tk->cmd = 3;
  else if (!strcmp(a, "stat")) {
    Serial.printf("talk: phase %d, layout %lu µs, draw (both cores, the last bands) max %lu µs\n", tk->ph,
                  (unsigned long)tk->us_layout, (unsigned long)tk->us_draw_max);
    tk->us_draw_max = 0;
    static const char *const WHAT[4] = {"face", "veil", "light", "words"}, *const WHEN[3] = {"the face fades", "the question moves up", "the answer comes"};
    for (int m = 0; m < 3; m++) {
      const uint32_t n = tk_acc_frames[m];
      if (!n) continue;
      Serial.printf("talk: while %s, %lu frames, µs a frame per core (0/1):", WHEN[m], (unsigned long)n);
      for (int k = 0; k < 4; k++)
        Serial.printf(" %s %lu/%lu", WHAT[k], (unsigned long)(tk_acc[m][k][0] / n), (unsigned long)(tk_acc[m][k][1] / n));
      Serial.println();
    }
    memset(tk_acc, 0, sizeof tk_acc), memset(tk_acc_frames, 0, sizeof tk_acc_frames);
  } else Serial.println("talk hold | up | tap | stat");
}
