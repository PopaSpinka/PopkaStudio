// shade_watch.h — the watch's quick settings panel (the 2.06: HALO_WATCH tall, HALO_WATCH_WIDE held wide; the round boards
// since 2 Dec 2026 — QS_ROUND: a disc, an arc slider, the status line along the top arc; their old fixed Wear OS panel,
// shade_round.h, is this one's default now — the same numbers),
// built in the studio (web/mockups/watch206-shade.html, picked 26 Nov 2026): its buttons and sliders anywhere and of any
// size (2C — free), each button's shape, colours, icon, name, second line and their sizes, what a tap and a hold do;
// sliders in three looks (4A Wear OS 6's segments, 4B a bar that fills, 4C a standing column) for the brightness and the
// volume; the status line along the top (5B), the chip at the bottom (today's) or none, its pieces in any order.
//
// The panel comes as lines (the studio writes them: layers.h's QS_LINES at Load; the page's engine and Live — the
// command qs; a line may end with " #xx" — the sum of the bytes before it, a garbled one is dropped):
//   qs reset                                — no items, the status line as default
//   qs st W B S INK CHIP L R                — the status line: W t|b|n (top, bottom, none), the battery i|d|r (icon,
//                                             drawn with its level, ring), size px, the colours of its pieces and of the
//                                             chip (hex; "-" — the accent's), the pieces at the left and at the right
//                                             (comma lists of time date bat pct wifi bt steps wx mute chg aod; "-")
//   qs b I X Y W H SH IC C ON INK ONK IS TS LB TAP HOLD M|NAME|SUB
//                                           — button I: its box (px), shape c|r|p|s (circle, rounded, pill, square),
//                                             icon (a Font Awesome code point, hex; 0 — none), colours off and on, of the
//                                             icon and text off and on ("-" — the accent's), the icon's and the text's
//                                             size, the name n|i|u (none, inside, under), what a tap and a hold do (-
//                                             wifi mute aod off lock vol studio, or sN — open screen N), M 1 — a pill turns into
//                                             a rounded square when on (Wear OS 6); its name and second line ("~" — its
//                                             state: On / Off)
//   qs s I X Y W H LOOK WHAT C ON INK       — slider I: look seg|fill|col|arc (arc: the round board's, along the glass —
//                                             its box is its frame), what b|v (the brightness, the volume)
//   qs m I X Y W H C ON INK P               — the player I (2nd round's 2A): a card — the song, the artist, its line,
//                                             back · play/pause · forward; what plays: the radio while it plays, else
//                                             the watch's music
//   qs v I X Y W H LOOK P [C]               — the robot vacuum I (3 Dec 2026, web/mockups/watch206-shade-vacuum5.html;
//                                             vacuum.h's robot, in a firmware with Vacuum): LOOK c — one cell (5 "Ribbon":
//                                             a tap — Mop, Vacuum, Cancel with a countdown along its edge, working — Dock?),
//                                             b — the bar Mop | Dock | Vacuum (3 "Taffy": a tap on a part does it); its page;
//                                             C — its ground (- or none: the bar's the app's track, else the panel's box)
//   qs ic K | qs ib K R HEX…                — own icon K (2nd round's 4A): a 48 × 48 mask, 4 bits a pixel; its rows from R,
//                                             24 bytes each in hex (a button's icon "oK" — that one)
//   qs pg N M|NAME0|NAME1…                   — N pages from the left, M — the main one (it comes out first); their names
//                                             (a button's line ends "… M P|NAME|SUB", a slider's "… INK P": its page P)
//   qs pl DX DY DS NX NY NS                 — the pages' dots: their middle (px; "-" — where they were), their size (%);
//                                             the page's name: its middle, its letters (px) — the 2.06's (3 Dec 2026)
//   qs lk N                                 — locked (a button's Lock): a finger held on the glass N seconds unlocks,
//                                             a ring fills meanwhile (power.h; 0 — only the button's long press)
//   qs show P                               — page P now (the editor: the page being edited)
//   qs dump | taken | forget                — the panel as it is now ("QS <line>"… "QS END"); the studio took what was
//                                             edited on the watch; drop that (the firmware's own panel at the next start)
// Edited on the watch (2nd round's 3A): a hold on an empty spot of the open panel — the items wobble, "−" takes one away,
// a drag moves one (snapping to the others' edges and middles), Done keeps it: in flash (with the sum of the firmware's
// own lines — another Load drops it), "QSEDIT 1" in the log and qsedit=1 in hello: the studio offers to take it (3.1A).
// A panel sent by Live drops it too.
//   qs n N                                  — N items (the rest gone): the panel is whole, the frame task takes it
//   qs default                              — today's panel (a layer not edited in the editor yet)
// Without lines (a layers.h made before) — today's panel (3A of web/mockups/watch206-screens.html): the brightness, six
// buttons, the chip.
//
// Smooth (measured 26 Nov 2026 on the 2.06 held wide: frames up to 22.6 ms while the panel came, 12 of 44 late): the
// face under the panel isn't dimmed and isn't laid out again while the panel is out (8 Dec 2026: the frame is the
// panel alone), and the panel's black is drawn only along its lower edge — the rows above it are the band's own
// black (the face isn't drawn there: shade_cut_under).
//
// What works: Brightness — Display's (settings.h: its 8 steps, saved; without
// Display the panel keeps its own under the same flash key); Volume and Mute — the speaker's (volume.h); Wi-Fi — the
// project's (a tap: the time and the weather now); Studio — Wi-Fi for the studio's Load and Live on battery (ota.h);
// Always On — on/off now; Lock and Screen off — the Buttons' actions
// (power.h); a screen of the project — opened from the button, as a face layer's link; the battery — the power chip's
// (read from loop() every 5 s).
// Included from face.h on a watch (the 2.06, the round boards) in a firmware with the layer (FN_SHADE), and in its page.

#define SH_TRAVEL ((float)HALO_H)
#define SH_PANEL_R ((float)HALO_GLASS_R)  // the panel's lower corners (the glass's)
#define SH_SEGS 8        // the brightness's steps (Display's)
#define QS_MAX 24         // items
#define QS_PIECES 8       // status pieces on a side
#define QS_POOL 240       // drawn items
#define QS_OWN 12         // own icons (48 × 48 masks, painted as the others)
#define QS_PAGES 6        // pages (sideways, one of them the main one — 2nd round's 1A: the dots at the bottom, the name in
                          // the status line's middle)
#if defined(HALO_ROUND)
// The round board (2 Dec 2026, web/mockups/round-shade-custom.html: 1B the whole disc — items anywhere inside the glass,
// 2A a slider along the edge, 3C the status line along the top arc, the chip or none; 4A today's Wear OS panel is these
// items): the panel is a black disc sliding down, its lower edge an arc
#define QS_ROUND 1
#define QS_LINE_Y HALO_SZ(32.0f)   // (the editor's box of the top line)
#define QS_LINE_X HALO_SZ(120.0f)
#define QS_CHIP_Y HALO_SZ(387.0f)  // (the old Wear OS panel's chip)
#define QS_DOTS_Y HALO_SZ(432.0f)
#define QS_CHIP_MIN HALO_SZ(150.0f)
#elif defined(HALO_WATCH_WIDE)
#define QS_LINE_Y 30.0f   // the status line's middle
#define QS_LINE_X 54.0f   // its ends from the sides (27 Nov 2026: 30 put them ~10 px past the glass's R114 arc)
#define QS_CHIP_Y 370.0f  // the chip's
#define QS_DOTS_Y 401.0f  // the pages' dots
#else
#define QS_LINE_Y 32.0f
#define QS_LINE_X 52.0f
#define QS_CHIP_Y 448.0f
#define QS_DOTS_Y 489.0f
#endif
#ifndef QS_ROUND
#define QS_ROUND 0
#endif
#ifndef QS_CHIP_MIN
#define QS_CHIP_MIN 96.0f
#endif
// What a button does (a tap, a hold); power.h's shade_power takes SI_*
enum : uint8_t { SI_WIFI, SI_MUTE, SI_AOD, SI_OFF, SI_LOCK, SI_VOL, SI_STUDIO, SI_THEME, SI_NFS, SI_MAPC, SI_ROAM, SI_MAPHOME, SI_MAPDEMO, SI_MAPGPS, SI_MAPSIGNS, SI_N };  // (SI_THEME: theme.h — one colour on / off)
enum : uint8_t { QA_NONE = 0xFF, QA_SCREEN = 100 };  // (QA_SCREEN + N — open screen N)
enum : uint8_t { QP_TIME, QP_DATE, QP_BAT, QP_PCT, QP_WIFI, QP_BT, QP_STEPS, QP_WX, QP_MUTE, QP_CHG, QP_AOD, QP_N };
static const char *const QP_NAME[QP_N] = {"time", "date", "bat", "pct", "wifi", "bt", "steps", "wx", "mute", "chg", "aod"};
// Font Awesome (gl_qs_ic*, solid): wifi, volume-xmark, clock, bolt, shoe-prints, cloud-sun, minus, plus, sun, volume-high,
// battery empty … full; bluetooth-b — the brands' (gl_qs_br*)
static const char QI_WIFI[] = "\xEF\x87\xAB", QI_MUTE[] = "\xEF\x9A\xA9", QI_CLOCK[] = "\xEF\x80\x97", QI_BOLT[] = "\xEF\x83\xA7",
                  QI_SHOE[] = "\xEF\x95\x8B", QI_CLOUD[] = "\xEF\x9B\x84", QI_MINUS[] = "\xEF\x81\xA8", QI_PLUS[] = "\xEF\x81\xA7",
                  QI_SUN[] = "\xEF\x86\x85", QI_VOL[] = "\xEF\x80\xA8", QI_BT[] = "\xEF\x8A\x94";
static const char *const QI_BAT[5] = {"\xEF\x89\x84", "\xEF\x89\x83", "\xEF\x89\x82", "\xEF\x89\x81", "\xEF\x89\x80"};  // empty … full
extern const HaloFont gl_qs_ic32, gl_qs_ic48, gl_qs_br32, gl_qs_br48, gl_qs_t16, gl_qs_t20, gl_qs_t26, gl_qs_n18, gl_qs_n24;
#if QS_ROUND
extern const HaloFont gl_qs_ic20, gl_qs_br20;  // (the status line along the arc: its icons baked at their size — an arc isn't scaled)
#endif

#define SH_VOL 1  // the speaker's volume (volume.h: settings.h brings it in with the panel)
// Wi-Fi: on the board — the firmware's own (FN_WIFI); in the editor's page — the project's, sent by the page
#ifdef __EMSCRIPTEN__
static bool sh_wifi;
#else
static const bool sh_wifi = FN_WIFI;
#endif

// power.h's: Always On on/off, the Lock and Screen off actions, Wi-Fi's "now" (defined there)
static bool shade_aod_is_on();
static void shade_power(int what);
// ota.h's: Studio — Wi-Fi on battery for the studio's Load and Live (26 Nov 2026: else, on battery, Wi-Fi only on USB)
static bool shade_studio_is_on();
static void shade_studio(bool on);
#if defined(FN_UPDATER) && FN_UPDATER && !defined(__EMSCRIPTEN__)
static void um_go(const char *why);  // (updmode.h: Update mode — the panel's Studio on a watch without Wi-Fi)
#endif

// ---------- The panel as described ----------
struct QsItem {
  char kind;                      // 'b' a button, 's' a slider, 'm' the player, 'v' the vacuum (0 — none)
  int16_t x, y, w, h;
  char shape, label, look, what;  // c r p s; n i u; seg: s, fill: f, col: c, arc: a (the round board); brightness b, volume v
  char ic[5];                     // the icon (UTF-8; empty — none)
  int8_t own;                     // an own icon instead (−1 — none)
  int32_t color, on, ink, onink;  // −1 — the accent's
  uint8_t isize, tsize, tap, hold;
  bool morph;
  uint8_t page;                   // its page (sideways)
  char text[48], sub[40];         // the name, the second line ("~" — On / Off); UTF-8: a Russian letter 2 bytes
  // run: the shape's spring, the middles of the letters at the fonts used
  HaloSpring onspr;
  HaloSpring sv;                  // a slider: how far it is filled (0..1) — the finger's place while dragged, else springing
                                  // to its value (26 Nov 2026: it was the value's steps — the fill jumped ~50 px, 7 times a s)
  float mid_ic, mid_t, mid_s;
  // an arc slider (the round board): its middle line's radius, its thickness, from a0 to a1 (radians from 12 o'clock,
  // clockwise), at the bottom of the screen — all from its box (qs_arc_fit)
  float arm, at, aa0, aa1;
  bool abot;
  // the vacuum (look c — the cell: b — the bar): the choice waiting for its countdown, how far it went (s); the icon shown
  // and the one before it, since when (s); the bar — the Vacuum app's slider: its knob's place (px from the track's left
  // end) and size, where the finger holds it
  uint8_t vpend, vkey, vpk;
  float vcd, vkt, vofs, vlead, vtail;  // (look t — "Taffy": the light's leading and trailing ends, parts 0..2)
  int8_t vdet;
  HaloSpring vx, vsc;
};
struct QsStatus {
  char where, bat;  // t b n; i d r
  uint8_t size;
  int32_t ink, chip;
  uint8_t left[QS_PIECES], right[QS_PIECES], nl, nr;
};
struct QsSpec {
  QsItem it[QS_MAX];
  int n;
  QsStatus st;
  uint8_t pages, main;             // how many pages, which one comes out first
  char pname[QS_PAGES][32];        // their names (UTF-8)
  int16_t dot_x, dot_y, nm_x, nm_y; // the dots' middle, the name's (−1 — the board's own place: QS_DOTS_Y, QS_LINE_Y)
  uint16_t dot_s, nm_s;            // the dots' size (%), the name's letters (px)
  float pmid;                      // (run) the names' middle of the letters
  uint8_t unlock_s;                // locked: a finger held this long unlocks (seconds; 0 — only the button's long press)
  bool fade;                       // it comes as the gallery does (lib/Halo's Fade, mirrored): the line "mo f"
};
static QsSpec *qs, *qs_in;  // (PSRAM) what is drawn; what the lines build (the frame task takes it: qs_take)
static volatile bool qs_new;
static bool qs_had_lines;
struct QsOwn {  // an own icon: a mask built from its lines
  uint8_t bits[48 * 24], ext[48 * 2];
  HaloMask m;
};
static QsOwn *qs_own;  // (PSRAM) QS_OWN
#ifndef __EMSCRIPTEN__
static portMUX_TYPE qs_mux = portMUX_INITIALIZER_UNLOCKED;
#endif

static HaloItem *sh_it;           // the pool (PSRAM): laid out every frame
static int sh_n, sh_n_was;
static float sh_px;               // the live panel: how far it is out (finger travel, px)
static float sh_px0, sh_y0;       // the drag: where it started
static bool sh_drag;
static float sh_tw_from, sh_tw_to = -1, sh_tw_t, sh_tw_dur;  // the tween after the finger (to < 0 — none)
static int sh_slider = -1;        // the slider under the finger (its item)
static int sh_sv_drag = -1;       // the slider the finger drags now: its fill is the finger's (not its spring's)
static uint8_t sh_slider_part;    // where on it the finger came down: 0 — along it, 1 "−", 2 "+" (today's look)
static float sh_rel_v, sh_rel_last;  // the drag: the slider's value (0..1) it moves, the finger's last place along it
#define SH_SLOP 3.0f  // px along a slider before it moves: a tap's wobble is less (the finger's own slop — 10 px — was felt as a
                      // lag: slow fine moves, 20 px in 0.7 s, took a third of a second to start; the user, 26 Nov 2026)
static HaloSpringK K_SH_SV;
static bool sh_held;              // the press became a hold: its action is done, no tap at the end
static uint8_t sh_owner;          // (halo_finger_claim)
static HaloSpring sh_pg;          // the page shown (fractional while paging)
static HaloSpringK K_SH_PG;
static bool sh_paging;            // the finger pages
static float sh_pg0;
static volatile int sh_show = -1;  // qs show P (the editor's page)
static bool sh_edit;              // editing on the watch
static int sh_emove = -1;         // the item being moved
static float sh_eox, sh_eoy;
static volatile bool qs_save_req, qs_forget_req, qs_taken_req;  // (flash: from loop())
static bool qs_edited;            // the panel edited on the watch, not taken by the studio yet
static uint32_t qs_base;          // the sum of the firmware's own lines (QS_LINES)
static bool sh_vol_live, sh_vol_was;  // HaloWatch's volume screen laid out this frame / the last
static HaloItem *sh_ground;        // the panel's black along its lower edge (shade_draw: only its rows under cover_y)
static float sh_cover_y = -1;     // the rows above it are all under the panel (it is opaque): the face isn't drawn there
static HaloEase sh_ease;
static HaloSpringK K_SH_MORPH;
static volatile int sh_cmd = -1;  // shade open|close (1, 0), shade alone (2)
static volatile int sh_bat = -1;  // the battery's percent (−1 — not known)
static volatile bool sh_chg;      // charging
static char sh_pct[8], sh_steps[12], sh_wx[8];
struct ShHit {
  float x0, y0, x1, y1;
  uint8_t item, part;  // part: 0 — the item, 1 — a slider's "−", 2 — its "+"
};
PW_COLD(ShHit, sh_hits, [QS_MAX * 3 + 8]);  // (edited on the watch an item takes three; Done comes last: with 11 on a page it had no room)
static int sh_hit_n;

// Brightness: Display's steps when the firmware has Display, else the panel's own (the same table and flash key)
#if HAS_DISPLAY
static int sh_bright() { return dp_value; }
static float sh_bright_f() { return dp_fine >= 0 ? (float)dp_fine : (float)dp_value; }  // (between the steps too)
static void sh_bright_set(int v) { dp_set(v); }
static void sh_bright_fine(float s) { dp_set_fine(s); }
static void sh_bright_tick(float) {}
static void sh_bright_load() {}
static void sh_bright_save() {}
#else
static const uint8_t SH_LEVEL[SH_SEGS + 1] = {24, 34, 48, 66, 90, 118, 150, 180, 255};  // Display's (settings.h)
static volatile int sh_bv = 7;  // = 180, HaloWatch's
static float sh_bshown = 7, sh_bfrom = 7, sh_bt = 9;
static float sh_bfine = -1, sh_bfsaved = -2;  // between the steps (Fill and Column: smooth, as Display's dp_fine), −1 — none
static Preferences sh_prefs;
static int sh_bsaved = -1;
static uint32_t sh_bchanged;
static int sh_bright() { return sh_bv; }
static float sh_bright_f() { return sh_bfine >= 0 ? sh_bfine : (float)sh_bv; }
static void sh_bright_set(int v) {
  v = constrain(v, 0, SH_SEGS);
  if (v == sh_bv && sh_bfine < 0) return;
  sh_bfrom = sh_bshown, sh_bt = 0, sh_bv = v, sh_bfine = -1, sh_bchanged = halo_ms();
}
static void sh_bright_fine(float s) {
  s = halo_clamp01(s * (1.0f / SH_SEGS)) * SH_SEGS;
  if (s == sh_bfine) return;
  sh_bfrom = sh_bshown, sh_bt = 0, sh_bfine = s, sh_bv = (int)(s + 0.5f), sh_bchanged = halo_ms();
}
static void sh_bright_tick(float dt) {  // 150 ms to the new step, as Display's
  sh_bt = fminf(sh_bt + dt, 9);
  const float k = halo_clamp01(sh_bt * (1 / 0.15f));
  sh_bshown = sh_bfrom + (sh_bright_f() - sh_bfrom) * (1 - (1 - k) * (1 - k));
  const float s = halo_clamp01(sh_bshown * (1.0f / SH_SEGS)) * SH_SEGS;
  const int i = min((int)s, SH_SEGS - 1);
  pw_awake_level = (int)lroundf(SH_LEVEL[i] + (SH_LEVEL[i + 1] - SH_LEVEL[i]) * (s - i));
}
static void sh_bright_load() {  // before halo_begin: the panel starts at it
  sh_prefs.begin("popkawatch", false);
  sh_bv = sh_bsaved = constrain((int)sh_prefs.getUChar("bright", 7), 0, SH_SEGS);
  sh_bshown = sh_bfrom = sh_bv;
  pw_awake_level = SH_LEVEL[sh_bv];
  const float f = sh_prefs.getFloat("brightf", -1);
  sh_bfsaved = f;
  if (f >= 0 && f <= SH_SEGS && (int)(f + 0.5f) == sh_bv) sh_bfine = sh_bshown = sh_bfrom = f, sh_bt = 9, sh_bright_tick(0);
}
static void sh_bright_save() {  // into flash a second after it settles
  if (halo_ms() - sh_bchanged <= 1000) return;
  if (sh_bv != sh_bsaved) sh_bsaved = sh_bv, sh_prefs.putUChar("bright", (uint8_t)sh_bv);
  if (sh_bfine != sh_bfsaved) sh_bfsaved = sh_bfine, sh_prefs.putFloat("brightf", sh_bfine);
}
#endif
static void qs_flash_save();
static void qs_flash_flag(bool forget);
static void shade_poll() {  // loop(): the panel's own brightness into flash; the battery every 5 s (the I2C bus — here)
  sh_bright_save();
#ifndef __EMSCRIPTEN__
  if (qs_save_req) qs_save_req = false, qs_flash_save();  // (edited on the watch: Done)
  if (qs_taken_req) qs_taken_req = false, qs_flash_flag(false);
  if (qs_forget_req) qs_forget_req = false, qs_flash_flag(true);
#endif
  static uint32_t last;
  if (sh_bat >= 0 && halo_ms() - last < 5000) return;
  last = halo_ms();
  const HaloBattery b = halo_battery();
  sh_bat = b.ok && b.present ? b.percent : -1;
  sh_chg = b.ok && b.charging;
}

// ---------- Colors ----------
static uint32_t sh_mix(uint32_t a, uint32_t b, float t) {
  t = halo_clamp01(t);
  uint32_t out = 0;
  for (int s = 0; s < 24; s += 8) {
    const float ca = (a >> s) & 255, cb = (b >> s) & 255;
    out |= (uint32_t)lroundf(ca + (cb - ca) * t) << s;
  }
  return out;
}
static uint32_t sh_on_accent(uint32_t c) {  // the icon on the accent: the accent's own hue, deep
  const int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255, m = min(r, min(g, b)) * 7 / 10;
  return (uint32_t)((r - m) * 45 / 100) << 16 | (uint32_t)((g - m) * 45 / 100) << 8 | (uint32_t)((b - m) * 45 / 100);
}
struct QsPal {
  uint32_t acc, box, ink, on;  // the accent, the containers, the icons and text on them, the icon on the accent
};
static uint32_t qs_c(int32_t c, uint32_t dflt) { return c < 0 ? dflt : (uint32_t)c; }

// ---------- The fonts: the size asked — the nearest baked one at or above it, scaled down ----------
static const HaloFont &qs_letters(int px, float &s) {
  const HaloFont &f = px <= 16 ? gl_qs_t16 : px <= 20 ? gl_qs_t20 : gl_qs_t26;
  s = (float)px / f.size;
  return f;
}
static const HaloFont &qs_digits(int px, float &s) {
  const HaloFont &f = px <= 18 ? gl_qs_n18 : gl_qs_n24;
  s = (float)px / f.size;
  return f;
}
static const HaloFont &qs_icons(const char *ic, int px, float &s) {  // (Bluetooth — Font Awesome's brands)
  const bool brand = !strcmp(ic, QI_BT);
  const HaloFont &f = px <= 32 ? (brand ? gl_qs_br32 : gl_qs_ic32) : (brand ? gl_qs_br48 : gl_qs_ic48);
  s = (float)px / f.size;
  return f;
}

// ---------- The lines ----------
static void qs_utf8(uint32_t cp, char *out) {
  if (!cp) return (void)(out[0] = 0);
  if (cp < 0x80) out[0] = cp, out[1] = 0;
  else if (cp < 0x800) out[0] = 0xC0 | cp >> 6, out[1] = 0x80 | (cp & 63), out[2] = 0;
  else out[0] = 0xE0 | cp >> 12, out[1] = 0x80 | (cp >> 6 & 63), out[2] = 0x80 | (cp & 63), out[3] = 0;
}
// A name cut short by its buffer in the middle of a letter (p — the next byte of the line): back to before that letter
static int qs_whole(const char *buf, int k, const char *p) {
  if (((uint8_t)*p & 0xC0) == 0x80)
    while (k > 0 && ((uint8_t)buf[--k] & 0xC0) == 0x80) {}
  return k;
}
static const char *qs_word(const char *p, char *w, int n) {  // the next word (up to a space or "|")
  while (*p == ' ') p++;
  int k = 0;
  while (*p && *p != ' ' && *p != '|') {
    if (k < n - 1) w[k++] = *p;
    p++;
  }
  w[k] = 0;
  return p;
}
static int32_t qs_color(const char *w) { return w[0] == '-' || !w[0] ? -1 : (int32_t)(strtoul(w, nullptr, 16) & 0xFFFFFF); }
static uint8_t qs_action(const char *w) {
  static const char *const A[SI_N] = {"wifi", "mute", "aod", "off", "lock", "vol", "studio", "theme", "nfs", "mapc", "roam", "maphome", "mapdemo", "mapgps", "mapsigns"};
  if (w[0] == 's' && w[1] >= '0' && w[1] <= '9') return QA_SCREEN + constrain(atoi(w + 1), 0, 100);
  for (int i = 0; i < SI_N; i++)
    if (!strcmp(w, A[i])) return i;
  return QA_NONE;
}
static void qs_pieces(const char *w, uint8_t *to, uint8_t &n) {
  n = 0;
  while (*w && n < QS_PIECES) {
    char one[8];
    int k = 0;
    while (*w && *w != ',') {
      if (k < 7) one[k++] = *w;
      w++;
    }
    one[k] = 0;
    if (*w == ',') w++;
    for (int i = 0; i < QP_N; i++)
      if (!strcmp(one, QP_NAME[i])) to[n++] = i;
  }
}
static void qs_status_default(QsStatus &st) {
  st = {};
  st.where = 'b', st.bat = 'i', st.size = 18, st.ink = st.chip = -1;
  st.left[0] = QP_BAT, st.left[1] = QP_PCT, st.left[2] = QP_WIFI, st.nl = 3;
}
static void qs_default(QsSpec &S);
#define QS_UNLOCK_S 6  // (4 Dec 2026, the user's 2.06 in a case — no buttons at hand: "hold 6–8 s")
static void qs_pl_default(QsSpec &S) {
  S.dot_x = S.dot_y = S.nm_x = S.nm_y = -1, S.dot_s = 100, S.nm_s = 0, S.unlock_s = QS_UNLOCK_S, S.fade = false;
}
static int shade_unlock_s() { return qs ? qs->unlock_s : QS_UNLOCK_S; }
static bool qs_line_to(QsSpec &S, const char *a) {
  char w[28];
  const char *p = qs_word(a, w, sizeof(w));
  if (!strcmp(w, "reset")) {
    S.n = 0, S.pages = 1, S.main = 0;
    memset(S.pname, 0, sizeof(S.pname));
    qs_pl_default(S);
    qs_status_default(S.st);
    return true;
  }
  if (!strcmp(w, "ic") || !strcmp(w, "ib")) {  // own icons: straight into their masks (they are drawn from there)
    const bool begin = w[1] == 'c';
    p = qs_word(p, w, sizeof(w));
    const int k = atoi(w);
    if (!qs_own || k < 0 || k >= QS_OWN) return false;
    QsOwn &o = qs_own[k];
    if (begin) {
      memset(o.bits, 0, sizeof(o.bits));
      for (int y = 0; y < 48; y++) o.ext[2 * y] = 1, o.ext[2 * y + 1] = 0;
      o.m = {48, 48, 0, 0, 48, o.bits, o.ext};
      return true;
    }
    p = qs_word(p, w, sizeof(w));
    int y = constrain(atoi(w), 0, 47);
    while (*p == ' ') p++;
    for (; y < 48 && p[0] && p[1]; y++) {  // a row: 24 bytes, 48 hex digits; its first and last lit column
      int first = 99, last = -1;
      for (int b = 0; b < 24 && p[0] && p[1]; b++, p += 2) {
        const char hx[3] = {p[0], p[1], 0};
        const uint8_t v = (uint8_t)strtoul(hx, nullptr, 16);
        o.bits[y * 24 + b] = v;
        if (v >> 4) first = min(first, 2 * b), last = max(last, 2 * b);
        if (v & 15) first = min(first, 2 * b + 1), last = max(last, 2 * b + 1);
      }
      o.ext[2 * y] = first > last ? 1 : first, o.ext[2 * y + 1] = first > last ? 0 : last;
    }
    return true;
  }
  if (!strcmp(w, "pg")) {  // pg N M|NAME0|NAME1…
    p = qs_word(p, w, sizeof(w)), S.pages = constrain(atoi(w), 1, QS_PAGES);
    p = qs_word(p, w, sizeof(w)), S.main = constrain(atoi(w), 0, S.pages - 1);
    memset(S.pname, 0, sizeof(S.pname));
    for (int k = 0; k < S.pages && *p == '|'; k++) {
      p++;
      int c = 0;
      while (*p && *p != '|' && c < (int)sizeof(S.pname[k]) - 1) S.pname[k][c++] = *p++;
      c = qs_whole(S.pname[k], c, p), S.pname[k][c] = 0;
      while (*p && *p != '|') p++;  // (a name cut short: the next one still found)
    }
    return true;
  }
  if (!strcmp(w, "pl")) {  // pl DX DY DS NX NY NS
    int16_t *at[] = {&S.dot_x, &S.dot_y, nullptr, &S.nm_x, &S.nm_y, nullptr};
    for (int k = 0; k < 6; k++) {
      p = qs_word(p, w, sizeof(w));
      if (k == 2) S.dot_s = w[0] == '-' ? 100 : constrain(atoi(w), 40, 300);
      else if (k == 5) S.nm_s = w[0] == '-' ? 0 : constrain(atoi(w), 10, 40);
      else *at[k] = w[0] == '-' ? -1 : constrain(atoi(w), 0, 1023);
    }
    return true;
  }
  if (!strcmp(w, "mo")) {  // mo f — the motion: as the gallery comes (round); mo s — the disc slides (the default)
    while (*p == ' ') p++;
    S.fade = *p == 'f';
    return true;
  }
  if (!strcmp(w, "lk")) {  // lk N
    S.unlock_s = constrain(atoi(p), 0, 30);
    return true;
  }
  if (!strcmp(w, "n")) {
    S.n = constrain(atoi(p), 0, QS_MAX);
    return true;
  }
  if (!strcmp(w, "default")) return qs_default(S), true;  // (the editor: a layer not edited yet — today's panel)
  if (!strcmp(w, "st")) {
    QsStatus &st = S.st;
    p = qs_word(p, w, sizeof(w)), st.where = w[0] == 't' || w[0] == 'n' ? w[0] : 'b';
    p = qs_word(p, w, sizeof(w)), st.bat = w[0] == 'd' || w[0] == 'r' ? w[0] : 'i';
    p = qs_word(p, w, sizeof(w)), st.size = constrain(atoi(w), 10, 32);
    p = qs_word(p, w, sizeof(w)), st.ink = qs_color(w);
    p = qs_word(p, w, sizeof(w)), st.chip = qs_color(w);
    char l[64], r[64];
    p = qs_word(p, l, sizeof(l)), p = qs_word(p, r, sizeof(r));
    qs_pieces(l[0] == '-' ? "" : l, st.left, st.nl);
    qs_pieces(r[0] == '-' ? "" : r, st.right, st.nr);
    return true;
  }
  if (strcmp(w, "b") && strcmp(w, "s") && strcmp(w, "m") && strcmp(w, "v")) return false;
  const char kind = w[0];
  p = qs_word(p, w, sizeof(w));
  const int i = atoi(w);
  if (i < 0 || i >= QS_MAX) return false;
  QsItem q{};
  q.kind = kind, q.own = -1;
  int16_t *box[4] = {&q.x, &q.y, &q.w, &q.h};
  for (int k = 0; k < 4; k++) p = qs_word(p, w, sizeof(w)), *box[k] = constrain(atoi(w), -200, 1200);
  if (q.w < 8 || q.h < 8) return false;
  if (kind == 'v') {
    p = qs_word(p, w, sizeof(w)), q.look = w[0] == 'b' || w[0] == 't' ? w[0] : 'c';
    p = qs_word(p, w, sizeof(w)), q.page = w[0] ? constrain(atoi(w), 0, QS_PAGES - 1) : 0;
    q.on = q.ink = q.onink = -1;
    p = qs_word(p, w, sizeof(w)), q.color = qs_color(w);  // (its ground, 6 Dec 2026; before — none: -1)
  } else if (kind == 'm') {
    p = qs_word(p, w, sizeof(w)), q.color = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.on = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.ink = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.page = w[0] ? constrain(atoi(w), 0, QS_PAGES - 1) : 0;
    q.onink = -1;
  } else if (kind == 's') {
    p = qs_word(p, w, sizeof(w)), q.look = w[0] == 'f' || w[0] == 'c' || (w[0] == 'a' && QS_ROUND) ? w[0] : w[0] == 'a' ? 'f' : 's';
    p = qs_word(p, w, sizeof(w)), q.what = w[0] == 'v' ? 'v' : 'b';
    p = qs_word(p, w, sizeof(w)), q.color = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.on = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.ink = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.page = w[0] ? constrain(atoi(w), 0, QS_PAGES - 1) : 0;
    q.onink = -1;
  } else {
    p = qs_word(p, w, sizeof(w)), q.shape = strchr("crps", w[0]) && w[0] ? w[0] : 'p';
    p = qs_word(p, w, sizeof(w));
    q.own = w[0] == 'o' ? constrain(atoi(w + 1), 0, QS_OWN - 1) : -1;
    if (q.own < 0) qs_utf8(strtoul(w, nullptr, 16), q.ic);
    int32_t *cs[4] = {&q.color, &q.on, &q.ink, &q.onink};
    for (int k = 0; k < 4; k++) p = qs_word(p, w, sizeof(w)), *cs[k] = qs_color(w);
    p = qs_word(p, w, sizeof(w)), q.isize = constrain(atoi(w), 12, 64);
    p = qs_word(p, w, sizeof(w)), q.tsize = constrain(atoi(w), 10, 36);
    p = qs_word(p, w, sizeof(w)), q.label = w[0] == 'i' || w[0] == 'u' ? w[0] : 'n';
    p = qs_word(p, w, sizeof(w)), q.tap = qs_action(w);
    p = qs_word(p, w, sizeof(w)), q.hold = qs_action(w);
    p = qs_word(p, w, sizeof(w)), q.morph = w[0] == '1';
    p = qs_word(p, w, sizeof(w)), q.page = w[0] ? constrain(atoi(w), 0, QS_PAGES - 1) : 0;  // (before 2nd round: none — 0)
    if (*p == '|') {  // the name and the second line
      p++;
      int k = 0;
      while (*p && *p != '|' && k < (int)sizeof(q.text) - 1) q.text[k++] = *p++;
      k = qs_whole(q.text, k, p);
      q.text[k] = 0;
      while (*p && *p != '|') p++;
      if (*p == '|') {
        p++, k = 0;
        while (*p && *p != '|' && k < (int)sizeof(q.sub) - 1) q.sub[k++] = *p++;
        k = qs_whole(q.sub, k, p);
        q.sub[k] = 0;
      }
    }
  }
  S.it[i] = q;
  if (i >= S.n) S.n = i + 1;
  return true;
}
// The panel as lines again (qs dump, the flash): the same ones the studio writes
static void qs_cp(const char *ic, char *hex) {  // an icon's UTF-8 → its code point (hex)
  const uint8_t *u = (const uint8_t *)ic;
  uint32_t cp = !u[0] ? 0 : u[0] < 0x80 ? u[0] : u[0] < 0xE0 ? (u[0] & 31) << 6 | (u[1] & 63) : (u[0] & 15) << 12 | (u[1] & 63) << 6 | (u[2] & 63);
  sprintf(hex, "%x", (unsigned)cp);
}
static void qs_colw(int32_t c, char *out) {
  if (c < 0) strcpy(out, "-");
  else sprintf(out, "%06X", (unsigned)c);
}
template <class F> static void qs_write(const QsSpec &S, F put) {
  char line[320], a[8], b[8], c[8], d[8], ic[8];  // (a button's line with its UTF-8 name and line)
  put("reset");
  static const char *const PN[QP_N] = {"time", "date", "bat", "pct", "wifi", "bt", "steps", "wx", "mute", "chg", "aod"};
  auto list = [&](const uint8_t *k, int n, char *out) {
    out[0] = 0;
    for (int i = 0; i < n; i++) strcat(out, PN[k[i]]), strcat(out, i + 1 < n ? "," : "");
    if (!out[0]) strcpy(out, "-");
  };
  char l[80], r[80];
  list(S.st.left, S.st.nl, l), list(S.st.right, S.st.nr, r), qs_colw(S.st.ink, a), qs_colw(S.st.chip, b);
  snprintf(line, sizeof line, "st %c %c %d %s %s %s %s", S.st.where, S.st.bat, S.st.size, a, b, l, r);
  put(line);
  if (S.pages > 1) {
    int k = snprintf(line, sizeof line, "pg %d %d", S.pages, S.main);
    for (int i = 0; i < S.pages; i++) k += snprintf(line + k, sizeof line - k, "|%s", S.pname[i]);
    put(line);
    auto n = [](int v, char *out) { if (v < 0) strcpy(out, "-"); else sprintf(out, "%d", v); };
    char e[8], f[8];
    n(S.dot_x, a), n(S.dot_y, b), n(S.nm_x, c), n(S.nm_y, d), n(S.nm_s ? S.nm_s : -1, e), n(S.dot_s, f);
    snprintf(line, sizeof line, "pl %s %s %s %s %s %s", a, b, f, c, d, e);
    put(line);
  }
  if (S.unlock_s != QS_UNLOCK_S) snprintf(line, sizeof line, "lk %d", S.unlock_s), put(line);
  if (S.fade) put("mo f");
  static const char *const ACT[SI_N] = {"wifi", "mute", "aod", "off", "lock", "vol", "studio", "theme", "nfs", "mapc", "roam", "maphome", "mapdemo", "mapgps", "mapsigns"};
  auto act = [&](uint8_t x, char *out) {
    if (x == QA_NONE) strcpy(out, "-");
    else if (x >= QA_SCREEN) sprintf(out, "s%d", x - QA_SCREEN);
    else strcpy(out, ACT[x]);
  };
  for (int i = 0; i < S.n; i++) {
    const QsItem &q = S.it[i];
    qs_colw(q.color, a), qs_colw(q.on, b), qs_colw(q.ink, c), qs_colw(q.onink, d);
    if (q.kind == 'm') snprintf(line, sizeof line, "m %d %d %d %d %d %s %s %s %d", i, q.x, q.y, q.w, q.h, a, b, c, q.page);
    else if (q.kind == 'v') snprintf(line, sizeof line, "v %d %d %d %d %d %c %d %s", i, q.x, q.y, q.w, q.h, q.look, q.page, a);
    else if (q.kind == 's')
      snprintf(line, sizeof line, "s %d %d %d %d %d %s %c %s %s %s %d", i, q.x, q.y, q.w, q.h, q.look == 'f' ? "fill" : q.look == 'c' ? "col" : q.look == 'a' ? "arc" : "seg",
               q.what, a, b, c, q.page);
    else {
      char t1[8], t2[8];
      act(q.tap, t1), act(q.hold, t2);
      if (q.own >= 0) sprintf(ic, "o%d", q.own);
      else qs_cp(q.ic, ic);
      snprintf(line, sizeof line, "b %d %d %d %d %d %c %s %s %s %s %s %d %d %c %s %s %d %d|%s|%s", i, q.x, q.y, q.w, q.h, q.shape, ic, a, b, c, d,
               q.isize, q.tsize, q.label, t1, t2, q.morph ? 1 : 0, q.page, q.text, q.sub);
    }
    put(line);
  }
  snprintf(line, sizeof line, "n %d", S.n);
  put(line);
}
#ifndef __EMSCRIPTEN__
// The flash: the panel edited on the watch (and the sum of the firmware's lines it was edited over)
static void qs_flash_save() {
  if (!qs) return;
  String all;
  qs_write(*qs, [&](const char *l) { all += l, all += '\n'; });
  Preferences p;
  p.begin("popkaqs", false);
  p.putUInt("base", qs_base), p.putBytes("lines", all.c_str(), all.length() + 1), p.putBool("taken", false);
  p.end();
  qs_edited = true;
  Serial.println("QSEDIT 1");
}
static void qs_flash_flag(bool forget) {  // taken (kept, not offered again) or forgotten
  Preferences p;
  p.begin("popkaqs", false);
  if (forget) p.clear();
  else p.putBool("taken", true);
  p.end();
  qs_edited = false;
}
#endif

// A line from the command or layers.h: into qs_in; the frame task takes the whole panel at once (qs_take)
static void qs_line(const char *a) {
  while (*a == ' ') a++;
  char buf[200];
  const size_t al = strlen(a);  // (only at the very end: a button "TV #1" was taken for one, and dropped)
  const char *sum = al >= 4 && a[al - 4] == ' ' && a[al - 3] == '#' && isxdigit((uint8_t)a[al - 2]) && isxdigit((uint8_t)a[al - 1]) ? a + al - 4 : nullptr;
  if (sum) {  // (Live: the sum of the bytes before " #")
    unsigned s = 0;
    for (const char *c = a; c < sum; c++) s += (uint8_t)*c;
    if ((s & 255) != strtoul(sum + 2, nullptr, 16)) return;
    const int n = min((int)(sum - a), (int)sizeof(buf) - 1);
    memcpy(buf, a, n), buf[n] = 0, a = buf;
  }
  if (!strncmp(a, "show", 4)) return (void)(sh_show = atoi(a + 4));  // (now: the frame task sets it)
  if (!strcmp(a, "dump")) {
    if (qs) qs_write(*qs, [](const char *l) { Serial.printf("QS %s\n", l); });
    return (void)Serial.println("QS END");
  }
  if (!strcmp(a, "taken")) return (void)(qs_taken_req = true);
  if (!strcmp(a, "forget")) return (void)(qs_forget_req = true);
  if (!qs_in) return;
#ifndef __EMSCRIPTEN__
  portENTER_CRITICAL(&qs_mux);
#endif
  if (qs_line_to(*qs_in, a)) {
    qs_had_lines = true;
    if ((a[0] == 'n' && a[1] == ' ') || !strcmp(a, "default")) {  // (the last line: the panel is whole — the frame task
      qs_new = true;                                                 // takes it; from the studio's Live — the edited one goes)
      if (sum && qs_edited) qs_forget_req = true;
    }
  }
#ifndef __EMSCRIPTEN__
  portEXIT_CRITICAL(&qs_mux);
#endif
}

// Today's panel (3A) — a layers.h without lines: the brightness the whole width, six buttons 3 × 2, the chip
static void qs_default(QsSpec &S) {
  S.n = 0, S.pages = 1, S.main = 0;
  memset(S.pname, 0, sizeof(S.pname));
  qs_pl_default(S);
  qs_status_default(S.st);
#if QS_ROUND  // (the old Wear OS panel's numbers — Google's grid: 3 × 122 + 2 × 8, rows of 102 — the panel looks as it did)
  const int sx = (int)HALO_SZ(73), sy = (int)HALO_SZ(52), sw = (int)HALO_SZ(320), sh = (int)HALO_SZ(78), bx = (int)HALO_SZ(42), by = (int)HALO_SZ(140), bw = (int)HALO_SZ(122), bh = (int)HALO_SZ(102), dx = (int)HALO_SZ(130), dy = (int)HALO_SZ(110);
#elif defined(HALO_WATCH_WIDE)
  const int sx = 22, sy = 34, sw = HALO_W - 44, sh = 84, bx = 22, by = 130, bw = 146, bh = 100, dx = 156, dy = 110;
#else
  const int sx = 14, sy = 58, sw = HALO_W - 28, sh = 90, bx = 14, by = 168, bw = 122, bh = 108, dx = 130, dy = 120;
#endif
  char line[96];
  snprintf(line, sizeof(line), "s 0 %d %d %d %d seg b - - -", sx, sy, sw, sh);
  qs_line_to(S, line);
#if !QS_ROUND  // (the 2.06 since 3 Dec 2026: the brightness alone — its buttons are the user's to add)
  return;
#endif
  static const char *const B[6][2] = {{"f1eb", "wifi"}, {"f6a9", "mute"}, {"f017", "aod"}, {"f011", "off"}, {"f023", "lock"}, {"f028", "vol"}};
  for (int k = 0; k < 6; k++) {
    snprintf(line, sizeof(line), "b %d %d %d %d %d p %s - - - - %d %d n %s - 1", k + 1, bx + (k % 3) * dx, by + (k / 3) * dy, bw, bh,
             B[k][0], (int)HALO_SZ(30), (int)HALO_SZ(19), B[k][1]);
    qs_line_to(S, line);
  }
}

// ---------- The pool: items through a move (the panel's) and a fade, then the screen's view ----------
static HaloView sh_v;
static float sh_ty, sh_tx, sh_ta = 1;  // (the panel's move down; a page's sideways; the fade)
static float sh_wbx, sh_wby;           // (editing on the watch: an item's wobble — drawn, not where it is touched)
static HaloItem *sh_take() {
  if (!sh_it || sh_n >= QS_POOL) return nullptr;
  HaloItem *it = &sh_it[sh_n++];
  it->on = nullptr, it->on_black = false, it->scale = 1, it->align = 1, it->spacing = 0, it->text = nullptr, it->color2 = 0, it->v = 0;
  return it;
}
static bool sh_fading;  // (the watch's Fade on its way: the panel shows over black — nothing is under it by then)
static void sh_commit(HaloItem *it) {
  // (a solid fill fading over black — its color dimmed, not blended: a blended panel was 18–20 ms a frame, 24 Dec 2026)
  if (sh_fading && !it->on && it->kind != HI_TEXT && it->alpha >= 0.999f) it->on_black = true;
  it->x += sh_tx + sh_wbx, it->y += sh_ty + sh_wby, it->alpha *= sh_ta;
  if (sh_ta < 0.999f) halo_subpixel = true;
  halo_view_commit(*it, sh_v);
}
static HaloItem *sh_rrect(float x, float y, float w, float h, float r, uint32_t c, float a = 1) {
  HaloItem *it = sh_take();
  if (!it) return nullptr;
  it->kind = HI_RRECT, it->x = x + w * 0.5f, it->y = y + h * 0.5f, it->w = w, it->h = h, it->r = fminf(r, fminf(w, h) * 0.5f);
  it->color = c, it->alpha = w > 0.5f && h > 0.5f ? a : 0;
  sh_commit(it);
  return it;
}
static HaloItem *sh_circle(float cx, float cy, float r, uint32_t c, float a = 1) {
  HaloItem *it = sh_take();
  if (!it) return nullptr;
  it->kind = HI_CIRCLE, it->x = cx, it->y = cy, it->r = r, it->color = c, it->alpha = a;
  sh_commit(it);
  return it;
}
static HaloItem *sh_arc(float r, float t, float a0, float a1, uint32_t c) {  // round-ended, about the screen's middle
  HaloItem *it = sh_take();
  if (!it) return nullptr;
  it->kind = HI_ARC, it->x = CX, it->y = CY, it->r = r, it->w = t, it->a0 = a0, it->a1 = a1, it->color = c;
  it->alpha = a1 > a0 ? 1 : 0;
  sh_commit(it);
  return it;
}
// Text: x by align (0 — left edge, 1 — middle, 2 — right edge), cy — the middle of its letters (mid: the font's, at 1)
static void sh_text(const HaloFont &f, float s, float mid, const char *str, float x, float cy, uint32_t c, int align = 1, float a = 1,
                    const HaloItem *on = nullptr) {
  HaloItem *it = sh_take();
  if (!it) return;
  it->kind = HI_TEXT, it->font = &f, it->text = str, it->align = align, it->color = c, it->alpha = str && *str ? a : 0;
  it->scale = s, it->x = x, it->y = cy + (f.line * 0.5f - mid) * s;
  it->on = on;
  sh_commit(it);
}
static void sh_hit(float x0, float y0, float x1, float y1, uint8_t item, uint8_t part, bool live) {
  if (live && sh_hit_n < (int)(sizeof(sh_hits) / sizeof(sh_hits[0])) && fabsf(sh_tx) < 1)  // (a page settled)
    sh_hits[sh_hit_n++] = {x0, y0 + sh_ty, x1, y1 + sh_ty, item, part};
}

// ---------- The parts ----------
static bool sh_muted() {
  return vol_level == 0;
}
static bool sh_state(const QsItem &q) {  // a button on: its tap's state
  switch (q.tap) {
    case SI_WIFI: return sh_wifi;
    case SI_AOD: return shade_aod_is_on();
    case SI_MUTE: return sh_muted();
    case SI_STUDIO: return shade_studio_is_on();
#if HAS_THEME
    case SI_THEME: return th_on;
#endif
#if HAS_GPSMAP
    case SI_NFS: return gm_nfs_is_on();  // (the map's mode, gpsmap.h: NFS or the classic one — one of the two is lit)
    case SI_MAPC: return !gm_nfs_is_on();
    case SI_ROAM: return gm_roam_is_on();  // (the map's free ride: no route)
    case SI_MAPHOME: return gm_homemark_is_on();  // (home's mark on the map)
    case SI_MAPDEMO: return gm_demo_is_on();  // (the map drives by itself)
    case SI_MAPGPS: return gm_gps_is_on();    // (the phone's own position leads)
    case SI_MAPSIGNS: return gm_signs_is_on();  // (the traffic lights and stop signs)
#endif
  }
  return false;
}
// An arc slider (the round board, 2A) from its box: the box is the arc's own frame — its outer edge touches the box's
// far side (the top's for an arc in the upper half, the bottom's in the lower), its round ends its left and right sides,
// and the thickness is the one whose ends reach the near side (found by halving: not every frame — at take and moves)
static void qs_arc_fit(QsItem &q) {
  const bool bot = q.y + q.h * 0.5f > CY;
  const float ro = bot ? q.y + q.h - CY : CY - q.y, near = bot ? q.y : q.y + q.h;  // (the outer radius; the near side)
  const float left = CX - q.x, right = q.x + q.w - CX;
  float lo = 12, hi = fminf(fmaxf(16.0f, (float)q.h), ro * 0.8f), t = lo, a0 = 0, a1 = 0;
  auto ends = [&](float tt, float &e0, float &e1) {  // the ends' angles at thickness tt; how far they reach inwards
    const float rm = ro - tt * 0.5f;
    e0 = asinf(constrain((left - tt * 0.5f) / rm, -1.0f, 1.0f)), e1 = asinf(constrain((right - tt * 0.5f) / rm, -1.0f, 1.0f));
    const float reach = rm * cosf(fmaxf(fabsf(e0), fabsf(e1))) - tt * 0.5f;  // (from the middle, the inner end's edge)
    return reach;
  };
  for (int k = 0; k < 24; k++) {  // a thicker arc reaches further in: the one that reaches the near side
    t = (lo + hi) * 0.5f;
    const float reach = ends(t, a0, a1), want = bot ? near - CY : CY - near;
    if (reach > want) lo = t;
    else hi = t;
  }
  ends(t, a0, a1);
  q.at = t, q.arm = ro - t * 0.5f, q.abot = bot;
  if (bot) q.aa0 = HALO_PI - a1, q.aa1 = HALO_PI + a0;  // (from 12 o'clock clockwise: the right end first)
  else q.aa0 = -a0, q.aa1 = a1;
}
static void qs_measure(QsItem &q) {  // the middles of its letters at the fonts its sizes take
  float s;
  if (q.ic[0]) q.mid_ic = halo_text_mid(qs_icons(q.ic, q.isize, s), q.ic);
  const int ts = q.label == 'u' ? q.tsize - 3 : q.label == 'i' && q.h >= 150 && q.w >= 150 ? q.tsize + 2 : q.tsize;
  if (q.text[0]) q.mid_t = halo_text_mid(qs_letters(ts, s), q.text);
  q.mid_s = halo_text_mid(qs_letters(q.tsize * 4 / 5, s), "On");
  if (q.kind == 's' && q.look == 'a') qs_arc_fit(q);
}
static float qs_icon_w(const char *ic, int px) {
  float s;
  const HaloFont &f = qs_icons(ic, px, s);
  return halo_text_width(f, ic) * s;
}
// The item a text lies on — only when it lies on it whole (else its edges are mixed with what is under them)
static const HaloItem *qs_on(const HaloItem *box, const HaloFont &f, float s, const char *str, float x, int align) {
  if (!box || !str || !*str) return nullptr;
  const float w = halo_text_width(f, str) * s, x0 = align == 0 ? x : align == 1 ? x - w * 0.5f : x - w;
  return x0 >= box->x - box->w * 0.5f + 4 && x0 + w <= box->x + box->w * 0.5f - 4 ? box : nullptr;
}
static void sh_icon(const char *ic, int px, float mid, float cx, float cy, uint32_t c, const HaloItem *on = nullptr) {
  float s;
  const HaloFont &f = qs_icons(ic, px, s);
  sh_text(f, s, mid, ic, cx, cy, c, 1, 1, on);
}

// An own icon: its mask at the size asked (48 — its own), painted as the others
static void sh_own(int k, int px, float cx, float cy, uint32_t c, const HaloItem *on = nullptr) {
  if (!qs_own || k < 0 || k >= QS_OWN) return;
  HaloItem *it = sh_take();
  if (!it) return;
  it->kind = HI_MASK, it->mask = &qs_own[k].m, it->scale = px * (1.0f / 48), it->x = cx, it->y = cy, it->color = c, it->alpha = 1, it->on = on;
  sh_commit(it);
}
static void sh_glyph(const QsItem &q, float cx, float cy, uint32_t c, const HaloItem *on) {  // its icon, whichever it is
  if (q.own >= 0) sh_own(q.own, q.isize, cx, cy, c, on);
  else if (q.tap == SI_VOL && !strcmp(q.ic, QI_VOL) && sh_muted()) {  // (Volume while muted: the crossed speaker)
    float s;
    sh_icon(QI_MUTE, q.isize, halo_text_mid(qs_icons(QI_MUTE, q.isize, s), QI_MUTE), cx, cy, c, on);
  } else if (q.ic[0]) sh_icon(q.ic, q.isize, q.mid_ic, cx, cy, c, on);
}

// A button: its shape (a pill turns into a rounded square when on, its spring), the icon, the name and its line
static void sh_button(int i, QsItem &q, const QsPal &P, bool live) {
  const float k = halo_clamp01(q.onspr.x), m = q.morph ? q.onspr.x : 0;
  const bool on = sh_state(q);
  const uint32_t off_c = qs_c(q.color, P.box), on_c = qs_c(q.on, P.acc);
  const uint32_t fill = sh_mix(off_c, on_c, k);
  const uint32_t ink = sh_mix(qs_c(q.ink, P.ink), qs_c(q.onink, q.on >= 0 ? sh_on_accent(on_c) : P.on), k);
  float bx = q.x, by = q.y, bw = q.w, bh = q.h;
  if (q.label == 'u') bh = q.h - q.tsize - 8;
  if (q.shape == 'c') {
    const float d = fminf(bw, bh);
    bx = q.x + (q.w - d) * 0.5f, by = by + (bh - d) * 0.5f, bw = bh = d;
  }
  const float mn = fminf(bw, bh);
  const float r = q.shape == 'c' ? mn * 0.5f
                  : q.shape == 'r' ? mn * 0.27f
                  : q.shape == 's' ? 10
                                   : mn * 0.5f + (mn * 0.27f - mn * 0.5f) * m;  // (a pill: Wear OS 6's morph when on)
  HaloItem *box = sh_rrect(bx, by, bw, bh, r, fill);
  const float cy = by + bh * 0.5f;
  const char *sub = q.sub[0] == '~' && !q.sub[1] ? (on ? TR(FL_SHADE, "On", "Вкл") : TR(FL_SHADE, "Off", "Выкл")) : q.sub;
  float s;
#if HAS_GPSMAP
  const char *name = q.tap == SI_NFS ? (on ? "NFS" : "Classic") : q.text;  // (the map's mode button names the mode it is in)
#else
  const char *name = q.text;
#endif
  if (q.label == 'i' && bw >= 150 && bh < 150) {  // a row: the icon at the left, the name and its line to its right
    const float ix = bx + fmaxf(34, fminf(bh * 0.5f, 44));
    sh_glyph(q, ix, cy, ink, box);
    const float tx = ix + q.isize * 0.5f + 16;
    const HaloFont &f = qs_letters(q.tsize, s);
    if (sub[0]) {
      sh_text(f, s, q.mid_t, name, tx, cy - q.tsize * 0.55f, ink, 0, 1, qs_on(box, f, s, name, tx, 0));
      float s2;
      const HaloFont &f2 = qs_letters(q.tsize * 4 / 5, s2);
      sh_text(f2, s2, q.mid_s, sub, tx, cy + q.tsize * 0.62f, ink, 0, 0.72f, qs_on(box, f2, s2, sub, tx, 0));
    } else {
      sh_text(f, s, q.mid_t, name, tx, cy, ink, 0, 1, qs_on(box, f, s, name, tx, 0));
    }
  } else if (q.label == 'i' && bh >= 150 && bw >= 150) {  // a tile: the icon at the top left, the name and its line below
    sh_glyph(q, bx + 22 + q.isize * 0.5f, by + 24 + q.isize * 0.5f, ink, box);
    const float ty = by + bh - (sub[0] ? 46 : 28);
    const HaloFont &f = qs_letters(q.tsize + 2, s);
    sh_text(f, s, q.mid_t, q.text, bx + 22, ty, ink, 0, 1, qs_on(box, f, s, q.text, bx + 22, 0));
    if (sub[0]) {
      float s2;
      const HaloFont &f2 = qs_letters(q.tsize * 4 / 5, s2);
      sh_text(f2, s2, q.mid_s, sub, bx + 22, ty + q.tsize + 4, ink, 0, 0.72f, qs_on(box, f2, s2, sub, bx + 22, 0));
    }
  } else {
    sh_glyph(q, bx + bw * 0.5f, cy, ink, box);
    if (q.label == 'u' && q.text[0]) {
      const HaloFont &f = qs_letters(q.tsize - 3, s);
      sh_text(f, s, q.mid_t, q.text, q.x + q.w * 0.5f, q.y + q.h - (q.tsize - 3) * 0.5f, qs_c(q.ink, P.ink), 1, 0.9f, &halo_black);
    }
  }
  sh_hit(q.x, q.y, q.x + q.w, q.y + q.h, i, 0, live);
}

// A slider: the brightness (Display's 8 steps) or the volume (the speaker's 10)
static float qs_slider_v(const QsItem &q, int &steps) {
  steps = q.what == 'v' ? 10 : SH_SEGS;
  return q.what == 'v' ? vol_level * 0.1f : sh_bright_f() * (1.0f / SH_SEGS);
}
// How far a lying / standing slider's fill reaches at fill f (0..1): from its round end alone (0) to the whole bar (1) —
// evenly (it was max(round end, bar × f): the first fifth of the way the fill stood still under the finger)
static float qs_fill_len(const QsItem &q, float f) {
  if (q.look == 'a') return (q.aa1 - q.aa0) * halo_clamp01(f);  // (an arc: its angle from the start's round end)
  const float len = q.look == 'c' ? q.h : q.w, end = q.look == 'c' ? q.w : q.h;
  return end + (len - end) * halo_clamp01(f);
}
static void sh_slider_put(int i, const QsItem &q, const QsPal &P, bool live) {
  const uint32_t box_c = qs_c(q.color, P.box), acc = qs_c(q.on, P.acc), ink = qs_c(q.ink, P.ink), deep = sh_on_accent(acc);
  int steps;
  const float val = qs_slider_v(q, steps), v = q.look == 's' ? val : halo_clamp01(q.sv.x);  // (seg: its steps; else the fill)
  const char *ic = q.what == 'v' ? (sh_muted() ? QI_MUTE : QI_VOL) : QI_SUN;
  const float x = q.x, y = q.y, w = q.w, h = q.h;
  if (q.look == 'a') {  // along the glass (the round board): filled from its left end, the icon in that end
    sh_arc(q.arm, q.at, q.aa0, q.aa1, box_c);
    const float da = qs_fill_len(q, v);  // (at the top it grows clockwise from the left, at the bottom — the other way)
    HaloItem *f = q.abot ? sh_arc(q.arm, q.at, q.aa1 - da, q.aa1, acc) : sh_arc(q.arm, q.at, q.aa0, q.aa0 + da, acc);
    if (f && da <= 0) f->alpha = 0;
    const float ea = q.abot ? q.aa1 : q.aa0;  // (the left end's middle: its round cap's)
    const float ex = CX + q.arm * sinf(ea), ey = CY - q.arm * cosf(ea);
    HaloItem *cap = sh_circle(ex, ey, q.at * 0.5f, da > 0 ? acc : box_c);  // (the icon lies on it whole)
    sh_icon(ic, (int)fminf(28, q.at * 0.5f), halo_text_mid(gl_qs_ic32, ic), ex, ey, da > 0 ? deep : ink, cap);
    sh_hit(x, y, x + w, y + h, i, 0, live);
  } else if (q.look == 'c') {  // standing: filled from the bottom, the icon at its foot
    const float r = fminf(w, h) * 0.5f;
    sh_rrect(x, y, w, h, r, box_c);
    const float fh = qs_fill_len(q, v);
    HaloItem *f = sh_rrect(x, y + h - fh, w, fh, r, acc);
    sh_icon(ic, (int)fminf(26, w * 0.42f), halo_text_mid(gl_qs_ic32, ic), x + w * 0.5f, y + h - w * 0.5f, deep, f);
    sh_hit(x, y, x + w, y + h, i, 0, live);
  } else if (q.look == 'f') {  // lying: filled from the left, the icon inside, the percent at the right
    const float r = h * 0.5f;
    HaloItem *b = sh_rrect(x, y, w, h, r, box_c);
    const float fw = qs_fill_len(q, v);
    HaloItem *f = sh_rrect(x, y, fw, h, r, acc);
    sh_icon(ic, 28, halo_text_mid(gl_qs_ic32, ic), x + h * 0.5f, y + h * 0.5f, deep, f);
    static char pct[QS_MAX][6];
    snprintf(pct[i], sizeof(pct[i]), "%d%%", (int)lroundf(v * 100));
    float s;
    const HaloFont &fn = qs_digits(19, s);
    const float tw = halo_text_width(fn, pct[i]) * s;
    if (fw >= h + tw + 30)  // the percent at the fill's end, on it; a short fill — just after it, on the bar
      sh_text(fn, s, halo_text_mid(fn, "0"), pct[i], x + fw - 20, y + h * 0.5f, deep, 2, 1, f);
    else
      sh_text(fn, s, halo_text_mid(fn, "0"), pct[i], x + fw + 14, y + h * 0.5f, ink, 0, 1, x + fw + 14 + tw < x + w - 8 ? b : nullptr);
    sh_hit(x, y, x + w, y + h, i, 0, live);
  } else {  // Wear OS 6's (today's): "−", the steps, "+"
    const float cy = y + h * 0.5f;
    HaloItem *b = sh_rrect(x, y, w, h, h * 0.5f, box_c);
    sh_icon(QI_MINUS, 30, halo_text_mid(gl_qs_ic32, QI_MINUS), x + 36, cy, ink, b);
    sh_icon(QI_PLUS, 30, halo_text_mid(gl_qs_ic32, QI_PLUS), x + w - 36, cy, ink, b);
    const float sx = x + 70, sw = w - 140, gap = 4, segw = (sw - gap * (steps - 1)) / steps;
    const int lit = (int)lroundf(v * steps);
    const uint32_t off = sh_mix(box_c, 0xFFFFFF, 0.13f);
    for (int k = 0; k < steps; k++) sh_rrect(sx + k * (segw + gap), cy - 7, segw, 14, 7, k < lit ? acc : off);
    sh_hit(x, y, sx, y + h, i, 1, live);
    sh_hit(sx + sw, y, x + w, y + h, i, 2, live);
    sh_hit(sx - 4, y - 8, sx + sw + 4, y + h + 8, i, 0, live);
  }
}

// ---------- The player (2nd round's 2A) ----------
// What plays: the radio while it plays (or the last station, without the watch's music), else the watch's music
enum : uint8_t { QM_NONE, QM_MUSIC, QM_RADIO };
static uint8_t qs_source() {
#if HAS_RADIO
  if (rd_on) return QM_RADIO;
#endif
#if HAS_MUSIC
  if (mu_n) return QM_MUSIC;
#endif
#if HAS_RADIO
  if (rd_has_cur || rd_list_n) return QM_RADIO;
#endif
  return QM_NONE;
}
static bool qs_playing(uint8_t src) {
#if HAS_RADIO
  if (src == QM_RADIO) return rd_on;
#endif
#if HAS_MUSIC
  if (src == QM_MUSIC) return pl_playing;
#endif
  return false;
}
// A line cut to fit (with "..."), into its own place (the item's)
static const char *qs_fit(const HaloFont &f, float s, const char *src, float maxw, char *dst, int n) {
  strlcpy(dst, src ? src : "", n);
  if (halo_text_width(f, dst) * s <= maxw) return dst;
  int len = strlen(dst);
  while (len > 0) {
    do len--; while (len > 0 && (dst[len] & 0xC0) == 0x80);  // (whole letters only)
    if (len + 4 > n) continue;
    memcpy(dst + len, "...", 4);
    if (halo_text_width(f, dst) * s <= maxw) break;
  }
  return dst;
}
static void sh_music(int i, const QsItem &q, const QsPal &P, bool live) {
  PW_COLD(char, title, [QS_MAX][40]);
  PW_COLD(char, line2, [QS_MAX][40]);
  const uint32_t box_c = qs_c(q.color, P.box), acc = qs_c(q.on, P.acc), ink = qs_c(q.ink, P.ink), deep = sh_on_accent(acc);
  const float x = q.x, y = q.y, w = q.w, h = q.h, r = fminf(34, fminf(w, h) * 0.3f);
  HaloItem *b = sh_rrect(x, y, w, h, r, box_c);
  sh_hit(x, y, x + w, y + h, i, 0, live);  // (the card itself: a hold on it is not on an empty spot)
  const uint8_t src = qs_source();
  const bool play = qs_playing(src);
  const char *t = TR(FL_SHADE, "No music", "Нет музыки"), *u = "";
  float prog = -1;
#if HAS_MUSIC
  if (src == QM_MUSIC) {
    const MuTrack &m = mu_tracks[pl_cur];
    t = m.title[0] ? m.title : TR(FL_SHADE, "Music", "Музыка"), u = m.artist;
    prog = halo_clamp01((mu_cur == pl_cur ? mu_pos / (float)mu_rate : 0) / pl_len[pl_cur]);
  }
#endif
#if HAS_RADIO
  if (src == QM_RADIO) t = rd_has_cur ? rd_cur.name : TR(FL_SHADE, "Radio", "Радио"), u = TR(FL_SHADE, "Radio", "Радио");
#endif
  // the song and the artist at the top (the music's or the radio's note), its line under them
  const float top = y + fminf(46, h * 0.27f), ix = x + 36;
  const char *note = src == QM_RADIO ? "\xEF\xA3\x97" : "\xEF\x80\x81";  // (radio, music)
  sh_icon(note, 22, halo_text_mid(gl_qs_ic32, note), ix, top, ink, b);
  float s1, s2;
  const HaloFont &f1 = qs_letters(20, s1), &f2 = qs_letters(15, s2);
  const float tx = ix + 22, tw = x + w - 22 - tx;
  sh_text(f1, s1, halo_text_mid(f1, "Hg"), qs_fit(f1, s1, t, tw, title[i], sizeof(title[i])), tx, u[0] ? top - 9 : top, ink, 0, 1, b);
  if (u[0]) sh_text(f2, s2, halo_text_mid(f2, "Hg"), qs_fit(f2, s2, u, tw, line2[i], sizeof(line2[i])), tx, top + 13, ink, 0, 0.7f, b);
  const float by = top + 32;
  if (prog >= 0 && h >= 140) {
    sh_rrect(x + 26, by, w - 52, 4, 2, sh_mix(box_c, 0xFFFFFF, 0.14f));
    sh_rrect(x + 26, by, fmaxf(4, (w - 52) * prog), 4, 2, acc);
  }
  // back · play/pause · forward
  const float cy = y + h - fminf(48, h * 0.3f), rr = fminf(32, h * 0.2f);
  const float xs[3] = {x + w * 0.25f, x + w * 0.5f, x + w * 0.75f};
  const char *ics[3] = {"\xEF\x81\x8A", play ? "\xEF\x81\x8C" : "\xEF\x81\x8B", "\xEF\x81\x8E"};  // backward, pause/play, forward
  for (int k = 0; k < 3; k++) {
    const float rk = k == 1 ? rr : rr * 0.8f;
    HaloItem *c = sh_rrect(xs[k] - rk, cy - rk, 2 * rk, 2 * rk, rk, k == 1 ? acc : sh_mix(box_c, 0xFFFFFF, 0.08f), src ? 1 : 0.5f);
    sh_icon(ics[k], (int)(rk * 0.75f), halo_text_mid(gl_qs_ic32, ics[k]), xs[k] + (k == 1 && !play ? 2 : 0), cy, k == 1 ? deep : ink, c);
    sh_hit(xs[k] - rk - 6, cy - rk - 6, xs[k] + rk + 6, cy + rk + 6, i, 3 + k, live);
  }
}
static void sh_music_act(int part) {  // 3 back, 4 play/pause, 5 forward
  const uint8_t src = qs_source();
#if HAS_RADIO
  if (src == QM_RADIO) {
    if (part == 4) rd_toggle();
    else if (rd_list_n) rd_tune((rd_at + (part == 5 ? 1 : -1) + rd_list_n) % rd_list_n, part == 5 ? 1 : -1);
    return;
  }
#endif
#if HAS_MUSIC
  if (src == QM_MUSIC) {
    if (part == 4) pl_set_playing(!pl_playing);
    else pl_change_track(part == 5 ? 1 : -1);
  }
#endif
  (void)src;
}

// ---------- The status line ----------
struct QsPiece {
  uint8_t kind;
  float w;
};
static bool qs_piece_on(uint8_t k) {
  switch (k) {
    case QP_TIME: return fc_time[0] != 0;
    case QP_DATE: return fc_date[0] != 0;
    case QP_BAT: case QP_PCT: return sh_bat >= 0;
    case QP_WIFI: return sh_wifi;
    case QP_BT: return FN_BT;
    case QP_STEPS: return HAS_STEPS;
    case QP_WX: return wx_city[0].now != WX_NONE;
    case QP_MUTE: return sh_muted();
    case QP_CHG: return sh_chg;
    case QP_AOD: return shade_aod_is_on();
  }
  return false;
}
static const char *qs_piece_text(uint8_t k) {
  switch (k) {
    case QP_TIME: return fc_time;
    case QP_DATE: return fc_date;
    case QP_PCT: return sh_pct;
    case QP_STEPS: return sh_steps;
    case QP_WX: return sh_wx;
  }
  return nullptr;
}
static const char *qs_piece_icon(uint8_t k) {
  switch (k) {
    case QP_WIFI: return QI_WIFI;
    case QP_BT: return QI_BT;
    case QP_MUTE: return QI_MUTE;
    case QP_CHG: return QI_BOLT;
    case QP_AOD: return QI_CLOCK;
    case QP_STEPS: return QI_SHOE;
    case QP_WX: return QI_CLOUD;
    case QP_BAT: return QI_BAT[sh_bat >= 88 ? 4 : sh_bat >= 63 ? 3 : sh_bat >= 38 ? 2 : sh_bat >= 13 ? 1 : 0];
  }
  return nullptr;
}
static float qs_piece_w(uint8_t k, int px, char bat) {
  float s;
  if (k == QP_BAT && bat == 'd') return roundf(px * 2.3f) + 4;
  if (k == QP_BAT && bat == 'r') return px * 1.12f + 3;
  const char *ic = qs_piece_icon(k), *t = qs_piece_text(k);
  float w = 0;
  if (ic) w += qs_icon_w(ic, (int)(px * 1.08f));
  if (t) {
    const HaloFont &f = k == QP_DATE ? qs_letters(px, s) : qs_digits(px, s);
    w += (ic ? 6 : 0) + halo_text_width(f, t) * s;
  }
  return w;
}
static void qs_piece_put(uint8_t k, int px, char bat, float x, float cy, uint32_t ink, const HaloItem *on) {
  float s;
  if (k == QP_BAT && bat == 'd') {  // a battery drawn with its level, the number inside
    const float bw = roundf(px * 2.3f), bh = roundf(px * 1.15f), lvl = halo_clamp01(sh_bat * 0.01f);
    sh_rrect(x, cy - bh * 0.5f, bw, bh, 5, sh_mix(0, ink, 0.55f));
    sh_rrect(x + 2, cy - bh * 0.5f + 2, bw - 4, bh - 4, 3, 0);
    HaloItem *f = sh_rrect(x + 3, cy - bh * 0.5f + 3, fmaxf(4, (bw - 6) * lvl), bh - 6, 3, sh_chg ? 0xFDD663 : sh_bat <= 15 ? 0xF2B8B5 : 0x6DD58C);
    sh_rrect(x + bw + 1, cy - 3.5f, 3, 7, 1.5f, sh_mix(0, ink, 0.55f));
    static char num[6];
    snprintf(num, sizeof(num), "%d", (int)sh_bat);
    const HaloFont &fn = qs_digits((int)(px * 0.72f), s);
    sh_text(fn, s, halo_text_mid(fn, "0"), num, x + bw * 0.5f, cy, 0x0B2412, 1, 1, f);
    return;
  }
  if (k == QP_BAT && bat == 'r') {  // a ring filled by the level
    HaloItem *it = sh_take();
    if (!it) return;
    const float rr = px * 0.56f;
    it->kind = HI_RING, it->x = x + rr + 1.5f, it->y = cy, it->r = rr, it->w = 3.2f, it->v = halo_clamp01(sh_bat * 0.01f);
    it->color = sh_chg ? 0xFDD663 : 0x6DD58C, it->color2 = sh_mix(0, ink, 0.22f), it->alpha = 1;
    sh_commit(it);
    return;
  }
  const char *ic = qs_piece_icon(k), *t = qs_piece_text(k);
  if (ic) {
    const int isz = (int)(px * 1.08f);
    const float iw = qs_icon_w(ic, isz);
    float si;
    sh_icon(ic, isz, halo_text_mid(qs_icons(ic, isz, si), ic), x + iw * 0.5f, cy, k == QP_CHG ? 0xFDD663 : ink, on);
    x += iw + 6;
  }
  if (t) {
    const HaloFont &f = k == QP_DATE ? qs_letters(px, s) : qs_digits(px, s);
    sh_text(f, s, halo_text_mid(f, k == QP_DATE ? "Th" : "0"), t, x, cy, ink, 0, 1, on);
  }
}
static float qs_row(const uint8_t *ks, int n, int px, char bat, QsPiece *out, int &m) {  // the shown pieces, their width
  float w = 0;
  m = 0;
  for (int i = 0; i < n; i++) {
    if (!qs_piece_on(ks[i])) continue;
    out[m] = {ks[i], qs_piece_w(ks[i], px, bat)};
    w += out[m].w + (m ? 9 : 0);
    m++;
  }
  return w;
}
#if QS_ROUND
// The status line along the top arc (the round board, 3C): each piece's icon and text bent along the glass as Wear OS's
// time — baked into masks when they change (halo_text_arc: ~3 ms each, so only then), drawn as masks. One row, the
// left group then the right one, centred at 12 o'clock; the battery drawn or as a ring — upright on the arc
struct QsArcBit {
  HaloMask m;
  float x, y, ang;
  const HaloFont *f;
  char s[16];
};
PW_COLD(QsArcBit, qs_arcs, [QS_PIECES * 4]);
static int qs_arc_n;
static void qs_arc_put(const HaloFont &f, const char *s, float rad, float ang, uint32_t c) {
  if (!s || !*s || qs_arc_n >= (int)(sizeof(qs_arcs) / sizeof(qs_arcs[0]))) return;
  QsArcBit &b = qs_arcs[qs_arc_n++];
  if (b.f != &f || b.ang != ang || strncmp(b.s, s, sizeof(b.s))) {
    b.f = &f, b.ang = ang, strlcpy(b.s, s, sizeof(b.s));
    if (!halo_text_arc(b.m, f, s, halo_text_mid(f, s), rad, ang, false, 0, &b.x, &b.y))
      free((void *)b.m.bits), free((void *)b.m.ext), b.m = {};
  }
  if (!b.m.bits) return;
  HaloItem *it = sh_take();
  if (!it) return;
  it->kind = HI_MASK, it->mask = &b.m, it->x = b.x + b.m.w * 0.5f, it->y = b.y + b.m.h * 0.5f, it->color = c, it->alpha = 1;
  it->on = &halo_black, it->on_black = true;
  sh_commit(it);
}
static void sh_status_arc(const QsStatus &st, uint32_t ink) {
  const bool big = st.size > 21;
  const HaloFont &fn = big ? gl_qs_n24 : gl_qs_n18, &ft = big ? gl_qs_t26 : gl_qs_t20;
  const float px = big ? 24 : 18, rad = CX - 13 - px * 0.5f;
  struct Bit {
    const HaloFont *f;
    const char *s;
    float w, gap;
    uint8_t k;  // (its piece; a drawn battery — no f)
  } bits[QS_PIECES * 4];
  int n = 0;
  float len = 0;
  for (int side = 0; side < 2; side++) {
    const uint8_t *ks = side ? st.right : st.left;
    const int kn = side ? st.nr : st.nl;
    bool first = true;
    for (int j = 0; j < kn; j++) {
      const uint8_t k = ks[j];
      if (!qs_piece_on(k)) continue;
      const float gap = !n ? 0 : first ? 20 : 10;
      first = false;
      if (k == QP_BAT && st.bat != 'i') {
        bits[n++] = {nullptr, nullptr, qs_piece_w(k, (int)px, st.bat), gap, k}, len += bits[n - 1].w + gap;
        continue;
      }
      const char *ic = qs_piece_icon(k), *t = qs_piece_text(k);
      if (ic) {
        const HaloFont &fi = !strcmp(ic, QI_BT) ? (big ? gl_qs_br32 : gl_qs_br20) : (big ? gl_qs_ic32 : gl_qs_ic20);
        bits[n++] = {&fi, ic, (float)halo_text_width(fi, ic), gap, k}, len += bits[n - 1].w + gap;
      }
      if (t) {
        const HaloFont &f = k == QP_DATE ? ft : fn;
        bits[n++] = {&f, t, (float)halo_text_width(f, t), ic ? 6.0f : gap, k}, len += bits[n - 1].w + bits[n - 1].gap;
      }
    }
  }
  qs_arc_n = 0;
  float d = -len * 0.5f;  // (along the arc from 12 o'clock: px; an angle — over the radius)
  const float inv = 1.0f / rad;
  for (int b = 0; b < n; b++) {
    d += bits[b].gap;
    const float ang = (d + bits[b].w * 0.5f) * inv;
    const uint32_t c = bits[b].k == QP_CHG ? 0xFDD663 : ink;
    if (bits[b].f) qs_arc_put(*bits[b].f, bits[b].s, rad, ang, c);
    else qs_piece_put(bits[b].k, (int)px, st.bat, CX + rad * sinf(ang) - bits[b].w * 0.5f, CY - rad * cosf(ang), ink, &halo_black);
    d += bits[b].w;
  }
}
#endif
#if !QS_ROUND
// The 2.06's status line (3 Dec 2026, web/mockups/watch206-shade-status.html, picked B): nothing to set — at the bottom
// the battery's chip (its icon, its percent). (The phone's chip beside it — lit while the phone had visited lately —
// removed 8 Dec 2026 by the user: visits are short, so it looked "disconnected" most of the time.)
static void sh_status_206(const QsPal &P) {
  if (sh_edit) return;  // (editing: Done in the chip's place)
  if (sh_bat >= 0) snprintf(sh_pct, sizeof(sh_pct), "%d%%", (int)sh_bat);
  static const uint8_t ks[2] = {QP_BAT, QP_PCT};
  QsPiece ps[2];
  int m;
  const float w = qs_row(ks, 2, 18, 'i', ps, m), cw = fmaxf(w + 44, QS_CHIP_MIN);
  const float x0 = CX - cw * 0.5f;
  HaloItem *chip = sh_rrect(x0, QS_CHIP_Y - 23, cw, 46, 23, P.box, m ? 1 : 0);
  float x = x0 + (cw - w) * 0.5f;
  for (int i = 0; i < m; i++) qs_piece_put(ps[i].kind, 18, 'i', x, QS_CHIP_Y, P.ink, chip), x += ps[i].w + 9;
}
#endif
static void sh_status(const QsStatus &st, const QsPal &P) {
#if !QS_ROUND
  // ("st n": no chip — a PopkaWatch project's panel has none, its place is the buttons'; 24 Dec 2026, the user's word)
  if (st.where != 'n') sh_status_206(P);
  return;
#endif
  if (st.where == 'n' || (st.where == 'b' && sh_edit)) return;  // (editing: Done in the chip's place)
  if (sh_bat >= 0) snprintf(sh_pct, sizeof(sh_pct), "%d%%", (int)sh_bat);
#if HAS_STEPS
  snprintf(sh_steps, sizeof(sh_steps), "%u", (unsigned)fc_steps);
#endif
  if (wx_city[0].now != WX_NONE) snprintf(sh_wx, sizeof(sh_wx), "%d\xC2\xB0", wx_city[0].now);
  const uint32_t ink = qs_c(st.ink, P.ink);
  QsPiece ps[QS_PIECES];
  int m;
#if QS_ROUND
  if (st.where == 't') return sh_status_arc(st, ink);
#endif
  if (st.where == 't') {  // along the top, no ground: the left group at the left, the right one at the right
    float x = QS_LINE_X;
    qs_row(st.left, st.nl, st.size + 2, st.bat, ps, m);
    for (int i = 0; i < m; i++) qs_piece_put(ps[i].kind, st.size + 2, st.bat, x, QS_LINE_Y, ink, &halo_black), x += ps[i].w + 10;
    const float w = qs_row(st.right, st.nr, st.size, st.bat, ps, m);
    x = HALO_W - QS_LINE_X - w;
    for (int i = 0; i < m; i++) qs_piece_put(ps[i].kind, st.size, st.bat, x, QS_LINE_Y, ink, &halo_black), x += ps[i].w + 9;
    return;
  }
  const float w = qs_row(st.left, st.nl, st.size, st.bat, ps, m), cw = fmaxf(w + 44, QS_CHIP_MIN);  // the chip at the bottom
  HaloItem *chip = sh_rrect(CX - cw * 0.5f, QS_CHIP_Y - 23, cw, 46, 23, qs_c(st.chip, P.box), m ? 1 : 0);
  float x = CX - w * 0.5f;
  for (int i = 0; i < m; i++) qs_piece_put(ps[i].kind, st.size, st.bat, x, QS_CHIP_Y, ink, chip), x += ps[i].w + 9;
}

// The pages (2nd round's 1A): the shown one's name in the status line's middle, a dot each at the bottom — the shown one
// a longer pill (they slide between them as the finger pages)
static void sh_pages(const QsStatus &st, const QsPal &P) {
  const int k = constrain((int)lroundf(sh_pg.x), 0, qs->pages - 1);
  float s;
  const HaloFont &f = qs_letters(qs->nm_s ? qs->nm_s : st.size, s);  // (the 2.06: the name and the dots where the editor put them)
  const float nx = qs->nm_x >= 0 ? qs->nm_x : CX, ny = qs->nm_y >= 0 ? qs->nm_y : QS_LINE_Y + (QS_ROUND ? HALO_SZ(8.0f) : 0);
  if (!QS_ROUND || st.where != 't')  // (the round board's top line is the arc: the dots alone)
    sh_text(f, s, qs->pmid, qs->pname[k], nx, ny, sh_mix(0x000000, qs_c(st.ink, P.ink), 0.62f), 1, 1, &halo_black);
  const float z = (qs->dot_s ? qs->dot_s : 100) * 0.01f, gap = HALO_SZ(18.0f) * z, dh = HALO_SZ(8.0f) * z, x0 = (qs->dot_x >= 0 ? qs->dot_x : CX) - (qs->pages - 1) * gap * 0.5f;
  const float dy = qs->dot_y >= 0 ? qs->dot_y : QS_DOTS_Y;
  for (int i = 0; i < qs->pages; i++) {
    const float on = 1 - fminf(1, fabsf(sh_pg.x - i));  // (1 — shown)
    const float w = (HALO_SZ(8.0f) + HALO_SZ(10.0f) * on) * z;
    if (HaloItem *d = sh_rrect(x0 + i * gap - w * 0.5f, dy - dh * 0.5f, w, dh, dh * 0.5f, sh_mix(0x5E5F64, 0xFFF8EE, on))) d->on_black = true;
  }
}

// ---------- The layer ----------
static int shade_index(const FaceScreen &S) {
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_SHADE && !S.layers[i].hidden) return i;
  return -1;
}
// How far the panel of screen s is out: the home — the live one; any other screen — open (the editor's tile pictures)
static float shade_p(int s) {
  return s == 0 ? halo_clamp01(sh_px * (1.0f / SH_TRAVEL)) : 1;
}
// The view the rest of screen s is laid out through: as it is — the panel slides over the face, the face isn't dimmed.
// (Till 8 Dec 2026 it dimmed to 65 % over the first 12 % of the way: on a slow pull the user saw the screen "go dark at
// once", and those frames redrew the whole face — 9.5 ms a core.)
static HaloView shade_under(int s, const FaceScreen &S, const HaloView &v) {
#if QS_ROUND  // (the round boards' disc: as it was — dimmed over the first 12 % of its way)
  if (shade_index(S) < 0) return v;
  const float p = shade_p(s);
  if (p <= 0) return v;
  HaloView u = v;
  if (qs && qs->fade) {  // as the face under the gallery (lib/Halo halo_nav.cpp), mirrored: over the first half of the way
    const float k = halo_clamp01(p * 2);  // it goes down 70 px, shrinks to 0.92 and fades out
    u.y += 70 * k, u.s *= 1 - 0.08f * k, u.a *= 1 - k;
    return u;
  }
  const float k = halo_clamp01(p * (1 / 0.12f));
  u.a *= 1 - 0.35f * k * k * (3 - 2 * k);
  return u;
#else
  // The watch's panel with the motion "mo f" (24 Dec 2026, the user: "as PopkaMaps' on the round board"): the same Fade —
  // what is under goes down 70 px, shrinks to 0.92 and fades out over the first half of the way. Without it — as it was.
  if (!qs || !qs->fade || shade_index(S) < 0) return v;
  const float p = shade_p(s);
  if (p <= 0) return v;
  const float k = halo_clamp01(p * 2);
  HaloView u = v;
  u.y += (float)(int)(70 * k + 0.5f), u.s *= 1 - 0.08f * k, u.a *= 1 - k;
  return u;
#endif
}
static float shade_top_fade(int, const FaceScreen &, int) {
  return 1;
}

#if HAS_VACUUM
// ---------- The robot vacuum (3 Dec 2026: web/mockups/watch206-shade-vacuum5.html — cell 5, bar 3) ----------
// vacuum.h's robot, its icons (the spiral of ten arcs — Vacuum, the drop — Mop, the house — Dock, the bolt by it —
// charging, the chevrons — on its way home) and its colors. The cell ("Ribbon"): on the dock a tap offers Mop, the next
// Vacuum, the next Cancel — each with a countdown along the cell's edge (2.5 s; it closes — that starts); working, a tap
// offers Dock? the same way (a tap again — it keeps cleaning). The ring is the countdown, else the cleaning's way, the
// way home, the charge. A new icon rolls in from below, the old one leaves upwards. The bar (3 Dec 2026, the user: "the
// app's slider 1:1, its size and animations"): vacuum.h's three-way slider as the app has it — the same track, marks,
// words, knob (drop, house, spiral), the green pulse on the dock, the lavender ring going home; the knob follows the
// finger (held from the knob), ticks on every mark, let go — the nearest mark; a tap on the track — the mark nearest it.
// The taffy (look t, bar 3 of the mockup — kept as a choice, the user's ask the same day): Mop | Dock | Vacuum, a tap on a
// part does it at once; the light stretches there — its leading end first, the trailing one after; Dock — the light goes
// there at once too, lavender, a line under "Dock" the way home (3 Dec 2026, watch206-shade-taffy.html).
#define QV_CD 2.5f  // the cell's countdown, s
enum : uint8_t { QV_NONE, QV_MOP, QV_VAC, QV_CANCEL, QV_HOME };          // what the cell offers
enum : uint8_t { QK_DOCK, QK_MOP, QK_VAC, QK_CANCEL, QK_HOME, QK_RET };  // the icon it shows
static const char QI_DROP[] = "\xEF\x81\x83", QI_HOUSE[] = "\xEF\x80\x95", QI_XMARK[] = "\xEF\x80\x8D", QI_DOWN[] = "\xEF\x84\x87",
                  QI_LEFT[] = "\xEF\x84\x84", QI_RIGHT[] = "\xEF\x84\x85";
static uint32_t qv_col(uint8_t k) {
  switch (k) {
    case QK_MOP: return VC_COL[VC_MOP];
    case QK_VAC: return VC_COL[VC_VAC];
    case QK_CANCEL: return VC_DIM;
    case QK_RET: return VC_COL[VC_RET];
  }
  return VC_COL[VC_DOCK];
}
static uint8_t qv_key(const QsItem &q) {
  switch (q.vpend) {
    case QV_MOP: return QK_MOP;
    case QV_VAC: return QK_VAC;
    case QV_CANCEL: return QK_CANCEL;
    case QV_HOME: return QK_HOME;
  }
  return vs.st == VC_VAC ? QK_VAC : vs.st == VC_MOP ? QK_MOP : vs.st == VC_RET ? QK_RET : QK_DOCK;
}
static float qv_ring(const QsItem &q) {  // the cell's ring: the countdown, the cleaning's way (45 m² — vacuum.h's rooms), home, the charge
  if (q.vpend) return q.vcd * (1 / QV_CD);
  if (vs.st == VC_DOCK) return vs.bat * 0.01f;
  if (vs.st == VC_RET) return vs.retp;
  return halo_clamp01(vs.area * (1.0f / 45));
}
// The bar's size and marks — the app's slider (VC_SL_CFG, Pages: its track, knob, the end marks 42 from the ends), as
// wide as the panel's sliders (edge to edge, 3 Dec 2026): wide 458 × 84, upright 382 × 80 (fixed; centred in its box)
struct QvBar {
  float len, th, kr, det[3], lab[3];
};
static const QvBar QV_BAR[2] = {{458, 84, 35, {42, 229, 416}, {42, 229, 398}}, {382, 80, 34, {42, 191, 340}, {42, 191, 325}}};
static inline const QvBar &qv_bar() {
  return QV_BAR[HALO_W > HALO_H ? 0 : 1];
}
static inline float qv_x0(const QsItem &q) {  // the track's left end (an older box of another width: centred in it)
  return q.x + (q.w - qv_bar().len) * 0.5f;
}
static float qv_target() {  // where the taffy's light belongs (parts: 0 Mop, 1 Dock, 2 Vacuum; going home — Dock at once)
  return vs.st == VC_MOP ? 0 : vs.st == VC_VAC ? 2 : 1;
}
static QsItem *sh_vheld;  // the bar whose knob the finger holds
static int qv_det(float a) {
  const QvBar &B = qv_bar();
  int best = VC_D_DOCK;
  float bd = 1e9f;
  for (int k = 0; k < 3; k++)
    if (fabsf(a - B.det[k]) < bd) bd = fabsf(a - B.det[k]), best = k;
  return best;
}
static void sh_arc_at(float cx, float cy, float r, float t, float a0, float a1, uint32_t c, float a = 1) {  // round-ended
  HaloItem *it = sh_take();
  if (!it) return;
  it->kind = HI_ARC, it->x = cx, it->y = cy, it->r = r, it->w = t, it->a0 = a0, it->a1 = a1, it->color = c;
  it->alpha = a1 > a0 ? a : 0;
  sh_commit(it);
}
// A ring along a rounded box's edge: its middle line's box x, y, w, h, corners r, thickness t; v of it from 12 o'clock,
// clockwise — straight pieces (round-ended bars) and the corners' quarter arcs
static void sh_edge(float x, float y, float w, float h, float r, float t, float v, uint32_t c) {
  if (v <= 0.002f) return;
  const float sw = w - 2 * r, sv = h - 2 * r, qa = HALO_PI * 0.5f * r;
  float left = v * (2 * sw + 2 * sv + 4 * qa);
  auto line = [&](float x0, float y0, float x1, float y1, float len) {
    if (left <= 0 || len <= 0) return;
    const float k = len > left ? left / len : 1, ex = x0 + (x1 - x0) * k, ey = y0 + (y1 - y0) * k;
    left -= len;
    sh_rrect(fminf(x0, ex) - t * 0.5f, fminf(y0, ey) - t * 0.5f, fabsf(ex - x0) + t, fabsf(ey - y0) + t, t * 0.5f, c);
  };
  auto corner = [&](float cx, float cy, float a0) {
    if (left <= 0) return;
    const float k = qa > left ? left / qa : 1;
    left -= qa;
    sh_arc_at(cx, cy, r, t, a0, a0 + HALO_PI * 0.5f * k, c);
  };
  const float mx = x + w * 0.5f;
  line(mx, y, x + w - r, y, sw * 0.5f), corner(x + w - r, y + r, 0);
  line(x + w, y + r, x + w, y + h - r, sv), corner(x + w - r, y + h - r, HALO_PI * 0.5f);
  line(x + w - r, y + h, x + r, y + h, sw), corner(x + r, y + h - r, HALO_PI);
  line(x, y + h - r, x, y + r, sv), corner(x + r, y + r, HALO_PI * 1.5f);
  line(x + r, y, mx, y, sw * 0.5f);
}
static void qv_icon(const char *ic, float px, float cx, float cy, uint32_t c, float a) {
  float s;
  const HaloFont &f = qs_icons(ic, (int)(px + 0.5f), s);
  sh_text(f, s, halo_text_mid(f, ic), ic, cx, cy, c, 1, a);
}
// One state's icon, px across: alive — the spiral turns, the drop bobs, the bolt by the house glows, the chevrons run
static void qv_glyph(uint8_t k, float cx, float cy, float px, uint32_t c, float a, bool alive, uint32_t bg) {
  if (a <= 0.01f) return;
  const float t = (halo_ms() % 600000) * 0.001f;
  switch (k) {
    case QK_VAC: {  // (vacuum.h's knob: ten arcs of 0.34 π, each a little nearer the middle)
      float rot = alive ? t * 5.2f : 0;
      while (rot > 2 * HALO_PI) rot -= 2 * HALO_PI;
      const float f = px * 0.52f * (1.0f / 17), span = 1.0681415f;
      for (int q = 0; q < 10; q++)
        sh_arc_at(cx, cy, (17 - 14 * (q + 0.5f) * 0.1f) * f, 2.5f * f, q * span - 0.04f + rot, (q + 1) * span + 0.04f + rot, c, a);
      break;
    }
    case QK_MOP: qv_icon(QI_DROP, px * 0.9f, cx, cy + (alive ? sinf(t * 3.85f) * px * 0.06f : 0), c, a); break;
    case QK_CANCEL: qv_icon(QI_XMARK, px * 0.8f, cx, cy, c, a); break;
    case QK_HOME: qv_icon(QI_HOUSE, px, cx, cy, c, a); break;
    case QK_RET:
      for (int i = 0; i < 3; i++) {
        float ph = t * 1.11f - i * 0.22f + 1;
        ph -= (int)ph;
        qv_icon(QI_DOWN, px * 0.55f, cx, cy + (i - 1) * px * 0.27f, c, a * (0.3f + 0.7f * (1 - ph) * (1 - ph)));
      }
      break;
    default: {  // (on the dock: the house, the bolt at its corner)
      const float bl = alive ? 0.72f + 0.28f * sinf(t * 2.63f) : 1, bx = cx + px * 0.52f, by = cy - px * 0.44f;
      qv_icon(QI_HOUSE, px * 0.92f, cx - px * 0.06f, cy + px * 0.04f, c, a);
      sh_circle(bx, by, px * 0.34f, bg, a);
      qv_icon(QI_BOLT, px * 0.5f, bx, by, c, a * bl);
    }
  }
}
// The taffy's movements (web/mockups/watch206-shade-taffy.html, the user's picks 3 Dec 2026): Vacuum — 10 "Trail" (the
// spiral turns with two fading copies behind it), Mop — 7 (a mop sweeps to and fro over a wet streak), going home —
// 9 (a line under "Dock": the way home)
static void qv_spiral(float cx, float cy, float px, float rot, uint32_t c, float a) {
  while (rot > 2 * HALO_PI) rot -= 2 * HALO_PI;
  while (rot < 0) rot += 2 * HALO_PI;
  const float f = px * 0.52f * (1.0f / 17), span = 1.0681415f;
  for (int q = 0; q < 10; q++)
    sh_arc_at(cx, cy, (17 - 14 * (q + 0.5f) * 0.1f) * f, 2.5f * f, q * span - 0.04f + rot, (q + 1) * span + 0.04f + rot, c, a);
}
static void qv_trail(float cx, float cy, float px, uint32_t c, float a) {
  const float t = (halo_ms() % 600000) * 0.001f, rot = t * 5.76f;  // (330 °/s)
  qv_spiral(cx, cy, px, rot - 0.873f, c, a * 0.16f);
  qv_spiral(cx, cy, px, rot - 0.436f, c, a * 0.36f);
  qv_spiral(cx, cy, px, rot, c, a);
}
static void qv_mop(float cx, float cy, float s, uint32_t c, float a) {
  const float t = (halo_ms() % 600000) * 0.001f, dx = sinf(t * 4.5f) * s * 0.28f, py = cy + s * 0.18f;
  sh_rrect(cx - s * 0.55f, cy + s * 0.315f, s * 1.1f, s * 0.09f, s * 0.045f, c, a * 0.35f);  // the wet streak
  const float x0 = cx + dx * 0.3f, y0 = cy - s * 0.5f, x1 = cx + dx, y1 = py;  // the stick: round dots along it
  for (int k = 0; k <= 7; k++) sh_circle(x0 + (x1 - x0) * k * (1.0f / 7), y0 + (y1 - y0) * k * (1.0f / 7), s * 0.05f, c, a);
  sh_rrect(cx + dx - s * 0.32f, py - s * 0.02f, s * 0.64f, s * 0.2f, s * 0.08f, c, a);  // the pad
}
// Every frame (shade_anim): the countdown, the icon's change, the bar's light
static void qv_anim(QsItem &q, float dt) {
  const bool work = vs.st == VC_VAC || vs.st == VC_MOP;
  if (q.vpend == QV_HOME && !work) q.vpend = QV_NONE;  // (docked another way: the phone, the app)
  if (q.vpend) {
    q.vcd += dt;
    if (q.vcd >= QV_CD) {
      const uint8_t p = q.vpend;
      q.vpend = QV_NONE;
      if (p == QV_MOP) vc_go(VC_MOP);
      else if (p == QV_VAC) vc_go(VC_VAC);
      else if (p == QV_HOME) vc_go(VC_RET);
    }
  }
  const uint8_t k = qv_key(q);
  if (k != q.vkey) q.vpk = q.vkey, q.vkey = k, q.vkt = 0;
  else if (q.vkt < 9) q.vkt += dt;
  if (q.look == 't') {
    const float to = qv_target();
    if (sh_px <= 0) q.vlead = q.vtail = to;  // (the panel in: at once)
    else q.vlead += (to - q.vlead) * (1 - expf(-dt * (1 / 0.07f))), q.vtail += (to - q.vtail) * (1 - expf(-dt * (1 / 0.16f)));
  }
  if (q.look != 'b') return;
  const QvBar &B = qv_bar();
  if (sh_vheld != &q) {
    q.vx.target = B.det[vc_det_of(vs.st)];
    if (sh_px <= 0) halo_spring_set(q.vx, q.vx.target);  // (the panel in: at once)
    else halo_spring_run(q.vx, K_VC_SNAP, dt);
  }
  const int8_t d = qv_det(q.vx.x);
  if (d != q.vdet) {
    if (sh_vheld == &q) q.vsc.v += 5;  // (a tick on every mark)
    q.vdet = d;
  }
  halo_spring_run(q.vsc, K_VC_POP, dt);
}
static void sh_vac_tap(QsItem &q, float part) {
  const bool work = vs.st == VC_VAC || vs.st == VC_MOP;
  if (q.look == 't') {  // the taffy: the part tapped, at once
    if (part == 1) {
      if (work) vc_go(VC_RET);
    } else if (part == 0 || part == 2) vc_go(part == 0 ? VC_MOP : VC_VAC);
    return;
  }
  if (q.look == 'b') {  // the bar: the mark nearest the tap (part — its place along the track, px)
    q.vsc.v += 4;
    vc_commit(qv_det(part));
    return;
  }
  if (q.vpend == QV_NONE) {  // the cell: on the dock — Mop first; working — Dock?; on its way home — nothing
    if (vs.st != VC_RET) q.vpend = work ? QV_HOME : QV_MOP, q.vcd = 0;
  } else if (q.vpend == QV_HOME) q.vpend = QV_NONE;  // (keep cleaning)
  else q.vpend = q.vpend == QV_MOP ? QV_VAC : q.vpend == QV_VAC ? QV_CANCEL : QV_MOP, q.vcd = 0;
}
static void sh_vac(int i, QsItem &q, const QsPal &P, bool live) {
  const float x = q.x, y = q.y, w = q.w, h = q.h;
  if (q.look == 'b') {  // (vacuum.h's vc_slider_layout, its numbers; the box's size is fixed — qv_bar)
    const QvBar &B = qv_bar();
    const float x = qv_x0(q);
    const float hh = B.th * 0.5f, a = q.vx.x, dk = B.det[VC_D_DOCK], cy = y + B.th * 0.5f, da = a - dk;
    const uint32_t side = VC_COL[da > 0 ? VC_VAC : VC_MOP];
    const uint32_t kc = vc_mix(VC_TXT, side, fabsf(da) * (1.0f / (B.det[VC_D_VAC] - dk)));
    if (HaloItem *tr = sh_rrect(x, y, B.len, B.th, hh, qs_c(q.color, VC_TRACK))) tr->on_black = true;
    const float x0 = (da < 0 ? a : dk) - (hh - 8), x1 = (da < 0 ? dk : a) + (hh - 8), in8 = 8 * B.th * (1.0f / 84);
    sh_rrect(x + x0, y + in8, x1 - x0, B.th - 2 * in8, hh - in8, side, fabsf(da) > 2 ? 0.26f : 0);
    for (int k = 0; k < 3; k++) {
      sh_circle(x + B.det[k], cy, 3, VC_MARK);
      HaloItem *l = sh_take();
      if (!l) break;
      l->kind = HI_TEXT, l->font = &gl_vc_t18, l->text = VC_LAB[k], l->align = 1, l->x = x + B.lab[k], l->y = cy, l->color = VC_LABC[k];
      l->alpha = halo_clamp01((fabsf(a - B.det[k]) - B.kr * 0.8f) * (1.0f / 60));
      sh_commit(l);
    }
    const float t = (halo_ms() % 600000) * 0.001f, kx = x + a;
    float ph = t * 0.7f;
    ph -= (int)ph;
    if (HaloItem *r = sh_take()) {  // on the dock: the green pulse
      r->kind = HI_RING, r->x = kx, r->y = cy, r->r = B.kr + 3 + ph * 16, r->w = 2.4f, r->v = 1, r->color = VC_COL[VC_DOCK];
      r->alpha = vs.w[VC_DOCK] * 0.6f * (1 - ph);
      sh_commit(r);
    }
    if (HaloItem *r = sh_take()) {  // going home: the lavender ring, as far as it went
      r->kind = HI_RING, r->x = kx, r->y = cy, r->r = B.kr + 7, r->w = 4, r->v = vs.retp < 0.001f ? 0.001f : vs.retp;
      r->color = VC_COL[VC_RET], r->color2 = 0x2A2C30, r->alpha = vs.w[VC_RET];
      sh_commit(r);
    }
    const float sc = q.vsc.x, f = B.kr * (1.0f / 38) * sc;
    sh_circle(kx, cy, B.kr * sc, kc);
    const float u = da * (1.0f / (B.det[VC_D_VAC] - dk));
    const int mode = u > 0.5f ? 2 : u < -0.5f ? 0 : 1;
    if (HaloItem *ic = sh_take()) {
      ic->kind = HI_TEXT, ic->font = &gl_vc_ic30, ic->text = mode == 0 ? VC_IC_DROP : VC_IC_HOUSE, ic->align = 1, ic->x = kx, ic->y = cy;
      ic->color = VC_INK, ic->alpha = mode == 2 ? 0 : 1, ic->scale = B.kr * sc * (1.0f / 35);
      sh_commit(ic);
    }
    if (mode == 2)
      for (int k = 0; k < 10; k++) {
        const float span = 1.0681415f;  // (3.4 π over 10)
        sh_arc_at(kx, cy, (17 - 14 * (k + 0.5f) * 0.1f) * f, 2 * f, k * span - 0.04f, (k + 1) * span + 0.04f, VC_INK);
      }
    sh_hit(x, y, x + B.len, y + B.th, i, 10, live);
    sh_hit(x, y, x + B.len, y + B.th, i, 0, live);
    return;
  }
  if (q.look == 't') {  // the taffy
    const float sw = w * (1.0f / 3), m = 6, a = fminf(q.vlead, q.vtail), b = fmaxf(q.vlead, q.vtail), pos = (q.vlead + q.vtail) * 0.5f;
    const uint32_t col = vc_state_col(), box = qs_c(q.color, P.box);
    sh_rrect(x, y, w, h, h * 0.5f, box);
    sh_rrect(x + sw * a + m, y + m, sw * (b - a) + sw - 2 * m, h - 2 * m, (h - 2 * m) * 0.5f, col);
    const char *const NM[3] = {TR(FL_SHADE, "Mop", "Мытьё"), TR(FL_SHADE, "Dock", "База"), TR(FL_SHADE, "Vacuum", "Уборка")};
    float s;
    const int ts = w < 400 ? 17 : 19;
    const HaloFont &f = qs_letters(ts, s);
    for (int k = 0; k < 3; k++) {
      const float cx = x + sw * k + sw * 0.5f, cy = y + h * 0.5f, kk = halo_clamp01(1 - fabsf(pos - k));
      const uint32_t ink = sh_mix(P.ink, VC_INK, kk);
      const float isz = ts * 1.3f, tw = halo_text_width(f, NM[k]) * s, ix = cx - (isz + 8 + tw) * 0.5f + isz * 0.5f, wx = ix + isz * 0.5f + 8;
      if (k == 0 && vs.st == VC_MOP) qv_mop(ix, cy, isz * 1.1f, ink, 1);
      else if (k == 2 && vs.st == VC_VAC) qv_trail(ix, cy, isz, ink, 1);
      else if (k == 1 && vs.st == VC_RET) {  // going home: the house, the way under the word
        qv_icon(QI_HOUSE, isz * 0.86f, ix, cy, ink, 1);
        const float ly = cy + isz * 0.62f, lh = isz * 0.12f;
        sh_rrect(wx, ly, tw, lh, lh * 0.5f, ink, 0.3f);
        sh_rrect(wx, ly, tw * halo_clamp01(vs.retp), lh, lh * 0.5f, ink);
      } else {
        const bool here = kk > 0.5f;
        qv_glyph(k == 0 ? QK_MOP : k == 2 ? QK_VAC : here && vs.st == VC_DOCK ? QK_DOCK : QK_HOME, ix, cy, isz, ink, 1,
                 here && vs.st == VC_DOCK, sh_mix(box, col, kk));
      }
      sh_text(f, s, halo_text_mid(f, NM[k]), NM[k], wx, cy, ink, 0, 1);
      sh_hit(x + sw * k, y, x + sw * (k + 1), y + h, i, 11 + k, live);
    }
    sh_hit(x, y, x + w, y + h, i, 0, live);
    return;
  }
  // the cell: its tint, the deep band along its edge, the ring on it; the icons rolling
  const uint32_t box = qs_c(q.color, P.box), col = qv_col(q.vkey), bg = sh_mix(box, col, 0.18f), deep = sh_mix(box, 0x000000, 0.45f);
  const float r = fminf(w, h) * 0.5f, t = 6;  // (a pill, as the Pill buttons — the user, 3 Dec 2026)
  sh_rrect(x, y, w, h, r, bg);
  sh_rrect(x + 1, y + 1, w - 2, h - 2, r - 1, deep);
  sh_rrect(x + 1 + t, y + 1 + t, w - 2 - 2 * t, h - 2 - 2 * t, r - 1 - t, bg);
  sh_edge(x + 1 + t * 0.5f, y + 1 + t * 0.5f, w - 2 - t, h - 2 - t, r - 1 - t * 0.5f, t, qv_ring(q), col);
  const float cx = x + w * 0.5f, cy = y + h * 0.5f, px = fminf(38, fminf(w, h) * 0.36f), u = halo_clamp01(q.vkt * (1 / 0.34f));
  const float e = u < 0.5f ? 4 * u * u * u : 1 - 4 * (1 - u) * (1 - u) * (1 - u), d = h * 0.3f;
  if (e < 1) qv_glyph(q.vpk, cx, cy - e * d, px, qv_col(q.vpk), 1 - e, false, bg);
  qv_glyph(q.vkey, cx, cy + (1 - e) * d, px, col, e, !q.vpend, bg);
  sh_hit(x, y, x + w, y + h, i, 0, live);
}
#endif

// Take what the lines built (the frame task, before the layout: no item changes in the middle of a frame)
static void qs_take() {
  if (!qs_new || !qs || !qs_in) return;
#ifndef __EMSCRIPTEN__
  portENTER_CRITICAL(&qs_mux);
#endif
  const int n_was = qs->n;
  memcpy(qs, qs_in, sizeof(QsSpec));
  qs_new = false;
#ifndef __EMSCRIPTEN__
  portEXIT_CRITICAL(&qs_mux);
#endif
  for (int i = 0; i < qs->n; i++) {
    QsItem &q = qs->it[i];
    qs_measure(q);
    halo_spring_set(q.onspr, sh_state(q) ? 1 : 0);
    int steps;
    halo_spring_set(q.sv, q.kind == 's' ? qs_slider_v(q, steps) : 0);
#if HAS_VACUUM
    if (q.kind == 'v') {
      q.vkey = q.vpk = qv_key(q), q.vkt = 9;
      halo_spring_set(q.vx, qv_bar().det[vc_det_of(vs.st)]), halo_spring_set(q.vsc, 1), q.vdet = qv_det(q.vx.x);
      q.vlead = q.vtail = qv_target();
    }
#endif
  }
  sh_sv_drag = -1;
#if HAS_VACUUM
  sh_vheld = nullptr;
#endif
  float s;
  qs->pmid = halo_text_mid(qs_letters(qs->nm_s ? qs->nm_s : qs->st.size, s), "Hg");
  if (sh_pg.x > qs->pages - 1 || sh_px < 0.5f) halo_spring_set(sh_pg, qs->main);  // (closed: it comes out on the main one)
  if (qs->n != n_was) halo_damage_all();
}

// Its items, at the end of screen s's layout
static void shade_layout(int s, const FaceScreen &S, int i, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  const bool live = s == 0;
  const float p = shade_p(s);
  sh_n = 0, sh_v = v, sh_ty = 0, sh_ta = 1, sh_fading = false;
  if (live) sh_hit_n = 0;
  sh_vol_live = false, sh_cover_y = -1, sh_ground = nullptr;
  if (p > 0 && v.a > 0 && qs) {
#ifdef __EMSCRIPTEN__
    if (sh_bat < 0) sh_bat = halo_battery().percent;  // (the page: the desk board's, full)
#endif
    const uint32_t acc = L.color;
    const QsPal P = {acc, sh_mix(0x0D0D0D, acc, 0.21f), sh_mix(0xFFFFFF, acc, 0.08f), sh_on_accent(acc)};
    // (whole pixels: the items' places are compared to 1/16 px — the spring's tail moved the panel by fractions and every
    // such frame redrew it whole, and its fills' edges blurred over two rows; 8 Dec 2026)
    sh_ty = -(float)(int)((1 - p) * SH_TRAVEL + 0.5f);
#if QS_ROUND
    if (qs->fade) {  // as the gallery comes over the face, mirrored: over the second half it comes from above (−70 px),
      const float k = halo_clamp01(p * 2 - 1);  // shrinking from 1.08 to 1, and shows; no disc — what is under is gone
      sh_ty = 0, sh_v.y -= 70 * (1 - k), sh_v.s *= 1 + 0.08f * (1 - k), sh_v.a *= k;  // (black) by then (shade_under)
      if (k > 0) {  // (what is under is gone (black) now — not drawn: the screen's black is the panel's own)
        HaloView sv = sh_v;
        sh_v = v;
        sh_circle(CX, CY, CX + 1, 0x000000);
        sh_v = sv;
        if (v.a >= 0.999f && fabsf(v.x) < 0.01f) sh_cover_y = HALO_H;
      }
    } else {
    sh_circle(CX, CY, CX + 1, 0x000000);  // the disc: its lower edge is an arc while it comes
    // Where it covers the round screen whole: a row is under it while its chord of the disc holds the screen's chord —
    // with both circles on the same middle line that is every row above (screen + disc)/2 + (rd² − r²) / 2a, a — how
    // far the disc's middle is above the screen's
    if (v.a >= 0.999f && fabsf(v.x) < 0.01f) {
      const float dy = halo_view_y(v, CY + sh_ty), rd = (CX + 1) * v.s, a = CY - dy;
      if (a > 0.5f) sh_cover_y = (CY + dy) * 0.5f + (rd * rd - CX * CX) / (2 * a);
      else if (a > -0.5f && rd >= CX + 0.5f) sh_cover_y = HALO_H;
    }
    }
#else
    if (qs->fade) {  // the Fade (shade_under): over the second half it comes from above (−70 px), shrinking from 1.08 to 1,
      const float k = halo_clamp01(p * 2 - 1);  // and shows. No ground: what is under is gone by then — the band's own black
      float z = 1 + 0.08f * (1 - k);
      if (z < 1.006f) z = 1;
      sh_ty = 0, sh_v.y -= (float)(int)(70 * (1 - k) + 0.5f), sh_v.s *= z, sh_v.a *= k;  // (whole pixels, as the slide's)
      sh_fading = k < 0.999f;
      if (k > 0 && v.a >= 0.999f && fabsf(v.x) < 0.01f) sh_cover_y = HALO_H;
    } else {
    // The panel's black: only along its lower edge (2R rows, its corners round) — the rows above are the band's own black
    const float bottom = HALO_H + sh_ty;
    HaloItem *ground = sh_rrect(-1, HALO_H - 2 * SH_PANEL_R, W + 2, 2 * SH_PANEL_R, SH_PANEL_R, 0x000000);  // (+ the move)
    if (ground) ground->on_black = true;
    sh_ground = ground;
    if (v.a >= 0.999f && fabsf(v.x) < 0.01f) sh_cover_y = fmaxf(0, halo_view_y(v, bottom) - SH_PANEL_R);
    }
#endif
    // HaloWatch's volume screen over the panel: the panel's own parts fade through as it grows (volume.h)
    if (live) {
      HaloView vv = v;
      vv.y += sh_ty;
      sh_ta = vol_layout(vv), sh_vol_live = sh_vol_was = true;
    }
    for (int k = 0; k < qs->n; k++) {  // (each on its page: the pages beside the one shown — sideways, off the screen)
      QsItem &q = qs->it[k];
      const float dp = q.page - sh_pg.x;
      if (dp <= -1 || dp >= 1) continue;
      sh_tx = dp * HALO_W;
      if (sh_edit && live) {  // (editing on the watch: it wobbles a little, a ground round it as its own corners; its "−" after it)
        const float t = (halo_ms() % 600000) * 0.001f, mn = fminf(q.w, q.h);
        sh_wbx = k == sh_emove ? 0 : 1.3f * sinf(t * 13 + k * 1.9f), sh_wby = k == sh_emove ? 0 : 1.1f * sinf(t * 11 + k * 2.7f);
        const float r = q.kind == 'm' ? fminf(34, mn * 0.3f) : q.kind == 'v' ? mn * 0.5f
                        : q.kind == 's' || q.shape == 'c' || q.shape == 'p' ? mn * 0.5f
                        : q.shape == 'r' ? mn * 0.27f : 10;
        if (q.kind == 's' && q.look == 'a') sh_arc(q.arm, q.at + 10, q.aa0, q.aa1, 0x2C2D31);
        else sh_rrect(q.x - 5, q.y - 5, q.w + 10, q.h + 10, r + 5, 0x2C2D31);
      }
      if (q.kind == 'b') sh_button(k, q, P, live);
      else if (q.kind == 's') sh_slider_put(k, q, P, live);
      else if (q.kind == 'm') sh_music(k, q, P, live);
#if HAS_VACUUM
      else if (q.kind == 'v') sh_vac(k, q, P, live);
#endif
      if (sh_edit && live) {
        float mx = q.x, my = q.y;  // ("−" at its corner; the round board — pulled inside the glass)
#if QS_ROUND
        if (q.kind == 's' && q.look == 'a') {
          const float ea = q.abot ? q.aa1 : q.aa0;
          mx = CX + q.arm * sinf(ea) - q.at * 0.5f, my = CY - q.arm * cosf(ea) - q.at * 0.5f;
        }
        const float ddx = mx - CX, ddy = my - CY, dd = ddx * ddx + ddy * ddy, lim = CX - 20;
        if (dd > lim * lim) {
          const float k2 = lim / sqrtf(dd);
          mx = CX + ddx * k2, my = CY + ddy * k2;
        }
#endif
        sh_rrect(mx - 15, my - 15, 30, 30, 15, 0x5F6368);
        sh_rrect(mx - 7, my - 1.5f, 14, 3, 1.5f, 0xFFF8EE);
        sh_hit(mx - 20, my - 20, mx + 18, my + 18, k, 6, live);
        sh_hit(q.x, q.y, q.x + q.w, q.y + q.h, k, 8, live);
      }
      sh_wbx = sh_wby = 0;
    }
    sh_tx = 0;
    if (sh_edit && live) {  // Done
      HaloItem *d = sh_rrect(CX - 55, QS_CHIP_Y - 23, 110, 46, 23, acc);
      const char *const DONE = TR(FL_SHADE, "Done", "Готово");
      float sd;
      const HaloFont &fd = qs_letters(19, sd);
      sh_text(fd, sd, halo_text_mid(fd, DONE), DONE, CX, QS_CHIP_Y, sh_on_accent(acc), 1, 1, d);
      sh_hit(CX - 70, QS_CHIP_Y - 30, CX + 70, QS_CHIP_Y + 30, 255, 7, live);
    }
    {  // (the Fade's scale is not for the status line's arc masks — a mask isn't scaled: it comes moved and fading only)
      const float ss = sh_v.s;
      sh_v.s = v.s;
      sh_status(qs->st, P);
      sh_v.s = ss;
    }
    if (qs->pages > 1) sh_pages(qs->st, P);
  } else if (live && sh_vol_was) {  // closed: the volume screen's items away once (their place repainted)
    HaloView hidden = v;
    hidden.a = 0;
    vol_layout(hidden), sh_vol_was = false;
  }
  for (int k = sh_n; k < sh_n_was; k++) sh_it[k].alpha = 0, halo_item_commit(sh_it[k]);
  sh_n_was = sh_n;
  FaceRun &R = S.run[i];
  R.box[0] = 0, R.box[1] = 0, R.box[2] = p > 0 ? HALO_W : -1, R.box[3] = p > 0 ? HALO_H : -1;
  R.ax = CX, R.ay = CY;
}

// face.h: the live panel all the way out over the still, whole screen — the face under it is not laid out (it isn't seen:
// the panel's lower corners are the glass's). Else what changed under it (the minute's digits rolling, an orb, stars)
// redrew the panel's rows over it every frame for nothing: 10 ms frames while the panel stood (26 Nov 2026)
// The face under the panel stays as it was laid out while the panel is out at all (8 Dec 2026; was: all the way out
// only): it isn't dimmed, so its layout would be the same — a minute's digits that change meanwhile come when the
// panel is closed. Its layout cost 2–3 ms a frame of a pull and took the 60 fps away at the end of a slow one.
// With the Fade ("mo f") the face is seen over the first half of the way, fading — laid out there; past the half it is
// gone: laid out once more (its items away), then not at all.
static bool shade_hides(int s, const FaceScreen &S, const HaloView &v) {
  const bool out = s == 0 && qs && sh_px > 0.5f && v.a >= 0.999f && v.s >= 0.999f && fabsf(v.x) < 0.01f && fabsf(v.y) < 0.01f &&
                   shade_index(S) >= 0;
#if !QS_ROUND
  static bool gone;  // (the face was laid out with nothing of it seen)
  if (s != 0) return out;
  if (!out || !qs->fade) return gone = false, out;
  if (shade_p(0) < 0.5f) return gone = false;
  if (!gone) return gone = true, false;
#endif
  return out;
}

// face.h, before the face's layers: this band without the rows under the panel (2 px for its soft edge); false — none left
static bool shade_cut_under() {
  if (sh_cover_y < 0) return true;
  const int y = (int)sh_cover_y - 2;
  if (y <= hb.y) return true;
  if (y >= hb.y + hb.rows) return false;
  const int k = y - hb.y;
  hb.buf += k * hb.w, hb.y += k, hb.rows -= k;
  return true;
}

static void shade_draw() {
  for (int k = 0; k < sh_n; k++) {
    // The ground's upper half lies on rows the face isn't drawn on (shade_cut_under) — the band's own black already:
    // only its rows from there down (8 Dec 2026: 2R = 228 rows of black a frame of a pull, the most of its fills)
    if (&sh_it[k] == sh_ground && sh_cover_y >= 0) {
      const HaloBand band = hb;
      if (shade_cut_under()) halo_item_draw(sh_it[k]);
      hb = band;
      continue;
    }
    halo_item_draw(sh_it[k]);
  }
  if (sh_vol_live) vol_draw();
}

static void shade_layer_build() {  // (face_build: once)
  static bool built;
  if (built) return;
  built = true;
#ifdef __EMSCRIPTEN__
  sh_it = new HaloItem[QS_POOL]();
  qs = new QsSpec(), qs_in = new QsSpec(), qs_own = new QsOwn[QS_OWN]();
#else
  sh_it = (HaloItem *)heap_caps_calloc(QS_POOL, sizeof(HaloItem), MALLOC_CAP_SPIRAM);
  if (!sh_it) sh_it = (HaloItem *)calloc(QS_POOL, sizeof(HaloItem));
  for (int i = 0; i < QS_POOL; i++) new (sh_it + i) HaloItem();
  qs = (QsSpec *)heap_caps_calloc(1, sizeof(QsSpec), MALLOC_CAP_SPIRAM);
  qs_own = (QsOwn *)heap_caps_calloc(QS_OWN, sizeof(QsOwn), MALLOC_CAP_SPIRAM);
  qs_in = (QsSpec *)heap_caps_calloc(1, sizeof(QsSpec), MALLOC_CAP_SPIRAM);
#endif
  halo_ease_make(sh_ease, 0.2f, 0, 0, 1);  // Material standard
  K_SH_MORPH = halo_spring(0.3f, 0.8f);    // (the shape: a little past and back, as Wear OS 6's morph)
  K_SH_PG = halo_spring(0.3f, 1);           // (the pages: as Wear OS's pager, no overshoot)
  K_SH_SV = halo_spring(0.18f, 1);          // (a slider's fill to its step: let go, a tap, a change from elsewhere)
  if (qs_in) {
    qs_default(*qs_in);  // (today's panel, till lines come)
    qs_new = true;
#ifdef QS_LINES
    static const char *const LINES[] = {QS_LINES};
    for (const char *l : LINES) {
      qs_line(l);
      for (const char *c = l; *c; c++) qs_base = (qs_base ^ (uint8_t)*c) * 16777619u;  // (FNV: this Load's panel)
    }
#endif
#ifndef __EMSCRIPTEN__
    Preferences pf;  // edited on the watch over this very panel: that one
    if (pf.begin("popkaqs", true)) {
      const size_t n = pf.getBytesLength("lines");
      if (n > 1 && n < 6000 && pf.getUInt("base", 1) == qs_base) {
        char *buf = (char *)heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
        if (buf && pf.getBytes("lines", buf, n) == n) {
          buf[n - 1] = 0;
          for (char *l = strtok(buf, "\n"); l; l = strtok(nullptr, "\n")) qs_line(l);
          qs_edited = !pf.getBool("taken", false);
        }
        free(buf);
      }
      pf.end();
    }
#endif
  }
  sh_bright_load();
  vol_build();  // (the speaker's volume: Mute and the volume screen)
  halo_command("qs", qs_line);
  halo_command("shade", [](const char *a) {  // shade open | close; alone — the other way; shade wifi on NAME | off (the page)
#ifdef __EMSCRIPTEN__
    if (!strncmp(a, "wifi", 4)) {
      a += 4;
      while (*a == ' ') a++;
      sh_wifi = !strncmp(a, "on", 2);
      return;
    }
#endif
    if (!strncmp(a, "look", 4)) return;  // (one look here)
    sh_cmd = !strncmp(a, "open", 4) ? 1 : !strncmp(a, "close", 5) ? 0 : 2;
  });
}

// ---------- Every frame ----------
static void sh_tween(float to, float ms) {
  const float left = fabsf(to - sh_px) * (1.0f / SH_TRAVEL);
  sh_tw_from = sh_px, sh_tw_to = to, sh_tw_t = 0, sh_tw_dur = ms * 0.001f * fmaxf(0.45f, left);
  if (to < sh_px) vol_screen.target = 0;  // (closing: the volume screen goes with it)
}
// The tween, the shapes, the brightness — also in the editor's still copies (no finger there)
static void shade_anim(float dt) {
  qs_take();
  const int i = shade_index(face_scr[0]);
  if (sh_cmd >= 0) {
    const bool open = sh_cmd == 2 ? sh_px < 1 : sh_cmd == 1;
    if (open && sh_px == 0 && i >= 0) halo_heavy();
    if (i >= 0) sh_tween(open ? SH_TRAVEL : 0, open ? 260 : 220);
    sh_cmd = -1;
  }
  if (i < 0) sh_px = 0, sh_tw_to = -1;
  if (sh_tw_to >= 0 && !sh_drag) {
    sh_tw_t += dt;
    const float k = sh_tw_dur > 0 ? halo_clamp01(sh_tw_t / sh_tw_dur) : 1;
    sh_px = sh_tw_from + (sh_tw_to - sh_tw_from) * halo_ease(sh_ease, k);
    if (k >= 1) sh_px = sh_tw_to, sh_tw_to = -1;
  }
  if (qs) {  // the pages: the editor's one; the finger's; back to the main one once the panel is in
    static bool was_out;
    if (sh_show >= 0) halo_spring_set(sh_pg, constrain(sh_show, 0, qs->pages - 1)), sh_show = -1;
    if (was_out && sh_px < 0.5f && !sh_paging) halo_spring_set(sh_pg, qs->main);
    was_out = sh_px >= 0.5f;
    if (!sh_paging) halo_spring_run(sh_pg, K_SH_PG, dt);
  }
  if (sh_slider < 0) sh_sv_drag = -1;  // (the finger left it any way: let go, the panel went, editing)
  if (qs)
    for (int k = 0; k < qs->n; k++) {
      QsItem &q = qs->it[k];
      if (q.kind == 's') {  // a slider's fill: the finger's while it drags it; else to its value (the panel in — at once)
        if (k == sh_sv_drag) continue;
        int steps;
        q.sv.target = qs_slider_v(q, steps);
        if (sh_px <= 0) halo_spring_set(q.sv, q.sv.target);
        else halo_spring_run(q.sv, K_SH_SV, dt);
        continue;
      }
#if HAS_VACUUM
      if (q.kind == 'v') {
        qv_anim(q, dt);
        continue;
      }
#endif
      if (q.kind != 'b') continue;
      q.onspr.target = sh_state(q) ? 1 : 0;
      halo_spring_run(q.onspr, K_SH_MORPH, dt);
    }
  sh_bright_tick(dt);
}

// What a tap or a hold does; the item's box (screen px, the panel open) — where a screen it opens grows from
static void sh_act(uint8_t what, const QsItem &q) {
  if (what >= QA_SCREEN && what != QA_NONE) {
    const int to = what - QA_SCREEN;
    if (to <= 0 || to >= face_scr_n || to == nav_scr[0]) return;
    sh_px = 0, sh_tw_to = -1, sh_drag = false;
    halo_damage_all();
    face_over = to;
    halo_nav_face_open(OVER, 0, q.x + q.w * 0.5f, q.y + q.h * 0.5f, q.w, q.h);
    return;
  }
  switch (what) {
    case SI_AOD: shade_power(what); break;
    case SI_WIFI: if (sh_wifi) shade_power(what); break;  // (no Wi-Fi in the firmware: the button is off, nothing to do)
    case SI_LOCK: case SI_OFF:
      sh_px = 0, sh_tw_to = -1;
      shade_power(what);
      break;
    case SI_MUTE: {
      static int before = 6;
      if (vol_level > 0) before = vol_level, vol_set(0);
      else vol_set(max(1, before));
      break;
    }
    case SI_VOL: vol_enter(), vol_open(); break;
#if defined(FN_UPDATER) && FN_UPDATER && !defined(__EMSCRIPTEN__)
    case SI_STUDIO: um_go("the panel's Studio"); break;  // (no Wi-Fi of its own: the updater listens for the studio)
#else
    case SI_STUDIO: if (sh_wifi) shade_studio(!shade_studio_is_on()); break;  // (no Wi-Fi in the firmware: off)
#endif
#if HAS_THEME
    case SI_THEME: theme_toggle(); break;
#endif
#if HAS_GPSMAP
    case SI_NFS: gm_nfs_set(!gm_nfs_is_on()); break;  // (one button: NFS ⇄ the classic mode — its name tells which)
    case SI_ROAM: gm_roam_toggle(); break;
    case SI_MAPHOME: gm_homemark_toggle(); break;
    case SI_MAPDEMO: gm_demo_toggle(); break;
    case SI_MAPGPS: gm_gps_toggle(); break;
    case SI_MAPSIGNS: gm_signs_toggle(); break;
    case SI_MAPC: gm_nfs_set(false); break;
#endif
  }
}
// A slider's length the finger moves it along: Fill — its round end's way, Column — the same standing, Segments — theirs
static float qs_slider_len(const QsItem &q) {
  return fmaxf(1, q.look == 'a' ? (q.aa1 - q.aa0) * q.arm : q.look == 'c' ? q.h - q.w : q.look == 'f' ? q.w - q.h : q.w - 140);
}
// Its value u (0..1) from a drag: the fill is it (Fill, Column), the brightness — smooth (Fill, Column) or the steps
// (Segments), the volume — its steps (set only when the step changes: vol_set restarts the level's glide and wakes the
// codec's write)
static void sh_slider_set(QsItem &q, float u) {
  int steps;
  const float was = qs_slider_v(q, steps);
  if (q.look != 's') q.sv.x = q.sv.target = u, q.sv.v = 0;
  if (q.what == 'b' && q.look != 's') return sh_bright_fine(u * steps);
  const int v = constrain((int)(u * steps + 0.5f), 0, steps);
  if (v == (int)(was * steps + 0.5f) && (q.what == 'v' || sh_bright_f() == sh_bright())) return;
  if (q.what == 'v') vol_set(v);
  else sh_bright_set(v);
}
static const ShHit *sh_hit_at(float x, float y, int part = -1) {
  for (int k = sh_hit_n - 1; k >= 0; k--) {
    const ShHit &h = sh_hits[k];
    if ((part < 0 || h.part == part) && x >= h.x0 && x <= h.x1 && y >= h.y0 && y <= h.y1) {
#if QS_ROUND
      if (qs && h.item < qs->n && (h.part == 0 || h.part == 8) && qs->it[h.item].kind == 's' && qs->it[h.item].look == 'a') {
        const QsItem &q = qs->it[h.item];  // (an arc: only near its band — not the box's empty middle under it)
        const float dx = x - CX, dy = y - CY - sh_ty, r0 = q.arm - q.at * 0.5f - 14, r1 = q.arm + q.at * 0.5f + 14;
        const float dd = dx * dx + dy * dy;
        if (dd < r0 * r0 || dd > r1 * r1) continue;
      }
#endif
      return &h;
    }
  }
  return nullptr;
}
#if QS_ROUND
// Moved on the watch (the round board, 1B): kept inside the glass — its box less its round corners within the circle
static void qs_inside(const QsItem &q, float &x, float &y) {
  if (q.kind == 's' && q.look == 'a') return;  // (an arc lies along the glass itself)
  const float inset = fminf(q.w, q.h) * 0.3f, lim = CX - 4;
  for (int k = 0; k < 3; k++) {
    float far = 0, fx = 0, fy = 0;
    for (int c = 0; c < 4; c++) {
      const float px = (c & 1 ? x + q.w - inset : x + inset) - CX, py = (c & 2 ? y + q.h - inset : y + inset) - CY;
      const float d = px * px + py * py;
      if (d > far) far = d, fx = px, fy = py;
    }
    if (far <= lim * lim) return;
    const float d = sqrtf(far), pull = (d - lim) / d;  // (towards the middle by what sticks out)
    x -= fx * pull, y -= fy * pull;
  }
}
#endif

// The live panel: the finger, before the navigation takes it (a swipe up on the face is the gallery's). awake — the
// screen is up, not going into Always On, not locked
static void shade_tick(float dt, bool awake) {
  const int i = shade_index(face_scr[0]);
  HaloFinger &f = halo_finger;
  const bool here = i >= 0 && awake && halo_nav_on_face() && !halo_nav_over() && qs;
  if (!here) {
    if (sh_edit) sh_edit = false, sh_emove = -1, qs_save_req = true;  // (it went to sleep while editing: kept)
    if (i < 0 || !awake) {
      if (sh_px > 0) halo_damage_all();
      sh_px = 0, sh_tw_to = -1, vol_screen.target = 0;
    }
    sh_drag = false, sh_slider = -1, sh_held = false;
#if HAS_VACUUM
    sh_vheld = nullptr;
#endif
    return shade_anim(dt);
  }
  const float T = SH_TRAVEL;
  const bool open = sh_px >= T - 0.5f;
  if (f.pressed && sh_px > 0.5f) halo_finger_claim(&sh_owner);  // out: every touch is the panel's
  if (sh_edit) {  // editing on the watch: "−" takes an item away, a drag moves one (snapping), Done keeps it (flash: loop())
    if (f.pressed && f.owner == &sh_owner && !sh_held) {
      sh_emove = -1;
      const ShHit *d = sh_hit_at(f.x, f.y, 7), *m = d ? nullptr : sh_hit_at(f.x, f.y, 6), *b = d || m ? nullptr : sh_hit_at(f.x, f.y, 8);
      if (d) {
        sh_edit = false, qs_save_req = true, halo_damage_all();
      } else if (m) {
        for (int k = m->item; k + 1 < qs->n; k++) qs->it[k] = qs->it[k + 1];
        qs->n--, sh_hit_n = 0, halo_damage_all();
      } else if (b) {
        sh_emove = b->item, sh_eox = qs->it[b->item].x, sh_eoy = qs->it[b->item].y;
      }
    }
    if (sh_emove >= 0 && sh_emove < qs->n && f.down && f.owner == &sh_owner) {
      QsItem &q = qs->it[sh_emove];
      float x = sh_eox + (f.x - f.x0), y = sh_eoy + (f.y - f.y0);
      float bx = 9, by = 9, sx = 0, sy = 0;  // (the nearest of its edges and middle to another's on this page)
      for (int k = 0; k < qs->n; k++) {
        const QsItem &o = qs->it[k];
        if (k == sh_emove || o.page != q.page) continue;
        const float ox[3] = {(float)o.x, o.x + o.w * 0.5f, (float)(o.x + o.w)}, oy[3] = {(float)o.y, o.y + o.h * 0.5f, (float)(o.y + o.h)};
        const float mx[3] = {x, x + q.w * 0.5f, x + q.w}, my[3] = {y, y + q.h * 0.5f, y + q.h};
        for (int a = 0; a < 3; a++)
          for (int c = 0; c < 3; c++) {
            if (fabsf(ox[c] - mx[a]) < bx) bx = fabsf(ox[c] - mx[a]), sx = ox[c] - mx[a];
            if (fabsf(oy[c] - my[a]) < by) by = fabsf(oy[c] - my[a]), sy = oy[c] - my[a];
          }
      }
      x = constrain(x + sx, 0.0f, (float)(HALO_W - q.w)), y = constrain(y + sy, 0.0f, (float)(HALO_H - q.h));
#if QS_ROUND
      qs_inside(q, x, y);
#endif
      q.x = (int16_t)lroundf(x), q.y = (int16_t)lroundf(y);
      if (q.kind == 's' && q.look == 'a') qs_arc_fit(q);
    }
    if (!f.down) sh_emove = -1, sh_held = false;
    sh_drag = false, sh_slider = -1;
    return shade_anim(dt);
  }
  if (open && vol_screen_up()) {  // HaloWatch's volume screen over the panel: its "+"/"−", a tap elsewhere — back
    vol_update(dt);
    sh_drag = false, sh_slider = -1;
    return shade_anim(dt);
  }
#if HAS_VACUUM
  // The vacuum's bar: a touch on its knob holds it (the app's slider) — the finger is the knob's till let go
  if (f.pressed && open && f.owner == &sh_owner && !sh_vheld)
    if (const ShHit *m = sh_hit_at(f.x0, f.y0, 10)) {
      QsItem &q = qs->it[m->item];
      if (fabsf(f.x0 - qv_x0(q) - q.vx.x) < qv_bar().kr + 18) sh_vheld = &q, q.vofs = f.x0 - qv_x0(q) - q.vx.x, q.vsc.target = 1.1f;
    }
  if (sh_vheld) {
    QsItem &q = *sh_vheld;
    const QvBar &B = qv_bar();
    if (f.down && open) {
      float v = f.x - qv_x0(q) - q.vofs;
      if (v < B.det[0]) v = B.det[0] - vc_rub((B.det[0] - v) * (1.0f / 60));
      if (v > B.det[2]) v = B.det[2] + vc_rub((v - B.det[2]) * (1.0f / 60));
      q.vx.x = q.vx.target = v, q.vx.v = 0;
    } else {
      sh_vheld = nullptr, q.vsc.target = 1;
      vc_commit(qv_det(q.vx.x + f.vx * 0.12f));
    }
    sh_drag = false, sh_slider = -1, sh_held = true;
    if (!f.down) sh_held = false;
    return shade_anim(dt);
  }
#endif
  if (f.pressed && open && f.owner == &sh_owner) {  // a slider under the finger: it is the slider's, not the panel's
    sh_slider = -1, sh_held = false;
    const ShHit *h = sh_hit_at(f.x0, f.y0, 0);
    sh_slider_part = 0;
    for (int part = 1; part <= 2 && !h; part++)  // (today's look: its "−" and "+" — they were no slider's: their taps lost)
      if ((h = sh_hit_at(f.x0, f.y0, part))) sh_slider_part = part;
    if (h && qs->it[h->item].kind == 's') sh_slider = h->item;
  }
  // A drag across a slider is not the slider's (26 Nov 2026, as today's devices): up and down over a lying one — the
  // panel's (closed from it), sideways over a standing one — the pages'
  if (sh_slider >= 0 && sh_sv_drag != sh_slider && f.drag_start && f.horiz == (qs->it[sh_slider].look == 'c')) sh_slider = -1;
  // The pages: a sideways drag in the open panel (not along a slider) pages; let go — the nearest page (a flick — the next)
  if (open && qs->pages > 1 && f.drag_start && f.horiz && sh_slider < 0 && f.owner == &sh_owner && !sh_held && !sh_drag)
    sh_paging = true, sh_pg0 = sh_pg.x;
  if (sh_paging) {
    const float last = qs->pages - 1;
    if (f.down && f.owner == &sh_owner) {
      float x = sh_pg0 - (f.x - f.x0) * (1.0f / HALO_W);
      if (x < 0) x *= 0.3f;  // (past the ends: rubber)
      if (x > last) x = last + (x - last) * 0.3f;
      sh_pg.x = sh_pg.target = x, sh_pg.v = 0;
    } else {
      sh_paging = false;
      const float v = -f.vx * (1.0f / HALO_W);
      sh_pg.target = constrain((float)lroundf(sh_pg.x + constrain(v * 0.25f, -0.6f, 0.6f)), 0.0f, last);
      sh_pg.v = v;
    }
    if (!f.down) sh_held = false;
    return shade_anim(dt);
  }
  // A hold: still for 0.45 s on a button with something to do on hold; 0.6 s on an empty spot — editing on the watch
  if (open && f.down && f.owner == &sh_owner && !f.dragging && !sh_held && sh_slider < 0 && halo_ms() - f.t0 > 450) {
    const ShHit *h = sh_hit_at(f.x0, f.y0, 0);
    bool any = h != nullptr;
    for (int part = 3; part <= 5 && !any; part++) any = sh_hit_at(f.x0, f.y0, part) != nullptr;
    if (h && qs->it[h->item].kind == 'b' && qs->it[h->item].hold != QA_NONE) sh_held = true, sh_act(qs->it[h->item].hold, qs->it[h->item]);
    else if (!any && halo_ms() - f.t0 > 600) sh_held = true, sh_edit = true, sh_emove = -1, halo_damage_all();
  }
  if (f.drag_start && !f.horiz && sh_slider < 0 && !sh_drag && !sh_held) {
    const bool mine = f.owner == &sh_owner || (sh_px == 0 && f.y > f.y0 && halo_finger_claim(&sh_owner));
    if (mine) {
      if (sh_px == 0) halo_heavy();  // (the panel leaves zero: the whole screen moves from now on)
      sh_drag = true, sh_px0 = sh_px, sh_y0 = f.y, sh_tw_to = -1;
    }
  }
  if (sh_slider >= 0) {
    // As today's devices (26 Nov 2026, the user's ask): a touch alone changes nothing (it jumped to the finger); a drag
    // along it moves the value from where it stood as far as the finger goes (the fill's end 1:1 with it), past an end and
    // back — at once. Today's look: a tap on "−" or "+" — a step
    QsItem &q = qs->it[sh_slider];
    const bool col = q.look == 'c';
    float pos = col ? -f.y : f.x;  // (along it: a standing one grows up; an arc — its angle, as px along its middle)
#if QS_ROUND
    if (q.look == 'a') pos = q.arm * (q.abot ? atan2f(f.x - CX, f.y - CY) : atan2f(f.x - CX, CY - f.y));
#endif
    const ShHit *minus = q.look == 's' && f.tap && sh_slider_part == 1 ? sh_hit_at(f.x, f.y, 1) : nullptr;
    const ShHit *plus = q.look == 's' && f.tap && sh_slider_part == 2 ? sh_hit_at(f.x, f.y, 2) : nullptr;
    if ((minus && minus->item == sh_slider) || (plus && plus->item == sh_slider)) {
      int steps;
      const int now = (int)lroundf(qs_slider_v(q, steps) * steps) + (plus ? 1 : -1);
      if (q.what == 'v') vol_set(constrain(now, 0, 10));
      else sh_bright_set(now);
    } else if (f.down) {
      // It moves once the finger has gone SH_SLOP along it (and not more across) — from the touch's own place, the slop too
      float p0 = col ? -f.y0 : f.x0;
#if QS_ROUND
      if (q.look == 'a') p0 = q.arm * (q.abot ? atan2f(f.x0 - CX, f.y0 - CY) : atan2f(f.x0 - CX, CY - f.y0));
#endif
      const float along = pos - p0, across = col ? f.x - f.x0 : f.y - f.y0;
      if (sh_sv_drag != sh_slider && fabsf(along) >= SH_SLOP && fabsf(along) >= fabsf(across)) {
        int steps;
        sh_rel_v = q.look == 's' ? qs_slider_v(q, steps) : halo_clamp01(q.sv.x);  // (from the value it shows now)
        sh_sv_drag = sh_slider, sh_rel_last = p0;
      }
      if (sh_sv_drag == sh_slider) {
        sh_rel_v = halo_clamp01(sh_rel_v + (pos - sh_rel_last) / qs_slider_len(q));
        sh_slider_set(q, sh_rel_v);
      }
    }
    sh_rel_last = pos;
    if (!f.down) sh_slider = -1, sh_sv_drag = -1;
  } else if (sh_drag) {
    if (f.down && f.owner == &sh_owner) {
      sh_px = halo_clamp01((sh_px0 + f.y - sh_y0) * (1.0f / SH_TRAVEL)) * T;
    } else {  // let go: a flick faster than 700 px/s — where flicked, else past a third of the way from where it started
      sh_drag = false;
      const bool from_open = sh_px0 > T * 0.5f;
      const bool go = f.vy > 700 || (f.vy > -700 && (from_open ? sh_px > T * 2 / 3 : sh_px > T / 3));
      sh_tween(go ? T : 0, go ? 260 : 220);
    }
  } else if (f.released && f.owner == &sh_owner && f.tap && open && !sh_held) {
    for (int part = 3; part <= 5; part++)  // (the player's buttons)
      if (const ShHit *m = sh_hit_at(f.x, f.y, part)) {
        sh_music_act(part);
        return shade_anim(dt);
      }
#if HAS_VACUUM
    for (int part = 11; part <= 13; part++)  // (the vacuum's taffy: its parts)
      if (const ShHit *m = sh_hit_at(f.x, f.y, part)) {
        sh_vac_tap(qs->it[m->item], part - 11);
        return shade_anim(dt);
      }
    if (const ShHit *m = sh_hit_at(f.x, f.y, 10)) {  // (the vacuum's bar: the mark nearest the tap)
      sh_vac_tap(qs->it[m->item], f.x - qv_x0(qs->it[m->item]));
      return shade_anim(dt);
    }
#endif
    const ShHit *h = sh_hit_at(f.x, f.y, 0);
    if (h && qs->it[h->item].kind == 'b') sh_act(qs->it[h->item].tap, qs->it[h->item]);
#if HAS_VACUUM
    else if (h && qs->it[h->item].kind == 'v') sh_vac_tap(qs->it[h->item], -1);
#endif
  }
  if (!f.down) sh_held = false;
  shade_anim(dt);
}
