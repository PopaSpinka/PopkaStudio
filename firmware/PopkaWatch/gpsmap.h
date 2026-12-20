// gpsmap.h — GPS map (Layers → Maps, the round AMOLED boards — made on the 1.75 G; 14 Dec 2026): experiments/GpsMapDemo moved into the firmware
// as one layer, so the project PopkaMaps is a project like any other — the editor's Try shows it, Load builds it.
// The look is the stand's "Neon Blue" (studio/web/mockups/nfsmap.html): a car drives real routes on a real piece of the
// map (gpsmap_data.h — a piece of a real city from OpenStreetMap: the centre of Manhattan) the way a calm driver does (15 Dec 2026,
// the user's word): 50 km/h on every street, braking smoothly before a turn, taking it at the lateral acceleration a
// car's comfort allows, speeding up after; the route's corners rounded (the green line and the car's path alike). The GPS
// is simulated as the LC76G gives it (a fix a second, a few metres of noise); the screen follows the car itself, or —
// `gmap gps` — the fixes by map-matched dead reckoning (jerky: a filter for the real module comes with it). Measured —
// experiments/GpsMapDemo/README.md; the code here is the demo's, its measurements (live roads, the vector way, the
// benches) left out.
//
// The map is a picture (north up, 1024², RGB565 in 8 × 8 tiles, PSRAM) drawn on core 0 in its spare time (gm_job), each
// frame turned onto the screen by both cores' bands; over it the route ahead and the car as capsules, the fade at the
// top and the bottom, the HUD (turn card, speed, street, N on the rim, home on the rim).
// The layer (FaceLayer): p2 — the zoom (0: 0.6, 1: 1, 2: 1.6), p3 — the speed (1 or 3) + 10 × the look. A tap — the next
// zoom. The looks (18 Dec 2026, the bicycle: web/mockups/bikemap2.html) — LookDef below; `gmap look <n | name>`.
// The command "gmap": zoom <z> · speed <v> · pause · go · home · car · gps · raw · stat; A/B for measuring:
// kskip 0|1 (the map under the card), pace 0|1 (the job giving way), noroute 0|1. `gmap stat` also gives each part's
// time a frame on each core, the layout's, the job's, and late frames by turning / the map's angle / the job.
// Speed (15 Dec 2026, experiments/GpsMapDemo/README.md "Плавность кадров"): the frame ~17.8 → ~16 ms
// The map's state is the board's (one map, whatever layer shows it). Included from face.h (HAS_GPSMAP: FN_GPSMAP in
// config.h — a project with the layer; the editor's page — when the data file is there).
#include "gpsmap_data.h"
// studio.py ROUND_APP_FONTS["gpsmap"]: the HUD's letters and digits, the turns' icons (Material Symbols Rounded)
extern const HaloFont gm_n58, gm_n26, gm_t15, gm_n17;
extern const HaloFont gm_d56;  // (Tilt: the metres to the turn)
extern const HaloFont gm_n88, gm_n40, gm_t22, gm_c88, gm_c132;  // (the looks: the speed, a cell's number, the street's sign; c — narrow)
#ifndef __EMSCRIPTEN__
#include <Preferences.h>
#endif
extern const HaloMask gm_ic_left, gm_ic_right, gm_ic_sleft, gm_ic_sright, gm_ic_hleft, gm_ic_hright, gm_ic_straight,
    gm_ic_finish, gm_ic_home, gm_ic_homeb;

namespace gm {

static constexpr float CAR_DY = 62;  // the car below the centre (heading up)
static constexpr float PI_F = 3.14159265f, TAU_F = 6.2831853f;
static constexpr float INV_U = 1.0f / MAP_UNIT;
#define GM_NB ((HALO_H + HALO_ROWS - 1) / HALO_ROWS)
#define GM_HOT IRAM_ATTR
#ifndef __EMSCRIPTEN__
#define GM_CC0() esp_cpu_get_cycle_count()
#else
#define GM_CC0() 0u
#endif

enum : uint8_t { M_TURN, M_ARRIVE };
struct Man { float s, a; uint16_t name; uint8_t kind; };
struct Cap { float ax, ay, bx, by, ux, uy, L, iux, iuy, rc, rg; uint8_t layer; };
struct Edge { float x0, y0, y1, k; int8_t dir; uint8_t set; uint16_t pid; };
struct Adj { uint16_t e, to; uint8_t fwd; };
struct EdgeP { float x, k; int16_t r0, r1; uint16_t pid; };  // an edge on rows r0..r1: x at row r0's centre, + k a row; pid — its area (set in the top 2 bits)
// A map picture: S × S, RGB565 in the display's order, in 8 × 8 tiles; size — pixels; ro / co — a pixel's address as a
// row part + a column part. Centred on (cx, cy) world metres at z px a metre
// A picture: px in tiles 8×8 (ro/co: a row's and a column's offset); grid pixel (gu, gv) shows the world point
// (ox + gu / z, oy + gv / z). V — the grid rectangle it holds (vu0 ≤ gu < vu1, vv0 ≤ gv < vv1); T — the ring's target
struct Pic {
  uint16_t *px; int S; uint32_t size; uint32_t *ro; uint16_t *co; float ox, oy, z; bool ring;
  volatile int vu0, vu1, vv0, vv1; volatile int tu0, tv0;
};

// ---------- small helpers ----------
static uint32_t rs = 0x9E3779B9;
static inline uint32_t xr() { rs ^= rs << 13, rs ^= rs >> 17, rs ^= rs << 5; return rs; }
static inline float frand() { return (xr() & 0xFFFFFF) / 16777216.0f; }
static inline float gauss() { return (frand() + frand() + frand() + frand() - 2) * 1.7320508f; }  // ~N(0, 1)
static inline int iceil(float v) { const int i = (int)v; return v > i ? i + 1 : i; }  // (no ceilf: a library call)
static inline float wrap(float a) { while (a > PI_F) a -= TAU_F; while (a < -PI_F) a += TAU_F; return a; }
static inline float GM_HOT fsqrt(float x) {  // (no sqrtf in hot code) — the bit trick and one Newton step: ~0.2 %
  if (x <= 0) return 0;
  union { float f; uint32_t i; } u = {x};
  u.i = 0x5F3759DF - (u.i >> 1);
  const float r = u.f * (1.5f - 0.5f * x * u.f * u.f);
  return x * r;
}
static inline uint16_t rgb565(uint32_t c) { return ((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x1F); }
static inline __attribute__((always_inline)) uint32_t spread(uint16_t c) { return (c | ((uint32_t)c << 16)) & 0x07E0F81F; }
// A band's row, always inline: Halo's halo_row is compiled out of line into flash, and called from the hot loops (IRAM) a
// row at a time it missed the cache the picture's turn keeps flooding (15 Dec 2026)
static inline __attribute__((always_inline)) uint16_t *gm_row(int y) { return hb.buf + (y - hb.y) * hb.w - hb.bx; }
template <class T> static T *ps(int n) { return (T *)heap_caps_calloc(n, sizeof(T), MALLOC_CAP_SPIRAM); }
static uint8_t *kd_keep;  // the turn card's plate (card_prep): PSRAM, GM_KH × GM_KW
static uint32_t *kd_add;
static float kd_a = -1;
#define GM_KX0 ((int)CX - 92)
#define GM_KW 184
#define GM_KY0 44
#define GM_KH 62
static int16_t kd_ia[GM_KH], kd_ib[GM_KH];  // per row: the plain run
static uint8_t kd_mk;
static uint32_t kd_ma;
static uint16_t kd_cpx;     // the plain run's pixel over the background (the map under it skipped: its share is 1/32)
static bool kd_skip = false;  // this frame: the turn doesn't read the map under the card's plain run
static bool opt_kskip = true; // (gmap kskip 0|1: A/B)
static bool opt_noroute = false;  // (gmap noroute 0|1: measure)
// Free ride (18 Dec 2026, the user: "a mode of just driving in a random direction, the map shows no route"): the demo's
// random trips with no route, no finish and no turns shown — the shade's button (shade_watch.h SI_ROAM), `gmap roam`;
// kept in flash
static bool roam = false;
static bool rc_reset = true;  // (the racers, below: all of them anew)
// The theme (18 Dec 2026, the user: "a button — a theme like the new Roadster's interface, all in red; not only
// recoloured — the interface remade that way, the NFS mode and the classic one"): 0 — Neon Blue, 1 — Roadster: the map
// and every look in one red, sharp outlined plates instead of the rounded ones, a dotted ground on the panels. The
// shade's button (shade_watch.h SI_MAPTH), `gmap theme`; kept in flash. theme_want — asked for; the frame takes it
static uint8_t theme = 0, theme_want = 0;
static bool home_on = true;   // (home's mark on the map: the shade's button Home — SI_MAPHOME, `gmap mark`; kept in flash)
static bool rc_on = true;     // (the racers shown: the shade's button Racers — SI_RACERS, `gmap racers`; kept in flash)

// ---------- the road graph ----------
static Adj *adj;
static uint16_t adj_at[MAP_NODES + 1];
static float *elen;
static const float COST[5] = {1.0f, 1.0f, 1.15f, 1.35f, 1.9f};
// make_route's scratch (a route now and then: PSRAM)
#define GM_RMAX 6000
struct RouteWork {
  float dist[MAP_NODES];
  int16_t prev[MAP_NODES];
  uint16_t how[MAP_NODES], hops[MAP_NODES];
  uint8_t done[MAP_NODES];
  int joints[MAP_NODES];
  float tx[GM_RMAX], ty[GM_RMAX];  // the route as the roads have it, before its corners are rounded
  uint16_t te[GM_RMAX];
  int at[GM_RMAX];                 // a raw vertex → its point in the rounded route (a rounded corner: the arc's middle)
};
static RouteWork *rw;

static bool build_graph() {
  int *cnt = ps<int>(MAP_NODES), *fill = ps<int>(MAP_NODES);
  elen = ps<float>(MAP_EDGES);
  if (!cnt || !fill || !elen) return free(cnt), free(fill), false;
  for (int i = 0; i < MAP_EDGES; i++) {
    const MapEdge &e = map_edges[i];
    cnt[e.a]++;
    if (!e.ow) cnt[e.b]++;
    float L = 0;
    const int16_t *p = map_epts + e.off * 2;
    for (int k = 1; k < e.n; k++) {
      const float dx = (p[2 * k] - p[2 * k - 2]) * INV_U, dy = (p[2 * k + 1] - p[2 * k - 1]) * INV_U;
      L += sqrtf(dx * dx + dy * dy);
    }
    elen[i] = L;
  }
  adj_at[0] = 0;
  for (int i = 0; i < MAP_NODES; i++) adj_at[i + 1] = adj_at[i] + cnt[i];
  adj = ps<Adj>(adj_at[MAP_NODES] + 1);
  if (adj)
    for (int i = 0; i < MAP_EDGES; i++) {
      const MapEdge &e = map_edges[i];
      adj[adj_at[e.a] + fill[e.a]++] = {(uint16_t)i, e.b, 1};
      if (!e.ow) adj[adj_at[e.b] + fill[e.b]++] = {(uint16_t)i, e.a, 0};
    }
  free(cnt), free(fill);
  return adj != nullptr;
}
static float nx(int n) { return map_nodes[2 * n] * INV_U; }
static float ny(int n) { return map_nodes[2 * n + 1] * INV_U; }

// ---------- a route: one polyline with distances, the edge of every vertex, the turns ----------
#define GM_MMAX 200
struct Route {
  float *x, *y, *d;
  float *vl;  // the fastest speed at each point: the curve's (√(lateral / curvature)), the cruise's, 0 at the end
  uint16_t *e;
  int n = 0, end = 0, nman = 0;
  float len = 0;
  bool home = false;
  Man man[GM_MMAX];
};
static Route rt;

static int ridx(float s) {
  if (s <= 0) return 0;
  if (s >= rt.len) return rt.n - 2;
  int lo = 0, hi = rt.n - 1;
  while (hi - lo > 1) { const int m = (lo + hi) >> 1; (rt.d[m] <= s ? lo : hi) = m; }
  return lo;
}
static void rat(float s, float &x, float &y) {
  s = s < 0 ? 0 : s > rt.len ? rt.len : s;
  const int i = ridx(s), j = i + 1 < rt.n ? i + 1 : i;
  const float seg = rt.d[j] - rt.d[i], t = seg > 0 ? (s - rt.d[i]) / seg : 0;
  x = rt.x[i] + (rt.x[j] - rt.x[i]) * t, y = rt.y[i] + (rt.y[j] - rt.y[i]) * t;
}
static float rhead(float s) {
  float ax, ay, bx, by;
  rat(s - 6, ax, ay), rat(s + 6, bx, by);
  return atan2f(by - ay, bx - ax);
}

// The drive's numbers — a calm driver in town (comfort limits of passenger cars: longitudinal ±1–2 m/s², lateral
// 2–2.5 m/s², jerk under ~2 m/s³; a 90° corner of 12 m is taken at ~19 km/h)
static const float CRUISE = 40 / 3.6f;  // m/s on every street (40 km/h: the user, 15 Dec 2026 — was 50)
static const float A_LAT = 2.2f;        // the lateral acceleration a curve is taken at, m/s²
static const float A_UP = 1.2f;         // speeding up, m/s²
static const float B_PLAN = 1.4f;       // braking, as planned, m/s² (the controller may use up to B_MAX to keep to it)
static const float B_MAX = 2.5f;
static const float JERK = 1.6f;         // how fast the acceleration changes, m/s³ (no step in it: no jolt)
static const float LOOK = 1.0f;         // the speed aimed for is the plan's this many seconds ahead
static const float KV = 0.9f;           // acceleration per m/s off the plan, 1/s
static const float R_CORNER = 12;       // a corner of the route rounded to this radius, m (less where its streets are short)

// The raw route (RW.t*) → rt: each corner whose turn is over ~3° becomes an arc tangent to both of its streets, points
// ~2 m apart; then the distances, and each point's speed limit by the curvature there (the turn over the mean of the
// two segments around it: an arc's points give 1 / its radius)
static void round_route(RouteWork &RW) {
  const int n0 = rt.n;
  int n = 0;
  auto put = [&](float x, float y, uint16_t e) {
    if (n < GM_RMAX) rt.x[n] = x, rt.y[n] = y, rt.e[n] = e, n++;
  };
  put(RW.tx[0], RW.ty[0], RW.te[0]);
  RW.at[0] = 0;
  for (int i = 1; i < n0 - 1; i++) {
    const float ax = RW.tx[i] - RW.tx[i - 1], ay = RW.ty[i] - RW.ty[i - 1], bx = RW.tx[i + 1] - RW.tx[i], by = RW.ty[i + 1] - RW.ty[i];
    const float L1 = sqrtf(ax * ax + ay * ay), L2 = sqrtf(bx * bx + by * by);
    const float th = L1 > 0.01f && L2 > 0.01f ? atan2f(ax * by - ay * bx, ax * bx + ay * by) : 0;  // + to the right (y down)
    if (fabsf(th) < 0.05f) {
      RW.at[i] = n;
      put(RW.tx[i], RW.ty[i], RW.te[i]);
      continue;
    }
    const float ta = tanf(fabsf(th) / 2), lim = 0.45f * (L1 < L2 ? L1 : L2);
    const float tl = R_CORNER * ta < lim ? R_CORNER * ta : lim, r = tl / ta;  // (the tangent's length, the radius)
    const float ux = ax / L1, uy = ay / L1;
    const float sx = RW.tx[i] - ux * tl, sy = RW.ty[i] - uy * tl;  // where the arc starts
    const float sg = th > 0 ? 1 : -1, cx = sx - uy * r * sg, cy = sy + ux * r * sg;  // its centre: beside, on the turn's side
    const int N = 2 + (int)(fabsf(th) * r / 2);
    const float a0 = atan2f(sy - cy, sx - cx);
    for (int k = 0; k <= N; k++) {
      const float a = a0 + th * k / N;
      if (k == N / 2) RW.at[i] = n;
      put(cx + r * cosf(a), cy + r * sinf(a), k <= N / 2 ? RW.te[i] : RW.te[i + 1]);
    }
  }
  RW.at[n0 - 1] = n;
  put(RW.tx[n0 - 1], RW.ty[n0 - 1], RW.te[n0 - 1]);
  rt.n = n, rt.d[0] = 0;
  for (int i = 1; i < n; i++) {
    const float dx = rt.x[i] - rt.x[i - 1], dy = rt.y[i] - rt.y[i - 1];
    rt.d[i] = rt.d[i - 1] + sqrtf(dx * dx + dy * dy);
  }
  rt.len = rt.d[n - 1];
  // (over a window of ±8 m, by the chords' turn — exact on an arc: a street's own kinks and the small jogs at crossings,
  // a few metres apart, must not read as tight curves)
  for (int i = 0, j = 0, k = 0; i < n; i++) {
    while (j < i && rt.d[i] - rt.d[j + 1] >= 8) j++;
    if (k < i) k = i;
    while (k < n - 1 && rt.d[k] - rt.d[i] < 8) k++;
    float v = CRUISE;
    if (j < i && k > i) {
      const float ax = rt.x[i] - rt.x[j], ay = rt.y[i] - rt.y[j], bx = rt.x[k] - rt.x[i], by = rt.y[k] - rt.y[i];
      const float L = (rt.d[k] - rt.d[j]) / 2;
      const float c = L > 0.01f ? fabsf(atan2f(ax * by - ay * bx, ax * bx + ay * by)) / L : 0;  // curvature, 1/m
      if (c > 1e-4f && sqrtf(A_LAT / c) < v) v = sqrtf(A_LAT / c);
    }
    rt.vl[i] = i == n - 1 ? 0 : v;
  }
}

static bool make_route(int s, int t) {
  RouteWork &RW = *rw;
  for (int i = 0; i < MAP_NODES; i++) RW.dist[i] = 1e30f, RW.prev[i] = -1, RW.done[i] = 0;
  RW.dist[s] = 0;
  for (;;) {  // (549 nodes: a plain scan for the nearest is fine)
    int u = -1;
    float best = 1e30f;
    for (int i = 0; i < MAP_NODES; i++)
      if (!RW.done[i] && RW.dist[i] < best) best = RW.dist[i], u = i;
    if (u < 0 || u == t) break;
    RW.done[u] = 1;
    for (int k = adj_at[u]; k < adj_at[u + 1]; k++) {
      const Adj &h = adj[k];
      const float nd = best + elen[h.e] * COST[map_edges[h.e].cls];
      if (nd < RW.dist[h.to]) RW.dist[h.to] = nd, RW.prev[h.to] = u, RW.how[h.to] = k;
    }
  }
  if (RW.prev[t] < 0) return false;
  int nh = 0;
  for (int v = t; v != s; v = RW.prev[v]) RW.hops[nh++] = RW.how[v];
  rt.n = 0, rt.nman = 0;
  int nj = 0;
  for (int k = nh - 1; k >= 0; k--) {
    const Adj &h = adj[RW.hops[k]];
    const MapEdge &e = map_edges[h.e];
    const int16_t *p = map_epts + e.off * 2;
    if (rt.n) RW.joints[nj++] = rt.n - 1;
    for (int q = rt.n ? 1 : 0; q < e.n && rt.n < GM_RMAX; q++) {
      const int i = h.fwd ? q : e.n - 1 - q;
      RW.tx[rt.n] = p[2 * i] * INV_U, RW.ty[rt.n] = p[2 * i + 1] * INV_U, RW.te[rt.n] = h.e, rt.n++;
    }
  }
  if (rt.n < 2) return false;
  round_route(RW);
  rt.end = t;
  for (int k = 0; k < nj && rt.nman < GM_MMAX - 1; k++) {
    const int j = RW.at[RW.joints[k]];
    if (j + 1 >= rt.n) continue;
    const float sj = rt.d[j];
    float ax, ay, bx, by, cx, cy;
    rat(sj - 14, ax, ay), rat(sj, bx, by), rat(sj + 14, cx, cy);
    const float a = wrap(atan2f(cy - by, cx - bx) - atan2f(by - ay, bx - ax));
    const uint16_t nin = map_edges[rt.e[j]].name, nout = map_edges[rt.e[j + 1]].name;
    if (fabsf(a) > 0.55f || (nin != nout && fabsf(a) > 0.3f)) rt.man[rt.nman++] = {sj, a, nout, M_TURN};
  }
  rt.man[rt.nman++] = {rt.len, 0, 0, M_ARRIVE};
  return true;
}

// ---------- the drive ----------
static int home_node = 0, *inner, ninner = 0, trips = 0;
static float sim_s = 0, sim_v = 0, sim_t = 0;
static float opt_zoom = 1, opt_speed = 1;
static bool opt_pause = false, want_home = false;
static uint8_t opt_view = 0;  // what the screen follows: 0 — the car, 1 — the GPS (dead reckoning), 2 — its raw fixes

static int nearest_node(float x, float y) {
  int b = 0;
  float bd = 1e30f;
  for (int i = 0; i < MAP_NODES; i++) {
    if (adj_at[i + 1] == adj_at[i]) continue;
    const float d = (nx(i) - x) * (nx(i) - x) + (ny(i) - y) * (ny(i) - y);
    if (d < bd) bd = d, b = i;
  }
  return b;
}
// Only places the car can come back from (20 Dec 2026: one-way ends of the map let it in and not out — on Manhattan the
// demo stood for ever after a few hundred trips): those home leads to and that lead home
static void keep_round_trips() {
  RouteWork &RW = *rw;
  uint8_t *in = RW.done;  // bit 0 — home leads there, bit 1 — it leads home
  memset(in, 0, MAP_NODES), in[home_node] = 3;
  for (bool more = true; more;) {
    more = false;
    for (int u = 0; u < MAP_NODES; u++)
      for (int k = adj_at[u]; k < adj_at[u + 1]; k++) {
        const int w = adj[k].to;
        if ((in[u] & 1) && !(in[w] & 1)) in[w] |= 1, more = true;
        if ((in[w] & 2) && !(in[u] & 2)) in[u] |= 2, more = true;
      }
  }
  int n = 0;
  for (int i = 0; i < ninner; i++) n += in[inner[i]] == 3;
  if (n < 2) return;  // (home itself is cut off: as they were)
  n = 0;
  for (int i = 0; i < ninner; i++)
    if (in[inner[i]] == 3) inner[n++] = inner[i];
  ninner = n;
}
static void next_route(int from) {
  const bool go_home = want_home || (trips % 3 == 2 && from != home_node);
  want_home = false;
  for (int k = 0; k < 80; k++) {
    const int t = go_home && k < 5 ? home_node : inner[xr() % ninner];
    if (t == from) continue;
    if (!go_home || k >= 5) {
      const float dx = nx(t) - nx(from), dy = ny(t) - ny(from);
      if (dx * dx + dy * dy < 700.0f * 700.0f) continue;
    }
    if (make_route(from, t) && rt.len > 300) {
      rt.home = t == home_node, trips++, sim_s = 0;
      return;
    }
  }
  if (from != home_node) LOG("gmap: no way on from here — from home again\n"), next_route(home_node);
}
// The fastest speed at s from which every limit ahead (within braking reach) is met braking at B_PLAN
static float plan_v(float s) {
  float v2 = CRUISE * CRUISE;
  for (int i = ridx(sim_s); i < rt.n; i++) {
    const float d = rt.d[i] - s;
    if (d > 130) break;
    const float q = rt.vl[i] * rt.vl[i] + 2 * B_PLAN * (d > 0 ? d : 0);
    if (q < v2) v2 = q;
  }
  return sqrtf(v2);
}
static float sim_a = 0;
struct Gps { float t_next, fx, fy, fv, fh, tf, s_fix, s_disp; bool reset; } gps = {0, 0, 0, 0, 0, 0, 0, 0, true};
static void step_sim(float dt) {
  if (dt <= 0) return;
  const float ahead = sim_s + sim_v * LOOK;
  float vt = plan_v(ahead < rt.len ? ahead : rt.len);
  if (vt < 0.8f) vt = 0.8f;  // (rolled into the finish, not stopped short of it: the next route starts there)
  float ac = KV * (vt - sim_v);
  ac = ac > A_UP ? A_UP : ac < -B_MAX ? -B_MAX : ac;
  const float da = ac - sim_a, dj = JERK * dt;
  sim_a += da > dj ? dj : da < -dj ? -dj : da;
  sim_v += sim_a * dt;
  if (sim_v < 0) sim_v = 0, sim_a = sim_a < 0 ? 0 : sim_a;
  sim_s += sim_v * dt, sim_t += dt;
  if (sim_t > 36000) sim_t -= 36000, gps.t_next -= 36000, gps.tf -= 36000;  // (a float: in a day and a half it would stand still)
}

// The GPS as the LC76G gives it: a fix a second (~2.6 m noise), speed and course from the module
static float project(float x, float y, float s0, float win) {
  float best = 1e30f, bs = s0;
  const int i0 = ridx(s0 - win), i1 = ridx(s0 + win) + 1;
  for (int i = i0; i < i1 && i < rt.n - 1; i++) {
    const float ax = rt.x[i], ay = rt.y[i], dx = rt.x[i + 1] - ax, dy = rt.y[i + 1] - ay;
    const float L2 = dx * dx + dy * dy;
    if (L2 <= 0) continue;
    float t = ((x - ax) * dx + (y - ay) * dy) / L2;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    const float px = ax + dx * t - x, py = ay + dy * t - y, d = px * px + py * py;
    if (d < best) best = d, bs = rt.d[i] + (rt.d[i + 1] - rt.d[i]) * t;
  }
  return bs;
}
static void step_gps(float dt) {
  if (gps.reset) {
    gps.s_disp = gps.s_fix = sim_s, gps.t_next = sim_t, gps.reset = false;
    rat(sim_s, gps.fx, gps.fy), gps.fh = rhead(sim_s), gps.fv = 0, gps.tf = sim_t;
  }
  if (sim_t >= gps.t_next) {
    gps.t_next += 1;
    float x, y;
    rat(sim_s, x, y);
    gps.fx = x + gauss() * 2.6f, gps.fy = y + gauss() * 2.6f;
    gps.fv = sim_v * (1 + gauss() * 0.03f);
    if (sim_v > 1) gps.fh = rhead(sim_s) + gauss() * 0.04f;
    gps.tf = sim_t;
    gps.s_fix = project(gps.fx, gps.fy, gps.s_disp, 80);
  }
  // map-matched dead reckoning: on at the fix's speed, pulled softly toward where the fix says we are now
  const float target = gps.s_fix + gps.fv * (sim_t - gps.tf);
  const float k = dt * 1.8f < 1 ? dt * 1.8f : 1;
  gps.s_disp += gps.fv * dt + (target - gps.s_disp) * k;
  gps.s_disp = gps.s_disp < 0 ? 0 : gps.s_disp > rt.len ? rt.len : gps.s_disp;
}

// ---------- the phone: its position and the destination (navlink.h, 15 Dec 2026) ----------
// The user: "type McDonald's on the phone, it lists the nearest, I tap one and the route goes to the device". The phone
// (the PopkaWatch app's Map screen) searches with Apple's maps and sends the place picked and then its own GPS once a
// second; the route is made here, on the board's own road graph — the green line lies on the roads it draws. Written by
// the Bluetooth task (navlink.h) under nav_mux, taken by the frame:
// - no destination: the demo as before (random trips from home);
// - a destination, "drive": the car drives there by itself from where the phone is (or the car is) and parks — the
//   demo at the desk;
// - a destination, live: the screen follows the phone's fixes along the route (map-matched dead reckoning, as `gmap
//   gps` did with the simulated ones); off the route for two fixes — a new route from there.
// What the phone is told back (nav_out): the map's centre and size (so it can say "outside the watch's map" itself), the
// state, the route's length and what is left.
struct NavIn {
  uint32_t pos_seq, dest_seq;
  double lat, lon;
  float acc, spd, crs;  // m, m/s (−1 — not known), radians from north clockwise (−1 — not known)
  double dlat, dlon;
  uint16_t did;
  uint8_t dflags;  // bit 0 — the car drives there by itself; bit 1 — home (the place is the map's home, not dlat/dlon)
  bool stop;       // the car stops where it is
};
enum { NV_DEMO = 0, NV_DRIVE = 1, NV_LIVE = 2 };
// The demo for now (15 Dec 2026, the user: "by default the device is a point where I stand at home (the map's
// own home, MAP_HOME); the route is made from it; a Home button; the route picked — it drives there by itself at 40"):
// the car starts parked at home (MAP_HOME_X/Y), each place drives it there from where it stands (NV_DRIVE, parked at
// the end), Home drives it home, Stop parks it where it is. The random trips — `gmap demo`; the phone's own GPS (NV_LIVE)
// stays for later.
// the state the phone is told: 0 — parked, 1 — on the route, 2 — the place is off the map, 3 — no road there,
// 4 — arrived, 5 — the phone is off the map, 6 — waiting for the phone's position
struct NavOut { uint8_t state; uint16_t did, len, left; float cx, cy; };  // (cx, cy: the car, m)
static NavIn nav_in;
static NavOut nav_out;
static portMUX_TYPE nav_mux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t nav_seen_ms;  // the map last laid out (navlink.h: the phone's link stands while it is shown)
static uint8_t nv_mode = NV_DEMO;
static uint16_t nv_did;
static int nv_dnode = -1;
static float nv_t = 0;               // the live mode's own clock (s)
static uint32_t nv_pos_seq, nv_dest_seq;
static bool nv_fix = false, nv_arrived = false;
static float nv_fx, nv_fy, nv_fv, nv_fh, nv_ft, nv_reroute_t = -100;
static uint32_t nv_fix_ms;
static int nv_off = 0;

#ifdef MAP_LAT0
static void ll_xy(double lat, double lon, float &x, float &y) {  // as build.py: metres from the map's centre
  x = (float)((lon - MAP_LON0) * 111320.0 * cos(MAP_LAT0 * 0.017453292519943295));
  y = (float)(-(lat - MAP_LAT0) * 110540.0);
}
#endif
static bool on_map(float x, float y) {
  const float h = MAP_HALF * INV_U - 30;
  return fabsf(x) < h && fabsf(y) < h;
}
static void nav_tell(uint8_t st) {
  portENTER_CRITICAL(&nav_mux);
  nav_out.state = st, nav_out.did = nv_did;
  nav_out.len = (uint16_t)(rt.len < 65535 ? rt.len : 65535);
  const float s = nv_mode == NV_LIVE ? gps.s_disp : sim_s, left = rt.len - s;
  nav_out.left = (uint16_t)(left < 0 ? 0 : left < 65535 ? left : 65535);
  rat(s, nav_out.cx, nav_out.cy);
  portEXIT_CRITICAL(&nav_mux);
}
static uint8_t nv_out_state() {
  portENTER_CRITICAL(&nav_mux);
  const uint8_t s = nav_out.state;
  portEXIT_CRITICAL(&nav_mux);
  return s;
}
// Parked: a route of half a metre where the car stands (rt is never empty: the HUD, the camera read it), facing h
static void park(float x, float y, float h, uint16_t edge) {
  rt.n = 2, rt.nman = 0, rt.home = true, rt.len = 0.5f;
  rt.x[0] = x, rt.y[0] = y, rt.x[1] = x + cosf(h) * 0.5f, rt.y[1] = y + sinf(h) * 0.5f;
  rt.d[0] = 0, rt.d[1] = 0.5f, rt.vl[0] = rt.vl[1] = 0, rt.e[0] = rt.e[1] = edge;
  sim_s = 0, sim_v = sim_a = 0, nv_arrived = true, nv_mode = NV_DRIVE;
  gps.reset = true;
}
static void park_home() {  // at home's node, facing along its first street
  const int n = home_node;
  rt.end = n;
  float h = -PI_F / 2;
  uint16_t edge = 0;
  if (adj_at[n + 1] > adj_at[n]) {
    const Adj &a = adj[adj_at[n]];
    const MapEdge &e = map_edges[a.e];
    const int16_t *p = map_epts + e.off * 2;
    const int i = a.fwd ? 1 : e.n - 2;  // (the street's next point from the node)
    h = atan2f(p[2 * i + 1] * INV_U - ny(n), p[2 * i] * INV_U - nx(n)), edge = a.e;
  }
  park(nx(n), ny(n), h, edge);
}
static void park_here() {  // where the car is now, as it faces
  float x, y;
  rat(sim_s, x, y);
  const float h = rhead(sim_s);
  const uint16_t edge = rt.e[ridx(sim_s)];
  const int end = nearest_node(x, y);
  park(x, y, h, edge);
  rt.end = end;
}
// A route to the destination from (x, y): false — no road leads there
static bool nav_route(float x, float y) {
  const int s = nearest_node(x, y);
  if (s == nv_dnode) return false;
  if (!make_route(s, nv_dnode)) return false;
  rt.home = false;
  sim_s = sim_v = sim_a = 0, nv_arrived = false;
  gps.s_disp = gps.s_fix = 0, gps.reset = false, gps.fv = 0;
  return true;
}
static void nav_poll() {
#ifdef MAP_LAT0
  NavIn in;
  portENTER_CRITICAL(&nav_mux);
  in = nav_in, nav_in.stop = false;
  portEXIT_CRITICAL(&nav_mux);
  if (in.pos_seq != nv_pos_seq) {  // a new fix
    nv_pos_seq = in.pos_seq;
    ll_xy(in.lat, in.lon, nv_fx, nv_fy);
    nv_fix = on_map(nv_fx, nv_fy), nv_fix_ms = halo_ms(), nv_ft = nv_t;
    nv_fv = in.spd >= 0 ? in.spd : 0;
    if (in.crs >= 0) nv_fh = in.crs - PI_F / 2;  // (north-clockwise → the map's angle: x east, y south)
    if (nv_mode == NV_LIVE && nv_fix) {
      if (!rt.n || nv_out_state() == 6) {  // (the first fix: the route starts here)
        if (nav_route(nv_fx, nv_fy)) nav_tell(1);
        else nav_tell(3);
      } else {
        gps.s_fix = project(nv_fx, nv_fy, gps.s_disp, 120);
        float rx, ry;
        rat(gps.s_fix, rx, ry);
        const float off = sqrtf((rx - nv_fx) * (rx - nv_fx) + (ry - nv_fy) * (ry - nv_fy));
        nv_off = off > 35 && in.acc < 40 ? nv_off + 1 : 0;
        if (nv_off >= 2 && nv_t - nv_reroute_t > 4) {  // off the route: a new one from here
          nv_off = 0, nv_reroute_t = nv_t;
          LOG("gmap: off the route by %.0f m — a new route\n", off);
          if (nav_route(nv_fx, nv_fy)) gps.s_fix = project(nv_fx, nv_fy, 0, 120);
        }
      }
    }
    if (nv_mode == NV_LIVE && !nv_fix) nav_tell(5);
  }
  if (in.dest_seq != nv_dest_seq || in.stop) {
    nv_dest_seq = in.dest_seq;
    if (in.stop) {
      LOG("gmap: stopped — parked where it is\n");
      nv_did = 0;
      park_here();
      nav_tell(0);
      return;
    }
    float dx, dy;
    const bool home = in.dflags & 2;
    if (home) dx = nx(home_node), dy = ny(home_node);
    else ll_xy(in.dlat, in.dlon, dx, dy);
    nv_did = in.did;
    if (!on_map(dx, dy)) return LOG("gmap: the place is off the map (%.0f, %.0f m)\n", dx, dy), nav_tell(2);
    nv_dnode = nearest_node(dx, dy);
    const bool drive = in.dflags & 1, fresh = nv_fix && halo_ms() - nv_fix_ms < 5000;
    float sx, sy;  // (the car drives from where it stands; the phone's GPS only in the live mode)
    if (fresh && !drive) sx = nv_fx, sy = nv_fy;
    else rat(nv_mode == NV_LIVE ? gps.s_disp : sim_s, sx, sy);
    if (drive && nearest_node(sx, sy) == nv_dnode) {  // (there already)
      LOG("gmap: already there\n");
      if (home) park_home();
      return nav_tell(4);
    }
    if (drive && !nav_route(sx, sy)) return LOG("gmap: no road to the place\n"), nav_tell(3);  // (it goes on as it was going)
    nv_mode = drive ? NV_DRIVE : NV_LIVE, nv_off = 0;
    if (!drive && !fresh) {  // (live, and no fix yet: the route from the first one)
      LOG("gmap: a destination — waiting for the phone's position\n");
      return nav_tell(6);
    }
    if (!drive && !nav_route(sx, sy)) return LOG("gmap: no road to the place\n"), nav_tell(3);
    rt.home = home;  // (home: its own mark on the rim, no flag)
    LOG("gmap: a route to the phone's place — %.0f m, %s\n", rt.len, drive ? "the car drives it" : "following the phone");
    nav_tell(1);
  }
#endif
}
// The live mode a frame: on along the route at the fix's speed, pulled softly toward where the last fix says we are
static void step_live(float dt) {
  nv_t += dt;
  if (nv_t > 36000) nv_t -= 36000, nv_ft -= 36000, nv_reroute_t -= 36000;
  if (!rt.n || nv_out_state() == 6) return;
  const float age = nv_t - nv_ft, run = age < 2 ? age : 2;  // (an old fix: no further than 2 s of it)
  const float v = age < 2 ? nv_fv : 0;
  const float target = gps.s_fix + nv_fv * run;
  const float k = dt * 1.8f < 1 ? dt * 1.8f : 1;
  gps.s_disp += v * dt + (target - gps.s_disp) * k;
  gps.s_disp = gps.s_disp < 0 ? 0 : gps.s_disp > rt.len ? rt.len : gps.s_disp;
  gps.fv = gps.fv + (v - gps.fv) * k;
  if (!nv_arrived && gps.s_fix > rt.len - 15) nv_arrived = true, LOG("gmap: arrived\n");
}

// ---------- the buildings copied to PSRAM: read for every piece of a picture, flash would miss its cache ----------
static MapPoly *bld;
static int16_t *bld_pts;

// ---------- a grid over the buildings (64 m cells): a piece looks only at the cells it sees ----------
#define GM_GCELL 256
#define GM_GN ((2 * MAP_HALF + GM_GCELL - 1) / GM_GCELL + 1)
static uint32_t *g_at;
static uint16_t *g_list;
static int g_pad = 1;  // cells round the piece to look in: the biggest building's half
static inline int gcell(int v) { v = (v + MAP_HALF) / GM_GCELL; return v < 0 ? 0 : v > GM_GN - 1 ? GM_GN - 1 : v; }
static bool build_grid() {  // each building in the one cell of its bbox's centre (they are far smaller than a cell)
  g_at = ps<uint32_t>(GM_GN * GM_GN + 1);
  if (!g_at) return false;
  auto cell = [](const MapPoly &p) { return gcell((p.y0 + p.y1) / 2) * GM_GN + gcell((p.x0 + p.x1) / 2); };
  int half = 0;
  for (int i = 0; i < MAP_BLD; i++) {
    half = max(half, max(bld[i].x1 - bld[i].x0, bld[i].y1 - bld[i].y0) / 2 + 1);
    g_at[cell(bld[i]) + 1]++;
  }
  g_pad = (half + GM_GCELL - 1) / GM_GCELL;  // (it was 1: a block-long building was cut off at some pieces' borders)
  for (int c = 0; c < GM_GN * GM_GN; c++) g_at[c + 1] += g_at[c];
  g_list = ps<uint16_t>(g_at[GM_GN * GM_GN] + 1);
  uint32_t *fill = ps<uint32_t>(GM_GN * GM_GN);
  if (!g_list || !fill) return free(fill), false;
  for (int i = 0; i < MAP_BLD; i++) {
    const int c = cell(bld[i]);
    g_list[g_at[c] + fill[c]++] = i;
  }
  free(fill);
  return true;
}

// ---------- the look: Neon Blue ----------
// (the theme's: apply_theme sets them — Neon Blue's here)
static uint32_t C_BG0 = 0x0A1838, C_BG1 = 0x01040C, C_PARK = 0x061A1C, C_WATER = 0x0B2D63, C_BLD = 0x0F2249;
static uint32_t C_ROAD[5] = {0x62C2FF, 0x4CB0FF, 0x3896F0, 0x2B74C4, 0x1F5596};
static uint32_t C_GLOW = 0x3CA0FF, C_ROUTE = 0xA6FF3D, C_ROUTE_GLOW = 0x96FF3C, C_CAR = 0xFFFFFF, C_CAR_GLOW = 0x58C8FF;
static uint32_t C_INK = 0xEAF6FF, C_DIM = 0x7FA6D6, C_ACCENT = 0x62C2FF;
static uint32_t C_DARK = 0x020816, C_LINE = 0x36709A, C_HOME_INK = 0x1A0D00, C_RIM = 0x000A1A, C_DOT = 0;
static const float WID[5] = {10, 8, 6, 4.4f, 2.8f};
enum : uint8_t { L_ROUTE = 5, L_CARGLOW = 6, NLAYERS = 7 };
static uint32_t lay_core[NLAYERS], lay_glow[NLAYERS];  // spread 565 (0x07E0F81F)
static uint8_t lay_ga[NLAYERS];                        // glow alpha 0..32
enum : uint8_t { S_PARK, S_WATER, S_BLD, S_CAR, NSETS };
static uint16_t set_col[NSETS];

static uint16_t bg_lut[1024];  // the radial background by (dx² + dy²) >> 9, in the display's order
static uint16_t fade_b[HALO_H];  // (the HUD's darkening alone; fade_k = it × the layer's alpha — the shade's Fade)
static uint16_t fade_k[HALO_H];  // 256 — as is; less — darker (the HUD reads at the top and bottom); 1/256 steps, dithered
static int16_t circ_w[HALO_H];   // per row: half-width of the glass's circle (what lies outside it is never seen)

// ---------- geometry in screen pixels ----------
// What a build makes, and the view it builds for. Two of them: the frame's (the route and the car: the layout on core 1
// builds it, both cores' bands read it) and the background job's (core 0 draws the next map picture with it, in its
// spare time). C — which one this task uses: a thread-local pointer, so the same code serves both
struct Ctx {
  Cap *caps;
  Edge *edges;
  uint16_t *cap_b, *edge_b;
  EdgeP *edge_in;
  int edge_in_max, cap_max, edge_max, cb_max;
  EdgeP car_e[8];  // the arrow: its black outline's edges first (ncar_o of them), then its own
  int ncar, ncar_o, ncap, nedge;
  uint16_t poly_id;
  uint16_t cap_at[GM_NB + 1], edge_at[GM_NB + 1];
  uint8_t *cap_lo, *cap_hi;  // (bucketing: each one's band range)
  uint8_t *edge_lo, *edge_hi;
  bool over_cap;
  float v_px, v_py, v_cr, v_sr, v_z, v_cary;
  float v_ox;    // where the world point (v_px, v_py) lands: (v_ox, v_cary)
  int VW, VH;    // the target being built: the screen, or a piece of the map's picture
  bool g_fade;   // the top and bottom darkening (the screen only)
  float sx[512], sy[512];  // (add_poly's points)
};
static Ctx ctx_frame, ctx_job;
static HALO_TLS Ctx *C = &ctx_frame;

static float v_rot, v_h, v_s;
static int v_man = -1;
static char s_speed[8], s_dist[16], s_street[48];
static bool home_vis = false, dest_vis = false;
static float home_sx, home_sy, dest_sx, dest_sy;

// ---------- the looks (18 Dec 2026: the bicycle; web/mockups/bikemap2.html — the user's picks 2, 3, 3b, 12, 13, 13d) ----------
// Where the map is (the rest of the circle is a plain panel: nothing of the picture is read there), where the rider
// stands, what the HUD shows and where. Classic — the look as it was. The look is the board's: the layer's number
// (p3's tens: the project's), then whatever a gallery card picked (face.h gallery_tick: a card's p2 10 + look) — kept in
// flash with the project's number it was picked over, so a new Load with another look in the project wins
// Tilt (19 Dec 2026, the user, by a car navigator's picture: "the map not straight from above but leaning, narrowing
// ahead, as in a game from behind the car; the turn's arrow, the metres to it and the street above" —
// web/mockups/tiltmap.html, variant 1 without the speed). The map lies on the ground seen by a camera pitched GM_TL_DEG
// from straight down: screen row y shows one line of the flat (heading-up) map — tl_fy[y] flat pixels from the rider —
// stretched by tl_inv[y]; so the turn reads a row as before, with the row's own step (blit_tilt). Far rows need a
// coarser picture: each row reads the ring (or the overview) nearest to its own scale that holds it. The look brings
// its own colours (graphite, a blue route) and roads twice as wide: the pictures are drawn anew when it comes and goes
#define GM_TL_CARY 372   // the rider's row
#define GM_TL_HZ 150     // the horizon's row (never shown: the map ends at GM_TL_Y0, faded out)
#define GM_TL_Y0 244     // the map's first row (the fade starts 10 rows above it: those would be black anyway)
#define GM_TL_DEG 60.0f
static float tl_P, tl_S, tl_C, tl_dmax;                  // the camera's distance (px), sin and cos of the pitch, the farthest depth shown
static float tl_fy[HALO_H], tl_inv[HALO_H], tl_need[HALO_H];  // per row: the flat map's row (from the rider, − ahead), 1 / scale, the picture's zoom it asks for (at camera zoom 1)
static bool tilt_on = false;                             // (the pictures are the tilt's: its colours and widths)
static float wid_k = 1;                                  // the roads' width in the pictures (× 2: Tilt)
static uint8_t pal = 0;                                  // the colours: 0 Neon Blue, 1 Roadster, 2 Tilt's graphite
// a point of the flat map (the screen as to_screen gives it) onto the tilted one; k — its scale there
static inline bool tilt_pt(float fx, float fy, float &sx, float &sy, float &k) {
  const float d = GM_TL_CARY - fy, w = tl_P + d * tl_S;
  if (d > tl_dmax || w < tl_P * 0.3f) return false;
  k = tl_P / w, sx = 233 + (fx - 233) * k, sy = GM_TL_CARY - d * tl_C * k;
  return true;
}
enum : uint8_t { LK_CLASSIC, LK_CHIP, LK_PANEL, LK_TOP, LK_CELLS, LK_SIDE, LK_WIDE, LK_TILT, LK_NFS, LK_N };  // (LK_NFS: a mode, not a pick — below)
static const char *const LK_NAME[LK_N] = {"classic", "chip", "panel", "top", "cells", "side", "wide", "tilt", "nfs"};
struct LookDef {
  int16_t car_x, car_y;  // the rider
  int16_t x0, y0, y1;    // the map: columns from x0, rows y0 .. y1 - 1 (inside the glass's circle)
  bool card, fade_top, fade_bot, north;  // the turn card at the top; the map darkened under the HUD; the N on the rim
  int16_t sign_x, sign_y, sign_w;        // the street's sign: its middle, the widest it may be (0 — none)
};
static const LookDef LK[LK_N] = {
    {233, 295, 0, 0, 466, true, true, true, true, 0, 0, 0},         // Classic
    {233, 295, 0, 0, 466, true, true, true, true, 233, 352, 300},   // Chip: all over the map (2)
    {233, 236, 0, 0, 318, true, true, false, false, 233, 318, 300}, // Panel: the numbers below (3)
    {233, 376, 0, 150, 466, false, false, false, false, 233, 150, 300},  // Top: the numbers above (3b)
    {233, 214, 0, 0, 290, false, false, false, false, 233, 290, 300},    // Cells: three in a row below (12)
    {308, 290, 150, 0, 466, false, false, false, false, 308, 348, 250},  // Side: a strip on the left (13)
    {330, 290, 196, 0, 466, false, false, false, false, 330, 348, 210},  // Wide: a wide strip, the speed huge (13d)
    {233, GM_TL_CARY, 0, GM_TL_Y0, 466, false, false, false, false, 244, 162, 268},  // Tilt: the map leaning away, as from behind the car
    {233, 233, 0, 0, 466, false, false, false, false, 0, 0, 0},          // NFS: the arrow in the very middle, nothing else
};
static uint32_t C_HOME = 0xFFB020, C_PANEL = 0x010611, C_SIGN_INK = 0x021226;
static void apply_theme() {
  struct Pal {
    uint32_t bg0, bg1, park, water, bld, road[5], glow, route, route_glow, ink, dim, accent, dark, line, home_ink, rim, dot, home,
        panel, sign_ink;
  };
  static const Pal P[3] = {
      {0x0A1838, 0x01040C, 0x061A1C, 0x0B2D63, 0x0F2249, {0x62C2FF, 0x4CB0FF, 0x3896F0, 0x2B74C4, 0x1F5596}, 0x3CA0FF, 0xA6FF3D,
       0x96FF3C, 0xEAF6FF, 0x7FA6D6, 0x62C2FF, 0x020816, 0x36709A, 0x1A0D00, 0x000A1A, 0, 0xFFB020, 0x010611, 0x021226},
      // Roadster: black and one red — the ground nearly black, the houses a dark red, the roads red (the big ones
      // brighter), the route white-hot in a red glow, the letters red
      {0x160303, 0x040000, 0x1F0504, 0x000000, 0x340807, {0xD62A20, 0xC0241B, 0xA01C15, 0x7C1510, 0x5A0F0B}, 0xFF2414, 0xFFE2DA,
       0xFF3A28, 0xFF4636, 0xA8241A, 0xFF3B2E, 0x0C0101, 0xC8261C, 0x1A0000, 0x000000, 0x5A0E0A, 0xFFE2DA, 0x0B0101, 0xFF4636},
      // Tilt: graphite — a nearly black ground, grey asphalt, the route blue, the letters white
      {0x101013, 0x0D0D10, 0x10190F, 0x0D1B2B, 0x1A1A1F, {0x787883, 0x6E6E79, 0x60606A, 0x52525B, 0x45454D}, 0x34343C, 0x2F8FFF,
       0x2F8FFF, 0xFFFFFF, 0x8E8E93, 0x2F8FFF, 0x0A0A0C, 0x2C2C30, 0x1A0D00, 0x000000, 0, 0xFFB020, 0x000000, 0xFFFFFF},
  };
  const Pal &p = P[pal < 3 ? pal : 0];
  C_BG0 = p.bg0, C_BG1 = p.bg1, C_PARK = p.park, C_WATER = p.water, C_BLD = p.bld;
  for (int i = 0; i < 5; i++) C_ROAD[i] = p.road[i];
  C_GLOW = p.glow, C_ROUTE = p.route, C_ROUTE_GLOW = p.route_glow, C_INK = p.ink, C_DIM = p.dim, C_ACCENT = p.accent;
  C_DARK = p.dark, C_LINE = p.line, C_HOME_INK = p.home_ink, C_RIM = p.rim, C_DOT = p.dot, C_HOME = p.home, C_PANEL = p.panel;
  C_SIGN_INK = p.sign_ink;
}
static uint8_t look = LK_CLASSIC;
// The NFS mode (18 Dec 2026, the user: "as in Need for Speed — the arrow exactly in the middle, always up, the map turns
// under it, no interface at all: the map, the route and the arrow"). A mode over the look picked ("classic": whichever
// of the looks above): the shade's buttons Classic and NFS (shade_watch.h SI_MAPC, SI_NFS), `gmap nfs`; kept in flash. look — what is shown
static uint8_t look_pick = LK_CLASSIC;
static bool nfs = false;
static int look_proj = -1;           // (the project's look the board's was last taken from or picked over)
static int16_t mp_xa[HALO_H], mp_xb[HALO_H];  // per row: the map's columns (xa > xb — none)
static float fa_was = -1;            // (the layer's alpha fade_k was made for; -1 — make it anew)
static char s_time[8], s_sign[48], s_hnum[8], s_hunit[4], s_dnum[8], s_dunit[4], s_hdist[16];
static int sign_w = 0;

static inline void to_screen(float x, float y, float &sx, float &sy) {
  const float dx = (x - C->v_px) * C->v_z, dy = (y - C->v_py) * C->v_z;
  sx = C->v_ox + C->v_cr * dx - C->v_sr * dy, sy = C->v_cary + C->v_sr * dx + C->v_cr * dy;
}
static void add_cap(float ax, float ay, float bx, float by, float rc, float rg, uint8_t layer) {
  Ctx &X = *C;
  if (X.ncap >= X.cap_max) { X.over_cap = true; return; }
  const float r = rg > rc ? rg : rc;
  if ((ax < -r && bx < -r) || (ax > X.VW + r && bx > X.VW + r) || (ay < -r && by < -r) || (ay > X.VH + r && by > X.VH + r)) return;
  Cap &c = X.caps[X.ncap];
  float dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy);
  if (L < 0.01f) dx = 1, dy = 0, L = 0;
  const float il = L > 0 ? 1 / L : 1;
  c.ax = ax, c.ay = ay, c.bx = bx, c.by = by, c.ux = dx * il, c.uy = dy * il, c.L = L;
  c.iux = fabsf(c.ux) > 1e-4f ? 1 / c.ux : 0, c.iuy = fabsf(c.uy) > 1e-4f ? 1 / c.uy : 0;
  c.rc = rc, c.rg = rg, c.layer = layer;
  int lo = (int)((ay < by ? ay : by) - r), hi = (int)((ay > by ? ay : by) + r) + 1;
  lo = lo < 0 ? 0 : lo, hi = hi > X.VH - 1 ? X.VH - 1 : hi;
  if (lo > hi) return;
  X.cap_lo[X.ncap] = lo / HALO_ROWS, X.cap_hi[X.ncap] = hi / HALO_ROWS;
  X.ncap++;
}
static void add_edge(float x0, float y0, float x1, float y1, uint8_t set) {
  Ctx &X = *C;
  if (X.nedge >= X.edge_max) { X.over_cap = true; return; }
  if (y0 == y1) return;
  int8_t dir = 1;
  if (y0 > y1) { float t = x0; x0 = x1, x1 = t; t = y0; y0 = y1, y1 = t; dir = -1; }
  if (y1 < 0 || y0 > X.VH) return;
  Edge &e = X.edges[X.nedge];
  e.k = (x1 - x0) / (y1 - y0), e.x0 = x0, e.y0 = y0, e.y1 = y1, e.dir = dir, e.set = set, e.pid = X.poly_id;
  int lo = (int)y0, hi = (int)y1;
  lo = lo < 0 ? 0 : lo, hi = hi > X.VH - 1 ? X.VH - 1 : hi;
  X.edge_lo[X.nedge] = lo / HALO_ROWS, X.edge_hi[X.nedge] = hi / HALO_ROWS;
  X.nedge++;
}
static void add_poly(const int16_t *p, int n, uint8_t set) {
  Ctx &X = *C;
  float fx, fy;
  to_screen(p[0] * INV_U, p[1] * INV_U, fx, fy);
  float x0 = fx, x1 = fx, y0 = fy, y1 = fy;
  float *sx = X.sx, *sy = X.sy;
  int m = 0;
  sx[m] = fx, sy[m++] = fy;
  for (int i = 1; i < n && m < 512; i++) {
    float x, y;
    to_screen(p[2 * i] * INV_U, p[2 * i + 1] * INV_U, x, y);
    sx[m] = x, sy[m++] = y;
    x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
  }
  if (x1 < 0 || x0 > X.VW || y1 < 0 || y0 > X.VH) return;
  X.poly_id = (X.poly_id + 1) & 0x3FFF;
  for (int i = 0; i < m; i++) {
    const int j = i + 1 < m ? i + 1 : 0;
    add_edge(sx[i], sy[i], sx[j], sy[j], set);
  }
}

static void bucket(int n, const uint8_t *lo, const uint8_t *hi, uint16_t *at, uint16_t *out, int max) {
  uint16_t cnt[GM_NB] = {};
  for (int i = 0; i < n; i++)
    for (int b = lo[i]; b <= hi[i]; b++) cnt[b]++;
  at[0] = 0;
  for (int b = 0; b < GM_NB; b++) at[b + 1] = at[b] + cnt[b] > max ? max : at[b] + cnt[b];
  uint16_t fill[GM_NB] = {};
  for (int i = 0; i < n; i++)  // (in order: the layers and sets stay in drawing order inside every band)
    for (int b = lo[i]; b <= hi[i]; b++) {
      const int k = at[b] + fill[b];
      if (k < at[b + 1]) out[k] = i, fill[b]++;
    }
}

// The roads by class, the small ones first, with their boxes (PSRAM): a piece asks each once (it went over all of them in
// flash five times, once a class)
struct ClsEdge { int16_t x0, y0, x1, y1; uint16_t e; uint8_t cls; };
static ClsEdge *by_cls;
static bool build_classes() {
  by_cls = ps<ClsEdge>(MAP_EDGES);
  if (!by_cls) return false;
  int n = 0;
  for (int cls = 4; cls >= 0; cls--)
    for (int i = 0; i < MAP_EDGES; i++) {
      const MapEdge &e = map_edges[i];
      if (e.cls == cls) by_cls[n++] = {e.x0, e.y0, e.x1, e.y1, (uint16_t)i, (uint8_t)cls};
    }
  return n == MAP_EDGES;
}

// the map itself — areas, then roads — inside the world rect (map units)
static void build_static(int16_t qx0, int16_t qy0, int16_t qx1, int16_t qy1) {
  auto vis = [&](int16_t x0, int16_t y0, int16_t x1, int16_t y1) { return x1 >= qx0 && x0 <= qx1 && y1 >= qy0 && y0 <= qy1; };
  // areas: parks, water, buildings (drawing order)
  for (int i = 0; i < MAP_PARK; i++) {
    const MapPoly &p = map_park[i];
    if (vis(p.x0, p.y0, p.x1, p.y1)) add_poly(map_park_pts + p.off * 2, p.n, S_PARK);
  }
  for (int i = 0; i < MAP_WATER; i++) {
    const MapPoly &p = map_water[i];
    if (vis(p.x0, p.y0, p.x1, p.y1)) add_poly(map_water_pts + p.off * 2, p.n, S_WATER);
  }
  if (C->v_z > 0.45f) {  // the cells in view and g_pad around (a building sits in the cell of its centre)
    const int gx0 = gcell(qx0) - g_pad, gx1 = gcell(qx1) + g_pad, gy0 = gcell(qy0) - g_pad, gy1 = gcell(qy1) + g_pad;
    for (int gy = gy0 < 0 ? 0 : gy0; gy <= gy1 && gy < GM_GN; gy++)
      for (int gx = gx0 < 0 ? 0 : gx0; gx <= gx1 && gx < GM_GN; gx++)
        for (uint32_t k = g_at[gy * GM_GN + gx]; k < g_at[gy * GM_GN + gx + 1]; k++) {
          const MapPoly &p = bld[g_list[k]];
          if (vis(p.x0, p.y0, p.x1, p.y1)) add_poly(bld_pts + p.off * 2, p.n, S_BLD);
        }
  }
  // roads, small classes first
  float zw = sqrtf(C->v_z);
  zw = zw < 0.75f ? 0.75f : zw > 1.25f ? 1.25f : zw;
  for (int cls = 4, at = 0; cls >= 0; cls--) {
    const float wd = WID[cls] * wid_k;  // (Tilt: wide asphalt, a thin soft edge instead of the neon's glow)
    const float rc = wd * zw * 0.5f, rg = (wid_k > 1 ? wd + 6 : wd * 2.6f + 4) * zw * 0.5f;
    for (; at < MAP_EDGES && by_cls[at].cls == cls; at++) {
      const ClsEdge &b = by_cls[at];
      if (!vis(b.x0, b.y0, b.x1, b.y1)) continue;
      const MapEdge &e = map_edges[b.e];
      const int16_t *p = map_epts + e.off * 2;
      float ax, ay, bx, by;
      to_screen(p[0] * INV_U, p[1] * INV_U, ax, ay);
      for (int k = 1; k < e.n; k++) {
        to_screen(p[2 * k] * INV_U, p[2 * k + 1] * INV_U, bx, by);
        add_cap(ax, ay, bx, by, rc, rg, cls);
        ax = bx, ay = by;
      }
    }
  }
}

// what moves: the route ahead and the car (screen)
static void build_live() {
  Ctx &X = *C;
  float zw = sqrtf(X.v_z);
  zw = zw < 0.75f ? 0.75f : zw > 1.25f ? 1.25f : zw;
  if (!opt_noroute && !roam && look == LK_TILT) {  // Tilt: the route laid on the leaning map, thinner with the distance
    const float rc = 5 * zw, rg = 11 * zw;
    float x, y, fx0, fy0, fx1, fy1, ax = 0, ay = 0, ak = 1, bx, by, bk;
    rat(v_s, x, y), to_screen(x, y, fx0, fy0);
    bool have = tilt_pt(fx0, fy0, ax, ay, ak);
    const int i0 = ridx(v_s), i1 = ridx(v_s + 1800) + 1, last = i1 < rt.n - 1 ? i1 : rt.n - 1;
    for (int i = i0 + 1; i <= last; i++) {
      to_screen(rt.x[i], rt.y[i], fx1, fy1);
      if (fy0 < GM_TL_CARY - tl_dmax - 200 && fy1 < GM_TL_CARY - tl_dmax - 200) { fx0 = fx1, fy0 = fy1, have = false; continue; }  // (both far beyond)
      const float L = sqrtf((fx1 - fx0) * (fx1 - fx0) + (fy1 - fy0) * (fy1 - fy0));
      int n = (int)(L * (1.0f / 48)) + 1;  // (a long stretch in pieces: its width follows the distance)
      n = n > 16 ? 16 : n;
      for (int j = 1; j <= n; j++) {
        const float t = (float)j / n;
        if (!tilt_pt(fx0 + (fx1 - fx0) * t, fy0 + (fy1 - fy0) * t, bx, by, bk)) { have = false; continue; }
        if (!have) { ax = bx, ay = by, ak = bk, have = true; continue; }
        if (!(i == last && j == n) && (bx - ax) * (bx - ax) + (by - ay) * (by - ay) < 64) continue;
        const float k = (ak + bk) * 0.5f, r = rc * k;
        add_cap(ax, ay, bx, by, r < 1 ? 1 : r, rg * k, L_ROUTE);
        ax = bx, ay = by, ak = bk;
      }
      fx0 = fx1, fy0 = fy1;
    }
  } else if (!opt_noroute && !roam) {  // the route ahead (2.4 km)
    const float rc = 2.5f * zw, rg = 8 * zw;
    float x, y, ax, ay, bx, by;
    // (NFS, the user: "it must not eat the route — the route stays behind the arrow": from 900 m back, more than the
    // glass shows at the far zoom)
    const float s0 = look == LK_NFS ? (v_s > 900 ? v_s - 900 : 0) : v_s;
    rat(s0, x, y);
    to_screen(x, y, ax, ay);
    const int i0 = ridx(s0), i1 = ridx(v_s + 2400) + 1;
    // (a rounded corner's points are ~2 m apart: one capsule per 10 px of screen, or each glow overlapping the next
    // costs the bands ~3 ms a frame and overflows the internal capsule list)
    const int last = i1 < rt.n - 1 ? i1 : rt.n - 1;
    for (int i = i0 + 1; i <= last; i++) {
      to_screen(rt.x[i], rt.y[i], bx, by);
      if (i < last && (bx - ax) * (bx - ax) + (by - ay) * (by - ay) < 100) continue;
      add_cap(ax, ay, bx, by, rc, rg, L_ROUTE);
      ax = bx, ay = by;
    }
  }
  // The car: the arrow with a black outline, no round glow behind it (18 Dec 2026, the user: "like the arrows on those
  // racing minimaps — no round rim, a black edging; and some 10 % bigger, no more"). The outline — the arrow's shape
  // 3 px out (its tip cut at 6), drawn first; the arrow itself was 22 × 26, now × 1.1
  X.ncar = 0;
  for (int pass = 0; pass < 2; pass++) {
    const float a = v_rot + v_h + PI_F / 2, c = cosf(a), s = sinf(a);
    static const float PX[2][4] = {{0, 16.1f, 0, -16.1f}, {0, 12.1f, 0, -12.1f}};
    static const float PY[2][4] = {{-22.5f, 16.5f, 8.9f, 16.5f}, {-16.5f, 12.1f, 5.5f, 12.1f}};
    const float *px = PX[pass], *py = PY[pass];
    float sx[4], sy[4];
    for (int i = 0; i < 4; i++) sx[i] = X.v_ox + c * px[i] - s * py[i], sy[i] = X.v_cary + s * px[i] + c * py[i];
    if (look == LK_TILT)  // (a plain triangle lying on the ground: bigger, no notch, squashed as the ground is)
      for (int i = 0; i < 4; i++) {
        const float qx = px[i] * 1.9f, qy = (i == 2 ? py[1] : py[i]) * 1.9f;
        sx[i] = X.v_ox + c * qx - s * qy, sy[i] = X.v_cary + (s * qx + c * qy) * 0.74f;
      }
    if (pass) X.ncar_o = X.ncar;
    for (int i = 0; i < 4; i++) {
      float ax = sx[i], ay = sy[i], bx = sx[(i + 1) & 3], by = sy[(i + 1) & 3];
      if (ay == by) continue;
      if (ay > by) { float q = ax; ax = bx, bx = q; q = ay; ay = by, by = q; }
      EdgeP &e = X.car_e[X.ncar++];
      e.k = (bx - ax) / (by - ay), e.r0 = (int16_t)iceil(ay - 0.5f), e.r1 = (int16_t)(iceil(by - 0.5f) - 1);
      e.x = ax + (e.r0 + 0.5f - ay) * e.k, e.pid = S_CAR << 14;
    }
  }
}

static void build_finish() {
  Ctx &X = *C;
  bucket(X.ncap, X.cap_lo, X.cap_hi, X.cap_at, X.cap_b, X.cb_max);
  bucket(X.nedge, X.edge_lo, X.edge_hi, X.edge_at, X.edge_b, X.edge_in_max);
  for (int k = 0; k < X.edge_at[GM_NB]; k++) {  // packed: rows and x at a row's centre, no float compares per row
    const Edge &e = X.edges[X.edge_b[k]];
    EdgeP &o = X.edge_in[k];
    o.k = e.k, o.r0 = (int16_t)iceil(e.y0 - 0.5f), o.r1 = (int16_t)(iceil(e.y1 - 0.5f) - 1);
    o.x = e.x0 + (o.r0 + 0.5f - e.y0) * e.k, o.pid = e.pid | e.set << 14;
  }
}

// A frame's capsules (a few dozen) are read from internal RAM: in PSRAM each read missed the cache the turn keeps flooding
#define GM_ICAP 192
#define GM_ICB 1536
static Cap *icaps, *ps_caps;
static uint16_t *icb, *ps_cb;

// ---------- drawing a row ----------
static inline __attribute__((always_inline)) uint16_t blend565(uint16_t dst, uint32_t src32, int a) {  // native 565, a 0..32
  uint32_t d = spread(dst);
  d = ((d * (32 - a) + src32 * a) >> 5) & 0x07E0F81F;
  return (uint16_t)(d | (d >> 16));
}
// a horizontal interval [xl, xr) of the row: full pixels written (a = 32) or blended, the ends by their coverage
static HALO_TLS bool in_pic = false;  // (drawing a picture's piece, the job)
static void GM_HOT __attribute__((optimize("O2"))) span(uint16_t *row, float xl, float xr, int x0, int x1, uint32_t c32, uint16_t cpx, int a) {
  if (xl < x0) xl = x0;
  if (xr > x1 + 1) xr = x1 + 1;
  if (xr <= xl) return;
  const int il = (int)xl, ir = (int)xr;
  if (il == ir) {
    const int cv = (int)((xr - xl) * a + 0.5f);
    if (cv > 0) row[il] = HALO_PX(blend565(HALO_PX(row[il]), c32, cv));
    return;
  }
  const int cl = (int)((il + 1 - xl) * a + 0.5f);
  if (cl > 0) row[il] = HALO_PX(blend565(HALO_PX(row[il]), c32, cl));
  if (a >= 32) {
    if (ir - 1 >= il + 1) halo_span(row, il + 1, ir - 1, cpx);
  } else {
    for (int x = il + 1; x < ir; x++) row[x] = HALO_PX(blend565(HALO_PX(row[x]), c32, a));
  }
  if (ir <= x1) {
    const int cr = (int)((xr - ir) * a + 0.5f);
    if (cr > 0) row[ir] = HALO_PX(blend565(HALO_PX(row[ir]), c32, cr));
  }
}
// a capsule's interval on the row through yc
static inline bool GM_HOT cap_span(const Cap &c, float yc, float r, float &xl, float &xr) {
  // (rows the capsule doesn't reach: out at once — most of a band's capsules miss most of its rows, 15 Dec 2026)
  if (yc < (c.ay < c.by ? c.ay : c.by) - r || yc > (c.ay > c.by ? c.ay : c.by) + r) return false;
  float lo = -1e9f, hi = 1e9f;
  const float dy = yc - c.ay;
  bool body = c.L > 0;
  if (body) {
    if (c.iuy != 0) {  // the strip |distance to the line| ≤ r
      const float xm = c.ax + dy * c.ux * c.iuy, hw = r * fabsf(c.iuy);
      lo = xm - hw, hi = xm + hw;
    } else if (fabsf(dy) > r) body = false;
    if (body) {  // the slab 0 ≤ along ≤ L
      if (c.iux != 0) {
        float t0 = c.ax - dy * c.uy * c.iux, t1 = t0 + c.L * c.iux;
        if (t0 > t1) { const float t = t0; t0 = t1, t1 = t; }
        lo = lo > t0 ? lo : t0, hi = hi < t1 ? hi : t1;
      } else {
        const float g = dy * c.uy;
        if (g < 0 || g > c.L) body = false;
      }
    }
    if (body && lo > hi) body = false;
  }
  bool any = body;
  float a = lo, b = hi;
  const float r2 = r * r;
  const float da = yc - c.ay, db = yc - c.by;
  if (da * da < r2) {
    const float h = fsqrt(r2 - da * da);
    a = any ? (a < c.ax - h ? a : c.ax - h) : c.ax - h, b = any ? (b > c.ax + h ? b : c.ax + h) : c.ax + h, any = true;
  }
  if (c.L > 0 && db * db < r2) {
    const float h = fsqrt(r2 - db * db);
    a = any ? (a < c.bx - h ? a : c.bx - h) : c.bx - h, b = any ? (b > c.bx + h ? b : c.bx + h) : c.bx + h, any = true;
  }
  xl = a, xr = b;
  return any;
}

// The areas of rows ya..yb (one band of the buckets; a picture's piece): one area at a time — its edges lie together —
// over all its rows at once, a few crossings a row, even-odd
static void GM_HOT areas_band(int ya, int yb) {
  Ctx &X = *C;
  const int x0 = hb.x0, x1 = hb.x1, b = ya / HALO_ROWS;
  float CX8[HALO_ROWS][8];
  uint8_t CN[HALO_ROWS];
  int k = X.edge_at[b];
  const int ke = X.edge_at[b + 1];
  while (k < ke) {
    const uint16_t pid = X.edge_in[k].pid;
    int ra = 1 << 14, rb = -1;
    memset(CN, 0, HALO_ROWS);
    for (; k < ke && X.edge_in[k].pid == pid; k++) {
      const EdgeP &e = X.edge_in[k];
      const int r0 = e.r0 > ya ? e.r0 : ya, r1 = e.r1 < yb ? e.r1 : yb;
      if (r0 > r1) continue;
      ra = r0 < ra ? r0 : ra, rb = r1 > rb ? r1 : rb;
      float x = e.x + (r0 - e.r0) * e.k;
      for (int y = r0; y <= r1; y++, x += e.k) {
        float *Xs = CX8[y - ya];
        int i = CN[y - ya];
        if (i >= 8) continue;
        CN[y - ya] = i + 1;
        while (i > 0 && Xs[i - 1] > x) Xs[i] = Xs[i - 1], i--;
        Xs[i] = x;
      }
    }
    if (rb < 0) continue;
    const uint16_t cpx = set_col[pid >> 14];
    for (int y = ra; y <= rb; y++) {
      const float *Xs = CX8[y - ya];
      const int n = CN[y - ya];
      uint16_t *row = gm_row(y);
      for (int i = 0; i + 1 < n; i += 2)
        if (Xs[i + 1] > x0 && Xs[i] < x1 + 1) {  // whole pixels whose centre is inside (no blending: dark areas)
          int l = (int)(Xs[i] + 0.5f), r = (int)(Xs[i + 1] + 0.5f) - 1;
          l = l < x0 ? x0 : l, r = r > x1 ? x1 : r;
          halo_span(row, l, r, cpx);
        }
    }
  }
}

// The fade done by the turn as it writes the map: the route and the car on such a row then take colours already faded
static HALO_TLS bool fade_done = false;
static inline uint32_t fade32(uint32_t c, int fk) { return (c * (uint32_t)(fk >> 3) >> 5) & 0x07E0F81F; }
static inline uint16_t px32(uint32_t c) { return HALO_PX((uint16_t)(c | (c >> 16))); }
static const uint8_t B4[4][4] = {{0, 4, 1, 5}, {6, 2, 7, 3}, {1, 5, 0, 4}, {7, 3, 6, 2}};  // (the fade's dither)
// The roads of the map's picture, by each pixel's distance d to the capsule's axis (drawn once, in core 0's spare time: a
// sqrt a pixel is affordable there). The core: covered by r_core + ½ − d, an edge one pixel soft at any angle; the glow
// fading out as (r_glow − d) / (r_glow − r_core). Per pixel the layer's capsules take the max (they overlap at every
// joint), then the glow and the core are blended once
#define GM_CVB 32   // a piece of a picture drawn at a time: rows …
#define GM_CVW 256  // … and at most this many columns
// The job's own buffers (one piece at a time): internal RAM; with the phone's link (FN_WXBLE) in PSRAM — init (with the
// shade on the screen too only 8 KB of internal RAM were left during a visit and a request was refused, 15 Dec 2026)
#if FN_WXBLE
#define GM_JOBBUF(T, n, own) static T *n = nullptr;
#else
static float pc_GA_[GM_CVW + 2], pc_CA_[GM_CVW + 2];
static uint32_t sp_col_[GM_CVW + 2], sp_sr_[3][GM_CVW + 2];
static uint16_t sp_tl_[(GM_CVW / 8) * 64];
#define GM_JOBBUF(T, n, own) static T *n = own;
#endif
GM_JOBBUF(float, pc_GA, pc_GA_)
GM_JOBBUF(float, pc_CA, pc_CA_)
GM_JOBBUF(uint32_t, sp_col, sp_col_)
GM_JOBBUF(uint32_t, sp_sr, sp_sr_[0])
GM_JOBBUF(uint16_t, sp_tl, sp_tl_)
static void pic_caps(uint16_t *row, int k, int k1, float yc, int x0, int x1, uint32_t g32, int ga, uint32_t c32) {
  float *GA = pc_GA, *CA = pc_CA;  // (only the picture's rows: one at a time — the job)
  Ctx &X = *C;
  if (x1 >= GM_CVW + 2) return;
  for (int x = x0; x <= x1; x++) GA[x] = CA[x] = 0;
  int lo = x1 + 1, hi = x0 - 1;
  for (int i = k; i < k1; i++) {
    const Cap &c = X.caps[X.cap_b[i]];
    float xl, xr;
    if (!cap_span(c, yc, c.rg, xl, xr) || xr <= x0 || xl >= x1 + 1) continue;
    int xa = (int)xl, xb = (int)xr;
    xa = xa < x0 ? x0 : xa, xb = xb > x1 ? x1 : xb;
    lo = xa < lo ? xa : lo, hi = xb > hi ? xb : hi;
    const float py = yc - c.ay, rg2 = c.rg * c.rg, ig = c.rg > c.rc ? 1 / (c.rg - c.rc) : 0;
    for (int x = xa; x <= xb; x++) {
      const float px = x + 0.5f - c.ax;
      float t = px * c.ux + py * c.uy;
      t = t < 0 ? 0 : t > c.L ? c.L : t;
      const float dx = px - c.ux * t, dy = py - c.uy * t, d2 = dx * dx + dy * dy;
      if (d2 >= rg2) continue;
      const float d = sqrtf(d2);
      float g = (c.rg - d) * ig;
      g = g > 1 ? 1 : g;
      float cv = c.rc + 0.5f - d;
      cv = cv < 0 ? 0 : cv > 1 ? 1 : cv;
      if (g > GA[x]) GA[x] = g;
      if (cv > CA[x]) CA[x] = cv;
    }
  }
  const float gpeak = ga * 2.6f;  // (the flat band's alpha × 2.6: a bit more light over the band than it had)
  for (int x = lo; x <= hi; x++) {
    uint16_t px = HALO_PX(row[x]);
    const int a = (int)(GA[x] * gpeak + 0.5f), b = (int)(CA[x] * 32 + 0.5f);
    if (a > 0) px = blend565(px, g32, a > 32 ? 32 : a);
    if (b > 0) px = blend565(px, c32, b);
    row[x] = HALO_PX(px);
  }
}
static void GM_HOT __attribute__((optimize("O2"))) draw_row(int y) {
  Ctx &X = *C;
  const int fkr = fade_done && X.g_fade ? fade_k[y] : 256;  // (< 256: the map here is faded, fade what goes on it)
  const int core = xPortGetCoreID() & 1;
  uint16_t *row = gm_row(y);
  const int x0 = hb.x0, x1 = hb.x1;
  const float yc = y + 0.5f;
  const int b = y / HALO_ROWS;
  {  // capsules: per layer the glow pass, then the core pass
    int k = X.cap_at[b];
    const int ke = X.cap_at[b + 1];
    while (k < ke) {
      const uint8_t layer = X.caps[X.cap_b[k]].layer;
      int k1 = k;
      while (k1 < ke && X.caps[X.cap_b[k1]].layer == layer) k1++;
      float xl, xr;
      const uint32_t g32 = fkr < 256 ? fade32(lay_glow[layer], fkr) : lay_glow[layer];
      const int ga = lay_ga[layer];
      if (in_pic) {  // the picture's roads by each pixel's distance, see pic_caps
        pic_caps(row, k, k1, yc, x0, x1, g32, ga, lay_core[layer]);
        k = k1;
        continue;
      }
      // (the core pass only over the capsules whose glow met this row and these columns: the core lies inside the glow)
      uint8_t hit[64];
      int nh = 0;
      {  // the glow: the union of the layer's intervals, blended once (capsules overlap at every joint)
        static float GL[2][256], GR[2][256];
        float *A = GL[core], *B = GR[core];
        int n = 0;
        for (int i = k; i < k1; i++) {
          const Cap &c = X.caps[X.cap_b[i]];
          if (!cap_span(c, yc, c.rg, xl, xr) || xr <= x0 || xl >= x1 + 1 || n >= 256) continue;
          if (nh < 64 && i - k < 256) hit[nh++] = (uint8_t)(i - k);
          else nh = 65;  // (too many: the core pass over all)
          int j = n++;
          while (j > 0 && A[j - 1] > xl) A[j] = A[j - 1], B[j] = B[j - 1], j--;
          A[j] = xl, B[j] = xr;
        }
        for (int i = 0; i < n;) {
          float l = A[i], r = B[i++];
          while (i < n && A[i] <= r) r = B[i] > r ? B[i] : r, i++;
          span(row, l, r, x0, x1, g32, 0, ga);
        }
      }
      const uint32_t c32 = fkr < 256 ? fade32(lay_core[layer], fkr) : lay_core[layer];
      const uint16_t cpx = px32(c32);
      if (nh <= 64)
        for (int h = 0; h < nh; h++) {
          const Cap &c = X.caps[X.cap_b[k + hit[h]]];
          if (c.rc > 0 && cap_span(c, yc, c.rc, xl, xr) && xr > x0 && xl < x1 + 1) span(row, xl, xr, x0, x1, c32, cpx, 32);
        }
      else
        for (int i = k; i < k1; i++) {
          const Cap &c = X.caps[X.cap_b[i]];
          if (c.rc > 0 && cap_span(c, yc, c.rc, xl, xr) && xr > x0 && xl < x1 + 1) span(row, xl, xr, x0, x1, c32, cpx, 32);
        }
      k = k1;
    }
  }
  for (int pass = 0; pass < 2 && X.ncar; pass++) {  // the car on top of the route: its black outline, then the arrow
    int n = 0;
    float Xs[8];
    for (int k = pass ? X.ncar_o : 0, k1 = pass ? X.ncar : X.ncar_o; k < k1; k++) {
      const EdgeP &e = X.car_e[k];
      if (y < e.r0 || y > e.r1) continue;
      const float x = e.x + (y - e.r0) * e.k;
      int i = n++;
      while (i > 0 && Xs[i - 1] > x) Xs[i] = Xs[i - 1], i--;
      Xs[i] = x;
    }
    const uint32_t c32 = !pass ? 0 : fkr < 256 ? fade32(spread(HALO_PX(set_col[S_CAR])), fkr) : spread(HALO_PX(set_col[S_CAR]));
    const uint16_t cpx = px32(c32);
    for (int i = 0; i + 1 < n; i += 2) span(row, Xs[i], Xs[i + 1], x0, x1, c32, cpx, 32);
  }
}

// ---------- the map drawn into a picture (north up), each frame turned onto the screen ----------
// The picture is a ring (15 Dec 2026): pixel (gu, gv) of the world's own grid at its zoom — g = (x + GM_GOFF) · z —
// lives at (gu & 1023, gv & 1023). What it holds is a rectangle V of that grid, at most 1024 a side; as the car goes,
// the job draws the strip ahead into the cells the strip behind gave up — nothing copied (the two pictures and their
// copying moved 8.3 M pixels for every 1.5 M drawn). The second picture is only for a new zoom (or a jump).
// Three rings, one a zoom, all kept drawn round the rider (18 Dec 2026, the user: "no blur at all when I switch the
// zoom, even two taps in a row"): a tap only changes which one the frame reads — nothing to wait for. To fit three,
// a ring holds 896, not 1024: cell g lives at g mod 896 (the job's own sum, a piece at a time); the frame's turn still
// reads through tables of 1024 with & 1023 — filled each layout for what V holds (V is at most 896 wide, so g & 1023
// names one cell of it)
#define GM_CVS 896   // a ring: CVS × CVS, RGB565, PSRAM (1.7 MB each, three; the overview 1 MB)
#define GM_RING 1024 // the span of the frame's tables
#define GM_NR 3
#define GM_AHEAD 96  // px: how far ahead of the screen's middle a ring is aimed (448 − 96 − 31 the snap = 321 behind:
                     // the circle, 236, and a third more — a ring is read at up to × 1.36 while the zoom is on its way)
static const float GM_RZ[GM_NR] = {0.6f, 1, 1.6f};  // (the layer's zooms: GM_ZOOMS below)
#define GM_OVS 704   // the overview: the whole district at ~0.3 px a metre
#define GM_GOFF 2400.0f  // m: the world's grid starts this far west/north of the centre (every g ≥ 0: the map's edge, the
                         // look whose middle is 235 m ahead of the rider, half a ring at × 0.6 — 2000 was 50 m short)
static Pic pic_r[GM_NR], pic_ov;
static Pic *volatile front = &pic_r[1];      // the wanted zoom's ring
static const Pic *shown = &pic_r[1];         // what this frame's bands read (a ring — at rest the front; or the overview)
static volatile bool rg_ok[GM_NR];           // the ring holds a picture (false — to be drawn anew, whole)
static volatile bool rg_urgent[GM_NR];       // the circle is near its edge
static uint32_t *cv_roff, ov_roff[GM_OVS];   // (cv_: a ring's cells, PSRAM — the job's; ov_, fr_: the turn's, internal)
static uint16_t *cv_coff, ov_coff[GM_OVS];
static uint32_t fr_ro[GM_RING];              // the shown ring's cells by g & 1023, for what V holds (the layout fills)
static uint16_t fr_co[GM_RING];
static const int gm_pad = 5;
static bool pic_init(Pic &p, int S, uint32_t *ro, uint16_t *co) {
  // A row of tiles GM_PAD tiles longer than the picture: the data cache (32 KB, 8 ways, 32-byte lines) is 32 groups of
  // 128 bytes — a tile — so a step of b tile rows and a tiles lands in group (b·PAD + a) mod 32. PAD 1 (till 15 Dec 2026)
  // fixed 90° but put the diagonal (a = −1, b = 1) in group 0: every tile of it in the same sets — the turn at 45° took
  // 51 ms a screen against 22 at 0–30°
  const int tr = (S >> 3) + gm_pad;
  p.S = S, p.size = (uint32_t)(S >> 3) * tr * 64, p.ro = ro, p.co = co, p.ring = S == GM_CVS;
  p.px = (uint16_t *)heap_caps_aligned_calloc(64, p.size, 2, MALLOC_CAP_SPIRAM);  // (a tile — whole cache lines)
  if (!p.px) return false;
  for (int i = 0; i < S; i++) p.ro[i] = (uint32_t)(((i >> 3) * tr) << 6 | (i & 7) << 3), p.co[i] = (uint16_t)((i >> 3) << 6 | (i & 7));
  p.vu0 = p.vu1 = p.vv0 = p.vv1 = 0;
  return true;
}
static inline int cell(const Pic *P, int g) { return P->ring ? g % GM_CVS : g; }  // (g ≥ 0: GM_GOFF)
static inline int floor32(float v) { const int i = (int)(v + 65536) - 65536; return i & ~31; }
// The rectangle the frame may read (V as the layout saw it, for the shown picture) and the layouts counted: the job
// gives cells up (V made smaller), then waits two layouts before drawing into them — no band reads them after that
static int fv_u0, fv_u1, fv_v0, fv_v1;
static volatile uint32_t fv_seq = 0;
static uint16_t *cv_strip;  // one piece with a pixel of margin all round, drawn as the screen is, then smoothed in
static bool cv_ok = false, ov_ok = false, cv_had = false;  // (cv_had: a picture was shown since the start)
static uint16_t cv_bg;
// The job: a whole picture (the overview; a new zoom's ring — its middle first when quick): rows jb_ra..jb_rb,
// columns jb_ua..jb_ub of its grid
static Pic *jb_pic = nullptr;
static int jb_next = -1, jb_u = 0, jb_ra = 0, jb_rb = 0, jb_ua = 0, jb_ub = 0;

// The smoothing, [1 2 1] × [1 2 1] / 16: every edge two pixels soft (a hard one's stairs crawl as the map turns)
#define GM_SPR(px) ({ const uint32_t c_ = HALO_PX(px); (c_ | (c_ << 16)) & 0x07E0F81F; })
static void GM_HOT __attribute__((optimize("O2"))) smooth_piece(Pic *P, int c0, int u0, int w, int SW) {
  uint32_t *col = sp_col, (*sr)[GM_CVW + 2] = (uint32_t (*)[GM_CVW + 2])sp_sr;  // (one piece at a time)
  uint16_t *tl = sp_tl;
  for (int k = 0; k < 2; k++)
    for (int j = 0; j < SW; j++) sr[k][j] = GM_SPR(cv_strip[(size_t)k * SW + j]);
  for (int r8 = 0; r8 < GM_CVB; r8 += 8) {
    for (int r = r8; r < r8 + 8; r++) {
      uint32_t *a = sr[r % 3], *b = sr[(r + 1) % 3], *c = sr[(r + 2) % 3];
      const uint16_t *src = cv_strip + (size_t)(r + 2) * SW;
      for (int j = 0; j < SW; j++) {
        const uint32_t v = GM_SPR(src[j]);
        c[j] = v, col[j] = a[j] + 2 * b[j] + v;
      }
      uint16_t *o = tl + (r & 7) * 8;
      for (int i = 0; i < w; i++) {
        uint32_t t = col[i] + 2 * col[i + 1] + col[i + 2];
        t = (t >> 4) & 0x07E0F81F;
        o[(i >> 3) << 6 | (i & 7)] = HALO_PX((uint16_t)(t | (t >> 16)));
      }
    }
    uint16_t *d = P->px + P->ro[c0 + r8] + P->co[u0];
    for (int t = 0; t < (w >> 3); t++) memcpy(d + t * 64, tl + t * 64, 128);
  }
}
// One piece (grid rows gv0 .. gv0+CVB−1, columns gu0 .. gu0+w−1; never across an 896 line of the ring) of picture P:
// the screen's own code aimed at the piece (C — the job's context)
static uint64_t jb_cyc[6];  // (measure, the job: static, finish, areas, rows, smoothing, -)
static uint32_t jb_rpx, jb_strips;  // (pixels drawn; the ring's strips)
static volatile uint32_t jb_pieces = 0;  // (pieces drawn: did the job draw during a frame)
static void render_piece(Pic *P, int gv0, int gu0, int w) {
  Ctx &X = *C;
  uint32_t q0 = GM_CC0(), q1;
  jb_rpx += (uint32_t)w * GM_CVB, jb_pieces = jb_pieces + 1;
  const HaloBand s_hb = hb;
  const int SW = w + 2, H = GM_CVB + 2;  // (the margin: the smoothing reads every pixel's neighbours)
  const float z = P->z;
  X.v_px = P->ox, X.v_py = P->oy, X.v_cr = 1, X.v_sr = 0, X.v_z = z, X.v_ox = -(float)(gu0 - 1), X.VW = SW, X.VH = H;
  X.g_fade = false, X.ncar = X.ncar_o = 0, X.v_cary = -(float)(gv0 - 1);
  in_pic = true;
  const float m = 24 / z, wx0 = P->ox + (gu0 - 1) / z, wx1 = P->ox + (gu0 + w + 1) / z;
  const float wy0 = P->oy + (gv0 - 1) / z, wy1 = P->oy + (gv0 + GM_CVB + 1) / z;
  X.ncap = X.nedge = 0;
  build_static((int16_t)((wx0 - m) * MAP_UNIT), (int16_t)((wy0 - m) * MAP_UNIT), (int16_t)((wx1 + m) * MAP_UNIT),
               (int16_t)((wy1 + m) * MAP_UNIT));
  q1 = GM_CC0(), jb_cyc[0] += q1 - q0, q0 = q1;
  build_finish();
  q1 = GM_CC0(), jb_cyc[1] += q1 - q0, q0 = q1;
  for (int b = 0; b * HALO_ROWS < H; b++) {
    const int rows = H - b * HALO_ROWS < HALO_ROWS ? H - b * HALO_ROWS : HALO_ROWS;
    hb.buf = cv_strip + (size_t)b * HALO_ROWS * SW, hb.y = b * HALO_ROWS, hb.rows = rows;
    hb.x0 = 0, hb.x1 = SW - 1, hb.bx = 0, hb.w = SW;
    for (int y = hb.y; y < hb.y + rows; y++) halo_span(gm_row(y), 0, SW - 1, cv_bg);
    areas_band(hb.y, hb.y + rows - 1);
    q1 = GM_CC0(), jb_cyc[2] += q1 - q0, q0 = q1;
    for (int y = hb.y; y < hb.y + rows; y++) draw_row(y);
    q1 = GM_CC0(), jb_cyc[3] += q1 - q0, q0 = q1;
  }
  smooth_piece(P, cell(P, gv0), cell(P, gu0), w, SW);
  jb_cyc[4] += GM_CC0() - q0;
  in_pic = false;
  hb = s_hb;
}
// Columns gu0 .. gu1−1 of the 32 rows from gv0: pieces of at most CVW, cut at the ring's 1024 lines
static void render_run(Pic *P, int gv0, int gu0, int gu1) {
  while (gu0 < gu1) {
    int w = gu1 - gu0 < GM_CVW ? gu1 - gu0 : GM_CVW;
    if (P->ring) {
      const int to_line = GM_CVS - gu0 % GM_CVS;
      if (w > to_line) w = to_line;
    }
    render_piece(P, gv0, gu0, w);
    gu0 += w;
  }
}
// The job's next piece; true — the job is done (V is the whole of it then)
static bool job_step() {
  const int w = jb_ub - jb_u < GM_CVW ? jb_ub - jb_u : GM_CVW;
  render_run(jb_pic, jb_next, jb_u, jb_u + w);
  if ((jb_u += w) >= jb_ub) jb_u = jb_ua, jb_next += GM_CVB;
  if (jb_next < jb_rb) return false;
  jb_pic->vv0 = jb_ra, jb_pic->vv1 = jb_rb, jb_pic->vu0 = jb_ua, jb_pic->vu1 = jb_ub;
  return true;
}
// The ring grown toward its target T (tu0, tv0: CVS a side), a strip at a time, the side most behind first. A strip:
// the far side's cells given up (V smaller), two layouts waited, the strip drawn piece by piece, then V takes it
static int ts_axis = 0, ts_side = 0, ts_a = 0, ts_w = 0, ts_r = 0, ts_c = 0;  // (0 — none, 1 — columns, 2 — rows)
static uint32_t ts_seq = 0;
// A strip waits till it is 128 wide (a piece's build reads its margin too: a 32-wide strip cost 3× its pixels) — the
// circle is ~400 px inside the ring's leading side, so it may lag that much; urgent (the circle near V's edge) — any
// Which ring: the front first, then the others (theirs at most 128 wide — the front never waits long behind them);
// only_front — while a whole picture is being drawn: just the front's urgent strips, between its pieces
static Pic *ts_pic = nullptr;
static int tor_step(bool only_front) {  // 0 — nothing to do, 1 — a piece drawn, 2 — waiting for the layouts
  Pic *const F = front;
  if (!ts_axis) {
    int k = -1, best = 0;
    bool urgent = false;
    Pic *P = nullptr;
    for (int n = 0; n < (only_front ? 1 : GM_NR) && k < 0; n++) {
      P = n == 0 ? F : &pic_r[(int)(F - pic_r) >= n ? n - 1 : n];
      const int ri = (int)(P - pic_r);
      if (!rg_ok[ri]) continue;
      urgent = rg_urgent[ri];
      if (only_front && !urgent) return 0;
      const int S = P->S, tu0 = P->tu0, tv0 = P->tv0;
      const int d[4] = {P->vu0 - tu0, tu0 + S - P->vu1, P->vv0 - tv0, tv0 + S - P->vv1};  // west, east, north, south
      best = urgent ? 31 : 127;
      for (int i = 0; i < 4; i++)
        if (d[i] > best) best = d[i], k = i;
    }
    if (k < 0) return 0;
    ts_pic = P;
    const int S = P->S;
    // (urgent — at most 96: V takes a strip only when all of it is drawn, and a 256 one, ~0.8 s, came after the circle
    // had left the ring — a new route the other way, half a second of the overview)
    const int wmax = urgent ? 96 : P == F ? 256 : 128;
    ts_w = (best & ~31) < wmax ? best & ~31 : wmax;
    ts_axis = k < 2 ? 1 : 2, ts_side = k & 1 ? 1 : -1, ts_seq = 0;
    volatile int &lo = ts_axis == 1 ? P->vu0 : P->vv0, &hi = ts_axis == 1 ? P->vu1 : P->vv1;
    ts_a = ts_side > 0 ? hi : lo - ts_w;
    if (hi - lo + ts_w > S) {  // give up the far side's cells (one number changed: the frame reads it whole)
      if (ts_side > 0) lo = hi + ts_w - S;
      else hi = lo - ts_w + S;
      __sync_synchronize();
      ts_seq = fv_seq + 2;
    }
    ts_r = ts_axis == 1 ? P->vv0 : ts_a, ts_c = P->vu0;
  }
  Pic *const P = ts_pic;
  if (only_front && P != F) return 0;  // (another ring's strip: it waits)
  if (ts_seq && (int32_t)(fv_seq - ts_seq) < 0) return 2;
  if (ts_axis == 1) {
    if (ts_r < P->vv1) render_run(P, ts_r, ts_a, ts_a + ts_w), ts_r += GM_CVB;
    if (ts_r < P->vv1) return 1;
    if (ts_side > 0) P->vu1 = P->vu1 + ts_w;
    else P->vu0 = P->vu0 - ts_w;
  } else {
    const int e = ts_c + GM_CVW < P->vu1 ? ts_c + GM_CVW : P->vu1;
    if (ts_c < e) render_run(P, ts_r, ts_c, e);
    if ((ts_c = e) >= P->vu1) ts_c = P->vu0, ts_r += GM_CVB;
    if (ts_r < ts_a + ts_w) return 1;
    if (ts_side > 0) P->vv1 = P->vv1 + ts_w;
    else P->vv0 = P->vv0 - ts_w;
  }
  ts_axis = 0, jb_strips++;
  return 1;
}

// Pictures are drawn on core 0 in its spare time: a task below the engine's helper (which draws core 0's half of every
// band and takes the core whenever it needs it), with its own Ctx; in the page — in the layout, a few ms a frame.
// jb_state: 0 — no picture (the ring grown, if tor_run), 1 — drawing one, 2 — done, the layout takes it (between
// frames: nothing reads the pictures then)
static volatile int jb_state = 0;
static volatile bool jb_cancel = false, tor_run = false, jb_busy = false;
// The ring gives way: while the car is far from its edge ahead, the job rests after each piece as long as the piece
// took — its picture writes evict the lines the frame's turn reads
static volatile bool jb_pace = false;
static bool opt_pace = true;  // (gmap pace 0|1: A/B)
#ifndef __EMSCRIPTEN__
static TaskHandle_t jb_task = nullptr;
static volatile bool chk_req = false;
static void chk_run() {  // (debug, gmap check: on the job's core and stack, the rows as the job draws them)
  Pic *P = front;
  const int u0 = P->vu0, u1 = P->vu1, CW = u1 - u0;
  uint16_t *keep = ps<uint16_t>(GM_CVB * CW);
  if (!keep) return;
  int bad = 0, all = 0, shown = 0;
  for (int v = P->vv0; v < P->vv1; v += GM_CVB) {
    for (int r = 0; r < GM_CVB; r++)
      for (int c = 0; c < CW; c++) keep[r * CW + c] = P->px[P->ro[cell(P, v + r)] + P->co[cell(P, u0 + c)]];
    for (int u = u0; u < u1; u += GM_CVW) render_run(P, v, u, u + GM_CVW < u1 ? u + GM_CVW : u1);
    for (int c0 = 0; c0 < CW; c0 += 32) {
      int diff = 0;
      for (int r = 0; r < GM_CVB; r++)
        for (int c = c0; c < c0 + 32; c++) diff += keep[r * CW + c] != P->px[P->ro[cell(P, v + r)] + P->co[cell(P, u0 + c)]];
      all++;
      if (diff) {
        bad++;
        if (shown++ < 30) LOG("gmap check: u %d v %d — %d px\n", u0 + c0, v, diff);
      }
    }
    vTaskDelay(1);
  }
  free(keep);
  LOG("gmap check: %d of %d cells differed (V %d..%d × %d..%d, T %d × %d), drawn anew\n", bad, all, P->vu0, P->vu1, P->vv0,
      P->vv1, P->tu0, P->tv0);
}
static void job_task(void *) {
  C = &ctx_job;
  uint32_t yielded = millis();
  for (;;) {
    jb_busy = true;
    const uint32_t t0 = millis();
    int did = 0;
    if (chk_req && jb_state != 1) {
      chk_run(), chk_req = false;
      continue;
    }
    if (jb_state == 1) {
      if (!jb_cancel && tor_run && tor_step(true) == 1) did = 1;  // (the front's edge is near: its strip first)
      else {
        const bool done = job_step();
        if (jb_cancel) jb_cancel = false, jb_state = 0;
        else if (done) jb_state = 2;
        did = 1;
      }
    } else if (jb_state == 0 && tor_run) {
      did = tor_step(false);
      if (did == 1 && jb_pace) {
        const uint32_t d = millis() - t0;
        jb_busy = false;
        vTaskDelay(d < 1 ? 1 : d > 20 ? 20 : d), yielded = millis();
        continue;
      }
    }
    jb_busy = false;
    if (did == 0) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));  // (asleep until a job: no wake a tick)
      yielded = millis();
    } else if (did == 2 || millis() - yielded > 40) vTaskDelay(1), yielded = millis();  // (core 0's idle task: the watchdog)
  }
}
#endif
static void job_go() {
#ifndef __EMSCRIPTEN__
  if (jb_task) xTaskNotifyGive(jb_task);
#endif
}

static uint32_t st_t0 = 0, st_last = 0, st_max = 0, st_pics = 0, st_frames = 0, st_ovf = 0, st_soft = 0;  // (gmap stat: the pictures)
static uint32_t ms_n[2][3][2], ms_miss[2][3][2];  // [turning][angle: 0–7°, –23°, –45°][job drawing]
static void canvas_take() {  // (the layout, jb_state 2: the job rests)
  if (jb_pic == &pic_ov) ov_ok = true;
  else {
    st_last = millis() - st_t0, st_max = st_last > st_max ? st_last : st_max, st_pics++;
    rg_ok[jb_pic - pic_r] = true, cv_ok = true;
  }
  jb_next = -1, jb_state = 0;
}
// Stop the job (it ends its piece) — the pictures are the layout's now
static void canvas_stop() {
  tor_run = false;
#ifndef __EMSCRIPTEN__
  if (jb_state == 1) jb_cancel = true;
  while (jb_state == 1 || jb_busy) vTaskDelay(1);
#else
  if (jb_state == 1) jb_state = 0;
#endif
  jb_cancel = false, ts_axis = 0;
}
// A ring's target: CVS a side round (cx, cy), on the grid's 32s
static void pic_target(Pic *P, float cx, float cy) {
  P->tu0 = floor32((cx + GM_GOFF) * P->z - GM_CVS / 2), P->tv0 = floor32((cy + GM_GOFF) * P->z - GM_CVS / 2);
}
// quick (a new zoom, a jump): only what the screen's circle needs first — GM_QK a side round (qx, qy), where the circle
// will be when it is drawn, kept inside the target; the ring's strips grow the rest (18 Dec 2026: was the middle 768 of
// the target, 1.6–2.7 s of a stretched picture or the overview after every tap)
#define GM_QK 576  // (the circle 472 + 52 a side: 16 the snap, 36 the ride while it is drawn)
static void canvas_start(Pic *P, float cx, float cy, float z, bool quick, float qx = 0, float qy = 0) {
  P->z = z, st_t0 = millis();
  P->vu0 = P->vu1 = P->vv0 = P->vv1 = 0;  // (holds nothing till it is done)
  int u0, v0, n;
  if (P->ring) {
    P->ox = P->oy = -GM_GOFF;
    pic_target(P, cx, cy);
    u0 = P->tu0, v0 = P->tv0, n = GM_CVS;
    if (quick) {
      n = GM_QK;
      u0 = floor32((qx + GM_GOFF) * z - GM_QK / 2 + 16), v0 = floor32((qy + GM_GOFF) * z - GM_QK / 2 + 16);
      u0 = u0 < P->tu0 ? P->tu0 : u0 > P->tu0 + GM_CVS - n ? P->tu0 + GM_CVS - n : u0;
      v0 = v0 < P->tv0 ? P->tv0 : v0 > P->tv0 + GM_CVS - n ? P->tv0 + GM_CVS - n : v0;
    }
  } else P->ox = cx - P->S / (2 * z), P->oy = cy - P->S / (2 * z), u0 = v0 = 0, n = P->S;
  jb_pic = P, jb_ra = jb_next = v0, jb_rb = v0 + n, jb_ua = jb_u = u0, jb_ub = u0 + n;
  jb_state = 1;
}
// The first picture, at once: drawn by the job on core 0 while the frame waits (~1 s, as when it was drawn here). Drawn
// here, in the frame task, it came out wrong in ~800 of its 1024 cells, every time (15 Dec 2026: `gmap first` +
// `gmap check`; the user saw blurred, sheared blocks round home after each start); the job draws the same cells right
// quick (20 Dec 2026: a theme's change) — only what the circle needs: the standstill 0.65 s → ~0.3; the strips grow the rest
static void canvas_now(Pic *P, float cx, float cy, float z, bool quick = false, float qx = 0, float qy = 0) {
  canvas_stop();
#ifndef __EMSCRIPTEN__
  if (jb_task) {
    canvas_start(P, cx, cy, z, quick, qx, qy), job_go();
    while (jb_state == 1) vTaskDelay(1);
    if (jb_state == 2) canvas_take();
    return;
  }
#endif
  Ctx *was = C;
  C = &ctx_job;  // (the job's lists: the task is stopped)
  canvas_start(P, cx, cy, z, quick, qx, qy);
  while (!job_step()) {}
  C = was;
  jb_state = 2, canvas_take();
}

// The band from a picture: the inverse of the screen's turn, nearest pixel, 16.16 fixed point, the fade on the way.
// U, V — the grid's own (the ring: & 1023, one extui as the >> 16 was); only what V held at the layout is read
// The turn's inner runs, apart (15 Dec 2026): inside the band's loop the compiler ran out of registers and loaded the
// three tables' addresses from the stack for every pixel
template <uint32_t MK>
static void GM_HOT __attribute__((optimize("O2"), noinline)) run_plain(uint16_t *o, int n, int32_t U, int32_t V, int32_t dU,
                                                                       int32_t dV, const uint16_t *pic, const uint32_t *RO,
                                                                       const uint16_t *CO) {
  for (int j = 0; j < n; j++, U += dU, V += dV) o[j] = pic[RO[((uint32_t)V >> 16) & MK] + CO[((uint32_t)U >> 16) & MK]];
}
// The fade, K/32 a channel (k4: four pixels' K, the dither's, a byte each, the first lowest). On the panel's byte order
// (bswap of 565: G 2..0 · B | R · G 5..3) it is done as it lies — c | c << 16 holds R at 3–7, the whole G at 13–18 and
// B at 24–28, each with room for its product; the same numbers as through 565, without the two swaps
template <uint32_t MK>
static void GM_HOT __attribute__((optimize("O2"), noinline)) run_fade(uint16_t *o, int n, int32_t U, int32_t V, int32_t dU,
                                                                      int32_t dV, const uint16_t *pic, const uint32_t *RO,
                                                                      const uint16_t *CO, uint32_t k4) {
  for (int j = 0; j < n; j++, U += dU, V += dV) {
    const uint32_t c = pic[RO[((uint32_t)V >> 16) & MK] + CO[((uint32_t)U >> 16) & MK]];
    const uint32_t K = k4 & 0xFF;
    k4 = k4 >> 8 | k4 << 24;
    if constexpr (HALO_PX((uint16_t)0x00FF) == 0xFF00) {
      const uint32_t y = ((c | c << 16) & 0x1F07E0F8u) >> 3;
      const uint32_t z = (y * K >> 5 & 0x03E0FC1Fu) << 3;
      o[j] = (uint16_t)(z | z >> 16);
    } else {
      const uint32_t d = ((c | c << 16) & 0x07E0F81Fu) * K >> 5 & 0x07E0F81Fu;
      o[j] = (uint16_t)(d | d >> 16);
    }
  }
}
#define GM_BLIT_BODY(RO, CO, MK)                                                                                       \
  const Ctx &X = ctx_frame;                                                                                            \
  const int x0 = hb.x0, x1 = hb.x1;                                                                                    \
  const float k = P->z / X.v_z;                                                                                        \
  const int lu = fv_u0, hu = fv_u1, lv = fv_v0, hv = fv_v1;                                                            \
  const int32_t dU = (int32_t)(k * X.v_cr * 65536), dV = (int32_t)(-k * X.v_sr * 65536);                              \
  const uint16_t bg = cv_bg;                                                                                           \
  const uint16_t *pic = P->px;                                                                                         \
  const float bu = P->z * (X.v_px - P->ox), bv = P->z * (X.v_py - P->oy);                                              \
  for (int y = ya; y <= yb; y++) {                                                                                     \
    uint16_t *row = gm_row(y);                                                                                       \
    const int xa = x0 > mp_xa[y] ? x0 : mp_xa[y], xb = x1 < mp_xb[y] ? x1 : mp_xb[y];                                \
    if (xa > xb) continue;                                                                                             \
    const float sx = xa + 0.5f - X.v_ox, sy = y + 0.5f - X.v_cary;                                                     \
    int32_t U = (int32_t)((bu + k * (X.v_cr * sx + X.v_sr * sy)) * 65536);                                             \
    int32_t V = (int32_t)((bv + k * (-X.v_sr * sx + X.v_cr * sy)) * 65536);                                            \
    const int n = xb - xa;                                                                                             \
    const int ue = (U + n * dU) >> 16, ve = (V + n * dV) >> 16, us = U >> 16, vs = V >> 16;                            \
    if (us >= lu && us < hu && vs >= lv && vs < hv && ue >= lu && ue < hu && ve >= lv && ve < hv) {                    \
      uint16_t *o = row + xa, *oe = row + xb;                                                                          \
      int sa = xb + 1, sb = xb; /* the card's plain run: not read (card_band fills it) */                             \
      if (kd_skip && y >= GM_KY0 && y < GM_KY0 + GM_KH && kd_ia[y - GM_KY0] <= kd_ib[y - GM_KY0]) {                    \
        sa = GM_KX0 + kd_ia[y - GM_KY0], sb = GM_KX0 + kd_ib[y - GM_KY0];                                              \
        sa = sa < xa ? xa : sa, sb = sb > xb ? xb : sb;                                                                \
        if (sa > sb) sa = xb + 1, sb = xb;                                                                             \
      }                                                                                                                \
      const int fk = fade_k[y];                                                                                        \
      uint8_t m4[4];                                                                                                   \
      if (fk < 256)                                                                                                    \
        for (int i = 0; i < 4; i++) m4[(xa + i) & 3] = (fk + B4[y & 3][(xa + i) & 3]) >> 3;                            \
      int i = xa;                                                                                                      \
      for (int part = 0; part < 2; part++) {                                                                           \
        uint16_t *pe = part == 0 ? row + sa - 1 : oe;                                                                  \
        const int cnt = (int)(pe - o) + 1;                                                                             \
        if (cnt > 0) {                                                                                                 \
          if (fk >= 256) run_plain<MK>(o, cnt, U, V, dU, dV, pic, RO, CO);                                             \
          else                                                                                                         \
            run_fade<MK>(o, cnt, U, V, dU, dV, pic, RO, CO,                                                            \
                         m4[i & 3] | m4[(i + 1) & 3] << 8 | m4[(i + 2) & 3] << 16 | (uint32_t)m4[(i + 3) & 3] << 24);  \
          o += cnt, i += cnt, U += cnt * dU, V += cnt * dV;                                                            \
        }                                                                                                              \
        if (part == 0) {                                                                                               \
          if (sa > sb) break;                                                                                          \
          const int n = sb - sa + 1;                                                                                   \
          o += n, i = sb + 1, U += n * dU, V += n * dV;                                                                \
        }                                                                                                              \
      }                                                                                                                \
    } else {                                                                                                           \
      for (int x = xa; x <= xb; x++, U += dU, V += dV) {                                                               \
        const int ui = U >> 16, vi = V >> 16;                                                                          \
        row[x] = ui >= lu && ui < hu && vi >= lv && vi < hv ? pic[RO[(uint32_t)vi & MK] + CO[(uint32_t)ui & MK]] : bg;  \
      }                                                                                                                \
      const int fk = fade_k[y];                                                                                        \
      for (int x = xa; fk < 256 && x <= xb; x++) {                                                                     \
        const uint32_t c = HALO_PX(row[x]);                                                                            \
        uint32_t d = ((c | (c << 16)) & 0x07E0F81F) * (uint32_t)((fk + B4[y & 3][x & 3]) >> 3) >> 5 & 0x07E0F81F;     \
        row[x] = HALO_PX((uint16_t)(d | (d >> 16)));                                                                   \
      }                                                                                                                \
    }                                                                                                                  \
  }
static void GM_HOT __attribute__((optimize("O2"))) blit_big(const Pic *P, int ya, int yb) { GM_BLIT_BODY(fr_ro, fr_co, GM_RING - 1) }
static void GM_HOT __attribute__((optimize("O2"))) blit_ov(const Pic *P, int ya, int yb) { GM_BLIT_BODY(ov_roff, ov_coff, 0xFFFFu) }
// Tilt's turn: every row its own line of the flat map and its own step; the source — the picture nearest to the row's
// scale that holds the row whole (tl_src: the overview and the rings, by zoom, as the layout saw them). The same inner
// runs as the flat turn's
struct TSrc { const uint16_t *px; const uint32_t *ro; const uint16_t *co; float z, ox, oy; int u0, u1, v0, v1; bool ring; uint8_t id; };
static TSrc tl_src[GM_NR + 1];
static int tl_nsrc = 0;
static uint32_t *t2_ro[GM_NR];  // each ring's cells by g & 1023 (PSRAM: the far rows; the nearest ring's are fr_ro, internal)
static uint16_t *t2_co[GM_NR];
static uint32_t tl_rows[GM_NR + 2];  // (measure: rows read from the overview, each ring, nothing)
static void GM_HOT __attribute__((optimize("O2"))) blit_tilt(int ya, int yb) {
  const Ctx &X = ctx_frame;
  const int x0 = hb.x0, x1 = hb.x1;
  const uint16_t bg = cv_bg;
  const int ns = tl_nsrc;
  for (int y = ya; y <= yb; y++) {
    uint16_t *row = gm_row(y);
    const int xa = x0 > mp_xa[y] ? x0 : mp_xa[y], xb = x1 < mp_xb[y] ? x1 : mp_xb[y];
    if (xa > xb) continue;
    const float inv = tl_inv[y], sx = (xa + 0.5f - X.v_ox) * inv, sy = tl_fy[y];
    const float fx = X.v_cr * sx + X.v_sr * sy, fy = -X.v_sr * sx + X.v_cr * sy;  // the row's first pixel, flat, from the rider
    const float need = X.v_z * tl_need[y];
    const int n = xb - xa, fk = fade_k[y];
    int first = 0;
    while (first < ns - 1 && tl_src[first].z < need) first++;
    bool done = false;
    int32_t U = 0, V = 0, dU = 0, dV = 0;
    const TSrc *S = nullptr;
    for (int t = 0; t < ns && !done; t++) {  // the wanted one, then the finer ones, then the coarser
      S = &tl_src[first + t < ns ? first + t : ns - 1 - t];
      const float k = S->z / X.v_z, ki = k * inv;
      U = (int32_t)((S->z * (X.v_px - S->ox) + k * fx) * 65536), V = (int32_t)((S->z * (X.v_py - S->oy) + k * fy) * 65536);
      dU = (int32_t)(ki * X.v_cr * 65536), dV = (int32_t)(-ki * X.v_sr * 65536);
      const int ue = (U + n * dU) >> 16, ve = (V + n * dV) >> 16, us = U >> 16, vs = V >> 16;
      done = us >= S->u0 && us < S->u1 && vs >= S->v0 && vs < S->v1 && ue >= S->u0 && ue < S->u1 && ve >= S->v0 && ve < S->v1;
    }
    if (done) {
      uint16_t *o = row + xa;
      if (fk >= 256) {
        if (S->ring) run_plain<GM_RING - 1>(o, n + 1, U, V, dU, dV, S->px, S->ro, S->co);
        else run_plain<0xFFFFu>(o, n + 1, U, V, dU, dV, S->px, S->ro, S->co);
      } else {
        uint8_t m4[4];
        for (int i = 0; i < 4; i++) m4[(xa + i) & 3] = (fk + B4[y & 3][(xa + i) & 3]) >> 3;
        const uint32_t k4 = m4[xa & 3] | m4[(xa + 1) & 3] << 8 | m4[(xa + 2) & 3] << 16 | (uint32_t)m4[(xa + 3) & 3] << 24;
        if (S->ring) run_fade<GM_RING - 1>(o, n + 1, U, V, dU, dV, S->px, S->ro, S->co, k4);
        else run_fade<0xFFFFu>(o, n + 1, U, V, dU, dV, S->px, S->ro, S->co, k4);
      }
    } else {  // no picture holds the row whole: the coarsest one pixel by pixel, the ground's colour beyond it
      S = ns ? &tl_src[0] : nullptr;
      if (S) {
        const float k = S->z / X.v_z, ki = k * inv;
        U = (int32_t)((S->z * (X.v_px - S->ox) + k * fx) * 65536), V = (int32_t)((S->z * (X.v_py - S->oy) + k * fy) * 65536);
        dU = (int32_t)(ki * X.v_cr * 65536), dV = (int32_t)(-ki * X.v_sr * 65536);
        const uint32_t mk = S->ring ? GM_RING - 1 : 0xFFFFu;
        for (int x = xa; x <= xb; x++, U += dU, V += dV) {
          const int ui = U >> 16, vi = V >> 16;
          row[x] = ui >= S->u0 && ui < S->u1 && vi >= S->v0 && vi < S->v1 ? S->px[S->ro[(uint32_t)vi & mk] + S->co[(uint32_t)ui & mk]] : bg;
        }
      } else
        for (int x = xa; x <= xb; x++) row[x] = bg;
      for (int x = xa; fk < 256 && x <= xb; x++) {
        const uint32_t c = HALO_PX(row[x]);
        uint32_t d = ((c | (c << 16)) & 0x07E0F81F) * (uint32_t)((fk + B4[y & 3][x & 3]) >> 3) >> 5 & 0x07E0F81F;
        row[x] = HALO_PX((uint16_t)(d | (d >> 16)));
      }
    }
    if (x0 < (int)CX) tl_rows[done ? S->id : GM_NR + 1]++;  // (the left half's core)
  }
}
#ifndef __EMSCRIPTEN__
// (gmap tb: the turn measured alone — the same loop reading a 64×64 picture in internal RAM: what is the PSRAM's)
static uint32_t *tb_ro;
static uint16_t *tb_co;
static void GM_HOT __attribute__((optimize("O2"))) blit_tb(const Pic *P, int ya, int yb) { GM_BLIT_BODY(tb_ro, tb_co, GM_RING - 1) }
static void turn_bench() {
  canvas_stop();
  const UBaseType_t s_prio = uxTaskPriorityGet(nullptr);
  vTaskPrioritySet(nullptr, configMAX_PRIORITIES - 1);  // (the screen waits: a second or two)
  const HaloBand s_hb = hb;
  Ctx &X = ctx_frame;
  const float s_px = X.v_px, s_py = X.v_py, s_cr = X.v_cr, s_sr = X.v_sr, s_z = X.v_z;
  const bool s_kd = kd_skip;
  const int s_f[4] = {fv_u0, fv_u1, fv_v0, fv_v1};
  static uint16_t s_fade[HALO_H];
  memcpy(s_fade, fade_k, sizeof fade_k);
  uint16_t *buf = (uint16_t *)heap_caps_malloc(HALO_W * HALO_ROWS * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  uint16_t *ip = (uint16_t *)heap_caps_malloc(64 * 64 * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  tb_ro = (uint32_t *)heap_caps_malloc(GM_RING * 4, MALLOC_CAP_INTERNAL);
  tb_co = (uint16_t *)heap_caps_malloc(GM_RING * 2, MALLOC_CAP_INTERNAL);
  if (buf && ip && tb_ro && tb_co) {
    for (int i = 0; i < GM_RING; i++) tb_ro[i] = (i & 63) * 64, tb_co[i] = i & 63;
    for (int i = 0; i < 64 * 64; i++) ip[i] = (uint16_t)(i * 2654435761u >> 16);
    Pic &F = *front;
    Pic fake = F;
    fake.px = ip;
    fv_u0 = F.vu0, fv_u1 = F.vu1, fv_v0 = F.vv0, fv_v1 = F.vv1;
    X.v_z = F.z, X.v_px = F.ox + (F.vu0 + F.vu1) / 2.0f / F.z, X.v_py = F.oy + (F.vv0 + F.vv1) / 2.0f / F.z - CAR_DY / F.z;
    kd_skip = false;
    LOG("gmap tb: V %d×%d, z %.2f; whole screen on core %d, ms (best of 3)\n", F.vu1 - F.vu0, F.vv1 - F.vv0, F.z, xPortGetCoreID());
    auto screen = [&](bool tb) {
      const uint32_t c0 = esp_cpu_get_cycle_count();
      for (int y = 0; y < HALO_H; y += HALO_ROWS) {
        hb.buf = buf, hb.y = y, hb.rows = HALO_ROWS, hb.x0 = 0, hb.x1 = HALO_W - 1, hb.bx = 0, hb.w = HALO_W;
        const int yb = y + HALO_ROWS - 1 < HALO_H - 1 ? y + HALO_ROWS - 1 : HALO_H - 1;
        if (tb) blit_tb(&fake, y, yb);
        else blit_big(&F, y, yb);
      }
      return (esp_cpu_get_cycle_count() - c0) / 240000.0f;
    };
    char line[420];
    int n = 0, cnt = 0;
    float worst = 0, sum = 0;
    for (int ad = -90; ad < 90; ad += 3) {
      const float ang = ad * PI_F / 180;
      X.v_cr = cosf(ang), X.v_sr = sinf(ang);
      const float ms = screen(false);
      worst = ms > worst ? ms : worst, sum += ms, cnt++;
      if (ms > 24) n += snprintf(line + n, sizeof line - n, " %d:%.0f", ad, ms);
    }
    line[n] = 0;
    LOG("gmap tb pad %d: mean %.1f, worst %.1f ms; over 24:%s\n", gm_pad, sum / cnt, worst, line);
    X.v_cr = 1, X.v_sr = 0;
    for (int y = 0; y < GM_RING; y++) tb_ro[y] = (y & 63) * 64, tb_co[y] = y & 63;
    float r[4];
    for (int m = 0; m < 4; m++) {
      if (m & 1) for (int y = 0; y < HALO_H; y++) fade_k[y] = 256;
      else memcpy(fade_k, s_fade, sizeof fade_k);
      r[m] = 1e9f;
      for (int k = 0; k < 3; k++) { const float t = screen(m & 2); r[m] = t < r[m] ? t : r[m]; }
    }
    LOG("gmap tb 0°: picture %.1f (no fade %.1f), internal 64² %.1f (no fade %.1f)\n", r[0], r[1], r[2], r[3]);
  }
  memcpy(fade_k, s_fade, sizeof fade_k);
  free(buf), free(ip), free(tb_ro), free(tb_co), tb_ro = nullptr, tb_co = nullptr;
  hb = s_hb, X.v_px = s_px, X.v_py = s_py, X.v_cr = s_cr, X.v_sr = s_sr, X.v_z = s_z, kd_skip = s_kd;
  fv_u0 = s_f[0], fv_u1 = s_f[1], fv_v0 = s_f[2], fv_v1 = s_f[3];
  vTaskPrioritySet(nullptr, s_prio);
}
#endif

// ---------- the HUD ----------
static const HaloMask *turn_icon(const Man &m) {
  if (m.kind == M_ARRIVE) return rt.home ? &gm_ic_home : &gm_ic_finish;
  const float a = m.a;  // + right (y down: a positive turn is clockwise)
  if (fabsf(a) < 0.3f) return &gm_ic_straight;
  if (a > 0) return a > 2.2f ? &gm_ic_hright : a > 0.9f ? &gm_ic_right : &gm_ic_sright;
  return a < -2.2f ? &gm_ic_hleft : a < -0.9f ? &gm_ic_left : &gm_ic_sleft;
}
static void fmt_dist(char *o, int n, float d) {
  if (d >= 1000) snprintf(o, n, "%d.%d km", (int)(d / 1000), (int)(d / 100) % 10);
  else if (d >= 100) snprintf(o, n, "%d m", (int)(d / 10 + 0.5f) * 10);
  else snprintf(o, n, "%d m", d < 0 ? 0 : (int)(d / 5 + 0.5f) * 5);
}

static void fmt_split(char *num, int nn, char *unit, int nu, float d) {  // the number and its unit apart (a cell: the unit small)
  if (d >= 1000) snprintf(num, nn, "%d.%d", (int)(d / 1000), (int)(d / 100) % 10), snprintf(unit, nu, "km");
  else snprintf(num, nn, "%d", d >= 100 ? (int)(d / 10 + 0.5f) * 10 : d < 0 ? 0 : (int)(d / 5 + 0.5f) * 5), snprintf(unit, nu, "m");
}

// ---------- the setup and the end ----------
static bool ready = false, failed = false;
static int users = 0;  // (the layers showing it)
static float cam_h = 0, cam_z = 1, gm_a = 0;
static float gm_vs = 1, gm_vy = 0;  // the screen's view (scale from its middle, shift): the shade's Fade moves the map
static uint32_t last_ms = 0;
static int set_p2 = -1, set_p3 = -1;  // (the layer's numbers applied last: only a change acts)

static void make_tables() {
  auto mix = [](uint32_t a, uint32_t b, float t) {
    const int r = ((a >> 16) & 255) + (((int)((b >> 16) & 255) - (int)((a >> 16) & 255)) * t);
    const int g = ((a >> 8) & 255) + (((int)((b >> 8) & 255) - (int)((a >> 8) & 255)) * t);
    const int bb = (a & 255) + (((int)(b & 255) - (int)(a & 255)) * t);
    return (uint32_t)(r << 16 | g << 8 | bb);
  };
  for (int i = 0; i < 1024; i++) {
    const float d = sqrtf(i * 512.0f);
    float t = (d - 20) / (CX * 1.1f - 20);
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    bg_lut[i] = HALO_PX(rgb565(mix(C_BG0, C_BG1, t)));
  }
  for (int y = 0; y < HALO_H; y++) {
    const float dy = y - (int)CY;
    circ_w[y] = fabsf(dy + 0.5f) < CX ? (int16_t)(sqrtf(CX * CX - (dy + 0.5f) * (dy + 0.5f)) + 1) : -1;
  }
  for (int l = 0; l < 5; l++) lay_core[l] = spread(rgb565(C_ROAD[l])), lay_glow[l] = spread(rgb565(C_GLOW)), lay_ga[l] = 5;
  lay_core[L_ROUTE] = spread(rgb565(C_ROUTE)), lay_glow[L_ROUTE] = spread(rgb565(C_ROUTE_GLOW)), lay_ga[L_ROUTE] = 8;
  lay_core[L_CARGLOW] = spread(rgb565(C_CAR_GLOW)), lay_glow[L_CARGLOW] = spread(rgb565(C_CAR_GLOW)), lay_ga[L_CARGLOW] = 11;
  cv_bg = bg_lut[(60 * 60) >> 9];  // (as the screen's background a little off the car)
  {  // Tilt's rows (the layout's: divisions are fine here)
    const float t = GM_TL_DEG * PI_F / 180;
    tl_S = sinf(t), tl_C = cosf(t), tl_P = (GM_TL_CARY - GM_TL_HZ) * tl_S / tl_C;
    for (int y = 0; y < HALO_H; y++) {
      const float Y = GM_TL_CARY - (y < GM_TL_Y0 ? GM_TL_Y0 : y) - 0.5f;
      const float d = Y * tl_P / (tl_P * tl_C - Y * tl_S);
      tl_fy[y] = -d, tl_inv[y] = (tl_P + d * tl_S) / tl_P;
      // The picture a row asks for: near the rider one up to 1.25 × too coarse at most (crisp); far away a coarser one
      // on purpose, down to 2.5 × — a far row is a wide line of the map, rows apart from its neighbours' (each pixel
      // run a miss of the PSRAM's cache: the far third of the rows cost as much as the rest), and it is dim anyway
      const float sc = 1 / tl_inv[y];
      float f = (sc - 0.34f) / 0.46f;
      f = f < 0 ? 0 : f > 1 ? 1 : f;
      tl_need[y] = sc * (0.3f + 0.32f * f);
    }
    tl_dmax = -tl_fy[GM_TL_Y0] + 12;
  }
  set_col[S_PARK] = HALO_PX(rgb565(C_PARK)), set_col[S_WATER] = HALO_PX(rgb565(C_WATER));
  set_col[S_BLD] = HALO_PX(rgb565(C_BLD)), set_col[S_CAR] = HALO_PX(rgb565(C_CAR));
}
// The look's tables: each row's darkening under the HUD and the map's columns
static void apply_look() {
  const LookDef &D = LK[look];
  auto ss = [](float u) { u = u < 0 ? 0 : u > 1 ? 1 : u; return u * u * (3 - 2 * u); };  // (no corner: no Mach band)
  for (int y = 0; y < HALO_H; y++) {
    const float t = (float)y / HALO_H;
    float a = 0;  // darkness 0..1
    if (t < 0.20f && D.fade_top) a = 0.58f * ss(1 - t / 0.20f);
    else if (t > 0.67f && D.fade_bot) a = 0.86f * ss((t - 0.67f) / 0.30f);
    if (look == LK_TILT) {  // the far end melts into black (every faded row costs the turn: no more of them than it takes)
      a = y < GM_TL_Y0 ? 1 : y < GM_TL_Y0 + 54 ? 1 - ss((y - GM_TL_Y0 + 10) / 64.0f) : 0;
    }
    fade_k[y] = fade_b[y] = (uint16_t)(256 * (1 - a) + 0.5f);
    const int w = circ_w[y];
    int xa = (int)CX - w, xb = (int)CX + w;
    if (xa < D.x0) xa = D.x0;
    if (xa < 0) xa = 0;
    if (xb > HALO_W - 1) xb = HALO_W - 1;
    if (w < 0 || y < D.y0 || y >= D.y1) xa = 1, xb = 0;
    mp_xa[y] = (int16_t)xa, mp_xb[y] = (int16_t)xb;
  }
  fa_was = -1;
}
// The look picked on the board (a gallery card, `gmap look`): kept over this project's look
static void set_look(int n, bool keep) {
  look_pick = (uint8_t)(n < 0 ? 0 : n >= LK_NFS ? LK_NFS - 1 : n);
  look = nfs ? LK_NFS : look_pick;
  apply_look();
  halo_damage_all();
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putUChar("proj", (uint8_t)look_proj), pf.putUChar("look", look_pick), pf.end();
  }
#endif
}
static void look_from_project(int proj) {  // the project's look — or the one picked over this very number
  look_proj = proj;
  int n = proj;
#ifndef __EMSCRIPTEN__
  Preferences pf;
  if (pf.begin("gmap", true)) {
    if (pf.getUChar("proj", 255) == proj && pf.getUChar("look", 255) < LK_NFS) n = pf.getUChar("look", 0);
    pf.end();
  }
#endif
  set_look(n, false);
}
static void set_nfs(bool on, bool keep) {
  if (on == nfs) return;
  nfs = on, look = nfs ? LK_NFS : look_pick;
  apply_look();
  halo_damage_all();
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putBool("nfs", nfs), pf.end();
  }
#endif
}
static void set_roam(bool on, bool keep) {
  if (on == roam) return;
  roam = on;
  if (roam && nv_mode != NV_DEMO) {  // (parked or led by the phone: the random trips again, as `gmap demo`)
    float cx, cy;
    rat(sim_s, cx, cy);
    nv_mode = NV_DEMO, nv_did = 0, next_route(nearest_node(cx, cy)), gps.reset = true, nav_tell(0);
  }
  halo_damage_all();
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putBool("roam", roam), pf.end();
  }
#endif
}
// The commands' wishes that make a route (gmap roam, gmap demo): done by the frame's own task — made in loop()'s, the
// frame could read the route half built
static volatile int8_t rq_roam = -1;
static volatile bool rq_demo = false;
static void requests() {
  if (rq_roam >= 0) {
    const bool on = rq_roam;
    rq_roam = -1, set_roam(on, true);
  }
  if (rq_demo) {
    rq_demo = false;
    float cx, cy;
    rat(sim_s, cx, cy);
    nv_mode = NV_DEMO, nv_did = 0, next_route(nearest_node(cx, cy)), gps.reset = true, nav_tell(0);
  }
}
static void set_racers(bool on, bool keep) {
  if (on == rc_on) return;
  rc_on = on, rc_reset = true;
  halo_damage_all();
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putBool("racers", rc_on), pf.end();
  }
#endif
}
static void set_home_mark(bool on, bool keep) {
  if (on == home_on) return;
  home_on = on;
  halo_damage_all();
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putBool("homemk", home_on), pf.end();
  }
#endif
}
static void set_theme(int n, bool keep) {
  n = n ? 1 : 0;
  if (n == theme_want) return;
  theme_want = (uint8_t)n;
#ifndef __EMSCRIPTEN__
  if (keep) {
    Preferences pf;
    if (pf.begin("gmap", false)) pf.putUChar("theme", theme_want), pf.end();
  }
#endif
}
static bool ctx_alloc(Ctx &X, int cap_max, int edge_max) {
  X.cap_max = X.cb_max = cap_max, X.edge_max = X.edge_in_max = edge_max;
  X.caps = ps<Cap>(cap_max), X.cap_b = ps<uint16_t>(cap_max), X.cap_lo = ps<uint8_t>(cap_max), X.cap_hi = ps<uint8_t>(cap_max);
  X.edges = ps<Edge>(edge_max), X.edge_b = ps<uint16_t>(edge_max), X.edge_in = ps<EdgeP>(edge_max);
  X.edge_lo = ps<uint8_t>(edge_max), X.edge_hi = ps<uint8_t>(edge_max);
  return X.caps && X.cap_b && X.cap_lo && X.cap_hi && X.edges && X.edge_b && X.edge_in && X.edge_lo && X.edge_hi;
}
static void ctx_free(Ctx &X) {
  free(X.caps), free(X.cap_b), free(X.cap_lo), free(X.cap_hi), free(X.edges), free(X.edge_b), free(X.edge_in);
  free(X.edge_lo), free(X.edge_hi);
  X.caps = nullptr, X.cap_b = nullptr, X.cap_lo = X.cap_hi = nullptr, X.edges = nullptr, X.edge_b = nullptr;
  X.edge_in = nullptr, X.edge_lo = X.edge_hi = nullptr, X.ncap = X.nedge = X.ncar = 0;
  memset(X.cap_at, 0, sizeof X.cap_at), memset(X.edge_at, 0, sizeof X.edge_at);
}
static void release() {
  canvas_stop();
  jb_state = 0, jb_next = -1, jb_pic = nullptr;
  if (ps_caps) ctx_frame.caps = ps_caps, ctx_frame.cap_b = ps_cb, ps_caps = nullptr, ps_cb = nullptr;
  ctx_free(ctx_frame), ctx_free(ctx_job);
  for (Pic *p : {&pic_r[0], &pic_r[1], &pic_r[2], &pic_ov}) heap_caps_free(p->px), p->px = nullptr;
  free(cv_roff), free(cv_coff), cv_roff = nullptr, cv_coff = nullptr;
  free(cv_strip), free(icaps), free(icb), free(adj), free(elen), free(rw), free(bld), free(bld_pts), free(g_at), free(g_list), free(by_cls), by_cls = nullptr;
  free(inner), free(rt.x), free(rt.y), free(rt.d), free(rt.vl), free(rt.e), free(kd_keep), free(kd_add);
  kd_keep = nullptr, kd_add = nullptr, kd_a = -1;
  cv_strip = nullptr, icaps = nullptr, icb = nullptr, adj = nullptr, elen = nullptr, rw = nullptr, bld = nullptr;
  bld_pts = nullptr, g_at = nullptr, g_list = nullptr, inner = nullptr, rt.x = rt.y = rt.d = rt.vl = nullptr, rt.e = nullptr;
  front = &pic_r[1], shown = &pic_r[1], cv_ok = ov_ok = cv_had = false, ready = false;
  for (int i = 0; i < GM_NR; i++) rg_ok[i] = false, rg_urgent[i] = false;
}
static bool init() {
#ifndef __EMSCRIPTEN__
  {
    Preferences pf;
    if (pf.begin("gmap", true)) theme_want = pf.getUChar("theme", 0) ? 1 : 0, pf.end();
  }
#endif
  theme = theme_want, pal = theme ? 1 : 0, tilt_on = false, wid_k = 1, apply_theme();
  make_tables();
#ifndef __EMSCRIPTEN__
  {
    Preferences pf;
    if (pf.begin("gmap", true)) nfs = pf.getBool("nfs", false), roam = pf.getBool("roam", false), rc_on = pf.getBool("racers", true), home_on = pf.getBool("homemk", true), pf.end();
  }
#endif
  look = nfs ? LK_NFS : look_pick;
  apply_look();
  rw = ps<RouteWork>(1), inner = ps<int>(MAP_NODES);
  kd_keep = ps<uint8_t>(184 * 62), kd_add = ps<uint32_t>(184 * 62);  // (no plate: the two rects, as before)
  bld = ps<MapPoly>(MAP_BLD), bld_pts = ps<int16_t>(sizeof map_bld_pts / 2);
  rt.x = ps<float>(GM_RMAX), rt.y = ps<float>(GM_RMAX), rt.d = ps<float>(GM_RMAX), rt.vl = ps<float>(GM_RMAX), rt.e = ps<uint16_t>(GM_RMAX);
  if (!rw || !inner || !bld || !bld_pts || !rt.x || !rt.y || !rt.d || !rt.vl || !rt.e) return false;
  memcpy(bld, map_bld, sizeof map_bld), memcpy(bld_pts, map_bld_pts, sizeof map_bld_pts);
  if (!build_graph() || !build_grid() || !build_classes()) return false;
  cv_roff = ps<uint32_t>(GM_CVS), cv_coff = ps<uint16_t>(GM_CVS);
  if (!cv_roff || !cv_coff) return false;
  for (int i = 0; i < GM_NR; i++) {
    if (!pic_init(pic_r[i], GM_CVS, cv_roff, cv_coff)) return false;
    pic_r[i].z = GM_RZ[i], pic_r[i].ox = pic_r[i].oy = -GM_GOFF;
  }
  if (!pic_init(pic_ov, GM_OVS, ov_roff, ov_coff)) return false;
#if FN_WXBLE  // (the phone's link: its Bluetooth takes ~70 KB of internal memory — with the strip there 0 KB were left,
              // 15 Dec 2026; in PSRAM the background drawing is a little slower, the frames are not)
  cv_strip = nullptr;
#else
  cv_strip = (uint16_t *)heap_caps_malloc((GM_CVW + 2) * (GM_CVB + 2) * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);  // (17 KB)
#endif
  if (!cv_strip) cv_strip = ps<uint16_t>((GM_CVW + 2) * (GM_CVB + 2));
#if FN_WXBLE
  if (!pc_GA) pc_GA = ps<float>(GM_CVW + 2), pc_CA = ps<float>(GM_CVW + 2), sp_col = ps<uint32_t>(GM_CVW + 2);
  if (!sp_sr) sp_sr = ps<uint32_t>(3 * (GM_CVW + 2)), sp_tl = ps<uint16_t>((GM_CVW / 8) * 64);
  if (!pc_GA || !pc_CA || !sp_col || !sp_sr || !sp_tl) return false;
#endif
  icaps = (Cap *)heap_caps_malloc(GM_ICAP * sizeof(Cap), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  icb = (uint16_t *)heap_caps_malloc(GM_ICB * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  // the frame's: the route and the car (no areas); the job's: one piece of a picture
  if (!cv_strip || !ctx_alloc(ctx_frame, 1500, 8) || !ctx_alloc(ctx_job, 3000, 12000)) return false;
  ctx_frame.v_ox = CX, ctx_frame.VW = HALO_W, ctx_frame.VH = HALO_H, ctx_frame.g_fade = true;
  ninner = 0;
  for (int i = 0; i < MAP_NODES; i++) {
    const float x = nx(i), y = ny(i), h = MAP_HALF * INV_U * 0.8f;
    if (fabsf(x) < h && fabsf(y) < h && adj_at[i + 1] > adj_at[i]) inner[ninner++] = i;
  }
#ifdef MAP_HOME_X
  home_node = nearest_node(MAP_HOME_X * INV_U, MAP_HOME_Y * INV_U);
#else
  home_node = inner[0];
#endif
  keep_round_trips();
  trips = 0, sim_s = sim_v = sim_t = sim_a = 0, gps.reset = true;
  rc_reset = true;
  // 18 Dec 2026, the user: "the pairing with the phone doesn't work — for now just the demo trip: it drives somewhere
  // by itself, turns, as before". So the random trips from the start (as `gmap demo`); a place from the phone still
  // takes over (nav_poll) and the car parks there. Parked at home from the start — park_home() alone here.
  park_home();
  nv_mode = NV_DEMO, nv_did = 0, next_route(home_node), gps.reset = true;
  nav_tell(0);
  cam_h = rhead(0), cam_z = opt_zoom, last_ms = 0;
#ifndef __EMSCRIPTEN__
  if (!jb_task && xTaskCreatePinnedToCore(job_task, "gmap_job", 6144, nullptr, 1, &jb_task, 0) != pdPASS) return false;
#endif
  return true;
}

// ---------- the racers ----------
// 18 Dec 2026, the user: "random dots on the map — fake racers, as in Need for Speed: now and then they pass me, or
// drive somewhere on the map, at random but sane speeds; dots with a thin outline, different colours of one brightness
// and saturation — as if other players drove the map". Each wanders the road graph: at a crossing — half the time the
// road towards the player (so they do come by), else any, never straight back. One that got far off (or into a dead
// end) starts anew at a crossing just outside the glass.
// Then: "not scripted — real people: he brakes before a turn down to a real speed, by the turn's angle, and turns; some
// faster, some slower, now and then speeding up and easing off; maybe some drive as a pair". So each has a character
// (its cruise speed, how hard it brakes and pulls away), knows its next road before the crossing — the turn's angle
// gives the speed to take it at, and it brakes to that in time; its cruise drifts; and one may follow another: the
// same roads, a few car lengths behind
#define GM_RACERS 6
#define GM_RHIST 6
struct Racer {
  uint16_t e, ne;         // its road and the next one (picked on entering this one)
  bool fwd, nfwd, on, vis, has_next;
  int8_t lead;            // whom it follows (-1 — nobody)
  float t, v;             // metres along its edge (from a, or from b going back), its speed
  float cruise, mood;     // its own cruise speed, and what it drifts by (0.8 .. 1.2)
  float brake, pull;      // m/s²
  float vcorn;            // the speed to take the coming crossing at
  float x, y, sx, sy;
  uint16_t h_node[GM_RHIST], h_e[GM_RHIST];  // the roads it took, by crossing (its follower takes the same)
  bool h_fwd[GM_RHIST];
  uint8_t hn;
};
static Racer rcr[GM_RACERS];
static bool rc_show = false;
static float rc_k[GM_RACERS], mk_k = 1;  // (Tilt: each one's scale on the leaning map; the finish's)
static const uint32_t C_RACER[GM_RACERS] = {0xFFD84A, 0xFF5AD0, 0xFF8E4A, 0xB98AFF, 0xFF5A6E, 0x4AFFD8};
static const uint32_t C_RACER_T[GM_RACERS] = {0xFF3B2E, 0xFF8A7E, 0xE02C20, 0xFFB0A6, 0xFF5E50, 0xC4261C};  // (Roadster: reds)
static void racer_at(const Racer &r, float &x, float &y) {
  const MapEdge &e = map_edges[r.e];
  const int16_t *p = map_epts + e.off * 2;
  float left = r.fwd ? r.t : elen[r.e] - r.t;
  for (int k = 1; k < e.n; k++) {
    const float ax = p[2 * k - 2] * INV_U, ay = p[2 * k - 1] * INV_U, dx = p[2 * k] * INV_U - ax, dy = p[2 * k + 1] * INV_U - ay;
    const float L = sqrtf(dx * dx + dy * dy);
    if (left <= L || k == e.n - 1) {
      const float u = L > 0.01f ? (left < 0 ? 0 : left > L ? 1 : left / L) : 0;
      x = ax + dx * u, y = ay + dy * u;
      return;
    }
    left -= L;
  }
  x = p[0] * INV_U, y = p[1] * INV_U;
}
// the way an edge is driven at its end (out false) or at its start (out true), as an angle
static float racer_dir(int e, bool fwd, bool out) {
  const MapEdge &E = map_edges[e];
  const int16_t *p = map_epts + E.off * 2;
  const int n = E.n;
  int i0, i1;
  if (fwd) i0 = out ? 0 : n - 2, i1 = i0 + 1;
  else i0 = out ? n - 1 : 1, i1 = i0 - 1;
  return atan2f((float)(p[2 * i1 + 1] - p[2 * i0 + 1]), (float)(p[2 * i1] - p[2 * i0]));
}
static bool racer_pick(int node, int not_e, float px, float py, uint16_t &oe, bool &ofwd) {  // a road out of a crossing
  const int a0 = adj_at[node], n = adj_at[node + 1] - a0;
  int pick = -1;
  if (n > 1 && (xr() & 1)) {  // towards the player
    float bd = 1e30f;
    for (int i = 0; i < n; i++) {
      if (adj[a0 + i].e == not_e) continue;
      const float dx = nx(adj[a0 + i].to) - px, dy = ny(adj[a0 + i].to) - py, d = dx * dx + dy * dy;
      if (d < bd) bd = d, pick = i;
    }
  }
  for (int k = 0; k < 8 && pick < 0 && n > 0; k++) {
    const int i = xr() % n;
    if (adj[a0 + i].e != not_e || n == 1) pick = i;
  }
  if (pick < 0 || elen[adj[a0 + pick].e] < 0.5f) return false;
  oe = adj[a0 + pick].e, ofwd = adj[a0 + pick].fwd;
  return true;
}
// On entering a road: the next one (its leader's, if it follows one) and the speed the turn into it allows
static void racer_plan(Racer &r, float px, float py) {
  const MapEdge &E = map_edges[r.e];
  const int node = r.fwd ? E.b : E.a;
  r.has_next = false;
  if (r.lead >= 0) {
    const Racer &L = rcr[r.lead];
    if (!L.on) r.lead = -1;
    else if (L.e == r.e && L.fwd == r.fwd) r.ne = L.ne, r.nfwd = L.nfwd, r.has_next = L.has_next;
    else {
      for (int k = 0; k < GM_RHIST && !r.has_next; k++) {  // (the latest first)
        const int i = (L.hn + GM_RHIST - 1 - k) % GM_RHIST;
        if (L.h_node[i] == node && L.h_e[i] != r.e) r.ne = L.h_e[i], r.nfwd = L.h_fwd[i], r.has_next = true;
      }
      if (!r.has_next) r.lead = -1;  // (lost it: on its own from here)
    }
  }
  if (!r.has_next) r.has_next = racer_pick(node, r.e, px, py, r.ne, r.nfwd);
  if (!r.has_next) { r.vcorn = 0; return; }  // (a dead end: it stops there, then starts anew elsewhere)
  const float a = fabsf(wrap(racer_dir(r.ne, r.nfwd, true) - racer_dir(r.e, r.fwd, false)));
  // straight on — as it goes; 45° — ~38 km/h; a right angle — ~19; back on itself — walking pace
  r.vcorn = a < 0.3f ? 99 : 16 * (1 - a / (0.75f * PI_F));
  if (r.vcorn < 3) r.vcorn = 3;
}
static void racer_character(Racer &r) {
  r.cruise = 9.5f + frand() * 8.5f;  // 34 .. 65 km/h, × its mood: 27 .. 78
  r.mood = 1, r.brake = 1.6f + frand() * 1.2f, r.pull = 1.1f + frand() * 1.1f;
}
static void racers_step(float dt, float px, float py) {
  rc_show = rc_on;  // (their own button since the user asked: any mode)
  if (!rc_show) return;
  static bool first = true;
  if (rc_reset) {
    rc_reset = false, first = true;
    for (Racer &r : rcr) r.on = r.vis = false, r.lead = -1;
  }
  const float R = 233 / (ctx_frame.v_z > 0.2f ? ctx_frame.v_z : 0.2f);  // the glass in metres
  for (int i = 0; i < GM_RACERS; i++) {
    Racer &r = rcr[i];
    if (r.on) {
      if (frand() < dt * 0.12f) r.mood = 0.8f + frand() * 0.4f;  // now and then: a push, or easing off
      float want = r.cruise * r.mood;
      if (r.lead >= 0 && rcr[r.lead].on) {  // a pair: its leader's speed, the gap held at ~16 m
        const Racer &L = rcr[r.lead];
        const float gap = sqrtf((L.x - r.x) * (L.x - r.x) + (L.y - r.y) * (L.y - r.y));
        want = L.v + (gap - 16) * 0.6f;
        want = want < 0 ? 0 : want > 23 ? 23 : want;
        if (gap > 160) r.lead = -1;
      } else r.lead = -1;
      // the speed from which its braking still makes the crossing's: v² = vcorn² + 2·brake·(what is left)
      const float left = elen[r.e] - r.t;
      const float env = sqrtf(r.vcorn * r.vcorn + 2 * r.brake * (left > 0 ? left : 0));
      if (want > env) want = env;
      if (r.v < want) r.v += r.pull * dt, r.v = r.v > want ? want : r.v;
      else r.v -= (r.brake + 1.5f) * dt, r.v = r.v < want ? want : r.v;
      r.t += r.v * dt;
      for (int k = 0; k < 4 && r.on && r.t >= elen[r.e]; k++) {
        if (!r.has_next) { r.on = false; break; }
        const float over = r.t - elen[r.e];
        const MapEdge &E = map_edges[r.e];
        r.h_node[r.hn] = r.fwd ? E.b : E.a, r.h_e[r.hn] = r.ne, r.h_fwd[r.hn] = r.nfwd, r.hn = (r.hn + 1) % GM_RHIST;
        r.e = r.ne, r.fwd = r.nfwd, r.t = over;
        racer_plan(r, px, py);
      }
      if (r.on) {
        racer_at(r, r.x, r.y);
        const float far = R + 420;
        if ((r.x - px) * (r.x - px) + (r.y - py) * (r.y - py) > far * far) r.on = false;
      }
    }
    if (!r.on) {  // anew
      r.lead = -1, r.hn = 0;
      for (int k = 0; k < GM_RHIST; k++) r.h_node[k] = 0xFFFF;
      for (int j = 0; j < GM_RACERS; j++)
        if (rcr[j].lead == i) rcr[j].lead = -1;
      if (!first && frand() < 0.4f) {  // a pair: behind one that is out of sight, nobody behind it yet, room on its road
        for (int j = 0; j < GM_RACERS && !r.on; j++) {
          const Racer &L = rcr[j];
          if (j == i || !L.on || L.vis || L.lead >= 0 || L.t < 18) continue;
          bool taken = false;
          for (int q = 0; q < GM_RACERS; q++) taken |= rcr[q].on && rcr[q].lead == j;
          if (taken) continue;
          r.e = L.e, r.fwd = L.fwd, r.t = L.t - 16, r.v = L.v, r.lead = (int8_t)j, r.on = true;
        }
      }
      // (or alone: a crossing just outside the glass; the very first ones — anywhere near, to be seen at once)
      for (int k = 0; k < 12 && !r.on; k++) {
        const int nd = inner[xr() % ninner];
        const float dx = nx(nd) - px, dy = ny(nd) - py, d2 = dx * dx + dy * dy;
        const float lo = first ? 50 : R + 30, hi = R + 300;
        if (d2 < lo * lo || d2 > hi * hi) continue;
        if (racer_pick(nd, -1, px, py, r.e, r.fwd)) r.on = true, r.t = 0, r.v = -1;
      }
      if (i == GM_RACERS - 1) first = false;
      if (!r.on) { r.vis = false; continue; }
      racer_character(r);
      if (r.v < 0) r.v = r.cruise * 0.8f;
      racer_plan(r, px, py);
      racer_at(r, r.x, r.y);
    }
    to_screen(r.x, r.y, r.sx, r.sy);
    const float cx = r.sx - CX, cy = r.sy - CY;
    r.vis = cx * cx + cy * cy < 250 * 250;
  }
}

// ---------- each frame (the layout, core 1) ----------
static uint64_t fr_cyc[4];  // (measure: the layout — the drive, the camera and the pictures, the capsules)
static uint32_t fr_caps, fr_ps;  // (capsules, frames whose capsules stayed in PSRAM)
static void frame(float dt) {
  uint32_t fc0 = GM_CC0();
  if (theme != theme_want || tilt_on != (look == LK_TILT)) {  // a new theme (or Tilt, its own colours and widths, coming or going): its colours, then the map's pictures anew (the first one at once — ~1 s)
    theme = theme_want, tilt_on = look == LK_TILT, pal = theme ? 1 : tilt_on ? 2 : 0, wid_k = tilt_on ? 2 : 1;
    apply_theme(), make_tables(), apply_look();
    kd_a = -1, cv_ok = ov_ok = false;
    halo_damage_all();
  }
  const float sdt = opt_pause ? 0 : dt * opt_speed;
  requests();
  nav_poll();
  if (nv_mode == NV_LIVE) {  // the phone's fixes move the screen (real time: the pace is the demo's)
    step_live(dt);
  } else if (nv_mode == NV_DRIVE) {  // to the phone's place by itself, then parked
    for (int i = 0; i < 4 && !nv_arrived; i++) {
      step_sim(sdt / 4);
      if (sim_s >= rt.len - 0.5f) sim_s = rt.len, sim_v = sim_a = 0, nv_arrived = true, LOG("gmap: arrived\n");
    }
  } else {
    for (int i = 0; i < 4; i++) {
      step_sim(sdt / 4), step_gps(sdt / 4);
      if (sim_s >= rt.len - 0.5f || want_home) {
        float cx, cy;
        rat(sim_s, cx, cy);
        next_route(want_home ? nearest_node(cx, cy) : rt.end);
        gps.reset = true;
        step_gps(0);
      }
    }
  }
  if (nv_mode != NV_DEMO) {  // (what the phone shows: twice a second is plenty — navlink.h sends it when it changes)
    static uint32_t told;
    const uint8_t st = nv_out_state();
    if ((st == 0 || st == 1 || st == 4) && halo_ms() - told > 500) told = halo_ms(), nav_tell(st == 0 ? 0 : nv_arrived ? 4 : 1);
  }
  uint32_t fc1 = GM_CC0();
  fr_cyc[0] += fc1 - fc0, fc0 = fc1;
  float px, py, hd, s, v;
  const uint8_t view = nv_mode == NV_LIVE ? 1 : nv_mode == NV_DRIVE ? 0 : opt_view;
  if (view == 2) px = gps.fx, py = gps.fy, hd = gps.fh, s = project(px, py, gps.s_disp, 80), v = gps.fv;
  else if (view == 1) s = gps.s_disp, rat(s, px, py), hd = rhead(s), v = gps.fv;
  else s = sim_s, rat(s, px, py), hd = rhead(s), v = sim_v;
  if (nv_mode == NV_LIVE && nv_out_state() == 6 && nv_fix) px = nv_fx, py = nv_fy, v = 0;  // (no route yet)
  // Parked: the map turned to a right angle (15 Dec 2026, the user: "near home the map is all blurred, artifacts"). The
  // turn reads the nearest pixel — at a few degrees off an axis (a city's grid against north) every straight edge
  // steps every few dozen pixels, roads and houses shimmer into a staircase; moving, nobody sees it, standing, everyone
  // does. At 0/90/180/270° each picture pixel is one screen pixel: crisp. The arrow shows the street's real heading
  const bool parked = nv_mode == NV_DRIVE && nv_arrived && look != LK_NFS;  // (NFS: the arrow up always, the map as it faces)
  const float want_h = parked ? roundf(hd / (PI_F / 2)) * (PI_F / 2) : hd;
  const float dh = wrap(want_h - cam_h);
  cam_h = wrap(cam_h + (view == 2 ? dh : dh * (dt * 5 < 1 ? dt * 5 : 1)));
  const bool square = parked && fabsf(wrap(want_h - cam_h)) < 0.002f;
  if (square) cam_h = wrap(want_h);
  // The screen's zoom is the picture's, exactly: one picture pixel to one screen pixel (a zoom with the speed read the
  // picture at 0.8–1.25 a step — a fine grid crawling over the roads)
  const float zt = opt_zoom;
  cam_z += (zt - cam_z) * (dt * 4 < 1 ? dt * 4 : 1);
  if (fabsf(zt - cam_z) < 0.002f) cam_z = zt;
  {  // the layer's alpha on the map itself (the turn fades by fade_k: the HUD's rows, now every row as the screen fades)
    const float fa = gm_a < 0 ? 0 : gm_a > 1 ? 1 : gm_a;
    if (fa != fa_was) {
      fa_was = fa;
      const int k = (int)(fa * 256 + 0.5f);
      for (int y = 0; y < HALO_H; y++) fade_k[y] = (uint16_t)((fade_b[y] * k + 128) >> 8);
      halo_damage_all();
    }
  }
  Ctx &F0 = ctx_frame;
  C = &ctx_frame;
  if (ps_caps) F0.caps = ps_caps, F0.cap_b = ps_cb, ps_caps = nullptr;  // (back to the PSRAM lists for building)
  F0.v_px = px, F0.v_py = py, F0.v_z = cam_z * gm_vs, v_s = s, v_h = view == 2 || parked ? hd : cam_h;
  v_rot = -(cam_h + PI_F / 2), F0.v_cr = cosf(v_rot), F0.v_sr = sinf(v_rot);
  F0.v_cary = CY + gm_vy + (LK[look].car_y - CY) * gm_vs, F0.v_ox = CX + (LK[look].car_x - CX) * gm_vs;  // (Classic: CAR_DY below)
  if (look == LK_TILT) F0.v_z = cam_z, F0.v_cary = GM_TL_CARY, F0.v_ox = CX;  // (its rows' tables are for this very place)
  if (square) {  // (exactly: cosf(π/2) is 4e-8, not 0 — the turn's 16.16 steps must be whole)
    const int q = ((int)roundf(v_rot / (PI_F / 2)) % 4 + 4) % 4;
    F0.v_cr = q == 0 ? 1 : q == 2 ? -1 : 0, F0.v_sr = q == 1 ? 1 : q == 3 ? -1 : 0;
  }
  // the HUD's words
  snprintf(s_speed, sizeof s_speed, "%d", (int)(v * 3.6f + 0.5f));
  v_man = -1;
  for (int k = 0; k < rt.nman; k++)
    if (rt.man[k].s > s + 3) { v_man = k; break; }
  if (roam) v_man = -1;  // (a free ride: no turn to tell)
  if (v_man >= 0) fmt_dist(s_dist, sizeof s_dist, rt.man[v_man].s - s);
  snprintf(s_street, sizeof s_street, "%s", map_names[map_edges[rt.e[ridx(s)]].name]);
  if (v_man >= 0) fmt_split(s_dnum, sizeof s_dnum, s_dunit, sizeof s_dunit, rt.man[v_man].s - s);
  if (look != LK_CLASSIC && look != LK_NFS) {
    static uint32_t t_was = ~0u;
    if (halo_ms() / 1000 != t_was) {  // the clock
      t_was = halo_ms() / 1000;
      const time_t now = time(nullptr);
      struct tm t;
      localtime_r(&now, &t);
      snprintf(s_time, sizeof s_time, "%02d:%02d", t.tm_hour, t.tm_min);
    }
    static char sg_was[48];
    static uint8_t sg_look = 255;
    if (sg_look != look || strcmp(sg_was, s_street)) {  // the sign: the street, cut to the look's width
      sg_look = look, snprintf(sg_was, sizeof sg_was, "%s", s_street), snprintf(s_sign, sizeof s_sign, "%s", s_street);
      int n = strlen(s_sign);
      const int room = LK[look].sign_w - 28;
      while (n > 1 && halo_text_width(gm_t22, s_sign) > room) {
        while (n > 1 && (s_sign[n - 1] & 0xC0) == 0x80) n--;  // (a whole letter)
        n--;
        while (n > 1 && s_sign[n - 1] == ' ') n--;
        snprintf(s_sign + n, sizeof s_sign - n, "\xE2\x80\xA6");
      }
      sign_w = s_sign[0] ? halo_text_width(gm_t22, s_sign) + 28 : 0;
    }
  }
  racers_step(sdt, px, py);
  mk_k = 1;
  if (look == LK_TILT)  // the racers onto the leaning map, smaller with the distance
    for (int i = 0; i < GM_RACERS; i++) {
      Racer &r = rcr[i];
      rc_k[i] = 1;
      if (!r.on) continue;
      r.vis = tilt_pt(r.sx, r.sy, r.sx, r.sy, rc_k[i]) && r.sy > GM_TL_Y0 + 24 && (r.sx - CX) * (r.sx - CX) + (r.sy - CY) * (r.sy - CY) < 250 * 250;
    }
  else
    for (int i = 0; i < GM_RACERS; i++) rc_k[i] = 1;
  {  // marks
    float x, y;
    rat(rt.len, x, y), to_screen(x, y, dest_sx, dest_sy);
    dest_vis = !roam && !rt.home && dest_sx > -20 && dest_sx < HALO_W + 20 && dest_sy > -20 && dest_sy < HALO_H + 20;
    if (look == LK_TILT) dest_vis = !roam && !rt.home && tilt_pt(dest_sx, dest_sy, dest_sx, dest_sy, mk_k) && dest_sy > GM_TL_Y0 + 30;
#ifdef MAP_HOME_X
    // off the circle: held on the rim in its direction, like the N; near the N it steps inward, out of the letter's way
    to_screen(MAP_HOME_X * INV_U, MAP_HOME_Y * INV_U, home_sx, home_sy);
    if (look == LK_CLASSIC) {
      const float dx = home_sx - CX, dy = home_sy - CY, d = sqrtf(dx * dx + dy * dy) + 1e-3f;
      float dn = wrap(atan2f(dx, -dy) - v_rot);  // (its angle from 12 o'clock, clockwise: as the N's v_rot)
      const float near_n = 1 - fabsf(dn) / 0.24f, rp = CX - 26 - (near_n > 0 ? 38 * near_n : 0);
      if (d > rp) home_sx = CX + dx * rp / d, home_sy = CY + dy * rp / d;
    } else {  // a look: off the map's part of the screen — held on its edge, on the line from the rider to home
      // Its room: the glass's circle and the look's straight sides, each 24 px in — exact numbers, not the rows'
      // tables (19 Dec 2026, the user: "on the edge it moves as if on a square grid, not along the circle — it must
      // glide along the arc": the search went in 3 px steps over whole rows — steps of several pixels where the
      // circle is steep). The room is convex and the rider is inside it: the way out along the line is the nearest
      // of the sides' crossings — one sqrt a frame, no loop
      {
        const LookDef &D = LK[look];
        const float ax = F0.v_ox, ay = F0.v_cary, dx = home_sx - ax, dy = home_sy - ay;
        const float HM = 24, rr = CX - HM;
        float t = 1;  // (the line's part from the rider, 0..1: 1 — home itself)
        auto side = [&](float p, float dp, float lim, bool above) {  // p + t·dp ≥ lim (above) or ≤ lim
          if (above ? p + dp < lim : p + dp > lim) {
            const float k = dp != 0 ? (lim - p) / dp : 0;
            if (k < t) t = k;
          }
        };
        if (D.x0 > 0) side(ax, dx, D.x0 + HM, true);
        if (D.y0 > 0) side(ay, dy, D.y0 + HM, true);
        if (D.y1 < HALO_H) side(ay, dy, D.y1 - HM, false);
        const float hx = home_sx - CX, hy = home_sy - CY;
        if (hx * hx + hy * hy > rr * rr) {  // |a + t·d − c| = rr, the root ahead
          const float fx = ax - CX, fy = ay - CY, qa = dx * dx + dy * dy, qb = fx * dx + fy * dy, qc = fx * fx + fy * fy - rr * rr;
          const float disc = qb * qb - qa * qc;
          const float k = qa > 1e-6f && disc > 0 ? (-qb + sqrtf(disc)) / qa : 0;
          if (k < t) t = k;
        }
        if (t < 0) t = 0;
        if (t < 1) home_sx = ax + dx * t, home_sy = ay + dy * t;
      }
      if (LK[look].card && v_man >= 0 && home_sy < 126 && fabsf(home_sx - CX) < 112) home_sy = 126;  // (out from under the card)
      const float hx = MAP_HOME_X * INV_U - px, hy = MAP_HOME_Y * INV_U - py, hm = sqrtf(hx * hx + hy * hy);
      fmt_dist(s_hdist, sizeof s_hdist, hm), fmt_split(s_hnum, sizeof s_hnum, s_hunit, sizeof s_hunit, hm);
    }
    home_vis = home_on && look != LK_NFS && look != LK_TILT;  // (NFS, Tilt: no marks but the route's end; off — the shade's button Home)
#endif
  }
  // The pictures: a ring a zoom, each following a point on the route ahead of where the screen's middle is at its zoom
  // (the rider is off the middle in most looks: the middle's place in the world is each zoom's own) — where the car
  // will be in ~10 s, at most GM_AHEAD px off. The frame reads the ring nearest to the camera's zoom that holds the
  // whole circle: at rest the wanted one, 1 : 1; while the zoom is on its way — the next one as soon as it covers
  const float want = opt_zoom;
  int wi = 0;
  for (int i = 1; i < GM_NR; i++)
    if (fabsf(GM_RZ[i] - want) < fabsf(GM_RZ[wi] - want)) wi = i;
  front = &pic_r[wi];
  // (the world under the screen's middle: to_screen turned round)
  const float mx = F0.v_cr * (CX - F0.v_ox) + F0.v_sr * (CY - F0.v_cary), my = -F0.v_sr * (CX - F0.v_ox) + F0.v_cr * (CY - F0.v_cary);
  const float wcx = F0.v_px + mx / F0.v_z, wcy = F0.v_py + my / F0.v_z;
  // (the wanted one's aim every frame; the others' in turn, one a frame of four — theirs may be 0.1 s old)
  static float aim_x[GM_NR], aim_y[GM_NR], mid_x[GM_NR], mid_y[GM_NR], q_x[GM_NR], q_y[GM_NR];
  static uint32_t aim_n = 0;
  aim_n++;
  for (int i = 0; i < GM_NR; i++) {
    if (cv_ok && i != wi && (aim_n & 3) != (uint32_t)i) continue;
    const float z = GM_RZ[i], wz = z * gm_vs, vpx = v * opt_speed * z;
    const float ahead = (vpx * 10 < GM_AHEAD ? vpx * 10 : GM_AHEAD) / z;
    const float twx = F0.v_px + mx / wz, twy = F0.v_py + my / wz;
    float ncx = twx + cosf(hd) * ahead, ncy = twy + sinf(hd) * ahead;
    if (view != 2) {
      const float sa = s + ahead + (F0.v_cary - CY) / wz;  // (the rider below the middle: the middle is that much ahead)
      rat(sa < rt.len ? sa : rt.len, ncx, ncy);
      const float dx = ncx - twx, dy = ncy - twy, d = sqrtf(dx * dx + dy * dy);
      if (d > ahead) ncx = twx + dx * ahead / d, ncy = twy + dy * ahead / d;
    }
    // (a quick picture's middle: where the ride takes the screen's middle by the time it is drawn — as long as the last one)
    const float qt = (st_last < 600 ? 600 : st_last > 1800 ? 1800 : st_last) * 0.001f;
    const float qlead = (vpx * qt < 80 ? vpx * qt : 80) / z;
    float qx = twx + cosf(hd) * qlead, qy = twy + sinf(hd) * qlead;
    if (view != 2 && !parked) {  // along the route, the map turned as it will be there: a corner swings the middle
      // round the rider — up to ~180 px aside of a straight guess
      const float sq = s + qlead < rt.len ? s + qlead : rt.len, rq = -(rhead(sq) + PI_F / 2), cq = cosf(rq), sn = sinf(rq);
      rat(sq, qx, qy);
      qx += (cq * (CX - F0.v_ox) + sn * (CY - F0.v_cary)) / wz, qy += (-sn * (CX - F0.v_ox) + cq * (CY - F0.v_cary)) / wz;
    }
    aim_x[i] = ncx, aim_y[i] = ncy, mid_x[i] = twx, mid_y[i] = twy, q_x[i] = qx, q_y[i] = qy;
  }
  if (!cv_ok) {  // the first one: the wanted zoom's, at once; the others and the overview in the background
    for (int i = 0; i < GM_NR; i++) rg_ok[i] = false;
    ov_ok = false;
    // (a zoom on its way and Tilt read more than the circle at 1 : 1 — the open shade, the map behind it a little smaller, still fits; the first picture after a start — whole, as it was)
    const bool quick = cv_had && look != LK_TILT && fabsf(cam_z - GM_RZ[wi]) < 0.02f * GM_RZ[wi] && 236 * GM_RZ[wi] <= 268 * F0.v_z;
    cv_had = true;
    canvas_now(&pic_r[wi], aim_x[wi], aim_y[wi], GM_RZ[wi], quick, mid_x[wi], mid_y[wi]);
  }
  if (jb_state == 2) canvas_take();
  {
    int need = -1;
    bool moved = false;
    for (int n = 0; n < GM_NR; n++) {  // (the wanted one first)
      const int i = n == 0 ? wi : wi >= n ? n - 1 : n;
      Pic &R = pic_r[i];
      if (rg_ok[i]) {
        const int ou = R.tu0, ov = R.tv0;
        pic_target(&R, aim_x[i], aim_y[i]);
        moved |= R.tu0 != ou || R.tv0 != ov;
        const int au = R.tu0 > R.vu0 ? R.tu0 : R.vu0, bu = R.tu0 + GM_CVS < R.vu1 ? R.tu0 + GM_CVS : R.vu1;
        const int av = R.tv0 > R.vv0 ? R.tv0 : R.vv0, bv = R.tv0 + GM_CVS < R.vv1 ? R.tv0 + GM_CVS : R.vv1;
        // (half of what it holds: a quick picture is GM_QK a side till its strips grow it)
        const int hu = (R.vu1 - R.vu0) / 2 < GM_CVS / 2 ? (R.vu1 - R.vu0) / 2 : GM_CVS / 2;
        const int hv = (R.vv1 - R.vv0) / 2 < GM_CVS / 2 ? (R.vv1 - R.vv0) / 2 : GM_CVS / 2;
        if (bu - au >= hu && bv - av >= hv) continue;  // (else a jump: anew — the ring's strips would take long)
      }
      if (need < 0) need = i;
    }
    if (jb_state != 0) {  // (a whole picture is being drawn: the front's urgent strips go on between its pieces)
      if (moved) job_go();
    } else if (need >= 0) {  // a ring anew: what the circle needs first, its strips grow the rest
      canvas_stop();
      rg_ok[need] = false;
      canvas_start(&pic_r[need], aim_x[need], aim_y[need], GM_RZ[need], true, q_x[need], q_y[need]);
      tor_run = true, job_go();
    } else if (!ov_ok) {
      canvas_stop();
      canvas_start(&pic_ov, 0, 0, GM_OVS / (2.0f * MAP_HALF * INV_U), false);
      tor_run = true, job_go();
    } else if (moved || !tor_run) tor_run = true, job_go();
  }
  // What the frame reads: each ring's V as it is now (the job only ever changes one number of it at a time), the one
  // picked, then counted
  int pick = -1, pu0 = 0, pu1 = 0, pv0 = 0, pv1 = 0;
  float pcost = 1e9f, t_front = 1e9f;
  for (int i = 0; i < GM_NR; i++) {
    const Pic &P = pic_r[i];
    if (!rg_ok[i]) { rg_urgent[i] = false; continue; }
    const int u0 = P.vu0, u1 = P.vu1, v0 = P.vv0, v1 = P.vv1;
    const float k = P.z / (F0.v_z > 0.1f ? F0.v_z : 0.1f), rad = 236 * k;  // the circle's radius in this picture
    const float cu = P.z * (wcx - P.ox), cvv = P.z * (wcy - P.oy);
    const float sl = fminf(fminf(cu - rad - u0, u1 - rad - cu), fminf(cvv - rad - v0, v1 - rad - cvv));
    const float cost = k > 1 ? k : 1 / k;
    if (sl >= 0 && cost < pcost) pcost = cost, pick = i, pu0 = u0, pu1 = u1, pv0 = v0, pv1 = v1;
    {  // its edge: as the screen will stand at its own zoom — near (a strip at once) or over 3 s away (the job rests)
      const float ru = P.z * (mid_x[i] - P.ox), rv = P.z * (mid_y[i] - P.oy), vpx = v * opt_speed * P.z;
      const float sr = fminf(fminf(ru - 236 - u0, u1 - 236 - ru), fminf(rv - 236 - v0, v1 - 236 - rv));
      const float dx = cosf(hd), dy = sinf(hd);
      float ahead_px = 1e9f;
      if (dx > 0.01f) ahead_px = fminf(ahead_px, (u1 - 236 - ru) / dx);
      if (dx < -0.01f) ahead_px = fminf(ahead_px, (ru - 236 - u0) / -dx);
      if (dy > 0.01f) ahead_px = fminf(ahead_px, (v1 - 236 - rv) / dy);
      if (dy < -0.01f) ahead_px = fminf(ahead_px, (rv - 236 - v0) / -dy);
      const float t_edge = vpx > 1 ? ahead_px / vpx : 1e9f;
      rg_urgent[i] = sr < 100 || t_edge < 2;
      if (i == wi) t_front = t_edge;
    }
  }
  if (pick >= 0) {
    shown = &pic_r[pick];
    fv_u0 = pu0, fv_u1 = pu1, fv_v0 = pv0, fv_v1 = pv1;
    static int tb_u0 = -1, tb_u1 = -1, tb_v0 = -1, tb_v1 = -1;
    if (pu0 != tb_u0 || pu1 != tb_u1) {  // the turn's tables: the cells of what V holds (the same for every ring)
      tb_u0 = pu0, tb_u1 = pu1;
      int m = pu0 % GM_CVS;
      for (int g = pu0; g < pu1; g++) {
        fr_co[g & (GM_RING - 1)] = cv_coff[m];
        if (++m == GM_CVS) m = 0;
      }
    }
    if (pv0 != tb_v0 || pv1 != tb_v1) {
      tb_v0 = pv0, tb_v1 = pv1;
      int m = pv0 % GM_CVS;
      for (int g = pv0; g < pv1; g++) {
        fr_ro[g & (GM_RING - 1)] = cv_roff[m];
        if (++m == GM_CVS) m = 0;
      }
    }
  } else if (ov_ok) {  // (no ring holds the circle — a jump, a theme: the overview meanwhile)
    shown = &pic_ov;
    fv_u0 = fv_v0 = 0, fv_u1 = fv_v1 = GM_OVS;
  } else shown = front, fv_u0 = fv_u1 = fv_v0 = fv_v1 = 0;  // (nothing yet: the ground's colour)
  if (look == LK_TILT) {  // Tilt: every picture there is, by zoom — each row takes its own (blit_tilt)
    if (!t2_ro[0])
      for (int i = 0; i < GM_NR; i++) t2_ro[i] = ps<uint32_t>(GM_RING), t2_co[i] = ps<uint16_t>(GM_RING);  // (in internal RAM the turn was no faster: 7.1–7.5 against 7.3–7.7 ms a core)
    int ns = 0;
    if (ov_ok) tl_src[ns++] = {pic_ov.px, ov_roff, ov_coff, pic_ov.z, pic_ov.ox, pic_ov.oy, 0, GM_OVS, 0, GM_OVS, false, 0};
    static int q_u0[GM_NR], q_u1[GM_NR], q_v0[GM_NR], q_v1[GM_NR];
    for (int i = 0; i < GM_NR; i++) {
      const Pic &P = pic_r[i];
      if (!rg_ok[i] || !t2_ro[i] || !t2_co[i]) continue;
      const int u0 = i == pick ? pu0 : (int)P.vu0, u1 = i == pick ? pu1 : (int)P.vu1, v0 = i == pick ? pv0 : (int)P.vv0, v1 = i == pick ? pv1 : (int)P.vv1;
      if (u1 <= u0 || v1 <= v0) continue;
      if (u0 != q_u0[i] || u1 != q_u1[i]) {
        q_u0[i] = u0, q_u1[i] = u1;
        int m = u0 % GM_CVS;
        for (int g = u0; g < u1; g++) {
          t2_co[i][g & (GM_RING - 1)] = cv_coff[m];
          if (++m == GM_CVS) m = 0;
        }
      }
      if (v0 != q_v0[i] || v1 != q_v1[i]) {
        q_v0[i] = v0, q_v1[i] = v1;
        int m = v0 % GM_CVS;
        for (int g = v0; g < v1; g++) {
          t2_ro[i][g & (GM_RING - 1)] = cv_roff[m];
          if (++m == GM_CVS) m = 0;
        }
      }
      tl_src[ns++] = {P.px, i == pick ? fr_ro : t2_ro[i], i == pick ? fr_co : t2_co[i], P.z, P.ox, P.oy, u0, u1, v0, v1, true, (uint8_t)(1 + i)};
    }
    tl_nsrc = ns;
  }
  __sync_synchronize();
  fv_seq = fv_seq + 1;
  jb_pace = opt_pace && pick == wi && t_front > 3;
  st_soft += pick >= 0 && pcost > 1.02f;
  st_frames++, st_ovf += shown == &pic_ov;
  {  // (measure: frames shown twice, by turning / the angle / the job)
    static float last_rot = 0;
    const float w = dt > 0 ? fabsf(wrap(v_rot - last_rot)) / dt : 0;
    last_rot = v_rot;
    float a = fmodf(fabsf(v_rot), PI_F / 2);
    a = a > PI_F / 4 ? PI_F / 2 - a : a;  // 0 — the map axis-aligned, π/4 — diagonal
    static uint32_t last_pc = 0;
    const int turn = w > 0.15f, ang = a < 0.13f ? 0 : a < 0.4f ? 1 : 2, job = jb_pieces != last_pc;
    last_pc = jb_pieces;
    const int miss = dt > 0.025f ? (int)(dt / 0.0169f + 0.5f) - 1 : 0;
    ms_n[turn][ang][job]++, ms_miss[turn][ang][job] += miss;
  }
#ifdef __EMSCRIPTEN__
  if (jb_cancel && jb_state == 1) jb_cancel = false, jb_state = 0;
  {  // (the page: the job here, ~8 ms a frame)
    C = &ctx_job;
    const uint32_t t0 = millis();
    while (millis() - t0 < 8) {
      if (jb_state == 1) {
        if (job_step()) jb_state = 2;
      } else if (jb_state != 0 || !tor_run || tor_step(false) != 1) break;
    }
    C = &ctx_frame;
  }
#endif
  fc1 = GM_CC0(), fr_cyc[1] += fc1 - fc0, fc0 = fc1;
  F0.ncap = F0.nedge = 0, F0.over_cap = false;
  build_live();
  build_finish();
  fr_caps += F0.ncap;
  if (icaps && icb && F0.ncap <= GM_ICAP && F0.cap_at[GM_NB] <= GM_ICB) {
    memcpy(icaps, F0.caps, F0.ncap * sizeof(Cap)), memcpy(icb, F0.cap_b, F0.cap_at[GM_NB] * sizeof(uint16_t));
    ps_caps = F0.caps, ps_cb = F0.cap_b, F0.caps = icaps, F0.cap_b = icb;
  } else fr_ps++;
  fr_cyc[2] += GM_CC0() - fc0;
}

// one band (both cores, each its half of the columns)
// The turn card's plate, worked out once (15 Dec 2026): the accent rim (0.55) under the dark plate (0.92) blended each
// frame as two rounded rects — every pixel twice, 1.6 ms a frame on each core. Per pixel: keep (0..32) of the map and
// the plates' own colour to add (premultiplied, the smoothing's spread form); one blend. Rows: the plain middle run (the
// same pair) held apart, so the most of a row reads no table
static float rr_cov(float px, float py, float x0, float y0, float x1, float y1, float r) {
  const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hw = (x1 - x0) / 2, hh = (y1 - y0) / 2;
  const float qx = fabsf(px - cx) - (hw - r), qy = fabsf(py - cy) - (hh - r);
  const float d = qx > 0 && qy > 0 ? sqrtf(qx * qx + qy * qy) - r : fmaxf(qx, qy) - r;
  return d > 0.5f ? 0 : d < -0.5f ? 1 : 0.5f - d;
}
static void card_prep(float A) {  // (the layout, before the bands: only when the layer's alpha changes)
  if (!kd_keep || fabsf(A - kd_a) < 0.004f) return;
  kd_a = A;
  const uint16_t acc = rgb565(C_ACCENT), dk = rgb565(C_DARK);
  const float kr = theme ? 3 : 14, ka_o = theme ? 1.0f : 0.55f;  // (Roadster: a sharp plate, its outline whole)
  const float ar = (acc >> 11) & 31, ag = (acc >> 5) & 63, ab = acc & 31, dr = (dk >> 11) & 31, dg = (dk >> 5) & 63, db = dk & 31;
  for (int j = 0; j < GM_KH; j++) {
    const float py = GM_KY0 + j + 0.5f;
    for (int i = 0; i < GM_KW; i++) {
      const float px = GM_KX0 + i + 0.5f;
      const float ao = ka_o * A * rr_cov(px, py, CX - 92, 44, CX + 92, 106, kr);
      const float ai = 0.92f * A * rr_cov(px, py, CX - 90.5f, 45.5f, CX + 90.5f, 104.5f, kr - 1.5f);
      const float keep = (1 - ao) * (1 - ai), ka = ao * (1 - ai);  // (the map's share; the rim's)
      const int k = (int)(keep * 32 + 0.5f);
      const uint32_t R = (uint32_t)(ar * ka + dr * ai + 0.5f), G = (uint32_t)(ag * ka + dg * ai + 0.5f), B = (uint32_t)(ab * ka + db * ai + 0.5f);
      const uint32_t c = R << 11 | G << 5 | B;  // (native order: the blend spreads the pixel after HALO_PX)
      kd_keep[j * GM_KW + i] = (uint8_t)k, kd_add[j * GM_KW + i] = (c | c << 16) & 0x07E0F81F;
    }
  }
  const int mi = (GM_KH / 2) * GM_KW + GM_KW / 2;
  kd_mk = kd_keep[mi], kd_ma = kd_add[mi];
  {
    const uint32_t c = GM_SPR(cv_bg), t = ((c * kd_mk >> 5) & 0x07E0F81F) + kd_ma;
    kd_cpx = HALO_PX((uint16_t)(t | (t >> 16)));
  }
  for (int j = 0; j < GM_KH; j++) {
    int a = GM_KW / 2, b = GM_KW / 2;
    while (a > 0 && kd_keep[j * GM_KW + a - 1] == kd_mk && kd_add[j * GM_KW + a - 1] == kd_ma) a--;
    while (b < GM_KW - 1 && kd_keep[j * GM_KW + b + 1] == kd_mk && kd_add[j * GM_KW + b + 1] == kd_ma) b++;
    if (kd_keep[j * GM_KW + GM_KW / 2] != kd_mk || kd_add[j * GM_KW + GM_KW / 2] != kd_ma) a = 1, b = 0;  // (no plain run)
    kd_ia[j] = (int16_t)a, kd_ib[j] = (int16_t)b;
  }
}
static inline __attribute__((always_inline)) void kd_px1(uint16_t *o, int k, uint32_t d) {
  const uint32_t c = GM_SPR(*o);
  const uint32_t t = ((c * (uint32_t)k >> 5) & 0x07E0F81F) + d;
  *o = HALO_PX((uint16_t)(t | (t >> 16)));
}
static void GM_HOT __attribute__((optimize("O2"))) card_band(int ya, int yb) {
  const int y0 = ya > GM_KY0 ? ya : GM_KY0, y1 = yb < GM_KY0 + GM_KH - 1 ? yb : GM_KY0 + GM_KH - 1;
  const int x0 = hb.x0 > GM_KX0 ? hb.x0 : GM_KX0, x1 = hb.x1 < GM_KX0 + GM_KW - 1 ? hb.x1 : GM_KX0 + GM_KW - 1;
  if (x1 < x0) return;
  const int mk = kd_mk;
  const uint32_t ma = kd_ma;
  for (int y = y0; y <= y1; y++) {
    const int j = y - GM_KY0;
    uint16_t *row = gm_row(y);
    const uint8_t *K = kd_keep + j * GM_KW - GM_KX0;
    const uint32_t *D = kd_add + j * GM_KW - GM_KX0;
    int ia = GM_KX0 + kd_ia[j], ib = GM_KX0 + kd_ib[j];  // (the plain run, cut to this core's columns)
    if (ia < x0) ia = x0;
    if (ib > x1) ib = x1;
    if (ia > ib) ia = x1 + 1, ib = x1;
    for (int x = x0; x < ia; x++) kd_px1(row + x, K[x], D[x]);
    if (kd_skip)
      for (uint16_t *o = row + ia, *oe = row + ib; o <= oe; o++) *o = kd_cpx;
    else
      for (uint16_t *o = row + ia, *oe = row + ib; o <= oe; o++) kd_px1(o, mk, ma);
    for (int x = ib + 1; x <= x1; x++) kd_px1(row + x, K[x], D[x]);
  }
}

#ifndef __EMSCRIPTEN__
#define GM_CC() esp_cpu_get_cycle_count()
#else
#define GM_CC() 0u
#endif
// A look's panel: the circle's part that is not the map, plain; its edge to the map — a line
static inline uint16_t dim_px(uint32_t rgb, float A) {
  const int k = (int)(A * 256);
  const uint32_t r = ((rgb >> 16) & 255) * k >> 8, g = ((rgb >> 8) & 255) * k >> 8, b = (rgb & 255) * k >> 8;
  return HALO_PX(rgb565(r << 16 | g << 8 | b));
}
static void GM_HOT __attribute__((optimize("O2"))) panel_band(int ya, int yb, float A) {
  const LookDef &D = LK[look];
  if (D.x0 <= 0 && D.y0 <= 0 && D.y1 >= HALO_H) return;
  const bool tl = look == LK_TILT;  // (Tilt: plain black above the map — what its far end fades into; no line, no dots)
  const uint16_t pp = tl ? 0 : dim_px(C_PANEL, A), lp = dim_px(C_LINE, A);  // (the accent at 0.55 over the panel)
  const uint16_t dp = dim_px(C_DOT, A);
  for (int y = ya; y <= yb; y++) {
    const int w = circ_w[y];
    if (w < 0) continue;
    const int cl = hb.x0 > (int)CX - w ? hb.x0 : (int)CX - w, cr = hb.x1 < (int)CX + w ? hb.x1 : (int)CX + w;
    uint16_t *row = gm_row(y);
    const int a = mp_xa[y], b = mp_xb[y];
    const bool hl = !tl && ((D.y1 < HALO_H && (y == D.y1 || y == D.y1 + 1)) || (D.y0 > 0 && (y == D.y0 - 1 || y == D.y0 - 2)));
    if (a > b) {
      const uint16_t c = hl ? lp : pp;
      for (uint16_t *o = row + cl, *e = row + cr; o <= e; o++) *o = c;
    } else {  // (the map's row: the panel to its left with the line, and whatever the circle has to its right)
      const int le = a - 3 < cr ? a - 3 : cr;
      for (uint16_t *o = row + cl, *e = row + le; o <= e; o++) *o = pp;
      for (int x = a - 2 > cl ? a - 2 : cl; x <= cr && x < a; x++) row[x] = lp;
      for (uint16_t *o = row + (b + 1 > cl ? b + 1 : cl), *e = row + cr; o <= e; o++) *o = pp;
    }
    if (theme && !tl && (y & 15) == 8 && !hl)  // (Roadster: the panel's dotted ground)
      for (int x = (cl & ~15) + 8; x <= cr; x += 16)
        if (x >= cl && (a > b || x < a - 3 || x > b)) row[x] = dp;
  }
}
static void hud_look(int ya, int yb, float A) {
  const LookDef &D = LK[look];
  auto in = [&](float y0, float y1) { return y1 >= ya && y0 <= yb + 1; };
  const int32_t pbg = A >= 0.999f ? (int32_t)C_PANEL : -1;  // (on the panel: the letters' edges ready, no blending)
  auto txt = [&](const HaloFont &f, const char *t, float x, float base, uint32_t col, int align, int32_t bg) {
    if (in(base - f.ascent - 2, base - f.ascent + f.line + 2)) halo_text(f, t, x, base - f.ascent, col, A, align, 1, 0, bg);
  };
  auto ico = [&](const HaloMask &m, float cx, float cy, float k, uint32_t col) {
    if (in(cy - m.h * k / 2 - 2, cy + m.h * k / 2 + 2)) halo_mask(m, cx - m.w * k / 2, cy - m.h * k / 2, col, A, k);
  };
  const bool man = v_man >= 0;
  const HaloMask *tic = man ? turn_icon(rt.man[v_man]) : nullptr;
  // The turn's icon by its height on the glass: the arrows, the flag and the house are drawn in different sizes
  auto turn = [&](float cx, float cy, int h, uint32_t col = 0x1000000) { ico(tic == &gm_ic_home ? gm_ic_homeb : *tic, cx, cy, h * (1.0f / 84), col > 0xFFFFFF ? C_ROUTE : col); };  // (h: the icon's cell; the arrow fills about two thirds of it)
  switch (look) {
    case LK_CHIP:  // all over the map: the speed at the bottom
      txt(gm_n88, s_speed, CX + 34, 442, C_INK, 2, -1);
      txt(gm_t15, "km/h", CX + 42, 442, C_DIM, 0, -1);
      break;
    case LK_PANEL:  // the panel below: home · the speed · the time
      txt(gm_n88, s_speed, CX, 424, C_INK, 1, pbg);
      txt(gm_t15, "km/h", CX, 450, C_DIM, 1, pbg);
      ico(gm_ic_home, 112, 354, 1, C_HOME);
      txt(gm_n26, s_hdist, 114, 398, C_HOME, 1, pbg);
      txt(gm_n26, s_time, 356, 398, C_DIM, 1, pbg);
      break;
    case LK_TOP:  // the panel above: home · the speed · the turn
      txt(gm_n88, s_speed, CX, 122, C_INK, 1, pbg);
      ico(gm_ic_home, 108, 76, 1, C_HOME);
      txt(gm_n26, s_hdist, 110, 124, C_HOME, 1, pbg);
      if (man) turn(358, 70, 82), txt(gm_n26, s_dist, 358, 126, C_INK, 1, pbg);
      break;
    case LK_CELLS: {  // three cells below: home | the speed | the turn; the time under them
      const uint16_t lp = dim_px(C_LINE, A);
      for (int y = ya > 322 ? ya : 322; y <= yb && y <= 404; y++)
        for (int x : {162, 163, 302, 303})
          if (x >= hb.x0 && x <= hb.x1) gm_row(y)[x] = lp;
      ico(gm_ic_home, 104, 332, 0.8f, C_HOME);
      txt(gm_n40, s_hnum, 104, 382, C_HOME, 1, pbg);
      txt(gm_t15, s_hunit, 104, 404, C_DIM, 1, pbg);
      txt(gm_n88, s_speed, CX, 390, C_INK, 1, pbg);
      txt(gm_t15, "km/h", CX, 414, C_DIM, 1, pbg);
      if (man) turn(362, 336, 76), txt(gm_n40, s_dnum, 362, 396, C_INK, 1, pbg), txt(gm_t15, s_dunit, 362, 416, C_DIM, 1, pbg);
      txt(gm_n26, s_time, CX, 450, C_DIM, 1, pbg);
      break;
    }
    case LK_SIDE:  // a strip on the left: the turn, the speed, home
      if (man) turn(88, 112, 92), txt(gm_n26, s_dist, 88, 180, C_INK, 1, pbg);
      txt(gm_c88, s_speed, 82, 284, C_INK, 1, pbg);
      txt(gm_t15, "km/h", 82, 308, C_DIM, 1, pbg);
      ico(gm_ic_home, 96, 342, 0.9f, C_HOME);
      txt(gm_n26, s_hdist, 102, 386, C_HOME, 1, pbg);
      break;
    case LK_TILT: {  // the turn's arrow on the left, the metres to it and the street in the middle (no speed: the user)
      const int32_t kbg = A >= 0.999f ? 0 : -1;  // (on the black above the map)
      if (man && in(70, 190)) {
        turn(100, 128, 124, C_INK);
        const float wn = halo_text_width(gm_d56, s_dnum), wu = halo_text_width(gm_n26, s_dunit), xl = 252 - (wn + 8 + wu) / 2;
        txt(gm_d56, s_dnum, xl, 144, C_INK, 0, kbg);
        txt(gm_n26, s_dunit, xl + wn + 8, 144, C_INK, 0, kbg);
      }
      if (s_sign[0]) txt(gm_t22, s_sign, man ? 252 : CX, man ? 178 : 146, C_DIM, 1, kbg);
      break;
    }
    case LK_WIDE:  // a wide strip: the speed huge
      if (man) turn(72, 132, 82), txt(gm_n26, s_dist, 106, 144, C_INK, 0, pbg);
      txt(gm_c132, s_speed, 104, 292, C_INK, 1, pbg);
      txt(gm_t15, "km/h", 104, 318, C_DIM, 1, pbg);
      ico(gm_ic_home, 72, 362, 0.8f, C_HOME);
      txt(gm_n26, s_hdist, 92, 372, C_HOME, 0, pbg);
      break;
  }
  if (D.sign_w && sign_w && look != LK_TILT && in(D.sign_y - 19, D.sign_y + 19)) {  // the street's sign (Tilt: plain letters, above)
    if (theme) {  // (Roadster: a dark plate in a thin red outline, the street in red)
      halo_rrect(D.sign_x - sign_w / 2.0f, D.sign_y - 18, D.sign_x + sign_w / 2.0f, D.sign_y + 18, 3, C_ACCENT, A);
      halo_rrect(D.sign_x - sign_w / 2.0f + 1.5f, D.sign_y - 16.5f, D.sign_x + sign_w / 2.0f - 1.5f, D.sign_y + 16.5f, 1.5f, C_DARK, A);
    } else halo_rrect(D.sign_x - sign_w / 2.0f, D.sign_y - 18, D.sign_x + sign_w / 2.0f, D.sign_y + 18, 18, C_ACCENT, A);
    halo_text(gm_t22, s_sign, D.sign_x, D.sign_y - gm_t22.line / 2.0f, C_SIGN_INK, A, 1);
  }
}

static uint64_t pf_cyc[2][9];  // [core][turn, rows, dest+home, N, card, speed, street, -]
#define GM_PF(k) (c1 = GM_CC(), pf_cyc[core][k] += c1 - c0, c0 = c1)  // (measure: cycles per core — the turn, the rows, the HUD; gmap stat)
static void draw_band() {
  const int ya = hb.y, yb = hb.y + hb.rows - 1;
  const int core = xPortGetCoreID() & 1;
  uint32_t c0 = GM_CC();
  Ctx *was = C;
  C = &ctx_frame;
  if (look == LK_TILT) blit_tilt(ya, yb);
  else if (shown->S == GM_OVS) blit_ov(shown, ya, yb);
  else blit_big(shown, ya, yb);
  uint32_t c1 = GM_CC();
  pf_cyc[core][0] += c1 - c0;
  fade_done = true;
  for (int y = ya; y <= yb; y++) draw_row(y);
  fade_done = false;
  C = was;
  c0 = GM_CC(), pf_cyc[core][1] += c0 - c1;
  // The HUD: each part only in the bands it crosses (15 Dec 2026: called in every band — the text's measuring, the
  // card's corners — 2.1–2.5 ms a frame on each core, more than the frame was over its budget)
  const float A = gm_a;
  auto in = [&](float y0, float y1) { return y1 >= ya && y0 <= yb + 1; };
  if (rc_show)  // the racers: dots with a dark outline
    for (int i = 0; i < GM_RACERS; i++) {
      const Racer &r = rcr[i];
      // (the user: "a bit bigger — about my arrow's size")
      if (r.vis && in(r.sy - 15, r.sy + 15)) halo_circle(r.sx, r.sy, 14 * rc_k[i], C_RIM, A), halo_circle(r.sx, r.sy, 11 * rc_k[i], (theme ? C_RACER_T : C_RACER)[i], A);
    }
  if (dest_vis && in(dest_sy - 10, dest_sy + 10)) {
    if (theme) halo_rrect(dest_sx - 9, dest_sy - 9, dest_sx + 9, dest_sy + 9, 2, C_ROUTE, A), halo_rrect(dest_sx - 5, dest_sy - 5, dest_sx + 5, dest_sy + 5, 1, C_BG1, A);
    else halo_circle(dest_sx, dest_sy, 9 * (mk_k < 0.6f ? 0.6f : mk_k), C_ROUTE, A), halo_circle(dest_sx, dest_sy, 4 * (mk_k < 0.6f ? 0.6f : mk_k), C_BG1, A);
  }
  if (home_vis && in(home_sy - 20, home_sy + 20)) {
    if (look == LK_CLASSIC) {
      halo_circle(home_sx, home_sy, 17, C_DARK, 0.85f * A);
      // (0.997: the scaled path — the house at fractions of a pixel, with its disc; at 1 it snaps to whole pixels and shakes on the rim)
      halo_mask(gm_ic_home, home_sx - gm_ic_home.w * 0.4985f, home_sy - gm_ic_home.h * 0.4985f, C_ACCENT, A, 0.997f);
    } else {  // (a look: home is orange everywhere — the mark and its distance)
      if (theme) {  // (Roadster: a dark square in a red outline, the house white-hot)
        halo_rrect(home_sx - 19, home_sy - 19, home_sx + 19, home_sy + 19, 3, C_ACCENT, A);
        halo_rrect(home_sx - 17.5f, home_sy - 17.5f, home_sx + 17.5f, home_sy + 17.5f, 1.5f, C_DARK, A);
        halo_mask(gm_ic_home, home_sx - gm_ic_home.w * 0.4f, home_sy - gm_ic_home.h * 0.4f, C_HOME, A, 0.8f);
      } else {
        halo_circle(home_sx, home_sy, 19, 0x000000, A), halo_circle(home_sx, home_sy, 17, C_HOME, A);
        halo_mask(gm_ic_home, home_sx - gm_ic_home.w * 0.4f, home_sy - gm_ic_home.h * 0.4f, C_HOME_INK, A, 0.8f);
      }
    }
  }
  panel_band(ya, yb, A);
  GM_PF(2);
  if (LK[look].north) {  // N on the rim
    const float a = v_rot - PI_F / 2, r = CX - 22, ny = CY + sinf(a) * r - gm_n17.line / 2.0f;
    if (in(ny - 2, ny + gm_n17.line + 2)) halo_text(gm_n17, "N", CX + cosf(a) * r, ny, C_ACCENT, A, 1);
  }
  GM_PF(3);
  if (LK[look].card && v_man >= 0 && in(44, 106)) {  // the turn card
    if (kd_keep) card_band(ya, yb);
    else {
      halo_rrect(CX - 92, 44, CX + 92, 106, theme ? 3 : 14, C_ACCENT, (theme ? 1.0f : 0.55f) * A);
      halo_rrect(CX - 90.5f, 45.5f, CX + 90.5f, 104.5f, theme ? 1.5f : 12.5f, C_DARK, 0.92f * A);
    }
    GM_PF(4);
    const HaloMask *ic = turn_icon(rt.man[v_man]);
    const float ik = ic == &gm_ic_home ? 1 : 2.0f / 3;  // (the arrows are stored larger, for the bicycle looks)
    halo_mask(*ic, CX - 58 - ic->w * ik / 2, 75 - ic->h * ik / 2, C_ROUTE, A, ik);
    GM_PF(7);
    halo_text(gm_n26, s_dist, CX - 30, 75 - gm_n26.line / 2.0f, C_INK, A);
  }
  GM_PF(8);
  if (look != LK_CLASSIC) {
    hud_look(ya, yb, A);
    GM_PF(5);
    return;
  }
  // speed and street
  if (in(392 - gm_n58.ascent - 2, 392 + gm_n58.line)) {
    halo_text(gm_n58, s_speed, CX + 8, 392 - gm_n58.ascent, C_INK, A, 2);
    halo_text(gm_t15, "km/h", CX + 16, 392 - gm_t15.ascent, C_DIM, A);
  }
  GM_PF(5);
  if (in(418 - gm_t15.ascent - 2, 418 + gm_t15.line)) halo_text(gm_t15, s_street, CX, 418 - gm_t15.ascent, C_DIM, A, 1);
  GM_PF(6);
}

static void command(const char *a) {
  char w[12] = {};
  float v = 0;
  sscanf(a, "%11s %f", w, &v);
  if (!strcmp(w, "zoom")) opt_zoom = constrain(v, 0.3f, 3.0f);
  else if (!strcmp(w, "look")) {  // gmap look <0..6 | name>: as a gallery card does
    char nm[12] = {};
    sscanf(a, "%*s %11s", nm);
    int n = (int)v;
    for (int i = 0; i < LK_N; i++)
      if (!strcmp(nm, LK_NAME[i])) n = i;
    set_nfs(n == LK_NFS, true);  // (a look picked: the classic mode with it)
    if (n != LK_NFS) set_look(n, true);
    LOG("gmap look: %d %s\n", look, LK_NAME[look]);
  }
  else if (!strcmp(w, "nfs")) {  // gmap nfs [0 | 1]: the mode, as the shade's button (none — the other one)
    int on = -1;
    sscanf(a, "%*s %d", &on);
    set_nfs(on < 0 ? !nfs : on != 0, true);
    LOG("gmap nfs: %d (look %s)\n", nfs, LK_NAME[look]);
  }
  else if (!strcmp(w, "roam")) {  // gmap roam [0 | 1]: the free ride, as the shade's button (none — the other one)
    int on = -1;
    sscanf(a, "%*s %d", &on);
    rq_roam = on < 0 ? !roam : on != 0;
    LOG("gmap roam: %d\n", rq_roam);
  }
  else if (!strcmp(w, "rc")) {  // (debug) the racers: each one's speed, its turn's, whom it follows
    for (int i = 0; i < GM_RACERS && ready; i++) {
      const Racer &r = rcr[i];
      LOG("gmap rc %d: %s%s, %.0f km/h (cruise %.0f x %.2f), turn at %.0f km/h in %.0f m, follows %d\n", i, r.on ? "on" : "off",
          r.vis ? " seen" : "", r.v * 3.6f, r.cruise * 3.6f, r.mood, r.vcorn > 90 ? 0.0f : r.vcorn * 3.6f, elen[r.e] - r.t, r.lead);
    }
  }
  else if (!strcmp(w, "theme")) {  // gmap theme [0 | 1]: Neon Blue / Roadster, as the shade's button
    int on = -1;
    sscanf(a, "%*s %d", &on);
    set_theme(on < 0 ? !theme_want : on, true);
    LOG("gmap theme: %d\n", theme_want);
  }
  else if (!strcmp(w, "mark")) {  // gmap mark [0 | 1]: home's mark on the map, as the shade's button
    int on = -1;
    sscanf(a, "%*s %d", &on);
    set_home_mark(on < 0 ? !home_on : on != 0, true);
    LOG("gmap mark: %d, at %.1f %.1f\n", home_on, home_sx, home_sy);
  }
  else if (!strcmp(w, "racers")) {  // gmap racers [0 | 1]: the dots, as the shade's button
    int on = -1;
    sscanf(a, "%*s %d", &on);
    set_racers(on < 0 ? !rc_on : on != 0, true);
    LOG("gmap racers: %d\n", rc_on);
  }
  else if (!strcmp(w, "speed")) opt_speed = constrain(v, 0.0f, 10.0f);
  else if (!strcmp(w, "pause")) opt_pause = true;
  else if (!strcmp(w, "go")) opt_pause = false;
  else if (!strcmp(w, "home")) {  // home, as the phone's Home does
    portENTER_CRITICAL(&nav_mux);
    nav_in.dflags = 3, nav_in.did++, nav_in.dest_seq++;
    portEXIT_CRITICAL(&nav_mux);
  } else if (!strcmp(w, "first")) {  // (debug) the first picture again, as after a start
    cv_ok = false;
  } else if (!strcmp(w, "check")) {  // (debug) the front picture drawn again by the job, row by row: which cells differed
#ifndef __EMSCRIPTEN__
    chk_req = true, job_go();
#endif
  } else if (!strcmp(w, "demo")) {  // the random trips from home, as before
    rq_demo = true;
  }
  else if (!strcmp(w, "car")) opt_view = 0;
  else if (!strcmp(w, "gps")) opt_view = 1;
  else if (!strcmp(w, "raw")) opt_view = 2;
  else if (!strcmp(w, "to") || !strcmp(w, "at") || !strcmp(w, "stop")) {  // the phone's messages by hand (navlink.h)
    double la = 0, lo = 0;
    int f = 0;
    sscanf(a, "%*s %lf %lf %d", &la, &lo, &f);
    portENTER_CRITICAL(&nav_mux);
    if (w[0] == 't') nav_in.dlat = la, nav_in.dlon = lo, nav_in.dflags = f, nav_in.did++, nav_in.dest_seq++;
    else if (w[0] == 'a') nav_in.lat = la, nav_in.lon = lo, nav_in.acc = 5, nav_in.spd = -1, nav_in.crs = -1, nav_in.pos_seq++;
    else nav_in.stop = true;
    portEXIT_CRITICAL(&nav_mux);
  }
  else if (!strcmp(w, "kskip")) opt_kskip = v != 0;
  else if (!strcmp(w, "noroute")) opt_noroute = v != 0;
  else if (!strcmp(w, "pace")) opt_pace = v != 0;
  else if (!strcmp(w, "tb")) {
#ifndef __EMSCRIPTEN__
    if (ready && cv_ok) turn_bench();
#endif
  }
  else {
    LOG("gmap: %s; look %d %s; route %.0f m, at %.0f, %.1f km/h, %.2f m/s², zoom %.2f, speed %.0f; psram free %u KB, internal %u KB\n",
        ready ? "on" : failed ? "NO MEMORY" : "off", look, LK_NAME[look], rt.len, sim_s, sim_v * 3.6f, sim_a, opt_zoom, opt_speed,
        (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
    LOG("gmap nav: %s, state %u, place %u; fix %s (%.0f, %.0f m, %.1f m/s), along %.0f of %.0f m\n",
        nv_mode == NV_LIVE ? "live" : nv_mode == NV_DRIVE ? "drive" : "demo", nv_out_state(), nv_did,
        nv_fix ? "on the map" : "none", nv_fx, nv_fy, nv_fv, nv_mode == NV_LIVE ? gps.s_disp : sim_s, rt.len);
    LOG("gmap pictures: %u drawn, last %u ms, max %u ms; the overview shown %u frames of %u; scaled %u; rings %d%d%d\n", (unsigned)st_pics,
        (unsigned)st_last, (unsigned)st_max, (unsigned)st_ovf, (unsigned)st_frames, (unsigned)st_soft, rg_ok[0], rg_ok[1], rg_ok[2]);
    if (look == LK_TILT)
      LOG("gmap tilt rows: overview %u, rings %u %u %u, none %u\n", (unsigned)tl_rows[0], (unsigned)tl_rows[1], (unsigned)tl_rows[2],
          (unsigned)tl_rows[3], (unsigned)tl_rows[4]), memset(tl_rows, 0, sizeof tl_rows);
    if (look == LK_TILT)
      for (int i = 0; i < tl_nsrc; i++)
        LOG("gmap tilt src %d: id %d z %.2f, V %d..%d x %d..%d; camera z %.2f, need at rows 240/300/372/440: %.2f %.2f %.2f %.2f\n", i, tl_src[i].id,
            tl_src[i].z, tl_src[i].u0, tl_src[i].u1, tl_src[i].v0, tl_src[i].v1, ctx_frame.v_z, ctx_frame.v_z * tl_need[240],
            ctx_frame.v_z * tl_need[300], ctx_frame.v_z * tl_need[372], ctx_frame.v_z * tl_need[440]);
    for (int t = 0; t < 2; t++)
      for (int g = 0; g < 3; g++)
        LOG("gmap frames %s, angle %s: job off %u (missed %u), job on %u (missed %u)\n", t ? "turning" : "straight",
            g == 0 ? "0-7" : g == 1 ? "7-23" : "23-45", (unsigned)ms_n[t][g][0], (unsigned)ms_miss[t][g][0],
            (unsigned)ms_n[t][g][1], (unsigned)ms_miss[t][g][1]);
    memset(ms_n, 0, sizeof ms_n), memset(ms_miss, 0, sizeof ms_miss);
    {
      const float f = st_frames ? 240.0f * st_frames : 1;  // (cycles → µs a frame)
      for (int c = 1; c >= 0; c--)
        LOG("gmap band µs a frame, core %d: turn %.0f, rows %.0f, marks %.0f, N %.0f, plate %.0f, icon %.0f, dist (after icon) %.0f, speed %.0f, street %.0f\n", c,
            pf_cyc[c][0] / f, pf_cyc[c][1] / f, pf_cyc[c][2] / f, pf_cyc[c][3] / f, pf_cyc[c][4] / f, pf_cyc[c][7] / f, pf_cyc[c][8] / f, pf_cyc[c][5] / f, pf_cyc[c][6] / f);
      memset(pf_cyc, 0, sizeof pf_cyc);
      LOG("gmap layout µs a frame: drive %.0f, camera+pictures %.0f, capsules %.0f; %.0f capsules a frame, %u frames with them in PSRAM\n",
          fr_cyc[0] / f, fr_cyc[1] / f, fr_cyc[2] / f, fr_caps * 240.0f / f, (unsigned)fr_ps);
      memset(fr_cyc, 0, sizeof fr_cyc), fr_caps = fr_ps = 0;
      LOG("gmap job ms (in %.1f s): static %.0f, finish %.0f, areas %.0f, roads %.0f, smoothing %.0f; drawn %u Kpx, ring strips %u; V %d..%d × %d..%d, T %d × %d\n",
          st_frames / 59.0f, jb_cyc[0] / 240000.0f, jb_cyc[1] / 240000.0f, jb_cyc[2] / 240000.0f, jb_cyc[3] / 240000.0f,
          jb_cyc[4] / 240000.0f, (unsigned)(jb_rpx / 1000), (unsigned)jb_strips, front->vu0, front->vu1, front->vv0,
          front->vv1, front->tu0, front->tv0);
      memset(jb_cyc, 0, sizeof jb_cyc), jb_rpx = jb_strips = 0;
    }
    st_max = st_ovf = st_frames = st_soft = 0;
  }
}

}  // namespace gm

#undef GM_HOT
#undef GM_SPR
#undef GM_BLIT_BODY

// ---------- the layer ----------
static const float GM_ZOOMS[3] = {0.6f, 1, 1.6f};
static void gm_layer_free(FaceRun &R) {
  if (!R.gm) return;
  R.gm = false;
  if (--gm::users <= 0) gm::users = 0, gm::failed = false, gm::release();  // (no memory once — tried again the next time)
}
static void gm_layer_build(const FaceScreen &S, int i) {
  FaceRun &R = S.run[i];
  if (R.gm) return;
  R.gm = true, gm::users++;
  if (gm::ready || gm::failed) return;
  gm::ready = gm::init();
  if (!gm::ready) gm::failed = true, gm::release(), LOG("gmap: no memory for the map\n");
  gm::set_p2 = gm::set_p3 = -1;
}
// A gallery card picks the look (face.h gallery_tick: a card with p2 10 + look — studio.py "maplook")
static void gm_pick_look(int n) {
  if (gm::ready) gm::set_nfs(false, true), gm::set_look(n, true);  // (a look picked: the classic mode with it)
}
// The shade's two buttons, Classic and NFS (shade_watch.h SI_MAPC, SI_NFS): the mode — the one that is on is lit
static bool gm_nfs_is_on() { return gm::nfs; }
static void gm_nfs_set(bool on) {
  if (gm::ready) gm::set_nfs(on, true);
}
// The shade's button Racers (SI_RACERS): the other drivers' dots on / off
static bool gm_racers_is_on() { return gm::rc_on; }
static void gm_racers_toggle() {
  if (gm::ready) gm::set_racers(!gm::rc_on, true);
}
// The shade's button Home (SI_MAPHOME): home's mark on the map on / off
static bool gm_homemark_is_on() { return gm::home_on; }
static void gm_homemark_toggle() {
  if (gm::ready) gm::set_home_mark(!gm::home_on, true);
}
// The shade's button Roadster (SI_MAPTH): the red theme on / off
static bool gm_theme_is_on() { return gm::theme_want != 0; }
static void gm_theme_toggle() {
  if (gm::ready) gm::set_theme(!gm::theme_want, true);
}
// The shade's button Free (SI_ROAM): the free ride on / off
static bool gm_roam_is_on() { return gm::roam; }
static void gm_roam_toggle() {
  if (gm::ready) gm::set_roam(!gm::roam, true);
}
static void gm_layout(const FaceScreen &S, int i, float a, const HaloView &v) {
  const FaceLayer &L = S.layers[i];
  FaceRun &R = S.run[i];
  gm::gm_a = a * v.a, gm::gm_vs = v.s, gm::gm_vy = v.y;
#ifndef __EMSCRIPTEN__
  gm::nav_seen_ms = millis();  // (shown: the phone's link stands — navlink.h; millis, not halo_ms — the frames' own clock)
#endif
  if (!gm::ready || gm::gm_a <= 0) {
    R.box[0] = R.box[1] = 0, R.box[2] = R.box[3] = -1;
    return;
  }
  R.box[0] = R.box[1] = 0, R.box[2] = HALO_W, R.box[3] = HALO_H, R.ax = CX, R.ay = CY;
  const int p2 = (int)L.p2, p3 = (int)L.p3 % 10, pl = (int)L.p3 / 10;  // (the panel's numbers: only a change acts — a tap's zoom stays)
  if (p2 != gm::set_p2) gm::set_p2 = p2, gm::opt_zoom = GM_ZOOMS[p2 < 0 ? 0 : p2 > 2 ? 2 : p2];
  if (p3 != gm::set_p3) gm::set_p3 = p3, gm::opt_speed = p3 > 1 ? p3 : 1;
  if (pl != gm::look_proj) gm::look_from_project(pl);  // (p3's tens: the project's look)
  if (halo_finger.tap && !halo_finger.owner && gm::gm_a >= 1)  // a tap: the next zoom
    gm::opt_zoom = gm::opt_zoom < 0.8f ? 1 : gm::opt_zoom < 1.3f ? 1.6f : 0.6f;
  const uint32_t now = halo_ms();
  float dt = gm::last_ms ? (now - gm::last_ms) / 1000.0f : 0;
  dt = dt < 0 ? 0 : dt > 0.05f ? 0.05f : dt;
  if (gm::last_ms != now) gm::last_ms = now, gm::frame(dt);  // (once a frame, however many screens lay it out)
  gm::card_prep(gm::gm_a);
  gm::kd_skip = gm::LK[gm::look].card && gm::opt_kskip && gm::kd_keep && gm::v_man >= 0 && gm::kd_a >= 0.999f && gm::shown != &gm::pic_ov;
  halo_damage_all();
}
static void gm_draw(const FaceScreen &S, int i) {
  if (!S.run[i].gm || !gm::ready || gm::gm_a <= 0 || !gm::cv_ok) return;
  gm::draw_band();
}
