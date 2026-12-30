// face.h — the watch face of projects/HaloWatch (face.h there), one to one, made of layers for PopkaStudio, and the
// screens it opens.
//
// HaloWatch has one date, one clock and one weather pill, each at its place. Here these three kinds are layers
// (layers.h, written by PopkaStudio from the editor): any number of each, drawn bottom to top in the order of the
// list, each moved by (dx, dy) from its place on HaloWatch, with its own font size, weight and width (the fonts are
// made at that size by tools/halo_assets.py, as HaloWatch's are — not stretched), letter spacing and colors; the pill
// with its own size k (its font and icons made at that size, its measurements times k). Everything else is
// HaloWatch's code as it is: the same constants and springs, letters that roll (HaloRoll), the pill following the
// temperature's width, the weather icon popping in. With the default layers.h (HaloWatch's three layers at their
// places) the screen is HaloWatch's face pixel for pixel. The demo (everything changes at once) is only the command
// demo, as on HaloWatch now: a tap used to play it — that was for testing.
//
// Screens: screen 0 is the watch face — the home; the others are made of the same layers and open right over the
// face, as HaloWatch opens its Weather screen from the pill: a layer of the face with a link (FaceLayer::tap) opens its
// screen with HaloWatch's transition (halo_nav_face_open: Fade, from the layer's place and size), back — a swipe up
// from the bottom edge, the same motion mirrored (built into lib/Halo's navigation). A tap on the face anywhere else
// does nothing.
//
// Layers that overlap: text over another layer is blended with what is under it (on HaloWatch nothing overlaps, so
// text is drawn the fast way, as if on black — over the pill that would leave dark edges).
//
// The Weather screen's parts (the clock along the top edge, the city, the icon, the temperature, the high/low, the
// hourly pill, the page dots) are layers too, from HaloWatch's weather.h one to one: wxscreen.h. So are the gallery's
// (the title, the cards, the button at the bottom edge, the scroll indicator): gallery.h.
//
// The gallery: the screen MAIN_SCREEN (layers.h; -1 — none) is lib/Halo's main screen, as HaloWatch's gallery: a swipe
// up on the face — Fade to it, a swipe down from its top edge — back (halo_nav_face). A tap on a card opens its screen
// on it with the Android 16 transition (halo_nav_open; a stack of up to 4), back — a swipe from the left edge; from
// any of them — a gesture to the face (HaloScreen::home: a screen that pages — up from the bottom edge, others — both
// ways from the very edges), as on HaloWatch.
//
// Commands: demo (everything changes at once, 10 s later the clock rolls back to the real time), wx N (weather 0..3),
// tick [N] (the clock N minutes ahead), day (a day ahead); back (lib/Halo).
// Included from PopkaWatch.ino after weather.h.

// ---------- HaloWatch's face, as it is (projects/HaloWatch/face.h) ----------
#define FACE_DATE 0xC2C3CB  // the date: light gray with a cool tint
#define FACE_WHITE 0xF8F7F9
#define FACE_PILL 0x2D2F2F
#define FACE_SCALE 1.2f  // the face is 1.2x the mockup (keep in sync with halo.conf and FACE_SCALE in gen_icons.py)
// Mockup coordinates -> screen, scaled around the screen center; sizes and offsets — just times FACE_SCALE
static inline float fsc(float v) {
  return HALO_FSC(v, FACE_SCALE);
}
#define FACE_LIFT HALO_SZ(-3.5f)
// Mockup measurements, board px
#define FACE_DATE_Y (fsc(116.0f) - FACE_LIFT)   // middle of the date's capitals
#define FACE_TIME_Y (fsc(219.2f) - FACE_LIFT)   // middle of the clock digits
#define PILL_Y (fsc(336.1f) - FACE_LIFT)        // pill center
#define PILL_H (75.6f * FACE_SCALE)
#define PILL_W (186.1f * FACE_SCALE)          // pill width with "19°"
#define PILL_ICON (53.5f * FACE_SCALE)        // icon center from the pill's left edge
#define PILL_ICON_Y (fsc(337.0f) - FACE_LIFT)
#define PILL_INK (95.2f * FACE_SCALE)         // left ink edge of "19°" from the pill's left edge
#define PILL_TEMP_Y (fsc(338.0f) - FACE_LIFT)   // middle of the temperature digits
#define FACE_ICON_RISE (10 * FACE_SCALE)      // a changing icon moves up by this much
// The Steps pill (not on HaloWatch: PopkaStudio's): as tall as the weather pill; its left end — a ring to the goal round
// the shoe, then the number
#define ST_RING_R (PILL_H / 2 - 11)  // the ring's middle line
#define ST_RING_W 6.0f               // its thickness
#define ST_GAP 6.0f                  // the ring's cell to the number
#define ST_PAD 30.0f                 // the number to the pill's right end
#define ST_ICON "\uf54b"             // Font Awesome's shoe-prints

static const char *const WEEKDAY[7] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char *const MONTH[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                      "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

// ---------- Layers and screens ----------
enum : uint8_t {
  FL_DATE, FL_CLOCK, FL_WEATHER,  // the watch face: the date, the clock, the weather pill
  FL_ARC, FL_CITY, FL_WXICON, FL_WXTEMP, FL_WXHILO, FL_HOURLY, FL_DOTS,  // the Weather screen (wxscreen.h)
  FL_TITLE, FL_CARD, FL_EDGE, FL_SCROLL,  // the gallery (gallery.h)
  FL_STEPS,                               // the watch face too: steps (steps.h)
  FL_STARS,                               // a starry background (stars.h)
  FL_FEELS = 17,                          // the Weather screen too: what it feels like (wxscreen.h)
  FL_DISPLAY, FL_BATTERY,                 // HaloWatch's Settings sections, a screen each (settings.h)
  FL_STNUM, FL_STCAP, FL_STFOOT, FL_STCHART,  // the Steps screen's: two pages, today and the week (stepscreen.h)
  FL_CURVE, FL_STEPRING, FL_WEEKARC, FL_INFOLINE, FL_FORECAST, FL_DATEFRAME, FL_DOTCLOCK,  // the face's widgets (widgets.h)
  FL_MUSIC,                               // HaloWatch's Music: the player, a screen of its own (settings.h, player.h)
  FL_RECORDER,                            // the Recorder: record, play back, forget (settings.h, recorder.h)
  FL_SNKDOTS, FL_SNKSPACE, FL_SNKISO,  // the Games: self-playing snakes (games.h)
  FL_BATRING,                          // the face's widgets too: the battery's charge along the bezel (widgets.h)
  FL_PARROT,                           // pixel art: Popka, the parrot (pixelart.h)
  FL_DEVCARD,                          // About: a gallery card with a live value and picture (device.h)
  FL_DEVICE,                           // About: a card's own screen — the processor, the memory, … (device.h)
  FL_CHARGE,                           // Power: the charge, the voltages, the power chip (device.h)
  FL_VIDEO,                            // the Video app: tiles and a player, a rectangular board's (settings.h, video.h)
  FL_SHADE,                            // the quick settings panel of the home (shade_rect.h, shade_watch.h)
  FL_SCLOCK,                           // a clock in one of sixteen looks (sclock.h)
  FL_RADIO,                            // the Radio: the tuner and Browse, the round board's (settings.h, radio.h)
  // The Radio's main screen, a layer a part (radio.h, 13 Nov 2026): the time, the station, the song, a button (STATIONS
  // or VOLUME), the line between them, the equalizer along the edges, Play / Stop at the bottom edge — on the screen of
  // FL_RADIO (it holds the stations, the swipes and the volume screen)
  FL_RTIME, FL_RNAME, FL_RSONG, FL_RBTN, FL_RLINE, FL_RRAYS, FL_RPLAY,
  // The Radio's other screens, each its own (settings.h, radio.h): the catalog's folders (STATIONS opens it), a folder's
  // stations (a folder opens it), the volume screen (on the board VOLUME shows it over the main one; the editor's map
  // and Try — as a screen)
  FL_RBROWSE, FL_RFOLDER, FL_RVOLUME,
  // The weather widgets (wxwidgets.h, 14 Nov 2026), the round board's: the sky inside the digits, the next 12 hours'
  // line, a barometer, what to wear, a buddy, pixel weather, the next five days
  FL_WXDIGITS, FL_WXCURVE, FL_WXBARO, FL_WXWEAR, FL_WXBUDDY, FL_WXPIXEL, FL_WXWEEK,
  FL_POMODORO,  // Pomodoro: focus intervals and breaks, a screen of its own (settings.h, pomodoro.h)
  FL_AGENT,     // the voice agent's moods: a dot face or a dot orb, round on every board (agent.h)
  FL_MORPH,     // Dot morph: one pool of dots flowing between the orb, a clock, the date, the weather, a text (morph.h)
  FL_FLOW,      // Dot flow (Development): the 2.06 wide's watch face and notifications out of one set of dots (flow.h)
  FL_SHIFT,     // Liquid / Focus (Development): Dot flow's screens, each element one piece that flows into the next (shift.h)
  FL_FPART,     // a part of Dot flow's face (the clock, the date, the weather, the battery…): where it stands, its size —
                // the screen's Dot flow builds it of its dots (flow.h); itself it draws nothing (only with Dot flow:
                // studio.py drops the parts of a project without it)
  FL_VACUUM,    // Vacuum: a robot vacuum's screen, the 2.06 held wide's (settings.h, vacuum.h)
  FL_VPART,     // a part of Vacuum's screen (the robot, the status, the slider, a word, a room…): where it stands, its size,
                // its colors and font — the screen's Vacuum draws it (vacuum.h VP_*); itself it draws nothing
  FL_PHONE,     // Phone: pairing with the phone app, a screen of its own (settings.h, phone.h; only with System → App)
  FL_PRESENCE,  // who is home: two people, Bedroom / Kitchen / Living room / Away, a look of three (presence.h; the square)
  FL_WFACE,     // a watch face's part — the weather, the date, the battery, a clock; which — p2 (wface.h; the 2.06)
  FL_AODSET,    // Always On's settings on the watch: a screen of its own (settings.h, aodset.h; the 2.06)
  FL_TALK,      // Agent: hold a finger on the face — ask, the answer comes (talk.h; the 2.06's home)
  FL_WLINK,     // Watch: the room receiver finds the watch and keeps it, a screen of its own (settings.h, wlink.h; the 4B)
  FL_THEMESET,  // Theme's switch and schedule on the watch: a screen of its own (settings.h, themeset.h; the 2.06)
  FL_TIMER,     // Timer: saved timers, drums, the motor at the end, a screen of its own (settings.h, timer.h; the 2.06)
  FL_TPART,     // a part of Timer's screens (a tile, the dial's ring, a button, a line…): where it stands, its size, its
                // corners and colors — the screen's Timer draws it (timer.h TP_*); itself it draws nothing
  FL_UPDSET,    // Settings › Update: the slider into Update mode, a screen of its own (settings.h, updset.h; the 2.06)
  FL_GPSMAP,    // GPS map: the district, a car on its routes, the HUD (gpsmap.h; the round 1.75 G)
  FL_PIECE,     // a piece: what lives in a folder of its own, development/<name>/ (piece.h); which — icon (its id)
  FL_KPART,     // a part of the Agent's screens (the light, the question, the answer…): where it stands, its size, its
                // colors — the screen's Agent draws it (talk.h TKP_*); itself it draws nothing
  FL_MPART,     // a part of the GPS map (the arrow, the route, the panel, the speed…; gpsmap.h GMP_*): the studio's page
                // only — its frame in the editor; the board gets what the parts say as one string (config.h GPSMAP_PARTS)
  FL_MAPPICK,   // the GPS map's picker, a screen of its own: Interface or Theme — p2 (mappick.h)
  FL_FACEPICK,  // Watch faces: the deck of the faces picked in the studio, a screen of its own (facepick.h; the 2.06 held wide)
  FL_RACE       // 3D Race: a game, the hand is the wheel, a screen of its own (settings.h, race3d.h; the 2.06 held wide)
};
static inline bool fl_wxw(uint8_t k) {  // a weather widget (wxwidgets.h)
  return k >= FL_WXDIGITS && k <= FL_WXWEEK;
}
// The weather widgets: in a firmware with one of them (FN_WXW, config.h: a bit a widget), always in the round board's
// page (weather.h: WX_MORE — their numbers)
#define HAS_WXW WX_MORE
static inline bool fl_rpart(uint8_t k) {  // a part of the Radio's main screen
  return k >= FL_RTIME && k <= FL_RPLAY;
}
// The clocks of sixteen looks (sclock.h): in a firmware with one of them (FN_SCLOCK, config.h: a bit a look), always
// in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_SCLOCK) && FN_SCLOCK)
#define HAS_SCLOCK 1
#else
#define HAS_SCLOCK 0
#endif
// The agent's moods (agent.h): in a firmware with one of its looks (FN_AGENT, config.h: a bit a look), always in the
// editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_AGENT) && FN_AGENT)
#define HAS_AGENT 1
#else
#define HAS_AGENT 0
#endif
// Who is home (presence.h): in a firmware whose project has it (FN_PRESENCE, config.h), always in the square's page
// (its fonts are the square's: SQUARE_APP_FONTS)
#if defined(HALO_SQUARE) && (defined(__EMSCRIPTEN__) || (defined(FN_PRESENCE) && FN_PRESENCE))
#define HAS_PRESENCE 1
#else
#define HAS_PRESENCE 0
#endif
// GPS map (gpsmap.h): in a firmware whose project has it (FN_GPSMAP, config.h), always in the round page; its data —
// gpsmap_data.h (the centre of Manhattan from OpenStreetMap)
#if defined(HALO_ROUND) || (defined(HALO_P4_LCD7) && !defined(HALO_P4_TALL))  // (the 7-inch, held wide: 24 Dec 2026)
#define GM_GLASS 1
#else
#define GM_GLASS 0
#endif
#if GM_GLASS && __has_include("gpsmap_data.h") && (defined(__EMSCRIPTEN__) || (defined(FN_GPSMAP) && FN_GPSMAP))
#define HAS_GPSMAP 1
#endif
#ifndef HAS_GPSMAP
#define HAS_GPSMAP 0
#endif
// The round G with the map and the phone (23 Dec 2026): the map, its Bluetooth and the Agent's microphones left ~6 KB of
// internal memory, 5 KB in one piece. What is not read in a riding frame (menus, the shade, the Agent's words, the
// hours' history) lives in PSRAM there: PW_COLD(type, name, [size]…). Everywhere else it is the plain static as before
#if HAS_GPSMAP && FN_WXBLE && defined(HALO_BOARD_AMOLED175G) && !defined(__EMSCRIPTEN__)
#define PW_LEAN 1
#include <esp_heap_caps.h>
template <class T> static T &pw_cold() {  // (zeros; before setup() too: this core has PSRAM in the heap at the very start)
  void *p = heap_caps_calloc(1, sizeof(T), MALLOC_CAP_SPIRAM);
  return *(T *)(p ? p : heap_caps_calloc(1, sizeof(T), MALLOC_CAP_INTERNAL));
}
#define PW_COLD(T, name, ...) typedef T name##_t __VA_ARGS__; static name##_t &name = pw_cold<name##_t>()
#else
#define PW_LEAN 0
#define PW_COLD(T, name, ...) static T name __VA_ARGS__
#endif
// Its look and theme picked on the board (mappick.h): ten pictures, only where a screen has it
#if HAS_GPSMAP && (defined(__EMSCRIPTEN__) || (defined(FN_MAPPICK) && FN_MAPPICK))
#define HAS_MAPPICK 1
#else
#define HAS_MAPPICK 0
#endif
// Pieces (piece.h): what lives in folders of their own, development/<name>/ — in a firmware whose project has one
// (FN_PIECES, config.h), always in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_PIECES) && FN_PIECES)
#define HAS_PIECES 1
#else
#define HAS_PIECES 0
#endif
// Watch face parts (wface.h): in a firmware whose project has one (FN_WFACE, config.h), always in a rectangular watch's
// page (its fonts are the watch's: WATCH_APP_FONTS)
#if (defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)) && (defined(__EMSCRIPTEN__) || (defined(FN_WFACE) && FN_WFACE))
#define HAS_WFACE 1
#else
#define HAS_WFACE 0
#endif
// Watch faces (facepick.h): in a firmware whose project has the deck (FN_FACEPICK, config.h), always in the page of the
// watch held wide
#if HAS_WFACE && defined(HALO_WATCH_WIDE) && defined(HALO_BOARD_AMOLED206) && (defined(__EMSCRIPTEN__) || (defined(FN_FACEPICK) && FN_FACEPICK))
#define HAS_FACEPICK 1
#else
#define HAS_FACEPICK 0
#endif
// Agent (talk.h): in a firmware whose project has it (FN_TALK, config.h), always in a rectangular watch's page (its
// fonts are the watch's: WATCH_APP_FONTS)
// (and the square 4B on the wall since 7 Dec 2026 — the watch's look one to one; over Wi-Fi: agentnet.h)
// (the round boards' page draws it too since 21 Dec 2026: the Agent's screens and their parts in the editor)
#if (defined(HALO_WATCH) || defined(HALO_WATCH_WIDE) || defined(HALO_SQUARE)) && (defined(__EMSCRIPTEN__) || (defined(FN_TALK) && FN_TALK))
#define HAS_TALK 1
#elif defined(__EMSCRIPTEN__) && defined(HALO_ROUND)
#define HAS_TALK 1
#else
#define HAS_TALK 0
#endif
// The Agent over Wi-Fi (agentnet.h): the square with Wi-Fi — the Mac's relay hears, answers and speaks
#if HAS_TALK && defined(HALO_SQUARE) && defined(FN_WIFI) && FN_WIFI && !defined(__EMSCRIPTEN__)
#define HAS_AGENT_NET 1
#else
#define HAS_AGENT_NET 0
#endif
#ifndef HAS_TALK_MAP
#define HAS_TALK_MAP 0
#endif
#ifndef HAS_AGENT_USB
#define HAS_AGENT_USB 0
#endif
// Dot morph (morph.h): in a firmware whose project has it (FN_MORPH, config.h), always in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_MORPH) && FN_MORPH)
#define HAS_MORPH 1
#else
#define HAS_MORPH 0
#endif
// Dot flow (flow.h): in a firmware whose project has it (FN_FLOW, config.h), always in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_FLOW) && FN_FLOW)
#define HAS_FLOW 1
#else
#define HAS_FLOW 0
#endif
// Liquid and Focus (shift.h): in a firmware whose project has them (FN_SHIFT, config.h), always in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_SHIFT) && FN_SHIFT)
#define HAS_SHIFT 1
#else
#define HAS_SHIFT 0
#endif
static inline bool fl_pixels(uint8_t k) {  // pixel art drawn cell by cell (pixelart.h)
  return k == FL_PARROT
      ;
}
static inline bool fl_widget(uint8_t k) {  // a widget from the face mockups (and the battery ring, as Steps ring)
  return (k >= FL_CURVE && k <= FL_DOTCLOCK) || k == FL_BATRING;
}
static inline bool fl_wx(uint8_t k) {  // a part of the Weather screen
  return (k >= FL_ARC && k <= FL_DOTS) || k == FL_FEELS;
}
static inline bool fl_gallery(uint8_t k) {  // a part of the gallery (About's live card is a card too)
  return (k >= FL_TITLE && k <= FL_SCROLL) || k == FL_DEVCARD;
}
static inline bool fl_dev(uint8_t k) {  // About's card screen, Power: each fills its screen (device.h)
  return k == FL_DEVICE || k == FL_CHARGE;
}
static inline bool fl_steps(uint8_t k) {  // a part of the Steps screen
  return k >= FL_STNUM && k <= FL_STCHART;
}
static inline bool fl_paged(uint8_t k) {  // drawn on every page of the screen's pager (one a city)
  return (k >= FL_CITY && k <= FL_HOURLY) || k == FL_FEELS;
}
struct FaceLayer {
  uint8_t kind;
  float dx, dy;                   // moved from its place on HaloWatch, px
  float k;                        // the weather pill, the hourly pill: size, 1 — as on HaloWatch
  uint32_t color;                 // the text; the pills: the pill; the dots: the current one
  uint32_t color2;                // the pills: their text; the high/low: the low; the dots: the others
  int8_t spacing;                 // letter spacing, px
  const HaloFont *font;           // the text (the pills: their text)
  const HaloImage *const *icons;  // the weather icons: by WX_PARTLY ...
  int8_t tap;                     // a tap on it opens this screen (-1 — no link; a card — a screen with its title)
  uint8_t fx;                     // on the watch face: with this transition (HALO_FX_*; HaloWatch's pill: Fade)
  float p;                        // the clock along the top edge: the radius of the middle of its letters
  bool hidden;                    // in the editor only (the board gets just the visible layers)
  const char *text, *sub, *icon;  // the gallery: the title (the card's, the button's), the line under it, the icon
  uint32_t color3;                // steps: the ring and the shoe (the goal — p)
  const HaloFont *font2;          // steps: the shoe
  float p2, p3;                   // stars: twinkling, meteors a minute (how many — p, brightness — k); pixel art: what
                                  // is around it (p2), its trail (p3; the turn — p, the size — k); steps: p2 1 — no pill
#if HAS_SCLOCK || HAS_MORPH || HAS_FLOW || HAS_SHIFT
  const HaloFont *font3, *font4;  // a clock of sclock.h: its third and fourth fonts (its look — p2); Dot watch face
                                  // (morph.h): font3 — its icons
#endif
};
// A layer of the Weather screen on one page of its pager (the dots: on the first one)
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
#define WX_RUN_ITEMS 16  // (a rectangular watch's hourly pill: the pill and four columns of three — wxscreen_rect.h)
#else
#define WX_RUN_ITEMS (WX_MAX + 2)
#endif
struct WxRun {
  HaloRoll *roll;  // the temperature
  HaloItem it[WX_RUN_ITEMS];  // the city, the icon: [0]; the high/low: [0], [1]; the hourly pill: [0], icons [1..3], times
                           // [4..6]; the page dots: one a city, the worm, the pulled one
#ifndef HALO_ROUND
  HaloMask chart;           // the hourly layer on a rectangle: the temperature line, baked (wxscreen_rect.h)
  uint32_t chart_sig;       // the numbers it shows (0 — none yet)
#endif
};
// What a layer has while running: its letters (the weather: the temperature's) and the pill
struct FaceRun {
#ifdef HALO_NO_PSRAM  // (a board with half a megabyte in all: 4.3 KB of letters only for a layer that rolls — face_alloc)
  HaloRoll &roll;  // (made as FaceRun{roll}: all the rest zero, as FaceRun() is elsewhere)
#else
  HaloRoll roll;
#endif
  HaloItem pill, icon_in, icon_out;  // (steps: the pill, the shoe, the ring)
  float pen, pad_r;   // the weather: the temperature's pen from the pill's left edge, and the pill after the text
  float box[4];       // where it was drawn in the last frame (x0, y0, x1, y1; x1 < x0 — nowhere)
  float ax, ay;       // where it is (its anchor) in the last frame — the editor shows it and snaps by it
  float mid, top, bottom;  // the Weather screen: the middle of the letters; the rows of the digits
  WxRun *pg;               // the Weather screen: one per page
  HaloMask arc;            // the clock along the top edge: the time baked along the arc, where it goes
  float tx, ty;
  HaloItem *g;             // the gallery's parts: the card, its icon's circle, the icon, the title, the line under it
                           // (stars: the stars and the meteor)
  struct StarRun *stars;   // stars: where each one is, how it twinkles (stars.h)
  char *txt;               // the widgets: their texts (widgets.h)
#ifndef HALO_ROUND
  uint32_t sig;            // the forecast's line: the numbers it shows (0 — none yet; widgets_rect.h)
#endif
  struct DvRun *dv;        // About's card and screens, Power: their items, chart, words (device.h)
  struct RdPart *rd;       // a part of the Radio's main screen: its items, what it draws itself (radio.h; in PSRAM)
#if HAS_SCLOCK
  struct ScRun *sc;        // a clock of sclock.h: its other rolls, items, what it draws itself
#endif
#if HAS_WXW
  struct WwRun *ww;        // a weather widget: its items, lines, what it draws itself (wxwidgets.h)
#endif
#if HAS_AGENT
  struct AgRun *ag;        // the agent: its mood, the face's heat or the orb's dots, its masks (agent.h; in PSRAM)
#endif
#if HAS_PRESENCE
  struct PrRun *pr;        // who is home: its items, the rooms' words (presence.h; in PSRAM)
#endif
#if HAS_GPSMAP
  bool gm;                 // GPS map: this layer shows the board's one map (gpsmap.h)
#endif
#if HAS_WFACE
  struct WfRun *wf;        // a watch face's part: its items (wface.h; in PSRAM)
#endif
#if HAS_PIECES
  struct Piece *pc;        // a piece of development/: the piece itself (piece.h; in PSRAM)
#endif
#if HAS_MORPH
  struct MoRun *mo;        // Dot morph: its dots, its two pictures, its masks (morph.h; in PSRAM)
#endif
#if HAS_FLOW
  struct FwRun *fw;        // Dot flow: its dots, its groups, its stamps (flow.h; in PSRAM)
#endif
#if HAS_SHIFT
  struct SfRun *sf;        // Liquid / Focus: its pieces and their masks (shift.h; in PSRAM)
#endif
};
struct GalRun;  // gallery.h
struct FaceScreen {
  FaceLayer *layers;
  FaceRun *run;
  int n;
  const char *name;  // shown in the middle while it has no layers — as HaloWatch's stubs (a card's screen not made yet)
  HaloSpring pager;  // the page (fractional while paging) — a screen with the Weather screen's parts
  float g0;
  bool drag;
  GalRun *gal;       // the list — a screen with the gallery's parts
  HaloItem name_it;  // (the name, while it is empty)
  float name_mid;
  bool name_ok;
};
// What the layers have while running — a FaceRun is ~4.8 KB (its roll's letters are items) — lives in PSRAM: in internal
// RAM a project of ~40 layers left Wi-Fi nothing (3 KB free, the lowest 0, with Wi-Fi on). Static state can't be put
// there by an attribute in this core, so it is allocated before setup() (PSRAM is ready by the global constructors) and
// layers.h names it by a reference (as WearLab's lab_psa)
// A small rectangle (HALO_COMPACT: 320 × 480 either way up) shows a rectangle's screens (the *_rect.h files, drawn for the
// 7-inch 1024 × 600) at its own size: their paddings, radii and the places of words — times 0.7, as its fonts are
// (studio.py: COMPACT_K); what follows the screen's width and height is counted from them. RK(v) on the 7-inch board
// is v itself — its numbers stay as they are
#ifdef HALO_COMPACT
#define RK(v) ((v) * 0.7f)
#else
#define RK(v) (v)
#endif
#include <new>
#ifndef __EMSCRIPTEN__
#include <esp_heap_caps.h>
#endif
#ifdef HALO_NO_PSRAM
// No PSRAM: thirty layers' rolls would be a third of the board's memory, and only a few layers roll — a gallery's cards,
// titles, whole screens never do. Those share one roll with no letters in it
static bool fl_rolls(const FaceLayer &L) {
  return L.kind == FL_DATE || L.kind == FL_CLOCK || L.kind == FL_WEATHER || L.kind == FL_STEPS || (L.kind == FL_CARD && L.p2 > 0)
         || L.kind == FL_SCLOCK;
}
static FaceRun *face_alloc(int n, const FaceLayer *L) {
  static HaloRoll none;
  FaceRun *p = (FaceRun *)calloc(n, sizeof(FaceRun));
  if (!p) esprp_no_memory("the screens' layers");
  for (int i = 0; i < n; i++) {  // (no room for a roll: the shared one — the display, which needs more, will say so)
    void *r = fl_rolls(L[i]) ? malloc(sizeof(HaloRoll)) : nullptr;
    new (p + i) FaceRun{r ? *new (r) HaloRoll() : none};
  }
  return p;
}
#else
template <int N> static FaceRun (&face_runs())[N] {
#ifdef __EMSCRIPTEN__
  FaceRun *p = new FaceRun[N]();
#else
  FaceRun *p = (FaceRun *)heap_caps_calloc(N, sizeof(FaceRun), MALLOC_CAP_SPIRAM);
  if (!p) p = (FaceRun *)calloc(N, sizeof(FaceRun));
  for (int i = 0; i < N; i++) new (p + i) FaceRun();
#endif
  return *(FaceRun(*)[N])p;
}
#if !defined(HALO_ROUND) && !defined(__EMSCRIPTEN__)
// A rectangle's board: PSRAM joins the heap only in initArduino(), after the constructors — layers_alloc() (layers.h,
// from setup()) makes these then
static FaceRun *face_alloc(int n, const FaceLayer * = nullptr) {
  FaceRun *p = (FaceRun *)heap_caps_calloc(n, sizeof(FaceRun), MALLOC_CAP_SPIRAM);
  if (!p) p = (FaceRun *)calloc(n, sizeof(FaceRun));
  for (int i = 0; i < n; i++) new (p + i) FaceRun();
  return p;
}
// A project with Watch faces (facepick.h) has a screen a face — up to forty: 164 bytes each and 76 a layer, internal memory
// the phone's visits have not got to spare. Its screens are a list in flash (layers.h: FaceIn), made into PSRAM here
struct FaceIn {
  const FaceLayer *layers;
  int n;
  const char *name;
};
static FaceScreen *face_table(const FaceIn *in, int n) {
  FaceScreen *S = (FaceScreen *)heap_caps_calloc(n, sizeof(FaceScreen), MALLOC_CAP_SPIRAM);
  for (int i = 0; i < n; i++) {
    new (S + i) FaceScreen();
    const int m = in[i].n > 0 ? in[i].n : 1;
    S[i].layers = (FaceLayer *)heap_caps_malloc(m * sizeof(FaceLayer), MALLOC_CAP_SPIRAM);
    memcpy((void *)S[i].layers, in[i].layers, m * sizeof(FaceLayer));
    S[i].run = face_alloc(m), S[i].n = in[i].n, S[i].name = in[i].name;
  }
  return S;
}
#endif
#endif  // HALO_NO_PSRAM
#include "layers.h"  // screens[SCREEN_N]: 0 — the watch face, then the screens it opens
// Steps — only in a firmware with a Steps layer (FN_STEPS, written by the editor), always in the editor's page
#if defined(__EMSCRIPTEN__) || (defined(FN_STEPS) && FN_STEPS)
#define HAS_STEPS 1
#else
#define HAS_STEPS 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_STARS) && FN_STARS)  // the same for Stars
#define HAS_STARS 1
#else
#define HAS_STARS 0
#endif
#if defined(__EMSCRIPTEN__) || (defined(FN_PARROT) && FN_PARROT)  // and for the pixel art: Popka, the parrot
#define HAS_PARROT 1
#else
#define HAS_PARROT 0
#endif
#ifndef HAS_PIXELS
#define HAS_PIXELS HAS_PARROT
#endif
// The quick settings panel (a rectangle's shade_rect.h, a watch's — round too — shade_watch.h): in a firmware with it and in
// the board's page
#if defined(__EMSCRIPTEN__) || (defined(FN_SHADE) && FN_SHADE)
#define HAS_SHADE 1
#else
#define HAS_SHADE 0
#endif

#ifdef SCREENS_MADE  // (layers.h of a project with Watch faces: made in layers_alloc())
static FaceScreen *&face_scr = screens;
#else
static FaceScreen *face_scr = screens;  // (the editor's page swaps in its own: engine/studio_api.h)
#endif
static int face_scr_n = SCREEN_N;
static int face_over = -1;  // the screen open over the face now
#define NAV_LEVELS 5        // the gallery and up to 4 screens over it (lib/Halo: NAV_MAX)
static int nav_scr[NAV_LEVELS] = {MAIN_SCREEN, -1, -1, -1, -1};  // the screen on each level (0 — the gallery); -1 — a stub

#ifdef HALO_ROUND
// HaloWatch's place of each kind: the date and the clock are centered on the screen by their middle (the clock — by
// its colon), the pill — by its center
static float face_base_x(const FaceLayer &) {
  return CX;
}
static float face_base_y(const FaceLayer &L) {
  return L.kind == FL_DATE ? FACE_DATE_Y : L.kind == FL_CLOCK ? FACE_TIME_Y : PILL_Y;  // (steps — where the pill is)
}
#else
// A rectangle's place of each kind (variant S2 of web/mockups/rect-screens.html): a status line along the top — the date
// from the left edge, the weather up to the right one — and the clock in the middle
#if defined(HALO_WATCH)  // a rectangular watch (410 × 502, variant C of web/mockups/watch206-look.html): the status line
                        // clear of the glass's round corners, the clock (the passport's 132 px) a little above the middle.
                        // 27 Nov 2026: 60 px in and its middle 46 down — inside the glass's real R114 corners (at 24
                        // and 36, made for the guessed ~64, they hid the date's first letter and the degree sign) and
                        // inside the battery's and the steps' rings, which now follow those corners (~4 px from the
                        // steps' inner line); one place for every screen — the studio takes each kind's place once
#define RH_MARGIN WATCH_SX(60.0f)
#define RH_LINE_Y WATCH_SY(46.0f)
#define RH_CLOCK_Y WATCH_SY(226.0f)
#elif defined(HALO_WATCH_WIDE)  // the watch held wide (502 × 410, 1A of web/mockups/watch206-wide.html): the status line
                               // clear of the glass's corners, the clock (the passport's 168 px) a little above the middle
                               // (62 px in, 44 down: inside the R114 corners and the rings, as held tall; 34 and 40 were
                               // for the guessed ~64)
#define RH_MARGIN 62.0f
#define RH_LINE_Y 44.0f
#define RH_CLOCK_Y 208.0f
#elif defined(HALO_SQUARE)  // a square (480 × 480, variant 1A of web/mockups/square-screens.html): the clock — 150 px, the
                          // passport's — in the middle of the screen
#define RH_MARGIN 16.0f
#define RH_LINE_Y 28.0f
#define RH_CLOCK_Y 242.0f
#elif defined(HALO_COMPACT)  // a small rectangle (320 × 480 either way up): the same picture, by its own size
#define RH_MARGIN 14.0f
#define RH_LINE_Y 28.0f
#define RH_CLOCK_Y (HALO_H * 0.47f)
#elif defined(HALO_P4_TALL)  // the 7″ board held tall (600 × 1024): the status line as wide, the clock a little above the middle
#define RH_MARGIN 36.0f
#define RH_LINE_Y 47.0f
#define RH_CLOCK_Y 440.0f
#else
#define RH_MARGIN 36.0f
#define RH_LINE_Y 47.0f   // the middle of the status line
#define RH_CLOCK_Y 282.0f
#endif
static float face_base_x(const FaceLayer &L) {
  return L.kind == FL_DATE ? RH_MARGIN : L.kind == FL_WEATHER ? W - RH_MARGIN : CX;
}
static float face_base_y(const FaceLayer &L) {
  return L.kind == FL_CLOCK ? RH_CLOCK_Y : RH_LINE_Y;
}
#endif

static HaloSpring fc_icon_t;  // icon change: 0 -> 1
static HaloSpringK K_ICON;
static int fc_kind = -1, fc_kind_old = -1;  // the weather icon now and the one leaving (-1 — none)
static char fc_temp[8], fc_time[8] = "--:--", fc_date[20];
static int fc_min = -1, fc_hour = -1, fc_yday = -1;
static bool fc_h24 = CLOCK_24H;  // the clock: 24 hours ("13:05") or 12 ("01:05", as HaloWatch) — the editor's Time
static inline int fc_shown_hour(int h) {
  return fc_h24 ? h : h % 12 ? h % 12 : 12;
}
static int32_t fc_offset;       // shift of the clock, s (the demo, tick, day)
static uint32_t fc_demo_until;  // the demo's clock goes back to real time then
static bool fc_check;
static bool fc_still;  // Always On (power.h): the clock and the date change without rolling — asleep there is no time
// The layers' animations (the stars, the pixel art) stand still: from the moment the watch starts going into Always On
// until the moment it starts coming back — in step with the move's start both ways (power.h sets it every frame)
static bool fc_calm;
// Always On's own check (the developer's text, wxble.h): minutes that turned while the face stood still, and how many of
// them the Watch faces parts read (wface.h wf_read) — equal when every minute reached the screen (10 Dec 2026)
static uint32_t fc_aod_turned, fc_aod_shown;
// A float's own bits — for a view's hash: the layers drawn of their own records (agent.h, morph.h, flow.h, shift.h) draw
// everything again when it changes, so the least change must count. At 1/64 (before 29 Nov 2026) Always On's 5 % zoom
// was 3–4 steps: the dots stood still between them, then jumped — "it zooms, freezes, then snaps"
static inline uint32_t fc_fbits(float f) {
  uint32_t u;
  memcpy(&u, &f, sizeof u);
  return u;
}
static volatile int fc_cmd_wx = -1;
static volatile bool fc_cmd_demo;
static volatile int32_t fc_cmd_shift;

static float pill_width(const FaceRun &R) {
  return R.pen + halo_roll_width(R.roll) + R.pad_r;
}
#if HAS_STEPS
static uint32_t fc_steps;             // today's (steps.h)
static char fc_steps_s[16] = "0";     // as shown: 6,233
static float steps_width(const FaceLayer &L, const FaceRun &R) {
  return (PILL_H + ST_GAP + ST_PAD) * L.k + halo_roll_width(R.roll);
}
static uint32_t st_mix(uint32_t a, uint32_t b, float t) {  // color a toward b by t (the ring's track: the pill's, a hint of
  uint32_t out = 0;                                         // the ring's)
  for (int s = 0; s < 24; s += 8) {
    const float ca = (a >> s) & 255, cb = (b >> s) & 255;
    out |= (uint32_t)lroundf(ca + (cb - ca) * t) << s;
  }
  return out;
}
#endif

static void box_add(float *box, const HaloItem &it) {
  if (!it.shown) return;
  if (box[2] < box[0]) return (void)memcpy(box, it.b, sizeof(it.b));
  box[0] = fminf(box[0], it.b[0]), box[1] = fminf(box[1], it.b[1]);
  box[2] = fmaxf(box[2], it.b[2]), box[3] = fmaxf(box[3], it.b[3]);
}

static int screen_pages(const FaceScreen &S);  // (how many pages it swipes through: the dots)
#include "gallery.h"   // the gallery's layers
#include "wxscreen.h"  // the Weather screen's layers
#include "apphead.h"  // every app's top line on the watch held wide: the name at the left, the time at the right
#include "settings.h"  // Display and Battery (HaloWatch's Settings sections)
#if !HAS_RADIO  // (the Radio's main screen's parts: radio.h, in a firmware with the Radio)
static inline void rd_part_free(FaceRun &) {}
#endif
#include "device.h"    // About (live cards and their screens) and Power
#include "stepscreen.h"  // the Steps screen
#include "widgets.h"     // the face's widgets
#if HAS_WXW
#include "wxwidgets.h"   // the weather widgets
#endif
#if HAS_SCLOCK
#include "sclock.h"      // the clocks of sixteen looks
#endif
#if HAS_AGENT
static bool face_over_others(const FaceScreen &S, int i);  // (below: does a layer sit over others)
#include "agent.h"       // the agent's moods
#endif
#if HAS_PRESENCE
#include "presence.h"    // who is home
#endif
#if HAS_GPSMAP
#include "gpsmap.h"      // GPS map
#endif
#if HAS_WFACE
#include "wface.h"       // watch face parts
#endif
#if HAS_MORPH
#include "morph.h"       // Dot morph
#endif
#if HAS_TALK
#include "talk.h"        // Agent: ask on the face
#endif
#if HAS_FLOW
#include "flow.h"        // Dot flow
#endif
#if HAS_SHIFT
#include "shift.h"       // Liquid / Focus
#endif
#if HAS_PIECES
#include "piece.h"     // the pieces of development/<name>/
#endif
#include "stars.h"     // the starry background
#include "pixelart.h"  // pixel art
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
#include "gallery_value.h"  // a gallery card's number in the looks of the rectangular watch (gallery_wide.h)
#endif
#if HAS_FACEPICK  // (it builds, lays out and draws whole screens: a picked face, the cards' pictures)
static void face_layer_build(const FaceScreen &S, int i);
static void face_layer_clear(FaceRun &R);
static bool face_layer_rebuild(const FaceLayer &was, const FaceLayer &L);
static void screen_layout(int s, const HaloView &v);
static void screen_draw(int s);
#include "facepick.h"    // Watch faces
#endif
#if HAS_SHADE  // (shade_rect.h or shade_watch.h, at the end of this file)
static int shade_index(const FaceScreen &S);
static HaloView shade_under(int s, const FaceScreen &S, const HaloView &v);
static void shade_layout(int s, const FaceScreen &S, int i, const HaloView &v);
static float shade_top_fade(int s, const FaceScreen &S, int i);
static void shade_draw();
static bool shade_cut_under();
static void shade_layer_build();
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
static bool shade_hides(int s, const FaceScreen &S, const HaloView &v);
#endif
#endif

// Every roll of this kind on every screen gets the text s
static void face_set_all(uint8_t kind, const char *s, bool animate) {
  for (int k = 0; k < face_scr_n; k++)
    for (int i = 0; i < face_scr[k].n; i++)
      if (face_scr[k].layers[i].kind == kind) halo_roll_set(face_scr[k].run[i].roll, s, animate);
}

// The weather on every pill (the first city's now) and on every page — after new weather came (wxfetch.h, the editor),
// or a demo day; what changed rolls
static void face_weather_show(bool animate = true) {
  const WxDay d = wx_day(0);
  if (d.kind != fc_kind && animate) {
    fc_kind_old = fc_kind;
    halo_spring_set(fc_icon_t, 0);
    fc_icon_t.target = 1;
  }
  fc_kind = d.kind;
  wx_deg(fc_temp, sizeof(fc_temp), d.now);
  face_set_all(FL_WEATHER, fc_temp, animate);
#ifndef HALO_ROUND
  for (int k = 0; k < face_scr_n; k++)  // (the gallery's live card)
    for (int i = 0; i < face_scr[k].n; i++)
      if (face_scr[k].run[i].txt && face_scr[k].layers[i].kind == FL_CARD) halo_roll_set(face_scr[k].run[i].roll, fc_temp, animate);
#endif
  wx_fill(animate);  // page 0 of the Weather screen: the same weather (its temperature rolls too)
}
// A fictional day of HaloWatch's (wx N, demo); -1 — the real weather again
static void face_weather(int i, bool animate = true) {
  wx_demo = i < 0 ? -1 : (i % WX_DEMO_N + WX_DEMO_N) % WX_DEMO_N;
  face_weather_show(animate);
}

// Demo (the command demo): the clock jumps 20..320 days and some minutes ahead, picked so that every digit of the time, the weekday, the
// month and the day's last digit change — the whole face rolls at once; and the next weather. 10 s later — real time
static void face_demo() {
  face_weather(wx_demo + 1);
  if (!halo_clock_valid()) return;
  const time_t real = time(nullptr), shown = real + fc_offset;
  struct tm a, b;
  localtime_r(&shown, &a);
  const int ah = fc_shown_hour(a.tm_hour);
  for (int k = 0; k < 100; k++) {
    const int32_t off = (int32_t)(20 + esp_random() % 300) * 86400 + (int32_t)(esp_random() % 1440) * 60;
    const time_t t = real + off;
    localtime_r(&t, &b);
    const int bh = fc_shown_hour(b.tm_hour);
    if (bh / 10 != ah / 10 && bh % 10 != ah % 10 && b.tm_min / 10 != a.tm_min / 10 && b.tm_min % 10 != a.tm_min % 10 &&
        b.tm_wday != a.tm_wday && b.tm_mon != a.tm_mon && b.tm_mday % 10 != a.tm_mday % 10) {
      fc_offset = off;
      break;
    }
  }
  fc_demo_until = halo_ms() + 10000, fc_check = true;
}

// A layer from scratch (at start; in the editor — after a change of its font, spacing or size): the letters it shows
// now, in place, without rolling
// HaloWatch's sections and the games: one of a kind, a screen of its own (settings.h, games.h)
static inline bool fl_section(uint8_t k) {
  return k == FL_DISPLAY || k == FL_BATTERY || k == FL_MUSIC || k == FL_RECORDER || (k >= FL_SNKDOTS && k <= FL_SNKISO)
#ifndef HALO_ROUND
         || k == FL_VIDEO || k == FL_RADIO  // (a rectangle's: the Radio is one screen of one layer, radio_rect.h)
#else
         || k == FL_RADIO || k == FL_RBROWSE || k == FL_RFOLDER || k == FL_RVOLUME  // (the round board's only)
#endif
#if HAS_POMODORO  // (pomodoro.h: in a firmware without it the board's code stays as it was)
         || k == FL_POMODORO
#endif
#if HAS_VACUUM
         || k == FL_VACUUM
#endif
#if HAS_PHONE
         || k == FL_PHONE
#endif
#if HAS_TIMER
         || k == FL_TIMER
#endif
#if HAS_WLINK
         || k == FL_WLINK
#endif
#if HAS_AODSET
         || k == FL_AODSET
#endif
#if HAS_THEMESET
         || k == FL_THEMESET
#endif
#if HAS_UPDSET
         || k == FL_UPDSET
#endif
#if HAS_RACE
         || k == FL_RACE
#endif
      ;
}
static void face_layer_clear(FaceRun &R) {
  dv_run_free(R);  // (the first: its R.g lies inside its own block — wx_layer_free gave the block away by it, and here it was
                   // read and freed again: a broken heap, found by the memory check of 20 Dec 2026)
  wx_layer_free(R);
#if HAS_STARS
  stars_layer_free(R);
#endif
  free(R.txt);
  rd_part_free(R);
#if HAS_SCLOCK
  sc_layer_free(R);
#endif
#if HAS_WXW
  ww_free(R);
#endif
#if HAS_AGENT
  ag_layer_free(R);
#endif
#if HAS_PRESENCE
  pr_layer_free(R);
#endif
#if HAS_GPSMAP
  gm_layer_free(R);
#endif
#if HAS_WFACE
  wf_layer_free(R);
#endif
#if HAS_MORPH
  mo_layer_free(R);
#endif
#if HAS_FLOW
  fw_layer_free(R);
#endif
#if HAS_SHIFT
  sf_layer_free(R);
#endif
#if HAS_PIECES
  pc_layer_free(R);
#endif
  // Afresh in its own place: no copy on the stack (it is ~4.8 KB; Live rebuilds a layer in the frame task — 6 KB)
#ifdef HALO_NO_PSRAM
  HaloRoll &roll = R.roll;
  roll.~HaloRoll(), R.~FaceRun();
  new (&roll) HaloRoll();
  new (&R) FaceRun{roll};
#else
  R.~FaceRun();
  new (&R) FaceRun();
#endif
  R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
  R.ax = R.ay = NAN;  // not drawn yet
}
static void face_layer_build(const FaceScreen &S, int i) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  face_layer_clear(R);
#if HAS_SHADE
  if (L.kind == FL_SHADE) return;  // (its items: shade_rect.h, one panel)
#endif
  if (fl_gallery(L.kind)) return gal_layer_build(S, i);
  if (fl_wx(L.kind)) return wx_layer_build(S, i);
  if (fl_section(L.kind)) return;  // (settings.h: one of a kind)
  if (fl_rpart(L.kind)) {
#if HAS_RADIO
    radio_part_build(S, i);
#endif
    return;
  }
  if (fl_dev(L.kind)) return dv_run_make(R);
#if HAS_STEPSCR
  if (fl_steps(L.kind)) return ss_layer_build(S, i);
#endif
  if (fl_widget(L.kind)) return wg_layer_build(S, i);
#if HAS_SCLOCK
  if (L.kind == FL_SCLOCK) return sc_layer_build(S, i);
#endif
#if HAS_WXW
  if (fl_wxw(L.kind)) return ww_layer_build(S, i);
#endif
#if HAS_AGENT
  if (L.kind == FL_AGENT) return ag_layer_build(S, i);
#endif
#if HAS_PRESENCE
  if (L.kind == FL_PRESENCE) return pr_layer_build(S, i);
#endif
#if HAS_GPSMAP
  if (L.kind == FL_GPSMAP) return gm_layer_build(S, i);
#endif
#if HAS_WFACE
  if (L.kind == FL_WFACE) return wf_layer_build(S, i);
#endif
#if HAS_FACEPICK
  if (L.kind == FL_FACEPICK) return fp_layer_build(S, i);
#endif
#if HAS_MORPH
  if (L.kind == FL_MORPH) return mo_layer_build(S, i);
#endif
#if HAS_FLOW
  if (L.kind == FL_FLOW) return fw_layer_build(S, i);
#endif
#if HAS_TALK
  if (L.kind == FL_TALK) return tk_layer_build(S, i);
#endif
#if HAS_SHIFT
  if (L.kind == FL_SHIFT) return sf_layer_build(S, i);
#endif
#if HAS_PIECES
  if (L.kind == FL_PIECE) return pc_layer_build(S, i);
#endif
#if HAS_FLOW
  if (L.kind == FL_FPART) return;  // (Dot flow's part: the flow layer builds it, flow.h)
#endif
#if HAS_VACUUM
  if (L.kind == FL_VPART) return;  // (Vacuum's part: Vacuum draws it, vacuum.h)
#endif
#if HAS_TIMER
  if (L.kind == FL_TPART) return;  // (Timer's part: Timer draws it, timer.h)
#endif
#if HAS_TALK
  if (L.kind == FL_KPART) return;  // (the Agent's part: the Agent draws it, talk.h)
#endif
#if HAS_GPSMAP
  if (L.kind == FL_MPART || L.kind == FL_MAPPICK) return;  // (the map's part: the map draws it, gpsmap.h; its picker: mappick.h)
#endif
#if HAS_STARS
  if (L.kind == FL_STARS) return stars_layer_build(S, i);
#endif
  if (!L.font) return;
#if HAS_STEPS
  if (L.kind == FL_STEPS) {  // the number rolls inside the pill, as the temperature; the shoe by its middle
    R.roll.rise = 15 * FACE_SCALE * L.k;
    halo_roll_init(R.roll, *L.font, "0123456789", 0, L.spacing);
    halo_roll_set(R.roll, fc_steps_s, false);
    R.mid = L.font2 ? halo_text_mid(*L.font2, ST_ICON) : 0;
    return;
  }
#endif
  if (L.kind == FL_CLOCK) {
    R.roll.tabular = true;  // a cell per digit: nothing shifts when digits change, the colon is right at the center
    halo_roll_init(R.roll, *L.font, "0123456789", 1, L.spacing);
    halo_roll_set(R.roll, fc_time, false);
  } else if (L.kind == FL_DATE) {
#ifdef HALO_ROUND
    halo_roll_init(R.roll, *L.font, "HOT0123", 1, L.spacing);
#else
    halo_roll_init(R.roll, *L.font, "HOT0123", 0, L.spacing);  // (from the left edge of the status line)
#endif
    if (*fc_date) halo_roll_set(R.roll, fc_date, false);
  } else {
    R.roll.rise = 15 * FACE_SCALE * L.k;  // the temperature rolls inside the pill (its letters are drawn with the pill's colors)
    halo_roll_init(R.roll, *L.font, "0123456789", 0, L.spacing);
    halo_roll_set(R.roll, fc_temp, false);
    // The pill is laid out by the pen of the text (the mockup gives the ink edge of "1")
    const HaloMask *one = halo_glyph(*L.font, '1');
    R.pen = PILL_INK * L.k - (one ? one->ox : 0);
    R.pad_r = PILL_W * L.k - R.pen - halo_text_width(*L.font, "19°", L.spacing);
  }
}

// A layer whose numbers changed in place (the editor's page: engine/studio_api.h; the board: live.h) — built again when
// the change needs it: another kind or font, its size k, the spacing, p (a radius, the stars' count), a curved line's
// angle; moving it, its colors and the rest are laid out by the next frame as they are
static bool face_layer_rebuild(const FaceLayer &was, const FaceLayer &L) {
#if HAS_SCLOCK
  if (L.kind == FL_SCLOCK && (was.p2 != L.p2 || was.font3 != L.font3 || was.font4 != L.font4)) return true;
#endif
#if HAS_AGENT
  if (L.kind == FL_AGENT && (was.p2 != L.p2 || was.p3 != L.p3)) return true;  // (another look or mood: from its start)
#endif
#if HAS_PRESENCE
  if (L.kind == FL_PRESENCE && was.p2 != L.p2) return true;  // (another look)
#endif
#if HAS_WFACE
  if (L.kind == FL_WFACE && was.p2 != L.p2) return true;  // (another part)
#endif
#if HAS_MORPH
  // (Dot morph takes its numbers as they come — a picture, a size, a palette: its dots fly, nothing built again; only
  // its fonts)
  if (L.kind == FL_MORPH) return was.kind != L.kind || was.font != L.font || was.font2 != L.font2 || was.font3 != L.font3;
#endif
#if HAS_FLOW
  // (Dot flow takes its numbers as they come — a face, a flight, a button of the panel: its dots fly; only its fonts)
  if (L.kind == FL_FLOW)
    return was.kind != L.kind || was.font != L.font || was.font2 != L.font2 || was.font3 != L.font3 || was.font4 != L.font4;
#endif
#if HAS_SHIFT
  // (Liquid / Focus take their numbers as they come — the look, the tempo, "bring back": only their fonts build again)
  if (L.kind == FL_SHIFT) return was.kind != L.kind || was.font != L.font || was.font2 != L.font2 || was.font3 != L.font3;
#endif
#if HAS_FLOW
  if (L.kind == FL_FPART) return was.kind != L.kind;  // (moved, sized: its Dot flow rebuilds the face — flow.h)
#endif
#if HAS_VACUUM
  if (L.kind == FL_VPART) return was.kind != L.kind;  // (Vacuum reads it every frame, vacuum.h)
#endif
#if HAS_TIMER
  if (L.kind == FL_TPART) return was.kind != L.kind;  // (Timer reads it every frame, timer.h)
#endif
#if HAS_TALK
  if (L.kind == FL_KPART) return was.kind != L.kind;  // (the Agent reads it every frame, talk.h)
#endif
#if HAS_GPSMAP
  if (L.kind == FL_MPART || L.kind == FL_MAPPICK) return was.kind != L.kind;
#endif
#if HAS_FACEPICK
  if (L.kind == FL_FACEPICK) return was.kind != L.kind;
#endif
#if HAS_PIECES
  if (L.kind == FL_PIECE) return was.kind != L.kind;  // (a piece reads its numbers every frame; another one — studio_set)
#endif
  return was.kind != L.kind || was.font != L.font || was.font2 != L.font2 || was.spacing != L.spacing ||
         was.k != L.k || was.p != L.p || (L.kind == FL_CURVE && was.p3 != L.p3);
}

#ifdef HALO_ONE_BUTTON
static volatile int onebtn_scr_req = -1;
static volatile bool onebtn_next_req, onebtn_act_req;
static void onebtn_tick();
#endif

static void face_build() {
  K_ICON = halo_spring(0.5f, 0.7f);  // the icon pops with a visible overshoot
  K_PAGER = halo_spring(HALO_M3_PAGER);
  face_weather(-1, false);
  halo_spring_set(fc_icon_t, 1);
  settings_build();
  ss_build();
#if HAS_SHADE
  shade_layer_build();
#endif
  for (int k = 0; k < face_scr_n; k++)
    for (int i = 0; i < face_scr[k].n; i++) face_layer_build(face_scr[k], i);
  gal_build();
#if HAS_STARS
  stars_commands();
#endif
#if HAS_GPSMAP
  halo_command("gmap", gm::command);  // gmap zoom <z> | speed <v> | pause | go | home | raw | smooth | stat (gpsmap.h)
#endif
#if HAS_PRESENCE
  halo_command("who", pr_command);  // who <1|2> <bed|kitchen|living|away> · who demo on|off · who stat (presence.h)
#endif
#if HAS_AGENT
  halo_command("agent", ag_command);  // agent next | all | <0..11> | <name> — every agent's mood (agent.h)
#endif
#if HAS_MORPH
  halo_command("morph", mo_command);  // morph orb|clock|…|next, say <text>, swirl|…, stat — every Dot morph (morph.h)
#endif
#if HAS_TALK
  halo_command("talk", tk_command);  // talk hold | up | tap | stat — the Agent on the face (talk.h)
#endif
#if HAS_FLOW
  halo_command("flow", fw_command);  // flow face N|down|up|left|right|tap|hold|refill|stat — every Dot flow (flow.h)
#endif
#if HAS_SHIFT
  halo_command("shift", sf_command);  // shift liquid|focus|down|up|left|right|tap|hold|refill|stat (shift.h)
#endif
#if HAS_PIECES
  halo_command("piece", pc_command);  // piece <its name> <words> — to that piece (piece.h: command())
#endif
#if HAS_FACEPICK
  halo_command("faces", fp_command);  // faces — the deck: what is in it, the pictures; faces N — face N on (facepick.h)
#endif
#if HAS_WFACE && defined(__EMSCRIPTEN__)
  halo_command("wface", wf_command);  // wface 40 — the page's battery at 40 %, wface -40 — charging (wface.h)
#endif
  halo_command("wx", [](const char *a) { fc_cmd_wx = *a ? atoi(a) : -2; });  // wx N — a demo day; wx — the real weather
  halo_command("demo", [](const char *) { fc_cmd_demo = true; });
  halo_command("tick", [](const char *a) { fc_cmd_shift = 60 * (*a ? atoi(a) : 1); });
  halo_command("day", [](const char *) { fc_cmd_shift = 86400; });
#ifdef HALO_ONE_BUTTON
  halo_command("screen", [](const char *a) {
    int n = -1;
    if (sscanf(a, "%d", &n) == 1 && n >= 0) onebtn_scr_req = n;
  });
  halo_command("next", [](const char *) { onebtn_next_req = true; });
  halo_command("action", [](const char *) { onebtn_act_req = true; });
#endif
}

// Every frame, whatever is on screen: the clock and the date, the rolls and the icon spring
static void face_tick(float dt) {
  static uint32_t checked;
#if HAS_MORPH
  if (face_scr_n > 0) mo_face_input(face_scr[0]);  // (Dot watch face: its swipes before Halo's navigation takes them)
#endif
#if HAS_FLOW
  if (face_scr_n > 0) fw_input(face_scr[0]);  // (Dot flow: its swipes and taps, before Halo's navigation)
#endif
#if HAS_SHIFT
  if (face_scr_n > 0) sf_input(face_scr[0]);  // (Liquid / Focus: the same)
#endif
#if HAS_TALK
  tk_tick(dt);  // (Agent: a finger held on the face — before Halo's navigation takes it)
#endif
#if HAS_PIECES
  pc_tick();  // (a drag on a piece that takes one — the same)
#endif
  if (fc_cmd_wx != -1) face_weather(fc_cmd_wx < 0 ? -1 : fc_cmd_wx), fc_cmd_wx = -1;
  if (fc_cmd_demo) face_demo(), fc_cmd_demo = false;
  bool now_check = halo_ms() - checked >= 250 || fc_check;
  fc_check = false;
  if (fc_cmd_shift) fc_offset += fc_cmd_shift, fc_cmd_shift = 0, now_check = true;
  if (fc_demo_until && (int32_t)(halo_ms() - fc_demo_until) > 0) fc_offset = 0, fc_demo_until = 0, now_check = true;
  if (now_check && halo_clock_valid()) {
    checked = halo_ms();
    const time_t now = time(nullptr) + fc_offset;
    struct tm t;
    localtime_r(&now, &t);
    if (t.tm_min != fc_min || t.tm_hour != fc_hour) {
      if (fc_still && fc_min >= 0) fc_aod_turned++;  // (not the first look on the way into Always On: face_still)
      fc_min = t.tm_min, fc_hour = t.tm_hour;
      snprintf(fc_time, sizeof(fc_time), "%02d:%02d", fc_shown_hour(fc_hour), fc_min);
      face_set_all(FL_CLOCK, fc_time, !fc_still);
    }
    if (t.tm_yday != fc_yday) {  // "THU, 29 OCT" — the mockup's format
      fc_yday = t.tm_yday;
      if (lang_ru(FL_DATE))  // («ПТ, 28 АВГ»: a Russian date is day first — lang.h)
        snprintf(fc_date, sizeof(fc_date), "%s, %d %s", RU_WD2[t.tm_wday], t.tm_mday, RU_MON3[t.tm_mon]);
      else
#ifdef HALO_ROUND
      snprintf(fc_date, sizeof(fc_date), "%s, %d %s", WEEKDAY[t.tm_wday], t.tm_mday, MONTH[t.tm_mon]);
#else
      snprintf(fc_date, sizeof(fc_date), "%s, %s %d", WEEKDAY[t.tm_wday], MONTH[t.tm_mon], t.tm_mday);
#endif
      face_set_all(FL_DATE, fc_date, !fc_still);
    }
  }
  // The rolling digits of every screen — while any rolls (standing still, only to be looked at, they took 0.3 ms of every
  // frame on the 2.06: hundreds of layers in the PSRAM); a look four times a second all the same
  static bool rolls = true;
  static uint32_t sets;
  if (rolls || sets != halo_roll_sets || now_check) {
    rolls = false, sets = halo_roll_sets;
    for (int k = 0; k < face_scr_n; k++)
      for (int i = 0; i < face_scr[k].n; i++) rolls |= halo_roll_update(face_scr[k].run[i].roll, dt);
  }
  wx_tick(dt);
  wg_tick();
#if HAS_SCLOCK
  sc_tick(dt);
#endif
  halo_spring_run(fc_icon_t, K_ICON, dt);
  if (fc_icon_t.x == 1 && fc_icon_t.v == 0) fc_kind_old = -1;
}

// Always On (power.h): on — the clock and the date as they are now, at once (a roll still playing would freeze in
// sleep half-way) and from then on without rolling; off — rolling again (HaloWatch's face_still)
static void face_still(bool on) {
  fc_still = on;
  if (on) fc_min = fc_hour = fc_yday = -1, fc_check = true;
}

// Was anything drawn in the last frame under layer i (by the layers below it)?
static bool face_over_others(const FaceScreen &S, int i) {
  const float *a = S.run[i].box;
  if (a[2] < a[0]) return false;
  for (int j = 0; j < i; j++) {
    const float *b = S.run[j].box;
    if (b[2] >= b[0] && a[0] < b[2] && b[0] < a[2] && a[1] < b[3] && b[1] < a[3]) return true;
  }
  return false;
}

// Screen s through the view v (a = 0 — hidden): every layer, bottom to top; the Weather screen's parts — on every page
// of the screen's pager
#if HAS_SHADE
static void screen_layout(int s, const HaloView &v_in) {
#else
static void screen_layout(int s, const HaloView &v) {
#endif
  if (s < 0 || s >= face_scr_n) return;
#if HAS_FACEPICK
  FaceScreen &S = fp_shot ? *fp_shot : face_scr[s];  // (a face laid out for its card's picture: facepick.h)
#else
  FaceScreen &S = face_scr[s];
#endif
#if HAS_TALK
  if (s == 0 && tk_away()) tk_layout(S, -1, 1, HaloView());  // (the Agent on a screen of its own: over the home all the same)
#endif
#if HAS_SHADE
  const HaloView v = shade_under(s, S, v_in);  // (the rest under the panel: dimmed)
  const HaloView &v_all = v;
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
  // The watch's panel all the way out and still covers the whole screen: the face under it stays as it was laid out
  // (its minute's digits, an orb, the stars changed under it — redrawn rows of the panel nobody saw; 26 Nov 2026)
  if (shade_hides(s, S, v_in)) return shade_layout(s, S, shade_index(S), v_in);
#endif
#endif
  if (!S.n) {  // empty (not the face): its name in the middle, as the stub of a card without a link
    if (s == 0 || !S.name) return;
    if (!S.name_ok) S.name_mid = halo_text_mid(gl_title, gl_str(S.name)), S.name_ok = true;
    gl_text_mid(S.name_it, gl_title, gl_str(S.name), S.name_mid, CX, CY, 1, GL_TEXT, 1, &halo_black);
    S.name_it.on_black = true;
    halo_view_commit(S.name_it, v);
    return;
  }
  const float t = fc_icon_t.x;
  WxPageView pages[WX_MAX];
  for (int p = 0; p < wx_pages; p++) pages[p] = wx_page(S.pager.x, p, v);
  const int shown = wx_pages > 1 ? (int)lroundf(halo_clamp01(S.pager.x / (wx_pages - 1)) * (wx_pages - 1)) : 0;
  if (S.gal && S.gal->list.moving && v.a > 0 && v.s >= 0.999f) halo_subpixel = true;  // the list moves: letters by a
                                                                                       // fraction of a pixel, or they shake
  for (int i = 0; i < S.n; i++) {
    const FaceLayer &L = S.layers[i];
    FaceRun &R = S.run[i];
#if HAS_SHADE
    HaloView v = v_all;  // (the strip: the status line under it goes first)
    v.a *= shade_top_fade(s, S, i);
#endif
    if (fl_gallery(L.kind)) {
      gal_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#if HAS_SHADE
    if (L.kind == FL_SHADE) continue;  // (last, over everything: below)
#endif
    if (fl_section(L.kind)) {
#ifndef HALO_ROUND
      if (L.kind == FL_DISPLAY) dp_link = &L;
#endif
#if HAS_VACUUM
      if (L.kind == FL_VACUUM) vc_layer = &L, vc_scr = &S;  // (its look: p2 — Live changes it in place; its parts)
#endif
      if (!L.hidden) settings_layout(R, L.kind, v);
      continue;
    }
    if (fl_rpart(L.kind)) {
#if HAS_RADIO
      radio_part_layout(S, i, L.hidden ? 0 : 1, v);
#endif
      continue;
    }
#if HAS_FLOW
    if (L.kind == FL_FPART) continue;  // (Dot flow's part: its box — the flow layer's, flow.h)
#endif
#if HAS_VACUUM
    if (L.kind == FL_VPART) continue;  // (Vacuum's part: its box — Vacuum's, vacuum.h)
#endif
#if HAS_TIMER
    if (L.kind == FL_TPART) continue;  // (Timer's part: its box — Timer's, timer.h)
#endif
#if HAS_TALK
    if (L.kind == FL_KPART) continue;  // (the Agent's part: its box — the Agent's, talk.h)
#endif
#if HAS_GPSMAP
    if (L.kind == FL_MPART) continue;  // (the map's part: its box — the map's, gpsmap.h)
#endif
    if (fl_dev(L.kind)) {
      if (!L.hidden) dv_layout(S, i, v);
      continue;
    }
    if (fl_steps(L.kind)) {
#if HAS_STEPSCR
      ss_layout(S, i, L.hidden ? 0 : 1, v);
#endif
      continue;
    }
    if (fl_widget(L.kind)) {
      wg_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#if HAS_SCLOCK
    if (L.kind == FL_SCLOCK) {
      sc_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_WXW
    if (fl_wxw(L.kind)) {
      ww_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_AGENT
    if (L.kind == FL_AGENT) {
      ag_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_PRESENCE
    if (L.kind == FL_PRESENCE) {
      pr_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_GPSMAP
    if (L.kind == FL_GPSMAP) {
      gm_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#if HAS_MAPPICK
    if (L.kind == FL_MAPPICK) {
      mp_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#endif
#if HAS_FACEPICK
    if (L.kind == FL_FACEPICK) {
      fp_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_WFACE
    if (L.kind == FL_WFACE) {
      wf_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_MORPH
    if (L.kind == FL_MORPH) {
      mo_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_FLOW
    if (L.kind == FL_FLOW) {
      fw_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_TALK
    if (L.kind == FL_TALK) {
      if (!L.hidden) tk_layout(S, i, 1, v);
      continue;
    }
#endif
#if HAS_SHIFT
    if (L.kind == FL_SHIFT) {
      sf_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_PIECES
    if (L.kind == FL_PIECE) {
      pc_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
#if HAS_STARS
    if (L.kind == FL_STARS) {
      stars_layout(S, i, L.hidden ? 0 : 1, v);
      continue;
    }
#endif
    if (fl_pixels(L.kind)) {
#if HAS_PIXELS
      pixel_layout(S, i, L.hidden ? 0 : 1, v);
#endif
      continue;
    }
    if (fl_wx(L.kind)) {
      const float a = L.hidden || (!L.font && L.kind != FL_WXICON && L.kind != FL_DOTS) ? 0 : 1;
      if (fl_paged(L.kind)) {
        for (int p = 0; p < wx_pages; p++) wx_layout_page(S, i, p, pages[p], a, v);
        if (R.pg) wx_place(S, i, shown, R.box, R.ax, R.ay);
      } else {
        wx_layout_static(S, i, a, v);
        R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
        box_add(R.box, R.pill);
        if (R.pg) for (const HaloItem &it : R.pg[0].it) box_add(R.box, it);
      }
      continue;
    }
    const float x = face_base_x(L) + L.dx, y = face_base_y(L) + L.dy, a = L.hidden || !L.font ? 0 : 1;
    R.ax = x, R.ay = y;
    // On HaloWatch nothing overlaps: text is drawn as if on black. Over another layer — blended with it
    const bool over = face_over_others(S, i);
#if HAS_STEPS
    if (L.kind == FL_STEPS) {
      // The pill as wide as its number right now; at its left end the ring to the goal (L.p steps) round the shoe.
      // Without the pill (p2): the ring and the number alone, in the same places — on black (or blended over a layer)
      const bool bare = L.p2 > 0.5f;
      const float k = L.k, w = steps_width(L, R), left = x - w / 2, rx = left + PILL_H * k / 2;
      HaloItem &p = R.pill, &ring = R.icon_out;
      const HaloItem *on = bare ? (over ? nullptr : &halo_black) : &R.pill;
      p.kind = HI_RRECT, p.x = x, p.y = y, p.w = w, p.h = PILL_H * k, p.r = PILL_H * k / 2;
      p.color = L.color, p.on_black = !over, p.scale = 1, p.alpha = bare ? 0 : a;
      halo_view_commit(p, v);
      ring.kind = HI_RING, ring.x = rx, ring.y = y, ring.r = ST_RING_R * k, ring.w = ST_RING_W * k, ring.scale = 1;
      ring.v = halo_clamp01(fc_steps / fmaxf(1, L.p)), ring.color = L.color3;
      ring.color2 = st_mix(L.color3, bare ? 0x000000 : L.color, 0.72f);  // the track: the ring's color toward what is under
      ring.alpha = a, ring.on_black = false, ring.on = nullptr;
      halo_view_commit(ring, v);
      if (L.font2) gl_text_mid(R.icon_in, *L.font2, ST_ICON, R.mid, rx, y, 1, L.color3, a, on);
      else R.icon_in.alpha = 0;
      halo_view_commit(R.icon_in, v);
      halo_roll_layout(R.roll, left + (PILL_H + ST_GAP) * k, y + (PILL_TEMP_Y - PILL_Y) * k, L.color2, a, on, v);
    } else
#endif
    if (L.kind != FL_WEATHER) {
      halo_roll_layout(R.roll, x, y, L.color, a, over ? nullptr : &halo_black, v);
    } else {
      // The pill: as wide as its text right now (it follows the temperature's width spring)
#ifdef HALO_ROUND
      const float k = L.k, w = pill_width(R), left = x - w / 2;
      HaloItem &p = R.pill;
      p.kind = HI_RRECT, p.x = x, p.y = y, p.w = w, p.h = PILL_H * k, p.r = PILL_H * k / 2;
      p.color = L.color, p.on_black = !over, p.scale = 1, p.alpha = a;
#else
      // (its right end at x; without the pill — p2 — the text's right end there)
      const bool bare = L.p2 > 0.5f;
      const float k = L.k, w = bare ? R.pen + halo_roll_width(R.roll) : pill_width(R), left = x - w;
      HaloItem &p = R.pill;
      p.kind = HI_RRECT, p.x = left + w / 2, p.y = y, p.w = w, p.h = PILL_H * k, p.r = PILL_H * k / 2;
      p.color = L.color, p.on_black = !over, p.scale = 1, p.alpha = bare ? 0 : a;
#endif
      halo_view_commit(p, v);
      // The icon: the new one grows from 0.5 with an overshoot and rises a little, the old one shrinks, rises and fades
      // out quickly (gone by a third of the way: two half-transparent icons on top of each other look muddy)
      const float ix = left + PILL_ICON * k, iy = y + (PILL_ICON_Y - PILL_Y) * k;
      HaloItem &in = R.icon_in, &out = R.icon_out;
      in.kind = out.kind = HI_IMAGE, in.on_black = out.on_black = false;
      in.image = L.icons && fc_kind >= 0 ? L.icons[fc_kind] : nullptr;
      in.x = ix, in.y = iy + (1 - t) * FACE_ICON_RISE * k, in.scale = 0.5f + 0.5f * t;
      in.alpha = in.image ? a * halo_clamp01((t - 0.12f) * 1.8f) : 0;
      out.image = L.icons && fc_kind_old >= 0 ? L.icons[fc_kind_old] : nullptr;
      out.x = ix, out.y = iy - t * FACE_ICON_RISE * k, out.scale = 1 - 0.5f * t;
      out.alpha = out.image ? a * halo_clamp01(1 - t * 3) : 0;
      halo_view_commit(out, v), halo_view_commit(in, v);
#ifdef HALO_ROUND
      halo_roll_layout(R.roll, left + R.pen, y + (PILL_TEMP_Y - PILL_Y) * k, L.color2, a, &R.pill, v);
#else
      halo_roll_layout(R.roll, left + R.pen, y + (PILL_TEMP_Y - PILL_Y) * k, L.color2, a, bare ? (over ? nullptr : &halo_black) : &R.pill, v);
#endif
    }
    // Where the layer is now (for overlaps; the editor draws its frame by it)
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
    box_add(R.box, R.pill);
    for (int c = 0; c < R.roll.n; c++) box_add(R.box, R.roll.c[c].in), box_add(R.box, R.roll.c[c].out);
  }
#if HAS_SHADE
  const int sh = shade_index(S);
  if (sh >= 0) shade_layout(s, S, sh, v_in);  // the quick settings panel: over everything, the screen's own view
#endif
}

// Bottom to top; the Weather screen's paged parts — page by page, as HaloWatch draws its pages (at the place of the
// first of them in the list)
static void screen_draw(int s) {
  if (s < 0 || s >= face_scr_n) return;
#if HAS_FACEPICK
  const FaceScreen &S = fp_shot ? *fp_shot : face_scr[s];
#else
  const FaceScreen &S = face_scr[s];
#endif
#if HAS_TALK
  if (!S.n && s == 0 && tk_away()) return tk_draw(S, tk_layer);  // (an empty home: only the Agent over it)
#endif
  if (!S.n) {
    if (s > 0 && S.name) halo_item_draw(S.name_it);
    return;
  }
#if HAS_SHADE
  const bool shade = shade_index(S) >= 0;
  const HaloBand band = hb;
  const bool seen = !shade || shade_cut_under();  // (the rows a panel covers whole: not drawn; false — the band is all under it)
#else
  const bool seen = true;
#endif
  bool paged = false;
#if HAS_TALK
  // Agent over the face: drawn after every layer; once the face has faded out whole — only it. Its layer on the home,
  // or on the studio's Agent screen (then over the home all the same; that screen pinned — its page, still)
  int talk_i = -1;
  for (int i = 0; s == 0 && i < S.n; i++)
    if (S.layers[i].kind == FL_TALK && !S.layers[i].hidden) talk_i = i;
  if (talk_i < 0 && ((s == 0 && tk_away()) || (tk_pose >= 0 && &S == tk_scr && tk_alive()))) talk_i = tk_layer;
  if (talk_i >= 0 && (tk_covers() || tk_replay())) return tk_draw(S, talk_i);  // (gone, or kept in tk_snap)
  const uint32_t talk_t0 = micros();
#endif
  for (int i = 0; seen && i < S.n; i++) {
    const FaceLayer &L = S.layers[i];
    const FaceRun &R = S.run[i];
    if (L.kind == FL_EDGE) continue;  // (the button at the bottom edge — over the list, after everything)
#if HAS_SHADE
    if (L.kind == FL_SHADE) continue;
#endif
    if (L.kind == FL_STARS) {
#if HAS_STARS
      stars_draw(S, i);
#endif
    } else if (fl_pixels(L.kind)) {
#if HAS_PIXELS
      pixel_draw(S, i);
#endif
    } else if (fl_gallery(L.kind)) {
      gal_draw(S, i);
    } else if (fl_section(L.kind)) {
#if HAS_VACUUM
      if (L.kind == FL_VACUUM) vc_layer = &L, vc_scr = const_cast<FaceScreen *>(&S);  // (its look: p2; its parts)
#endif
      if (!L.hidden) settings_draw(L.kind);
    } else if (fl_rpart(L.kind)) {
#if HAS_RADIO
      radio_part_draw(S, i);
#endif
    } else if (fl_dev(L.kind)) {
      if (!L.hidden) dv_draw(S, i);
    } else if (fl_steps(L.kind)) {
#if HAS_STEPSCR
      ss_draw(S, i);
#endif
    } else if (fl_widget(L.kind)) {
      wg_draw(S, i);
#if HAS_FLOW
    } else if (L.kind == FL_FPART) {  // (its dots are the flow layer's)
#endif
#if HAS_VACUUM
    } else if (L.kind == FL_VPART) {  // (Vacuum draws it)
#endif
#if HAS_TIMER
    } else if (L.kind == FL_TPART) {  // (Timer draws it)
#endif
#if HAS_TALK
    } else if (L.kind == FL_KPART) {  // (the Agent draws it)
#endif
#if HAS_GPSMAP
    } else if (L.kind == FL_MPART) {  // (the map draws it)
#endif
#if HAS_SCLOCK
    } else if (L.kind == FL_SCLOCK) {
      sc_draw(S, i);
#endif
#if HAS_WXW
    } else if (fl_wxw(L.kind)) {
      ww_draw(S, i);
#endif
#if HAS_AGENT
    } else if (L.kind == FL_AGENT) {
      ag_draw(S, i);
#endif
#if HAS_PRESENCE
    } else if (L.kind == FL_PRESENCE) {
      pr_draw(S, i);
#endif
#if HAS_GPSMAP
    } else if (L.kind == FL_GPSMAP) {
      gm_draw(S, i);
#if HAS_MAPPICK
    } else if (L.kind == FL_MAPPICK) {
      mp_draw(S, i);
#endif
#endif
#if HAS_FACEPICK
    } else if (L.kind == FL_FACEPICK) {
      fp_draw(S, i);
#endif
#if HAS_WFACE
    } else if (L.kind == FL_WFACE) {
      wf_draw(S, i);
#endif
#if HAS_MORPH
    } else if (L.kind == FL_MORPH) {
      mo_draw(S, i);
#endif
#if HAS_FLOW
    } else if (L.kind == FL_FLOW) {
      fw_draw(S, i);
#endif
#if HAS_TALK
    } else if (L.kind == FL_TALK) {  // (over everything: below)
#endif
#if HAS_SHIFT
    } else if (L.kind == FL_SHIFT) {
      sf_draw(S, i);
#endif
#if HAS_PIECES
    } else if (L.kind == FL_PIECE) {
      pc_draw(S, i);
#endif
    } else if (fl_paged(L.kind)) {
      if (paged) continue;
      paged = true;
      for (int p = 0; p < wx_pages; p++)
        for (int j = i; j < S.n; j++)
          if (fl_paged(S.layers[j].kind)) wx_draw_page(S, j, p);
    } else if (fl_wx(L.kind)) {
      wx_draw_static(S, i);
#if HAS_STEPS
    } else if (L.kind == FL_STEPS) {
      halo_item_draw(R.pill), halo_item_draw(R.icon_out), halo_item_draw(R.icon_in);
      halo_roll_draw(R.roll);
#endif
    } else if (L.kind != FL_WEATHER) {
      halo_roll_draw(R.roll);
    } else {
      halo_item_draw(R.pill), halo_item_draw(R.icon_out), halo_item_draw(R.icon_in);
      halo_roll_draw(R.roll);
    }
  }
  for (int i = 0; seen && i < S.n; i++)
    if (S.layers[i].kind == FL_EDGE) gal_draw(S, i);
#if HAS_RADIO
  if (seen && st_has(S, FL_RADIO)) vol_draw();  // (the Radio's volume screen: over all of its parts)
#endif
#if HAS_SHADE
  hb = band;
  if (shade) shade_draw();
#endif
#if HAS_TALK
  if (talk_i >= 0) tk_note(0, micros() - talk_t0);
  if (talk_i >= 0) tk_draw(S, talk_i);
#endif
}

static bool screen_paged(const FaceScreen &S) {
  for (int i = 0; i < S.n; i++)
    if (fl_paged(S.layers[i].kind)) return true;
  return false;
}
static bool screen_steps(const FaceScreen &S) {  // a screen with the Steps screen's parts
  for (int i = 0; i < S.n; i++)
    if (fl_steps(S.layers[i].kind)) return true;
  return false;
}
// How many pages a screen swipes through sideways: the Weather screen's — a city each; the Steps screen's — two
static int screen_pages(const FaceScreen &S) {
  return screen_paged(S) ? wx_pages : screen_steps(S) ? 2 : 1;
}

// ---------- The face and the screen over it (lib/Halo's navigation, as on HaloWatch) ----------
static void face_layout(const HaloView &v) {
#if HAS_FACEPICK
  if (fp_growing()) return fp_grow_layout();  // (a face picked in the deck, on its way to the whole glass: facepick.h)
#endif
  screen_layout(0, v);
}
static void face_draw() {
#if HAS_FACEPICK
  if (fp_growing()) return fp_grow_draw();
#endif
  screen_draw(0);
}
// Opened: the values in place (no rolling), the first page — as HaloWatch's weather_enter; the list from its top — as
// menu_enter
static void screen_enter(int s) {
  if (s < 0 || s >= face_scr_n) return;
  FaceScreen &S = face_scr[s];
  if (screen_paged(S)) wx_fill();
  halo_spring_set(S.pager, 0);
  S.drag = false;
  gal_enter(S);
  settings_enter(S);
  dv_enter(S);
  if (screen_steps(S)) ss_enter();
#if HAS_MAPPICK
  mp_enter(S);
#endif
#if HAS_FACEPICK
  fp_enter(S);
#endif
}
// Still and on top: paging, if it has pages; the list, if it has one (depth — in lib/Halo's stack, -1 — over the face)
static void screen_update(int s, float dt, int depth) {
  if (s < 0 || s >= face_scr_n) return;
  FaceScreen &S = face_scr[s];
  if (screen_paged(S) || screen_pages(S) > 1) wx_pager_update(S, dt, screen_pages(S));
  gal_update(S, dt, depth);
  settings_update(S, dt);
#if HAS_MAPPICK
  mp_update(S, dt);
#endif
#if HAS_FACEPICK
  fp_update(S, dt);
#endif
#ifndef HALO_ROUND
  dv_rect_update(S, dt);
#endif
#ifdef CH_RESTART
  ch_rs_update(S);  // (Power's Restart pill, held — device.h)
#endif
#if HAS_AGENT
  ag_tap(S);  // (an agent without a link: its next mood)
#endif
#if HAS_MORPH
  mo_tap(S);  // (a Dot morph without a link: its next picture)
#endif
#if HAS_PIECES
  pc_finger(S);  // (a piece without a link: what it does itself)
#endif
}

// The screen open right over the face (a layer of the face with a link)
static void over_layout(const HaloView &v) {
  screen_layout(face_over, v);
}
static void over_draw() {
  screen_draw(face_over);
}
static void over_enter() {
  screen_enter(face_over);
}
static void over_update(float dt) {
  screen_update(face_over, dt, -1);
}
static const HaloScreen OVER = {over_enter, over_update, over_layout, over_draw};

// Where a layer is for a tap and for the transition: the pill — as HaloWatch has it (its center, its width now, its
// height); text — the box it was drawn in
static bool layer_rect(const FaceScreen &S, int i, float &x, float &y, float &w, float &h) {
  const FaceLayer &L = S.layers[i];
  const FaceRun &R = S.run[i];
#ifdef HALO_ROUND
  if (L.kind == FL_WEATHER) {
    x = face_base_x(L) + L.dx, y = face_base_y(L) + L.dy, w = pill_width(R), h = PILL_H * L.k;
    return true;
  }
#else
  if (L.kind == FL_WEATHER) {
    w = L.p2 > 0.5f ? R.pen + halo_roll_width(R.roll) : pill_width(R), h = PILL_H * L.k;
    x = face_base_x(L) + L.dx - w / 2, y = face_base_y(L) + L.dy;
    return true;
  }
#endif
#if HAS_STEPS
  if (L.kind == FL_STEPS) {
    x = face_base_x(L) + L.dx, y = face_base_y(L) + L.dy, w = steps_width(L, R), h = PILL_H * L.k;
    return true;
  }
#endif
  const float *b = R.box;
  if (b[2] < b[0]) return false;
  x = (b[0] + b[2]) / 2, y = (b[1] + b[3]) / 2, w = b[2] - b[0], h = b[3] - b[1];
  return true;
}

// Only while the face is on screen and still: a layer with a link opens its screen over the face (the top one under the
// finger); a tap anywhere else does nothing
static void face_update(float) {
#if HAS_FACEPICK
  if (fp_growing()) return;
#endif
  const HaloFinger &f = halo_finger;
  if (!f.tap || f.owner) return;
  const FaceScreen &S = face_scr[0];
  for (int i = S.n - 1; i >= 0; i--) {
    const FaceLayer &L = S.layers[i];
    float x, y, w, h;
    if (L.hidden || L.tap <= 0 || L.tap >= face_scr_n || L.tap == nav_scr[0] || !layer_rect(S, i, x, y, w, h)) continue;
    if (fabsf(f.x - x) < w / 2 + 10 && fabsf(f.y - y) < h / 2 + 10) {
      face_over = L.tap;
      halo_nav_face_open(OVER, L.fx, x, y, w, h);
      return;
    }
  }
#if HAS_AGENT
  ag_tap(S);  // (an agent without a link: its next mood)
#endif
#if HAS_MORPH
  mo_tap(S);  // (a Dot morph without a link: its next picture)
#endif
#if HAS_PIECES
  pc_finger(S);  // (a piece without a link: what it does itself)
#endif
}
#if HAS_PIECES
static const FaceScreen *pc_top() {  // (the screen a finger is on, at rest; nullptr — one is on its way)
  if (halo_nav_on_face()) return &face_scr[0];
  if (halo_nav_over()) return face_over >= 0 && face_over < face_scr_n ? &face_scr[face_over] : nullptr;
  const int d = halo_nav_depth();
  return d < NAV_LEVELS && nav_scr[d] >= 0 && nav_scr[d] < face_scr_n ? &face_scr[nav_scr[d]] : nullptr;
}
#endif

static const HaloScreen FACE = {nullptr, face_update, face_layout, face_draw};

// ---------- The gallery and the screens opened on it (lib/Halo's main screen and its stack, as on HaloWatch) ----------
// Each level of the stack shows one of the screens — or a stub (a card without a link): its title in the middle, as
// HaloWatch's Alarm and More
static const char *nav_stub[NAV_LEVELS];
static float stub_mid[NAV_LEVELS];
static HaloItem stub_it[NAV_LEVELS];

static void level_enter(int d) {
  if (nav_scr[d] >= 0) return screen_enter(nav_scr[d]);
  stub_mid[d] = halo_text_mid(gl_title, gl_str(nav_stub[d]));
}
static void level_update(int d, float dt) {
  if (nav_scr[d] >= 0) screen_update(nav_scr[d], dt, d);
}
static void level_layout(int d, const HaloView &v) {
  if (nav_scr[d] >= 0) return screen_layout(nav_scr[d], v);
  gl_text_mid(stub_it[d], gl_title, gl_str(nav_stub[d]), stub_mid[d], CX, CY, 1, GL_TEXT, 1, &halo_black);
  stub_it[d].on_black = true;
  halo_view_commit(stub_it[d], v);
}
static void level_draw(int d) {
  if (nav_scr[d] >= 0) screen_draw(nav_scr[d]);
  else halo_item_draw(stub_it[d]);
}
template <int D> static void lv_enter() { level_enter(D); }
template <int D> static void lv_update(float dt) { level_update(D, dt); }
template <int D> static void lv_layout(const HaloView &v) { level_layout(D, v); }
template <int D> static void lv_draw() { level_draw(D); }
static HaloScreen level(int d, uint8_t home) {
  static const HaloScreen L[NAV_LEVELS] = {
      {lv_enter<0>, lv_update<0>, lv_layout<0>, lv_draw<0>}, {lv_enter<1>, lv_update<1>, lv_layout<1>, lv_draw<1>},
      {lv_enter<2>, lv_update<2>, lv_layout<2>, lv_draw<2>}, {lv_enter<3>, lv_update<3>, lv_layout<3>, lv_draw<3>},
      {lv_enter<4>, lv_update<4>, lv_layout<4>, lv_draw<4>}};
  HaloScreen s = L[d];
  s.home = home;
  return s;
}

// The gallery — lib/Halo's main screen (none — the face is alone: a swipe up on it leads nowhere)
static void gallery_begin() {
  if (nav_scr[0] > 0 && nav_scr[0] < face_scr_n) halo_nav_begin(level(0, 0));  // to the face — down from the top edge
}

// A tap on a card or on the button (gal_update, the frame before): open its screen over the one it is on — as HaloWatch
// opens a card's screen (open_req: from the gallery only once it is in place). A screen already in the stack is not
// opened twice; the face and the gallery are not opened by a card
static void gallery_tick() {
#ifdef HALO_ONE_BUTTON
  onebtn_tick();
#endif
#if HAS_MAPPICK
  mp_tick();  // (a look or a theme of the map picked: to it)
#endif
  const FaceLayer *L = gl_req;
  gl_req = nullptr;
  if (!L) return;
  const int d = halo_nav_depth();
  if (gl_req_depth == 0 ? !halo_nav_at_home() : d != gl_req_depth) return;
  if (d + 1 >= NAV_LEVELS) return;
  const int to = L->tap > 0 && L->tap < face_scr_n ? L->tap : -1;
  for (int k = 0; k <= d; k++)
    if (to >= 0 && nav_scr[k] == to) return;
  nav_scr[d + 1] = to, nav_stub[d + 1] = L->text;
  // The gesture to the face from it: one that pages — up from the bottom edge (as Weather), others — both (as Settings)
  // (on a rectangle lib/Halo opens it with Material's shared axis X: halo_nav.cpp)
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE)
  // (a watch, 8 Dec 2026, the user: Weather leaves to the face by a swipe down from the top edge too, as the others —
  // its pages turn sideways, so the top edge is free)
  const HaloScreen lv = level(d + 1, HALO_HOME_BOTH);
#else
  const HaloScreen lv = level(d + 1, to >= 0 && (screen_paged(face_scr[to]) || screen_pages(face_scr[to]) > 1) ? HALO_HOME_UP
                                                                                                        : HALO_HOME_BOTH);
#endif
  halo_nav_open(lv);
}

#ifdef HALO_ONE_BUTTON
// Skip touch-list gallery screens (e.g., auto-created Games gallery) so BOOT cycles straight between usable screens
static bool onebtn_skip(int s) {
  if (s <= 0 || s >= face_scr_n) return false;
  const FaceScreen &S = face_scr[s];
  for (int i = 0; i < S.n; i++)
    if (S.layers[i].kind == FL_CARD) return true;
  return false;
}

static int onebtn_cur() {
  return halo_nav_over() && face_over > 0 && face_over < face_scr_n ? face_over : 0;
}

static void onebtn_go(int target) {
  if (target < 0 || target >= face_scr_n) return;
  if (target == 0) {
    if (halo_nav_over()) halo_nav_back();
  } else {
    if (halo_nav_over()) halo_nav_home_now();
    face_over = target;
    halo_nav_face_open(OVER, HALO_FX_FADE, CX, CY, W, HALO_H);
  }
  LOG("onebtn: screen %d (%s)\n", target, face_scr[target].name ? face_scr[target].name : "");
}

// Double click: primary action on the current screen, else return to Home, else false (power.h toggles Always On)
static bool onebtn_action() {
  const int cur = onebtn_cur();
  if (cur < 0 || cur >= face_scr_n) return false;
  FaceScreen &S = face_scr[cur];
#if HAS_AGENT
  bool acted = false;
  for (int i = 0; i < S.n; i++) {
    if (S.layers[i].kind == FL_AGENT && !S.layers[i].hidden && S.run[i].ag) {
      ag_next(*S.run[i].ag);
      acted = true;
    }
  }
  if (acted) return true;
#endif
  if (screen_paged(S) && screen_pages(S) > 1) {
    const int next_p = ((int)lroundf(S.pager.target) + 1) % screen_pages(S);
    S.pager.target = (float)next_p;
    return true;
  }
  if (cur != 0) {
    onebtn_go(0);
    return true;
  }
  return false;
}

// Single click: next non-skipped screen in the carousel; single-screen projects run the screen's action
static void onebtn_next() {
  if (face_scr_n <= 0) return;
  const int cur = onebtn_cur();
  for (int step = 1; step < face_scr_n; step++) {
    const int n = (cur + step) % face_scr_n;
    if (!onebtn_skip(n)) {
      onebtn_go(n);
      return;
    }
  }
  onebtn_action();
}

static void onebtn_tick() {
  if (onebtn_scr_req >= 0) {
    const int target = onebtn_scr_req;
    onebtn_scr_req = -1;
    onebtn_go(target);
  }
  if (onebtn_next_req) {
    onebtn_next_req = false;
    onebtn_next();
  }
  if (onebtn_act_req) {
    onebtn_act_req = false;
    onebtn_action();
  }
}
#endif

#if HAS_SHADE
#if defined(HALO_WATCH) || defined(HALO_WATCH_WIDE) || defined(HALO_ROUND)
#include "shade_watch.h"  // the watch's quick settings panel, built in the studio (the 2.06 and, since 2 Dec 2026, the round
                          // boards: web/mockups/watch206-shade.html, round-shade-custom.html)
#else
#include "shade_rect.h"  // the quick settings panel of a rectangle's home (App → Shade)
#endif
#endif
