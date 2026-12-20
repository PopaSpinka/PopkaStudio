// My screen: a counter. A tap — one more, a hold — back to zero; the number stays when the power is off.
// This file is the board's whole program: a Load puts it in place of what the board had, a Load of any project brings that
// back. Change anything here and save: PopkaStudio builds it and shows it in a few seconds. It draws with lib/Halo — all it
// can: lib/Halo/src/Halo.h; how such a folder works: DEVELOPMENT.md.
#include <Halo.h>
#include <Preferences.h>
#include "src/halo_assets.h"  // the fonts of piece.json (big, small); PIECE_K — this screen against the one it was drawn for

static const float CX = HALO_W / 2.0f, CY = HALO_H / 2.0f, K = PIECE_K;
static const uint32_t WHITE = 0xFFF8EE, GRAY = 0x8A8680, GREEN = 0x7CE38B, TRACK = 0x26282C;

static Preferences prefs;    // what is kept when the power is off
static int count;
static HaloItem ring, label;  // what is on the screen: each notices what changed in it, and only that is drawn again
static HaloRoll number;      // a number: its changed digits roll
static HaloSpring part;      // how much of the ring is filled: it goes there as on a spring

static void set_count(int n) {
  count = n;
  prefs.putInt("count", n);
  char s[12];
  snprintf(s, sizeof(s), "%d", n);
  halo_roll_set(number, s);
}

// Every frame (dt — seconds since the last one): what the finger does, what is where now
static void update(float dt) {
  static bool held;
  halo_finger_update();
  const HaloFinger &f = halo_finger;
  if (f.pressed) held = false;
  if (f.down && !f.dragging && !held && halo_ms() - f.t0 > 700) held = true, set_count(0);
  if ((f.tap && !held) || halo_boot_click()) set_count(count + 1);  // (the BOOT button: a board without touch)

  static const HaloSpringK spring = halo_spring(HALO_M3X_DEFAULT);
  part.target = (count % 10) / 10.0f;
  halo_spring_run(part, spring, dt);
  ring.v = constrain(part.x, 0.0f, 1.0f);
  halo_item_commit(ring);
  halo_item_commit(label);
  halo_roll_update(number, dt);
  halo_roll_layout(number, CX, CY - 8 * K, WHITE, 1, &halo_black, HaloView());
}

// Only draws what is there now — for every part of the screen that changed, on both cores at once
static void draw() {
  halo_item_draw(ring);
  halo_item_draw(label);
  halo_roll_draw(number);
}

void setup() {
  Serial.begin(115200);
  prefs.begin("counter");
  ring.kind = HI_RING, ring.x = CX, ring.y = CY, ring.r = 200 * K, ring.w = 18 * K, ring.color = GREEN, ring.color2 = TRACK;
  label.x = CX, label.y = CY + 96 * K, label.font = &small, label.text = "taps", label.color = GRAY;
  halo_roll_init(number, big, "0");
  number.tabular = true;
  set_count(prefs.getInt("count", 0));
  halo_command("count", [](const char *a) { set_count(atoi(a)); });  // a command of its own: count 28

  HaloConfig cfg;
  cfg.name = "counter";
  halo_begin(update, draw, cfg);
  Serial.println("setup done");
}

void loop() { halo_loop(); }
