// Race3D — a sunset ring road for the Soft3D renderer (lib/Soft3D): the track, the cars and their driving, all by code.
// The same file runs on the board and on a Mac (mac/preview.cpp).
//
// The road is a closed line of points 6 m apart. A frame takes the pieces ahead of the camera: asphalt, kerbs, grass and
// hills, rails, trees. The light level of a pixel is the haze: 62 — its own colour, 0 — the colour of the sky at the horizon.
#pragma once

// ---------- Colours ----------
enum { R_ASPHALT, R_GRASS, R_HILL, R_LEAF, R_TRUNK, R_WHITE, R_RED, R_BLUE, R_YELLOW, R_GREY, R_BLACK, R_ORANGE, R_TEAL, R_PURPLE, R_GLASS, R_LIGHTS };
static const float HAZE[3] = {250, 164, 116};
#ifndef TV_COLD  // tables read a little a frame; a sketch short of internal memory keeps them elsewhere (PopkaWatch's race3d.h)
#define TV_COLD(T, name, n) static T name[n]
#define TV_COLD2(T, name, n, m) static T name[n][m]
#endif
TV_COLD(uint16_t, sky_row, 2 * TH);  // the colour a given number of rows above the horizon (index 0 — the horizon)
static uint16_t hill_col[2];
TV_COLD2(uint8_t, ridge, 2, 512);    // two chains of mountains around: heights in pixels

static void make_colors() {
  static const uint8_t base[16][3] = {{104, 98, 108}, {112, 134, 52}, {126, 112, 58}, {58, 98, 50}, {110, 72, 48}, {250, 244, 236}, {226, 40, 40}, {40, 92, 220},
                                      {252, 200, 40}, {164, 160, 168}, {40, 38, 46}, {250, 120, 30}, {30, 176, 170}, {140, 60, 190}, {60, 70, 100}, {255, 60, 40}};
  cmap = (uint16_t *)TV_ALLOC_FAST(64 * 256 * 2);
  for (int L = 0; L < 64; L++)
    for (int i = 0; i < 256; i++) {
      const float k = L > 60 ? 1 : L / 60.0f, m = (i >> 4) == R_LIGHTS ? 0.55f + 0.6f * (i & 15) / 15 : 0.20f + 0.92f * (i & 15) / 15;
      const uint8_t *b = base[i >> 4];
      const float warm[3] = {1.06f, 0.98f, 0.90f};
      float c[3];
      for (int j = 0; j < 3; j++) c[j] = b[j] * m * warm[j] * k + HAZE[j] * (1 - k);
      cmap[L << 8 | i] = to565(c[0], c[1], c[2]);
    }
  for (int i = 0; i < 2 * TH; i++) {  // the evening sky
    static const float key[5][4] = {{0, 250, 164, 116}, {26, 255, 178, 108}, {62, 238, 128, 120}, {110, 142, 92, 150}, {190, 52, 58, 126}};
    int a = 0;
    while (a < 3 && i > key[a + 1][0]) a++;
    const float f = fmin2(1, (i - key[a][0]) / (key[a + 1][0] - key[a][0]));
    sky_row[i] = to565(key[a][1] + (key[a + 1][1] - key[a][1]) * f, key[a][2] + (key[a + 1][2] - key[a][2]) * f, key[a][3] + (key[a + 1][3] - key[a][3]) * f);
  }
  hill_col[0] = to565(206, 124, 122), hill_col[1] = to565(164, 100, 110);
  for (int i = 0; i < 512; i++) {
    const float a = 6.28318f * i / 512;
    ridge[0][i] = (uint8_t)fmax2(2, 21 + 9 * sinf(a * 5) + 6 * sinf(a * 11 + 1) + 4 * sinf(a * 23 + 2) + 2 * sinf(a * 47));
    ridge[1][i] = (uint8_t)fmax2(1, 11 + 6 * sinf(a * 7 + 2) + 3 * sinf(a * 17 + 1) + 2 * sinf(a * 39));
  }
}

// ---------- Textures ----------
enum { T_ROAD, T_START, T_KERB, T_GRASS, T_GRASS2, T_HILL, T_RAIL, T_TREE, T_BUSH, T_PALM, T_SWATCH, T_SHADOW, T_SIGN, T_ARROW, T_SMOKE, T_N };
static uint8_t *tex[T_N], *mip[T_N];

static void letters(uint8_t *t, int x, int y, const char *s, uint8_t c, int kx, int ky) {
  for (; *s; s++, x += 6 * kx) {
    const int g = glyph_of(*s);
    if (g < 0) continue;
    for (int i = 0; i < 5 * kx; i++)
      for (int j = 0; j < 7 * ky; j++)
        if ((font5[g][i / kx] >> (j / ky) & 1) && x + i < 64 && y + j < 64) t[(y + j) * 64 + x + i] = c;
  }
}

static void make_textures() {
  for (int i = 0; i < T_N; i++) tex[i] = (uint8_t *)TV_ALLOC_FAST(4096), mip[i] = (uint8_t *)TV_ALLOC_FAST(1024);
  for (int y = 0; y < 64; y++)
    for (int x = 0; x < 64; x++) {
      const int i = y * 64 + x, e = x < 32 ? x : 63 - x;
      const float n = noise(x, y, 8, 1), n2 = noise(x, y, 2, 2);
      {  // asphalt across the whole road: edge lines, a dashed middle, darker where the wheels go
        float s = 8 + (n2 - 0.5f) * 3 + (n - 0.5f) * 2;
        const int lane = abs((x & 31) - 16);
        if (lane > 4 && lane < 9) s -= 1.6f;
        uint8_t c = PX(R_ASPHALT, sh(s));
        if (e == 2 || e == 3) c = PX(R_WHITE, 12);
        if ((x == 31 || x == 32) && y < 34) c = PX(R_WHITE, 13);
        tex[T_ROAD][i] = c;
        tex[T_START][i] = y < 24 ? ((x >> 2 ^ y >> 2) & 1 ? PX(R_WHITE, 14) : PX(R_BLACK, 6)) : c;
      }
      tex[T_KERB][i] = (y >> 4 & 1) ? PX(R_WHITE, sh(13 + n2 * 2)) : PX(R_RED, sh(11 + n2 * 3));
      tex[T_GRASS][i] = PX(R_GRASS, sh(8 + n * 3 + (n2 - 0.5f) * 5));
      tex[T_GRASS2][i] = PX(R_GRASS, sh(10 + n * 3 + (n2 - 0.5f) * 5));
      tex[T_HILL][i] = n > 0.62f ? PX(R_LEAF, sh(6 + n2 * 5)) : PX(R_HILL, sh(7 + n * 5 + (n2 - 0.5f) * 4));
      tex[T_RAIL][i] = y < 6 || y > 40 ? ((x & 31) < 4 && y > 5 ? PX(R_GREY, 5) : 0) : PX(R_GREY, y < 10 ? 15 : (y > 20 && y < 26) ? 7 : 12);
      {  // a pine: tiers
        const int tier = y < 52 ? y % 15 : 0, w = y < 52 ? 3 + y * 20 / 52 * 6 / 10 + tier * 9 / 10 : 0;
        const int d = abs(x - 32);
        const bool in = y < 54 && d < w + (int)(n2 * 5) - 2;
        tex[T_TREE][i] = in ? PX(R_LEAF, sh(5 + (x > 32 ? 5 : 0) + n2 * 5 - (tier > 11 ? 2 : 0))) : y >= 52 && d < 3 ? PX(R_TRUNK, x > 32 ? 9 : 5) : 0;
      }
      {  // a bush
        const float dx = (x - 31.5f) / 30, dy = (y - 40) / 26.0f, r = dx * dx + dy * dy;
        tex[T_BUSH][i] = r < 0.72f + n * 0.4f && y < 62 ? PX(R_LEAF, sh(5 + (31 - y / 2) * 0.12f + (x > 36 ? 3 : 0) + n2 * 5)) : 0;
        tex[T_SHADOW][i] = fabsf(x - 31.5f) < 27 && fabsf(y - 31.5f) < 29 && (fabsf(x - 31.5f) + fabsf(y - 31.5f) < 50) ? 1 : 0;
        const float q = (x - 31.5f) * (x - 31.5f) + (y - 31.5f) * (y - 31.5f);
        tex[T_SMOKE][i] = q < 900 * (0.5f + n * 0.7f) && ((x + y) & 1) ? PX(R_WHITE, sh(9 + n2 * 4)) : 0;
      }
      tex[T_PALM][i] = 0;
      tex[T_SWATCH][i] = (uint8_t)((y >> 2) << 4 | x >> 2);  // every colour as a 4 x 4 square: flat paint for the cars
      tex[T_SIGN][i] = y < 3 || y > 60 || x < 1 || x > 62 ? PX(R_WHITE, 14) : PX(R_BLUE, 8);
      {  // a bend ahead: chevrons
        const int k = (x + abs((y & 63) - 32) / 2) & 31;
        tex[T_ARROW][i] = y < 3 || y > 60 ? PX(R_WHITE, 14) : k < 13 ? PX(R_WHITE, 14) : PX(R_RED, 11);
      }
    }
  {  // a palm: a leaning trunk and leaves
    uint8_t *t = tex[T_PALM];
    for (int y = 18; y < 64; y++) {
      const int c = 32 + (int)(5 * sinf((y - 18) * 0.045f));
      for (int k = -1; k <= 1; k++) t[y * 64 + c + k] = PX(R_TRUNK, (y & 3) == 0 ? 5 : k > 0 ? 13 : 9);
    }
    for (int leaf = 0; leaf < 9; leaf++) {
      const float a = -0.35f + leaf * 0.48f;
      for (float q = 0; q < 1; q += 0.02f) {
        const float x = 32 + cosf(a) * q * 28, y = 18 - sinf(a) * q * 15 + q * q * 17;
        const int w = 1 + (int)(4 * (1 - q) * fmin2(1, q * 5));
        for (int k = -1; k <= w; k++)
          if (x >= 0 && x < 64 && y + k >= 0 && y + k < 64) t[(int)(y + k) * 64 + (int)x] = PX(R_LEAF, k < 1 ? 13 : 7);
      }
    }
  }
  letters(tex[T_SIGN], 3, 9, "POPKA", PX(R_YELLOW, 15), 2, 3);
  letters(tex[T_SIGN], 9, 38, "RACE", PX(R_WHITE, 15), 2, 2);
  for (int i = 0; i < T_N; i++) make_mip(tex[i], mip[i]);
}

// ---------- The road ----------
#define STEP 6.0f
#define ROAD 5.5f   // half the asphalt
#define KERB 0.8f
#define RAIL 9.5f   // where the rails stand
#define MAX_N 480
struct Node { V3 p; float yaw, bend, rx, rz, in[2]; uint8_t rail, thing[2]; };  // bend: 1/m, + to the right; rx, rz: to the right; in: how far the ground goes (left, right)
static Node *node;
static int n_node;
static float lap_len;

static float wrap_pi(float a) {
  while (a > 3.14159f) a -= 6.28318f;
  while (a < -3.14159f) a += 6.28318f;
  return a;
}
static inline int wrap_n(int i) { i %= n_node; return i < 0 ? i + n_node : i; }

static void make_track() {
  static const float P[][2] = {{0, 0}, {0, 150}, {22, 270}, {110, 345}, {225, 330}, {290, 250}, {270, 150}, {300, 60}, {400, 10}, {440, -90}, {395, -190},
                               {290, -225}, {205, -165}, {130, -120}, {60, -165}, {10, -130}};
  const int n = sizeof P / sizeof *P;
  node = (Node *)TV_ALLOC(MAX_N * sizeof(Node));
  auto at = [&](float t, float &x, float &z) {  // a smooth closed curve through the points
    const int i = (int)t % n;
    const float f = t - (int)t, f2 = f * f, f3 = f2 * f;
    const float *a = P[(i + n - 1) % n], *b = P[i], *c = P[(i + 1) % n], *d = P[(i + 2) % n];
    const float w0 = -0.5f * f3 + f2 - 0.5f * f, w1 = 1.5f * f3 - 2.5f * f2 + 1, w2 = -1.5f * f3 + 2 * f2 + 0.5f * f, w3 = 0.5f * f3 - 0.5f * f2;
    x = a[0] * w0 + b[0] * w1 + c[0] * w2 + d[0] * w3, z = a[1] * w0 + b[1] * w1 + c[1] * w2 + d[1] * w3;
  };
  float len = 0, x0, z0, x, z;
  at(0, x0, z0);
  const int fine = n * 200;
  for (int i = 1; i <= fine; i++) at(i * n / (float)fine, x, z), len += sqrtf((x - x0) * (x - x0) + (z - z0) * (z - z0)), x0 = x, z0 = z;
  n_node = (int)(len / STEP);
  if (n_node > MAX_N) n_node = MAX_N;
  const float step = len / n_node;
  lap_len = n_node * STEP;
  at(0, x0, z0);
  float run = 0;
  int k = 0;
  for (int i = 0; i <= fine && k < n_node; i++) {
    at(i * n / (float)fine, x, z);
    run += sqrtf((x - x0) * (x - x0) + (z - z0) * (z - z0)), x0 = x, z0 = z;
    if (run >= k * step - 0.0001f) node[k++].p = v3(x, 0, z);
  }
  n_node = k, lap_len = n_node * STEP;
  for (int i = 0; i < n_node; i++) {
    const float a = 6.28318f * i / n_node;
    node[i].p.y = 7 * sinf(a * 2 + 0.6f) + 3.6f * sinf(a * 5) + 1.5f * sinf(a * 9 + 2);
    const V3 d = node[wrap_n(i + 1)].p - node[wrap_n(i - 1)].p;
    node[i].yaw = atan2f(d.x, d.z);
  }
  for (int i = 0; i < n_node; i++) {
    Node &q = node[i];
    q.rx = cosf(q.yaw), q.rz = -sinf(q.yaw);
    float b = 0;
    for (int j = -2; j <= 2; j++) b += wrap_pi(node[wrap_n(i + j + 1)].yaw - node[wrap_n(i + j - 1)].yaw) / (2 * STEP);
    q.bend = b / 5;
  }
  tv_seed = 777;
  for (int i = 0; i < n_node; i++) {
    Node &q = node[i];
    float most = 0, least = 0;
    for (int j = -3; j <= 3; j++) most = fmax2(most, node[wrap_n(i + j)].bend), least = fmin2(least, node[wrap_n(i + j)].bend);
    // The ground inside a bend stops before its centre: further it would fold over itself
    q.in[1] = most > 1e-4f ? fmin2(80, 0.8f / most) : 80, q.in[0] = least < -1e-4f ? fmin2(80, -0.8f / least) : 80;
    q.rail = fabsf(q.bend) > 0.006f || (i / 24) % 3 == 0;
    for (int s = 0; s < 2; s++) {
      const uint32_t r = rnd() >> 9;
      q.thing[s] = r % 10 < 6 ? 1 + ((i / 40) % 3 == 1 ? 2 : r % 7 == 0 ? 1 : 0) : r % 10 == 6 ? 2 : 0;  // 1 pine, 2 bush, 3 palm
    }
    if (i % 37 == 20) q.thing[i & 1] = 4;                                                        // a board
    if (fabsf(node[wrap_n(i + 3)].bend) > 0.012f && i % 3 == 0) q.thing[q.bend > 0 ? 0 : 1] = 5;  // chevrons outside a bend
  }
}

// The height of the ground d metres from the middle
static float ground(int i, float d) {
  const float a = fabsf(d) - 14;
  if (a <= 0) return 0;
  return fmin2(a * 0.24f, 9) * (0.75f + 0.45f * sinf(i * 0.33f + (d > 0 ? 2 : 0)) + 0.2f * sinf(i * 0.9f));
}

struct Spot { V3 p; float yaw; };
static Spot spot(float s, float d) {  // a place on the road: s along, d to the right
  const float k = s / STEP;
  const int i = wrap_n((int)floorf(k)), j = wrap_n(i + 1);
  const float f = k - floorf(k);
  const Node &a = node[i], &b = node[j];
  Spot o;
  o.yaw = a.yaw + wrap_pi(b.yaw - a.yaw) * f;
  o.p = a.p + (b.p - a.p) * f + v3((a.rx + (b.rx - a.rx) * f) * d, 0, (a.rz + (b.rz - a.rz) * f) * d);
  return o;
}

// ---------- Cars ----------
struct Car {
  float s, d;            // along the road and to the right of its middle
  float v, yaw, slide;   // speed; the nose and the way it goes — both against the road's own direction
  float steer, wheel;    // how the front wheels stand, how far the wheels have rolled
  float want_d, pace;    // a rival: its line and its speed
  uint8_t paint, lap;
  // for the frame
  V3 at; float cy, sy, rise;
};
#define CARS 6
static Car car[CARS];  // 0 — the player
static float race_t, lap_t, last_lap, best_lap, shake, cam_yaw, skid;
static int place = CARS;
static float in_x, in_y;  // the stick
static bool autopilot;    // drives itself: for measuring

static void race_reset() {
  static const uint8_t paint[CARS] = {R_ORANGE, R_BLUE, R_YELLOW, R_TEAL, R_WHITE, R_PURPLE};
  for (int i = 0; i < CARS; i++) {
    car[i] = {};
    car[i].paint = paint[i], car[i].s = i ? 24 + i * 15 : 12, car[i].d = i & 1 ? -2.3f : 2.3f, car[i].want_d = car[i].d;
    car[i].v = i ? 26 : 22, car[i].pace = 41 + i * 2.6f;
  }
  race_t = lap_t = last_lap = best_lap = 0;
  cam_yaw = node[2].yaw;
}

static float gap_to(float a, float b) {  // from a to b along the ring, -half..half
  float g = b - a;
  while (g > lap_len / 2) g -= lap_len;
  while (g < -lap_len / 2) g += lap_len;
  return g;
}
static float bend_at(float s) { return node[wrap_n((int)(s / STEP))].bend; }

static void drive(Car &c, float dt) {
  if (autopilot) {
    const float ahead = bend_at(c.s + 14 + c.v * 0.35f);
    in_x = fmin2(fmax2(-c.yaw * 2.2f - c.d * 0.10f + ahead * 9, -1), 1);
    in_y = fabsf(ahead) * c.v * c.v > 19 ? -0.6f : 0;
  }
  const float bend = bend_at(c.s);
  const bool grass = fabsf(c.d) > ROAD + KERB;
  // The engine pulls by itself; the stick down brakes
  const float brake = in_y < -0.35f ? (-in_y - 0.35f) / 0.65f : 0;
  float a = 15.5f * (1 - c.v / 74);
  if (brake > 0) a = -30 * brake;
  if (grass && c.v > 20) a -= (c.v - 20) * 1.1f;
  a -= fabsf(c.steer) * c.v * 0.06f;
  c.v = fmax2(c.v + a * dt, 0);
  // Steering: sharp when slow, held by the tyres when fast. The road's own bend is half followed by itself
  c.steer += (in_x - c.steer) * fmin2(1, dt * 9);
  const float turn = c.steer * fmin2(1.5f, 25.0f / fmax2(c.v, 6)) * fmin2(1, c.v / 6);
  const float road_turn = bend * c.v;  // the road turns under the car
  c.yaw += (turn + road_turn * 0.55f - road_turn) * dt;
  if (fabsf(in_x) < 0.1f) c.yaw -= c.yaw * fmin2(1, dt * 1.6f);  // let go — it straightens out
  c.yaw = fmin2(fmax2(c.yaw, -1.0f), 1.0f);
  const float grip = grass ? 2.2f : brake > 0.3f ? 3.4f : 6.0f;
  c.slide += (c.yaw - c.slide) * fmin2(1, dt * grip);
  skid = fabsf(c.yaw - c.slide) * c.v;
  c.d += sinf(c.slide) * c.v * dt;
  c.s += cosf(c.slide) * c.v * dt / fmax2(0.5f, 1 - c.d * bend);
  const float lim = RAIL - 1.2f;
  if (fabsf(c.d) > lim) {  // the rail
    const float sd = c.d > 0 ? 1 : -1, hit = fmax2(0, sinf(c.slide) * sd) * c.v;
    c.d = lim * sd;
    if (hit > 2) shake = fmin2(1, hit / 12), c.v *= 1 - fmin2(0.35f, hit * 0.018f);
    if (c.slide * sd > 0) c.slide = -c.slide * 0.35f, c.yaw = c.yaw * -0.25f;
    c.v -= c.v * 0.35f * dt;
  }
}

static void rivals(float dt) {
  for (int i = 1; i < CARS; i++) {
    Car &c = car[i];
    const float lead = gap_to(car[0].s, c.s);
    float want = c.pace;
    const float b = fabsf(bend_at(c.s + c.v * 0.7f));
    want = fmin2(want, sqrtf(19 / fmax2(b, 0.002f)));
    want *= lead > 90 ? 0.80f : lead > 45 ? 0.93f : lead < -60 ? 1.18f : 1;  // they wait for you a little, and catch up
    if ((rnd() >> 9) % 500 == 0) c.want_d = ((int)(rnd() >> 9) % 3 - 1) * 2.9f;
    for (int j = 0; j < CARS; j++) {  // somebody ahead: around him
      if (j == i) continue;
      const float g = gap_to(c.s, car[j].s);
      if (g > 0 && g < 16 && fabsf(car[j].d - c.d) < 2.1f && c.v > car[j].v - 1) {
        c.want_d = car[j].d > 0 ? car[j].d - 3.2f : car[j].d + 3.2f;
        if (g < 7) want = fmin2(want, car[j].v);
      }
    }
    c.v += fmin2(fmax2(want - c.v, -22 * dt), 11 * dt);
    const float move = fmin2(fmax2((c.want_d - c.d) * 1.3f, -4), 4);
    c.d += move * dt, c.yaw += (move / fmax2(c.v, 8) - c.yaw) * fmin2(1, dt * 6), c.slide = c.yaw;
    c.s += c.v * dt;
    if (c.s >= lap_len) c.s -= lap_len, c.lap++;
  }
  for (int i = 0; i < CARS; i++)
    for (int j = i + 1; j < CARS; j++) {  // bodies do not go through each other
      Car &a = car[i], &b = car[j];
      const float g = gap_to(a.s, b.s), w = b.d - a.d;
      if (fabsf(g) > 4.3f || fabsf(w) > 1.95f) continue;
      if (4.3f - fabsf(g) < (1.95f - fabsf(w)) * 1.4f) {  // nose to tail: speeds are shared
        Car &back = g > 0 ? a : b, &front = g > 0 ? b : a;
        const float push = (4.3f - fabsf(g)) / 2, dv = back.v - front.v;
        back.s -= push, front.s += push;
        if (dv > 0) back.v -= dv * 0.75f, front.v += dv * 0.55f;
        if (!i && dv > 3) shake = fmin2(1, dv / 14);
      } else {
        const float push = (1.95f - fabsf(w)) / 2 * (w > 0 ? 1 : -1);
        a.d -= push, b.d += push;
        if (!i) a.v *= 0.996f, shake = fmax2(shake, 0.15f);
      }
    }
}

static Cam cam;
static float now_t;
static void pose(Car &c) {
  const Spot o = spot(c.s, c.d), n = spot(c.s + 2, c.d);
  const float y = o.yaw + c.yaw;
  c.at = o.p, c.cy = cosf(y), c.sy = sinf(y), c.rise = (n.p.y - o.p.y) / 2 * cosf(c.yaw);
}

static void race_begin(float dt) {
  now_t += dt, race_t += dt, lap_t += dt;
  Car &me = car[0];
  const float old = me.s;
  drive(me, dt);
  rivals(dt);
  if (me.s >= lap_len) {
    me.s -= lap_len;
    if (old > lap_len / 2 && me.lap++ >= 0) {
      last_lap = lap_t, lap_t = 0;
      if (best_lap == 0 || last_lap < best_lap) best_lap = last_lap;
    }
  }
  if (me.s < 0) me.s += lap_len;
  place = 1;
  for (int i = 1; i < CARS; i++) place += car[i].lap * lap_len + car[i].s > me.lap * lap_len + me.s;
  for (auto &c : car) pose(c), c.wheel += c.v * dt;
  // The camera hangs behind and turns a little later than the car
  const Spot o = spot(me.s, me.d);
  const float want = o.yaw + me.slide * 0.55f + me.yaw * 0.2f;
  cam_yaw += wrap_pi(want - cam_yaw) * fmin2(1, dt * 7);
  shake -= shake * fmin2(1, dt * 5);
  const float back = 5.4f + me.v * 0.018f, jolt = shake * 0.16f + (fabsf(me.d) > ROAD + KERB ? me.v * 0.0011f : 0);
  cam.yaw = cam_yaw;
  cam.p = v3(me.at.x - sinf(cam_yaw) * back, 0, me.at.z - cosf(cam_yaw) * back);
  const float under = spot(me.s - back, 0).p.y;
  cam.p.y = fmax2(under + 1.5f, me.at.y + 2.05f - me.rise * back * 0.7f) + jolt * sinf(now_t * 61);
  cam.pitch = -0.10f + 0.75f * me.rise + jolt * 0.10f * sinf(now_t * 47);
  look(cam);
}

// ---------- Drawing ----------
#ifndef FAR
#define FAR 40           // pieces ahead: 240 m
#endif
#define SIGHT (FAR * 6 - 4.0f)  // metres: the haze has taken everything
static float haze(float z) {  // the light level at a distance
  const float k = z * (1 / SIGHT);
  return k >= 1 ? 0.5f : 61.5f * (1 - k * k) + 0.5f;
}

static void TV_FAST put_quad(const V3 *w, const float (*uv)[2], int t, int kind) {  // four corners, already before the camera
  if (w[0].z < ZNEAR && w[1].z < ZNEAR && w[2].z < ZNEAR && w[3].z < ZNEAR) return;
  bool l = true, r = true, u = true, d = true;
  float zn = 1e9f;
  TV p[4];
  for (int k = 0; k < 4; k++) {
    const float m = fmax2(w[k].z, 0) * side + (w[k].z < 0 ? w[k].z * side : 0);
    l = l && -w[k].x > m, r = r && w[k].x > m, u = u && w[k].y > m, d = d && -w[k].y > m;
    zn = fmin2(zn, w[k].z);
    p[k] = {w[k].x, w[k].y, w[k].z, haze(w[k].z)};
  }
  if (l || r || u || d || zn > SIGHT) return;
  const bool small = zn > 26 && kind == K_SOLID;
  polygon(p, uv, 4, small ? mip[t] : tex[t], kind, kind == K_DARK ? 252 : zn < 0 ? 0 : zn > 249 ? 249 : (int)zn, small);
}

static void TV_FAST board(V3 foot, float w, float h, int t, int kind) {  // a flat picture that faces us
  const V3 c = view(foot);
  if (c.z < 1.2f || c.z > 225 || fabsf(c.x) - w > c.z * side) return;
  const V3 q[4] = {{c.x - w / 2, c.y + h, c.z}, {c.x + w / 2, c.y + h, c.z}, {c.x + w / 2, c.y, c.z}, {c.x - w / 2, c.y, c.z}};
  static const float uv[4][2] = {{0, 0}, {63.9f, 0}, {63.9f, 63.9f}, {0, 63.9f}};
  put_quad(q, uv, t, kind);
}

static int piece0;  // the first piece of the road to draw
static void TV_FAST draw_piece(int k) {
  const int i = wrap_n(piece0 + k), j = wrap_n(i + 1);
  const Node &a = node[i], &b = node[j];
  {  // out of sight as a whole?
    const V3 c = view((a.p + b.p) * 0.5f);
    if (c.z < -90) return;
  }
  static const float at[5] = {ROAD, ROAD + KERB, 14, 34, 80};
  V3 A[2][5], B[2][5];
  for (int s = 0; s < 2; s++)
    for (int m = 0; m < 5; m++) {
      const float sg = s ? 1 : -1, da = sg * fmin2(at[m], fmax2(a.in[s], ROAD + KERB)), db = sg * fmin2(at[m], fmax2(b.in[s], ROAD + KERB));
      A[s][m] = view(a.p + v3(a.rx * da, m < 2 ? 0 : ground(i, da) - 0.03f, a.rz * da));
      B[s][m] = view(b.p + v3(b.rx * db, m < 2 ? 0 : ground(j, db) - 0.03f, b.rz * db));
    }
  static const float road_uv[4][2] = {{0, 0}, {64, 0}, {64, 64}, {0, 64}};
  const V3 r[4] = {B[0][0], B[1][0], A[1][0], A[0][0]};
  put_quad(r, road_uv, i == 0 ? T_START : T_ROAD, K_SOLID);
  for (int s = 0; s < 2; s++) {
    const V3 kerb[4] = {B[s][0], B[s][1], A[s][1], A[s][0]};
    static const float kerb_uv[4][2] = {{0, 0}, {16, 0}, {16, 64}, {0, 64}};
    put_quad(kerb, kerb_uv, T_KERB, K_SOLID);
    for (int m = 1; m < 4; m++) {
      const V3 g[4] = {B[s][m], B[s][m + 1], A[s][m + 1], A[s][m]};
      const float w = m == 1 ? 64 : m == 2 ? 128 : 192;
      const float uv[4][2] = {{0, 0}, {w, 0}, {w, 48}, {0, 48}};
      put_quad(g, uv, m == 1 ? ((i >> 1) & 1 ? T_GRASS : T_GRASS2) : T_HILL, K_SOLID);
    }
    const float sg = s ? 1 : -1;
    if (a.rail) {
      const V3 e = a.p + v3(a.rx * RAIL * sg, 0, a.rz * RAIL * sg), f = b.p + v3(b.rx * RAIL * sg, 0, b.rz * RAIL * sg), up = v3(0, 0.85f, 0);
      const V3 q[4] = {view(e + up), view(f + up), view(f), view(e)};
      static const float uv[4][2] = {{0, 0}, {96, 0}, {96, 63.9f}, {0, 63.9f}};
      put_quad(q, uv, T_RAIL, K_KEYED);
    }
    if (a.thing[s] && k > 0) {
      const int t = a.thing[s];
      const uint32_t h = (uint32_t)(i * 2654435761u + s * 40503u) >> 16;
      float d = t >= 4 ? RAIL + 2.0f : RAIL + 3 + (h & 7) * 1.1f;
      if (d > a.in[s]) d = a.in[s];
      const V3 foot = a.p + v3(a.rx * d * sg, ground(i, d * sg) - 0.2f, a.rz * d * sg);
      const float z = 0.85f + (h >> 4 & 15) * 0.03f;
      if (t == 1) board(foot, 6 * z, 9.5f * z, T_TREE, K_KEYED);
      else if (t == 2) board(foot, 3.4f * z, 2.6f * z, T_BUSH, K_KEYED);
      else if (t == 3) board(foot, 8 * z, 9 * z, T_PALM, K_KEYED);
      else if (t == 4) board(foot + v3(0, 1.2f, 0), 6.4f, 3.4f, T_SIGN, K_SOLID);
      else board(foot + v3(0, 0.6f, 0), 3.2f, 1.7f, T_ARROW, K_SOLID);
    }
  }
}

// A car: sections of the body along it (z, half width, bottom, top), then the cabin, wheels, lights
static void TV_FAST draw_car(int n) {
  const Car &c = car[n];
  {
    const V3 m = view(c.at);
    if (m.z < -3 || m.z > 225 || fabsf(m.x) - 4 > fmax2(m.z, 0) * side + 2) return;
    if (m.z > 110) return board(c.at, 1.9f, 1.2f, T_SWATCH, K_SOLID);
  }
  const bool near_ = !n || view(c.at).z < 45;
  auto world = [&](V3 p) { return v3(c.at.x + p.x * c.cy + p.z * c.sy, c.at.y + p.y + p.z * c.rise, c.at.z - p.x * c.sy + p.z * c.cy); };
  const V3 eye_l = {(eye.p.x - c.at.x) * c.cy - (eye.p.z - c.at.z) * c.sy, eye.p.y - c.at.y, (eye.p.x - c.at.x) * c.sy + (eye.p.z - c.at.z) * c.cy};
  const V3 sun = {0.45f, 0.62f, 0.64f}, sl = {sun.x * c.cy - sun.z * c.sy, sun.y, sun.x * c.sy + sun.z * c.cy};
  // A flat plate in the car's own space; the side that looks away from the camera is not drawn
  auto plate = [&](V3 a, V3 b, V3 d, V3 e, int ramp, float bright, V3 out) {
    V3 nn = norm(cross(b - a, e - a));
    if (dot(nn, out) < 0) nn = nn * -1;
    if (dot(nn, eye_l - a) <= 0) return;
    const int s = ramp == R_LIGHTS ? (int)bright : sh(bright * (6.2f + 8.8f * fmax2(0, dot(nn, sl)) + 1.8f * nn.y));
    const float u = (s << 2) + 2, v = (ramp << 2) + 2, uv[4][2] = {{u, v}, {u, v}, {u, v}, {u, v}};
    const V3 q[4] = {view(world(a)), view(world(b)), view(world(d)), view(world(e))};
    put_quad(q, uv, T_SWATCH, K_SOLID);
  };
  static const float S[5][4] = {{-2.15f, 0.86f, 0.36f, 0.86f}, {-1.35f, 0.95f, 0.22f, 0.92f}, {0.1f, 0.93f, 0.20f, 0.82f}, {1.25f, 0.94f, 0.22f, 0.74f}, {2.15f, 0.78f, 0.28f, 0.52f}};
  const int P = c.paint;
  for (int i = 0; i < 4; i++) {
    const float *a = S[i], *b = S[i + 1];
    for (int s = -1; s <= 1; s += 2) plate(v3(a[1] * s, a[3], a[0]), v3(b[1] * s, b[3], b[0]), v3(b[1] * s, b[2], b[0]), v3(a[1] * s, a[2], a[0]), P, 0.92f, v3(s, 0, 0));
    plate(v3(-a[1], a[3], a[0]), v3(a[1], a[3], a[0]), v3(b[1], b[3], b[0]), v3(-b[1], b[3], b[0]), P, 1, v3(0, 1, 0));
  }
  const float rz = -2.15f, fz = 2.15f;
  plate(v3(-0.86f, 0.86f, rz), v3(0.86f, 0.86f, rz), v3(0.86f, 0.52f, rz), v3(-0.86f, 0.52f, rz), P, 0.9f, v3(0, 0, -1));
  plate(v3(-0.86f, 0.52f, rz), v3(0.86f, 0.52f, rz), v3(0.80f, 0.26f, rz), v3(-0.80f, 0.26f, rz), R_BLACK, 0.9f, v3(0, 0, -1));
  plate(v3(-0.78f, 0.52f, fz), v3(0.78f, 0.52f, fz), v3(0.78f, 0.28f, fz), v3(-0.78f, 0.28f, fz), R_BLACK, 1.1f, v3(0, 0, 1));
  // The cabin
  const float bz = -1.55f, tz = -0.75f, uz = 0.15f, wz = 0.95f, by = 0.86f, ty = 1.24f, bw = 0.80f, tw = 0.58f;
  plate(v3(-tw, ty, tz), v3(tw, ty, tz), v3(tw, ty, uz), v3(-tw, ty, uz), P, 1, v3(0, 1, 0));
  plate(v3(-tw, ty, tz), v3(tw, ty, tz), v3(bw, by, bz), v3(-bw, by, bz), R_GLASS, 0.8f, v3(0, 0.5f, -1));
  plate(v3(-tw, ty, uz), v3(tw, ty, uz), v3(bw, by - 0.1f, wz), v3(-bw, by - 0.1f, wz), R_GLASS, 1, v3(0, 0.5f, 1));
  for (int s = -1; s <= 1; s += 2) plate(v3(tw * s, ty, tz), v3(tw * s, ty, uz), v3(bw * s, by - 0.1f, wz), v3(bw * s, by, bz), R_GLASS, 0.7f, v3(s, 0, 0));
  // Lamps, the wing, exhausts
  const bool braking = !n && in_y < -0.35f;
  for (int s = -1; s <= 1; s += 2) plate(v3(0.80f * s, 0.79f, rz - 0.02f), v3(0.34f * s, 0.79f, rz - 0.02f), v3(0.34f * s, 0.66f, rz - 0.02f), v3(0.80f * s, 0.66f, rz - 0.02f), R_LIGHTS, braking ? 15 : 7, v3(0, 0, -1));
  if (near_) {
    plate(v3(-0.88f, 1.14f, -2.22f), v3(0.88f, 1.14f, -2.22f), v3(0.88f, 1.10f, -1.86f), v3(-0.88f, 1.10f, -1.86f), P, 1, v3(0, 1, 0));
    plate(v3(-0.88f, 1.14f, -2.22f), v3(0.88f, 1.14f, -2.22f), v3(0.88f, 1.07f, -2.22f), v3(-0.88f, 1.07f, -2.22f), R_BLACK, 1.3f, v3(0, 0, -1));
    for (int s = -1; s <= 1; s += 2) {
      plate(v3(0.60f * s, 1.09f, -2.1f), v3(0.52f * s, 1.09f, -2.1f), v3(0.52f * s, 0.86f, -2.05f), v3(0.60f * s, 0.86f, -2.05f), R_BLACK, 1, v3(0, 0, -1));
      plate(v3(0.52f * s, 0.42f, rz - 0.03f), v3(0.36f * s, 0.42f, rz - 0.03f), v3(0.36f * s, 0.32f, rz - 0.03f), v3(0.52f * s, 0.32f, rz - 0.03f), R_GREY, 1.4f, v3(0, 0, -1));
      plate(v3(0.76f * s, 0.50f, fz + 0.02f), v3(0.42f * s, 0.50f, fz + 0.02f), v3(0.42f * s, 0.42f, fz + 0.02f), v3(0.76f * s, 0.42f, fz + 0.02f), R_WHITE, 1.6f, v3(0, 0, 1));
    }
    plate(v3(-0.2f, 0.62f, rz - 0.02f), v3(0.2f, 0.62f, rz - 0.02f), v3(0.2f, 0.52f, rz - 0.02f), v3(-0.2f, 0.52f, rz - 0.02f), R_WHITE, 1.2f, v3(0, 0, -1));
  }
  // Wheels: a tread of flat pieces and a rim
  const int sides = near_ ? 8 : 4;
  for (int w = 0; w < 4; w++) {
    const float s = w & 1 ? 1 : -1, z = w & 2 ? 1.35f : -1.35f, R = 0.35f, x0 = 0.70f * s, x1 = 0.99f * s, y = 0.34f;
    const float st = w & 2 ? c.steer * 0.35f : 0, cs = cosf(st), sn = sinf(st);
    auto on = [&](float x, float a) { const float dx = x - 0.85f * s, dz = cosf(a) * R; return v3(0.85f * s + dx * cs + dz * sn, y + sinf(a) * R, z - dx * sn + dz * cs); };
    for (int k = 0; k < sides; k++) {
      const float a = 6.28318f * k / sides, b = 6.28318f * (k + 1) / sides, m = (a + b) / 2;
      plate(on(x0, a), on(x1, a), on(x1, b), on(x0, b), R_BLACK, 0.55f + ((k + (int)(c.wheel * 3)) & 1) * 0.3f, v3(sinf(st) * cosf(m), sinf(m), cosf(m)));
    }
    const float q = 6.28318f / 8 - fmodf(c.wheel / R, 6.28318f);
    plate(on(x1, 0.785f), on(x1, 2.356f), on(x1, 3.927f), on(x1, 5.498f), R_BLACK, 0.7f, v3(s, 0, 0));
    if (near_) {
      auto rim = [&](float a) { V3 p = on(x1 + 0.01f * s, a); p.y = y + (p.y - y) * 0.62f, p.z = z + (p.z - z) * 0.62f; return p; };
      plate(rim(q), rim(q + 1.571f), rim(q + 3.142f), rim(q + 4.712f), R_GREY, 1.2f, v3(s, 0, 0));
    }
  }
  // Its shadow, thrown to the left by the low sun
  const V3 q[4] = {view(world(v3(-1.45f, 0.05f, 2.2f))), view(world(v3(1.0f, 0.05f, 2.2f))), view(world(v3(1.0f, 0.05f, -2.4f))), view(world(v3(-1.45f, 0.05f, -2.4f)))};
  static const float uv[4][2] = {{0, 0}, {63.9f, 0}, {63.9f, 63.9f}, {0, 63.9f}};
  put_quad(q, uv, T_SHADOW, K_DARK);
}

static void TV_FAST race_quads() {  // both cores: pieces of the road and cars from one counter
  piece0 = (int)(car[0].s / STEP) - 2;
  for (;;) {
    const int k = __atomic_fetch_add(&quad_next, 1, __ATOMIC_RELAXED);
    if (k < CARS) draw_car(k);
    else if (k < CARS + FAR + 2) draw_piece(k - CARS);
    else return;
  }
}

static void race_last() {  // tyre smoke
  if (skid < 7 || car[0].v < 12) return;
  for (int s = -1; s <= 1; s += 2) {
    const float k = fmodf(now_t * 3 + s * 0.25f + 1, 1), w = 0.6f + k * 1.5f;
    const Car &c = car[0];
    const float x = 0.85f * s, z = -1.6f - k * 1.8f;
    board(c.at + v3(x * c.cy + z * c.sy, 0, -x * c.sy + z * c.cy), w, w * 0.8f, T_SMOKE, K_KEYED);
  }
}

// ---------- The sky ----------
static void TV_FAST race_sky(int y0, uint16_t *col) {
  const float hz = TH / 2 + eye.sp / eye.cp * FOCAL;  // the horizon's row
  const uint32_t turn = (uint32_t)(int32_t)(cam.yaw * (512 / 6.28318f) * 65536), step = (uint32_t)(0.82f / FOCAL * (512 / 6.28318f) * 65536);
  const float sx = TW / 2 + wrap_pi(0.62f - cam.yaw) * FOCAL * 1.15f;  // the sun
  for (int r = 0; r < BAND; r++) {
    const int up = (int)(hz - (y0 + r));
    uint16_t *c = col + r * TW;
    const uint16_t s = sky_row[up < 0 ? 0 : up >= 2 * TH ? 2 * TH - 1 : up];
    const uint32_t two = (uint32_t)s << 16 | s;
    for (int x = 0; x < TW / 2; x++) ((uint32_t *)c)[x] = two;
    if (up < 0 || up > 74) continue;
    const float dy = up - 40, q = 23 * 23 - dy * dy;
    if (q > 0 && fabsf(sx - TW / 2) < TW / 2 + 30) {
      const int w = (int)(sqrtf(q)), a = (int)sx - w < 0 ? 0 : (int)sx - w, b = (int)sx + w > TW ? TW : (int)sx + w;
      const uint16_t sun = to565(255, 236 - (23 - dy) * 1.2f, 176 - (23 - dy) * 2.2f);
      for (int x = a; x < b; x++) c[x] = sun;
    }
    if (up > 44) continue;
    uint32_t t = turn - step * (TW / 2);
    for (int x = 0; x < TW; x++, t += step) {
      const int i = t >> 16 & 511;
      if (up < ridge[1][i]) c[x] = hill_col[1];
      else if (up < ridge[0][i]) c[x] = hill_col[0];
    }
  }
}

// ---------- Over the picture ----------
static void time_text(char *o, float t) {
  const int cs = (int)(t * 100);
  o[0] = '0' + cs / 6000 % 10, o[1] = ':', o[2] = '0' + cs / 1000 % 6, o[3] = '0' + cs / 100 % 10, o[4] = '.', o[5] = '0' + cs / 10 % 10, o[6] = '0' + cs % 10, o[7] = 0;
}
#ifndef HUD_IN  // how far the corners of the picture are kept clear: a watch's round glass
#define HUD_IN 0
#endif
TV_COLD2(uint8_t, map_xy, MAX_N, 2);
static void make_map() {
  float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
  for (int i = 0; i < n_node; i++) x0 = fmin2(x0, node[i].p.x), x1 = fmax2(x1, node[i].p.x), z0 = fmin2(z0, node[i].p.z), z1 = fmax2(z1, node[i].p.z);
  const float k = 46 / fmax2(x1 - x0, z1 - z0);
  for (int i = 0; i < n_node; i++) map_xy[i][0] = (uint8_t)(TW - 54 - HUD_IN + (node[i].p.x - x0) * k), map_xy[i][1] = (uint8_t)(10 + HUD_IN / 2 + (z1 - node[i].p.z) * k);
}
static void race_overlay(uint16_t *col, int y0) {
  const uint16_t white = 0xFFDC, gold = to565(255, 206, 70);
  char s[16];
  if (y0 + BAND > TH - 44 - HUD_IN) {
    const int v = (int)(car[0].v * 3.6f);
    s[0] = v >= 100 ? '0' + v / 100 : ' ', s[1] = v >= 10 ? '0' + v / 10 % 10 : ' ', s[2] = '0' + v % 10, s[3] = 0;
    text(col, y0, TW - 64 - HUD_IN, TH - 38 - HUD_IN / 2, s, white, 3);
    text(col, y0, TW - 34 - HUD_IN, TH - 13 - HUD_IN / 2, "KM/H", white);
  }
  if (y0 < 64 + HUD_IN / 2) {
    s[0] = 'P', s[1] = '0' + place, s[2] = '/', s[3] = '0' + CARS, s[4] = 0;
    text(col, y0, 8 + HUD_IN, 20 + HUD_IN / 4, s, gold, 2);
    time_text(s, lap_t);
    text(col, y0, TW / 2 - 21, 8, s, white);
    if (best_lap > 0) {
      memcpy(s, "BEST ", 5), time_text(s + 5, best_lap);
      text(col, y0, TW / 2 - 36, 18, s, gold);
    }
    auto dot_ = [&](int x, int y, int w, uint16_t c) {
      if (y + w <= y0 || y >= y0 + BAND) return;
      for (int j = y; j < y + w; j++) if (j >= y0 && j < y0 + BAND) for (int i = x; i < x + w; i++) if (i >= 0 && i < TW) col[(j - y0) * TW + i] = c;
    };
    for (int i = 0; i < n_node; i++) dot_(map_xy[i][0], map_xy[i][1], 2, white);
    for (int i = CARS - 1; i >= 0; i--) {
      const int k = wrap_n((int)(car[i].s / STEP));
      dot_(map_xy[k][0] - 1, map_xy[k][1] - 1, i ? 3 : 5, i ? to565(60, 60, 80) : to565(255, 90, 20));
    }
  }
}

static void race_init() {
  make_colors(), make_textures(), make_track(), make_map(), race_reset();
  backdrop = race_sky;
}
