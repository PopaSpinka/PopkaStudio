// flow.h — Dot flow (Layers → Development → Dot flow): the watch face of the 2.06 held wide and its notifications, all
// out of one set of dots that rebuilds itself from one screen into the next. The stand "Точки под пальцем"
// (studio/web/mockups/watch206-flow.html, 27 Nov 2026) carried over to the watch at the user's word: three faces (the
// clock, the date, the weather and something below — Classic, Big, Minimal), a background of a few dots (motes or
// fireflies — the two the user kept, 28 Nov 2026), Dot morph's swarm and two ways of who goes where (each word into the
// nearest new one: inside it by order, or by the shortest paths). The edges are the system's (29 Nov 2026, the user's
// word): a swipe down from the top edge — the notifications, up from the bottom edge — back, to the face, from every
// screen. The notifications: the first one, the bell and its count in the corner; right to left — deleted: the light of
// its icon flies an arc into the bell, the bell swings and glows, the count goes down as the light gets there, the next
// flows into its place (Glow's, shift.h — 29 Nov 2026); held — its buttons; a button — a tick "Confirmed", then it
// goes (its tick into the bell); the last one — "No notifications" at once, and 1.8 s on the face again, as the back
// gesture. A demo: they go round — all deleted, the face again, and the next swipe down brings the same three back. Every
// button of the panel works over Live (a layer's numbers, no Load).
//
// How it runs (docs/dot-engine.md): a dot flies from where it is with the speed it has (an interrupted rebuild carries
// on, it never jumps back); a picture's groups (a word, an icon) keep their dots while the next picture has them, a
// changed one gives them to its slot (a clock digit to its digit); free dots ride hidden inside the picture and come
// out of it. Drawn as DotBench does: a stamp a dot (12 radii × 4 × 4 places inside a pixel, anti-aliased), its light
// added into the band with saturation; only where something changed is drawn (each dot as drawn is kept and compared).
// What it keeps lives in PSRAM; a group's places are its own block, kept 10 minutes after it is dropped (back on screen —
// taken as it is). A screen's matching runs in the background on the other core (fw_job, task flow_match), its flights
// set off a few ms a frame; the words of the screens a finger may open are sampled ahead while the watch is still. Included from face.h after morph.h; only in a firmware whose project has it
// (FN_FLOW), always in the editor's page.
//
// Pixel letters (29 Nov 2026, the user's word — the stand watch206-pixel.html): a pixel font instead of the sampled
// vector letters — one pixel of the font is one dot (pixelfonts.h: X11 5×8, 6×13, 7×13 Bold, Press Start 2P, DotGothic16,
// Handjet, and our own pixel icons), whole pixels apart, each on a pixel's middle; a big pixel (≥ 8 px) — a k × k grid of
// small dots or one big dot. And five kinds of dot for any letters: a square, a disc (whole pixels, no smoothing),
// smoothed (as always), dense (its edge raised for the screen's gamma) and with a glow. The layer's color carries them
// (fw_pixels): font + 8 × dot + 64 × one big dot + 128 × the dot's size, % (0 — the vector letters, smoothed, as before).
//
// The layer (FaceLayer): p2 — the face (0..2) + 16 × the background (0 motes, 1 fireflies); p3 — (the flight: ignored —
// Swarm always, the user's one) + 16 × who goes where (0 word to word, 1 word, short) + 512 × the face of parts (1: its
// screen's part layers — FL_FPART, the studio's Clock, Date, Weather, Battery…: which, where, how big; 28 Nov 2026) +
// 1024 × "bring the notifications back" (a count, 0..15) — under a million: Live sends 6 digits. The weather — the
// first city's (weather.h), the battery — the power chip's (halo_battery). Font — the letters (Cyrillic), font2 — the digits,
// font3 — the icons (FLOW_ICONS, studio.py), font4 — the thin digits (the Minimal face). The command "flow": flow face N
// · bg N · pair N · font N (0 vector, 1..6) · dot N (0 square … 4 glow) · fill N (%) · big grid|one · wx (the weather) ·
// wx N|name (its screen) · sky N|name · panel [N|name] · agent [N|name] (a demo run) · listen · letgo · down · up · left ·
// right · tap · hold · refill · stat.
//
// The agent (30 Nov 2026, the stand watch206-agent.html v3): hold a finger still on the face — the digits shrink into a
// small clock and a soft light comes up from under the frame (eight looks AV_*: below, above, side, the rim, a horizon,
// a ribbon, the face breathing, a tide); it breathes with the voice (the microphones), the demo's question comes up;
// let go — it thinks, then answers line by line (four ways the words come AT_*). A tap or up — the face.
//
// The panel (30 Nov 2026, the stand watch206-dotshade.html): quick settings out of dots, seven looks (PL_*: ours — the
// Shade's 1 to 1, the LED board, a terminal, a VFD, an equaliser, a hybrid, indicators). Down from the top edge (the
// layer's ptop; else from the left edge — then the top edge opens the notifications): a tap — a button, a drag — a
// slider (from where it stood), up — the face. The brightness, the volume, Mute, Always On, Screen off, Lock, Wi-Fi —
// the Shade's own (fw_hw_*). color2 + 256 × the look + 4096 × the top edge opens it.
//
// The weather (29 Nov 2026, the stand watch206-weather.html): from the right edge to the left the face's dots rebuild
// into a weather screen — ten to choose from (big, stack, scene, rain or temperature in the next four hours, hourly, a
// phrase, the day's range, the wind, a rain ribbon), the sky alive in dots (fw_live: FK_RAY … FK_BOB); on it sideways —
// the next or the one before, a tap — the next of ten skies (a demo: the stand's numbers), up from the bottom edge or
// right from the left edge — the face. The layer's color2: the screen + 16 × the sky.

#include <algorithm>
#include <sys/time.h>
#if !defined(__EMSCRIPTEN__) && defined(CONFIG_IDF_TARGET_ESP32S3)
#include "esp32s3/rom/cache.h"  // (the data cache's preload: the next dots fetched from PSRAM while these are counted)
#define FW_PRELOAD 1
#endif

#define FW_MAX 4000  // the pool of dots
#define FW_GRP 160   // groups a picture
#define FW_DYING 192    // dropped groups kept: back within FW_KEEP_MS — taken again as they are (not sampled again)
#define FW_KEEP_MS 600000  // (10 minutes: the notifications' words are sampled ahead, while the watch is still — FwPre)
#define FW_WANT 48         // words a screen sampled ahead at most
#define FW_NK 31     // stamp radii: 0.7 .. 2.9 px by 0.2, then 3.2 .. 10.4 by 0.4 (a big pixel as one dot)
#include "pixelfonts.h"  // (the pixel letters and icons: studio/web/mockups/watch206-pixel-bake.py makes it)
#ifdef HALO_TALL_BANDS
#define FW_BW HALO_BAND_COLS
#define FW_BK ((HALO_W + FW_BW - 1) / FW_BW)
#else
#define FW_BW HALO_ROWS
#define FW_BK ((HALO_H + FW_BW - 1) / FW_BW)
#endif
#define FW_W 502.0f  // the design frame: the 2.06 held wide
#define FW_H 410.0f
#define FW_CX 251.0f
#define FW_CY 205.0f

enum : uint8_t { FK_STATIC, FK_PULSE, FK_GLOW, FK_HAND, FK_MOTE, FK_FLY, FK_EQ, FK_BELL,  // (the bell: it rings)
                 // the weather's (fw_live): the sun's rays and its breath, a cloud's sway, the scene's clouds across,
                 // rain and snow falling, the bolt's flash, the wind running, the fog drifting, the hurricane turning, the
                 // wind arrow's shaft and head, a little bob
                 // the panel's (only their light changes): a wave out from a point, a twinkle, a light running round
                 FK_WAVEA, FK_TWINK, FK_CHASE,
                 // the agent's (soft: a dot rides them from 1 px and eases into their light — never snapped): a lattice
                 // dot of its light, the face's digits breathing with the voice, its name's thinking shimmer
                 FK_AGL, FK_BREATH, FK_SHIM,
                 FK_RAY, FK_SUNC, FK_CLOUD, FK_DRIFT, FK_DROP, FK_FLAKE, FK_BOLT, FK_WIND, FK_FOG, FK_SPIN, FK_FLOW, FK_WOB, FK_BOB, FK_LUMA};
static inline bool fw_moving_kind(uint8_t k) { return k >= FK_RAY; }  // (a dot lands near enough on these: they never stand)
static inline bool fw_light_kind(uint8_t k) { return k >= FK_WAVEA && k <= FK_CHASE; }  // (in place: its light never stands)
static inline bool fw_soft_kind(uint8_t k) { return k >= FK_AGL && k <= FK_SHIM; }
// the flights: the calm ones (straight) and Dot morph's
enum : uint8_t { FM_GLIDE, FM_TOGETHER, FM_SPRING, FM_SOFT, FM_STREAM, FM_DIM, FM_NEARFIRST, FM_DISSOLVE, FM_WAVE, FM_SWARM,
                 FM_GHOST,  // (the light of a deleted notification's icon into the bell: fw_ghost)
                 // the agent's (soft — a spring with no kick, slow fades): into its light; a word where it stands — lit
                 // up and grown, up from a few px below, out of a haze round it
                 FM_AGENT, FM_FADEIN, FM_RISE, FM_COND };
// who goes where: word to word — inside it by order, or by the shortest paths (the two the user kept, 28 Nov 2026)
enum : uint8_t { FP_ELEMS, FP_ELEMS_SHORT };
enum : uint8_t { FS_FACE, FS_NOTE, FS_MENU, FS_DONE, FS_GONE, FS_EMPTY, FS_WX, FS_PANEL, FS_AGENT, FS_LUMA };
static constexpr int FW_LUMA = 3;
enum : uint8_t { FB_MOTES, FB_FLIES };  // (the two the user kept, 28 Nov 2026)
static const char *const FW_FLY_NAMES[] = {"glide", "together", "spring", "soft", "stream", "dim", "nearfirst", "dissolve", "wave", "swarm"};
static const char *const FW_PAIR_NAMES[] = {"elems", "elemsShort"};
static const char *const FW_FACE_NAMES[] = {"classic", "big", "minimal", "luma"};

// the colors, by meaning (the stand's)
struct FwC { uint8_t r, g, b; };
static const FwC FC_TIME = {255, 248, 238}, FC_COLON = {255, 201, 121}, FC_SEC = {255, 178, 86}, FC_DAY = {150, 178, 255},
                 FC_CLOUD = {228, 236, 248}, FC_DROP = {110, 186, 255}, FC_TEMP = {182, 214, 255}, FC_BELL = {255, 210, 112},
                 FC_COUNT = {255, 132, 116}, FC_DIM = {176, 182, 196}, FC_MINT = {104, 222, 174}, FC_AMBER = {255, 190, 86},
                 FC_BLUE = {124, 178, 255}, FC_OK = {110, 226, 150}, FC_OK2 = {150, 226, 120}, FC_MOTE = {176, 196, 236}, FC_FLYC = {255, 214, 120},
                 FC_SUN = {255, 196, 92}, FC_SNOW = {226, 240, 255};
// the icons (Material Symbols Rounded, filled: studio.py FLOW_ICONS — the same code points): the sky (rainy, sunny,
// partly cloudy, cloud, snowy), the battery (its bars 0..6, full, charging)
enum : uint32_t { IC_RAINY = 0xf176, IC_BELL = 0xe7f4, IC_EVENT = 0xe24f, IC_CART = 0xe547, IC_CAR = 0xe531, IC_CHECK = 0xe86c,
                  IC_WALK = 0xe536, IC_HEART = 0xe87d, IC_MUSIC = 0xe3a1, IC_SUN = 0xe81a, IC_PARTLY = 0xf172,
                  IC_CLOUD = 0xf15c, IC_SNOWY = 0xe2cd, IC_BAT_FULL = 0xe1a4, IC_BAT_CHG = 0xe1a3, IC_HOURGLASS = 0xea5c,
                  IC_PLUG = 0xe63c };
static const uint32_t IC_BAT_BARS[7] = {0xebdc, 0xebd9, 0xebe0, 0xebdd, 0xebe2, 0xebd4, 0xebd2};  // (0..6 bars)
// Dot flow's parts (the studio's FL_FPART layers on its screen — its p2; studio.py FLOW_PARTS, the same order): what
// each is; where it is moved (px of the screen, as any layer), its size
enum : uint8_t { FPT_CLOCK, FPT_DATE, FPT_WX, FPT_BAT, FPT_STEPS, FPT_HEART, FPT_NEXT, FPT_RUN, FPT_N };
static int32_t en_run_s(bool &on);  // (energy.h: how long on battery — the run now, or on USB the last one; −1 — none)
#define FW_PARTS 12
struct FwPart {
  uint8_t what;
  int8_t layer;  // its layer on the screen (-1 — none: a face without parts, all of it at its places)
  float dx, dy, k;
};
// the notifications (the user's order), each with what a held finger offers
struct FwNote {
  uint32_t icon;
  FwC col;
  const char *from, *text;
  const char *btn[2];
  uint8_t nb;
};
static const FwNote FW_NOTES[3] = {
    {IC_EVENT, FC_BLUE, "Calendar", "Meeting moved to 20:00", {"Confirm", nullptr}, 1},
    {IC_CART, FC_MINT, "Mom", "Slava, don't forget the milk!", {"Bought it", "OK"}, 2},
    {IC_CAR, FC_AMBER, "Anya", "Slava, I'm on my way", {"OK", nullptr}, 1}};
static const char *const FW_DAYS[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
// the same in Russian (lang.h: TR — the layer's language; a firmware without Russian drops them)
static const char *const FW_NOTES_RU[3][4] = {{"Календарь", "Встреча перенесена на 20:00", "Принять", nullptr},
                                              {"Мама", "Слава, не забудь молоко!", "Купил", "ОК"},
                                              {"Аня", "Слава, я уже еду", "ОК", nullptr}};
static inline const char *fw_nfrom(int n) { return TR(FL_FLOW, FW_NOTES[n].from, FW_NOTES_RU[n][0]); }
static inline const char *fw_ntext(int n) { return TR(FL_FLOW, FW_NOTES[n].text, FW_NOTES_RU[n][1]); }
static inline const char *fw_nbtn(int n, int k) { return TR(FL_FLOW, FW_NOTES[n].btn[k], FW_NOTES_RU[n][2 + k]); }

// ================= The data =================
struct FwG;
struct FwT {        // a place
  float bx, by, r, a;
  FwC c;
  uint8_t kind, bl;
  uint8_t pl;       // plain: drawn by the second stamps (no glow — a panel's box: thousands of dots, 30 Nov 2026)
  int16_t pid;      // the dot on it (-1 — none)
  FwG *g;
  float cx, cy, d, o, lag, s1, s2, dep;  // the kind's own (a hand: its middle, distance, side; a mote: its speeds, depth…)
};
struct FwG {        // a group: a word, an icon, a shape, a hand
  uint32_t key, slot;
  int8_t part;      // the part layer it is of (-1 — none): its box is that layer's (the editor picks it and drags it)
  float x0, y0, x1, y1;  // its ink, the design frame
  int n;
  FwT *t;
  float cx, cy;     // its middle (who goes where: element to element)
  uint32_t dead;    // when it was dropped (halo_ms; 0 — alive)
};
// A dot: 60 bytes, whole numbers (136 of floats before: less PSRAM, but the frame of a flight is no faster — ~1400
// cycles a flying dot either way, the flight's math itself; docs/dot-engine.md). The math is in floats, the dot keeps:
#define FW_XS 16.0f  // a place: 1/16 px (±2000 px)
#define FW_VS 8.0f   // a speed: 1/8 px/s
#define FW_RS 24.0f  // a radius: 1/24 px (≤ 10.6: a big pixel's one dot)
struct FwP {
  int16_t x, y;           // where it is
  int16_t vx, vy;         // its speed
  uint8_t r, a;           // its radius; brightness, /255
  uint8_t cr, cg, cb;     // its color, easing to its place's
  uint8_t fl : 2, leave : 1, moving : 1, inplace : 1, side : 1, ghost : 1, plain : 1;  // fl: 0 none, 1 waits, 2 flies;
                                     // ghost — a deleted one's light (fr: its brightness); plain — its still place's pl
  uint8_t mode;
  // its flight
  uint8_t fr, fa, dur;    // from: radius, brightness; how long, 1/100 s
  int8_t lift, push, curl;  // the wave's arc and push, px; the swarm's curl, 1/100
  int16_t fx, fy, vx0, vy0;  // from; the speed it set off with (carried, gone by the end)
  // its place as it is, while FF_CT (a still place — read from it once, not every frame: a cache miss a dot)
  int16_t tx, ty;
  uint8_t tr, ta;
  FwC tc;
  int16_t host, from;     // hidden: the dot it rides; out of which it comes
  float t;                // waits: when it sets off; flies: when it set off
  FwT *tg, *src, *to;     // the place it goes to or sits on; the one it shows at rest (nullptr — hidden); where it flies
};
static inline float fw_fx(int v) { return v * (1 / FW_XS); }
static inline int16_t fw_q(float v, float s) {
  v *= s;
  v = v < -32000 ? -32000 : v > 32000 ? 32000 : v;
  return (int16_t)(v < 0 ? v - 0.5f : v + 0.5f);
}
static inline uint8_t fw_q8(float v, float s) {
  v = v * s + 0.5f;
  return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v);
}
// what every frame asks of a dot, in internal RAM (a dot's own struct is in PSRAM: a cache miss each — 2900 dots read
// three times a frame were 8 ms of a 16 ms update): still — at rest on a still place, settled (not stepped, its record
// kept); off — pushed by the finger; tg — has a place; fl — waits or flies
enum : uint8_t { FF_STILL = 1, FF_TG = 4, FF_FL = 8, FF_CT = 16 };  // (ct — its place kept in the dot)
#define FW_BIDX (FW_MAX + FW_MAX / 2)  // the bands' lists: a dot in two bands at most (a band 64 px, a dot ≤ 9)
struct FwD {  // a dot as drawn: its middle in quarter pixels, stamp, brightness, RGB
  int16_t x4, y4;
  uint8_t k, a;
  uint8_t r, g, b, pad;  // (no padding of the compiler's: records are compared byte for byte)
};
struct FwStamp {  // its rows in the pool, one after another: the row from its middle, its first column, how many, levels
  uint32_t ofs;
  uint8_t nr;
};
// the dot's kinds (the stand watch206-pixel.html, the panel's Dot — the same order)
enum : uint8_t { FD_SQUARE, FD_DISC, FD_SMOOTH, FD_DENSE, FD_GLOW };
struct FwScreen {
  uint8_t s, n;
  const char *label;
};
struct FwOpt {  // how a screen comes: in place (the seconds), out of the picture itself, the swipe's way; dslot — a slot
  bool local, inplace;  // whose dots wait dval s more (a delete: the count changes as the light gets to the bell)
  int dir;
  uint32_t dslot;
  float dval;
  uint8_t fm;  // a flight of its own (FM_* + 1; 0 — the layer's): the agent's
};
struct FwRun {
  uint8_t luBot;
  bool luRoom, lu12, luStill;
  FwP *p;
  FwD *now;                    // each dot as drawn (PSRAM)
  uint8_t *flag, *b0s, *b1s;   // FF_*; its first and last band (255 — not drawn): internal RAM
  uint16_t *b_ofs, *b_idx;     // the bands' lists (internal RAM)
  uint32_t frame;
  FwStamp *stamps;
  uint8_t *spool;              // the stamps' rows (PSRAM; the glow's — ~0.4 MB)
  int16_t r4[FW_NK * 2];       // each radius' reach from the middle, quarter px (damage, bands); then the plain ones'
  uint8_t skind;               // the stamps' kind (FD_*)
  float fillk;                 // the dot's size at drawing (the panel's Dot size / 84 %)
  uint32_t lpx;                // the layer's color as last seen (the pixel settings)
  bool pxseen;
  FwG *cur[FW_GRP];
  int ncur;
  FwG *dying[FW_DYING];
  int ndying;
  // the settings as applied; the layer's numbers as last seen
  int face, bg, fly, pair;
  int lp2, lp3;
  bool seen, was_still;
  // a delete (Glow's, shift.h — 29 Nov 2026, the user's word): the bell rings at ring_at (the light got there) since
  // bell_t0; "no notifications" — the face again at home_at (0 — none)
  float ring_at, bell_t0, home_at;
  bool bell_on;
  // the face's parts (its screen's part layers, as last read; use — the face is of them, else all of it at its places)
  FwPart parts[FW_PARTS];
  int nparts;
  bool use_parts;
  uint32_t part_sig;
  // the screens
  FwScreen scr;
  uint8_t unread[3], nunread;
  float pills[2][4];
  const char *plabel[2];
  int npills;
  // waiting for the picture: the next step once every dot has landed and `wait` seconds after (the tick, the end)
  int after;  // 0 — nothing; 1 — the tick's delete; 2 — the empty words
  float after_wait, after_at;
  // the drift of the motes and fireflies (a swipe pushes them on, they do not come back)
  float dx, dy, dvx, dvy;
  // the finger; where a vertical swipe started: at the top edge (the notifications), at the bottom one (back); a
  // sideways one: at the left edge (back from the weather), at the right one (the weather from the face)
  bool claimed, held, v_top, v_bot, h_left, h_right;
  // the weather screen: which of ten, which sky (the panel: the layer's color2; a swipe, a tap)
  uint8_t wv, wsky;
  // the panel: its look; the top edge opens it (else the notifications, and it — from the left edge); a slider in the
  // finger (fw_hits' index, −1 — none): the value when it came down, where along, the last step set
  uint8_t pl, ptop;
  int8_t pdrag;
  float pv0, pp0;
  int plast;
  uint32_t lc2;
  bool wxseen;
  // the agent (Agent flow): its look, how its words come, the microphones (0 — the demo's voice); its phase (listen, think,
  // answer) and the one before (its light blends from abt0 over abd s), since when this one; the voice's level, the
  // words' "talk"; the demo's question (aqa) — its words shown (anq), the answer typed (ai, letters), its words shown
  // (ana); held by a finger; a demo run's start (0 — none)
  uint8_t av, atx, amic, aph, app, aqa, aqz, aaz;  // (aqz, aaz: the question's and the answer's size — FW_AGZ)
  bool adone, ademo, aheld;
  float at0, abt0, abd, alv, atalk, ai, ademo_t;
  int anq, ana;
  // the frame onto the screen: its middle, its size; the view as last drawn
  float cx, cy, sc;
  uint32_t vh;
  // time
  float t, last_t;
  uint32_t ms;
  int sec;
  float secf;
  HaloView v;
  float box[4];
  int hi;  // dots used (the highest + 1)
  float last_path;
  uint32_t us[4], us_max[4], us_n, draw_us;
  int worst_step, worst_start, worst_rec;  // (the worst frame's dots: stepped, set off, records changed)
  uint32_t worst_cs, worst_cr;             // (and its cycles: in the steps, in the rest of the pass)
  uint8_t ktab[256];  // a radius (1/48 px) → its stamp, at the frame's size (ktab_rs)
  int16_t dmg[2][96][4];  // what each core's dots damaged (its first 96: then one box), quarter px
  float ktab_rs;
  int nstart;
  uint32_t ap[4], ap_max[4];  // the last screen (not the seconds'): built, queued (µs, the frame's), matched (µs, in the
                              // background), from the gesture to the last dot set off (ms); the worst since the stat
  // a screen asked for while another is being matched: shown right after it (the newest wins; the seconds — once)
  bool pend, pend_local;
  FwOpt pend_o;
  // sampling ahead: the next screen to look at, not before (a round with nothing new rests 5 s), frames without a flight
  int pre_i, calm;
  // the motion (the panel's sliders): speed ×, start 0..1 (a push towards the place), end 0..1 (0 — a long soft landing,
  // 1 — fast, stopping short), dots × (the sampling grid); the spring of a frame from them (mk, md; mv0 — the push)
  float mspeed, mstart, mend, mdens, mk, md, mv0;
  uint32_t lc3;
  float lp;
  uint32_t pre_at;
};

static volatile uint32_t fw_cmd_seq;
static volatile int fw_cmd_face = -1, fw_cmd_bg = -1, fw_cmd_fly = -1, fw_cmd_pair = -1, fw_cmd_gesture;
static volatile bool fw_cmd_stat, fw_cmd_refill;
static volatile int fw_cmd_font = -1, fw_cmd_dot = -1, fw_cmd_fill = -1, fw_cmd_one = -1;  // (flow font|dot|fill|big)
static volatile int fw_cmd_wv = -1, fw_cmd_wsky = -1, fw_cmd_pl = -1, fw_cmd_av = -1, fw_cmd_az = -1;  // (flow wx N|name, sky N|name, panel N|name, agent N|name)

static inline float fw_c01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static inline float fw_lerp(float a, float b, float u) { return a + (b - a) * u; }
static inline float fw_smooth(float a, float b, float u) { const float x = fw_c01((u - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float fw_ease(float u) { return u < 0.5f ? 4 * u * u * u : 1 - (-2 * u + 2) * (-2 * u + 2) * (-2 * u + 2) / 2; }
static inline float fw_wrapv(float v, float lo, float hi) { const float s = hi - lo, u = (v - lo) / s; return v - s * halo_floor(u); }  // (no fmodf: a library call)
static uint32_t fw_fnv(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static uint32_t fw_hash_str(uint32_t h, const char *s) { while (*s) h = fw_fnv(h, (uint8_t)*s++); return h; }
static HALO_TLS uint32_t fw_rng = 0x2f6b1d3u;  // (each task its own: the matching runs in the background)
static inline float fw_rnd() { fw_rng ^= fw_rng << 13, fw_rng ^= fw_rng >> 17, fw_rng ^= fw_rng << 5; return (fw_rng >> 8) * (1.0f / 16777216.0f); }
// sine by a table (512 a turn, between its steps — a line): the dials and the background read it many times a frame
static float fw_lut[513];
static void fw_lut_init() {
  static bool done;
  if (done) return;
  done = true;
  for (int i = 0; i <= 512; i++) fw_lut[i] = sinf(i * (2 * HALO_PI / 512));
}
static inline float fw_sin(float x) {
  float u = x * (512 / (2 * HALO_PI));
  u -= 512 * halo_floor(u * (1 / 512.0f));
  const int i = (int)u;
  return fw_lut[i] + (fw_lut[i + 1] - fw_lut[i]) * (u - i);
}
static inline float fw_cos(float x) { return fw_sin(x + HALO_PI / 2); }
static inline float fw_hypot(float x, float y) { return halo_sqrt(x * x + y * y); }

// ================= The stamps: a dot of radius r, 4 × 4 places inside a pixel (its middle at 0, ¼, ½, ¾ of it), rows
// of levels 0..255 in one pool. Five kinds (29 Nov 2026, the stand watch206-pixel.html): a square and a disc of whole
// pixels (no smoothing), smoothed (each pixel as much as the disc covers it — as always), dense (the same, its edge
// raised for the screen's gamma 2.2: a half-covered pixel looks far less than half as bright — the dot looked smaller
// and angular) and with a glow (soft light round it that adds up between neighbours: a small letter reads as strokes).
// Made again when the kind changes (the glow's ~0.3 s: once)
static inline float fw_kr(int k) { return k < 12 ? 0.7f + 0.2f * k : 3.2f + 0.4f * (k - 12); }
static inline int fw_rk(float r) {
  const int k = r < 3.0f ? (int)((r - 0.7f) * 5 + 0.5f) : 12 + (int)((r - 3.2f) * 2.5f + 0.5f);
  return k < 0 ? 0 : k >= FW_NK ? FW_NK - 1 : k;
}
static inline float fw_glow_w(float r) { return fminf(1.2f * r, 5.0f); }  // (the glow's width: the stand's half a pitch, 5 px at most)
static int fw_sreach(int kind, float r) {
  return kind == FD_GLOW ? (int)(r + 1 + 2.2f * fw_glow_w(r)) + 1 : (int)(r + 1.5f) + 1;
}
// Two sets: the kind's (0 .. FW_NK−1), then the plain (FW_NK ..: the same, the glow's — dense) — FwT.pl's dots
static inline int fw_plain_kind(int kind) { return kind == FD_GLOW ? FD_DENSE : kind; }
static bool fw_stamps(FwRun &M, int kind0) {
  uint32_t need = 0;
  int tab = 0;
  for (int k = 0; k < FW_NK * 2; k++) {
    const int kind = k < FW_NK ? kind0 : fw_plain_kind(kind0), kr = k % FW_NK;
    const int re = fw_sreach(kind, fw_kr(kr)), w = 2 * re + 1, t = 2 * (re + 1) * (re + 1) * (kr < 12 ? 16 : 4) + 2;
    need += 16u * w * (w + 3), tab = tab > t ? tab : t;
  }
  uint8_t *pool = (uint8_t *)heap_caps_malloc(need, MALLOC_CAP_SPIRAM), *lvt = (uint8_t *)heap_caps_malloc(tab, MALLOC_CAP_SPIRAM);
  uint8_t *row = (uint8_t *)heap_caps_malloc(64, MALLOC_CAP_SPIRAM);
  if (!pool || !lvt || !row) { free(pool), free(lvt), free(row); return false; }
  uint32_t at = 0;
  for (int k = 0; k < FW_NK * 2; k++) {
    const int kind = k < FW_NK ? kind0 : fw_plain_kind(kind0), kr = k % FW_NK;
    const float r = fw_kr(kr);
    const int re = fw_sreach(kind, r);
    M.r4[k] = (int16_t)((re + 1) * 4);
    // the round kinds: a level by the distance squared (16ths of a px²; a big radius — quarters: its edge is wide) — a
    // square root a level, not a pixel
    const int res = kr < 12 ? 16 : 4, nt = 2 * (re + 1) * (re + 1) * res + 2;
    if (kind >= FD_SMOOTH) {
      const float hw = fw_glow_w(r), ires = 1.0f / res;
      for (int i = 0; i < nt; i++) {
        const float d = halo_sqrt(i * ires);
        float v = fw_c01(r + 0.5f - d);
        if (kind == FD_DENSE && v > 0 && v < 1) v = powf(v, 1 / 2.2f);
        if (kind == FD_GLOW) {
          const float u = (d - r) / hw, hl = d > r ? 0.24f * expf(-u * u) : 0.24f;
          v = v + hl * (1 - v);
        }
        lvt[i] = (uint8_t)(v >= 1 ? 255 : v <= 0 ? 0 : (int)(v * 255 + 0.5f));
      }
    }
    const int side = (int)(2 * r + 0.5f) < 1 ? 1 : (int)(2 * r + 0.5f);
    for (int fy = 0; fy < 4; fy++)
      for (int fx = 0; fx < 4; fx++) {
        FwStamp &st = M.stamps[(k * 4 + fy) * 4 + fx];
        st.ofs = at, st.nr = 0;
        const float cx = fx * 0.25f, cy = fy * 0.25f;
        // (a disc of whole pixels: its middle held on a pixel's middle (odd) or corner (even) — it keeps its shape)
        const float sx = side & 1 ? 0.5f : (cx < 0.5f ? 0 : 1), sy = side & 1 ? 0.5f : (cy < 0.5f ? 0 : 1);
        const float lim = side <= 2 ? 99 : (side * 0.5f) * (side * 0.5f) * 0.82f + 0.01f, hs = side * 0.5f;
        for (int dr = -re; dr <= re; dr++) {
          int c0 = 99, c1 = -99;
          for (int dc = -re; dc <= re; dc++) {
            int l = 0;
            if (kind == FD_SQUARE) {
              const float u = dc + 0.5f - cx, v = dr + 0.5f - cy;
              l = u >= -hs && u < hs && v >= -hs && v < hs ? 255 : 0;
            } else if (kind == FD_DISC) {
              const float u = dc + 0.5f - sx, v = dr + 0.5f - sy;
              l = fabsf(u) < hs && fabsf(v) < hs && u * u + v * v <= lim ? 255 : 0;
            } else {
              const float u = dc + 0.5f - cx, v = dr + 0.5f - cy;
              const int i = (int)((u * u + v * v) * res + 0.5f);
              l = i < nt ? lvt[i] : 0;
            }
            row[dc + re] = (uint8_t)l;
            if (l) c0 = c0 < dc ? c0 : dc, c1 = c1 > dc ? c1 : dc;
          }
          if (c1 < c0) continue;
          const int n = c1 - c0 + 1;
          pool[at] = (uint8_t)(int8_t)dr, pool[at + 1] = (uint8_t)(int8_t)c0, pool[at + 2] = (uint8_t)n;
          memcpy(pool + at + 3, row + c0 + re, n);
          at += 3 + n, st.nr++;
        }
      }
  }
  free(lvt), free(row);
  free(M.spool);
  M.spool = pool, M.skind = (uint8_t)kind0;
  return true;
}

// ================= The fonts =================
static inline const HaloFont *fw_font(const FaceLayer &L, int f) { return f == 0 ? L.font : f == 1 ? L.font2 : f == 2 ? L.font3 : (L.font4 ? L.font4 : L.font2); }
// The pixel letters (fw_pixels sets them; f nullptr — the vector letters): the font, its icons' font (L.font3: their
// codes are icons — pixel ones where we have them), one big dot (not a grid), the key's part (a word sampled with other
// letters is another word)
struct FwPx { const PxFont *f; const HaloFont *icons; uint8_t one; uint32_t sig; };
static FwPx fw_px = {nullptr, nullptr, 0, 0};
static const PxGlyph *px_glyph(const PxFont *f, uint32_t code) {
  int lo = 0, hi = f->ng - 1;
  while (lo <= hi) {
    const int m = (lo + hi) / 2;
    if (f->g[m].code == code) return &f->g[m];
    if (f->g[m].code < code) lo = m + 1;
    else hi = m - 1;
  }
  return nullptr;
}
static const PxGlyph *px_glyph_or(const PxFont *f, uint32_t code) {
  const PxGlyph *g = px_glyph(f, code == 0xa0 ? ' ' : code);  // (a no-break space — "в 15:00" — is a space)
  return g ? g : px_glyph(f, '?');
}
// Tabular digits (2 Dec 2026, the user's rule — as every baked font: tools/halo_assets.py): a pixel font's 0–9 take the
// widest one's cells, each in the middle of them (whole cells: its dots stay on the pixels' middles)
static int px_dcell(const PxFont *f) {
  int w = 0;
  for (uint32_t c = '0'; c <= '9'; c++) {
    const PxGlyph *g = px_glyph(f, c);
    if (g && g->adv > w) w = g->adv;
  }
  return w;
}
static inline bool px_digit(const PxGlyph *g) {
  return g->code >= '0' && g->code <= '9';
}
static inline int px_adv(const PxFont *f, const PxGlyph *g) {
  return px_digit(g) ? px_dcell(f) : g->adv;
}
static inline int px_lead(const PxFont *f, const PxGlyph *g) {  // (cells before its dots)
  return px_digit(g) ? (px_dcell(f) - g->adv) / 2 : 0;
}
static const PxIcon *px_icon(uint32_t code) {
  int lo = 0, hi = PX_NICONS - 1;
  while (lo <= hi) {
    const int m = (lo + hi) / 2;
    if (PX_ICONS[m].code == code) return &PX_ICONS[m];
    if (PX_ICONS[m].code < code) lo = m + 1;
    else hi = m - 1;
  }
  return nullptr;
}
static float fw_cap_v(const HaloFont *f, float em) {  // the vector digits' height
  const HaloMask *m = f ? halo_glyph(*f, '0') : nullptr;
  return m ? (f->ascent - m->oy) * em / f->size : em * 0.72f;
}
static void fw_glyph_box_v(const HaloFont *f, uint32_t code, float em, float &top, float &bot, float &w) {  // an icon's ink
  const HaloMask *m = f ? halo_glyph(*f, code) : nullptr;
  if (!m) { top = em * 0.8f, bot = 0, w = em; return; }
  const float g = em / f->size;
  top = (f->ascent - m->oy) * g, bot = (m->oy + m->h - f->ascent) * g, w = m->adv * g;
}
// a big pixel's grid: k × k small dots (k divides the pitch); one big dot — 1
static inline int fw_pk(int s) {
  if (s < 8 || fw_px.one) return 1;
  const int k = (2 * s + 4) / 9;  // (≈ s / 4.5: the small dots 4–5 px apart)
  return k < 2 ? 2 : k;
}
// the pitch for a height: whole pixels, the vector letters' size (pcap — the pixel font's cells of that height); a big
// pixel's — a multiple of its grid
static int fw_ppitch(float h, int pcap) {
  int s = (int)(h / (pcap > 0 ? pcap : 1) + 0.5f);
  s = s < 2 ? 2 : s;
  const int k = fw_pk(s);
  if (k > 1) { const int m = (s + k / 2) / k; s = k * (m < 2 ? 2 : m); }
  return s;
}
static inline int fw_tpitch(const HaloFont *f, float em) { return fw_ppitch(fw_cap_v(f, em), fw_px.f->cap); }
static int fw_ipitch(const HaloFont *f, uint32_t code, const PxIcon *ic, float em) {
  float t, b, w;
  fw_glyph_box_v(f, code, em, t, b, w);
  return fw_ppitch(t + b, ic->h);
}
static float fw_adv(const HaloFont *f, uint32_t code, float em) {
  if (fw_px.f) {
    if (f && f == fw_px.icons) {
      const PxIcon *ic = px_icon(code);
      if (ic) return (float)(ic->w * fw_ipitch(f, code, ic, em));
    } else {
      const PxGlyph *g = px_glyph_or(fw_px.f, code);
      return g ? (float)(px_adv(fw_px.f, g) * fw_tpitch(f, em)) : em * 0.3f;
    }
  }
  const HaloMask *m = f ? halo_glyph(*f, code) : nullptr;
  return m ? m->adv * em / f->size : em * 0.3f;
}
static float fw_width(const HaloFont *f, const char *s, float em) {
  float w = 0;
  while (*s) w += fw_adv(f, halo_utf8_next(s), em);
  return w;
}
static float fw_width_hp(const HaloFont *f, const char *s, float em, float hp) {  // (a set pitch: FwItem.hp)
  if (!(hp > 0 && fw_px.f)) return fw_width(f, s, em);
  float w = 0;
  while (*s) {
    const PxGlyph *g = px_glyph_or(fw_px.f, halo_utf8_next(s));
    w += g ? px_adv(fw_px.f, g) * hp : em * 0.3f;
  }
  return w;
}
static float fw_cell(const HaloFont *f, float em) {
  float w = 0;
  for (uint32_t c = '0'; c <= '9'; c++) w = fmaxf(w, fw_adv(f, c, em));
  return w;
}
static float fw_cap(const HaloFont *f, float em) {  // the digits' height (pixel letters: their cells, whole pixels)
  if (fw_px.f && f != fw_px.icons) return (float)(fw_px.f->digit * fw_tpitch(f, em));
  return fw_cap_v(f, em);
}
static void fw_glyph_box(const HaloFont *f, uint32_t code, float em, float &top, float &bot, float &w) {  // an icon's ink
  if (fw_px.f && f && f == fw_px.icons) {
    const PxIcon *ic = px_icon(code);
    if (ic) {
      const int s = fw_ipitch(f, code, ic, em);
      top = (float)(ic->h * s), bot = 0, w = (float)(ic->w * s);
      return;
    }
  }
  fw_glyph_box_v(f, code, em, top, bot, w);
}

// ================= Groups and places =================
// An item to build: a word or an icon at its pen x and baseline y (or a group made by hand); its key says what it is
// and where — a picture that has it again keeps it (and its dots), not sampled again
struct FwItem {
  uint8_t font;     // 0 letters, 1 digits, 2 icons, 3 thin digits
  const char *s;    // the text (or nullptr: an icon — code)
  uint32_t code;
  float x, y, em;
  float hp;         // the pixel letters' pitch, set (half pixels too: the agent's words' sizes); 0 — by em
  FwC col, col2;
  uint8_t ring;     // the bell: its places swing from its handle when it rings (FK_BELL)
  uint8_t colf;     // an icon of two colors: 1 — col above 60 % of its ink, col2 below (the cloud, its drops or snow);
                    // 2 — col2 in its upper left (the sun behind the cloud)
  float a;
  uint32_t slot;
  uint8_t bl, beat, kind;  // (kind: its places' — FK_*; 0 — still: the agent's breathing digits)
};
static uint8_t fw_kind_next;  // (fw_add: the items' places get this kind — set round a call, as the clock's)
static float fw_dens = 1;  // (the panel's "Dots": fewer — a wider grid, each dot bigger; part of every word's key)
static uint32_t fw_item_key(const FwItem &it) {
  uint32_t h = fw_fnv(2166136261u, it.slot);
  h = it.s ? fw_hash_str(h, it.s) : fw_fnv(h, it.code);
  h = fw_fnv(h, (uint32_t)(int32_t)lroundf(it.x * 10)), h = fw_fnv(h, (uint32_t)(int32_t)lroundf(it.y * 10));
  uint32_t k = fw_fnv(fw_fnv(fw_fnv(fw_fnv(h, (uint32_t)lroundf(it.em * 10)), it.font), (uint32_t)lroundf(fw_dens * 100)), fw_px.sig);
  if (it.hp > 0) k = fw_fnv(k, 0x6800u + (uint32_t)lroundf(it.hp * 2));
  return it.kind ? fw_fnv(k, 0x6b00u + it.kind) : k;
}
static uint32_t fw_slot(const char *s, int n = 0) { return fw_fnv(fw_hash_str(2166136261u, s), (uint32_t)n); }
static inline float fw_step(float em) {
  const float s = em * 0.046f;
  return (s < 1.9f ? 1.9f : s > 3.4f ? 3.4f : s) / halo_sqrt(fw_dens);
}

static FwG *fw_group_new(uint32_t key, uint32_t slot, int cap) {
  FwG *g = (FwG *)heap_caps_calloc(1, sizeof(FwG), MALLOC_CAP_SPIRAM);
  if (!g) return nullptr;
  g->t = cap ? (FwT *)heap_caps_calloc(cap, sizeof(FwT), MALLOC_CAP_SPIRAM) : nullptr;
  if (cap && !g->t) { free(g); return nullptr; }
  g->key = key, g->slot = slot;
  return g;
}
static void fw_group_free(FwG *g) {
  if (!g) return;
  free(g->t), free(g);
}
static FwT *fw_place(FwG *g, int cap, float x, float y, float r, float a, FwC c, uint8_t kind = FK_STATIC) {
  if (g->n >= cap) return nullptr;
  FwT &t = g->t[g->n++];
  memset(&t, 0, sizeof t);
  t.bx = x, t.by = y, t.r = r, t.a = a, t.c = c, t.kind = kind, t.pid = -1, t.g = g;
  return &t;
}
static void fw_group_mid(FwG *g) {  // its middle and its ink's box
  float x = 0, y = 0, x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
  for (int i = 0; i < g->n; i++) {
    const FwT &t = g->t[i];
    x += t.bx, y += t.by;
    x0 = fminf(x0, t.bx - t.r), y0 = fminf(y0, t.by - t.r), x1 = fmaxf(x1, t.bx + t.r), y1 = fmaxf(y1, t.by + t.r);
  }
  g->cx = g->n ? x / g->n : FW_CX, g->cy = g->n ? y / g->n : FW_CY;
  g->x0 = x0, g->y0 = y0, g->x1 = x1, g->y1 = y1;
}
// A word or an icon of pixel letters: each pixel of the font a dot (or a big one's k × k small ones), from a whole pen
// and baseline, whole pixels apart — each on a pixel's middle (its size — fw_pitch's)
static FwG *fw_sample_px(const FaceLayer &L, const FwItem &it, uint32_t key) {
  const HaloFont *vf = fw_font(L, it.font);
  const PxFont *pf = fw_px.f;
  const PxIcon *ic = it.s ? nullptr : px_icon(it.code);
  const float s = ic ? (float)fw_ipitch(vf, it.code, ic, it.em) : it.hp > 0 ? it.hp : (float)fw_tpitch(vf, it.em);
  const int k = fw_pk((int)s);
  const float q = s / k, rd = q * 0.42f, hs = s * 0.5f;
  int cap = 0;
  if (ic) cap = ic->n;
  else
    for (const char *p = it.s; *p;) {
      const PxGlyph *g = px_glyph_or(pf, halo_utf8_next(p));
      if (g) cap += g->n;
    }
  cap *= k * k;
  FwG *G = fw_group_new(key, it.slot, cap > 0 ? cap : 1);
  if (!G) return nullptr;
  const float pen0 = (float)halo_floor(it.x + 0.5f), base = (float)halo_floor(it.y + 0.5f);
  const float top = ic ? base - ic->h * s : base, bot = base, wide = ic ? (float)(ic->w * s) : 1;
  auto put = [&](const int8_t *d, int n, float pen) {
    for (int i = 0; i < n; i++) {
      const float x = pen + d[2 * i] * hs, y = base - d[2 * i + 1] * hs;
      FwC col = it.col;
      if (it.colf) {  // (an icon of two colors, as the vector one: the cloud above 60 % of its ink, the sun upper left)
        const float v = (y - top) / (bot - top > 1 ? bot - top : 1), u = (x - pen) / wide;
        col = it.colf == 1 ? (v < 0.6f ? it.col : it.col2) : (u + v < 0.92f ? it.col2 : it.col);
      }
      for (int b = 0; b < k; b++)
        for (int a = 0; a < k; a++) {
          FwT *t = fw_place(G, cap, k == 1 ? x : x - hs + (a + 0.5f) * q, k == 1 ? y : y - hs + (b + 0.5f) * q, rd, it.a, col);
          if (t) { t->bl = it.bl; if (it.kind) t->kind = it.kind; }
        }
    }
  };
  if (ic) put(PX_ICON_D + 2 * ic->ofs, ic->n, pen0);
  else {
    float pen = pen0;
    for (const char *p = it.s; *p;) {
      const PxGlyph *g = px_glyph_or(pf, halo_utf8_next(p));
      if (!g) continue;
      put(pf->d + 2 * g->ofs, g->n, pen + px_lead(pf, g) * s);
      pen += px_adv(pf, g) * s;
    }
  }
  fw_group_mid(G);
  return G;
}
// A word or an icon sampled on one grid of the screen: rows half a step apart, the step by its size (≥ 2.5 dots across
// a stroke), each glyph's mask read in 5 taps (the stand's sample())
static FwG *fw_sample_v(const FaceLayer &L, const FwItem &it, uint32_t key) {
  const HaloFont *f = fw_font(L, it.font);
  if (!f) return nullptr;
  const float st = fw_step(it.em), o = st * 0.25f, rowH = st * 0.88f, rd = st * 0.42f, g = it.em / f->size;
  // its places: at most its ink's area over a cell's (a generous cap)
  int cap = 0;
  {
    const char *s = it.s;
    for (uint32_t code = s ? halo_utf8_next(s) : it.code; code; code = s && *s ? halo_utf8_next(s) : 0) {
      const HaloMask *m = halo_glyph(*f, code);
      if (m && m->bits) cap += (int)(m->w * g / st + 2) * (int)(m->h * g / rowH + 2);
      if (!s) break;
    }
  }
  FwG *G = fw_group_new(key, it.slot, cap > 0 ? cap : 1);
  if (!G) return nullptr;
  float pen = it.x, top = 1e9f, bot = -1e9f, left = it.x, wide = 1;
  if (it.colf) {  // (an icon of two colors: its ink's top, bottom and width)
    float tt, bb, ww;
    fw_glyph_box(f, it.code, it.em, tt, bb, ww);
    top = it.y - tt, bot = it.y + bb, wide = ww > 1 ? ww : 1;
  }
  const char *s = it.s;
  for (uint32_t code = s ? halo_utf8_next(s) : it.code; code; code = s && *s ? halo_utf8_next(s) : 0) {
    const HaloMask *m = halo_glyph(*f, code);
    if (m && m->bits && m->w > 0) {
      const float X0 = pen + m->ox * g, Y0 = it.y - f->ascent * g + m->oy * g, ig = 1 / g;
      const int bpr = (m->w + 1) / 2;
      auto A = [&](float u, float v) -> int {
        const int x = (int)lroundf(u), y = (int)lroundf(v);
        if (x < 0 || y < 0 || x >= m->w || y >= m->h) return 0;
        const uint8_t q = m->bits[y * bpr + x / 2];
        return x & 1 ? q & 15 : q >> 4;
      };
      const int j0 = (int)floorf((Y0 - 1) / rowH), j1 = (int)ceilf((Y0 + m->h * g + 1) / rowH);
      for (int j = j0; j <= j1; j++) {
        const float y = j * rowH, sh = (j & 1) ? st / 2 : 0, v = (y - Y0) * ig, ov = o * ig;
        const int i0 = (int)floorf((X0 - sh) / st), i1 = (int)ceilf((X0 + m->w * g - sh) / st);
        for (int i = i0; i <= i1; i++) {
          const float x = i * st + sh, u = (x - X0) * ig;
          const int sum = 2 * A(u, v) + A(u - ov, v) + A(u + ov, v) + A(u, v - ov) + A(u, v + ov);
          const float cov = sum * (1 / 90.0f);
          if (cov < 0.38f) continue;
          const float c = cov > 1 ? 1 : cov;
          FwC col = it.col;
          if (it.colf) {
            const float v = (y - top) / (bot - top > 1 ? bot - top : 1), u = (x - left) / wide;
            col = it.colf == 1 ? (v < 0.6f ? it.col : it.col2) : (u + v < 0.92f ? it.col2 : it.col);
          }
          FwT *t = fw_place(G, cap, x, y, rd * (0.78f + 0.22f * c), it.a * (0.85f + 0.15f * c), col);
          if (t) { t->bl = it.bl; if (it.kind) t->kind = it.kind; }
        }
      }
    }
    pen += fw_adv(f, code, it.em);
    if (!s) break;
  }
  fw_group_mid(G);
  return G;
}
static FwG *fw_sample(const FaceLayer &L, const FwItem &it, uint32_t key) {
  FwG *G = fw_px.f && (it.s || px_icon(it.code)) ? fw_sample_px(L, it, key) : fw_sample_v(L, it, key);
  if (!G) return nullptr;
  if (it.beat)  // (the heart: its dots beat round its middle)
    for (int i = 0; i < G->n; i++) G->t[i].kind = FK_PULSE, G->t[i].cx = G->cx, G->t[i].cy = G->cy;
  if (it.ring)  // (the bell: it swings from its handle — the top of its ink)
    for (int i = 0; i < G->n; i++) G->t[i].kind = FK_BELL, G->t[i].cx = G->cx, G->t[i].cy = G->y0 + (G->y1 - G->y0) * 0.04f;
  return G;
}
// a rounded rectangle's outline (a button, a tile): inside the outer, outside the inner (5 taps a place)
static float fw_sd_rrect(float x, float y, float x0, float y0, float w, float h, float r) {
  const float qx = fabsf(x - (x0 + w / 2)) - (w / 2 - r), qy = fabsf(y - (y0 + h / 2)) - (h / 2 - r);
  const float ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0;
  return fw_hypot(ax, ay) + fminf(fmaxf(qx, qy), 0.0f) - r;
}
static FwG *fw_ring_shape(uint32_t key, uint32_t slot, float x0, float y0, float ww, float hh, float rad, float th, FwC col) {
  if (fw_px.f) {  // (pixel letters: a ring one dot thick on a square grid, 3 px — each dot on a pixel's middle)
    const int q = 3;
    const int cap = (int)(2 * (ww + hh) / q) + 64;
    FwG *G = fw_group_new(key, slot, cap);
    if (!G) return nullptr;
    const float X0 = (float)halo_floor(x0), Y0 = (float)halo_floor(y0);
    for (float y = Y0 + q * 0.5f; y < y0 + hh; y += q)
      for (float x = X0 + q * 0.5f; x < x0 + ww; x += q)
        if (fw_sd_rrect(x, y, x0, y0, ww, hh, rad) <= 0 && fw_sd_rrect(x, y, x0 + q * 1.05f, y0 + q * 1.05f, ww - 2.1f * q, hh - 2.1f * q, rad - q) > 0)
          fw_place(G, cap, x, y, q * 0.42f, 0.9f, col);
    fw_group_mid(G);
    return G;
  }
  const float st = 2.6f / halo_sqrt(fw_dens), rowH = st * 0.88f, o = st * 0.25f;
  const int cap = (int)((2 * (ww + hh) * (th + 3)) / (st * rowH)) + 64;
  FwG *G = fw_group_new(key, slot, cap);
  if (!G) return nullptr;
  auto in = [&](float x, float y) -> int {
    return fw_sd_rrect(x, y, x0, y0, ww, hh, rad) <= 0 && fw_sd_rrect(x, y, x0 + th, y0 + th, ww - 2 * th, hh - 2 * th, rad - th) > 0;
  };
  for (int j = (int)floorf((y0 - 2) / rowH); j * rowH < y0 + hh + 2; j++) {
    const float y = j * rowH, sh = (j & 1) ? st / 2 : 0;
    for (float x = floorf((x0 - 2 - sh) / st) * st + sh; x < x0 + ww + 2; x += st) {
      const int sum = 2 * in(x, y) + in(x - o, y) + in(x + o, y) + in(x, y - o) + in(x, y + o);
      if (sum * (1 / 6.0f) >= 0.38f) fw_place(G, cap, x, y, st * 0.42f * (0.78f + 0.22f * fminf(1, sum / 6.0f)), 0.9f, col);
    }
  }
  fw_group_mid(G);
  return G;
}

// ================= Building a picture =================
// The groups of the next picture: one the current picture has (the same key) is kept as it is — its dots stay, it is
// not sampled again (the seconds rebuild the face every second)
struct FwBuild {
  FwRun *M;
  const FaceLayer *L;
  FwG *out[FW_GRP];
  int n;
  bool dry;     // only looking: what this screen would sample (FwPre), nothing taken
  int8_t part;  // the part layer being built (-1 — none): its groups are marked
};
// Sampled ahead (a screen not shown yet: its words, the background task samples them while the watch is still; the
// frame task keeps them with the dropped ones — a swipe then finds them made): state 0 — free, 1 — being sampled, 2 —
// sampled (the frame task takes them)
struct FwWant {
  FwItem it;
  char text[96];  // (a line of Russian: two bytes a letter)
  uint32_t key;
  FwG *g;
};
struct FwPre {
  volatile int state;
  FwRun *M;
  const FaceLayer *L;
  int n;
  FwWant *w;  // (FW_WANT of them, PSRAM: 6 KB the internal RAM keeps for Wi-Fi)
};
static FwPre fw_pre;
static FwG *fw_peek(FwRun &M, uint32_t key) {  // (as fw_find, but takes nothing back)
  for (int i = 0; i < M.ncur; i++)
    if (M.cur[i] && M.cur[i]->key == key) return M.cur[i];
  for (int q = 0; q < M.ndying; q++)
    if (M.dying[q]->key == key) return M.dying[q];
  return nullptr;
}
static void fw_want(const FwItem *it, uint32_t key, FwG *g) {
  if (!fw_pre.w) { fw_group_free(g); return; }
  for (int k = 0; k < fw_pre.n; k++)
    if (fw_pre.w[k].key == key) { fw_group_free(g); return; }
  if (fw_pre.n >= FW_WANT) { fw_group_free(g); return; }
  FwWant &w = fw_pre.w[fw_pre.n++];
  if (it) {
    w.it = *it;
    if (it->s) strlcpy(w.text, it->s, sizeof w.text), w.it.s = w.text;  // (its text was a buffer of the build's)
  }
  w.key = key, w.g = g;
}
static FwG *fw_find(FwRun &M, uint32_t key) {
  for (int i = 0; i < M.ncur; i++)
    if (M.cur[i] && M.cur[i]->key == key) return M.cur[i];
  for (int q = 0; q < M.ndying; q++)  // (dropped a little while ago — the face after a notification: as it was)
    if (M.dying[q]->key == key) {
      FwG *g = M.dying[q];
      M.dying[q] = M.dying[--M.ndying], g->dead = 0;
      return g;
    }
  return nullptr;
}
static void fw_take(FwBuild &b, FwG *g) {
  if (!g) return;
  for (int i = 0; i < b.n; i++) if (b.out[i] == g) return;  // already in this build: never duplicate pointer (prevents double-free)
  if (b.n < FW_GRP) g->part = b.part, b.out[b.n++] = g;
  else fw_group_free(g);
}
static void fw_add(FwBuild &b, const FwItem &it0) {
  FwItem it = it0;
  if (fw_kind_next) it.kind = fw_kind_next;
  const uint32_t key = fw_item_key(it);
  if (b.dry) {
    if (!fw_peek(*b.M, key)) fw_want(&it, key, nullptr);
    return;
  }
  FwG *g = fw_find(*b.M, key);
  if (!g) g = fw_sample(*b.L, it, key);
  if (g) fw_take(b, g);
}
// a group made by hand (a button's ring, the background): made only when the current picture has no such
static bool fw_have(FwBuild &b, uint32_t key) {
  if (b.dry) return fw_peek(*b.M, key) != nullptr;
  FwG *g = fw_find(*b.M, key);
  if (g) fw_take(b, g);
  return g != nullptr;
}
static void fw_put(FwBuild &b, FwG *g) {
  if (!g) return;
  fw_group_mid(g);
  if (b.dry) return fw_want(nullptr, g->key, g);  // (made already: kept for its screen)
  fw_take(b, g);
}
static FwItem fw_text(uint8_t font, const char *s, float x, float y, float em, FwC col, uint32_t slot, float a = 1) {
  FwItem it = {};
  it.font = font, it.s = s, it.x = x, it.y = y, it.em = em, it.col = col, it.a = a, it.slot = slot;
  return it;
}
static FwItem fw_icon(const FaceLayer &L, uint32_t code, float cx, float cy, float em, FwC col, uint32_t slot) {
  float top, bot, wd;
  fw_glyph_box(L.font3, code, em, top, bot, wd);
  FwItem it = {};
  it.font = 2, it.code = code, it.x = cx - wd / 2, it.y = cy + (top - bot) / 2, it.em = em, it.col = col, it.a = 1, it.slot = slot;
  return it;
}
static FwItem fw_at(const FaceLayer &L, uint8_t font, const char *s, float cx, float y, float em, FwC col, uint32_t slot, float a = 1) {
  return fw_text(font, s, cx - fw_width(fw_font(L, font), s, em) / 2, y, em, col, slot, a);
}

// the little widgets (their slots: each its own)
enum : int16_t { W_STEPS, W_HEART, W_BATTERY, W_NEXT };

// HH:MM and (em2 > 0) the seconds, small, to its right; cx or left (left ≥ 0), cy — the digits' middle
static char fw_hm[6], fw_ss[3], fw_day[8], fw_date[3];  // (fw_day: «ПН» — two bytes a letter)
static void fw_clock(FwBuild &b, float cx, float left, float cy, float em, float em2, uint8_t font = 1, FwC col = FC_TIME) {
  const FaceLayer &L = *b.L;
  const HaloFont *f = fw_font(L, font), *f2 = fw_font(L, 1);
  // (pixel digits: wider than the vector ones — Press Start 2P's went past the glass; smaller until the four fit)
  for (int n = 0; n < 8 && fw_px.f && fw_cell(f, em) * 4 + fw_adv(f, ':', em) > FW_W * 0.88f; n++) em *= 0.92f;
  const float cell = fw_cell(f, em), colW = fw_adv(f, ':', em) * 0.92f, cell2 = em2 > 0 ? fw_cell(f2, em2) : 0, gap = em2 > 0 ? em2 * (10 / 44.0f) : 0;
  const float wMain = cell * 4 + colW, x0 = left >= 0 ? left : cx - (wMain + gap + cell2 * 2) / 2 + 2, base = cy + fw_cap(f, em) / 2;
  const float xs[4] = {x0 + cell / 2, x0 + cell * 1.5f, x0 + cell * 2 + colW + cell / 2, x0 + cell * 3.5f + colW};
  static char dg[4][2];
  const char hm4[4] = {fw_hm[0], fw_hm[1], fw_hm[3], fw_hm[4]};
  for (int i = 0; i < 4; i++) {
    dg[i][0] = hm4[i], dg[i][1] = 0;
    fw_add(b, fw_at(L, font, dg[i], xs[i], base, em, col, fw_slot("t", i)));
  }
  FwItem c = fw_at(L, font, ":", x0 + cell * 2 + colW / 2, base, em, FC_COLON, fw_slot("colon"));
  c.bl = b.M->face != FW_LUMA;
  fw_add(b, c);
  if (em2 > 0) {
    static char sd[2][2];
    for (int i = 0; i < 2; i++) {
      sd[i][0] = fw_ss[i], sd[i][1] = 0;
      fw_add(b, fw_at(L, 1, sd[i], x0 + wMain + gap + cell2 * (i + 0.5f), base, em2, FC_SEC, fw_slot("s", i)));
    }
  }
}
// "FRI 27": its width at size s; drawn at its baseline y (align: 0 from x, 1 centred, 2 to x)
static float fw_date_w(const FaceLayer &L, float s) { return fw_width(L.font, fw_day, 30 * s) + 9 * s + fw_width(L.font2, fw_date, 40 * s); }
static void fw_datew(FwBuild &b, float x, float y, int align, float s) {
  const FaceLayer &L = *b.L;
  const float e1 = 30 * s, e2 = 40 * s, dw = fw_width(L.font, fw_day, e1), total = fw_date_w(L, s);
  const float x0 = align == 0 ? x : align == 2 ? x - total : x - total / 2;
  fw_add(b, fw_text(0, fw_day, x0, y, e1, FC_DAY, fw_slot("day")));
  fw_add(b, fw_text(1, fw_date, x0 + dw + 9 * s, y, e2, FC_TIME, fw_slot("date")));
}
// The weather now: the first city's (weather.h — the studio's city; on the board fresh over Wi-Fi every 15 minutes,
// wxfetch.h; in the editor the studio's numbers): its sky's icon and colors, "21°" ("--°" — nothing yet)
struct FwSky { uint32_t icon; FwC col, col2; uint8_t colf; };
static char fw_temp[8] = "--°";
static FwSky fw_sky = {IC_CLOUD, FC_CLOUD, FC_CLOUD, 0};
static void fw_wx_now() {
  const WxDay d = wx_day(0);
  wx_deg(fw_temp, sizeof fw_temp, d.now);
  bool snow = false;
#if WX_MORE
  snow = wx_demo < 0 && wx_pages > 0 && wx_city[0].snow;
#endif
  switch (d.kind) {
    case WX_SUN: fw_sky = {IC_SUN, FC_SUN, FC_SUN, 0}; break;
    case WX_PARTLY: fw_sky = {IC_PARTLY, FC_CLOUD, FC_SUN, 2}; break;  // (the sun behind the cloud: its upper left)
    case WX_CLOUD: fw_sky = snow ? FwSky{IC_SNOWY, FC_CLOUD, FC_SNOW, 1} : FwSky{IC_CLOUD, FC_CLOUD, FC_CLOUD, 0}; break;
    default: fw_sky = {IC_RAINY, FC_CLOUD, FC_DROP, 1}; break;  // (the cloud above, its drops below)
  }
}
// the sky's icon and the temperature: the width at size s; drawn at its baseline y
static float fw_wx_w(const FaceLayer &L, float s) {
  float top, bot, iw;
  fw_glyph_box(L.font3, fw_sky.icon, 48 * s, top, bot, iw);
  return iw + 8 * s + fw_width(L.font2, fw_temp, 40 * s);
}
static void fw_wx(FwBuild &b, float x, float y, int align, float s) {
  const FaceLayer &L = *b.L;
  const float e1 = 48 * s, e2 = 40 * s, total = fw_wx_w(L, s);
  float top, bot, iw;
  fw_glyph_box(L.font3, fw_sky.icon, e1, top, bot, iw);
  const float x0 = align == 0 ? x : align == 2 ? x - total : x - total / 2;
  FwItem ic = fw_icon(L, fw_sky.icon, x0 + iw / 2, y - fw_cap(L.font2, e2) / 2 - 2 * s, e1, fw_sky.col, fw_slot("wx"));
  ic.col2 = fw_sky.col2, ic.colf = fw_sky.colf;
  fw_add(b, ic);
  fw_add(b, fw_text(1, fw_temp, x0 + iw + 8 * s, y, e2, FC_TEMP, fw_slot("temp")));
}
// The battery now (the power chip's fuel gauge: halo_battery; the editor — full, on USB): its icon by its bars (charging
// — the bolt), its color (low — amber, very low — red), "86%"
static char fw_pct[6] = "--%";
static uint32_t fw_bat_ic = IC_BAT_FULL;
static FwC fw_bat_col = FC_OK2;
static void fw_bat_now() {
  const HaloBattery bt = halo_battery();
  const int pc = bt.ok && bt.percent >= 0 ? (bt.percent > 100 ? 100 : bt.percent) : -1;
  if (pc < 0) snprintf(fw_pct, sizeof fw_pct, "--%%");
  else snprintf(fw_pct, sizeof fw_pct, "%d%%", pc);
  const int bars = pc < 0 || pc >= 95 ? 7 : pc < 5 ? 0 : 1 + (pc - 5) * 6 / 90;  // (7 — full)
  fw_bat_ic = bt.charging ? IC_BAT_CHG : bars >= 7 ? IC_BAT_FULL : IC_BAT_BARS[bars];
  fw_bat_col = pc < 0 ? FC_DIM : bt.charging || pc >= 30 ? FC_OK2 : pc >= 15 ? FC_AMBER : FC_COUNT;
}
// its icon (ie) and number (te): the width; drawn at its baseline y
static float fw_bat_w(const FaceLayer &L, float s, float ie, float te) {
  float top, bot, iw;
  fw_glyph_box(L.font3, fw_bat_ic, ie, top, bot, iw);
  return iw + 6 * s + fw_width(L.font2, fw_pct, te);
}
static void fw_bat(FwBuild &b, float x, float y, int align, float s, float ie, float te) {
  const FaceLayer &L = *b.L;
  const float total = fw_bat_w(L, s, ie, te);
  float top, bot, iw;
  fw_glyph_box(L.font3, fw_bat_ic, ie, top, bot, iw);
  const float x0 = align == 0 ? x : align == 2 ? x - total : x - total / 2;
  fw_add(b, fw_icon(L, fw_bat_ic, x0 + iw / 2, y - fw_cap(L.font2, te) / 2, ie, fw_bat_col, fw_slot("bati")));
  fw_add(b, fw_text(1, fw_pct, x0 + iw + 6 * s, y, te, FC_TIME, fw_slot("batt"), 0.92f));
}
// On battery (29 Nov 2026: how long the watch lasts): the hourglass and "5:27" (hours, minutes since it was unplugged);
// on USB — the plug and the last run, dimmed ("--:--" — none yet). Its minute turns with the clock's, in Always On too
static char fw_run[12] = "--:--";
static bool fw_run_on;
static void fw_run_now() {
  const int32_t s = en_run_s(fw_run_on);
  if (s < 0) strlcpy(fw_run, "--:--", sizeof fw_run);
  else snprintf(fw_run, sizeof fw_run, "%ld:%02ld", (long)(s / 3600), (long)(s / 60 % 60));
}
static float fw_run_w(const FaceLayer &L, float s, float ie, float te) {
  float top, bot, iw;
  fw_glyph_box(L.font3, fw_run_on ? IC_HOURGLASS : IC_PLUG, ie, top, bot, iw);
  return iw + 5 * s + fw_width(L.font2, fw_run, te);
}
static void fw_runw(FwBuild &b, float x, float y, int align, float s, float ie, float te) {
  const FaceLayer &L = *b.L;
  const uint32_t ic = fw_run_on ? IC_HOURGLASS : IC_PLUG;
  const float total = fw_run_w(L, s, ie, te);
  float top, bot, iw;
  fw_glyph_box(L.font3, ic, ie, top, bot, iw);
  const float x0 = align == 0 ? x : align == 2 ? x - total : x - total / 2;
  fw_add(b, fw_icon(L, ic, x0 + iw / 2, y - fw_cap(L.font2, te) / 2, ie, fw_run_on ? FC_MINT : FC_DIM, fw_slot("runi")));
  fw_add(b, fw_text(1, fw_run, x0 + iw + 5 * s, y, te, fw_run_on ? FC_TIME : FC_DIM, fw_slot("runt"), 0.92f));
}
// a little widget: an icon and its number, centred on cx
static void fw_info(FwBuild &b, uint32_t icon, const char *text, uint8_t tfont, float cx, float y, FwC col, int16_t w, bool beat, float s = 1) {
  const FaceLayer &L = *b.L;
  const float ie = 30 * s, te = 30 * s, tw = fw_width(fw_font(L, tfont), text, te);
  float top, bot, iw;
  fw_glyph_box(L.font3, icon, ie, top, bot, iw);
  const float x0 = cx - (iw + 7 * s + tw) / 2;
  FwItem ic = fw_icon(L, icon, x0 + iw / 2, y - fw_cap(L.font2, te) / 2, ie, col, fw_slot("infoI", w));
  ic.beat = beat;
  fw_add(b, ic);
  fw_add(b, fw_text(tfont, text, x0 + iw + 7 * s, y, te, FC_TIME, fw_slot("infoT", w), 0.92f));
}

// ---------- The faces: Classic, Big, Minimal — each of its parts ----------
// A face's parts (a project without part layers — all of them, at their places); with part layers — as they say: which,
// moved how far (px of the screen), how big
static const uint8_t FW_FACE_PARTS[4][7] = {{FPT_CLOCK, FPT_DATE, FPT_WX, FPT_STEPS, FPT_HEART, FPT_BAT, 255},
                                            {FPT_CLOCK, FPT_DATE, FPT_WX, FPT_BAT, FPT_RUN, 255},
                                            {FPT_CLOCK, FPT_NEXT, 255}, {255}};
#define FW_ROW_GAP 27.0f  // (Big: between the date, the weather, the battery and the time on battery)
#define FW_ROW_MAX 452.0f  // (Big: the row's widest — inside the glass's corners at its height; wider — all a bit smaller)
static void fw_face(FwBuild &b, int face, const struct tm &tm) {
  FwRun &M = *b.M;
  const FaceLayer &L = *b.L;
  (void)tm;
  face = face < 0 || face > 2 ? 1 : face;
  FwPart own[FW_PARTS];
  const FwPart *P = M.parts;
  int n = M.nparts;
  if (!M.use_parts) {
    n = 0;
    for (int k = 0; k < 7 && FW_FACE_PARTS[face][k] != 255; k++) own[n++] = {FW_FACE_PARTS[face][k], -1, 0, 0, 1};
    P = own;
  }
  // Big: the date, the weather, the battery and the time on battery in one row under the clock — centred at their sizes
  // (too wide for the glass — the whole row a bit smaller: rs)
  float rowx[FW_PARTS], rs = 0.9f;
  // (its widest on the screen: the flow layer's own size makes the design frame bigger on the glass)
  const float rowmax = fminf(FW_W * 0.94f, FW_ROW_MAX * fminf(HALO_W / FW_W, HALO_H / FW_H) / (M.sc > 0 ? M.sc : 1));
  if (face == 1)
    for (int pass = 0; pass < 2; pass++) {
      float total = 0;
      int nr = 0;
      for (int q = 0; q < n; q++) {
        const float s = rs * P[q].k;
        const uint8_t w = P[q].what;
        rowx[q] = w == FPT_DATE ? fw_date_w(L, s) : w == FPT_WX ? fw_wx_w(L, s) : w == FPT_BAT ? fw_bat_w(L, s, 42 * s, 40 * s)
                : w == FPT_RUN ? fw_run_w(L, s, 40 * s, 40 * s) : -1;
        if (rowx[q] >= 0) total += (nr++ ? FW_ROW_GAP * rs / 0.9f : 0) + rowx[q];
      }
      if (pass == 0 && total > rowmax) {
        rs *= rowmax / total;
        continue;
      }
      float x = FW_CX - total / 2;
      for (int q = 0; q < n; q++)
        if (rowx[q] >= 0) {
          const float w = rowx[q];
          rowx[q] = x, x += w + FW_ROW_GAP * rs / 0.9f;
        }
      break;
    }
  const float isc = M.sc > 0 ? 1 / M.sc : 1;  // (a part layer's offset is the screen's px: the design frame's)
  for (int q = 0; q < n; q++) {
    const FwPart &p = P[q];
    const float ox = p.dx * isc, oy = p.dy * isc, k = p.k;
    b.part = p.layer;
    switch (p.what) {
      case FPT_CLOCK:
        if (face == 0) fw_clock(b, FW_CX + ox, -1, FW_CY - 8 + oy, 112 * k, 44 * k);
        else if (face == 1) fw_clock(b, FW_CX + ox, -1, FW_CY - 22 + oy, 158 * k, 0);
        else fw_clock(b, FW_CX + ox, -1, FW_CY - 14 + oy, 124 * k, 0, 3);
        break;
      case FPT_DATE:
        if (face == 1) fw_datew(b, rowx[q] + ox, 356 + oy, 0, rs * k);
        else fw_datew(b, 66 + ox, 80 + oy, 0, k);
        break;
      case FPT_WX:
        if (face == 1) fw_wx(b, rowx[q] + ox, 356 + oy, 0, rs * k);
        else fw_wx(b, FW_W - 66 + ox, 80 + oy, 2, k);
        break;
      case FPT_BAT:
        if (face == 1) fw_bat(b, rowx[q] + ox, 356 + oy, 0, rs * k, 42 * rs * k, 40 * rs * k);
        else fw_bat(b, FW_CX + 150 + ox, 352 + oy, 1, k, 30 * k, 30 * k);
        break;
      case FPT_RUN:  // (Classic, Minimal: at the top, in the middle)
        if (face == 1) fw_runw(b, rowx[q] + ox, 356 + oy, 0, rs * k, 40 * rs * k, 40 * rs * k);
        else fw_runw(b, FW_CX + ox, 80 + oy, 1, k, 34 * k, 34 * k);
        break;
      case FPT_STEPS: fw_info(b, IC_WALK, "8,420", 1, FW_CX - 150 + ox, 352 + oy, FC_MINT, W_STEPS, false, k); break;
      case FPT_HEART: fw_info(b, IC_HEART, "72", 1, FW_CX + ox, 352 + oy, FC_COUNT, W_HEART, true, k); break;
      default: fw_info(b, IC_EVENT, TR(FL_FLOW, "20:00 · Meeting", "20:00 · Встреча"), 0, FW_CX + ox, 336 + oy, FC_BLUE, W_NEXT, false, 0.95f * k); break;
    }
  }
  b.part = -1;
}

// ---------- The notifications ----------
static void fw_bell(FwBuild &b, int count) {
  const FaceLayer &L = *b.L;
  static char cnt[4];
  snprintf(cnt, sizeof cnt, "%d", count);
  const float IE = 40, DE = 34, gap = 5;
  float top, bot, iw;
  fw_glyph_box(L.font3, IC_BELL, IE, top, bot, iw);
  // (on the widest digit's cell: a narrower count does not move the bell — its places, its key stay, the light of a
  // deleted one flies to them)
  const float cw = fw_cell(L.font2, DE) * strlen(cnt), x0 = 404 - (iw + gap + cw) / 2;
  FwItem bi = fw_icon(L, IC_BELL, x0 + iw / 2, 66, IE, FC_BELL, fw_slot("nbi"));
  bi.ring = 1;
  fw_add(b, bi);
  fw_add(b, fw_text(1, cnt, x0 + iw + gap, 66 + fw_cap(L.font2, DE) / 2, DE, FC_COUNT, fw_slot("nbc")));
}
// the lines of a text, as big as fits (fewer lines first)
#define FW_LINE 96  // a line's bytes (Russian: two a letter)
static int fw_fit(const HaloFont *f, const char *str, float maxW, float maxH, float emMax, float emMin, char lines[4][FW_LINE], float &emOut) {
  for (float em = emMax; em >= emMin; em -= 2) {
    int n = 0;
    char cur[FW_LINE] = "";
    const char *p = str;
    bool ok = true;
    while (*p && ok) {
      const char *e = strchr(p, ' ');
      const int len = e ? (int)(e - p) : (int)strlen(p);
      char word[64];
      snprintf(word, sizeof word, "%.*s", len, p);
      char tryl[128];
      snprintf(tryl, sizeof tryl, cur[0] ? "%s %s" : "%s%s", cur, word);
      if (fw_width(f, tryl, em) <= maxW) strlcpy(cur, tryl, sizeof cur);
      else {
        if (cur[0]) { if (n >= 4) { ok = false; break; } strlcpy(lines[n++], cur, FW_LINE); }
        strlcpy(cur, word, sizeof cur);
      }
      p = e ? e + 1 : p + len;
    }
    if (cur[0] && n < 4) strlcpy(lines[n++], cur, FW_LINE);
    bool fits = ok && n * em * 1.16f <= maxH;
    for (int i = 0; i < n && fits; i++) fits = fw_width(f, lines[i], em) <= maxW;
    if (fits) { emOut = em; return n; }
  }
  strlcpy(lines[0], str, FW_LINE), emOut = emMin;
  return 1;
}
static void fw_note(FwBuild &b, int n, int count) {
  const FaceLayer &L = *b.L;
  const FwNote &N = FW_NOTES[n];
  fw_bell(b, count);
  fw_add(b, fw_icon(L, N.icon, FW_CX, 104, 64, N.col, fw_slot("nicon", n)));
  fw_add(b, fw_at(L, 0, fw_nfrom(n), FW_CX, 172, 26, FC_DIM, fw_slot("nfrom", n), 0.9f));
  static char lines[4][FW_LINE];
  float em;
  const int nl = fw_fit(L.font, fw_ntext(n), 430, 130, 44, 26, lines, em);
  const float lh = em * 1.16f, y0 = 268 - (nl - 1) * lh / 2 + em * 0.36f;
  for (int k = 0; k < nl; k++) fw_add(b, fw_at(L, 0, lines[k], FW_CX, y0 + k * lh, em, FC_TIME, fw_fnv(fw_slot("nl", k), n)));
}
static void fw_menu(FwBuild &b, int n, int count) {
  FwRun &M = *b.M;
  const FaceLayer &L = *b.L;
  const FwNote &N = FW_NOTES[n];
  fw_bell(b, count);
  if (!b.dry) M.npills = N.nb;
  for (int k = 0; k < N.nb; k++) {
    float PP[4], *P = b.dry ? PP : M.pills[k];  // (only looking: the buttons the finger presses stay)
    if (N.nb == 1) P[0] = 126, P[1] = 168, P[2] = 250, P[3] = 84;
    else P[0] = k ? 258 : 36, P[1] = 168, P[2] = 208, P[3] = 84;
    const char *btn = fw_nbtn(n, k);
    if (!b.dry) M.plabel[k] = btn;
    const uint32_t key = fw_fnv(fw_fnv(fw_fnv(fw_fnv(fw_slot("pill", k), (uint32_t)P[0]), (uint32_t)P[2]), (uint32_t)lroundf(fw_dens * 100)), fw_px.sig);
    if (!fw_have(b, fw_fnv(key, n))) fw_put(b, fw_ring_shape(fw_fnv(key, n), fw_slot("pill", k), P[0], P[1], P[2], P[3], P[3] / 2, 5, N.col));
    float em = 34;
    while (em > 22 && fw_width(L.font, btn, em) > P[2] - 40) em -= 2;
    fw_add(b, fw_at(L, 0, btn, P[0] + P[2] / 2, P[1] + P[3] / 2 + em * 0.36f, em, FC_TIME, fw_fnv(fw_slot("pl", k), n)));
  }
}
static void fw_done(FwBuild &b, const char *label, int count) {
  const FaceLayer &L = *b.L;
  fw_bell(b, count);
  fw_add(b, fw_icon(L, IC_CHECK, FW_CX, 128, 84, FC_OK, fw_slot("tick")));
  fw_add(b, fw_at(L, 0, TR(FL_FLOW, "Confirmed", "Принято"), FW_CX, 236, 40, FC_TIME, fw_slot("done")));
  if (label && strcmp(label, fw_nbtn(0, 0))) fw_add(b, fw_at(L, 0, label, FW_CX, 284, 26, FC_DIM, fw_slot("doneL"), 0.9f));
}

// ---------- The weather screen (29 Nov 2026, the stand watch206-weather.html): from the right edge to the left the
// face's dots rebuild into it; ten screens to choose from (FW_WV_*), ten skies alive in dots (FW_WS_*). The skies'
// numbers are the stand's own (a demo: the next four hours' rain, %, and temperature, the day's range, the wind) ----------
enum : uint8_t { WS_SUN, WS_PARTLY, WS_CLOUD, WS_RAIN, WS_STORM, WS_SNOW, WS_WIND, WS_FOG, WS_HURRICANE, WS_HAIL, WS_N };
enum : uint8_t { WV_BIG, WV_STACK, WV_SCENE, WV_PRECIP, WV_CURVE, WV_HOURS, WV_SAY, WV_RANGE, WV_WIND, WV_RADAR, WV_N };
static const char *const FW_WS_NAMES[WS_N] = {"sun", "partly", "cloud", "rain", "storm", "snow", "wind", "fog", "hurricane", "hail"};
static const char *const FW_WV_NAMES[WV_N] = {"big", "stack", "scene", "precip", "curve", "hours", "say", "range", "wind", "radar"};
struct FwWx {
  const char *name;
  int8_t now, feels, lo, hi;
  uint8_t wind, dir;  // m/s; where from: 0 N, 1 NE … 7 NW
  uint8_t p[4];       // rain or snow in each of the next four hours, %
  int8_t t[4];        // °
  uint8_t hs[4];      // each hour's sky
  const char *say;    // the one thing to know (%s — the hour `at` from now, "17:00")
  int8_t at;
};
static const FwWx FW_WX[WS_N] = {
    {"Clear", 24, 26, 15, 27, 3, 1, {0, 0, 0, 0}, {25, 26, 26, 24}, {WS_SUN, WS_SUN, WS_SUN, WS_PARTLY}, "Dry until evening", 0},
    {"Mostly sunny", 19, 19, 13, 21, 4, 6, {0, 10, 20, 10}, {20, 21, 20, 18}, {WS_PARTLY, WS_PARTLY, WS_CLOUD, WS_PARTLY}, "Sun until %s", 2},
    {"Cloudy", 14, 12, 10, 15, 5, 5, {10, 20, 20, 30}, {14, 14, 13, 12}, {WS_CLOUD, WS_CLOUD, WS_CLOUD, WS_RAIN}, "Rain unlikely", 0},
    {"Rain", 11, 8, 8, 12, 6, 4, {90, 70, 40, 10}, {11, 11, 12, 12}, {WS_RAIN, WS_RAIN, WS_CLOUD, WS_PARTLY}, "Rain stops by %s", 3},
    {"Storm", 17, 18, 14, 22, 9, 3, {100, 80, 50, 20}, {17, 16, 16, 17}, {WS_STORM, WS_RAIN, WS_RAIN, WS_CLOUD}, "Storm passes by %s", 2},
    {"Snow", -3, -8, -6, -1, 4, 0, {70, 80, 80, 60}, {-3, -3, -4, -5}, {WS_SNOW, WS_SNOW, WS_SNOW, WS_SNOW}, "Snow until night", 0},
    {"Windy", 9, 4, 6, 11, 14, 7, {0, 0, 10, 0}, {9, 9, 8, 7}, {WS_WIND, WS_WIND, WS_CLOUD, WS_WIND}, "Gusts up to 20 m/s", 0},
    {"Fog", 6, 4, 4, 10, 1, 2, {10, 0, 0, 0}, {7, 8, 9, 9}, {WS_FOG, WS_FOG, WS_CLOUD, WS_PARTLY}, "Fog clears by %s", 2},
    {"Hurricane", 23, 23, 21, 25, 33, 2, {100, 100, 100, 90}, {23, 23, 22, 22}, {WS_HURRICANE, WS_HURRICANE, WS_HURRICANE, WS_STORM}, "Stay indoors", 0},
    {"Hail", 8, 5, 6, 14, 8, 6, {60, 30, 10, 0}, {8, 10, 12, 13}, {WS_HAIL, WS_RAIN, WS_CLOUD, WS_PARTLY}, "Hail ends in an hour", 0}};
static const char *const FW_DIRS[8] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
// the same in Russian (lang.h: TR — the layer's language): the sky's word, the one thing to know, where the wind is from
static const char *const FW_WX_RU[WS_N][2] = {
    {"Ясно", "Сухо до вечера"}, {"Солнечно", "Солнце до %s"}, {"Облачно", "Без дождя"}, {"Дождь", "Дождь до %s"},
    {"Гроза", "Гроза до %s"}, {"Снег", "Снег до ночи"}, {"Ветрено", "Порывы до 20 м/с"}, {"Туман", "Туман до %s"},
    {"Ураган", "Лучше дома"}, {"Град", "Град ещё час"}};
static const char *const FW_DIRS_RU[8] = {"С", "СВ", "В", "ЮВ", "Ю", "ЮЗ", "З", "СЗ"};
static inline const char *fw_wx_name(int sky) { return TR(FL_FLOW, FW_WX[sky].name, FW_WX_RU[sky][0]); }
static inline const char *fw_wx_say(int sky) { return TR(FL_FLOW, FW_WX[sky].say, FW_WX_RU[sky][1]); }
// the skies' colours: by meaning — warm sun, white cloud, blue water, a cold blue for the wind and the storm's eye
static const FwC FC_WRAY = {255, 214, 120}, FC_WBACK = {150, 160, 182}, FC_WSTORM = {140, 150, 176}, FC_WBOLT = {255, 232, 140},
                 FC_WWIND = {176, 214, 255}, FC_WFOG = {168, 178, 196}, FC_WSPIN = {124, 190, 255}, FC_WHAIL = {210, 232, 255};
static int fw_hour;  // (the hour now: the build's, for the hours ahead)
static void fw_hh(char *s, size_t n, int k, bool mm) { snprintf(s, n, mm ? "%02d:00" : "%02d", (fw_hour + k) % 24); }

// A sky's icon out of dots (the stand's skyIcon): shapes in units of its height h about (cx, cy); the still parts on a
// grid of whole pixels (each dot on a pixel's middle, the pitch by the size), the moving ones their own motion
// (fw_live: rays turn and breathe, clouds sway, drops and flakes fall, the bolt flashes, the wind runs, the fog
// drifts, the hurricane turns)
static bool fw_cloud_in(float u, float v, float ox, float oy, float s) {
  u = (u - ox) / s, v = (v - oy) / s;
  if (v > 0.2f) return false;
  return fw_hypot(u + 0.2f, v - 0.02f) < 0.2f || fw_hypot(u - 0.04f, v + 0.07f) < 0.26f || fw_hypot(u - 0.27f, v - 0.06f) < 0.16f ||
         (u > -0.38f && u < 0.42f && v > 0.02f);
}
static FwG *fw_sky_icon(uint32_t key, uint32_t slot, int id, float cx, float cy, float h) {
  const int qi = (int)(h / 22 + 0.5f);
  const float q = (float)(qi < 3 ? 3 : qi > 7 ? 7 : qi), rd = q * 0.42f;
  const int R = (int)(0.62f * h / q) + 1, cap = (2 * R + 1) * (2 * R + 1) + 200;
  FwG *G = fw_group_new(key, slot, cap);
  if (!G) return nullptr;
  uint32_t seed = key | 1;
  auto rr = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) * (1.0f / 16777216.0f); };
  const float X = (float)halo_floor(cx + 0.5f), Y = (float)halo_floor(cy + 0.5f), cph = rr() * 2 * HALO_PI;
  auto put = [&](float u, float v, FwC c, uint8_t kind, float a, float rk) { return fw_place(G, cap, cx + u * h, cy + v * h, rd * rk, a, c, kind); };
  auto grid = [&](auto inside, FwC c, uint8_t kind, float a, auto skip, auto setup) {
    for (int j = -R; j <= R; j++)
      for (int i = -R; i <= R; i++) {
        const float x = X + i * q + 0.5f, y = Y + j * q + 0.5f, u = (x - cx) / h, v = (y - cy) / h;
        if (!inside(u, v) || skip(u, v)) continue;
        FwT *t = fw_place(G, cap, x, y, rd, a, c, kind);
        if (t) setup(*t);
      }
  };
  auto none = [](float, float) { return false; };
  auto cloud = [&](float ox, float oy, float s, FwC c, float a, bool flash, auto skip) {
    grid([&](float u, float v) { return fw_cloud_in(u, v, ox, oy, s); }, c, FK_CLOUD, a, skip,
         [&](FwT &t) { t.d = h * 0.02f, t.s1 = 0.7f, t.lag = cph, t.dep = flash ? 1 : 0; });
  };
  auto sun = [&](float ox, float oy, float r, int rays, float r0, float r1, auto skip) {
    const float sx = cx + ox * h, sy = cy + oy * h;
    grid([&](float u, float v) { return fw_hypot(u - ox, v - oy) < r; }, FC_SUN, FK_SUNC, 1, skip, [&](FwT &t) { t.cx = sx, t.cy = sy; });
    for (int k = 0; k < rays; k++) {
      const float a0 = k * 2 * HALO_PI / rays;
      for (const float rad : {r0, r1}) {
        if (rad <= 0) continue;
        const float u = ox + fw_cos(a0) * rad, v = oy + fw_sin(a0) * rad;
        if (skip(u, v)) continue;
        FwT *t = put(u, v, FC_WRAY, FK_RAY, 0.95f, 1);
        if (t) t->cx = sx, t->cy = sy, t->d = rad * h, t->o = a0;
      }
    }
  };
  // what falls from under a cloud: lanes across it, each its own phase; rain — a short streak (two fainter dots behind)
  auto falling = [&](uint8_t kind, FwC c, int n, float sp, float sl, float rk, float a) {
    for (int i = 0; i < n; i++) {
      const float u = -0.27f + 0.56f * (i + 0.5f) / n, ph = rr() * 0.36f * h, ph2 = rr() * 2 * HALO_PI;
      const int trail = kind == FK_DROP && rk < 1.2f ? 2 : 0;
      for (int k = 0; k <= trail; k++) {
        FwT *t = put(u, 0.1f, c, kind, a * (k == 0 ? 1 : k == 1 ? 0.55f : 0.28f), k ? rk * 0.9f : rk);
        if (!t) continue;
        t->d = 0.36f * h, t->s1 = sp, t->lag = ph - k * q * 0.8f;
        if (kind == FK_DROP) t->o = sl;
        else t->o = q * 0.9f, t->s2 = 1.6f, t->dep = ph2;
      }
    }
  };
  const int nf = (int)(h / 16 + 0.5f) < 3 ? 3 : (int)(h / 16 + 0.5f);
  switch (id) {
    case WS_SUN: sun(0, 0, 0.2f, 8, 0.31f, h >= 60 ? 0.4f : 0, none); break;
    case WS_PARTLY:
      sun(-0.15f, -0.15f, 0.15f, 8, 0.25f, 0, [&](float u, float v) { return fw_cloud_in(u, v, 0.1f, 0.13f, 0.78f); });
      cloud(0.1f, 0.13f, 0.78f, FC_CLOUD, 1, false, none);
      break;
    case WS_CLOUD:
      cloud(-0.14f, -0.13f, 0.55f, FC_WBACK, 0.7f, false, [&](float u, float v) { return fw_cloud_in(u, v, 0.05f, 0.06f, 1); });
      cloud(0.05f, 0.06f, 1, FC_CLOUD, 1, false, none);
      break;
    case WS_RAIN: cloud(0, -0.15f, 0.95f, FC_CLOUD, 1, false, none), falling(FK_DROP, FC_DROP, nf, h, 0.25f, 1, 1); break;
    case WS_STORM: {
      cloud(0, -0.15f, 0.95f, FC_WSTORM, 1, true, none);
      static const float P[4][2] = {{0.06f, 0.06f}, {-0.06f, 0.27f}, {0.06f, 0.27f}, {-0.05f, 0.5f}};
      for (int k = 0; k < 3; k++) {
        const float u0 = P[k][0], v0 = P[k][1], u1 = P[k + 1][0], v1 = P[k + 1][1];
        const int n = (int)(fw_hypot(u1 - u0, v1 - v0) * h / q + 0.5f) < 2 ? 2 : (int)(fw_hypot(u1 - u0, v1 - v0) * h / q + 0.5f);
        for (int i = k ? 1 : 0; i <= n; i++) put(u0 + (u1 - u0) * i / n, v0 + (v1 - v0) * i / n, FC_WBOLT, FK_BOLT, 1, 1.1f);
      }
      falling(FK_DROP, FC_DROP, 2, h * 1.2f, 0.25f, 1, 0.8f);
      break;
    }
    case WS_SNOW: cloud(0, -0.15f, 0.95f, FC_CLOUD, 1, false, none), falling(FK_FLAKE, FC_SNOW, nf, h * 0.28f, 0, 1, 1); break;
    case WS_HAIL: cloud(0, -0.15f, 0.95f, FC_CLOUD, 1, false, none), falling(FK_DROP, FC_WHAIL, nf - 1, h * 1.5f, 0.05f, 1.35f, 1); break;
    case WS_WIND:
      for (int row = 0; row < 3; row++) {
        const float v = -0.2f + row * 0.2f, len = 0.86f * h, dash = (row == 1 ? 0.62f : 0.48f) * len;
        for (float d = 0; d < dash; d += q) {
          FwT *t = put(-0.43f, v, FC_WWIND, FK_WIND, 1, 1);
          if (t) t->cx = cx - 0.43f * h, t->d = len, t->s1 = h * (0.5f + 0.12f * row), t->lag = d + row * 0.33f * len, t->o = 0.025f * h, t->dep = row;
        }
      }
      break;
    case WS_FOG:
      for (int row = 0; row < 4; row++) {
        const float v = -0.21f + row * 0.14f;
        for (float u = -0.4f; u <= 0.4f; u += q / h) {
          const float w = (u + 0.5f) * 9 + row * 1.7f;
          if (w - 4 * halo_floor(w / 4) >= 3) continue;
          FwT *t = put(u, v, FC_WFOG, FK_FOG, 0.85f, 1);
          if (t) t->o = 0.04f * h, t->dep = row;
        }
      }
      break;
    case WS_HURRICANE:
      for (int arm = 0; arm < 3; arm++)
        for (float r = 0.07f; r <= 0.46f; r += (q / h) * 0.85f) {
          const float a0 = arm * 2 * HALO_PI / 3 + r * 7;
          FwT *t = put(fw_cos(a0) * r, fw_sin(a0) * r, FC_WSPIN, FK_SPIN, 0.5f + 0.5f * (1 - r / 0.46f), 1);
          if (t) t->cx = cx, t->cy = cy, t->d = r * h, t->o = a0, t->s1 = 1.3f, t->s2 = 1;
        }
      break;
  }
  return G;
}
// The weather over the whole screen (the screen "Scene"): the sky's own field of dots behind the words
static FwG *fw_sky_scene(uint32_t key, uint32_t slot, int id) {
  const int cap = 900;
  FwG *G = fw_group_new(key, slot, cap);
  if (!G) return nullptr;
  uint32_t seed = key | 1;
  auto rr = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) * (1.0f / 16777216.0f); };
  auto field = [&](uint8_t kind, FwC c, float step, int per, float a, float sp, float sl, float amp, float rk, int trail) {
    for (float x = 12; x < FW_W; x += step)
      for (int i = 0; i < per; i++) {
        const float x0 = x + rr() * 6, ph = rr() * (FW_H + 40), ph2 = rr() * 2 * HALO_PI;
        for (int k = 0; k <= trail; k++) {
          FwT *t = fw_place(G, cap, x0, -20, 4 * 0.42f * (k ? rk * 0.9f : rk), a * (1 - (float)k / (trail + 1)), c, kind);
          if (!t) continue;
          t->d = FW_H + 40, t->s1 = sp, t->lag = ph - k * 5;
          if (kind == FK_DROP) t->o = sl;
          else t->o = amp, t->s2 = 1.2f, t->dep = ph2;
        }
      }
  };
  auto sunAt = [&](float cx, float cy, float R, int rays) {
    const float q = 5;
    for (int j = -(int)(R / q) - 1; j <= R / q; j++)
      for (int i = -(int)(R / q) - 1; i <= R / q; i++)
        if (fw_hypot(i * q, j * q) < R) {
          FwT *t = fw_place(G, cap, halo_floor(cx) + i * q + 0.5f, halo_floor(cy) + j * q + 0.5f, q * 0.42f, 0.9f, FC_SUN, FK_SUNC);
          if (t) t->cx = cx, t->cy = cy;
        }
    for (int k = 0; k < rays; k++)
      for (int m = 0; m < 4; m++) {
        const float a0 = k * 2 * HALO_PI / rays, r = R * (1.45f + 0.32f * m);
        FwT *t = fw_place(G, cap, cx + fw_cos(a0) * r, cy + fw_sin(a0) * r, 4 * 0.42f, 0.8f - m * 0.15f, FC_WRAY, FK_RAY);
        if (t) t->cx = cx, t->cy = cy, t->d = r, t->o = a0;
      }
  };
  auto cloudAt = [&](float cx, float cy, float h, FwC c, float a, float sp) {
    const float q = 5;
    for (int j = -(int)(0.4f * h / q) - 1; j <= 0.3f * h / q; j++)
      for (int i = -(int)(0.45f * h / q) - 1; i <= 0.45f * h / q; i++)
        if (fw_cloud_in(i * q / h, j * q / h, 0, 0, 1)) {
          FwT *t = fw_place(G, cap, cx + i * q, cy + j * q, q * 0.42f, a, c, FK_DRIFT);
          if (t) t->s1 = sp, t->lag = cx * 0.01f;
        }
  };
  switch (id) {
    case WS_SUN: sunAt(426, 64, 42, 12); break;
    case WS_PARTLY: sunAt(416, 70, 32, 10), cloudAt(170, 96, 130, FC_CLOUD, 0.75f, 9), cloudAt(390, 160, 96, FC_CLOUD, 0.55f, 6); break;
    case WS_CLOUD:
      cloudAt(120, 84, 140, FC_CLOUD, 0.7f, 8), cloudAt(360, 128, 160, FC_CLOUD, 0.55f, 5), cloudAt(250, 58, 96, FC_WBACK, 0.5f, 11);
      break;
    case WS_RAIN: field(FK_DROP, FC_DROP, 17, 2, 0.8f, 280, 0.12f, 0, 1, 3); break;
    case WS_STORM: {
      field(FK_DROP, FC_DROP, 16, 2, 0.75f, 340, 0.18f, 0, 1, 3);
      static const float P[4][2] = {{150, 0}, {104, 112}, {150, 112}, {96, 250}};
      for (int k = 0; k < 3; k++) {
        const int n = (int)(fw_hypot(P[k + 1][0] - P[k][0], P[k + 1][1] - P[k][1]) / 6);
        for (int i = k ? 1 : 0; i <= n; i++)
          fw_place(G, cap, P[k][0] + (P[k + 1][0] - P[k][0]) * i / n, P[k][1] + (P[k + 1][1] - P[k][1]) * i / n, 4 * 0.42f * 1.2f, 1, FC_WBOLT, FK_BOLT);
      }
      break;
    }
    case WS_SNOW: field(FK_FLAKE, FC_SNOW, 19, 2, 0.85f, 34, 0, 9, 1.1f, 0); break;
    case WS_HAIL: field(FK_DROP, FC_WHAIL, 22, 2, 0.9f, 420, 0.05f, 0, 1.4f, 0); break;
    case WS_WIND:
      for (int row = 0; row < 10; row++) {
        const float len = FW_W + 220, sp = 150 + rr() * 90, off = rr() * len;
        for (float d = 0; d < 90; d += 7) {
          FwT *t = fw_place(G, cap, 0, 40 + row * 36, 3 * 0.42f, 0.55f, FC_WWIND, FK_WIND);
          if (t) t->cx = -110, t->d = len, t->s1 = sp, t->lag = off + d, t->o = 6, t->dep = row;
        }
      }
      break;
    case WS_FOG:
      for (int row = 0; row < 8; row++)
        for (float x = 20; x < FW_W - 20; x += 9)
          if (fw_sin(x * 0.03f + row * 1.9f) > -0.35f) {
            FwT *t = fw_place(G, cap, x, 48 + row * 44, 3 * 0.42f, 0.45f, FC_WFOG, FK_FOG);
            if (t) t->o = 18, t->dep = row;
          }
      break;
    case WS_HURRICANE:
      for (int arm = 0; arm < 3; arm++)
        for (float r = 24; r < 250; r += 7) {
          const float a0 = arm * 2 * HALO_PI / 3 + r * 0.022f;
          FwT *t = fw_place(G, cap, FW_CX + fw_cos(a0) * r, FW_CY + fw_sin(a0) * r * 0.82f, 3 * 0.42f, 0.42f, FC_WSPIN, FK_SPIN);
          if (t) t->cx = FW_CX, t->cy = FW_CY, t->d = r, t->o = a0, t->s1 = 0.5f, t->s2 = 0.82f;
        }
      break;
  }
  return G;
}
static void fw_sky_put(FwBuild &b, int id, float cx, float cy, float h, uint32_t slot) {
  const uint32_t key = fw_fnv(fw_fnv(fw_fnv(fw_fnv(slot, id), (uint32_t)lroundf(cx)), (uint32_t)lroundf(cy)), (uint32_t)lroundf(h));
  if (!fw_have(b, key)) fw_put(b, fw_sky_icon(key, slot, id, cx, cy, h));
}
// dots made by hand (a column, a line, a marker): their own key (what they are and where)
static int fw_dcap;  // (the room of the group fw_dots_new made last: fw_dot never past it)
static FwG *fw_dots_new(FwBuild &b, uint32_t key, uint32_t slot, int cap) {
  if (fw_have(b, key)) return nullptr;
  fw_dcap = cap;
  return fw_group_new(key, slot, cap);
}
static FwT *fw_dot(FwG *g, float x, float y, float pitch, float rk, float a, FwC c, uint8_t kind = FK_STATIC) {
  return g ? fw_place(g, fw_dcap, x, y, pitch * 0.42f * rk, a, c, kind) : nullptr;
}
// a size that fits a width (the vector letters' em; the pixel ones' follows it)
static float fw_emfit(const HaloFont *f, const char *s, float em, float maxW) {
  while (em > 14 && fw_width(f, s, em) > maxW) em -= 2;
  return em;
}
// a word and a number side by side (the number in the digits' font: the letters' may have no "°"): its width; drawn
// from x (align 0), centred on it (1) or to it (2), at baseline y
static float fw_wn_w(const FaceLayer &L, const char *w, const char *n, float em) { return fw_width(L.font, w, em) + em * 0.3f + fw_width(L.font2, n, em); }
static void fw_wn(FwBuild &b, const char *w, const char *n, float x, float y, float em, FwC c, uint32_t slot, int align, float a = 1) {
  const FaceLayer &L = *b.L;
  const float total = fw_wn_w(L, w, n, em), x0 = align == 0 ? x : align == 2 ? x - total : x - total / 2;
  fw_add(b, fw_text(0, w, x0, y, em, c, fw_fnv(slot, 1), a));
  fw_add(b, fw_text(1, n, x0 + fw_width(L.font, w, em) + em * 0.3f, y, em, c, fw_fnv(slot, 2), a));
}
static FwC fw_wet(int sky) { return sky == WS_SNOW ? FC_SNOW : sky == WS_HAIL ? FC_WHAIL : FC_DROP; }
// a row: the sky's icon, the temperature and the sky's word, centred (the word smaller till the row fits the glass)
static void fw_wx_top(FwBuild &b, int sky, float y, float ih, float cap) {
  const FaceLayer &L = *b.L;
  const FwWx &w = FW_WX[sky];
  const char *name = fw_wx_name(sky);
  static char t[8];
  snprintf(t, sizeof t, "%d°", w.now);
  const float te = cap / 0.72f, tw = fw_width(L.font2, t, te), iw = ih * 0.92f;
  const float ce = fw_emfit(L.font, name, cap * 0.42f / 0.72f, fmaxf(60, 420 - iw - 14 - tw - 16)), cw = fw_width(L.font, name, ce);
  const float x0 = FW_CX - (iw + 14 + tw + 16 + cw) / 2, tc = fw_cap(L.font2, te);
  fw_sky_put(b, sky, x0 + iw / 2, y, ih, fw_slot("sky"));
  fw_add(b, fw_text(1, t, x0 + iw + 14, y + tc / 2, te, FC_TIME, fw_slot("temp")));
  fw_add(b, fw_text(0, name, x0 + iw + 14 + tw + 16, y + tc / 2, ce, FC_DIM, fw_slot("cond")));
}
static void fw_weather(FwBuild &b, int v, int sky) {
  const FaceLayer &L = *b.L;
  const FwWx &w = FW_WX[sky];
  const char *name = fw_wx_name(sky), *wsay = fw_wx_say(sky), *now_w = TR(FL_FLOW, "Now", "Сейчас"),
             *feels = TR(FL_FLOW, "feels like", "ощущается как");
  static char t[8], f[8], u[4][8], hl[5][8], say[96];  // (say: Russian — two bytes a letter)
  snprintf(t, sizeof t, "%d°", w.now), snprintf(f, sizeof f, "%d°", w.feels);
  switch (v) {
    default:  // Big: the icon left, the temperature right, the word and "feels"
      fw_sky_put(b, sky, 146, 200, 170, fw_slot("sky"));
      {
        const float te = fw_emfit(L.font2, t, 92 / 0.72f, 200), ce = fw_emfit(L.font, name, 28, 200);
        fw_add(b, fw_at(L, 1, t, 356, 230, te, FC_TIME, fw_slot("temp")));
        fw_add(b, fw_at(L, 0, name, 356, 278, ce, FC_TIME, fw_slot("cond")));
        fw_wn(b, feels, f, 356, 308, 19.5f, FC_DIM, fw_slot("feels"), 1, 0.9f);
      }
      break;
    case WV_STACK:
      fw_sky_put(b, sky, FW_CX, 112, 116, fw_slot("sky"));
      fw_add(b, fw_at(L, 1, t, FW_CX, 262, fw_emfit(L.font2, t, 83, 300), FC_TIME, fw_slot("temp")));
      fw_add(b, fw_at(L, 0, name, FW_CX, 306, fw_emfit(L.font, name, 25, 320), FC_DIM, fw_slot("cond")));
      break;
    case WV_SCENE: {
      const uint32_t key = fw_fnv(fw_slot("scene"), sky);
      if (!fw_have(b, key)) fw_put(b, fw_sky_scene(key, fw_slot("scene"), sky));
      const float te = fw_emfit(L.font2, t, 106, 260), tc = fw_cap(L.font2, te);
      fw_add(b, fw_text(1, t, 66, 350, te, FC_TIME, fw_slot("temp")));
      fw_add(b, fw_text(0, name, 68, 350 - tc - 18, fw_emfit(L.font, name, 25, 300), FC_TIME, fw_slot("cond")));
      break;
    }
    case WV_PRECIP: {
      fw_wx_top(b, sky, 96, 64, 44);
      const float xs[4] = {116, 206, 296, 386};
      const FwC c = fw_wet(sky);
      for (int k = 0; k < 4; k++) {
        const int n = (w.p[k] + 10) / 20;
        FwG *g = fw_dots_new(b, fw_fnv(fw_fnv(fw_fnv(fw_slot("pcol", k), n), sky), 77), fw_slot("pcol", k), 6);
        if (g) {
          if (!n) fw_dot(g, xs[k] + 0.5f, 292.5f, 5, 1, 0.35f, FC_DIM);
          for (int j = 0; j < n; j++) {
            FwT *d = fw_dot(g, xs[k] + 0.5f, 292.5f - j * 15, 6, 1.2f, 0.95f, c, FK_BOB);
            if (d) d->o = 1.5f, d->lag = j * 0.9f + k;
          }
          fw_put(b, g);
        }
        snprintf(u[k], sizeof u[k], "%d%%", w.p[k]), fw_hh(hl[k], sizeof hl[k], k + 1, false);
        fw_add(b, fw_at(L, 1, u[k], xs[k], 292 - (n ? n : 1) * 15 - 8, 18, c, fw_slot("pp", k)));
        fw_add(b, fw_at(L, 1, hl[k], xs[k], 334, 18, FC_DIM, fw_slot("ph", k), 0.9f));
      }
      break;
    }
    case WV_CURVE: {
      fw_wx_top(b, sky, 94, 60, 42);
      int ts[5] = {w.now, w.t[0], w.t[1], w.t[2], w.t[3]}, lo = 99, hi = -99;
      for (int k = 0; k < 5; k++) lo = ts[k] < lo ? ts[k] : lo, hi = ts[k] > hi ? ts[k] : hi;
      lo--, hi++;
      float px[5], py[5];
      for (int k = 0; k < 5; k++) px[k] = 96 + 310 * k / 4.0f, py[k] = 286 - (ts[k] - lo) / (float)(hi - lo) * 76;
      FwG *g = fw_dots_new(b, fw_fnv(fw_slot("tline"), sky), fw_slot("tline"), 64);
      if (g) {
        for (int k = 0; k < 4; k++) {
          const int n = (int)(fw_hypot(px[k + 1] - px[k], py[k + 1] - py[k]) / 8 + 0.5f);
          for (int i = 1; i < n; i++) fw_dot(g, px[k] + (px[k + 1] - px[k]) * i / n, py[k] + (py[k + 1] - py[k]) * i / n, 3, 1, 0.55f, FC_TEMP);
        }
        fw_put(b, g);
      }
      for (int k = 0; k < 5; k++) {
        FwG *p = fw_dots_new(b, fw_fnv(fw_fnv(fw_slot("tpt", k), (uint32_t)lroundf(py[k])), sky), fw_slot("tpt", k), 1);
        if (p) fw_dot(p, px[k], py[k], 5, 1.2f, 1, k ? FC_TIME : FC_AMBER, k ? FK_STATIC : FK_GLOW), fw_put(b, p);
        snprintf(hl[k], sizeof hl[k], "%d°", ts[k]);
        fw_add(b, fw_at(L, 1, hl[k], px[k], py[k] - 13, 19.5f, FC_TIME, fw_slot("tl", k)));
        if (k) fw_hh(u[k - 1], sizeof u[k - 1], k, false), fw_add(b, fw_at(L, 1, u[k - 1], px[k], 336, 17, FC_DIM, fw_slot("th", k), 0.9f));
        else fw_add(b, fw_at(L, 0, now_w, px[k], 336, 17, FC_DIM, fw_slot("th", k), 0.9f));
      }
      break;
    }
    case WV_HOURS: {
      const float xs[5] = {98, 204, 282, 360, 438};
      for (int k = 0; k < 5; k++) {
        const bool now = !k;
        fw_sky_put(b, now ? sky : w.hs[k - 1], xs[k], 190, now ? 74 : 40, now ? fw_slot("sky") : fw_slot("hsky", k));
        if (now) fw_add(b, fw_at(L, 0, now_w, xs[k], 122, 21, FC_TIME, fw_slot("hl", k)));
        else fw_hh(u[k - 1], sizeof u[k - 1], k, false), fw_add(b, fw_at(L, 1, u[k - 1], xs[k], 122, 18, FC_DIM, fw_slot("hl", k)));
        snprintf(hl[k], sizeof hl[k], "%d°", now ? w.now : w.t[k - 1]);
        fw_add(b, fw_at(L, 1, hl[k], xs[k], 288, now ? 50 : 30, FC_TIME, now ? fw_slot("temp") : fw_slot("ht", k)));
      }
      FwG *g = fw_dots_new(b, fw_slot("hsep"), fw_slot("hsep"), 24);
      if (g) {
        for (float y = 116; y <= 292; y += 9) fw_dot(g, 152.5f, y + 0.5f, 3, 1, 0.3f, FC_DIM);
        fw_put(b, g);
      }
      break;
    }
    case WV_SAY: {
      fw_wx_top(b, sky, 112, 72, 58);
      fw_hh(hl[0], sizeof hl[0], w.at, true);
      if (strstr(wsay, "%s")) snprintf(say, sizeof say, wsay, hl[0]);
      else strlcpy(say, wsay, sizeof say);
      static char lines[4][FW_LINE];
      float em;
      const int nl = fw_fit(L.font, say, 400, 90, 33, 19, lines, em);
      const float lh = fw_cap(L.font, em) * 1.6f, y0 = 248 - (nl - 1) * lh / 2 + fw_cap(L.font, em) / 2;
      for (int k = 0; k < nl && k < 2; k++) fw_add(b, fw_at(L, 0, lines[k], FW_CX, y0 + k * lh, em, FC_TIME, fw_slot("say", k)));
      fw_wn(b, feels, f, FW_CX, 322, 19.5f, FC_DIM, fw_slot("feels"), 1, 0.9f);
      break;
    }
    case WV_RANGE: {
      fw_wx_top(b, sky, 112, 72, 58);
      const float x0 = 96, x1 = 406, y = 262;
      FwG *g = fw_dots_new(b, fw_slot("bar"), fw_slot("bar"), 48);
      if (g) {
        for (float x = x0; x <= x1; x += 8) {
          const float k = (x - x0) / (x1 - x0);
          const FwC c = {(uint8_t)(FC_BLUE.r + (FC_AMBER.r - FC_BLUE.r) * k), (uint8_t)(FC_BLUE.g + (FC_AMBER.g - FC_BLUE.g) * k),
                         (uint8_t)(FC_BLUE.b + (FC_AMBER.b - FC_BLUE.b) * k)};
          fw_dot(g, x + 0.5f, y + 0.5f, 4, 1, 0.7f, c);
        }
        fw_put(b, g);
      }
      const float mx = x0 + (x1 - x0) * fw_c01((w.now - w.lo) / (float)(w.hi - w.lo));
      FwG *m = fw_dots_new(b, fw_fnv(fw_slot("mark"), (uint32_t)lroundf(mx)), fw_slot("mark"), 1);
      if (m) fw_dot(m, mx, y + 0.5f, 7, 1.4f, 1, FC_TIME, FK_GLOW), fw_put(b, m);
      snprintf(u[0], sizeof u[0], "%d°", w.lo), snprintf(u[1], sizeof u[1], "%d°", w.hi);
      fw_wn(b, TR(FL_FLOW, "min", "мин"), u[0], x0 - 4, y + 36, 18, FC_DIM, fw_slot("lo"), 0);
      fw_wn(b, TR(FL_FLOW, "max", "макс"), u[1], x1 + 4, y + 36, 18, FC_DIM, fw_slot("hi"), 2);
      break;
    }
    case WV_WIND: {
      const float cx = 150, cy = 205, th = (w.dir * 45 + 90) * HALO_PI / 180, ux = fw_cos(th), uy = fw_sin(th);
      // the arrow points where it blows (from the north — down): its shaft's dots run along it, its head sways
      FwG *s = fw_dots_new(b, fw_fnv(fw_fnv(fw_slot("shaft"), w.dir), w.wind), fw_slot("shaft"), 20);
      if (s) {
        for (float d = 0; d < 128; d += 8) {
          FwT *p = fw_dot(s, cx - ux * 64, cy - uy * 64, 4, 1.1f, 0.95f, FC_WWIND, FK_FLOW);
          if (p) p->cx = cx - ux * 64, p->cy = cy - uy * 64, p->o = ux, p->dep = uy, p->d = 128, p->s1 = 26 + w.wind * 3, p->lag = d;
        }
        fw_put(b, s);
      }
      FwG *hd = fw_dots_new(b, fw_fnv(fw_slot("head"), w.dir), fw_slot("head"), 12);
      if (hd) {
        const float tx = cx + ux * 66, ty = cy + uy * 66;
        for (int sgn = -1; sgn <= 1; sgn += 2)
          for (int m = 1; m <= 4; m++) {
            const float a = th + HALO_PI + sgn * 0.62f;
            FwT *p = fw_dot(hd, tx + fw_cos(a) * m * 9, ty + fw_sin(a) * m * 9, 4, 1.1f, 1, FC_WWIND, FK_WOB);
            if (p) p->cx = cx, p->cy = cy;
          }
        FwT *p = fw_dot(hd, tx, ty, 4, 1.25f, 1, FC_WWIND, FK_WOB);
        if (p) p->cx = cx, p->cy = cy;
        fw_put(b, hd);
      }
      snprintf(u[0], sizeof u[0], "%d", w.wind);
      const float se = 89, sw = fw_width(L.font2, u[0], se);
      fw_add(b, fw_text(1, u[0], 270, 196, se, FC_TIME, fw_slot("temp")));
      fw_add(b, fw_text(0, TR(FL_FLOW, "m/s", "м/с"), 270 + sw + 10, 196, 25, FC_DIM, fw_slot("unit")));
      fw_sky_put(b, sky, 284, 244, 30, fw_slot("sky"));
      const float te = 25, tw = fw_width(L.font2, t, te), tc = fw_cap(L.font2, te);
      fw_add(b, fw_text(1, t, 310, 244 + tc / 2, te, FC_TIME, fw_slot("cond")));
      snprintf(say, sizeof say, "· %s", TR(FL_FLOW, FW_DIRS[w.dir], FW_DIRS_RU[w.dir]));
      fw_add(b, fw_text(0, say, 310 + tw + 8, 244 + tc / 2, te, FC_TIME, fw_slot("dir")));
      snprintf(u[1], sizeof u[1], "%d", (w.wind * 29 + 10) / 20);
      fw_wn(b, TR(FL_FLOW, "gusts to", "порывы до"), u[1], 270, 292, 19.5f, FC_DIM, fw_slot("gust"), 0, 0.9f);
      break;
    }
    case WV_RADAR: {
      fw_wx_top(b, sky, 90, 56, 40);
      fw_hh(hl[0], sizeof hl[0], w.at, true);
      if (strstr(wsay, "%s")) snprintf(say, sizeof say, wsay, hl[0]);
      else strlcpy(say, wsay, sizeof say);
      fw_add(b, fw_at(L, 0, say, FW_CX, 160, fw_emfit(L.font, say, 21, 400), FC_DIM, fw_slot("say")));
      const FwC c = fw_wet(sky);
      const float x0 = 74, x1 = 428;
      uint32_t seed = 7 + sky;
      for (int q = 0; q < 16; q++) {
        seed = seed * 1664525u + 1013904223u;
        const int k = q / 4 < 3 ? q / 4 : 3, k2 = k + 1 < 3 ? k + 1 : 3;
        const float fr = (q % 4) / 4.0f, p = (w.p[k] + (w.p[k2] - w.p[k]) * fr) / 100;
        const float it = p > 0 ? fw_c01(p * (0.75f + 0.5f * ((seed >> 8) * (1.0f / 16777216.0f)))) : 0;
        const int hgt = (int)(it * 7 + 0.5f);
        const float x = halo_floor(x0 + (x1 - x0) * q / 15) + 0.5f;
        FwG *g = fw_dots_new(b, fw_fnv(fw_fnv(fw_slot("rb", q), hgt), sky), fw_slot("rb", q), 8);
        if (!g) continue;
        if (!hgt) fw_dot(g, x, 290.5f, 3, 1, 0.3f, FC_DIM);
        for (int j = 0; j < hgt; j++) {
          FwT *d = fw_dot(g, x, 290.5f - j * 9, 4, 1.1f, 0.5f + 0.5f * it, c, FK_BOB);
          if (d) d->o = 1, d->lag = q * 0.4f + j;
        }
        fw_put(b, g);
      }
      fw_add(b, fw_text(0, now_w, x0 - 6, 324, 17, FC_DIM, fw_slot("rl", 0), 0.9f));
      fw_hh(u[0], sizeof u[0], 2, true), fw_hh(u[1], sizeof u[1], 4, true);
      fw_add(b, fw_at(L, 1, u[0], x0 + (x1 - x0) * 8 / 15, 324, 17, FC_DIM, fw_slot("rl", 1), 0.9f));
      fw_add(b, fw_text(1, u[1], x1 + 6 - fw_width(L.font2, u[1], 17), 324, 17, FC_DIM, fw_slot("rl", 2), 0.9f));
      break;
    }
  }
}

// ---------- The panel (30 Nov 2026, the stand watch206-dotshade.html — the user kept 1 and 6 and asked for five more in
// their spirit): quick settings out of dots. Ours (the studio's Shade for this board, 1 to 1: Wear OS 6's brightness with
// "−" and "+", six pills that turn square when on, the chip), the LED board, a green terminal, a VFD, an equaliser,
// ours with the board's LEDs, buttons with a lamp. What they do is the Shade's: the brightness (Display's, else the
// awake level), the volume and Mute (volume.h, when the firmware has it), Always On, Screen off, Lock, Wi-Fi "sync now"
// (power.h fw_hw_power). A button on moves: Wi-Fi's waves, Always On's hands, the power ring's light, the sun's rays ----------
enum : uint8_t { PL_OURS, PL_BOARD, PL_TERM, PL_VFD, PL_EQ, PL_HYBRID, PL_IND, PL_N };
static const char *const FW_PL_NAMES[PL_N] = {"ours", "board", "terminal", "vfd", "eq", "hybrid", "ind"};
enum : uint8_t { FP_WIFI, FP_MUTE, FP_AOD, FP_OFF, FP_LOCK, FP_VOL, FP_N };  // (shade_watch.h SI_*: the same order)
static const uint32_t FP_ICON[FP_N] = {0xf1eb, 0xf6a9, 0xf017, 0xf011, 0xf023, 0xf028};
static const char *const FP_NAME[FP_N] = {"Wi-Fi", "Mute", "Always On", "Screen", "Lock", "Volume"};
static const char *const FP_NAME_RU[FP_N] = {"Wi-Fi", "Без звука", "Всегда вкл", "Экран", "Замок", "Звук"};
static const FwC FC_PACC = {168, 199, 250}, FC_PDIM = {120, 128, 142}, FC_PINK = {236, 238, 244}, FC_PWHITE = {255, 255, 255},
                 FC_LED = {255, 176, 60}, FC_LGRN = {120, 236, 120}, FC_LRED = {255, 90, 70}, FC_LYEL = {255, 210, 80},
                 FC_PHOS = {110, 255, 140}, FC_VFD = {120, 240, 255}, FC_PBAT = {150, 226, 120};
// what the finger may take (built with the panel): a button, a "−"/"+", a slider along x or y (its ends, a0 → a1)
enum : uint8_t { PH_BTN = 1, PH_STEP, PH_SLIDE };
struct FwHit { float x0, y0, x1, y1, a0, a1; uint8_t kind, id, n; int8_t d; bool y; };  // id: a button, or 0 bright 1 vol
static FwHit fw_hits[24];
static int fw_nhit;
static bool fw_hit_on;  // (the panel being built for the screen, not looking ahead: its hits are kept)
static void fw_hit(uint8_t kind, uint8_t id, float x0, float y0, float x1, float y1, int8_t d = 0, bool y = false, float a0 = 0, float a1 = 0, uint8_t n = 8) {
  if (!fw_hit_on || fw_nhit >= 24) return;
  fw_hits[fw_nhit++] = {x0, y0, x1, y1, a0, a1, kind, id, n, d, y};
}
// ---------- the watch's own: the brightness, the volume, the buttons' states and actions ----------
static bool fw_hw_aod();          // (power.h, HAS_FLOW)
static void fw_hw_power(int what);
#define FW_VOLH (HAS_MUSIC || HAS_RECORDER || HAS_SHADE || HAS_RADIO)  // (volume.h is in the firmware)
static float fw_pbri = -1, fw_pvol = 0.6f;
static bool fw_pmute, fw_pvol_on;
static float fw_hw_bright() {
#if HAS_DISPLAY && defined(DP_FINE)
  return (dp_fine >= 0 ? dp_fine : (float)dp_value) / DP_STEPS;
#else
  if (fw_pbri < 0) {  // (from the awake level: the table's place)
    static const uint8_t LV[9] = {24, 34, 48, 66, 90, 118, 150, 180, 255};
    fw_pbri = 1;
    for (int i = 0; i < 8; i++)
      if (pw_awake_level <= LV[i + 1]) { fw_pbri = (i + (pw_awake_level - LV[i]) / (float)(LV[i + 1] - LV[i])) / 8; break; }
  }
  return fw_c01(fw_pbri);
#endif
}
static void fw_hw_bright_set(float v) {
  v = fw_c01(v);
#if HAS_DISPLAY && defined(DP_FINE)
  dp_set_fine(v * DP_STEPS);
#else
  static const uint8_t LV[9] = {24, 34, 48, 66, 90, 118, 150, 180, 255};
  const float s = v * 8;
  const int i = s >= 8 ? 7 : (int)s;
  pw_awake_level = (int)(LV[i] + (LV[i + 1] - LV[i]) * (s - i) + 0.5f), fw_pbri = v;
#endif
}
static float fw_hw_vol() {
#if FW_VOLH
  return vol_level / 10.0f;
#else
  return fw_pmute ? 0 : fw_pvol;
#endif
}
static void fw_hw_vol_set(float v) {
#if FW_VOLH
  vol_set((int)(fw_c01(v) * 10 + 0.5f));
#else
  fw_pvol = fw_c01(v), fw_pmute = fw_pvol == 0;
#endif
}
static bool fw_pb_on(int id) {
  switch (id) {
    case FP_WIFI: return FN_WIFI;
    case FP_MUTE: return fw_hw_vol() <= 0.001f;
    case FP_AOD: return fw_hw_aod();
    case FP_VOL: return fw_pvol_on;
    default: return false;
  }
}
// ---------- dots of the panel: a rounded box's grid (each dot on a pixel's middle), a pixel icon (pixelfonts.h) ----------
static void fw_pbox(FwG *g, float x, float y, float w, float h, float r, float q, FwC c, float a, bool edge) {
  r = fminf(r, fminf(w, h) / 2);
  // whole cells, centred in the box (a box a cell's part wider got a thin column, or notches at its rounded corners)
  const int nx = (int)(w / q + 0.01f), ny = (int)(h / q + 0.01f);
  const float X0 = (float)halo_floor(x + (w - nx * q) / 2) + q / 2, Y0 = (float)halo_floor(y + (h - ny * q) / 2) + q / 2;
  for (int iy = 0; iy < ny; iy++)
    for (int ix = 0; ix < nx; ix++) {
      const float px = X0 + ix * q, py = Y0 + iy * q;
      const float d = fw_sd_rrect(px, py, x, y, w, h, r);
      if (d > -q * 0.3f || (edge && d < -q * 1.25f)) continue;
      FwT *t = fw_dot(g, px, py, q, 1, a, c);
      if (t) t->pl = 1;  // (a box: no glow — thousands of glowing dots took 60 ms a frame)
    }
}
static int fw_pbox_n(float w, float h, float q) { return (int)((w / q + 2) * (h / q + 2)); }
// anim: 0 none, 1 Wi-Fi's waves, 2 the volume's, 3 Always On's hands, 4 the power ring's light, 5 the sun's rays
static void fw_picon(FwG *g, uint32_t code, float cx, float cy, float q, FwC c, float a, int anim) {
  const PxIcon *ic = px_icon(code);
  if (!ic || !g) return;
  const float X0 = (float)halo_floor(cx - ic->w * q / 2 + 0.5f), Y0 = (float)halo_floor(cy - ic->h * q / 2 + 0.5f);
  const int8_t *d = PX_ICON_D + 2 * ic->ofs;
  for (int k = 0; k < ic->n; k++) {
    const int i = (d[2 * k] - 1) / 2, j = ic->h - (d[2 * k + 1] + 1) / 2;
    const float x = X0 + (i + 0.5f) * q, y = Y0 + (j + 0.5f) * q;
    FwT *t = fw_dot(g, x, y, q, 1, a, c);
    if (!t || !anim) continue;
    if (anim == 1 || anim == 2) {  // (a wave out from the speaker or the Wi-Fi's foot)
      const float ox = anim == 1 ? 5 : 3, oy = anim == 1 ? 8.5f : 4;
      t->kind = FK_WAVEA, t->lag = fw_hypot(i - ox, j - oy) * 0.9f;
    } else if (anim == 3 && ((i == 5 && j < 5) || (j == 5 && i > 5))) {  // (the hands turn, clockwise)
      const float ox = X0 + 5.5f * q, oy = Y0 + 5.5f * q;
      t->kind = FK_SPIN, t->cx = ox, t->cy = oy, t->d = fw_hypot(x - ox, y - oy), t->o = atan2f(y - oy, x - ox), t->s1 = i > 5 ? -0.4f : -2.2f, t->s2 = 1;
    } else if (anim == 4) t->kind = FK_CHASE, t->o = atan2f(j - 5.0f, i - 5.0f);
    else if (anim == 5 && fw_hypot(i - 5.0f, j - 5.0f) > 3.5f) t->kind = FK_TWINK, t->lag = atan2f(j - 5.0f, i - 5.0f) * 2;
  }
}
static int fw_picon_n(uint32_t code) { const PxIcon *ic = px_icon(code); return ic ? ic->n : 0; }
static int fw_pb_anim(int id) { return id == FP_WIFI ? 1 : id == FP_VOL ? 2 : id == FP_AOD ? 3 : id == FP_OFF ? 4 : 0; }
static uint32_t fw_pb_icon(int id, bool on) { return id == FP_LOCK && on ? 0xf3c1 : id == FP_MUTE || (id == FP_VOL && fw_pb_on(FP_MUTE)) ? 0xf6a9 : FP_ICON[id]; }
static uint32_t fw_pkey(const char *s, int a, int b2 = 0, int c = 0) { return fw_fnv(fw_fnv(fw_fnv(fw_slot(s, a), b2), c), 0x5a); }
// a button: off — its dim box, the icon light; on — the box in the accent, the icon white (and moving)
static void fw_pbutton(FwBuild &b, int id, float x, float y, float w, float h, float ron, float roff, FwC acc, FwC dim, float q, float qoff,
                       bool edge, float iq, FwC ink, float ia, int look) {
  const bool on = fw_pb_on(id);
  const uint32_t ic = fw_pb_icon(id, on);
  FwG *g = fw_dots_new(b, fw_pkey("pbtn", id, on * 2 + fw_pb_on(FP_MUTE), look + 16 * (int)x), fw_slot("pbtn", id),
                       fw_pbox_n(w, h, on ? q : qoff) + fw_picon_n(ic) + 2);
  if (g) {
    if (on) fw_pbox(g, x, y, w, h, ron, q, acc, look == PL_HYBRID ? 0.6f : 0.5f, false);
    else fw_pbox(g, x, y, w, h, roff, qoff, dim, look == PL_HYBRID ? 0.4f : 0.3f, edge);
    fw_picon(g, ic, x + w / 2, y + h / 2, iq, on ? FC_PWHITE : ink, on ? 1 : ia, on ? fw_pb_anim(id) : 0);
    fw_put(b, g);
  }
  fw_hit(PH_BTN, id, x, y, x + w, y + h);
}
// a row of n LED segments lit to the value (the last fifth red: top)
static void fw_pled(FwBuild &b, int id, float x0, float x1, float y, float h, int n, FwC c, bool top, float qs) {
  const float sw = (x1 - x0) / n, v = id ? fw_hw_vol() : fw_hw_bright();
  const int lit = (int)(v * n + 0.5f);
  for (int k = 0; k < n; k++) {
    const bool on = k < lit;
    FwG *g = fw_dots_new(b, fw_pkey("pled", id * 64 + k, on, (int)x0 + 1000 * (int)y), fw_slot("pled", id * 64 + k), fw_pbox_n(sw, h, qs));
    if (g) fw_pbox(g, x0 + k * sw + 3, y, sw - 6, h, 4, qs, top && k >= n * 0.8f ? FC_LRED : c, on ? 1 : 0.16f, false), fw_put(b, g);
  }
  fw_hit(PH_SLIDE, id, x0, y - 10, x1, y + h + 10, 0, false, x0, x1, (uint8_t)n);
}
static void fw_ptext(FwBuild &b, uint8_t font, const char *s, float x, float y, float em, FwC c, uint32_t slot, float a = 1, int align = 0) {
  const FaceLayer &L = *b.L;
  const float w = fw_width(fw_font(L, font), s, em);
  fw_add(b, fw_text(font, s, align == 1 ? x - w / 2 : align == 2 ? x - w : x, y, em, c, slot, a));
}
// the status chip (ours: at the bottom — the battery, its percent, Wi-Fi)
static void fw_pchip(FwBuild &b, float cy) {
  const FaceLayer &L = *b.L;
  const float tw = fw_width(L.font2, fw_pct, 18), w = 26 + 14 + tw + 12 + (FN_WIFI ? 22 : 0) + 26, x = FW_CX - w / 2;
  FwG *g = fw_dots_new(b, fw_pkey("pchip", (int)cy, (int)w), fw_slot("pchip"), fw_pbox_n(w, 30, 5) + 60);
  if (g) {
    fw_pbox(g, x, cy - 15, w, 30, 15, 5, FC_PDIM, 0.22f, true);
    fw_picon(g, 0xf240, x + 26, cy, 3, FC_PBAT, 0.95f, 0);
    if (FN_WIFI) fw_picon(g, 0x100001, x + w - 30, cy, 3, FC_PINK, 0.9f, 0);
    fw_put(b, g);
  }
  fw_add(b, fw_text(1, fw_pct, x + 42, cy + fw_cap(L.font2, 18) / 2, 18, FC_PINK, fw_slot("pchipT"), 0.9f));
}
static void fw_panel(FwBuild &b, int look) {
  const FaceLayer &L = *b.L;
  fw_hit_on = !b.dry;
  if (fw_hit_on) fw_nhit = 0;
  const float bri = fw_hw_bright(), vol = fw_hw_vol();
  static char pct[4][8];
  switch (look) {
    default: {  // Ours: Wear OS 6's brightness — "−", eight steps, "+" in a pill; six pills; the chip
      const float x = 22, y = 34, w = 458, h = 84, cy = y + h / 2, sx = x + 70, sw = w - 140, gap = 4, segw = (sw - gap * 7) / 8;
      FwG *g = fw_dots_new(b, fw_pkey("pseg", 0), fw_slot("psegbox"), fw_pbox_n(w, h, 8) + 30);
      if (g) {
        fw_pbox(g, x, y, w, h, h / 2, 8, FC_PDIM, 0.26f, false);
        fw_picon(g, 0xf068, x + 36, cy, 4, FC_PINK, 0.9f, 0), fw_picon(g, 0xf067, x + w - 36, cy, 4, FC_PINK, 0.9f, 0);
        fw_put(b, g);
      }
      const int lit = (int)(bri * 8 + 0.5f);
      for (int k = 0; k < 8; k++) {
        FwG *s = fw_dots_new(b, fw_pkey("pseg", 1 + k, k < lit), fw_slot("pseg", k), fw_pbox_n(segw, 16, 4));
        if (s) fw_pbox(s, sx + k * (segw + gap), cy - 8, segw, 16, 8, 4, k < lit ? FC_PACC : FC_PDIM, k < lit ? 1 : 0.35f, false), fw_put(b, s);
      }
      fw_hit(PH_STEP, 0, x, y, sx, y + h, -1), fw_hit(PH_STEP, 0, sx + sw, y, x + w, y + h, 1);
      fw_hit(PH_SLIDE, 0, sx, y - 8, sx + sw, y + h + 8, 0, false, sx, sx + sw, 8);
      for (int k = 0; k < FP_N; k++)
        fw_pbutton(b, k, 22 + (k % 3) * 156, 130 + (k / 3) * 110, 146, 100, 26, 50, FC_PACC, FC_PDIM, 6, 8, false, 3, FC_PINK, 0.85f, look);
      fw_pchip(b, 372);
      break;
    }
    case PL_BOARD: {  // the LED board: bars of segments, buttons of letters, a status line
      fw_ptext(b, 0, TR(FL_FLOW, "BRIGHTNESS", "ЯРКОСТЬ"), 44, 54, 19, FC_LED, fw_slot("pbl", 0), 0.85f);
      fw_pled(b, 0, 44, 458, 64, 34, 12, FC_LED, false, 5);
      fw_ptext(b, 0, TR(FL_FLOW, "VOLUME", "ГРОМКОСТЬ"), 44, 146, 19, FC_LGRN, fw_slot("pbl", 1), 0.85f);
      fw_pled(b, 1, 44, 458, 156, 34, 12, FC_LGRN, true, 5);
      const char *const NM[4] = {"WI-FI", TR(FL_FLOW, "MUTE", "ТИХО"), TR(FL_FLOW, "AOD", "ВСЕГДА"), TR(FL_FLOW, "LOCK", "ЗАМОК")};
      static const uint8_t ID[4] = {FP_WIFI, FP_MUTE, FP_AOD, FP_LOCK};
      for (int k = 0; k < 4; k++) {
        const float x = 44 + k * 106, y = 222, w = 96, h = 92;
        const bool on = fw_pb_on(ID[k]);
        FwG *g = fw_dots_new(b, fw_pkey("plb", k, on), fw_slot("plb", k), fw_pbox_n(w, h, 7));
        if (g) fw_pbox(g, x, y, w, h, 6, on ? 7 : 6, FC_LED, on ? 0.75f : 0.5f, !on), fw_put(b, g);
        fw_ptext(b, 0, NM[k], x + w / 2, y + h / 2 + 7, 19, on ? FC_PWHITE : FC_LED, fw_slot("plbt", k), 1, 1);
        fw_hit(PH_BTN, ID[k], x, y, x + w, y + h);
      }
      static char st[64];
      snprintf(st, sizeof st, TR(FL_FLOW, "BAT %s   %s   %s", "БАТ %s   %s   %s"), fw_pct, fw_temp, FN_WIFI ? "WI-FI" : "");
      fw_ptext(b, 0, st, FW_CX, 366, 17, FC_LED, fw_slot("pstat"), 0.6f, 1);
      break;
    }
    case PL_TERM: {  // a green terminal: words, bars of blocks, a cursor
      const char *const SL[2] = {TR(FL_FLOW, "BRIGHTNESS", "ЯРКОСТЬ"), TR(FL_FLOW, "VOLUME", "ГРОМКОСТЬ")};
      for (int s = 0; s < 2; s++) {
        const float y = 44 + s * 52, x0 = 214, x1 = 462, bw = (x1 - x0) / 14;
        fw_ptext(b, 0, SL[s], 40, y + 18, 19, FC_PHOS, fw_slot("ptl", s), 0.9f);
        const int lit = (int)((s ? vol : bri) * 14 + 0.5f);
        for (int k = 0; k < 14; k++) {
          FwG *g = fw_dots_new(b, fw_pkey("ptb", s * 32 + k, k < lit), fw_slot("ptb", s * 32 + k), fw_pbox_n(bw, 22, 4));
          if (g) fw_pbox(g, x0 + k * bw + 2, y, bw - 4, 22, 2, 4, FC_PHOS, k < lit ? 1 : 0.14f, false), fw_put(b, g);
        }
        fw_hit(PH_SLIDE, s, 30, y - 12, 470, y + 34, 0, false, x0, x1, 14);
      }
      const char *const NM[4] = {"WI-FI", TR(FL_FLOW, "MUTE", "БЕЗ ЗВУКА"), TR(FL_FLOW, "ALWAYS ON", "ВСЕГДА ВКЛ"), TR(FL_FLOW, "LOCK", "ЗАМОК")};
      static const uint8_t ID[4] = {FP_WIFI, FP_MUTE, FP_AOD, FP_LOCK};
      static char row[4][40];  // (Russian: two bytes a letter)
      for (int k = 0; k < 4; k++) {
        const float y = 156 + k * 48;
        const bool on = fw_pb_on(ID[k]);
        snprintf(row[k], sizeof row[k], "%s%s", on ? "> " : "  ", NM[k]);
        fw_ptext(b, 0, row[k], 40, y + 22, 20, FC_PHOS, fw_slot("ptr", k), on ? 1 : 0.45f);
        fw_ptext(b, 0, on ? TR(FL_FLOW, "ON", "ВКЛ") : TR(FL_FLOW, "OFF", "ВЫКЛ"), 462, y + 22, 20, FC_PHOS, fw_slot("ptv", k), on ? 1 : 0.45f, 2);
        fw_hit(PH_BTN, ID[k], 30, y, 472, y + 44);
      }
      FwG *c = fw_dots_new(b, fw_pkey("pcur", 0), fw_slot("pcur"), 30);
      if (c) {
        fw_pbox(c, 40, 352, 14, 20, 0, 4, FC_PHOS, 1, false);
        for (int i = 0; i < c->n; i++) c->t[i].bl = 1;  // (the cursor blinks)
        fw_put(b, c);
      }
      break;
    }
    case PL_VFD: {  // a vacuum fluorescent display: its unlit segments faintly there
      const char *const SL[2] = {TR(FL_FLOW, "BRIGHTNESS", "ЯРКОСТЬ"), TR(FL_FLOW, "VOLUME", "ГРОМКОСТЬ")};
      for (int s = 0; s < 2; s++) {
        const float cx = s ? 374 : 128, v = s ? vol : bri;
        snprintf(pct[s], sizeof pct[s], "%d", (int)(v * 100 + 0.5f));
        const float em = 116, gw = fw_width(L.font2, "188", em), nw = fw_width(L.font2, pct[s], em);
        fw_add(b, fw_text(1, "188", cx - gw / 2, 170, em, FC_VFD, fw_slot("pvg", s), 0.07f));
        fw_add(b, fw_text(1, pct[s], cx + gw / 2 - nw, 170, em, FC_VFD, fw_slot("pvn", s)));
        fw_ptext(b, 0, SL[s], cx, 206, 17, FC_VFD, fw_slot("pvl", s), 0.7f, 1);
        const int n = 20, lit = (int)(v * n + 0.5f);
        FwG *g = fw_dots_new(b, fw_pkey("pvb", s, lit), fw_slot("pvb", s), n);
        if (g) {
          for (int k = 0; k < n; k++) fw_dot(g, cx - 95 + k * 10 + 0.5f, 228.5f, 5, 1, k < lit ? 1 : 0.1f, FC_VFD);
          fw_put(b, g);
        }
        fw_hit(PH_SLIDE, s, cx - 116, 60, cx + 116, 240, 0, false, cx - 100, cx + 100, 50);
      }
      static const uint8_t ID[4] = {FP_WIFI, FP_MUTE, FP_AOD, FP_LOCK};
      for (int k = 0; k < 4; k++) {
        const float cx = 86 + k * 110;
        const bool on = fw_pb_on(ID[k]);
        const uint32_t ic = fw_pb_icon(ID[k], on);
        FwG *g = fw_dots_new(b, fw_pkey("pvi", k, on), fw_slot("pvi", k), fw_picon_n(ic) + 2);
        if (g) fw_picon(g, ic, cx, 310, 4, FC_VFD, on ? 1 : 0.12f, on ? fw_pb_anim(ID[k]) : 0), fw_put(b, g);
        fw_hit(PH_BTN, ID[k], cx - 50, 266, cx + 50, 356);
      }
      break;
    }
    case PL_EQ: {  // an equaliser: two standing LED columns, green to red; four LED buttons
      for (int s = 0; s < 2; s++) {
        const float x = s ? 170 : 64, y1 = 318, h = 20, gp = 4;
        const int lit = (int)((s ? vol : bri) * 12 + 0.5f);
        for (int k = 0; k < 12; k++) {
          const FwC c = k >= 10 ? FC_LRED : k >= 7 ? FC_LYEL : FC_LGRN;
          FwG *g = fw_dots_new(b, fw_pkey("peq", s * 32 + k, k < lit), fw_slot("peq", s * 32 + k), fw_pbox_n(84, h, 6));
          if (g) fw_pbox(g, x, y1 - (k + 1) * (h + gp), 84, h, 3, 6, c, k < lit ? 1 : 0.13f, false), fw_put(b, g);
        }
        FwG *i = fw_dots_new(b, fw_pkey("peqi", s, fw_pb_on(FP_MUTE)), fw_slot("peqi", s), 70);
        if (i) fw_picon(i, s ? fw_pb_icon(FP_VOL, false) : 0xf185, x + 42, 348, 3, FC_PINK, 0.9f, 0), fw_put(b, i);
        fw_hit(PH_SLIDE, s, x - 10, y1 - 12 * (h + gp) - 10, x + 94, y1 + 46, 0, true, y1, y1 - 12 * (h + gp), 12);
      }
      const char *const NM[4] = {"WI-FI", TR(FL_FLOW, "MUTE", "ТИХО"), TR(FL_FLOW, "AOD", "ВСЕГДА"), TR(FL_FLOW, "LOCK", "ЗАМОК")};
      static const uint8_t ID[4] = {FP_WIFI, FP_MUTE, FP_AOD, FP_LOCK};
      for (int k = 0; k < 4; k++) {
        const float x = k % 2 ? 392 : 290, y = k / 2 ? 186 : 40, w = 92, h = 130;
        const bool on = fw_pb_on(ID[k]);
        FwG *g = fw_dots_new(b, fw_pkey("peb", k, on), fw_slot("peb", k), fw_pbox_n(w, h, 7));
        if (g) fw_pbox(g, x, y, w, h, 6, on ? 7 : 6, FC_LGRN, on ? 0.7f : 0.45f, !on), fw_put(b, g);
        fw_ptext(b, 0, NM[k], x + w / 2, y + h / 2 + 7, 19, on ? FC_PWHITE : FC_LGRN, fw_slot("pebt", k), 1, 1);
        fw_hit(PH_BTN, ID[k], x, y, x + w, y + h);
      }
      break;
    }
    case PL_HYBRID: {  // ours' layout, the board's LEDs
      FwG *g = fw_dots_new(b, fw_pkey("phmp", 0), fw_slot("phmp"), 20);
      if (g) fw_picon(g, 0xf068, 46, 76, 4, FC_LED, 0.9f, 0), fw_picon(g, 0xf067, 456, 76, 4, FC_LED, 0.9f, 0), fw_put(b, g);
      fw_pled(b, 0, 80, 422, 58, 36, 12, FC_LED, false, 6);
      fw_hit(PH_STEP, 0, 18, 40, 80, 112, -1), fw_hit(PH_STEP, 0, 422, 40, 484, 112, 1);
      for (int k = 0; k < FP_N; k++)
        fw_pbutton(b, k, 22 + (k % 3) * 156, 130 + (k / 3) * 110, 146, 100, 22, 50, FC_LED, FC_LED, 6, 7, true, 3, FC_LED, 1, look);
      static char st[64];
      snprintf(st, sizeof st, TR(FL_FLOW, "BAT %s   %s   %s", "БАТ %s   %s   %s"), fw_pct, fw_temp, FN_WIFI ? "WI-FI" : "");
      fw_ptext(b, 0, st, FW_CX, 378, 17, FC_LED, fw_slot("pstat"), 0.6f, 1);
      break;
    }
    case PL_IND: {  // buttons with a lamp in the corner; sliders as rows of dots with a glowing thumb
      for (int s = 0; s < 2; s++) {
        const float y = s ? 98 : 46, x0 = 84, x1 = 458, v = s ? vol : bri;
        FwG *i = fw_dots_new(b, fw_pkey("pii", s, fw_pb_on(FP_MUTE)), fw_slot("pii", s), 70);
        if (i) fw_picon(i, s ? fw_pb_icon(FP_VOL, false) : 0xf185, 50, y, 3, FC_PINK, 0.9f, s ? 0 : 5), fw_put(b, i);
        const int lit = (int)(v * 60 + 0.5f);
        FwG *g = fw_dots_new(b, fw_pkey("pig", s, lit), fw_slot("pig", s), 32);
        if (g) {
          for (int k = 0; k < 30; k++) {
            const float u = k / 29.0f;
            fw_dot(g, x0 + (x1 - x0) * u, y, 5, 1, u <= v ? 1 : 0.2f, u <= v ? FC_PINK : FC_PDIM);
          }
          FwT *t = fw_dot(g, x0 + (x1 - x0) * v, y, 10, 1.2f, 1, FC_PWHITE, FK_GLOW);
          (void)t;
          fw_put(b, g);
        }
        fw_hit(PH_SLIDE, s, 30, y - 24, 472, y + 24, 0, false, x0, x1, 60);
      }
      for (int k = 0; k < FP_N; k++) {
        const float x = 22 + (k % 3) * 156, y = 140 + (k / 3) * 104, w = 146, h = 94;
        const bool on = fw_pb_on(k);
        const uint32_t ic = fw_pb_icon(k, on);
        FwG *g = fw_dots_new(b, fw_pkey("pib", k, on * 2 + fw_pb_on(FP_MUTE)), fw_slot("pbtn", k), fw_pbox_n(w, h, 6) + fw_picon_n(ic) + 4);
        if (g) {
          fw_pbox(g, x, y, w, h, 18, 6, FC_PDIM, 0.35f, true);
          fw_picon(g, ic, x + w / 2, y + 38, 3, FC_PINK, on ? 1 : 0.6f, on ? fw_pb_anim(k) : 0);
          fw_dot(g, x + w - 18, y + 16, 8, 1.1f, on ? 1 : 0.45f, on ? FC_LGRN : FC_LRED, on ? FK_GLOW : FK_STATIC);
          fw_put(b, g);
        }
        fw_ptext(b, 0, TR(FL_FLOW, FP_NAME[k], FP_NAME_RU[k]), x + w / 2, y + 82, 17, on ? FC_PINK : FC_PDIM, fw_slot("plbl", k), 1, 1);
        fw_hit(PH_BTN, k, x, y, x + w, y + h);
      }
      break;
    }
  }
  fw_hit_on = false;
}

struct FwL { float x, y, r, a; };  // (where a place is now: fw_live)
// ---------- The agent (30 Nov 2026, the stand watch206-agent.html v3 — the user's word: "сделай на базе этого примера
// прошивку, я сам затещу"): a finger held still ~0.55 s on the face — its digits shrink into a small clock and a soft
// light comes up from under the frame; while the finger is down the light breathes with the voice (the watch's own
// microphones: halo_mic_db — else a demo's soft envelope) and the words heard come up in the middle (a demo question:
// no speech to text on the watch); let go — the light slowly changes, it thinks; then quieter, and the answer comes up
// line by line, each word where it stands. Eight looks (AV_*), four ways the words come (AT_*). Soft on purpose (the
// stand's measurement: the jerk was snapping — a place's position from 26 px, a dot's light at landing): the light is a
// still lattice of dots at the frame whose brightness alone changes (FK_AGL — its field per column once a frame,
// fw_ag_frame), the voice an envelope (up ~0.3 s, down ~0.6 s), the phases blended over 1.4–1.6 s, the dots on a soft
// spring (FM_AGENT…) that ride a place from 1 px and ease into its light (fw_soft_kind) ----------
enum : uint8_t { AV_BELOW, AV_ABOVE, AV_SIDE, AV_RIM, AV_HORIZON, AV_RIBBON, AV_BREATH, AV_TIDE, AV_N };
static const char *const FW_AV_NAMES[AV_N] = {"below", "above", "side", "rim", "horizon", "ribbon", "breath", "tide"};
enum : uint8_t { AT_FADE, AT_RISE, AT_CURSOR, AT_COND, AT_N };
static const char *const FW_AT_NAMES[AT_N] = {"fade", "rise", "cursor", "condense"};
enum : uint8_t { AP_LISTEN, AP_THINK, AP_ANSWER };
static const FwC AG_PAL[AV_N][4] = {
    {{235, 250, 255}, {120, 215, 255}, {110, 130, 255}, {170, 100, 255}},  // below: from the frame white-blue to violet
    {{200, 120, 255}, {110, 140, 255}, {70, 215, 220}, {110, 255, 170}},   // above: violet at the frame, green below
    {{255, 246, 228}, {255, 190, 120}, {255, 120, 140}, {170, 90, 220}},   // side: warm
    {{90, 160, 255}, {170, 110, 255}, {255, 110, 180}, {255, 170, 90}},    // rim: round the frame, slowly
    {{200, 235, 255}, {110, 180, 255}, {60, 100, 220}, {40, 50, 140}},     // horizon: the air
    {{110, 225, 255}, {190, 120, 255}, {0, 0, 0}, {0, 0, 0}},              // ribbon: its two
    {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},                          // breath: the digits'
    {{30, 60, 190}, {45, 105, 222}, {60, 150, 255}, {190, 245, 255}}};     // tide: deep to its edge
// the demo's questions and answers (the stand's)
static const char *const FW_QA[5][2] = {
    {"What's the weather tomorrow?", "Tomorrow in London: +8°, cloudy. Rain after lunch — better take an umbrella."},
    {"How far did I walk today?", "8,420 steps, about 6 km. 1,580 to your goal — a short evening walk will do it."},
    {"When is my next meeting?", "Team meeting at 15:00, in 2 hours 10 minutes. It moved to Zoom."},
    {"Set a timer for 10 minutes", "Done: a 10-minute timer is running. I'll tell you when it ends."},
    {"What should I cook for dinner?", "Pasta with tomatoes and garlic: 20 minutes, all at home. Start a timer for it?"}};
// the same in Russian (lang.h: TR — the layer's language; a word at most 13 letters: fw_agw's 27 bytes)
static const char *const FW_QA_RU[5][2] = {
    {"Какая погода завтра?", "Завтра в Лондоне +8°, облачно. После обеда дождь — лучше взять зонт."},
    {"Сколько я прошёл сегодня?", "8420 шагов, около 6 км. До цели 1580 — хватит короткой вечерней прогулки."},
    {"Когда следующая встреча?", "Встреча команды в 15:00, через 2 часа 10 минут. Её перенесли в Zoom."},
    {"Таймер на 10 минут", "Готово: таймер на 10 минут запущен. Скажу, когда он закончится."},
    {"Что приготовить на ужин?", "Пасту с томатами и чесноком: 20 минут, всё есть дома. Запустить таймер?"}};
static inline const char *fw_qa(int qa, int s) { return TR(FL_FLOW, FW_QA[qa][s], FW_QA_RU[qa][s]); }
// where its name stands (the small clock before 30 Nov 2026), where the words go (each look its own): its middle and
// size; the answer's left, width (the pixel letters come out ~6 % wider than measured: a margin), first baseline; the
// question's baseline, middle, width, and how far its lines go (30 Nov 2026, the sizes: it wraps) — up to qlim (< qy:
// the light below; its last line stays at qy) or down to it (> qy: its first line at qy); the answer's lowest baseline
// (over the light, quiet then)
struct FwAgLook { float ccx, ccy, cem, x0, xw, y0, qy, qx, qw, qlim, abot; };
static const FwAgLook FW_AGL[AV_N] = {
    {FW_CX, 44, 36, 52, 372, 106, 214, FW_CX, 380, 92, 368},       // below
    {FW_CX, 372, 34, 52, 372, 128, 236, FW_CX, 380, 336, 336},     // above: the clock goes down
    {FW_CX + 70, 44, 34, 120, 316, 106, 214, 288, 344, 340, 368},  // side: the clock and the words to the right
    {FW_CX, 46, 36, 52, 372, 108, 220, FW_CX, 380, 330, 348},      // rim
    {FW_CX, 44, 36, 52, 372, 106, 200, FW_CX, 380, 92, 360},       // horizon
    {FW_CX, 44, 36, 52, 372, 106, 178, FW_CX, 380, 92, 368},       // ribbon
    {FW_CX, 44, 36, 52, 372, 106, 300, FW_CX, 380, 376, 368},      // breath
    {FW_CX, 44, 36, 52, 372, 106, 210, FW_CX, 380, 92, 360}};      // tide
#define FW_AG_EM 26.0f  // the words' size at 1× (X11 7×13 Bold: a pixel of 2 px, as the stand's 18 px capitals)
#define FW_AG_LH 33.0f
#define FW_AG_MAXL 7
// the words' sizes (30 Nov 2026, the user's word: bigger, in steps to pick in Live) — the question's
// and the answer's each its own (color2 + 1048576 × the question's + 8388608 × the answer's): × 1 … 2.5; the pixel
// letters' pitch by half pixels (2, 2.5, 3, 3.5, 4, 5 px for X11 7×13 Bold — the halves a little softer)
#define AZ_N 6
static const uint8_t FW_AGZ[AZ_N] = {100, 125, 150, 175, 200, 250};

// ---------- the glass (R114 corners): its outline's inset at a place along a side; more in the middle ----------
static float fw_curve(float v, float len) {
  const float R = 114;
  const float a = v < R ? R - v : v > len - R ? v - (len - R) : 0;
  return a > 0 ? R - halo_sqrt(fmaxf(0, R * R - a * a)) : 0;
}
static float fw_prof(float p) { return 0.18f + 0.82f * powf(fmaxf(0, fw_sin(HALO_PI * fw_c01(p))), 1.6f); }
static float fw_inside(float x, float y) {  // how far inside the outline (px; < 0 — outside)
  const float qx = fabsf(x - FW_CX) - (FW_W / 2 - 114), qy = fabsf(y - FW_CY) - (FW_H / 2 - 114);
  return 114 - fw_hypot(fmaxf(qx, 0), fmaxf(qy, 0)) - fminf(fmaxf(qx, qy), 0);
}
static void fw_rr_pt(float u, float d, float &x, float &y) {  // u (0..1, from the top's middle, clockwise) on the outline, d inside
  const float R = 114 - d, w = FW_W - 228, h = FW_H - 228, q = HALO_PI / 2 * R, total = 2 * w + 2 * h + 4 * q;
  float s = (u - (int)u) * total;
  if (s < w / 2) { x = FW_CX + s, y = d; return; } s -= w / 2;
  if (s < q) { const float a = -HALO_PI / 2 + s / R; x = FW_W - 114 + fw_cos(a) * R, y = 114 + fw_sin(a) * R; return; } s -= q;
  if (s < h) { x = FW_W - d, y = 114 + s; return; } s -= h;
  if (s < q) { const float a = s / R; x = FW_W - 114 + fw_cos(a) * R, y = FW_H - 114 + fw_sin(a) * R; return; } s -= q;
  if (s < w) { x = FW_W - 114 - s, y = FW_H - d; return; } s -= w;
  if (s < q) { const float a = HALO_PI / 2 + s / R; x = 114 + fw_cos(a) * R, y = FW_H - 114 + fw_sin(a) * R; return; } s -= q;
  if (s < h) { x = d, y = FW_H - 114 - s; return; } s -= h;
  if (s < q) { const float a = HALO_PI + s / R; x = 114 + fw_cos(a) * R, y = 114 + fw_sin(a) * R; return; } s -= q;
  x = 114 + s, y = d;
}
// the lattice of a look: each dot — where, how far from its frame (d), where along it (p; the rim — u), its column
template <typename F> static void fw_ag_each(int v, F put) {
  switch (v) {
    case AV_BELOW: case AV_ABOVE: case AV_HORIZON: case AV_TIDE: {
      const int rows = v == AV_HORIZON ? 26 : 22;
      for (int c = 0; c < 51; c++) {
        const float x = 22 + 9 * c, e = fw_curve(x, FW_W);
        for (int j = 0; j < rows; j++) {
          const float y = (float)(int)(v == AV_ABOVE ? e + 4 + j * 9 + 0.5f : FW_H - e - 4 - j * 9 + 0.5f);
          if (y > 6 && y < FW_H - 6) put(x, y, j * 9.0f, c / 50.0f, 0.0f, c);
        }
      }
      break;
    }
    case AV_SIDE:
      for (int c = 0; c < 42; c++) {
        const float y = 18 + 9 * c, e = fw_curve(y, FW_H);
        for (int j = 0; j < 18; j++) put((float)(int)(e + 4 + j * 9 + 0.5f), y, j * 9.0f, c / 41.0f, 0.0f, c);
      }
      break;
    case AV_RIM:
      for (int r = 0; r < 6; r++) {
        const float d = 4 + r * 8, R = 114 - d, total = 2 * (FW_W - 228) + 2 * (FW_H - 228) + 2 * HALO_PI * R;
        const int n = (int)(total / 8 + 0.5f);
        for (int k = 0; k < n; k++) {
          float x, y;
          fw_rr_pt(k / (float)n, d, x, y);
          put((float)(int)(x + 0.5f), (float)(int)(y + 0.5f), r * 8.0f, 0.0f, k / (float)n, 0);
        }
      }
      break;
    case AV_RIBBON:
      for (int c = 0; c < 52; c++)
        for (float y = 170; y <= 384; y += 9) {
          const float x = 20 + 9 * c;
          if (fw_inside(x, y) > 6) put(x, y, 0.0f, c / 51.0f, 0.0f, c);
        }
      break;
    default: break;
  }
}
static void fw_ag_lattice(FwBuild &b, int v) {
  const uint32_t key = fw_pkey("aglat", v);
  if (fw_have(b, key) || b.dry) return;
  int n = 0;
  fw_ag_each(v, [&](float, float, float, float, float, int) { n++; });
  if (!n) return;
  FwG *g = fw_group_new(key, fw_slot("aglat"), n + 4);
  if (!g) return;
  fw_ag_each(v, [&](float x, float y, float d, float p, float u, int c) {
    FwT *t = fw_place(g, n + 4, x, y, 3 * 0.42f, 0, AG_PAL[v][0], FK_AGL);
    if (t) t->d = d, t->s1 = p, t->lag = u, t->o = (float)c, t->pl = 1;  // (plain stamps: a thousand of them, no glow)
  });
  fw_put(b, g);
}

// ---------- its light, once a frame per column (two phases while they blend): the dots read it ----------
struct FwAgTab { uint8_t ph; float t, s1, s2, s3; float a[64], b[64], c[64]; };
static FwAgTab fw_agtab[2];
static int fw_agv;
static float fw_agb = 1, fw_aglv;  // (the blend of the phase before into this one; the level)
static void fw_ag_table(FwAgTab &T, int v, uint8_t ph, float lv, float t) {
  T.ph = ph, T.t = t;
  switch (v) {
    case AV_BELOW: case AV_ABOVE: case AV_SIDE: {
      const int n = v == AV_SIDE ? 42 : 51;
      const float base = ph == AP_LISTEN ? 30 + 110 * lv : ph == AP_THINK ? 62 * (0.88f + 0.12f * fw_sin(t * 1.1f)) : 14 + 10 * lv;
      for (int c = 0; c < n; c++) {
        const float p = c / (float)(n - 1), pr = fw_prof(p);
        const float wav = 1 + 0.12f * fw_sin(p * 7 + t * 0.5f) + 0.08f * fw_sin(p * 15 - t * 0.8f), h = fmaxf(2, base * (0.5f + 0.5f * pr) * wav);
        float amp = 0.3f + 0.7f * pr;
        if (ph == AP_THINK) {  // (a light wanders slowly along it)
          const float z = (p - 0.5f - 0.36f * fw_sin(t * 0.45f)) * (1 / 0.22f);
          amp *= 0.45f + 0.55f * expf(-z * z);
        }
        T.a[c] = 1 / h, T.b[c] = amp, T.c[c] = 1 / (1.7f * h);
      }
      break;
    }
    case AV_RIM: T.s1 = 1 / (ph == AP_LISTEN ? 8 + 30 * lv : ph == AP_THINK ? 15 : 6 + 5 * lv); break;
    case AV_HORIZON: {
      const float R0 = 900, lift = ph == AP_LISTEN ? 52 + 50 * lv : ph == AP_THINK ? 74 : 20 + 6 * lv;
      const float th = ph == AP_LISTEN ? 12 + 32 * lv : ph == AP_THINK ? 22 : 7;
      const float xs = ph == AP_THINK ? FW_CX + 150 * fw_sin(t * 0.22f) : FW_CX - 90, sk = ph == AP_THINK ? 0.9f : 0.35f;
      for (int c = 0; c < 51; c++) {
        const float x = 22 + 9 * c, dx = x - FW_CX, z = (x - xs) * (1 / 70.0f);
        T.a[c] = FW_H + R0 - halo_sqrt(R0 * R0 - dx * dx) - lift, T.b[c] = sk * expf(-z * z);
      }
      T.s1 = 1 / th, T.s2 = 1 / (th * 2.5f), T.s3 = 1 / (th * 1.6f);
      break;
    }
    case AV_RIBBON: {
      const float yc = ph == AP_ANSWER ? 370 : 276, A = ph == AP_LISTEN ? 6 + 46 * lv : ph == AP_THINK ? 16 : 3 + 5 * lv;
      const float sp = ph == AP_THINK ? 0.7f : 1;
      for (int c = 0; c < 52; c++) {
        const float x = 20 + 9 * c, p = c / 51.0f, env = 0.25f + 0.75f * powf(fmaxf(0, fw_sin(HALO_PI * p)), 1.2f);
        T.a[c] = yc + A * env * fw_sin(x * 0.017f - t * sp), T.b[c] = yc + A * 0.85f * env * fw_sin(x * 0.021f + t * 0.8f + 1.7f);
        T.c[c] = 0.35f + 0.65f * env;
      }
      T.s1 = 1 / (ph == AP_LISTEN ? 6 + 6 * lv : ph == AP_THINK ? 7 : 3.5f);
      break;
    }
    case AV_TIDE: {
      const float level = ph == AP_LISTEN ? 24 + 120 * lv : ph == AP_THINK ? 70 + 6 * fw_sin(t * 0.9f) : 13 + 8 * lv;
      for (int c = 0; c < 51; c++) {
        const float x = 22 + 9 * c, p = c / 50.0f;
        const float sf = fmaxf(1, level * (0.72f + 0.28f * fw_prof(p)) + (3 + 7 * lv) * fw_sin(x * 0.02f - t * 0.9f) + 3 * fw_sin(x * 0.045f + t * 0.6f));
        T.a[c] = sf, T.b[c] = 1 / (sf + 1);
      }
      break;
    }
    default: break;
  }
}
static inline void fw_pal4(const FwC *st, float u, FwC &o) {
  u = fw_c01(u) * 3;
  const int k = u >= 2 ? 2 : (int)u;
  const float f = u - k;
  o.r = (uint8_t)(st[k].r + (st[k + 1].r - st[k].r) * f), o.g = (uint8_t)(st[k].g + (st[k + 1].g - st[k].g) * f);
  o.b = (uint8_t)(st[k].b + (st[k + 1].b - st[k].b) * f);
}
static inline void fw_pal4c(const FwC *st, float u, FwC &o) {  // (round: the last back to the first)
  u = (u - (int)u) * 4;
  const int k = (int)u & 3, k2 = (k + 1) & 3;
  const float f = u - (int)u;
  o.r = (uint8_t)(st[k].r + (st[k2].r - st[k].r) * f), o.g = (uint8_t)(st[k].g + (st[k2].g - st[k].g) * f);
  o.b = (uint8_t)(st[k].b + (st[k2].b - st[k].b) * f);
}
static void fw_ag_eval(const FwAgTab &T, const FwT &t, float &I, FwC &col) {
  const int c = (int)t.o & 63;
  switch (fw_agv) {
    case AV_BELOW: case AV_ABOVE: case AV_SIDE: {
      const float x = t.d * T.a[c];
      if (x > 5) { I = 0, col = AG_PAL[fw_agv][3]; return; }  // (dark: e^-11 — no exp for most of the lattice)
      I = T.b[c] * expf(-x * halo_sqrt(x));
      fw_pal4(AG_PAL[fw_agv], t.d * T.c[c], col);
      return;
    }
    case AV_RIM: {
      const float x = t.d * T.s1, u = t.lag;
      if (x > 6) { I = 0, col = AG_PAL[AV_RIM][0]; return; }
      float wv;
      if (T.ph == AP_THINK) { const float q = 0.5f + 0.5f * fw_cos((u - T.t * 0.09f) * 2 * HALO_PI); wv = 0.25f + 0.75f * q * q; }
      else wv = 0.75f + 0.25f * fw_sin(u * 4 * HALO_PI - T.t * 0.35f);
      I = expf(-x * halo_sqrt(halo_sqrt(x))) * wv * (0.6f + 0.4f * (1 - t.by * (1 / FW_H)));
      fw_pal4c(AG_PAL[AV_RIM], u + T.t * 0.03f, col);
      return;
    }
    case AV_HORIZON: {
      const float da = T.a[c] - t.by;  // (above the planet's edge, px)
      if (da * T.s1 > 7) { I = 0, col = AG_PAL[AV_HORIZON][3]; return; }
      I = da >= 0 ? expf(-da * T.s1) : 0.07f + 0.93f * expf(da * (1 / 9.0f));
      const float sun = T.b[c] * expf(-fmaxf(0, da) * T.s3);
      fw_pal4(AG_PAL[AV_HORIZON], fmaxf(0, da) * T.s2, col);
      col.r = (uint8_t)(col.r + (255 - col.r) * sun), col.g = (uint8_t)(col.g + (196 - col.g) * sun), col.b = (uint8_t)(col.b + (140 - col.b) * sun);
      I = fminf(1, I * (0.9f + 0.5f * sun));
      return;
    }
    case AV_RIBBON: {
      const float z1 = (t.by - T.a[c]) * T.s1, z2 = (t.by - T.b[c]) * T.s1;
      if (fabsf(z1) > 3 && fabsf(z2) > 3) { I = 0, col = AG_PAL[AV_RIBBON][0]; return; }
      const float i1 = expf(-z1 * z1), i2 = expf(-z2 * z2);
      I = fminf(1, (i1 * 0.95f + i2 * 0.75f) * T.c[c]);
      const float k = fw_c01(0.5f + 0.5f * (i2 - i1) * 1.4f);
      col.r = (uint8_t)(110 + 80 * k), col.g = (uint8_t)(225 - 105 * k), col.b = 255;
      return;
    }
    case AV_TIDE: {
      const float dd = T.a[c] - t.d;  // (below the surface: > 0)
      if (dd < -30) { I = 0, col = AG_PAL[AV_TIDE][3]; return; }
      if (dd >= 0) { const float z = dd * (1 / 13.0f); I = 0.2f + 0.8f * expf(-z * z); fw_pal4(AG_PAL[AV_TIDE], 1 - dd * T.b[c], col); }
      else { const float z = dd * (1 / 10.0f); I = expf(-z * z); col = AG_PAL[AV_TIDE][3]; }
      return;
    }
    default: I = 0, col = t.c; return;
  }
}
static void fw_ag_light(const FwT &t, FwL &L) {  // (fw_live: a lattice dot — it stays; its light and color change)
  float I;
  FwC c;
  fw_ag_eval(fw_agtab[0], t, I, c);
  if (fw_agb < 1) {
    float I0;
    FwC c0;
    fw_ag_eval(fw_agtab[1], t, I0, c0);
    const float e = fw_agb;
    I = I0 + (I - I0) * e;
    c.r = (uint8_t)(c0.r + (c.r - c0.r) * e), c.g = (uint8_t)(c0.g + (c.g - c0.g) * e), c.b = (uint8_t)(c0.b + (c.b - c0.b) * e);
  }
  I = fw_c01(I);
  L.x = t.bx, L.y = t.by, L.r = t.r * (0.85f + 0.6f * I), L.a = I;
  const_cast<FwT &>(t).c = c;  // (the dot's color eases to its place's: the frame's pass reads it)
}

// ---------- the microphones (Halo's halo_mic_*: I2C on and off — in a task, not in a frame) ----------
#ifndef __EMSCRIPTEN__
static volatile bool fw_agmic_want, fw_agmic_on, fw_agmic_busy, fw_agmic_fail;
static void fw_ag_mic_sync() {
  if (fw_agmic_busy || fw_agmic_want == fw_agmic_on || (fw_agmic_want && fw_agmic_fail)) return;
  fw_agmic_busy = true;
  xTaskCreatePinnedToCore(
      [](void *) {
        while (fw_agmic_want != fw_agmic_on) {
          if (fw_agmic_want) {
            if (halo_mic_begin(16000) > 0) fw_agmic_on = true;
            else { fw_agmic_fail = true; break; }  // (no microphones — or no room: the demo's voice)
          } else halo_mic_end(), fw_agmic_on = false;
        }
        fw_agmic_busy = false;
        vTaskDelete(nullptr);
      },
      "flow_mic", 3072, nullptr, 2, nullptr, 0);
}
static float fw_ag_db() { return fw_agmic_on ? halo_mic_db() : -90; }
#else
static bool fw_agmic_want, fw_agmic_on, fw_agmic_fail = true;
static void fw_ag_mic_sync() {}
static float fw_ag_db() { return -90; }
#endif

// ---------- the words: the demo's question and answer, split; how many are shown ----------
static char fw_agw[2][40][28];  // (0 — the question's words, 1 — the answer's)
static int fw_agn[2], fw_agqa = -1;
static void fw_ag_split(int qa) {
  const int key = qa + (lang_ru(FL_FLOW) ? 100 : 0);  // (the language too: the editor's page may change it)
  if (key == fw_agqa) return;
  fw_agqa = key;
  for (int s = 0; s < 2; s++) {
    const char *p = fw_qa(qa, s);
    int n = 0;
    while (*p && n < 40) {
      while (*p == ' ') p++;
      int k = 0;
      while (*p && *p != ' ' && k < 27) fw_agw[s][n][k++] = *p++;
      while (k && ((uint8_t)*p & 0xC0) == 0x80) k--, p--;  // (a cut never halves a letter: UTF-8)
      while (*p && *p != ' ') p++;  // (a word longer than 27 bytes: cut)
      if (k) fw_agw[s][n][k] = 0, n++;
    }
    fw_agn[s] = n;
  }
}
// The agent's picture: the light (not "breath"), its name where the small clock was (or the face's own clock, breathing),
// the question's words, the answer's lines (the last ones that fit), the cursor
static void fw_agent(FwBuild &b) {
  FwRun &M = *b.M;
  const FaceLayer &L = *b.L;
  const int v = M.av % AV_N;
  const FwAgLook &G = FW_AGL[v];
  fw_ag_split(M.aqa % 5);
  if (v != AV_BREATH) fw_ag_lattice(b, v);
  if (v == AV_BREATH && M.aph == AP_LISTEN) {  // (the face's clock, a little higher, its digits breathing)
    fw_kind_next = FK_BREATH;
    if (M.face == 0) fw_clock(b, FW_CX, -1, FW_CY - 28, 112, 0);
    else if (M.face == 1) fw_clock(b, FW_CX, -1, FW_CY - 42, 158, 0);
    else fw_clock(b, FW_CX, -1, FW_CY - 34, 124, 0, 3);
    fw_kind_next = 0;
  } else {  // (its name, not the small clock — 30 Nov 2026, the user's word: the clock's size, its middle where the clock's was)
    fw_kind_next = v == AV_BREATH && M.aph == AP_THINK ? FK_SHIM : 0;
    fw_add(b, fw_at(L, 0, "PopkaWatch", G.ccx, G.ccy + fw_cap(fw_font(L, 0), G.cem) / 2, G.cem, FC_TIME, fw_slot("aname")));
    fw_kind_next = 0;
  }
  const HaloFont *f = fw_font(L, 0);
  // the words' size (FW_AGZ): the em (the vector letters), the pitch (the pixel ones — by half pixels), how many times
  // 1×'s, a line's step, a space; the dots per pixel of width against 1×'s (the pixel letters: as many a letter, further
  // apart; the vector ones: sampled on a grid by their size)
  struct Z { float em, hp, k, lh, sp, dk; };
  auto size = [&](int z) {
    const float s = FW_AGZ[z % AZ_N] / 100.0f;
    Z r;
    r.em = FW_AG_EM * s, r.hp = 0, r.k = s;
    if (fw_px.f) {
      const float p1 = (float)fw_tpitch(f, FW_AG_EM);
      r.hp = (float)(int)(p1 * s * 2 + 0.5f) * 0.5f, r.k = r.hp / p1, r.dk = 1 / r.k;
    } else {
      const float st = fw_step(r.em), s1 = fw_step(FW_AG_EM);
      r.dk = s * (s1 / st) * (s1 / st);
    }
    r.lh = FW_AG_LH * r.k, r.sp = fw_width_hp(f, " ", r.em, r.hp);
    return r;
  };
  const float cap1 = fw_cap(f, FW_AG_EM);  // (the capitals' height at 1×: a bigger size keeps their top where it was)
  auto wd = [&](const Z &z, const char *w) { return fw_width_hp(f, w, z.em, z.hp); };
  auto put = [&](const Z &z, const char *w, float x, float y, FwC col, uint32_t slot, float a) {  // (not "word": Arduino.h's macro)
    FwItem it = fw_text(0, w, x, y, z.em, col, slot, a);
    it.hp = z.hp;
    fw_add(b, it);
  };
  static float wx[40], lw[40];
  static uint8_t wl[40];
  // the question: its words so far in lines, each centred; the last lines that fit — up from qy (the light below: its
  // last line stays there) or down from it
  if (M.anq > 0) {
    const Z z = size(M.aqz);
    const int n = M.anq < fw_agn[0] ? M.anq : fw_agn[0];
    int line = 0;
    float x = 0;
    for (int i = 0; i < n; i++) {
      const float w = wd(z, fw_agw[0][i]);
      if (x > 0 && x + z.sp + w > G.qw) lw[line++] = x, x = 0;
      wx[i] = x > 0 ? x + z.sp : 0, wl[i] = (uint8_t)line, x = wx[i] + w;
    }
    lw[line] = x;
    const bool up = G.qlim < G.qy;
    const float grow = (z.k - 1) * cap1, y1 = up ? G.qy : G.qy + grow * 0.5f;
    const float room = up ? G.qy - (G.qlim + grow) : G.qlim - y1;
    const int maxl = 1 + (int)(fmaxf(0, room) / z.lh + 0.01f);
    const int first = line - maxl + 1 > 0 ? line - maxl + 1 : 0, shown = line - first + 1;
    for (int i = 0; i < n; i++)
      if (wl[i] >= first) {
        const int r = wl[i] - first;
        put(z, fw_agw[0][i], G.qx - lw[wl[i]] / 2 + wx[i], up ? y1 - (shown - 1 - r) * z.lh : y1 + r * z.lh, FC_DIM, fw_slot("aq", i), 0.85f);
      }
  }
  // the answer: whole words in lines; the last ones that fit under its first line (and the dots for them)
  if (M.ana > 0) {
    const Z z = size(M.aaz);
    const int n = M.ana < fw_agn[1] ? M.ana : fw_agn[1];
    int line = 0;
    float x = 0;
    for (int i = 0; i < n; i++) {
      const float w = wd(z, fw_agw[1][i]);
      if (x > 0 && x + z.sp + w > G.xw) line++, x = 0;
      wx[i] = x > 0 ? x + z.sp : 0, wl[i] = (uint8_t)line, x = wx[i] + w;
    }
    const float y0 = G.y0 + (z.k - 1) * cap1;  // (its first line's capitals where 1×'s are; its last — at most abot, 7 lines)
    int maxl = 1 + (int)(fmaxf(0, G.abot - y0) / z.lh + 0.01f);
    maxl = maxl > FW_AG_MAXL ? FW_AG_MAXL : maxl;
    int first = line - maxl + 1 > 0 ? line - maxl + 1 : 0;
    auto dots = [&](int l0) { float s = 0; for (int i = 0; i < n; i++) if (wl[i] >= l0) s += wd(z, fw_agw[1][i]) * 1.6f * z.dk; return s; };
    const float budget = FW_MAX - (v == AV_BREATH ? 0 : 1400) - 400;
    while (first < line && dots(first) > budget) first++;
    for (int i = 0; i < n; i++)
      if (wl[i] >= first) put(z, fw_agw[1][i], G.x0 + wx[i], y0 + (wl[i] - first) * z.lh, FC_TIME, fw_slot("aw", i), 1);
    if (M.atx == AT_CURSOR) {  // (a block cursor after the last word, 4 × 9 dots — of the size: it blinks when the answer is done)
      const float p = 2 * z.k, cx = (float)(int)(G.x0 + x + 6 * z.k), base = y0 + (line - first) * z.lh;
      FwG *g = fw_dots_new(b, fw_pkey("acur", (int)cx, (int)base, M.adone + 2 * M.aaz), fw_slot("acur"), 40);
      if (g) {
        for (int yy = 0; yy < 9; yy++)
          for (int xx = 0; xx < 4; xx++) {
            FwT *t = fw_dot(g, cx + xx * p + p / 2, base - 18 * z.k + yy * p + p / 2, p, 1, 0.9f, FC_COLON);
            if (t) t->bl = M.adone;
          }
        fw_put(b, g);
      }
    }
  }
}

// ---------- The background: a few dots that live behind it all, on every screen (the same key: they fly on) ----------
// motes (40 faint ones, slow) or fireflies (12 warm ones that glow and fade)
static void fw_background(FwBuild &b, int bg) {
  const uint32_t key = fw_fnv(fw_slot("bg"), bg);
  if (fw_have(b, key)) return;
  FwG *g = fw_group_new(key, fw_slot("bg"), 48);
  if (!g) return;
  uint32_t seed = 7;
  auto rr = [&]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) * (1.0f / 16777216.0f); };
  if (bg == FB_MOTES)
    for (int i = 0; i < 40; i++) {
      const float x = 30 + rr() * (FW_W - 60), y = 30 + rr() * (FW_H - 60), r = 0.8f + rr() * 0.6f, a = 0.18f + rr() * 0.22f;
      FwT *t = fw_place(g, 48, x, y, r, a, FC_MOTE, FK_MOTE);
      if (t) t->s1 = 0.08f + rr() * 0.1f, t->s2 = 0.07f + rr() * 0.1f, t->dep = 0.55f + rr() * 0.9f, t->cx = rr() * 6.28f, t->cy = rr() * 6.28f;
    }
  else
    for (int i = 0; i < 12; i++) {
      const float x = 50 + rr() * (FW_W - 100), y = 50 + rr() * (FW_H - 100);
      FwT *t = fw_place(g, 48, x, y, 1.6f, 0.8f, FC_FLYC, FK_FLY);
      if (t) t->s1 = 0.15f + rr() * 0.15f, t->s2 = 0.12f + rr() * 0.15f, t->o = 0.4f + rr() * 0.5f, t->dep = 0.9f + rr() * 0.5f, t->cx = rr() * 6.28f, t->cy = rr() * 6.28f, t->lag = rr() * 6.28f;
    }
  fw_put(b, g);
}
// the picture of a screen (its groups into b.out)
static bool fw_now(struct tm &tm) {
  if (!halo_clock_valid()) {
    memset(&tm, 0, sizeof tm);
    tm.tm_hour = 10, tm.tm_min = 8, tm.tm_sec = halo_ms() / 1000 % 60, tm.tm_mday = 27, tm.tm_wday = 5;
    return false;
  }
  const time_t now = time(nullptr) + fc_offset;
  localtime_r(&now, &tm);
  return true;
}
// Luma uses the same 4000 particles, matcher and stamps as Dot flow.
// Only the scene targets change. Keep the navigation row in a stable slot.
enum { LU_FACE, LU_APPS, LU_SKY, LU_VOICE, LU_QUICK, LU_POWER, LU_BOT, LU_PREF, LU_COUNT };
static const FwC LU_MINT = {104,235,201}, LU_BLUE = {117,177,255}, LU_INK = {232,242,245},
                 LU_DIM = {145,169,190}, LU_GOLD = {255,193,112}, LU_IRIS = {185,158,255};
static void fw_luma(FwBuild &b, int page) {
  FwRun &M = *b.M;
  const FaceLayer &L = *b.L;
  int seq = 0;
  auto label = [&](const char *s, int x, int y, float em, FwC c, int font = 0) {
    fw_add(b, fw_at(L, font, s, x, y, em, c, fw_slot("luText", seq++)));
  };
  auto shape = [&](int id, int state, int cap) {
    return fw_dots_new(b, fw_pkey("lu", id, state), fw_slot("luShape", id), cap);
  };
  auto ring = [](FwG *g, float x, float y, float r, int n, FwC c, float a) {
    for (int i = 0; i < n; i++) {
      float u = i * 6.283185f / n;
      fw_dot(g, x + r * fw_cos(u), y + r * fw_sin(u), 5, 1, a, c);
    }
  };
  const FwWx &w = FW_WX[M.wsky];
  char temp[12];
  snprintf(temp, sizeof temp, "%d°", w.now);
  if (page == LU_FACE) {
    label(fw_day, 87, 72, 29, LU_DIM);
    label(fw_date, 151, 72, 30, LU_INK, 1);
    fw_add(b, fw_icon(L, fw_bat_ic, 345, 61, 34, LU_MINT, fw_slot("luBat")));
    label(fw_pct, 405, 72, 30, LU_MINT, 1);
    fw_clock(b, 251, -1, 169, 153, 0, 1, LU_INK);
  } else {
    static const char *const title[] = {"", "Apps", "Weather", "Assistant", "Controls", "Battery", "Vacuum", "Settings"};
    static const char *const title_ru[] = {"", "Приложения", "Погода", "Ассистент", "Панель", "Батарея", "Пылесос", "Настройки"};
    label(TR(FL_FLOW, title[page], title_ru[page]), 251, 60, 36, LU_INK);
    label(fw_hm, 408, 57, 25, LU_DIM, 1);
  }
  if (page == LU_FACE || page == LU_VOICE) {
    bool voice = page == LU_VOICE;
    if (FwG *g = shape(2, voice, 600)) {
      for (int i=0; i<83; i++) for (int j=0; j<7; j++) {
        float u = (i-41)/41.0f;
        FwT *t = fw_dot(g, 46+5*i, voice ? 190 : 282, 4.8f, 1, (1-0.85f*u*u)*(1-0.095f*j),
                        j<2 ? LU_MINT : j<5 ? LU_BLUE : LU_IRIS, FK_LUMA);
        if (t) t->lag = j, t->dep = voice;
      }
      fw_put(b,g);
    }
    if (voice) {
      label(M.aph == AP_LISTEN ? TR(FL_FLOW, "Listening", "Слушаю") : TR(FL_FLOW, "Thinking", "Думаю"), 251, 313, 38, LU_MINT);
      label(M.aph == AP_THINK || M.ademo ? TR(FL_FLOW, "Demo", "Демо") : TR(FL_FLOW, "Release to finish", "Отпустить — стоп"), 251, 362, 25, LU_DIM);
    } else {
      fw_add(b, fw_icon(L, M.wsky == WS_SUN ? IC_SUN : M.wsky == WS_PARTLY ? IC_PARTLY :
                       M.wsky == WS_SNOW ? IC_SNOWY : M.wsky == WS_RAIN ? IC_RAINY : IC_CLOUD,
                       76, 352, 43, LU_BLUE, fw_slot("luCloud")));
      label(temp, 132, 365, 35, LU_INK, 1);
      label(TR(FL_FLOW, "Apps", "Приложения"), 251, 365, 32, LU_MINT);
      label(TR(FL_FLOW, "Voice", "Голос"), 399, 365, 32, LU_IRIS);
    }
  } else if (page == LU_APPS) {
    static const char *const names_en[] = {"Weather", "Voice", "Controls", "Battery", "Vacuum", "Settings"};
    static const char *const names_ru[] = {"Погода", "Голос", "Панель", "Батарея", "Пылесос", "Настройки"};
    const char *const *names = TR(FL_FLOW, names_en, names_ru);
    const FwC colors[] = {LU_BLUE, LU_IRIS, LU_GOLD, LU_MINT, LU_BLUE, LU_DIM};
    for (int i=0; i<6; i++) {
      int x=99+i%3*152, y=146+i/3*144;
      FwC c=colors[i];
      label(names[i], x, y+64, 28, LU_INK);
      if (i==0 || i==3) fw_add(b, fw_icon(L, i ? fw_bat_ic : IC_PARTLY, x,y,76,c,fw_slot("luApp",i)));
      else if (FwG *g=shape(10+i,0,110)) {
        if (i==1) {
          for (int k=-5;k<=5;k++) {
            int h=1+(int)(4*(1+fw_cos(k*1.4f))*0.5f);
            for (int j=-h;j<=h;j++) fw_dot(g,x+k*6,y+j*5,5,1,1,c);
          }
        } else if (i==2) {
          for (int j=-1;j<=1;j++) {
            int p=j ? j*3 : 1;
            ring(g,x+p*5,y+j*20,6,8,c,1);
            for (int k=-6;k<=6;k++) if (abs(k-p)>1) fw_dot(g,x+k*5,y+j*20,5,1,1,c);
          }
        } else if (i==4) {
          ring(g,x,y,29,36,c,1); ring(g,x,y-9,9,11,c,1);
          for(int k=-2;k<=2;k++) fw_dot(g,x+k*5,y+14,5,1,1,c);
        } else {
          ring(g,x,y,12,15,c,1); ring(g,x,y,24,30,c,1);
          for(int k=0;k<8;k++) for(int j=28;j<=33;j+=5)
            fw_dot(g,x+j*fw_cos(k*0.785398f),y+j*fw_sin(k*0.785398f),6,1,1,c);
        }
        fw_put(b,g);
      }
    }
  } else if (page == LU_SKY) {
    fw_sky_put(b, M.wsky, 136, 177, 157, fw_slot("luSky"));
    label(temp, 348, 193, 101, LU_INK, 1);
    const char *name = fw_wx_name(M.wsky);
    label(name, 348, 242, fw_emfit(L.font,name,32,218), LU_BLUE);
    for(int i=0;i<4;i++) {
      char hr[8], deg[8];
      snprintf(hr,sizeof hr,"%02d:00",(fw_hour+i+1)%24);
      snprintf(deg,sizeof deg,"%d°",w.t[i]);
      label(hr, 86+110*i, 315, 25, LU_DIM, 1);
      label(deg, 86+110*i, 362, 39, LU_INK, 1);
    }
  } else if (page == LU_QUICK) {
    for (int i=0;i<2;i++) {
      int y=128+i*118, n=(int)(20*(i ? fw_hw_vol() : fw_hw_bright())+0.5f);
      FwC c=i ? LU_MINT : LU_GOLD;
      char value[8]; snprintf(value,sizeof value,"%d%%",n*5);
      fw_add(b,fw_text(0,i ? TR(FL_FLOW, "Volume", "Громкость") : TR(FL_FLOW, "Brightness", "Яркость"),55,y,32,LU_INK,fw_slot("luControl",i)));
      label(value,402,y,32,c,1);
      if (FwG *g=shape(21+i,n,140)) {
        for(int k=0;k<20;k++) for(int j=-3;j<=3;j++)
          fw_dot(g,61+20*k,y+44+j*6,6,1,k<n ? 1 : 0.23f,c);
        fw_put(b,g);
      }
    }
    label(TR(FL_FLOW, "Settings", "Настройки"),251,366,30,LU_DIM);
  } else if (page == LU_POWER) {
    int pc=fw_pct[0]=='-' ? -1 : atoi(fw_pct);
    FwC c=pc>=0 && pc<20 ? LU_GOLD : LU_MINT;
    if (FwG *g=shape(24,pc,500)) {
      for(int i=0;i<100;i++) for(int j=0;j<5;j++) {
        float a=2.36f+4.705f*i/99, r=118+j*5;
        fw_dot(g,251+r*fw_cos(a),225+r*fw_sin(a),5,1,i<pc ? 1 : 0.2f,c);
      }
      fw_put(b,g);
    }
    label(fw_pct,251,243,74,LU_INK,1);
    label(fw_bat_ic==IC_BAT_CHG ? TR(FL_FLOW, "Charging", "Заряжается") : fw_run_on ? TR(FL_FLOW, "On battery", "От батареи")
          : TR(FL_FLOW, "Last run", "Прошлый раз"),251,298,26,c);
    label(fw_run,251,366,36,LU_DIM,1);
  } else if (page == LU_BOT) {
    const bool run=M.luBot==1;
    if (FwG *g=shape(25,run,320)) {
      ring(g,133,185,78,94,LU_BLUE,1); ring(g,133,185,71,87,LU_BLUE,0.45f);
      ring(g,133,160,22,26,LU_INK,1); ring(g,133,160,15,18,LU_DIM,0.7f);
      for(int i=-5;i<=5;i++) {
        FwT *t = fw_dot(g,133+5*i,220,5,1,1,LU_MINT,run ? FK_WAVEA : FK_STATIC);
        if (t) t->lag = i * 0.55f;
      }
      fw_put(b,g);
    }
    label(TR(FL_FLOW, "Demo", "Демо"),342,149,26,LU_DIM);
    label(run ? TR(FL_FLOW, "Cleaning", "Уборка") : M.luBot ? TR(FL_FLOW, "Paused", "Пауза") : TR(FL_FLOW, "Docked", "На базе"),342,207,42,LU_INK);
    label(M.luRoom ? TR(FL_FLOW, "Kitchen", "Кухня") : TR(FL_FLOW, "All rooms", "Все комнаты"),342,257,30,M.luBot ? LU_DIM : LU_BLUE);
    label(run ? TR(FL_FLOW, "Pause", "Пауза") : M.luBot ? TR(FL_FLOW, "Resume", "Дальше") : TR(FL_FLOW, "Start", "Старт"),133,349,38,LU_MINT);
    label(TR(FL_FLOW, "Dock", "На базу"),356,349,38,LU_GOLD);
  } else if (page == LU_PREF) {
    const char *keys[]={TR(FL_FLOW, "Motion", "Движение"),TR(FL_FLOW, "Clock", "Часы"),TR(FL_FLOW, "Controls", "Панель")};
    const char *values[]={M.luStill ? TR(FL_FLOW, "Still", "Покой") : TR(FL_FLOW, "Flow", "Поток"),
                          M.lu12 ? TR(FL_FLOW, "12 h", "12 ч") : TR(FL_FLOW, "24 h", "24 ч"),TR(FL_FLOW, "Open", "Открыть")};
    for(int i=0;i<3;i++) {
      int y=145+95*i;
      fw_add(b,fw_text(0,keys[i],56,y,35,LU_INK,fw_slot("luPref",i)));
      label(values[i],387,y,32,LU_MINT);
    }
  }
}

static void fw_build(FwRun &M, const FaceLayer &L, const FwScreen &sc, FwBuild &b, bool dry = false) {
  b.M = &M, b.L = &L, b.n = 0, b.dry = dry, b.part = -1;
  struct tm tm;
  fw_now(tm);
  snprintf(fw_hm, sizeof fw_hm, "%02d:%02d", M.face == FW_LUMA ? tm.tm_hour : fc_shown_hour(tm.tm_hour), tm.tm_min);  // (the project's 12 hours; Luma has its own)
  snprintf(fw_ss, sizeof fw_ss, "%02d", tm.tm_sec);
  strlcpy(fw_day, TR(FL_FLOW, FW_DAYS[tm.tm_wday % 7], RU_WD2[tm.tm_wday % 7]), sizeof fw_day);
  snprintf(fw_date, sizeof fw_date, "%d", tm.tm_mday);
  fw_wx_now(), fw_bat_now(), fw_run_now();
  fw_hour = tm.tm_hour;
  if (M.face == FW_LUMA) {
    if (M.lu12) snprintf(fw_hm, sizeof fw_hm, "%02d:%02d", (tm.tm_hour+11)%12+1, tm.tm_min);
    if (sc.s == FS_FACE) return fw_luma(b, LU_FACE);
    if (sc.s == FS_LUMA && sc.n < LU_COUNT) return fw_luma(b, sc.n);
    if (sc.s == FS_AGENT && M.aph != AP_ANSWER) return fw_luma(b, LU_VOICE);
  }
  switch (sc.s) {
    case FS_WX: fw_weather(b, M.wv, M.wsky); break;
    case FS_PANEL: fw_panel(b, M.pl); break;
    case FS_AGENT: fw_agent(b); break;
    case FS_FACE: fw_face(b, M.face, tm); break;
    case FS_NOTE: fw_note(b, sc.n, M.nunread); break;
    case FS_MENU: fw_menu(b, sc.n, M.nunread); break;
    case FS_DONE: fw_done(b, sc.label, M.nunread); break;
    case FS_GONE: fw_bell(b, 0); break;
    default:
      fw_bell(b, 0);
      fw_add(b, fw_at(L, 0, TR(FL_FLOW, "No notifications", "Нет уведомлений"), FW_CX, FW_CY + 14, 36, FC_DIM, fw_slot("none")));
      break;
  }
  fw_background(b, M.bg);
}

// ================= Where a place is now (its kind: the beating heart, the hands, the background…) =================
static float fw_hands[3], fw_beat, fw_glow, fw_blink, fw_bell_th, fw_bell_glow, fw_flash;  // (fw_flash: the storm's bolt, 0..1)  // (the bell's swing, rad; its glow)
static void fw_live(const FwRun &M, const FwT &t, float tt, FwL &L) {
  if (M.face == FW_LUMA) {
    if (M.luStill) tt = 0;
    else if (M.scr.s == FS_LUMA && M.scr.n == LU_SKY) tt *= 0.68f;
  }
  switch (t.kind) {
    case FK_LUMA: {
      const float u = (t.bx - 251) / 205, j = t.lag;
      const float amp = t.dep ? 23 + 45 * fw_aglv : 13;
      L.x = t.bx;
      L.y = t.by + (j-3)*4 + amp*(1-u*u)*(fw_sin(5*u-tt*0.86f+j*0.38f)
              + 0.42f*fw_sin(9*u+tt*0.64f-j*0.3f));
      L.r = t.r, L.a = t.a;
      return;
    }
    case FK_AGL: fw_ag_light(t, L); return;
    case FK_BREATH: {  // (the agent's "breathing face": the digits float a little and light up with the voice, a wave through them)
      const float w = 0.5f + 0.5f * fw_sin(t.bx * 0.018f - tt * 1.3f), lv = fw_aglv, m = 0.6f + 1.6f * lv;
      L.x = t.bx + m * fw_sin(tt * 0.9f + t.by * 0.06f), L.y = t.by + m * fw_cos(tt * 0.8f + t.bx * 0.05f);
      L.r = t.r * (0.92f + 0.16f * lv * w), L.a = t.a * (0.5f + 0.3f * lv + 0.2f * w);
      return;
    }
    case FK_SHIM: {  // (thinking: a slow light runs through its name, end to end)
      const float z = ((t.bx - FW_CX) * (1 / 110.0f) - fw_sin(tt * 1.4f)) * 1.6f;
      L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * (0.4f + 0.6f * expf(-z * z));
      return;
    }
    case FK_PULSE: {
      const float s = 1 + 0.12f * fw_beat;
      L.x = t.cx + (t.bx - t.cx) * s, L.y = t.cy + (t.by - t.cy) * s, L.r = t.r * (1 + 0.2f * fw_beat), L.a = fminf(1, t.a * (0.72f + 0.45f * fw_beat));
      return;
    }
    case FK_GLOW: L.x = t.bx, L.y = t.by, L.r = t.r * (1 + 0.3f * fw_glow), L.a = t.a * (0.45f + 0.55f * fw_glow); return;
    case FK_HAND: {
      const float a = fw_hands[(int)t.s1] - t.lag * 2 * HALO_PI, ca = fw_cos(a), sa = fw_sin(a);
      L.x = t.cx + ca * t.d - sa * t.o, L.y = t.cy + sa * t.d + ca * t.o, L.r = t.r, L.a = t.a;
      return;
    }
    case FK_MOTE: case FK_FLY: {  // drifting; a swipe pushes them on and they float from where they got to
      const bool fl = t.kind == FK_FLY;
      L.x = fw_wrapv(t.bx + (fl ? 60 : 24) * fw_sin(tt * t.s1 + t.cx) + M.dx * t.dep, 12, FW_W - 12);
      L.y = fw_wrapv(t.by + (fl ? 44 : 18) * fw_sin(tt * t.s2 + t.cy) + M.dy * t.dep, 12, FW_H - 12);
      const float edge = fw_smooth(0, 28, fminf(fminf(L.x - 12, FW_W - 12 - L.x), fminf(L.y - 12, FW_H - 12 - L.y)));
      float a = t.a;
      if (fl) { const float w = 0.5f + 0.5f * fw_sin(tt * t.o * 3 + t.lag); a *= 0.15f + 0.85f * w * w * w; }
      L.r = t.r, L.a = edge * a;
      return;
    }
    case FK_BELL: {  // swung from its handle, brighter while it glows
      const float c = fw_cos(fw_bell_th), sn = fw_sin(fw_bell_th), dx = t.bx - t.cx, dy = t.by - t.cy;
      L.x = t.cx + dx * c - dy * sn, L.y = t.cy + dx * sn + dy * c;
      L.r = t.r * (1 + 0.3f * fw_bell_glow), L.a = fminf(1, t.a * (1 + 0.8f * fw_bell_glow));
      return;
    }
    case FK_EQ: {
      const float lv = 1.2f + 4.8f * (0.5f + 0.5f * fw_sin(tt * (3 + t.s1 * 0.37f) + t.s1)) * (0.55f + 0.45f * fw_sin(tt * 1.3f + t.s1 * 0.7f));
      L.x = t.bx, L.y = t.by, L.r = t.r, L.a = fw_c01(lv - t.s2) * 0.95f;
      return;
    }
    // the weather's (the stand watch206-weather.html, live()): d, s1, lag, o, s2, dep, cx, cy — each kind its own
    case FK_SUNC: {  // (the sun breathes)
      const float k = 1 + 0.035f * fw_sin(tt * 1.6f);
      L.x = t.cx + (t.bx - t.cx) * k, L.y = t.cy + (t.by - t.cy) * k, L.r = t.r, L.a = t.a;
      return;
    }
    case FK_RAY: {  // (its rays turn slowly, each one longer and brighter in turn)
      const float w = 0.5f + 0.5f * fw_sin(tt * 2.4f + t.o * 3), a = t.o + tt * 0.18f, r = t.d * (1 + 0.08f * w);
      L.x = t.cx + fw_cos(a) * r, L.y = t.cy + fw_sin(a) * r, L.r = t.r, L.a = t.a * (0.55f + 0.45f * w);
      return;
    }
    case FK_CLOUD: L.x = t.bx + t.d * fw_sin(tt * t.s1 + t.lag), L.y = t.by, L.r = t.r, L.a = fminf(1, t.a * (1 + t.dep * 0.8f * fw_flash)); return;
    case FK_DRIFT: L.x = fw_wrapv(t.bx + tt * t.s1, -110, FW_W + 110), L.y = t.by + 3 * fw_sin(tt * 0.4f + t.lag), L.r = t.r, L.a = t.a; return;
    case FK_DROP: case FK_FLAKE: {  // (in at the top, out at the bottom; rain — a little aside, snow — swaying)
      const float u = fw_wrapv(tt * t.s1 + t.lag, 0, t.d), f = u / t.d;
      L.x = t.kind == FK_DROP ? t.bx - t.o * u : t.bx + t.o * fw_sin(tt * t.s2 + t.dep), L.y = t.by + u, L.r = t.r;
      L.a = t.a * fw_smooth(0, 0.14f, f) * (1 - fw_smooth(0.72f, 1, f));
      return;
    }
    case FK_BOLT: L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * fw_flash; return;
    case FK_WIND: {  // (a streak runs along its row with a little wave, faded at both ends)
      const float u = fw_wrapv(tt * t.s1 + t.lag, 0, t.d), f = u / t.d;
      L.x = t.cx + u, L.y = t.by + t.o * fw_sin(f * 3 * HALO_PI + tt * 1.8f + t.dep), L.r = t.r;
      L.a = t.a * fw_smooth(0, 0.12f, f) * (1 - fw_smooth(0.8f, 1, f));
      return;
    }
    case FK_FOG:
      L.x = t.bx + t.o * fw_sin(tt * 0.45f + t.dep * 1.3f), L.y = t.by, L.r = t.r, L.a = t.a * (0.55f + 0.45f * fw_sin(tt * 0.9f + t.bx * 0.03f + t.dep));
      return;
    case FK_SPIN: {  // (anticlockwise, as in the north)
      const float a = t.o - tt * t.s1;
      L.x = t.cx + fw_cos(a) * t.d, L.y = t.cy + fw_sin(a) * t.d * t.s2, L.r = t.r, L.a = t.a;
      return;
    }
    case FK_FLOW: {
      const float u = fw_wrapv(tt * t.s1 + t.lag, 0, t.d), f = u / t.d;
      L.x = t.cx + t.o * u, L.y = t.cy + t.dep * u, L.r = t.r, L.a = t.a * fw_smooth(0, 0.15f, f) * (1 - fw_smooth(0.85f, 1, f));
      return;
    }
    case FK_WOB: {
      const float a = 0.07f * fw_sin(tt * 1.3f), c = fw_cos(a), sn = fw_sin(a), dx = t.bx - t.cx, dy = t.by - t.cy;
      L.x = t.cx + dx * c - dy * sn, L.y = t.cy + dx * sn + dy * c, L.r = t.r, L.a = t.a;
      return;
    }
    case FK_BOB: L.x = t.bx, L.y = t.by + t.o * fw_sin(tt * 1.4f + t.lag), L.r = t.r, L.a = t.a; return;
    // the panel's: a button while on (the stand watch206-dotshade.html)
    case FK_WAVEA: L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * (0.3f + 0.7f * (0.5f + 0.5f * fw_sin(tt * 4 - t.lag * 0.9f))); return;
    case FK_TWINK: {
      const float w = fmaxf(0, fw_sin(tt * 2.2f + t.lag));
      L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * (0.2f + 0.8f * w * w * w);
      return;
    }
    case FK_CHASE: {  // (a light runs round the power ring)
      const float d = fw_wrapv(t.o - tt * 3, -HALO_PI, HALO_PI);
      L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * (0.35f + 0.65f * expf(-d * d * 3));
      return;
    }
    default: L.x = t.bx, L.y = t.by, L.r = t.r, L.a = t.a * (t.bl ? fw_blink : 1); return;
  }
}

// ================= Who goes where =================
static uint32_t fw_hil(float fx, float fy) {  // a point's place along a Hilbert curve over the screen
  int x = fx < 0 ? 0 : fx > 511 ? 511 : (int)fx, y = fy < 0 ? 0 : fy > 511 ? 511 : (int)fy;
  uint32_t d = 0;
  for (int s = 256; s > 0; s >>= 1) {
    const int rx = (x & s) ? 1 : 0, ry = (y & s) ? 1 : 0;
    d += (uint32_t)s * s * ((3 * rx) ^ ry);
    if (!ry) { if (rx) x = 511 - x, y = 511 - y; const int k = x; x = y, y = k; }
  }
  return d;
}
// the working state of one match: dots V (their places now), places T (theirs), and the result — to[j]: a place's index
// (-1 none), toward[j]: an extra dot's place to fade towards (-2 — fade where it is), spawn: [place, the dot it comes out of]
// A screen's matching, planned in the background: who sets off where, with what delay; the frame task then starts the
// flights a few ms a frame (kind: a place, towards a place fading, fade where it is, a hidden dot out of `from`)
enum : uint8_t { FJ_FLY, FJ_LEAVE, FJ_FADE, FJ_SPAWN };
struct FwPlan {
  FwT *to;
  float delay;
  int16_t pid, from;
  uint8_t kind;
};
struct FwScratch {
  int16_t jv[FW_MAX];        // the job: the dots given back, problem after problem
  FwG *jvg[FW_MAX];          // their old groups
  FwT *jt[FW_MAX * 2];       // the places that need dots
  FwPlan plan[FW_MAX * 3];   // the flights to start
  uint8_t used[FW_MAX], taken[FW_MAX], vused[FW_MAX];
  float hk[FW_MAX], hk2[FW_MAX], vx[FW_MAX], vy[FW_MAX], tx[FW_MAX], ty[FW_MAX], kv[FW_MAX], kt[FW_MAX];
  float ax[FW_MAX], ay[FW_MAX], bx[FW_MAX], by[FW_MAX];  // (shorter paths: the pairs' places in the curve's order)
  float gx[FW_MAX], gy[FW_MAX], gx2[FW_MAX], gy2[FW_MAX];  // (the grids' points, by cell: read in order)
  int16_t J[FW_MAX], I[FW_MAX], ord[FW_MAX], JJ[FW_MAX], II[FW_MAX], gi[FW_MAX], gi2[FW_MAX];
  int16_t to[FW_MAX], toward[FW_MAX], sp_i[FW_MAX], sp_j[FW_MAX], vI[FW_MAX], tI[FW_MAX], V[FW_MAX], ids[FW_MAX];
  FwT *T[FW_MAX];
  uint32_t vslot[FW_MAX];
  FwG *vg[FW_MAX];
  // element to element (the frame task's stack is 6 KB: nothing big on it)
  int16_t tg_of[FW_MAX], vg_of[FW_MAX], sv[FW_MAX], st2[FW_MAX];
  FwG *ng[FW_GRP], *og[FW_GRP * 2];
  float ngx[FW_GRP], ngy[FW_GRP], ogx[FW_GRP * 2], ogy[FW_GRP * 2];
  int ngc[FW_GRP], ogc[FW_GRP * 2], ogto[FW_GRP * 2];
  // a picture applied: the places that need dots, those matched by slot, the rest
  FwT *need[FW_MAX], *restT[FW_MAX];
  int16_t sp[FW_MAX], restV[FW_MAX];
  FwG *svg[FW_MAX], *restG[FW_MAX], *relg[FW_MAX];  // (relg: each dot given back — its old group, for all the slots)
};
static FwScratch *fw_s;
// the grids' cells (where each starts, how many are left): internal RAM — the search reads them at random (7 KB)
static int16_t fw_gh[33 * 27], fw_gl[33 * 27], fw_gh2[33 * 27], fw_gl2[33 * 27];
struct FwMatch {
  int m, n;
  float *vx, *vy, *tx, *ty;
  int16_t *to, *toward, *sp_i, *sp_j;
  int nsp;
};
static HALO_TLS float *fw_keys;  // (a sort's keys: the comparator reads them; each task its own)
static uint32_t fw_tm[8], fw_nfind, fw_npt;  // (flow stat: where a screen's matching goes, µs — sort, grid, find, shorten, fly, spawn, elems)
#define FW_T0 const uint32_t _t0 = micros()
#define FW_T(i) fw_tm[i] += micros() - _t0
static void fw_sort(int16_t *idx, int n, const float *key) {
  FW_T0;
  fw_keys = (float *)key;
  std::sort(idx, idx + n, [](int16_t a, int16_t b) { return fw_keys[a] < fw_keys[b]; });
  FW_T(0);
}
// in one order the i-th to the i-th (too many dots — the rest fly along; too few — out of their neighbours)
static void fw_rank(FwMatch &R, int16_t *vI, int m, int16_t *tI, int n, const float *kv, const float *kt) {
  if (!n) return;
  fw_sort(vI, m, kv), fw_sort(tI, n, kt);
  if (m >= n) {
    uint8_t *used = fw_s->used;
    memset(used, 0, m);
    for (int i = 0; i < n; i++) { const int j = (int)((i + 0.5f) * m / n); used[j] = 1, R.to[vI[j]] = tI[i]; }
    for (int j = 0; j < m; j++) if (!used[j]) R.toward[vI[j]] = tI[(int)fminf(n - 1, (float)j * n / m)];
  } else {
    uint8_t *taken = fw_s->taken;
    memset(taken, 0, n);
    for (int j = 0; j < m; j++) { const int i = (int)((j + 0.5f) * n / m); taken[i] = 1, R.to[vI[j]] = tI[i]; }
    for (int i = 0; i < n; i++)
      if (!taken[i]) R.sp_i[R.nsp] = tI[i], R.sp_j[R.nsp++] = m ? vI[(int)fminf(m - 1, (float)i * m / n)] : -1;
  }
}
// a grid of points (cells of 16 px, each a list one can take from)
struct FwGrid {
  int16_t *head, *len, *items;  // per cell: start, count; items by cell
  float *ix, *iy;               // their places, by cell (the search reads a cell's points in order, not the pool's)
  int n, x0, y0, x1, y1;        // points left; the cells they were in (the search goes no further)
  int16_t rowc[27];             // points left a row of cells (an empty row is not looked into)
  static const int C = 16, NX = 33, NY = 27;
};
static inline int fw_gc(float x, int nx) { int c = (int)(x / FwGrid::C); return c < 0 ? 0 : c >= nx ? nx - 1 : c; }
static void fw_grid_(FwGrid &g, int16_t *head, int16_t *len, int16_t *items, const int16_t *ids, int n, const float *px, const float *py);
static void fw_grid(FwGrid &g, int16_t *head, int16_t *len, int16_t *items, const int16_t *ids, int n, const float *px, const float *py) {
  FW_T0;
  fw_grid_(g, head, len, items, ids, n, px, py);
  FW_T(1);
}
static void fw_grid_(FwGrid &g, int16_t *head, int16_t *len, int16_t *items, const int16_t *ids, int n, const float *px, const float *py) {
  const bool two = items == fw_s->gi2;
  g.head = head, g.len = len, g.items = items, g.ix = two ? fw_s->gx2 : fw_s->gx, g.iy = two ? fw_s->gy2 : fw_s->gy;
  memset(len, 0, sizeof(int16_t) * FwGrid::NX * FwGrid::NY);
  for (int k = 0; k < n; k++) len[fw_gc(px[ids[k]], FwGrid::NX) + fw_gc(py[ids[k]], FwGrid::NY) * FwGrid::NX]++;
  int s = 0;
  for (int c = 0; c < FwGrid::NX * FwGrid::NY; c++) head[c] = s, s += len[c], len[c] = 0;
  g.n = n, g.x0 = FwGrid::NX, g.y0 = FwGrid::NY, g.x1 = g.y1 = -1;
  memset(g.rowc, 0, sizeof g.rowc);
  for (int k = 0; k < n; k++) {
    const int gx = fw_gc(px[ids[k]], FwGrid::NX), gy = fw_gc(py[ids[k]], FwGrid::NY), c = gx + gy * FwGrid::NX, at = head[c] + len[c]++;
    items[at] = ids[k], g.ix[at] = px[ids[k]], g.iy[at] = py[ids[k]];
    g.x0 = gx < g.x0 ? gx : g.x0, g.x1 = gx > g.x1 ? gx : g.x1, g.y0 = gy < g.y0 ? gy : g.y0, g.y1 = gy > g.y1 ? gy : g.y1;
    g.rowc[gy]++;
  }
}
// the nearest point (nearly): rings of cells out from x, y — only inside the cells the points were in, past rows left
// empty; the first ring that has any (the exact one read a dense word's every point near it: a screen's finds were
// 67–142 ms; what this misses — a cell, 8 px at most — the shorter paths' swaps put right)
static int fw_grid_find(FwGrid &g, float x, float y, bool take) {
  if (g.n <= 0) return -1;
  const int cx = fw_gc(x, FwGrid::NX), cy = fw_gc(y, FwGrid::NY);
  int best = -1, bc = 0, bk = 0;
  float bd = 1e30f;
  fw_nfind++;
  auto cell = [&](int xx, int yy) {
    const int c = xx + yy * FwGrid::NX, h = g.head[c];
    fw_npt += g.len[c];
    for (int k = 0; k < g.len[c]; k++) {
      const float dx = g.ix[h + k] - x, dy = g.iy[h + k] - y, d = dx * dx + dy * dy;
      if (d < bd) bd = d, best = g.items[h + k], bc = c, bk = k;
    }
  };
  for (int r = 0;; r++) {
    const int ya = cy - r > g.y0 ? cy - r : g.y0, yb = cy + r < g.y1 ? cy + r : g.y1;
    for (int yy = ya; yy <= yb; yy++) {
      if (!g.rowc[yy]) continue;
      if (yy == cy - r || yy == cy + r) {
        const int xa = cx - r > g.x0 ? cx - r : g.x0, xb = cx + r < g.x1 ? cx + r : g.x1;
        for (int xx = xa; xx <= xb; xx++) cell(xx, yy);
      } else {
        if (cx - r >= g.x0 && cx - r <= g.x1) cell(cx - r, yy);
        if (cx + r >= g.x0 && cx + r <= g.x1) cell(cx + r, yy);
      }
    }
    if (best >= 0) break;
    if (cx - r <= g.x0 && cx + r >= g.x1 && cy - r <= g.y0 && cy + r >= g.y1) break;  // (all of it looked at)
  }
  if (take && best >= 0) {
    const int at = g.head[bc] + bk, last = g.head[bc] + --g.len[bc];
    g.items[at] = g.items[last], g.ix[at] = g.ix[last], g.iy[at] = g.iy[last];
    g.n--, g.rowc[bc / FwGrid::NX]--;
  }
  return best;
}
static void fw_near(FwMatch &R, int16_t *vI, int m, int16_t *tI, int n) {
  if (!n) return;
  FwGrid gv, gt;
  int16_t *fw_gi = fw_s->gi, *fw_gi2 = fw_s->gi2;
  float *fw_hk = fw_s->hk;
  if (m >= n) {  // places (in the curve's order) take the nearest free dot; the dots left fade towards their nearest place
    fw_grid(gv, fw_gh, fw_gl, fw_gi, vI, m, R.vx, R.vy);
    fw_grid(gt, fw_gh2, fw_gl2, fw_gi2, tI, n, R.tx, R.ty);
    for (int k = 0; k < n; k++) fw_hk[tI[k]] = fw_hil(R.tx[tI[k]], R.ty[tI[k]]);
    fw_sort(tI, n, fw_hk);
    for (int k = 0; k < n; k++) { const int j = fw_grid_find(gv, R.tx[tI[k]], R.ty[tI[k]], true); if (j >= 0) R.to[j] = tI[k]; }
    for (int c = 0; c < FwGrid::NX * FwGrid::NY; c++)
      for (int k = 0; k < gv.len[c]; k++) { const int j = gv.items[gv.head[c] + k]; R.toward[j] = fw_grid_find(gt, R.vx[j], R.vy[j], false); }
  } else {  // dots take the nearest place; the places left come out of their nearest dot
    fw_grid(gt, fw_gh2, fw_gl2, fw_gi2, tI, n, R.tx, R.ty);
    fw_grid(gv, fw_gh, fw_gl, fw_gi, vI, m, R.vx, R.vy);
    for (int k = 0; k < m; k++) fw_hk[vI[k]] = fw_hil(R.vx[vI[k]], R.vy[vI[k]]);
    fw_sort(vI, m, fw_hk);
    for (int k = 0; k < m; k++) { const int i = fw_grid_find(gt, R.vx[vI[k]], R.vy[vI[k]], true); if (i >= 0) R.to[vI[k]] = i; }
    for (int c = 0; c < FwGrid::NX * FwGrid::NY; c++)
      for (int k = 0; k < gt.len[c]; k++) {
        const int i = gt.items[gt.head[c] + k];
        R.sp_i[R.nsp] = i, R.sp_j[R.nsp++] = m ? fw_grid_find(gv, R.tx[i], R.ty[i], false) : -1;
      }
  }
}
// shorter: two dots swap places whenever their (squared) paths get shorter — neighbours along the curve
static void fw_shorten_(FwMatch &R, const int16_t *vI, int m);
static void fw_shorten(FwMatch &R, const int16_t *vI, int m) {
  FW_T0;
  fw_shorten_(R, vI, m);
  FW_T(3);
}
static void fw_shorten_(FwMatch &R, const int16_t *vI, int m) {
  int16_t *J = fw_s->J, *I = fw_s->I, *ord = fw_s->ord, *JJ = fw_s->JJ, *II = fw_s->II;
  float *fw_hk2 = fw_s->hk2;
  int k = 0;
  for (int q = 0; q < m; q++) if (R.to[vI[q]] >= 0) J[k] = vI[q], I[k++] = R.to[vI[q]];
  if (k < 2) return;
  for (int q = 0; q < k; q++) fw_hk2[q] = fw_hil(R.tx[I[q]], R.ty[I[q]]);
  for (int q = 0; q < k; q++) ord[q] = q;
  fw_sort(ord, k, fw_hk2);
  // (the places of both, copied in this order: the swaps read their neighbours — a few cache lines, not the whole
  // pool's arrays at random: that was 165 ms a screen)
  float *ax = fw_s->ax, *ay = fw_s->ay, *bx = fw_s->bx, *by = fw_s->by;
  for (int q = 0; q < k; q++) {
    JJ[q] = J[ord[q]], II[q] = I[ord[q]];
    ax[q] = R.vx[JJ[q]], ay[q] = R.vy[JJ[q]], bx[q] = R.tx[II[q]], by[q] = R.ty[II[q]];
  }
  auto d2 = [&](int a, int b) { const float dx = ax[a] - bx[b], dy = ay[a] - by[b]; return dx * dx + dy * dy; };
  for (int it = 0, N = 12 * k; it < N; it++) {
    const int a = (int)(fw_rnd() * k);
    int b = (it & 7) ? a + (int)((fw_rnd() - 0.5f) * 90) : (int)(fw_rnd() * k);
    b = b < 0 ? 0 : b >= k ? k - 1 : b;
    if (a == b) continue;
    if (d2(a, b) + d2(b, a) < d2(a, a) + d2(b, b)) {
      const int16_t t = JJ[a];
      const float x = ax[a], y = ay[a];
      JJ[a] = JJ[b], ax[a] = ax[b], ay[a] = ay[b], JJ[b] = t, ax[b] = x, ay[b] = y;
    }
  }
  for (int q = 0; q < k; q++) R.to[JJ[q]] = II[q];
}
// element to element: each old word or icon goes to the nearest new one (their middles); inside — by order or short
static void fw_elems_(FwMatch &R, int16_t *vI, int m, int16_t *tI, int n, bool inner_short);
static void fw_elems(FwMatch &R, int16_t *vI, int m, int16_t *tI, int n, bool inner_short) {
  FW_T0;
  fw_elems_(R, vI, m, tI, n, inner_short);
  FW_T(6);
}
static void fw_elems_(FwMatch &R, int16_t *vI, int m, int16_t *tI, int n, bool inner_short) {
  static const int NG = FW_GRP * 2;
  FwG **ng = fw_s->ng, **og = fw_s->og;
  float *ngx = fw_s->ngx, *ngy = fw_s->ngy, *ogx = fw_s->ogx, *ogy = fw_s->ogy;
  int nn = 0, on = 0, *ngc = fw_s->ngc, *ogc = fw_s->ogc, *ogto = fw_s->ogto;
  auto gi_of = [](FwG **arr, int &cnt, int cap, FwG *g) { for (int q = 0; q < cnt; q++) if (arr[q] == g) return q; if (cnt < cap) { arr[cnt] = g; return cnt++; } return cap - 1; };
  memset(ngx, 0, sizeof(float) * FW_GRP), memset(ngy, 0, sizeof(float) * FW_GRP), memset(ngc, 0, sizeof(int) * FW_GRP);
  memset(ogx, 0, sizeof(float) * NG), memset(ogy, 0, sizeof(float) * NG), memset(ogc, 0, sizeof(int) * NG);
  int16_t *tg_of = fw_s->tg_of, *vg_of = fw_s->vg_of;
  for (int k = 0; k < n; k++) { const int q = gi_of(ng, nn, FW_GRP, fw_s->T[tI[k]]->g); tg_of[k] = q, ngx[q] += R.tx[tI[k]], ngy[q] += R.ty[tI[k]], ngc[q]++; }
  for (int k = 0; k < m; k++) { const int q = gi_of(og, on, NG, fw_s->vg[vI[k]]); vg_of[k] = q, ogx[q] += R.vx[vI[k]], ogy[q] += R.vy[vI[k]], ogc[q]++; }
  for (int q = 0; q < nn; q++) ngx[q] /= ngc[q], ngy[q] /= ngc[q];
  for (int q = 0; q < on; q++) {
    ogx[q] /= ogc[q], ogy[q] /= ogc[q];
    float bd = 1e30f;
    ogto[q] = 0;
    for (int w = 0; w < nn; w++) { const float d = (ngx[w] - ogx[q]) * (ngx[w] - ogx[q]) + (ngy[w] - ogy[q]) * (ngy[w] - ogy[q]); if (d < bd) bd = d, ogto[q] = w; }
  }
  int16_t *subV = fw_s->J, *subT = fw_s->I;  // (fw_near/fw_shorten use the other arrays)
  FwGrid all;
  bool all_made = false;
  for (int w = 0; w < nn; w++) {
    int sm = 0, sn = 0;
    for (int k = 0; k < m; k++) if (ogto[vg_of[k]] == w) subV[sm++] = vI[k];
    for (int k = 0; k < n; k++) if (tg_of[k] == w) subT[sn++] = tI[k];
    if (!sm) {  // (none of the old ones near it: its dots come out of the nearest dot of all)
      if (!all_made && m) fw_grid(all, fw_gh, fw_gl, fw_s->gi, vI, m, R.vx, R.vy), all_made = true;
      for (int k = 0; k < sn; k++) R.sp_i[R.nsp] = subT[k], R.sp_j[R.nsp++] = m ? fw_grid_find(all, R.tx[subT[k]], R.ty[subT[k]], false) : -1;
      continue;
    }
    if (inner_short) {  // (inside a word: the nearest, then the swaps shorten the paths)
      int16_t *sv = fw_s->sv, *st2 = fw_s->st2;
      memcpy(sv, subV, sm * 2), memcpy(st2, subT, sn * 2);
      fw_near(R, sv, sm, st2, sn);
      fw_shorten(R, sv, sm);
      all_made = false;  // (the grid's arrays were used again)
    } else {
      for (int k = 0; k < sm; k++) fw_s->kv[subV[k]] = R.vx[subV[k]] + 0.04f * R.vy[subV[k]];
      for (int k = 0; k < sn; k++) fw_s->kt[subT[k]] = R.tx[subT[k]] + 0.04f * R.ty[subT[k]];
      fw_rank(R, subV, sm, subT, sn, fw_s->kv, fw_s->kt);
    }
  }
}
// who goes where: word to word — inside a word by order (x + 0.04 y) or by the shortest paths
static void fw_pair(int pair, FwMatch &R, int16_t *vI, int m, int16_t *tI, int n) {
  fw_elems(R, vI, m, tI, n, pair == FP_ELEMS_SHORT);
}

// ================= The flights =================
static float fw_dur(int mode) {
  switch (mode) {
    case FM_SWARM: return 1.1f + 0.3f * fw_rnd();
    case FM_WAVE: return 1;
    case FM_SPRING: return 0.92f;
    case FM_TOGETHER: return 0.68f;
    case FM_DISSOLVE: return 0.7f;
    case FM_SOFT: return 0.85f;
    default: return 0.78f;
  }
}
// a dot to a place (or, leave — towards it, fading); from — the dot it comes out of. A dot already on its way carries on
// at once (its flight starts from where it is, with its speed: no jump back, no stop)
static void fw_fly(FwRun &M, int pid, FwT *to, int from, bool leave, float delay, float D, const FwOpt &o, int mode) {
  FwP &p = M.p[pid];
  if (pid + 1 > M.hi) M.hi = pid + 1;
  const bool moving = p.fl == 2 || (p.fl == 1 && p.moving);
  if (!p.src && !p.fl && p.host >= 0 && p.host != pid) p.x = M.p[p.host].x, p.y = M.p[p.host].y;  // (hidden: not stepped)
  if (leave) p.tg = nullptr;
  else p.tg = to, to->pid = pid;
  M.flag[pid] = (M.flag[pid] & ~(FF_STILL | FF_TG)) | FF_FL | (leave ? 0 : FF_TG);
  if (from >= 0 && p.a > 13) from = -1;
  p.fl = 1, p.mode = mode, p.leave = leave, p.to = to, p.from = from, p.moving = moving, p.inplace = 0, p.ghost = 0;
  p.t = M.t + (moving ? 0 : delay), p.dur = fw_q8(D * fw_dur(mode), 100);
  p.curl = (int8_t)fw_q((fw_rnd() - 0.5f) * 2, 100), p.lift = (int8_t)fw_q((20 + 25 * fw_rnd()) * (o.local ? 0.4f : 1), 1);
  p.push = o.local ? 0 : (int8_t)fw_q(o.dir * (30 + 30 * fw_rnd()), 1), p.side = fw_rnd() < 0.5f;
}
static void fw_fade(FwRun &M, int pid, uint8_t mode = FM_WAVE) {  // nowhere to go: it fades where it is
  FwP &p = M.p[pid];
  const bool moving = p.fl == 2 || (p.fl == 1 && p.moving);
  p.tg = nullptr, p.fl = 1, p.mode = mode, p.leave = 1, p.to = nullptr, p.from = -1, p.moving = moving, p.inplace = 0, p.ghost = 0;
  M.flag[pid] = (M.flag[pid] & ~(FF_STILL | FF_TG)) | FF_FL;
  p.t = M.t, p.dur = 50, p.lift = p.push = p.curl = 0;
}
// The dots V (their old groups in fw_s->vg) to the places T: the chosen pairing, then each its flight
// The job of one screen: its problems (a slot's dots to its places; all the rest), the settings it was asked with, its
// plan. One at a time (the scratch is one): a screen asked for meanwhile waits (FwRun.pend). state: 0 — free, 1 — being
// matched (the worker), 2 — planned (the frame task sets the dots off, a few ms a frame)
struct FwProb { int v0, nv, t0, nt; };
struct FwJob {
  volatile int state;
  FwRun *M;
  FwOpt o;
  int mode, pair;
  float D, speed;
  int nprob, nv, nt, nplan, applied, c0, c1;
  FwProb prob[FW_GRP + 1];
  float path;
  int np;
  uint32_t t0, work_us;
};
static FwJob fw_job;
static inline bool fw_busy() { return fw_job.state != 0; }
static void fw_job_begin(FwRun &M, const FwOpt &o) {
  FwJob &J = fw_job;
  J.M = &M, J.o = o, J.mode = o.fm ? o.fm - 1 : M.fly, J.pair = M.pair, J.D = o.local ? 0.62f : 1.05f, J.speed = M.mspeed > 0.1f ? M.mspeed : 1;
  J.nprob = J.nv = J.nt = J.nplan = J.applied = J.c0 = J.c1 = J.np = 0, J.path = 0;
}
static void fw_job_add(const int16_t *V, FwG *const *G, int m, FwT *const *T, int n) {
  FwJob &J = fw_job;
  if (J.nprob >= FW_GRP + 1 || (!m && !n)) return;
  FwProb &P = J.prob[J.nprob++];
  P.v0 = J.nv, P.t0 = J.nt;
  for (int k = 0; k < m && J.nv < FW_MAX; k++) fw_s->jv[J.nv] = V[k], fw_s->jvg[J.nv++] = G[k];
  for (int i = 0; i < n && J.nt < FW_MAX * 2; i++) fw_s->jt[J.nt++] = T[i];
  P.nv = J.nv - P.v0, P.nt = J.nt - P.t0;
}
static inline void fw_plan_put(FwT *to, float delay, int pid, int from, uint8_t kind) {
  FwJob &J = fw_job;
  if (J.nplan < FW_MAX * 3) fw_s->plan[J.nplan++] = {to, delay, (int16_t)pid, (int16_t)from, kind};
}
// (a delete: the count's dots wait for the light — then off, a little apart)
static float fw_wait(const FwOpt &o, const FwT *t, float d) {
  return o.dval > 0 && t->g && t->g->slot == o.dslot ? o.dval + d * 0.3f : d;
}
// The dots V (their old groups in fw_s->vg) to the places T: the chosen pairing, then each its flight — into the plan.
// Runs in the background: where a dot is now is read as it is (a float a time: whole)
static void fw_plan_match(FwRun &M, const int16_t *V, int m, FwT *const *T, int n, const FwOpt &o, int mode, int pair) {
  FwMatch R = {m, n, fw_s->vx, fw_s->vy, fw_s->tx, fw_s->ty, fw_s->to, fw_s->toward, fw_s->sp_i, fw_s->sp_j, 0};
  FwL L;
  for (int j = 0; j < m; j++) R.vx[j] = fw_fx(M.p[V[j]].x), R.vy[j] = fw_fx(M.p[V[j]].y), R.to[j] = -1, R.toward[j] = -2;
  for (int i = 0; i < n; i++) fw_live(M, *T[i], M.t, L), R.tx[i] = L.x, R.ty[i] = L.y, fw_s->T[i] = T[i];
  if (!n) { for (int j = 0; j < m; j++) fw_plan_put(nullptr, 0, V[j], -1, FJ_FADE); return; }
  // who goes where (a clock digit to its digit — always by order, the wave's)
  int16_t *vI = fw_s->vI, *tI = fw_s->tI;
  for (int j = 0; j < m; j++) vI[j] = j;
  for (int i = 0; i < n; i++) tI[i] = i;
  if (o.local) {
    for (int j = 0; j < m; j++) fw_s->kv[j] = mode == FM_SWARM ? fw_rnd() : R.vx[j] + 0.04f * R.vy[j];
    for (int i = 0; i < n; i++) fw_s->kt[i] = mode == FM_SWARM ? fw_rnd() : R.tx[i] + 0.04f * R.ty[i];
    fw_rank(R, vI, m, tI, n, fw_s->kv, fw_s->kt);
  } else
    fw_pair(pair, R, vI, m, tI, n);
  // when each sets off: the wave by x the finger's way; the calm ones a little apart
  float minX = 1e9f, maxX = -1e9f;
  for (int i = 0; i < n; i++) minX = fminf(minX, R.tx[i]), maxX = fmaxf(maxX, R.tx[i]);
  const float span = fmaxf(1, maxX - minX), dk = o.local ? 0.4f : 1;
  auto delay = [&](int i, float dist) -> float {
    const float sweep = (o.dir > 0 ? maxX - R.tx[i] : R.tx[i] - minX) / span;
    switch (mode) {
      case FM_WAVE: return dk * 0.5f * sweep;
      case FM_SWARM: return dk * fw_rnd() * 0.38f / fw_job.speed;
      case FM_GLIDE: case FM_STREAM: case FM_DIM: return dk * 0.2f * sweep;
      case FM_SOFT: return dk * fw_rnd() * 0.08f;
      case FM_NEARFIRST: return dk * 0.35f * fminf(1, dist / 160);
      case FM_AGENT: return fw_rnd() * 0.5f / fw_job.speed;
      case FM_FADEIN: case FM_RISE: case FM_COND: return (R.tx[i] - minX) * (1 / 420.0f);  // (letter by letter)
      default: return 0;
    }
  };
  FwJob &J = fw_job;
  for (int j = 0; j < m; j++) {
    const int i = R.to[j];
    if (i >= 0) {
      const float dist = fw_hypot(R.tx[i] - R.vx[j], R.ty[i] - R.vy[j]);
      fw_plan_put(T[i], fw_wait(o, T[i], delay(i, dist)), V[j], -1, FJ_FLY);
      if (!o.local) J.path += dist, J.np++;
    } else if (R.toward[j] >= 0) fw_plan_put(T[R.toward[j]], delay(R.toward[j], 0), V[j], -1, FJ_LEAVE);
    else fw_plan_put(nullptr, 0, V[j], -1, FJ_FADE);
  }
  // the places left: hidden dots come out of their neighbours (which hidden dot — when it sets off)
  for (int g = 0; g < R.nsp; g++) {
    const int i = R.sp_i[g], j = R.sp_j[g], from = j >= 0 && !o.inplace ? V[j] : -1;
    const float dist = from >= 0 ? fw_hypot(R.tx[i] - fw_fx(M.p[from].x), R.ty[i] - fw_fx(M.p[from].y)) : 0;
    fw_plan_put(T[i], fw_wait(o, T[i], delay(i, dist)), -1, from, FJ_SPAWN);
  }
}
// The worker: every problem of the job, one after another
static void fw_job_work() {
  FwJob &J = fw_job;
  const uint32_t t0 = micros();
  for (int q = 0; q < J.nprob; q++) {
    const FwProb &P = J.prob[q];
    for (int k = 0; k < P.nv; k++) fw_s->vg[k] = fw_s->jvg[P.v0 + k];
    fw_plan_match(*J.M, fw_s->jv + P.v0, P.nv, fw_s->jt + P.t0, P.nt, J.o, J.mode, J.pair);
  }
  J.work_us = micros() - t0;
}
static void fw_pre_work() {
  for (int k = 0; k < fw_pre.n; k++) {
    FwWant &w = fw_pre.w[k];
    if (w.g) continue;
    w.g = fw_sample(*fw_pre.L, w.it, w.key);
  }
}
#ifndef __EMSCRIPTEN__
// On the other core (the frame task is on core 1; core 0 draws half of each band, at priority 10, and has the radio —
// both take it over at once): a screen's matching no longer stops the frames
static TaskHandle_t fw_worker_h;
static void fw_worker(void *) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    for (;;) {
      if (fw_job.state == 1) {  // (a screen asked for first)
        fw_job_work();
        __sync_synchronize();
        fw_job.state = 2;
      } else if (fw_pre.state == 1) {
        fw_pre_work();
        __sync_synchronize();
        fw_pre.state = 2;
      } else
        break;
    }
  }
}
static void fw_wake_worker() {
  if (!fw_worker_h) xTaskCreatePinnedToCore(fw_worker, "flow_match", 6144, nullptr, 2, &fw_worker_h, 0);
  if (fw_worker_h) __sync_synchronize(), xTaskNotifyGive(fw_worker_h);
}
#endif
// A dropped group freed (q — its index in the list; -1 — the oldest): no dot points into it. Only a dot on its way can
// (one landed sits on a place of the picture, one faded — nowhere); their flags say which, the rest are not read
static void fw_evict(FwRun &M, int q) {
  if (q < 0) {
    q = 0;
    for (int i = 1; i < M.ndying; i++) if ((int32_t)(M.dying[i]->dead - M.dying[q]->dead) < 0) q = i;
  }
  FwG *g = M.dying[q];
  const FwT *a = g->t, *z = g->t + g->n;
  for (int k = 0; k < M.hi; k++) {
    if (!(M.flag[k] & FF_FL)) continue;
    FwP &p = M.p[k];
    if (p.src >= a && p.src < z) p.src = nullptr, M.flag[k] &= ~FF_CT;
    if (p.tg >= a && p.tg < z) p.tg = nullptr, M.flag[k] &= ~FF_TG;
    if (p.to >= a && p.to < z) p.to = nullptr, M.flag[k] &= ~FF_CT;
  }
  fw_group_free(g);
  M.dying[q] = M.dying[--M.ndying];
}
// The next picture: its groups the current has stay (their dots too); the dropped give their dots back — first to the
// same slot (a digit to its digit), the rest all together; hidden dots ride visible ones
static void fw_hide_on_visible(FwRun &M) {
  int16_t *seen = fw_s->ids;
  int ns = 0;
  for (int k = 0; k < M.hi; k++) if (M.flag[k] & FF_TG) seen[ns++] = k;
  if (ns)
    for (int k = 0; k < M.hi; k++) if (!(M.flag[k] & (FF_TG | FF_FL))) M.p[k].host = seen[(int)(fw_rnd() * ns) % ns];
}
static void fw_apply(FwRun &M, FwBuild &b, const FwOpt &o) {
  if (!o.local) fw_hide_on_visible(M);  // (the seconds' rebuild: a digit into its digit — no hidden dot comes out)
  fw_job_begin(M, o);
  int16_t *V = fw_s->V;
  int nrel = 0;
  const uint32_t now = halo_ms();
  for (int q = 0; q < M.ncur; q++) {
    FwG *g = M.cur[q];
    bool kept = false;
    for (int w = 0; w < b.n && !kept; w++) kept = b.out[w] == g;
    if (kept) continue;
    for (int i = 0; i < g->n; i++)
      if (g->t[i].pid >= 0 && nrel < FW_MAX) V[nrel] = g->t[i].pid, fw_s->vslot[nrel] = g->slot, fw_s->relg[nrel] = g, nrel++, g->t[i].pid = -1;
    g->dead = now ? now : 1;
    if (M.ndying >= FW_DYING) fw_evict(M, -1);  // (full: the oldest goes)
    M.dying[M.ndying++] = g;
  }
  // the new groups' places, by slot
  memset(fw_s->vused, 0, nrel);
  int16_t *sub = fw_s->J;
  FwT **need = fw_s->need, **restT = fw_s->restT;
  int nrest = 0;
  for (int w = 0; w < b.n; w++) {
    FwG *g = b.out[w];
    bool old = false;
    for (int q = 0; q < M.ncur && !old; q++) old = M.cur[q] == g;
    if (old) continue;
    bool done_slot = false;  // (another new group of this slot was matched with it already)
    for (int w2 = 0; w2 < w && !done_slot; w2++) {
      if (b.out[w2]->slot != g->slot || b.out[w2] == g) continue;
      bool held = false;  // (one kept from before was matched with nothing: a second part of a kind had no dots)
      for (int q = 0; q < M.ncur && !held; q++) held = M.cur[q] == b.out[w2];
      done_slot = !held;
    }
    if (done_slot) continue;
    int nt = 0;
    for (int w2 = w; w2 < b.n; w2++) {
      FwG *h = b.out[w2];
      if (h->slot != g->slot) continue;
      bool hold = false;
      for (int q = 0; q < M.ncur && !hold; q++) hold = M.cur[q] == h;
      if (hold) continue;
      for (int i = 0; i < h->n && nt < FW_MAX; i++) need[nt++] = &h->t[i];
    }
    int ns = 0;
    for (int k = 0; k < nrel; k++) if (!fw_s->vused[k] && fw_s->vslot[k] == g->slot) sub[ns++] = k, fw_s->vused[k] = 1;
    if (ns) {
      int16_t *sp = fw_s->sp;
      FwG **svg = fw_s->svg;
      for (int k = 0; k < ns; k++) sp[k] = V[sub[k]], svg[k] = fw_s->relg[sub[k]];
      fw_job_add(sp, svg, ns, need, nt);
    } else
      for (int i = 0; i < nt && nrest < FW_MAX; i++) restT[nrest++] = need[i];
  }
  int nr = 0;
  int16_t *restV = fw_s->restV;
  FwG **restG = fw_s->restG;
  for (int k = 0; k < nrel; k++) if (!fw_s->vused[k]) restV[nr] = V[k], restG[nr++] = fw_s->relg[k];
  fw_job_add(restV, restG, nr, restT, nrest);
  memcpy(M.cur, b.out, sizeof(FwG *) * b.n), M.ncur = b.n;
}

// ================= A dot each frame =================
static inline bool fw_still_place(const FwT *t) { return !t || (t->kind == FK_STATIC && !t->bl); }
// its place: from the dot while it is still (FF_CT); else read — and kept, when it is a still one
static inline __attribute__((always_inline)) void fw_cache(FwRun &M, int k, FwP &p, const FwT *t, const FwL &L) {
  if (!t || !fw_still_place(t)) { M.flag[k] &= ~FF_CT; return; }
  p.tx = fw_q(L.x, FW_XS), p.ty = fw_q(L.y, FW_XS), p.tr = fw_q8(L.r, FW_RS), p.ta = fw_q8(L.a, 255), p.tc = t->c, p.plain = t->pl;
  M.flag[k] |= FF_CT;
}
static inline __attribute__((always_inline)) void fw_place_of(FwRun &M, int k, FwP &p, const FwT *t, FwL &L) {
  if (M.flag[k] & FF_CT) {
    L.x = fw_fx(p.tx), L.y = fw_fx(p.ty), L.r = p.tr * (1 / FW_RS), L.a = p.ta * (1 / 255.0f);
    return;
  }
  fw_live(M, *t, M.t, L);
  fw_cache(M, k, p, t, L);
}
static inline __attribute__((always_inline)) void fw_rest(FwRun &M, int k, FwP &p) {
  if (p.src) {
    if (M.flag[k] & FF_CT) return;  // (on a still place: there already)
    FwL L;
    fw_live(M, *p.src, M.t, L);
    p.x = fw_q(L.x, FW_XS), p.y = fw_q(L.y, FW_XS);
    if (fw_soft_kind(p.src->kind)) {  // (the agent's: its light and size ease to the place's — never snapped)
      const float e = fminf(1, 12 * (M.t - M.last_t) + 0.02f), A = p.a * (1 / 255.0f), R = p.r * (1 / FW_RS);
      p.a = fw_q8(A + (L.a - A) * e, 255), p.r = fw_q8(R + (L.r - R) * e, FW_RS);
    } else p.r = fw_q8(L.r, FW_RS), p.a = fw_q8(L.a, 255);
    fw_cache(M, k, p, p.src, L);
    return;
  }
  if (p.host >= 0) p.x = M.p[p.host].x, p.y = M.p[p.host].y;
  p.a = 0, p.r = 0;
}
// landed: on its place (or, faded out, hidden — riding the dot of the place it went towards)
static inline __attribute__((always_inline)) void fw_land(FwRun &M, int k, FwP &p) {
  p.fl = 0, p.ghost = 0, M.flag[k] &= ~FF_FL;
  if (p.leave) {
    p.src = nullptr, p.host = p.to && p.to->pid >= 0 ? p.to->pid : p.host, M.flag[k] &= ~FF_CT, p.vx = p.vy = 0;
    return fw_rest(M, k, p);
  }
  p.src = p.to, p.vx = p.vy = 0;
  if (M.flag[k] & FF_CT) p.x = p.tx, p.y = p.ty, p.r = p.tr, p.a = p.ta;
  else fw_rest(M, k, p);
}
// every dot on its way — landed at once (Always On: no time passes there)
static void fw_land_all(FwRun &M) {
  for (int k = 0; k < M.hi; k++) {
    FwP &p = M.p[k];
    if (!p.fl) continue;
    M.flag[k] &= ~FF_STILL;
    if (p.fl == 1) M.flag[k] &= ~FF_CT;  // (it had not set off: its place is read anew)
    fw_land(M, k, p);
  }
}
// The light flight (the user's choice, 27 Nov 2026: the stand's timed curves cost ~1400 cycles a flying dot — 43–51
// frames with ~3500 of them): a spring pulls each dot to its place — its speed is the dot's own, so an interrupted
// flight carries on by itself; the ten flights are springs (how stiff, how damped) and a kick at the start (the wave —
// up and the finger's way, the swarm — sideways, the stream — a little sideways, the soft landing — towards it; dim — it
// dims while fast; dissolve — a far one fades here and comes up there). Brightness and size ease to the place's
//                              glide together spring soft  stream dim  nearfirst dissolve wave  swarm
static const float FW_SK[10] = {64,   64,      121,   64,   64,    64,  64,       64,      64,   49};     // 1/s²
static const float FW_SD[10] = {16,   16,      9.9f,  20.8f, 16,   16,  16,       16,      11.2f, 15.4f}; // 1/s
// (the swarm — the one the watch uses now: ζ 1.1, no overshoot; was 8.4 — it came together, then sprang back a little)
static HALO_TLS int fw_ns;  // (dots set off this frame: each core counts its own)
static inline __attribute__((always_inline)) void fw_step(FwRun &M, int id, float dt) {
  FwP &p = M.p[id];
  if (!p.fl) return fw_rest(M, id, p);
  if (p.fl == 1) {
    if (M.t < p.t) return fw_rest(M, id, p);
    p.fl = 2, fw_ns++;
    M.flag[id] &= ~FF_CT;  // (from now on: the place it goes to)
    FwL L;
    if (p.to) fw_place_of(M, id, p, p.to, L);
    else L = {fw_fx(p.x), fw_fx(p.y), p.r * (1 / FW_RS), 0};
    if (p.inplace) {
      p.x = fw_q(L.x, FW_XS), p.y = fw_q(L.y, FW_XS), p.a = 0, p.vx = p.vy = 0;
      if (p.mode == FM_RISE) p.y = fw_q(L.y + 8, FW_XS);  // (the agent's words: up from below, out of a haze, grown)
      else if (p.mode == FM_COND) {
        const float an = fw_rnd() * 2 * HALO_PI, rr = 8 + 16 * fw_rnd();
        p.x = fw_q(L.x + fw_cos(an) * rr, FW_XS), p.y = fw_q(L.y + fw_sin(an) * rr * 0.7f, FW_XS);
      } else if (p.mode == FM_FADEIN) p.r = fw_q8(L.r * 0.35f, FW_RS);
    } else if (p.from >= 0) {
      const FwP &h = M.p[p.from];
      p.x = h.x, p.y = h.y, p.r = (uint8_t)(h.r * 0.6f), p.a = 0, p.vx = p.vy = 0;
    }
    const float dx = L.x - fw_fx(p.x), dy = L.y - fw_fx(p.y), d = fmaxf(1, fw_hypot(dx, dy));
    float kx = 0, ky = 0;
    switch (p.mode) {
      case FM_WAVE: kx = -p.push * 20.0f, ky = -p.lift * 20.0f; break;
      case FM_SWARM: { const float c = p.curl * 0.08f * fminf(150, d * 0.7f) * M.mspeed; kx = -dy / d * c, ky = dx / d * c; break; }
      case FM_STREAM: { const float c = fminf(8, d * 0.08f) * (p.side ? 6 : -6); kx = -dy / d * c, ky = dx / d * c; break; }
      case FM_SOFT: kx = dx * 3, ky = dy * 3; break;
      case FM_AGENT: { const float c = p.curl * 0.03f * fminf(150, d * 0.7f); kx = -dy / d * c, ky = dx / d * c; break; }
      case FM_GHOST: {  // (a deleted one's light: up and the finger's way, then round into the bell — Glow's kick)
        const float k = M.mspeed * 0.5f;
        kx = (p.push > 0 ? -160 : p.push < 0 ? 160 : 0) * k, ky = -260 * k;
        break;
      }
      default: break;
    }
    if (p.mode < FM_AGENT) kx += dx * M.mv0, ky += dy * M.mv0;  // (the "start" slider: a push towards its place)
    if (kx || ky) p.vx = fw_q(p.vx * (1 / FW_VS) + kx, FW_VS), p.vy = fw_q(p.vy * (1 / FW_VS) + ky, FW_VS);
    p.fa = p.mode == FM_DISSOLVE && d > 36 && !p.inplace && p.from < 0 ? 1 : 0;  // (far: out here, in there)
  }
  FwL L;
  if (p.to) fw_place_of(M, id, p, p.to, L);
  else L = {fw_fx(p.x), fw_fx(p.y), p.r * (1 / FW_RS), 0};
  const float ta = p.leave || !p.to ? 0 : L.a, tr = p.leave ? L.r * 0.5f : L.r;
  float X = fw_fx(p.x), Y = fw_fx(p.y), VX = p.vx * (1 / FW_VS), VY = p.vy * (1 / FW_VS), A = p.a * (1 / 255.0f),
        R = p.r * (1 / FW_RS);
  if (p.fa == 1) {  // (dissolving: it fades where it is, then is there)
    A -= 8 * dt, VX = VY = 0;
    if (A <= 0.02f) X = L.x, Y = L.y, A = 0, p.fa = 2;
  } else {
    const bool soft = p.mode >= FM_AGENT;  // (the agent's: a soft spring, just over critical — it eases in)
    const float K = soft ? 110 : M.mk, D = soft ? 22 : M.md, ex = L.x - X, ey = L.y - Y;  // (the sliders' spring: speed, end)
    VX += (K * ex - D * VX) * dt, VY += (K * ey - D * VY) * dt;
    X += VX * dt, Y += VY * dt;
    // (past its place on an axis — it stops there: nothing springs back, however fast it came — an interrupted flight)
    if ((ex > 0 && X > L.x) || (ex < 0 && X < L.x)) X = L.x, VX = 0;
    if ((ey > 0 && Y > L.y) || (ey < 0 && Y < L.y)) Y = L.y, VY = 0;
    float tA = ta;
    if (p.mode == FM_DIM) tA *= 1 - 0.6f * fminf(1, (fabsf(VX) + fabsf(VY)) * (1 / 400.0f));
    if (p.ghost)  // (a light, not the icon: 0.6 of it at once, gone between 22 and 55 % of its flight — Glow's)
      A = p.fr * (1 / 255.0f) * (1 - fw_smooth(0.22f, 0.55f, (M.t - p.t) * M.mspeed * 0.5f));
    else
      A += (tA - A) * fminf(1, (p.mode >= FM_AGENT ? (p.leave ? 2.2f : p.mode >= FM_FADEIN ? 3.2f : 5) : (p.leave ? 6 : 7) * M.mspeed) * dt);
  }
  R += (tr - R) * fminf(1, (p.mode >= FM_FADEIN ? 4 : 8 * M.mspeed) * dt);
  // (the agent's slow easing: its last bit is below the dot's own step — 1/255 of light, 1/24 px — and stood still
  // there for ever, never landing: 2600 dots "flying" a minute later. That last bit, unseen, is taken at once)
  // (and a step at least a frame — 30 Nov 2026: going out at 2.2/s, 60 frames a second, the step stays under half of
  // 1/255 below 14/255 — the dropped words' dots stood at 13/255 for ever, "flying"; stacked where a word went out again
  // and again, a ghost of the word stayed on the screen. The size the same: stood 0.12–0.31 px off its place's)
  if (p.mode >= FM_AGENT) {
    const float tA = p.leave || !p.to ? 0 : L.a;
    if (fabsf(tA - A) < 0.02f && p.fa != 1 && !p.ghost) A = tA;
    if (fabsf(tr - R) < 0.12f) R = tr;
    if (p.fa != 1 && !p.ghost && fw_q8(A, 255) == p.a && fabsf(tA - A) * 255 > 0.5f) A = (p.a + (tA > A ? 1 : -1)) * (1 / 255.0f);
    if (fw_q8(R, FW_RS) == p.r && fabsf(tr - R) * FW_RS > 0.5f) R = (p.r + (tr > R ? 1 : -1)) * (1 / FW_RS);
  }
  // there: on its place, still, as bright (or, going out, gone)
  // (a moving place — the weather's rain, rays, wind — never stands still: near enough, the dot then rides it exactly)
  const bool sk = p.to && !p.leave && fw_soft_kind(p.to->kind);  // (the agent's: from 1 px — its light then eases, fw_rest)
  if ((!sk && fabsf(L.x - X) < 0.35f && fabsf(L.y - Y) < 0.35f && fabsf(VX) + fabsf(VY) < 6 && fabsf(A - ta) < (p.to && fw_light_kind(p.to->kind) ? 1 : 0.012f) &&
       fabsf(R - tr) < 0.03f) || (sk && fabsf(L.x - X) < 1 && fabsf(L.y - Y) < 1) || (!p.to && A < 0.012f) || (p.ghost && A < 0.012f && M.t - p.t > 0.1f) ||
      (p.to && !p.leave && fw_moving_kind(p.to->kind) && fabsf(L.x - X) < 26 && fabsf(L.y - Y) < 26))
    return fw_land(M, id, p);  // (a light gone out: hidden, riding the bell's dot it flew to)
  const int16_t nx = fw_q(X, FW_XS), ny = fw_q(Y, FW_XS), nvx = fw_q(VX, FW_VS), nvy = fw_q(VY, FW_VS);
  const uint8_t na = fw_q8(A, 255), nr = fw_q8(R, FW_RS);
  // (a step smaller than its numbers hold: it would stand there "flying" for ever — at a slow Motion, or at an even 60 a
  // second; "Confirmed" stayed till it was swiped away)
  if (dt > 0.004f && !p.ghost && p.fa != 1 && nx == p.x && ny == p.y && nvx == p.vx && nvy == p.vy && na == p.a && nr == p.r)
    return fw_land(M, id, p);
  p.x = nx, p.y = ny, p.vx = nvx, p.vy = nvy, p.a = na, p.r = nr;
}

// ================= The screens =================
static FwBuild fw_b;  // (one picture at a time; not on the frame task's stack)
static void fw_show_now(FwRun &M, const FaceLayer &L, const FwScreen &sc, const FwOpt &o);
// The plan set off: as many as `budget` µs allow this frame (3000 flights ~12 ms — over three or four frames: their own
// delays are longer). All set off — hidden dots ride visible ones; a screen asked for meanwhile comes next
static void fw_job_apply(FwRun &M, const FaceLayer &L, uint32_t budget) {
  FwJob &J = fw_job;
  const uint32_t t0 = micros();
  int n = 0;
  while (J.applied < J.nplan) {
    if ((++n & 31) == 0 && micros() - t0 > budget) break;
    const FwPlan &e = fw_s->plan[J.applied++];
    if (e.kind == FJ_FLY || e.kind == FJ_LEAVE) fw_fly(M, e.pid, e.to, -1, e.kind == FJ_LEAVE, e.delay, J.D, J.o, J.mode);
    else if (e.kind == FJ_FADE) fw_fade(M, e.pid, J.mode >= FM_AGENT ? J.mode : FM_WAVE);  // (the agent's: slowly)
    else {  // a hidden dot comes out (one riding inside the picture first, then one fading out)
      int k = -1;
      for (; J.c0 < FW_MAX && k < 0; J.c0++) if (!(M.flag[J.c0] & (FF_TG | FF_FL))) k = J.c0;
      for (; J.c1 < FW_MAX && k < 0; J.c1++) if ((M.flag[J.c1] & (FF_TG | FF_FL)) == FF_FL) k = J.c1;
      if (k < 0) continue;
      fw_fly(M, k, e.to, e.from, false, e.delay, J.D, J.o, J.mode);
      if (J.o.inplace) M.p[k].inplace = 1;
    }
  }
  fw_tm[4] += micros() - t0, fw_tm[5]++;
  if (J.applied < J.nplan) return;
  if (!J.o.local) {
    fw_hide_on_visible(M);
    if (J.np) M.last_path = J.path / J.np;
    M.ap[2] = J.work_us, M.ap[3] = (micros() - J.t0) / 1000;
    for (int k = 0; k < 4; k++) M.ap_max[k] = M.ap[k] > M.ap_max[k] ? M.ap[k] : M.ap_max[k];
  }
  J.state = 0;
  if (M.pend) M.pend = M.pend_local = false, fw_show_now(M, L, M.scr, M.pend_o);
  else if (M.pend_local) {
    M.pend_local = false;
    if (M.scr.s == FS_FACE || M.scr.s == FS_PANEL || M.scr.s == FS_LUMA) {  // (the panel: a tap on Mute during its own flight)
      const FwOpt lo = {true, false, 0};
      fw_show_now(M, L, M.scr, lo);
    }
  }
}
// A screen: built (its groups — kept, taken back or sampled), its dots given back, the job matched — in the background
// (the seconds' and the page's — at once) — and set off from the next frames
static void fw_show_now(FwRun &M, const FaceLayer &L, const FwScreen &sc, const FwOpt &o) {
  const uint32_t t0 = micros();
  fw_build(M, L, sc, fw_b);
  const uint32_t t1 = micros();
  fw_apply(M, fw_b, o);
  FwJob &J = fw_job;
  J.t0 = t0;
  if (!o.local) M.ap[0] = t1 - t0, M.ap[1] = micros() - t1;
#ifndef __EMSCRIPTEN__
  if (!o.local && !fc_calm) {  // (Always On: matched here and now — the board sleeps right after this frame)
    J.state = 1;
    fw_wake_worker();
    if (fw_worker_h) return;
  }
#endif
  // Matched here: busy, but not 1 — the worker, awake for its look-ahead, would take the same job up too (both on it)
  J.state = 3;
  fw_job_work();
  J.state = 2;
  fw_job_apply(M, L, 0xFFFFFFFFu);
}
static FwScreen fw_sc(uint8_t s, int n = 0, const char *label = nullptr) { FwScreen sc = {s, (uint8_t)n, label}; return sc; }
static FwOpt fw_opt(int dir, bool inplace = false) { FwOpt o = {false, inplace, dir}; return o; }
// What was sampled ahead: kept with the dropped groups (one the build made meanwhile — the same key — wins)
static void fw_pre_take(FwRun &M, uint32_t now) {
  for (int k = 0; k < fw_pre.n; k++) {
    FwG *g = fw_pre.w[k].g;
    if (!g) continue;
    if (fw_peek(M, g->key)) { fw_group_free(g); continue; }
    g->dead = now ? now : 1;
    if (M.ndying >= FW_DYING) fw_evict(M, -1);
    M.dying[M.ndying++] = g;
  }
  fw_pre.n = 0, fw_pre.state = 0;
}
// The watch still: the next of the screens a finger may open looked at (a dry build); its words not made yet go to the
// background task. A screen then comes without sampling in the frame (a note's words took 37 ms: two frames lost)
static FwBuild fw_pb;
static void fw_pre_step(FwRun &M, const FaceLayer &L, uint32_t now) {
  const char *const DONE[3] = {fw_nbtn(0, 0), fw_nbtn(1, 0), fw_nbtn(1, 1)};
  const int i = M.pre_i;
  const FwScreen sc = M.face == FW_LUMA ? fw_sc(FS_LUMA, i % LU_COUNT) : i == 0 ? fw_sc(FS_FACE) : i <= 3 ? fw_sc(FS_NOTE, i - 1) : i <= 6 ? fw_sc(FS_MENU, i - 4)
                    : i <= 9 ? fw_sc(FS_DONE, 0, DONE[i - 7]) : i <= 11 ? fw_sc(i == 10 ? FS_GONE : FS_EMPTY) : fw_sc(FS_PANEL);
  M.pre_i = (i + 1) % (M.face == FW_LUMA ? LU_COUNT : 13);  // (the panel too: its words ready before a swipe opens it)
  if (!fw_pre.w) fw_pre.w = (FwWant *)heap_caps_calloc(FW_WANT, sizeof(FwWant), MALLOC_CAP_SPIRAM);
  fw_pre.n = 0;
  fw_build(M, L, sc, fw_pb, true);
  if (fw_pre.n) {
    fw_pre.M = &M, fw_pre.L = &L, fw_pre.state = 1;
#ifdef __EMSCRIPTEN__
    fw_pre_work(), fw_pre.state = 2;
#else
    fw_wake_worker();
#endif
  } else if (M.pre_i == 0)
    M.pre_at = now + 5000;
}
static void fw_show(FwRun &M, const FaceLayer &L, FwScreen sc, FwOpt o) {
  if (!o.local) M.home_at = 0;  // (another screen: not back to the face by itself)
  if (!o.local && (sc.s != M.scr.s || o.dir)) M.dvx += -o.dir * 150, M.dvy += o.dir ? 0 : sc.s == FS_FACE ? -135 : 135;  // (the background's drift)
  M.scr = sc;  // (what the gestures go by: the screen asked for, even while the one before is still being matched)
  if (fw_busy()) {
    if (o.local) M.pend_local = true;
    else M.pend = true, M.pend_o = o;
    return;
  }
  fw_show_now(M, L, sc, o);
}
#define FW_HOME_S 1.8f  // "no notifications" stays this long, then the face again (as a swipe up; Glow's SF_HOME_S)
static void fw_refill(FwRun &M) { M.nunread = 3; for (int k = 0; k < 3; k++) M.unread[k] = k; }
// The notifications are a demo and go round (29 Nov 2026, the user's word): all deleted — the face, and the next swipe
// down brings the same three back (refilled as the face comes: the screens ahead are sampled with their count then)
static void fw_open_notes(FwRun &M, const FaceLayer &L, int dir) {
  if (!M.nunread) fw_refill(M);
  fw_show(M, L, fw_sc(FS_NOTE, M.unread[0]), fw_opt(dir));
}
static void fw_face(FwRun &M, const FaceLayer &L) {
  if (!M.nunread) fw_refill(M);
  M.after = 0, fw_show(M, L, fw_sc(FS_FACE), fw_opt(0));
}
static int fw_pos(const FwRun &M, int n) { for (int k = 0; k < M.nunread; k++) if (M.unread[k] == n) return k; return -1; }
// The light of the deleted one (Glow's, shift.h — 29 Nov 2026, the user's word): its icon's dots (or the tick's) fly an
// arc into the bell — up and the finger's way, then round — going out on the way; they hide in the bell's dots. The
// i-th to the i-th, both in the order they were sampled (row by row). False — no icon or no bell on the screen
static bool fw_ghost(FwRun &M, int dir) {
  FwG *ic = nullptr, *bell = nullptr;
  const uint32_t sI = fw_slot("nicon", M.scr.n), sT = fw_slot("tick"), sB = fw_slot("nbi");
  for (int q = 0; q < M.ncur; q++) {
    FwG *g = M.cur[q];
    if (g->slot == sI || g->slot == sT) ic = g;
    else if (g->slot == sB) bell = g;
  }
  if (!ic || !bell || !bell->n) return false;
  int m = 0;
  for (int i = 0; i < ic->n; i++) m += ic->t[i].pid >= 0;
  if (!m) return false;
  FwOpt o = fw_opt(dir);
  for (int i = 0, j = 0; i < ic->n; i++) {
    FwT &t = ic->t[i];
    const int pid = t.pid;
    if (pid < 0) continue;
    t.pid = -1;  // (its icon gives no dots to the next screen: they are the light's)
    FwP &p = M.p[pid];
    const float a = p.a * (1 / 255.0f);
    fw_fly(M, pid, &bell->t[(int)((j++ + 0.5f) * bell->n / m)], -1, true, fw_rnd() * 0.06f, 1, o, FM_GHOST);
    p.ghost = 1, p.fr = fw_q8(a * 0.6f, 255);
  }
  return true;
}
// This one goes: its light flies into the bell, the bell rings as it gets there and the count goes down then; the next
// one flows into its place. The last one: "no notifications" at once, FW_HOME_S on — the face, as a swipe up would
static void fw_delete(FwRun &M, const FaceLayer &L, int dir) {
  M.after = 0;
  const int k = fw_pos(M, M.scr.n);
  if (k >= 0) { for (int q = k; q + 1 < M.nunread; q++) M.unread[q] = M.unread[q + 1]; M.nunread--; }
  const float tk = 2 / (M.mspeed > 0.1f ? M.mspeed : 2);  // (the panel's speed: 200 % — Glow's normal tempo)
  const bool light = !fc_calm && fw_ghost(M, dir);
  FwOpt o = fw_opt(dir, !M.nunread);
  if (light) o.dslot = fw_slot("nbc"), o.dval = 0.24f * tk;
  if (!M.nunread) fw_show(M, L, fw_sc(FS_EMPTY), o), M.home_at = M.t + FW_HOME_S;
  else {
    const int q = k < 0 ? 0 : k >= M.nunread ? M.nunread - 1 : k;
    fw_show(M, L, fw_sc(FS_NOTE, M.unread[q]), o);
  }
  if (light) M.ring_at = M.t + 0.3f * tk;
}
static void fw_press(FwRun &M, const FaceLayer &L, int pill) {  // a button: a tick, a second to read it, then it goes
  fw_show(M, L, fw_sc(FS_DONE, M.scr.n, M.plabel[pill]), fw_opt(0));
  M.after = 1, M.after_wait = 1.0f, M.after_at = -1;
}
static void fw_side(FwRun &M, const FaceLayer &L, int delta) {  // −1 left to right, +1 right to left
  if (M.scr.s != FS_DONE) M.after = 0;  // (the tick goes by itself: without this it stayed)
  if (M.scr.s == FS_FACE) return fw_open_notes(M, L, delta);
  if (M.scr.s != FS_NOTE) return;
  if (delta > 0) return fw_delete(M, L, delta);
  const int k = fw_pos(M, M.scr.n);
  fw_show(M, L, fw_sc(FS_NOTE, M.unread[(k - 1 + M.nunread) % M.nunread]), fw_opt(delta));
}
// the panel: open, drawn again in place (a button, a step: only what changed flies), a button's tap, a slider's drag
static void fw_panel_open(FwRun &M, const FaceLayer &L) { M.after = 0, M.pdrag = -1, fw_show(M, L, fw_sc(FS_PANEL), fw_opt(0)); }
static void fw_panel_redraw(FwRun &M, const FaceLayer &L) {
  const FwOpt lo = {true, false, 0, 0, 0};
  if (M.scr.s == FS_PANEL) fw_show(M, L, M.scr, lo);
}
static void fw_pb_act(FwRun &M, const FaceLayer &L, int id) {
  switch (id) {
    case FP_WIFI: fw_hw_power(0); break;  // (Wi-Fi: the time and the weather now)
    case FP_MUTE: {
      static float before = 0.6f;
      const float v = fw_hw_vol();
      if (v > 0.001f) before = v, fw_hw_vol_set(0);
      else fw_hw_vol_set(before > 0.05f ? before : 0.6f);
      break;
    }
    case FP_AOD: fw_hw_power(2); break;
    case FP_OFF: case FP_LOCK: fw_face(M, L), fw_hw_power(id == FP_OFF ? 3 : 4); return;  // (it wakes on the face)
    case FP_VOL:
      fw_pvol_on = !fw_pvol_on;
#if FW_VOLH
      if (fw_pvol_on) vol_enter(), vol_open();
#endif
      break;
  }
  fw_panel_redraw(M, L);
}
static void fw_panel_tap(FwRun &M, const FaceLayer &L, float x, float y) {
  for (int k = fw_nhit - 1; k >= 0; k--) {
    const FwHit &h = fw_hits[k];
    if (x < h.x0 || x > h.x1 || y < h.y0 || y > h.y1) continue;
    if (h.kind == PH_BTN) return fw_pb_act(M, L, h.id);
    if (h.kind == PH_STEP) {
      fw_hw_bright_set((int)(fw_hw_bright() * 8 + 0.5f + h.d) / 8.0f);
      return fw_panel_redraw(M, L);
    }
  }
}
static void fw_panel_drag(FwRun &M, const FaceLayer &L, float x, float y) {
  if (M.pdrag < 0 || M.pdrag >= fw_nhit) return;
  const FwHit &h = fw_hits[M.pdrag];
  const float v = fw_c01(M.pv0 + ((h.y ? y : x) - M.pp0) / (h.a1 - h.a0));
  const int q = (int)(v * h.n + 0.5f);
  if (q == M.plast) return;
  M.plast = q;
  if (h.id) fw_hw_vol_set(q / (float)h.n);
  else fw_hw_bright_set(q / (float)h.n);
  fw_panel_redraw(M, L);
}
// the agent: its picture again — the phase's (a soft flight: the face into it, the clock moving) or a word more (where it
// stands, as the look's "how the words come" says)
static void fw_ag_show(FwRun &M, const FaceLayer &L, bool words) {
  FwOpt o = {};
  if (words) o.local = true, o.inplace = true, o.fm = (uint8_t)(1 + (M.atx == AT_RISE ? FM_RISE : M.atx == AT_COND ? FM_COND : FM_FADEIN));
  else o.fm = 1 + FM_AGENT;
  fw_show(M, L, fw_sc(FS_AGENT), o);
}
static void fw_ag_phase(FwRun &M, uint8_t ph, float blend) { M.app = M.aph, M.aph = ph, M.abt0 = M.t, M.abd = blend, M.at0 = M.t; }
// held: it listens (from the face, or anew from its answer)
static void fw_ag_listen(FwRun &M, const FaceLayer &L, bool demo) {
  if (M.scr.s == FS_AGENT) fw_ag_phase(M, AP_LISTEN, 0.9f);
  else M.aph = M.app = AP_LISTEN, M.abd = 0, M.abt0 = M.at0 = M.t;
  M.ademo = demo, M.anq = M.ana = 0, M.ai = 0, M.adone = false, M.alv = 0, M.atalk = 0, M.aqa = (uint8_t)((M.aqa + 1) % 5), M.after = 0;
  fw_agmic_want = !demo && M.amic, fw_agmic_fail = false;
  fw_ag_show(M, L, false);
}
// let go: it thinks (the rest of the question comes up meanwhile — fw_ag_tick)
static void fw_ag_letgo(FwRun &M, const FaceLayer &L) {
  if (M.scr.s != FS_AGENT || M.aph != AP_LISTEN) return;
  fw_agmic_want = false;
  fw_ag_phase(M, AP_THINK, 1.4f);
  fw_ag_show(M, L, false);
}
// a demo of it all (a look chosen in the studio's Live, the command): a finger held 3.2 s, the demo's voice, let go
static void fw_ag_demo(FwRun &M) { M.ademo_t = M.t > 0 ? M.t : 0.001f; }
static float fw_ag_voice(float t) {  // the demo's: a phrase's soft envelope, no syllables
  return fw_c01(0.45f + 0.2f * fw_sin(t * 2.1f) + 0.14f * fw_sin(t * 3.3f + 1.3f) + 0.1f * fw_sin(t * 0.9f + 2.1f));
}
// Each frame: the level, the light's table, the words as they come, the phases' steps
static void fw_ag_tick(FwRun &M, const FaceLayer &L, float dt) {
  if (M.ademo_t > 0) {  // (the demo: held now, let go 3.2 s later — a real finger stops it)
    if (halo_finger.down) M.ademo_t = 0;
    else if (M.scr.s != FS_AGENT || M.aph != AP_LISTEN || !M.ademo) {
      if (M.t - M.ademo_t < 0.2f) fw_ag_listen(M, L, true);
      else M.ademo_t = 0;
    } else if (M.t - M.ademo_t > 3.2f) M.ademo_t = 0, fw_ag_letgo(M, L);
  }
  if (M.scr.s != FS_AGENT || fc_calm) fw_agmic_want = false;
  fw_ag_mic_sync();
  // (held by a finger that is gone — its let-go missed, the finger taken by the system's gesture: it thinks all the same)
  if (M.scr.s == FS_AGENT && M.aph == AP_LISTEN && !M.ademo && !halo_finger.down && M.t - M.at0 > 0.3f) M.aheld = false, fw_ag_letgo(M, L);
  fw_agv = M.av % AV_N;
  if (M.scr.s != FS_AGENT) return;
  // the level: the voice while it listens (the microphones — up ~0.3 s, down ~0.6 s; none — the demo's), the words while
  // it answers
  float target = 0.05f;
  if (M.aph == AP_LISTEN) {
    const float db = fw_ag_db();
    if (!M.ademo && M.amic && fw_agmic_on && db > -89) target = 0.06f + 0.9f * fw_c01((db + 52) * (1 / 30.0f));
    else if (M.t - M.at0 > 0.5f) target = fw_ag_voice(M.t);
  } else if (M.aph == AP_ANSWER) M.atalk *= expf(-dt * 1.1f), target = fw_c01(M.atalk * 0.6f);
  else target = 0;
  M.alv += (target - M.alv) * (1 - expf(-dt * (target > M.alv ? 3.2f : 1.6f)));
  fw_aglv = M.alv;
  // the light's tables: this phase, and the one before while they blend (smootherstep)
  fw_ag_table(fw_agtab[0], fw_agv, M.aph, M.alv, M.t);
  const float u = M.abd > 0 ? fw_c01((M.t - M.abt0) / M.abd) : 1;
  fw_agb = u * u * u * (u * (u * 6 - 15) + 10);
  if (fw_agb < 1) fw_ag_table(fw_agtab[1], fw_agv, M.app, M.alv, M.t);
  // the words: one at a time, each when the screen before it is set off
  fw_ag_split(M.aqa % 5);
  const bool idle = !fw_busy() && !M.pend;
  const int nq = fw_agn[0];
  int wantq = M.anq;
  if (M.aph == AP_LISTEN) wantq = (int)((M.t - M.at0 - 0.45f) * 2.6f);
  else if (M.aph == AP_THINK) wantq = nq;
  wantq = wantq < 0 ? 0 : wantq > nq ? nq : wantq;
  if (idle && wantq > M.anq) { M.anq++, fw_ag_show(M, L, true); return; }
  // thinking → answering: a moment of it seen, the whole question there; the question goes (it fades where it is)
  if (M.aph == AP_THINK && idle && M.t - M.at0 > 1.7f && M.anq >= nq) {
    fw_ag_phase(M, AP_ANSWER, 1.6f), M.anq = 0, M.ana = 0, M.ai = 0;
    fw_ag_show(M, L, false);
    return;
  }
  if (M.aph != AP_ANSWER) return;
  // the answer typed (~22–36 letters a second), shown a whole word at a time
  const char *ans = fw_qa(M.aqa % 5, 1);
  const float len = (float)strlen(ans);
  int letters = 0;  // (M.ai counts bytes: a Russian letter is two — the same letters a second)
  for (const char *p = ans; *p; p++) letters += ((uint8_t)*p & 0xC0) != 0x80;
  const float bpl = letters ? len / letters : 1;
  if (M.t - M.at0 > 0.5f) M.ai = fminf(len, M.ai + dt * bpl * (22 + 14 * fw_sin(M.t * 3) * fw_sin(M.t * 3)));
  int whole = 0;  // (the words typed to the end)
  for (int i = 0, inw = 0; i < (int)M.ai; i++) {
    if (ans[i] != ' ' && !inw) inw = 1;
    else if (ans[i] == ' ' && inw) inw = 0, whole++;
  }
  if (M.ai >= len) whole = fw_agn[1];
  if (idle && whole > M.ana) { M.ana++, M.atalk = fminf(1.2f, M.atalk + 0.3f), fw_ag_show(M, L, true); return; }
  if (idle && !M.adone && M.ai >= len && M.ana >= fw_agn[1]) {
    M.adone = true;
    if (M.atx == AT_CURSOR) fw_ag_show(M, L, true);  // (its cursor now blinks)
  }
}
static void fw_down(FwRun &M, const FaceLayer &L) {
  if (M.scr.s != FS_FACE) return;
  M.after = 0;
  if (M.ptop) fw_panel_open(M, L);
  else fw_open_notes(M, L, 0);
}
// the weather: from the face (the right edge), another of the ten (sideways on it), another sky (a tap)
static void fw_wx_open(FwRun &M, const FaceLayer &L, int dir) { M.after = 0, fw_show(M, L, fw_sc(FS_WX), fw_opt(dir)); }
static void fw_wx_var(FwRun &M, const FaceLayer &L, int d) { M.wv = (uint8_t)((M.wv + d + WV_N) % WV_N), fw_wx_open(M, L, d); }
static void fw_wx_sky(FwRun &M, const FaceLayer &L) { M.wsky = (uint8_t)((M.wsky + 1) % WS_N), fw_wx_open(M, L, 0); }
static void fw_up(FwRun &M, const FaceLayer &L) { if (M.scr.s != FS_FACE) fw_face(M, L); }
static void fw_tapped(FwRun &M, const FaceLayer &L, float x, float y) {
  if (M.scr.s == FS_AGENT) return fw_face(M, L);  // (the agent: a tap — the face again)
  if (M.scr.s == FS_WX) return fw_wx_sky(M, L);
  if (M.scr.s == FS_PANEL) return fw_panel_tap(M, L, x, y);
  if (M.scr.s == FS_NOTE && M.nunread) {
    const int k = fw_pos(M, M.scr.n);
    fw_show(M, L, fw_sc(FS_NOTE, M.unread[(k + 1) % M.nunread]), fw_opt(0));
  } else if (M.scr.s == FS_MENU) {
    for (int q = 0; q < M.npills; q++) {
      const float *P = M.pills[q];
      if (x >= P[0] - 8 && x <= P[0] + P[2] + 8 && y >= P[1] - 8 && y <= P[1] + P[3] + 8) return fw_press(M, L, q);
    }
    fw_show(M, L, fw_sc(FS_NOTE, M.scr.n), fw_opt(0));  // (a tap past the buttons: back to it)
  }
}
static void fw_hold(FwRun &M, const FaceLayer &L) { if (M.scr.s == FS_NOTE) M.after = 0, fw_show(M, L, fw_sc(FS_MENU, M.scr.n), fw_opt(0)); }

// ================= The layer =================
static void fw_layer_free(FaceRun &R) {
  FwRun *M = R.fw;
  if (!M) return;
#ifndef __EMSCRIPTEN__
  while ((fw_job.state == 1 && fw_job.M == M) || (fw_pre.state == 1 && fw_pre.M == M)) vTaskDelay(1);  // (not long)
#endif
  if (fw_job.M == M) fw_job.state = 0, fw_job.M = nullptr;
  if (fw_pre.M == M) {
    for (int k = 0; k < fw_pre.n; k++) fw_group_free(fw_pre.w[k].g);
    fw_pre.n = 0, fw_pre.state = 0, fw_pre.M = nullptr;
  }
  for (int q = 0; q < M->ncur; q++) fw_group_free(M->cur[q]);
  for (int q = 0; q < M->ndying; q++) fw_group_free(M->dying[q]);
  free(M->p), free(M->now), free(M->stamps), free(M->spool), free(M->flag), free(M->b0s), free(M->b1s), free(M->b_ofs), free(M->b_idx);
  free(M);
  R.fw = nullptr;
}
static void fw_layer_build(const FaceScreen &S, int i) {
  FaceRun &R = S.run[i];
  fw_lut_init();
  if (!fw_s) fw_s = (FwScratch *)heap_caps_calloc(1, sizeof(FwScratch), MALLOC_CAP_SPIRAM);
  FwRun *M = (FwRun *)heap_caps_calloc(1, sizeof(FwRun), MALLOC_CAP_SPIRAM);
  if (!M || !fw_s) { free(M); return; }
  M->p = (FwP *)heap_caps_calloc(FW_MAX, sizeof(FwP), MALLOC_CAP_SPIRAM);
  M->now = (FwD *)heap_caps_calloc(FW_MAX, sizeof(FwD), MALLOC_CAP_SPIRAM);
  M->stamps = (FwStamp *)heap_caps_calloc(FW_NK * 2 * 16, sizeof(FwStamp), MALLOC_CAP_SPIRAM);
  const uint32_t in = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;  // (~22 KB: read every frame)
  M->flag = (uint8_t *)heap_caps_calloc(FW_MAX, 1, in), M->b0s = (uint8_t *)heap_caps_malloc(FW_MAX, in);
  M->b1s = (uint8_t *)heap_caps_malloc(FW_MAX, in);
  M->b_ofs = (uint16_t *)heap_caps_calloc(FW_BK + 1, sizeof(uint16_t), in);
  M->b_idx = (uint16_t *)heap_caps_calloc(FW_BIDX, sizeof(uint16_t), in);
  if (!M->p || !M->now || !M->stamps || !M->flag || !M->b0s || !M->b1s || !M->b_ofs || !M->b_idx) {
    R.fw = M, fw_layer_free(R);
    return;
  }
  memset(M->b0s, 255, FW_MAX), memset(M->b1s, 255, FW_MAX);
  for (int k = 0; k < FW_MAX; k++) {
    FwP &p = M->p[k];
    p.x = fw_q(FW_CX, FW_XS), p.y = fw_q(FW_CY, FW_XS), p.host = -1, p.from = -1, p.cr = p.cg = p.cb = 255;
  }
  M->fillk = 1, M->skind = 255;
  if (!fw_stamps(*M, FD_SMOOTH)) {
    R.fw = M, fw_layer_free(R);
    return;
  }
  fw_refill(*M);
  M->scr = fw_sc(FS_FACE), M->sec = -1, M->box[2] = -1;
  R.fw = M;
}
// The layer's numbers (the panel, Live): the face, the background, who goes where, and a counter — "bring the
// notifications back" (a press adds one). Only a change acts
struct FwSet { int face, bg, pair, refill; };
static FwSet fw_decode(int p2, int p3) {
  FwSet s;
  s.face = p2 % 16 % 4, s.bg = p2 / 16 % 16 % 2, s.pair = p3 / 16 % 16 % 2, s.refill = p3 / 1024 % 16;
  return s;
}
// The sliders (p — the speed, %; color3 — start + 256 × end + 65536 × dots, %): a spring for the frame; another number of
// dots — the screen sampled anew (its words' keys have it), the dropped ones of the old grid freed
static void fw_motion(FwRun &M, const FaceLayer &L) {
  const uint32_t c3 = L.color3;
  if (M.seen && c3 == M.lc3 && L.p == M.lp) return;
  M.lc3 = c3, M.lp = L.p;
  // (a layer without them — the defaults, the user's own Load of 27 Nov 2026: 200 %, 41, 69, 42 %)
  M.mspeed = L.p >= 10 ? fminf(3, L.p / 100) : 2;
  M.mstart = c3 ? (c3 & 255) / 100.0f : 0.41f;
  M.mend = c3 ? (c3 >> 8 & 255) / 100.0f : 0.69f;
  const float dens = c3 && (c3 >> 16) ? fminf(1.5f, fmaxf(0.25f, (c3 >> 16 & 255) / 100.0f)) : 0.42f;
  const float w = 7 * M.mspeed, z = 2.0f - 1.3f * fw_c01(M.mend);  // (ζ 2 — a long soft landing … 0.7 — fast, stopping short)
  M.mk = w * w, M.md = 2 * z * w, M.mv0 = fw_c01(M.mstart) * 1.5f * w;
  if (fabsf(dens - M.mdens) < 0.005f) return;
  const bool first = M.mdens == 0;
  M.mdens = dens, fw_dens = dens;
  if (first || !M.seen) return;
  if (!fw_busy() && fw_pre.state == 0)
    while (M.ndying) fw_evict(M, 0);
  M.pre_i = 0, M.pre_at = 0;
  fw_show(M, L, M.scr, fw_opt(0));
}
// The pixel letters and the dot: font (0 — the vector letters, 1.. PX_FONTS), dot (FD_*), one big dot (else a grid), the
// dot's size (0.3..1 of the pitch; 0.84 — as the sampled letters). Another font or grid — the screen sampled anew (the
// keys have them); the dot and its size — only drawn otherwise (the stamps, their table)
static int fw_pfont, fw_pdot = FD_SMOOTH, fw_pone;
static float fw_pfill = 0.84f;
static void fw_px_apply(FwRun &M, const FaceLayer &L, int font, int dot, int one, float fill) {
  font = font < 0 || font > PX_NFONTS ? 0 : font, dot = dot < 0 || dot > FD_GLOW ? FD_SMOOTH : dot, one = one ? 1 : 0;
  fill = fill < 0.3f ? 0.3f : fill > 1 ? 1 : fill;
  fw_pfont = font, fw_pdot = dot, fw_pone = one, fw_pfill = fill;
  fw_px.icons = L.font3;
  if (dot != M.skind) fw_stamps(M, dot);  // (no room for the new ones: the old kind stays)
  M.fillk = fill / 0.84f, M.ktab_rs = -1;  // (the stamps by the new size: all drawn again — the view's hash has it)
  const PxFont *pf = font ? &PX_FONTS[font - 1] : nullptr;
  const uint32_t sig = pf ? (uint32_t)(font + 8 * one) : 0;
  if (pf == fw_px.f && sig == fw_px.sig) return;
  fw_px.f = pf, fw_px.one = (uint8_t)one, fw_px.sig = sig;
  if (!M.seen) return;
  if (!fw_busy() && fw_pre.state == 0)  // (the dropped words are of the old letters: free them, as Dots does)
    while (M.ndying) fw_evict(M, 0);
  M.pre_i = 0, M.pre_at = 0;
  fw_show(M, L, M.scr, fw_opt(0));
}
// the layer's color (studio.py layer_numbers, state.js flowNumbers): font + 8 × dot + 64 × one + 128 × size %; under
// 128 × 30 — a layer from before them: the vector letters, smoothed dots. Not while the background samples (a word
// would be half of the old letters): the next frame
static void fw_pixels(FwRun &M, const FaceLayer &L) {
  const uint32_t c = L.color;
  if (M.pxseen && c == M.lpx) return;
  if (fw_job.state == 1 || fw_pre.state == 1) return;
  M.pxseen = true, M.lpx = c;
  if (c < 128 * 30) return fw_px_apply(M, L, 0, FD_SMOOTH, 0, 0.84f);
  fw_px_apply(M, L, (int)(c % 8), (int)(c / 8 % 8), (int)(c / 64 % 2), (c / 128) / 100.0f);
}
// the weather screen and its sky (the layer's color2: screen + 16 × sky); the panel's change — the weather shown
static void fw_wxset(FwRun &M, const FaceLayer &L) {
  const uint32_t c = L.color2;
  if (M.wxseen && c == M.lc2) return;
  const bool first = !M.wxseen, wx = (c ^ M.lc2) % 256 != 0, pl = (c / 256 % 16) != (M.lc2 / 256 % 16);
  const bool ag = (c / 8192 % 16) != (M.lc2 / 8192 % 16) || (c / 1048576 % 64) != (M.lc2 / 1048576 % 64);
  M.wxseen = true, M.lc2 = c;
  // (+ 8192 × the agent's look + 131072 × how its words come + 524288 × the demo's voice — 30 Nov 2026; + 1048576 × the
  // question's size + 8388608 × the answer's — 30 Nov 2026)
  M.av = (uint8_t)(c / 8192 % 16 % AV_N), M.atx = (uint8_t)(c / 131072 % 4), M.amic = (uint8_t)!(c / 524288 % 2);
  M.aqz = (uint8_t)(c / 1048576 % 8 % AZ_N), M.aaz = (uint8_t)(c / 8388608 % 8 % AZ_N);
  // (+ 256 × the panel's look + 4096 × the top edge opens it — 30 Nov 2026)
  M.wv = (uint8_t)(c % 16 % WV_N), M.wsky = (uint8_t)(c / 16 % 16 % WS_N), M.pl = (uint8_t)(c / 256 % 16 % PL_N), M.ptop = (uint8_t)(c / 4096 % 2);
  if (first || !M.seen) return;
  if (M.face == FW_LUMA) {
    if (wx) fw_show(M,L,fw_sc(FS_LUMA,LU_SKY),fw_opt(0));
    return;
  }
  if (ag) {  // (another look or size: on the agent — at once; on the face — a demo of it all)
    if (M.scr.s == FS_AGENT) fw_ag_show(M, L, false);
    else fw_ag_demo(M);
  } else if (pl) fw_panel_open(M, L);
  else if (wx) fw_wx_open(M, L, 0);
}
static void fw_settings(FwRun &M, const FaceLayer &L) {
  fw_pixels(M, L);
  fw_wxset(M, L);
  fw_motion(M, L);
  const int p2 = (int)L.p2, p3 = (int)L.p3;
  if (M.seen && p2 == M.lp2 && p3 == M.lp3) return;
  const FwSet n = fw_decode(p2, p3), o = fw_decode(M.lp2, M.lp3);
  M.lp2 = p2, M.lp3 = p3;
  if (!M.seen) {
    M.seen = true, M.face = n.face, M.bg = n.bg, M.fly = FM_SWARM, M.pair = n.pair;
    fw_show(M, L, fw_sc(FS_FACE), fw_opt(0));  // (the first face blooms out of the middle)
    return;
  }
  if (n.pair != o.pair) M.pair = n.pair;
  if (n.refill != o.refill) {
    fw_refill(M), M.after = 0;
    if (M.scr.s != FS_FACE) fw_show(M, L, fw_sc(FS_NOTE, 0), fw_opt(0));
  }
  if (n.face != o.face) M.face = n.face, M.after = 0, fw_show(M, L, fw_sc(FS_FACE), fw_opt(0));
  if (n.bg != o.bg) M.bg = n.bg, fw_show(M, L, M.scr, fw_opt(0));
}
// The face's parts: its screen's part layers (FL_FPART — which: p2; moved: dx, dy; its size: k); the flow layer's p3
// 512 says the face is of them (else — all of the face at its places). Another arrangement: the face is built again in
// place — the moved part's dots fly to its new place
static void fw_parts_read(const FaceScreen &S, FwRun &M, const FaceLayer &L) {
  FwPart P[FW_PARTS];
  int n = 0;
  uint32_t h = fw_fnv(2166136261u, (uint32_t)lroundf(M.sc * 1000));
  for (int j = 0; j < S.n && n < FW_PARTS; j++) {
    const FaceLayer &Q = S.layers[j];
    if (Q.kind != FL_FPART || Q.hidden) continue;
    FwPart &p = P[n++];
    p.what = (uint8_t)((int)Q.p2 % FPT_N), p.layer = (int8_t)j, p.dx = Q.dx, p.dy = Q.dy, p.k = Q.k > 0.1f ? Q.k : 1;
    h = fw_fnv(fw_fnv(h, p.what | (uint32_t)j << 8), (uint32_t)lroundf(p.dx * 4));
    h = fw_fnv(fw_fnv(h, (uint32_t)lroundf(p.dy * 4)), (uint32_t)lroundf(p.k * 1000));
  }
  const bool use = ((int)L.p3 >> 9) & 1;
  h = fw_fnv(h, use);
  if (h == M.part_sig) return;
  M.part_sig = h;
  memcpy(M.parts, P, sizeof(FwPart) * n), M.nparts = n, M.use_parts = use;
  if (M.seen && M.scr.s == FS_FACE) {
    const FwOpt lo = {true, false, 0};
    fw_show(M, L, M.scr, lo);
  }
}
static void fw_commands(FwRun &M, const FaceLayer &L) {
  static uint32_t seen;
  if (seen == fw_cmd_seq) return;
  seen = fw_cmd_seq;
  if (fw_cmd_pair >= 0) M.pair = fw_cmd_pair % 2, fw_cmd_pair = -1;
  if (fw_cmd_face >= 0) M.face = fw_cmd_face % 4, M.after = 0, fw_show(M, L, fw_sc(FS_FACE), fw_opt(0)), fw_cmd_face = -1;
  if (fw_cmd_bg >= 0) M.bg = fw_cmd_bg % 2, fw_show(M, L, M.scr, fw_opt(0)), fw_cmd_bg = -1;
  if (fw_cmd_refill) fw_cmd_refill = false, fw_refill(M), M.after = 0, fw_show(M, L, fw_sc(FS_NOTE, 0), fw_opt(0));
  if (fw_cmd_font >= 0 || fw_cmd_dot >= 0 || fw_cmd_fill >= 0 || fw_cmd_one >= 0) {  // (the panel's, by hand: until Live says otherwise)
    fw_px_apply(M, L, fw_cmd_font >= 0 ? fw_cmd_font : fw_pfont, fw_cmd_dot >= 0 ? fw_cmd_dot : fw_pdot,
                fw_cmd_one >= 0 ? fw_cmd_one : fw_pone, fw_cmd_fill >= 0 ? fw_cmd_fill / 100.0f : fw_pfill);
    fw_cmd_font = fw_cmd_dot = fw_cmd_fill = fw_cmd_one = -1;
  }
  if (fw_cmd_wv >= 0 || fw_cmd_wsky >= 0) {
    if (fw_cmd_wv >= 0) M.wv = (uint8_t)(fw_cmd_wv % WV_N);
    if (fw_cmd_wsky >= 0) M.wsky = (uint8_t)(fw_cmd_wsky % WS_N);
    fw_cmd_wv = fw_cmd_wsky = -1, fw_wx_open(M, L, 0);
  }
  if (fw_cmd_pl >= 0) M.pl = (uint8_t)(fw_cmd_pl % PL_N), fw_cmd_pl = -1, fw_panel_open(M, L);
  if (fw_cmd_av >= 0) M.av = (uint8_t)(fw_cmd_av % AV_N), fw_cmd_av = -1, fw_ag_demo(M);
  if (fw_cmd_az >= 0) {  // (the words' sizes: on the agent — at once, on the face — a demo)
    M.aqz = (uint8_t)(fw_cmd_az / 8 % AZ_N), M.aaz = (uint8_t)(fw_cmd_az % 8 % AZ_N), fw_cmd_az = -1;
    if (M.scr.s == FS_AGENT) fw_ag_show(M, L, false);
    else fw_ag_demo(M);
  }
  const int g = fw_cmd_gesture;
  fw_cmd_gesture = 0;
  if (g == 1) fw_down(M, L);
  else if (g == 2) fw_up(M, L);
  else if (g == 3) fw_side(M, L, 1);
  else if (g == 4) fw_side(M, L, -1);
  else if (g == 5) {
    const bool menu = M.scr.s == FS_MENU && M.npills;
    fw_tapped(M, L, menu ? M.pills[0][0] + 20 : FW_CX, menu ? M.pills[0][1] + 20 : FW_CY);
  } else if (g == 6) fw_hold(M, L);
  else if (g == 7) fw_wx_open(M, L, 1);
  else if (g == 8) fw_panel_open(M, L);
  else if (g == 9) fw_ag_demo(M);
  else if (g == 10) fw_ag_listen(M, L, true);
  else if (g == 11) fw_ag_letgo(M, L);
}

// The hands, the heart, the glow, the colon: from the clock (its fraction of a second too — the hands glide)
static void fw_clock_frame(const FwRun &M, struct tm &tm) {
  float frac;
  if (halo_clock_valid()) {
    struct timeval tv;
    gettimeofday(&tv, nullptr);
    const time_t now = tv.tv_sec + fc_offset;
    localtime_r(&now, &tm);
    frac = tv.tv_usec * 1e-6f;
  } else {
    fw_now(tm);
    frac = (halo_ms() % 1000) * 0.001f;
  }
  const float s = tm.tm_sec + frac, m = tm.tm_min + s / 60, h = tm.tm_hour % 12 + m / 60;
  fw_hands[0] = h / 12 * 2 * HALO_PI - HALO_PI / 2, fw_hands[1] = m / 60 * 2 * HALO_PI - HALO_PI / 2;
  fw_hands[2] = s / 60 * 2 * HALO_PI - HALO_PI / 2;
  const float b = M.t * 1.2f - floorf(M.t * 1.2f), b1 = (b - 0.05f) / 0.05f, b2 = (b - 0.22f) / 0.05f;  // 72 a minute: lub — dub
  fw_beat = expf(-b1 * b1) + 0.6f * expf(-b2 * b2);
  fw_glow = 0.5f + 0.5f * fw_sin(M.t * 3);
  {  // the storm's light: two quick flashes every 3.6 s
    const float ph = M.t - 3.6f * floorf(M.t / 3.6f), a = (ph - 0.08f) / 0.05f, c = (ph - 0.3f) / 0.07f;
    fw_flash = fminf(1, expf(-a * a) + 0.8f * expf(-c * c));
  }
  fw_blink = fc_calm ? 1 : 0.35f + 0.65f * (0.5f + 0.5f * fw_cos(2 * HALO_PI * frac));  // (Always On: the colon still)
}
// Dropped groups not taken again for FW_KEEP_MS: freed (their dots have long flown)
static void fw_free_dying(FwRun &M, uint32_t now) {
  for (int q = 0; q < M.ndying;)
    if (now - M.dying[q]->dead >= FW_KEEP_MS) fw_evict(M, q);
    else q++;
}
static inline float fw_vx(const FwRun &M, float x) { return halo_view_x(M.v, M.cx + (x - FW_CX) * M.sc); }
static inline float fw_vy(const FwRun &M, float y) { return halo_view_y(M.v, M.cy + (y - FW_CY) * M.sc); }

// The dots' pass of a frame (fw_layout), the step inlined. (In internal RAM — as Halo's drawing — it was only ~15 %
// faster, ~1420 cycles a flying dot against ~1700, and took 35 KB of the internal RAM Wi-Fi needs: left in flash)
// The dots' pass of a frame, the step inlined — on both cores (as DotBench: the frame task's core and the other, idle
// while the frame is updated): blocks of 32 dots, each core takes the next from one counter (if the other is busy —
// the radio — this one does more). A dot is all its own (its struct, flag, record, bands); the frame's sums — each
// core its own (FwPass), added after; the damage — listed, then given to Halo by the frame task
struct FwPass {
  int u0, v0, u1, v1, n0, m0, n1, m1;  // what changed (damage), the box of the changed ones as drawn now; quarter px
  int nc, nf, nstep, nrec, nstart;
  uint32_t cs;
};
struct FwPassCtx {
  FwRun *M;
  float dt, rs, kc, va;
  bool whole;
  int nb;                            // blocks of 32
  volatile int next, started1, done1;  // the next block; the other core: 1 — it took part, 2 — too late; done
  FwPass O[2];
};
static FwPassCtx fw_pc;
#ifdef FW_PRELOAD
static portMUX_TYPE fw_pl_mux = portMUX_INITIALIZER_UNLOCKED;  // (the cache's preload: one at a time, both cores)
#endif
static void fw_pass_part(FwPassCtx &C, int core) {
  FwRun &M = *C.M;
  const float dt = C.dt, rs = C.rs, kc = C.kc, va = C.va;
  const bool whole = C.whole;
  int u0 = 1 << 30, v0 = 1 << 30, u1 = -(1 << 30), v1 = -(1 << 30), n0 = 1 << 30, m0 = 1 << 30, n1 = -(1 << 30), m1 = -(1 << 30);
  // the frame onto the screen only moved (size 1 — the 2.06 held wide, the layer at its size): a dot's quarter pixel is
  // its own place shifted
  const bool fast = fabsf(rs - 1) < 1e-4f, va1 = va >= 0.999f;
  const int ox4 = halo_floor(fw_vx(M, 0) * 4 + 0.5f), oy4 = halo_floor(fw_vy(M, 0) * 4 + 0.5f);
  int nc = 0, nf = 0, nstep = 0, nrec = 0;
  uint32_t cs = 0;
  int16_t (*dl)[4] = M.dmg[core];
  fw_ns = 0;
  for (;;) {
    const int b = __atomic_fetch_add(&C.next, 1, __ATOMIC_SEQ_CST);
    if (b >= C.nb) break;
#ifdef FW_PRELOAD
    if (b + 1 < C.nb) {  // (the next block on its way — whichever core takes it: the cache is both cores')
      portENTER_CRITICAL(&fw_pl_mux);
      if (Cache_DCache_Preload_Done()) Cache_Start_DCache_Preload((uint32_t)&M.p[(b + 1) * 32], 32 * sizeof(FwP), 0);
      portEXIT_CRITICAL(&fw_pl_mux);
    }
#endif
    const int k1 = (b + 1) * 32 < M.hi ? (b + 1) * 32 : M.hi;
    for (int k = b * 32; k < k1; k++) {
      uint8_t &F = M.flag[k];
      if ((F & FF_STILL) && !whole) continue;
      FwP &p = M.p[k];
      if (!(F & FF_STILL)) {
        const int x0 = p.x, y0 = p.y;
        nstep++;
        const uint32_t c0 = esp_cpu_get_cycle_count();
        fw_step(M, k, dt);
        cs += esp_cpu_get_cycle_count() - c0;
        nf += p.fl == 2;
        if (p.fl != 2 && dt > 0.001f) {  // (resting on a moving place: its speed from its moves; flying — the spring's)
          const float vx = p.vx * (1 / FW_VS), vy = p.vy * (1 / FW_VS), id = 1 / (dt * FW_XS);
          p.vx = fw_q(vx + ((p.x - x0) * id - vx) * 0.6f, FW_VS), p.vy = fw_q(vy + ((p.y - y0) * id - vy) * 0.6f, FW_VS);
        }
      }
      // (its color: the place it sits on until it sets off, then where it goes — it changes on the way; a still place's
      // — kept in the dot)
      const FwC *tc = nullptr;
      int pk = 0;  // (the plain stamps: + FW_NK)
      if (F & FF_CT) tc = &p.tc, pk = p.plain ? FW_NK : 0;
      else {
        const FwT *tg = p.fl == 1 && p.src ? p.src : p.tg ? p.tg : p.fl && p.to ? p.to : p.src;
        if (tg) tc = &tg->c, pk = tg->pl ? FW_NK : 0;
      }
      bool settled = true;
      if (tc) {
        const int dr = tc->r - p.cr, dg = tc->g - p.cg, db = tc->b - p.cb;
        if (abs(dr) + abs(dg) + abs(db) <= 3) p.cr = tc->r, p.cg = tc->g, p.cb = tc->b;
        else {  // (eased; at least a step a frame: whole numbers would stop short of it)
          auto ease = [&](uint8_t &c, int dd) { const int st = (int)(dd * kc); c += st ? st : dd > 0 ? 1 : dd < 0 ? -1 : 0; };
          ease(p.cr, dr), ease(p.cg, dg), ease(p.cb, db), settled = false;
        }
      }
      FwD d = {0, 0, 0, 0, 0, 0, 0, 0};
      if (fast) {  // (the frame only moved — the usual: whole quarter pixels, a stamp by a table)
        const int A = va1 ? p.a : (int)(p.a * va + 0.5f);
        if (A >= 3 && p.r >= 5) {
          const int x4 = ((p.x + 2) >> 2) + ox4, y4 = ((p.y + 2) >> 2) + oy4;  // (rounded: a pixel's middle — the stamp's)
          if (x4 > -24 && y4 > -24 && x4 < (HALO_W + 6) * 4 && y4 < (HALO_H + 6) * 4)
            d = {(int16_t)x4, (int16_t)y4, (uint8_t)(M.ktab[p.r] + pk), (uint8_t)A, p.cr, p.cg, p.cb, 0};
        }
      } else if (p.a * (1 / 255.0f) * va >= 0.01f && p.r * (1 / FW_RS) >= 0.2f) {
        const float al = p.a * (1 / 255.0f) * va, pr = p.r * (1 / FW_RS);
        const float X = fw_vx(M, fw_fx(p.x)), Y = fw_vy(M, fw_fx(p.y));
        if (X > -6 && Y > -6 && X < HALO_W + 6 && Y < HALO_H + 6) {
          const int kk = fw_rk(pr * rs * M.fillk), A = (int)(fw_c01(al) * 255 + 0.5f);
          if (A) d = {(int16_t)halo_floor(X * 4 + 0.5f), (int16_t)halo_floor(Y * 4 + 0.5f), (uint8_t)(kk + pk), (uint8_t)A, (uint8_t)p.cr, (uint8_t)p.cg, (uint8_t)p.cb, 0};
        }
      }
      FwD &o = M.now[k];
      if (o.x4 != d.x4 || o.y4 != d.y4 || o.k != d.k || o.a != d.a || o.r != d.r || o.g != d.g || o.b != d.b) {
        // where it was and where it is: damaged (in quarter pixels, whole numbers; many — one box round them)
        for (const FwD *q : {&o, &d}) {
          if (!q->a) continue;
          const int r = M.r4[q->k], x0 = q->x4 - r, y0 = q->y4 - r, x1 = q->x4 + r, y1 = q->y4 + r;
          if (q == &d) n0 = n0 < x0 ? n0 : x0, m0 = m0 < y0 ? m0 : y0, n1 = n1 > x1 ? n1 : x1, m1 = m1 > y1 ? m1 : y1;
          if (whole) continue;
          if (++nc <= 96) dl[nc - 1][0] = x0, dl[nc - 1][1] = y0, dl[nc - 1][2] = x1, dl[nc - 1][3] = y1;
          u0 = u0 < x0 ? u0 : x0, v0 = v0 < y0 ? v0 : y0, u1 = u1 > x1 ? u1 : x1, v1 = v1 > y1 ? v1 : y1;
        }
        o = d, nrec++;
        uint8_t b0 = 255, b1 = 255;
        if (d.a) {
  #ifdef HALO_TALL_BANDS
          const int c = d.x4, lim = HALO_W * 4;
  #else
          const int c = d.y4, lim = HALO_H * 4;
  #endif
          const int lo = c - M.r4[d.k], hi = c + M.r4[d.k];
          if (hi >= 0 && lo < lim) {
            b0 = lo < 0 ? 0 : lo / (FW_BW * 4);
            b1 = hi / (FW_BW * 4) >= FW_BK ? FW_BK - 1 : hi / (FW_BW * 4);
          }
        }
        M.b0s[k] = b0, M.b1s[k] = b1;
      }
      const bool still = !p.fl && settled && (!p.src || (F & FF_CT)) && abs(p.vx) + abs(p.vy) < FW_VS;
      F = (F & ~FF_STILL) | (still ? FF_STILL : 0);
      if (still) p.vx = p.vy = 0;
    }
  }
  C.O[core] = {u0, v0, u1, v1, n0, m0, n1, m1, nc, nf, nstep, nrec, fw_ns, cs};
}
#ifndef __EMSCRIPTEN__
static TaskHandle_t fw_pass_h;
static void fw_pass_task(void *) {  // (core 0, above the matching, below Halo's drawing helper)
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    int z = 0;
    if (!__atomic_compare_exchange_n(&fw_pc.started1, &z, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) continue;
    fw_pass_part(fw_pc, 1);
    __sync_synchronize();
    fw_pc.done1 = 1;
  }
}
#endif
static void fw_pass(FwRun &M, float dt, float rs, bool whole, float kc, float va, FwPass &O) {
  FwPassCtx &C = fw_pc;
  C.M = &M, C.dt = dt, C.rs = rs, C.kc = kc, C.va = va, C.whole = whole, C.nb = (M.hi + 31) / 32;
  memset(C.O, 0, sizeof C.O);
  C.next = 0, C.done1 = 0;
  __sync_synchronize();
  C.started1 = 0;
  bool other = false;
#ifndef __EMSCRIPTEN__
  if (!fw_pass_h) xTaskCreatePinnedToCore(fw_pass_task, "flow_pass", 4096, nullptr, 9, &fw_pass_h, 0);
  if (fw_pass_h) xTaskNotifyGive(fw_pass_h), other = true;
#endif
  fw_pass_part(C, 0);
  if (other) {  // (the other core: took part — wait for its last block; too late — it will not)
    int z = 0;
    if (__atomic_compare_exchange_n(&C.started1, &z, 2, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) other = false;
    else
      while (!C.done1) {}
    __sync_synchronize();
  }
  // the two added up; the damage — each changed dot (96 at most), else one box round them all
  O = C.O[0];
  if (other) {
    const FwPass &P = C.O[1];
    O.u0 = O.u0 < P.u0 ? O.u0 : P.u0, O.v0 = O.v0 < P.v0 ? O.v0 : P.v0, O.u1 = O.u1 > P.u1 ? O.u1 : P.u1, O.v1 = O.v1 > P.v1 ? O.v1 : P.v1;
    O.n0 = O.n0 < P.n0 ? O.n0 : P.n0, O.m0 = O.m0 < P.m0 ? O.m0 : P.m0, O.n1 = O.n1 > P.n1 ? O.n1 : P.n1, O.m1 = O.m1 > P.m1 ? O.m1 : P.m1;
    O.nc += P.nc, O.nf += P.nf, O.nstep += P.nstep, O.nrec += P.nrec, O.nstart += P.nstart, O.cs += P.cs;
  }
  if (O.nc <= 96)
    for (int c = 0; c < (other ? 2 : 1); c++)
      for (int q = 0; q < C.O[c].nc; q++) {
        const int16_t *d = M.dmg[c][q];
        halo_damage_f(d[0] * 0.25f, d[1] * 0.25f, d[2] * 0.25f, d[3] * 0.25f);
      }
}
// The part layers' boxes on the screen (the editor picks a part by its box, drags it, sizes it by its corners): the ink
// of its groups
static void fw_part_boxes(const FaceScreen &S, const FwRun &M) {
  if (!M.use_parts) return;
  float bx[FW_PARTS][4];
  for (int q = 0; q < M.nparts; q++) bx[q][0] = bx[q][1] = 1e9f, bx[q][2] = bx[q][3] = -1e9f;
  for (int c = 0; c < M.ncur; c++) {
    const FwG *g = M.cur[c];
    if (!g || g->part < 0 || !g->n) continue;
    for (int q = 0; q < M.nparts; q++)
      if (M.parts[q].layer == g->part) {
        bx[q][0] = fminf(bx[q][0], g->x0), bx[q][1] = fminf(bx[q][1], g->y0);
        bx[q][2] = fmaxf(bx[q][2], g->x1), bx[q][3] = fmaxf(bx[q][3], g->y1);
        break;
      }
  }
  for (int q = 0; q < M.nparts; q++) {
    const int j = M.parts[q].layer;
    if (j < 0 || j >= S.n) continue;
    FaceRun &R = S.run[j];
    if (bx[q][2] < bx[q][0]) {  // (not on screen: a notification is)
      R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
      continue;
    }
    const float x0 = fw_vx(M, bx[q][0]), y0 = fw_vy(M, bx[q][1]), x1 = fw_vx(M, bx[q][2]), y1 = fw_vy(M, bx[q][3]);
    R.box[0] = fminf(x0, x1), R.box[1] = fminf(y0, y1), R.box[2] = fmaxf(x0, x1), R.box[3] = fmaxf(y0, y1);
    R.ax = (R.box[0] + R.box[2]) / 2, R.ay = (R.box[1] + R.box[3]) / 2;
  }
}
static void fw_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  FwRun *Mp = R.fw;
  if (!Mp) return;
  FwRun &M = *Mp;
  const uint32_t now = halo_ms();
  float dt = M.ms ? (now - M.ms) / 1000.0f : 0;
  dt = dt < 0 ? 0 : dt > 0.05f ? 0.05f : dt;
  M.ms = now;
  M.v = v, M.v.a *= a;
  if (M.v.a <= 0 && M.box[2] < M.box[0] && M.seen) {  // (hidden, and nothing of it on screen)
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
    M.vh = 0;
    return;
  }
  uint32_t tq[6];
  tq[0] = micros();
  M.last_t = M.t;
  if (!fc_calm) M.t += dt;
  else fw_land_all(M);  // (Always On: time stands still — a flight would freeze half-way; its dots land at once)
  if (M.t > 7200) {  // (rebased now and then, when nothing flies: a float's seconds lose their fractions over hours)
    bool busy = M.after != 0 || M.home_at > 0 || M.ring_at > 0 || M.ademo_t > 0;
    for (int k = 0; k < M.hi && !busy; k++) busy = M.p[k].fl;
    if (!busy) M.t -= 7200, M.last_t -= 7200, M.at0 -= 7200, M.abt0 -= 7200, M.bell_t0 -= 7200;
  }
#ifdef HALO_ROUND
  M.sc = L.k * (HALO_W / 560.0f);
#else
  M.sc = L.k * fminf(HALO_W / FW_W, HALO_H / FW_H);
#endif
  if (M.sc <= 0) M.sc = 1;
  M.cx = CX + L.dx, M.cy = CY + L.dy;
  R.ax = M.cx, R.ay = M.cy;
  struct tm tm;
  fw_clock_frame(M, tm);
  {  // the motes' drift: a swipe gives it speed, it slows down and stays where it got to
    const float f = expf(-dt / 1.1f);
    M.dx += M.dvx * dt, M.dy += M.dvy * dt, M.dvx *= f, M.dvy *= f;
    if (fabsf(M.dvx) < 0.05f) M.dvx = 0;
    if (fabsf(M.dvy) < 0.05f) M.dvy = 0;
    M.dx = fw_wrapv(M.dx, -10000, 10000), M.dy = fw_wrapv(M.dy, -10000, 10000);
  }
  fw_parts_read(S, M, L);
  fw_settings(M, L);
  fw_commands(M, L);
  fw_ag_tick(M, L, dt);  // (the agent: its level, its light's table, its words, its phases)
  // the seconds: the face again, in place (only what changed flies — a digit into its digit)
  // Always On reached (the face still): a notification open goes — the face is what Always On shows (its digits, the
  // weather, the battery) and what the watch wakes on (29 Nov 2026, the user's word)
  if (fc_still && !M.was_still && M.seen && M.scr.s != FS_FACE) fw_face(M, L);
  M.was_still = fc_still;
  if (tm.tm_sec != M.sec) {
    M.sec = tm.tm_sec;
    if (M.seen && (M.scr.s == FS_FACE || (M.scr.s == FS_LUMA && (M.sec == 0 || M.scr.n == LU_POWER)))) {
      FwOpt o = {true, false, 0};
      fw_show(M, L, M.scr, o);
    }
  }
  // the next step waits for the picture: every dot landed, then as long as it should be seen
  if (M.after) {
    bool any = fw_busy() || M.pend;  // (a screen being matched: its dots have not set off yet)
    for (int k = 0; k < M.hi && !any; k++) any = M.p[k].fl;
    if (any) M.after_at = -1;
    else if (M.after_at < 0) M.after_at = M.t;
    else if (M.t - M.after_at >= M.after_wait) {
      const int w = M.after;
      M.after = 0;
      if (w == 1 && M.scr.s == FS_DONE) fw_delete(M, L, 0);
      else if (w == 2 && M.scr.s == FS_GONE) fw_show(M, L, fw_sc(FS_EMPTY), fw_opt(0, true));
    }
  }
  if (M.home_at > 0 && M.t >= M.home_at) {  // "no notifications" seen: the face again, as a swipe up would
    if (halo_finger.down) M.home_at = M.t + 0.3f;  // (not under a finger)
    else {
      M.home_at = 0;
      if (M.scr.s == FS_EMPTY) fw_up(M, L);
    }
  }
  // the bell rings (a deleted one's light got to it): a swing from its handle that dies away — (1 − u)², still at its
  // end — and a glow; on their own clock, a second and 0.6 s of it at the panel's 200 % (Glow's sf_bell_fx)
  if (M.ring_at > 0 && (M.t >= M.ring_at || fc_calm)) M.ring_at = 0, M.bell_on = !fc_calm, M.bell_t0 = M.t;
  fw_bell_th = fw_bell_glow = 0;
  if (M.bell_on) {
    const float tk = 2 / (M.mspeed > 0.1f ? M.mspeed : 2), age = M.t - M.bell_t0, u = age / tk, ug = age / (0.6f * tk);
    if (u < 1) {
      const float e = 1 - u;
      fw_bell_th = 0.26f * fw_sin(2 * HALO_PI * 2.1f * u) * fw_smooth(0, 0.06f, u) * e * e;
    }
    if (ug < 1) fw_bell_glow = 0.7f * fw_smooth(0, 0.18f, ug) * (1 - fw_smooth(0.18f, 1, ug));
    if ((u >= 1 && ug >= 1) || fc_calm) M.bell_on = false;
  }
  fw_free_dying(M, now);
  if (fw_job.state == 2 && fw_job.M == &M) fw_job_apply(M, L, fc_calm ? 0xFFFFFFFFu : 4000);
  if (fc_calm) fw_land_all(M);  // (Always On: the minute's new digits, the battery, the weather — in place at once, this
                                // very frame: the board sleeps after it till the next minute)
  if (fw_pre.state == 2 && fw_pre.M == &M) {
    if (!fw_busy()) fw_pre_take(M, now);  // (not while a screen is matched: the oldest dropped one might go)
  } else if (fw_pre.state == 0 && !fw_busy() && !M.pend && M.calm > 30 && !fc_calm && (int32_t)(now - M.pre_at) >= 0)  // (not in
                                                                                                  // Always On: its minute's frame only)
    fw_pre_step(M, L, now);
  tq[1] = micros();
  const float rs = M.sc * M.v.s;
  tq[2] = micros();
  // The dots this frame, in one pass (each struct read once: PSRAM): its step, the finger's push, its color, its record.
  // A still one is left as it is — its flag is all that is read (unless the view or the frame moved: all drawn again).
  // A changed record damages where it was and where it is (many at once — one box round them) and finds its bands
  uint32_t vh = 2166136261u;
  for (const float f : {M.v.x, M.v.y, M.v.s, M.v.a, M.cx, M.cy, M.sc, M.fillk, (float)M.skind}) vh = (vh ^ fc_fbits(f)) * 16777619u;
  const bool whole = vh != M.vh;
  M.vh = vh;
  const float kc = fc_calm ? 1 : 1 - expf(-dt * 6), va = M.v.a;  // (Always On: a dot's color at once — one frame a minute)
  M.nstart = 0;
  M.calm = M.calm + 1;  // (frames without a flight: below, a flight sets it back)
  if (rs != M.ktab_rs) {  // (a radius → its stamp at this size)
    M.ktab_rs = rs;
    for (int r = 0; r < 256; r++) M.ktab[r] = (uint8_t)fw_rk(r * (1 / FW_RS) * rs * M.fillk);
  }
  FwPass O;
  fw_pass(M, dt, rs, whole, kc, va, O);
  float u0 = O.u0 * 0.25f, v0 = O.v0 * 0.25f, u1 = O.u1 * 0.25f, v1 = O.v1 * 0.25f, n0 = O.n0 * 0.25f, m0 = O.m0 * 0.25f,
        n1 = O.n1 * 0.25f, m1 = O.m1 * 0.25f;
  const int nc = O.nc, nf = O.nf, nstep = O.nstep, nrec = O.nrec;
  const uint32_t cs = O.cs;
  M.nstart = O.nstart;
  if (nc > 96) halo_damage_f(u0, v0, u1, v1);
  if (nf) M.calm = 0;
  // the box of all of it: from the changed ones, and counted afresh now and then (a dot gone does not shrink it at once)
  if (whole || (M.frame++ & 31) == 0) {
    n0 = m0 = 1e9f, n1 = m1 = -1e9f;
    for (int k = 0; k < M.hi; k++) {
      if (M.b0s[k] == 255) continue;
      const FwD &d = M.now[k];
      const float r = M.r4[d.k] * 0.25f, x = d.x4 * 0.25f, y = d.y4 * 0.25f;
      n0 = fminf(n0, x - r), m0 = fminf(m0, y - r), n1 = fmaxf(n1, x + r), m1 = fmaxf(m1, y + r);
    }
  } else if (M.box[2] >= M.box[0])
    n0 = fminf(n0, M.box[0]), m0 = fminf(m0, M.box[1]), n1 = fmaxf(n1, M.box[2]), m1 = fmaxf(m1, M.box[3]);
  if (n1 >= n0) R.box[0] = n0, R.box[1] = m0, R.box[2] = n1, R.box[3] = m1;
  else R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  if (whole) {
    if (M.box[2] >= M.box[0]) halo_damage_f(M.box[0], M.box[1], M.box[2], M.box[3]);
    if (R.box[2] >= R.box[0]) halo_damage_f(R.box[0], R.box[1], R.box[2], R.box[3]);
  }
  memcpy(M.box, R.box, sizeof M.box);
  tq[3] = micros();
  // Into the bands (by rows; held wide — by columns): a band draws only its own dots — counted from the bands each dot
  // keeps (internal RAM), then listed
  uint16_t pos[FW_BK + 1];
  memset(pos, 0, sizeof pos);
  for (int k = 0; k < M.hi; k++) {
    const uint8_t b0 = M.b0s[k];
    if (b0 == 255) continue;
    for (int b = b0; b <= M.b1s[k]; b++) pos[b]++;
  }
  int sum = 0;
  for (int b = 0; b < FW_BK; b++) {
    if (sum + pos[b] > FW_BIDX) pos[b] = FW_BIDX - sum;  // (never: a dot spans two bands at most)
    M.b_ofs[b] = sum, sum += pos[b], pos[b] = M.b_ofs[b];
  }
  M.b_ofs[FW_BK] = sum;
  for (int k = 0; k < M.hi; k++) {
    const uint8_t b0 = M.b0s[k];
    if (b0 == 255) continue;
    for (int b = b0; b <= M.b1s[k]; b++)
      if (pos[b] < M.b_ofs[b + 1]) M.b_idx[pos[b]++] = k;
  }
  int nv = 0;
  for (int b = 0; b < FW_BK; b++) nv += M.b_ofs[b + 1] - M.b_ofs[b];
  tq[4] = tq[5] = micros();
  // (flow stat: the frame's parts, the mean and the worst since the last stat)
  const uint32_t part[4] = {tq[1] - tq[0], tq[2] - tq[1], tq[3] - tq[2], tq[5] - tq[3]};
  if (part[2] > M.us_max[2]) M.worst_step = nstep, M.worst_start = M.nstart, M.worst_rec = nrec, M.worst_cs = cs, M.worst_cr = part[2];
  for (int k = 0; k < 4; k++) M.us[k] += part[k], M.us_max[k] = part[k] > M.us_max[k] ? part[k] : M.us_max[k];
  M.us_n++;
  fw_part_boxes(S, M);
  if (fw_cmd_stat) {
    fw_cmd_stat = false;
    const uint32_t n = M.us_n ? M.us_n : 1;
    int places = 0, still = 0;
    for (int q = 0; q < M.ncur; q++) places += M.cur[q]->n;
    for (int k = 0; k < M.hi; k++) still += (M.flag[k] & FF_STILL) != 0;
    static const char *const SCR[] = {"face", "note", "menu", "done", "gone", "empty", "weather", "panel", "agent", "luma"};
    Serial.printf("flow: %s %s, fly %s, pair %s; %d dots (%d used, %d seen, %d flying, %d still), %d places in %d groups, "
                  "%d dropped; path %.0f px\n",
                  SCR[M.scr.s], FW_FACE_NAMES[M.face], FW_FLY_NAMES[M.fly], FW_PAIR_NAMES[M.pair], FW_MAX, M.hi, nv, nf,
                  still, places, M.ncur, M.ndying, M.last_path);
    Serial.printf("flow: motion: speed %.2f, start %.2f, end %.2f, dots %.2f (spring K %.0f D %.1f)\n", M.mspeed, M.mstart,
                  M.mend, M.mdens, M.mk, M.md);
    {  // (the dots on their way: what to — a dot that never lands shows here)
      int lv = 0, none = 0, soft = 0, still2 = 0, other = 0, wait = 0, md[16] = {};
      float far = 0;
      for (int k = 0; k < M.hi; k++) {
        const FwP &p = M.p[k];
        if (!p.fl) continue;
        if (p.fl == 1) { wait++; continue; }
        md[p.mode & 15]++;
        if (p.leave) lv++;
        else if (!p.to) none++;
        else if (fw_soft_kind(p.to->kind)) {
          soft++;
          FwL L;
          fw_live(M, *p.to, M.t, L);
          far = fmaxf(far, fabsf(L.x - fw_fx(p.x)) + fabsf(L.y - fw_fx(p.y)));
        } else if (p.to->kind == FK_STATIC) still2++;
        else other++;
      }
      Serial.printf("flow: on their way: %d waiting; flying — %d leaving, %d to nowhere, %d to the agent's (farthest %.1f px), "
                    "%d to still places, %d to others; by flight:", wait, lv, none, soft, far, still2, other);
      for (int m = 0; m < 16; m++) if (md[m]) Serial.printf(" %d×%d", m, md[m]);
      Serial.printf("\n");
    }
    {
      static const char *const DOTS[] = {"square", "disc", "smooth", "dense", "glow"};
      uint32_t pool = 0;
      for (int k = 0; k < FW_NK * 2 * 16; k++) {
        const uint8_t *q = M.spool + M.stamps[k].ofs;
        for (int r = 0; r < M.stamps[k].nr; r++) pool += 3 + q[2], q += 3 + q[2];
      }
      Serial.printf("flow: letters %s, dot %s %d %%, big pixels %s; stamps %lu KB\n", fw_px.f ? fw_px.f->name : "vector",
                    DOTS[M.skind % 5], (int)lroundf(fw_pfill * 100), fw_pone ? "one dot" : "grid", (unsigned long)(pool / 1024));
    }
    Serial.printf("flow: frame µs mean/max: screens %lu/%lu finger %lu/%lu dots %lu/%lu bands %lu/%lu; "
                  "draw %lu µs a frame (%lu frames)\n",
                  (unsigned long)(M.us[0] / n), (unsigned long)M.us_max[0], (unsigned long)(M.us[1] / n),
                  (unsigned long)M.us_max[1], (unsigned long)(M.us[2] / n), (unsigned long)M.us_max[2],
                  (unsigned long)(M.us[3] / n), (unsigned long)M.us_max[3], (unsigned long)(M.draw_us / n),
                  (unsigned long)M.us_n);
    Serial.printf("flow: a screen (worst since the last stat): built %lu µs (%lu), queued %lu µs (%lu) — the frame's; matched in the "
                  "background %lu µs (%lu); all set off %lu ms after the gesture (%lu)\n",
                  (unsigned long)M.ap[0], (unsigned long)M.ap_max[0], (unsigned long)M.ap[1], (unsigned long)M.ap_max[1],
                  (unsigned long)M.ap[2], (unsigned long)M.ap_max[2], (unsigned long)M.ap[3], (unsigned long)M.ap_max[3]);
    memset(M.ap_max, 0, sizeof M.ap_max);
    Serial.printf("flow: matching µs since the last stat: sort %lu, grid %lu, shorten %lu, elements (all of theirs, with the "
                  "nearest's %lu finds over %lu points) %lu; set off %lu µs in %lu frames\n", (unsigned long)fw_tm[0],
                  (unsigned long)fw_tm[1], (unsigned long)fw_tm[3], (unsigned long)fw_nfind, (unsigned long)fw_npt,
                  (unsigned long)fw_tm[6], (unsigned long)fw_tm[4], (unsigned long)fw_tm[5]);
    memset(fw_tm, 0, sizeof fw_tm), fw_nfind = fw_npt = 0;
    Serial.printf("flow: internal heap %u free, %u in one piece; PSRAM %u free\n",
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    Serial.printf("flow: the worst frame's dots: %d stepped, %d set off, %d records changed; a step %lu cycles (each core's own), "
                  "the pass %lu µs — %lu ns a dot (both cores)\n", M.worst_step, M.worst_start, M.worst_rec,
                  (unsigned long)(M.worst_cs / (M.worst_step ? M.worst_step : 1)), (unsigned long)M.worst_cr,
                  (unsigned long)(M.worst_cr * 1000 / (M.worst_step ? M.worst_step : 1)));
    memset(M.us, 0, sizeof M.us), memset(M.us_max, 0, sizeof M.us_max), M.us_n = 0, M.draw_us = 0;
  }
}

// A dot's stamp, its light added into the band (saturating, 565 in the panel's byte order)
static inline __attribute__((always_inline)) void fw_stamp(const FwRun &M, const FwD &d) {
  const int ix = d.x4 >> 2, iy = d.y4 >> 2;
  const FwStamp &s = M.stamps[(d.k * 4 + (d.y4 & 3)) * 4 + (d.x4 & 3)];
  const uint32_t cr = (uint32_t)d.r * d.a * 31 / 255, cg = (uint32_t)d.g * d.a * 63 / 255, cb = (uint32_t)d.b * d.a * 31 / 255;
  const int y0 = hb.y, y1 = hb.y + hb.rows - 1;
  const uint8_t *q = M.spool + s.ofs;
  for (int r = 0; r < s.nr; r++) {
    const int wdr = (int8_t)q[0], wc0 = (int8_t)q[1], wn = q[2];
    const uint8_t *lvs = q + 3;
    q += 3 + wn;
    const int yy = iy + wdr;
    if (yy < y0 || yy > y1) continue;
    int c0 = ix + wc0, c1 = c0 + wn - 1, j0 = 0;
    if (c0 < hb.x0) j0 = hb.x0 - c0, c0 = hb.x0;
    if (c1 > hb.x1) c1 = hb.x1;
    uint16_t *px = halo_row(yy);
    for (int x = c0, j = j0; x <= c1; x++, j++) {
      const uint32_t lv = lvs[j];
      const uint32_t v = (uint16_t)HALO_PX(px[x]);
      uint32_t R5 = (v >> 11) + ((cr * lv + 32768) >> 16), G6 = ((v >> 5) & 63) + ((cg * lv + 32768) >> 16), B5 = (v & 31) + ((cb * lv + 32768) >> 16);
      R5 = R5 > 31 ? 31 : R5, G6 = G6 > 63 ? 63 : G6, B5 = B5 > 31 ? 31 : B5;
      px[x] = (uint16_t)HALO_PX((uint16_t)(R5 << 11 | G6 << 5 | B5));
    }
  }
}
static void fw_draw(const FaceScreen &S, int i) {
  FwRun *M = S.run[i].fw;
  if (!M || M->v.a <= 0) return;
  const uint32_t t0 = micros();
#ifdef HALO_TALL_BANDS
  const int r0 = hb.x0 < 0 ? 0 : hb.x0 / FW_BW, r1 = hb.x1 / FW_BW;
#else
  const int r0 = hb.y < 0 ? 0 : hb.y / FW_BW, r1 = (hb.y + hb.rows - 1) / FW_BW;
#endif
  for (int b = r0; b <= r1 && b < FW_BK; b++)
    for (int e = M->b_ofs[b]; e < M->b_ofs[b + 1]; e++) {
      const int j = M->b_idx[e];
      if (b != (M->b0s[j] > r0 ? M->b0s[j] : r0)) continue;  // (a dot in several of this band's: once)
      const FwD &d = M->now[j];
      const int c = d.y4 >> 2, re = M->r4[d.k] >> 2;  // (a band drawn in pieces of rows: the dots that reach these rows)
      if (c + re < hb.y || c - re > hb.y + hb.rows - 1) continue;
      fw_stamp(*M, d);
    }
  M->draw_us += micros() - t0;  // (both cores add theirs: the sum of the two)
}

// The finger on Dot flow, while the face screen is shown and still. Up and down — from the edges only (29 Nov 2026, the
// user's word): down from the top edge on the face — the notifications; up from the bottom edge on any other screen —
// back to the face (the rest of the vertical ones there are taken and do nothing: not the gallery's from a notification).
// On the face a swipe up is left to Halo (the gallery, if any), a swipe down past the top edge too. Sideways — not from
// an edge (the left one is Halo's back); a tap; held 450 ms on a notification — its buttons
#define FW_EDGE 70.0f  // px of the screen from its top or bottom edge where an edge swipe starts (Halo's back: OVER_ZONE)
#define FW_SIDE 48.0f  // px from its left or right edge (the weather: in from the right, back from the left)
static void fw_luma_input(FwRun &M, const FaceLayer &L, HaloFinger &f, float x, float y, float dx, float dy) {
  int page = M.scr.s == FS_AGENT ? LU_VOICE : M.scr.s == FS_LUMA ? M.scr.n : LU_FACE;
  auto go = [&](int next) {
    M.ademo_t = 0;
    if (next == LU_VOICE) {
      fw_ag_listen(M,L,true);
      fw_ag_demo(M);
    } else fw_show(M,L,fw_sc(next == LU_FACE ? FS_FACE : FS_LUMA,next),fw_opt(0));
  };
  if (f.drag_start && halo_finger_claim(&M)) M.claimed = true;
  // A short touch during the demo must not cancel its timed release.
  if (M.ademo && M.aph == AP_LISTEN && page == LU_VOICE && !f.down && !M.ademo_t)
    fw_ag_letgo(M,L);
  if (f.down && !f.dragging && !f.owner && !M.held && (page==LU_FACE || page==LU_VOICE) &&
      halo_ms()-f.t0>550 && fw_hypot(dx,dy)<12) {
    M.held=M.aheld=true;
    M.ademo_t=0;
    fw_ag_listen(M,L,false);
  }
  if (M.aheld && !f.down) M.aheld=false, fw_ag_letgo(M,L);
  // Reserve a horizontal drag starting at the physical left edge, even beside a slider.
  const bool edgeBack = page != LU_FACE && f.x0 < FW_SIDE && f.horiz && M.claimed;
  const bool slide = !edgeBack && page==LU_QUICK && y>=80 && y<326 && M.claimed && f.horiz;
  if (edgeBack) {
    if (f.released && !M.held && f.x - f.x0 > 40) go(page == LU_APPS ? LU_FACE : LU_APPS);
  } else if (slide || (f.tap && !f.owner && !M.held && page==LU_QUICK && y>=80 && y<326)) {
    float v=roundf(20*fw_c01((x+dx-51)/400))/20;
    if (fabsf(v-(y<209 ? fw_hw_bright() : fw_hw_vol()))>0.024f) {
      if (y<209) fw_hw_bright_set(v); else fw_hw_vol_set(v);
      fw_show(M,L,M.scr,fw_opt(0,true));
    }
  } else if (f.released && M.claimed && !M.held && fw_hypot(dx,dy)>40) {
    if (page==LU_FACE) go(f.horiz ? (dx<0 ? LU_SKY : LU_POWER) : (dy<0 ? LU_APPS : LU_QUICK));
  } else if (f.tap && !f.owner && !M.held) {
    if (page==LU_FACE || y>=80) switch(page) {
      case LU_FACE: go(y<102 ? (x>260 ? LU_POWER : LU_QUICK) :
                       y>295 && x<176 ? LU_SKY : y>295 && x>327 ? LU_VOICE : LU_APPS); break;
      case LU_APPS: if(y>82) go(LU_SKY+(y>=225 ? 3 : 0)+(x<175 ? 0 : x<327 ? 1 : 2)); break;
      case LU_SKY: {
        const int skies[]={WS_RAIN,WS_SUN,WS_PARTLY,WS_CLOUD,WS_SNOW};
        int k=0;
        while(k<5 && M.wsky!=skies[k]) k++;
        M.wsky=skies[(k+1)%5];
        go(page); break;
      }
      case LU_QUICK: if(y>=326) go(LU_PREF); break;
      case LU_PREF:
        if(y>=85 && y<180) M.luStill=!M.luStill;
        else if(y>=180 && y<275) M.lu12=!M.lu12;
        else if(y>=275) { go(LU_QUICK); break; }
        go(page); break;
      case LU_BOT:
        if(y>=295) M.luBot=x>246 ? 0 : M.luBot==1 ? 2 : 1;
        else if(y>205 && x>220 && !M.luBot) M.luRoom=!M.luRoom;
        go(page); break;
      case LU_VOICE: if (M.aph==AP_ANSWER) go(LU_VOICE); break;
      default: break;
    }
  }
  if (!f.down) M.held=M.claimed=false;
}

static void fw_input(const FaceScreen &S) {
  HaloFinger &f = halo_finger;
  for (int i = S.n - 1; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    FwRun *M = S.run[i].fw;
    if (L.kind != FL_FLOW || L.hidden || !M || !M->seen) continue;
    if (!halo_nav_on_face() || halo_nav_over() || fc_calm) {
      M->claimed = M->held = false;
      return;
    }
    const float sc = M->sc > 0 ? M->sc : 1;
    const float x = FW_CX + (f.x - M->cx) / sc, y = FW_CY + (f.y - M->cy) / sc;
    const float x0 = FW_CX + (f.x0 - M->cx) / sc, y0 = FW_CY + (f.y0 - M->cy) / sc;
    if (M->face == FW_LUMA) return fw_luma_input(*M,L,f,x0,y0,x-x0,y-y0);
    if (f.drag_start) {
      const bool top = f.y0 < FW_EDGE, bot = f.y0 > HALO_H - FW_EDGE, left = f.x0 < FW_SIDE, right = f.x0 > HALO_W - FW_SIDE;
      const bool face = M->scr.s == FS_FACE, wx = M->scr.s == FS_WX, pnl = M->scr.s == FS_PANEL;
      // (sideways: the weather's and the panel's — all; the face's — from the right edge to the left, from the left one to
      // the right, or not from an edge)
      const bool mine = f.horiz ? wx || pnl || (face && ((right && f.x < f.x0) || (left && f.x > f.x0))) || f.edge == HALO_EDGE_NONE
                                : !face || (f.y > f.y0 && top);
      if (mine && halo_finger_claim(M)) {
        M->claimed = true, M->v_top = top, M->v_bot = bot, M->h_left = left, M->h_right = right, M->pdrag = -1;
        if (pnl)  // (on a slider, along it: it is the slider's — the value follows the finger from where it stood)
          for (int k = fw_nhit - 1; k >= 0; k--) {
            const FwHit &h = fw_hits[k];
            if (h.kind != PH_SLIDE || x0 < h.x0 || x0 > h.x1 || y0 < h.y0 || y0 > h.y1 || f.horiz == h.y) continue;
            M->pdrag = (int8_t)k, M->pv0 = h.id ? fw_hw_vol() : fw_hw_bright(), M->pp0 = h.y ? y0 : x0, M->plast = -1;
            break;
          }
      }
    }
    if (M->claimed && M->pdrag >= 0 && f.down && M->scr.s == FS_PANEL) fw_panel_drag(*M, L, x, y);
    if (f.down && !f.dragging && !f.owner && !M->held && M->scr.s == FS_NOTE && halo_ms() - f.t0 > 450 &&
        fw_hypot(x - x0, y - y0) < 12)
      M->held = true, fw_hold(*M, L);
    // the agent: a finger held still ~0.55 s on the face (or on its answer) — it listens; let go — it thinks, answers
    if (f.down && !f.dragging && !f.owner && !M->held && (M->scr.s == FS_FACE || (M->scr.s == FS_AGENT && M->aph != AP_LISTEN)) &&
        halo_ms() - f.t0 > 550 && fw_hypot(x - x0, y - y0) < 12)
      M->held = M->aheld = true, M->ademo_t = 0, fw_ag_listen(*M, L, false);
    if (M->aheld && !f.down) M->aheld = false, fw_ag_letgo(*M, L);
    if (f.released && M->claimed && M->pdrag >= 0) M->claimed = false, M->pdrag = -1;  // (a slider let go)
    if (f.released && M->claimed) {
      M->claimed = false;
      if (!M->held) {
        const float dx = x - x0, dy = y - y0;
        if (f.horiz) {
          if (fabsf(dx) > 40 || fabsf(f.vx) > 400) {
            if (M->scr.s == FS_FACE && M->h_right && dx < 0) fw_wx_open(*M, L, 1);  // (from the right edge: the weather)
            else if (M->scr.s == FS_FACE && M->h_left && dx > 0) {  // (from the left edge: what the top edge does not open)
              M->after = 0;
              if (M->ptop) fw_open_notes(*M, L, -1);
              else fw_panel_open(*M, L);
            } else if (M->scr.s == FS_PANEL) {
            }
            else if (M->scr.s == FS_WX) {
              if (M->h_left && dx > 0) fw_up(*M, L);  // (from the left edge: back)
              else fw_wx_var(*M, L, dx < 0 ? 1 : -1);
            } else fw_side(*M, L, dx < 0 ? 1 : -1);
          }
        } else if (fabsf(dy) > 40 || fabsf(f.vy) > 400) {
          if (dy > 0 && M->v_top) fw_down(*M, L);
          else if (dy < 0 && (M->v_bot || M->scr.s == FS_PANEL || M->scr.s == FS_AGENT)) fw_up(*M, L);  // (the panel, the agent: up from anywhere)
        }
      }
    }
    if (f.tap && !f.owner && !M->held) fw_tapped(*M, L, x0, y0);
    if (!f.down) M->held = false, M->claimed = false;
    return;
  }
}
// flow face N · bg N · fly N|name · pair N|name · down · up · left (right to left) · right · tap · hold · refill · stat
static void fw_command(const char *a) {
  while (*a == ' ') a++;
  auto num = [](const char *s, const char *const *names, int n) {
    while (*s == ' ') s++;
    for (int k = 0; k < n; k++) if (!strcmp(s, names[k])) return k;
    return atoi(s);
  };
  if (!strcmp(a, "stat")) { fw_cmd_stat = true; return; }
  if (!strncmp(a, "face ", 5)) fw_cmd_face = num(a + 5, FW_FACE_NAMES, 4);
  else if (!strncmp(a, "bg ", 3)) fw_cmd_bg = atoi(a + 3);
  else if (!strncmp(a, "pair ", 5)) fw_cmd_pair = num(a + 5, FW_PAIR_NAMES, 2);
  else if (!strcmp(a, "refill")) fw_cmd_refill = true;
  else if (!strncmp(a, "font ", 5)) fw_cmd_font = atoi(a + 5);
  else if (!strcmp(a, "wx")) fw_cmd_gesture = 7;
  else if (!strncmp(a, "wx ", 3)) fw_cmd_wv = num(a + 3, FW_WV_NAMES, WV_N);
  else if (!strncmp(a, "sky ", 4)) fw_cmd_wsky = num(a + 4, FW_WS_NAMES, WS_N);
  else if (!strcmp(a, "panel")) fw_cmd_gesture = 8;
  else if (!strncmp(a, "panel ", 6)) fw_cmd_pl = num(a + 6, FW_PL_NAMES, PL_N);
  else if (!strcmp(a, "agent")) fw_cmd_gesture = 9;
  else if (!strncmp(a, "agent ", 6)) fw_cmd_av = num(a + 6, FW_AV_NAMES, AV_N);
  else if (!strncmp(a, "asize ", 6)) {  // (flow asize Q A — the question's and the answer's size, 0..5: × 1 … 2.5)
    int q = 0, w = 0;
    if (sscanf(a + 6, "%d %d", &q, &w) < 2) w = q;
    fw_cmd_az = (q < 0 ? 0 : q % AZ_N) * 8 + (w < 0 ? 0 : w % AZ_N);
  } else if (!strcmp(a, "listen")) fw_cmd_gesture = 10;
  else if (!strcmp(a, "letgo")) fw_cmd_gesture = 11;
  else if (!strncmp(a, "dot ", 4)) fw_cmd_dot = atoi(a + 4);
  else if (!strncmp(a, "fill ", 5)) fw_cmd_fill = atoi(a + 5);
  else if (!strncmp(a, "big ", 4)) fw_cmd_one = strstr(a + 4, "one") || atoi(a + 4) == 1 ? 1 : 0;
  else if (!strcmp(a, "down")) fw_cmd_gesture = 1;
  else if (!strcmp(a, "up")) fw_cmd_gesture = 2;
  else if (!strcmp(a, "left")) fw_cmd_gesture = 3;
  else if (!strcmp(a, "right")) fw_cmd_gesture = 4;
  else if (!strcmp(a, "tap")) fw_cmd_gesture = 5;
  else if (!strcmp(a, "hold")) fw_cmd_gesture = 6;
  else return;
  fw_cmd_seq++;
}
