// bt_ui.h — Bluetooth settings screen (FL_BLUETOOTH): status, on/off, discoverable + bonded hints,
// and HID media keys when the BLE HID module is in the build (FN_BT). Opened from shade / quick
// settings and from a gallery card (App → Bluetooth). Included from settings.h when HAS_BLUETOOTH.
// Prefix bls_ — settings.h Battery already owns bt_* for the battery screen.

#define BLS_TEXT 0xFFF8EE
#define BLS_DIM 0x9E9E9E
#define BLS_CARD 0x2E3034
#define BLS_ACC 0xA8C7FA
#define BLS_ON 0x1B1B1F

enum : uint8_t {
  BLS_PWR,                                  // on/off row
  BLS_PLAY, BLS_PREV, BLS_NEXT, BLS_VDN, BLS_VUP,  // HID media
  BLS_HIT_N
};

static Press bls_press[BLS_HIT_N];
static int bls_armed = -1;
static float bls_mid_title, bls_mid_t20, bls_mid_t24, bls_mid_ic;
static HaloItem bls_icon, bls_title, bls_status, bls_pwr_bg, bls_pwr_lab, bls_pwr_val;
static HaloItem bls_disc, bls_bond, bls_media_lab;
static const char BLS_IC_BT[] = "\xEF\x8A\x94";  // FA Brands bluetooth-b (baked via +else brands)
static HaloItem bls_media_bg[5], bls_media_tx[5];
static const char *const BLS_MEDIA_L[5] = {"Play", "Prev", "Next", "Vol−", "Vol+"};
static const uint16_t BLS_MEDIA_U[5] = {BT_HID_PLAY_PAUSE, BT_HID_PREV, BT_HID_NEXT, BT_HID_VOL_DOWN, BT_HID_VOL_UP};

static const char *bls_status_text() {
  if (!bt_is_on()) return "Off";
  if (bt_is_connected()) return "Connected";
  return "xWatch";
}

static const char *bls_disc_text() {
  if (!bt_is_on()) return "Off — not advertising";
  if (bt_is_connected()) return "xWatch: linked now";
  return "Discoverable as xWatch";
}

static const char *bls_bond_text() {
  if (bt_is_bonded()) return "Paired — will reconnect";
  if (bt_is_on()) return "Not paired — use phone Settings";
  return "Pair after turning Bluetooth on";
}

static void bluetooth_build() {
  bls_mid_title = halo_text_mid(gl_title, "Bluetooth");
  bls_mid_t20 = halo_text_mid(gl_t20, "xWatch");
  bls_mid_t24 = halo_text_mid(gl_t24, "On");
  bls_mid_ic = halo_text_mid(gl_ic24, BLS_IC_BT);
}

static void bluetooth_enter() {
  bls_armed = -1;
  for (auto &p : bls_press) halo_spring_set(p.s, 0), p.going_down = false;
}

static bool bls_hit(float x0, float y0, float x1, float y1, float x, float y) {
  return x >= x0 && x <= x1 && y >= y0 && y <= y1;
}

static void bluetooth_update(float dt) {
  HaloFinger &f = halo_finger;
  const float cx = CX, top = HALO_H * 0.18f;
  const float row_y = top + RK(120), row_h = RK(64), row_w = fminf(HALO_W - RK(48), RK(380));
  const float media_y = top + RK(270), mw = fminf(HALO_W - RK(40), RK(400)), mh = RK(52), gap = RK(8);
  const float cell = (mw - 4 * gap) / 5;

  if (f.pressed && !f.owner) {
    bls_armed = -1;
    if (bls_hit(cx - row_w / 2, row_y - row_h / 2, cx + row_w / 2, row_y + row_h / 2, f.x0, f.y0)) bls_armed = BLS_PWR;
#if FN_BT
    else
      for (int i = 0; i < 5; i++) {
        const float x0 = cx - mw / 2 + i * (cell + gap);
        if (bls_hit(x0, media_y - mh / 2, x0 + cell, media_y + mh / 2, f.x0, f.y0)) {
          bls_armed = BLS_PLAY + i;
          break;
        }
      }
#endif
  }
  if (bls_armed >= 0 && f.dragging) bls_armed = -1;
  if (f.tap && bls_armed == BLS_PWR) bt_toggle();
#if FN_BT
  if (f.tap && bls_armed >= BLS_PLAY && bls_armed <= BLS_VUP) bt_media(BLS_MEDIA_U[bls_armed - BLS_PLAY]);
#endif
  for (int i = 0; i < BLS_HIT_N; i++) press_update(bls_press[i], bls_armed == i && f.down, dt);
  if (!f.down) bls_armed = -1;
}

static void bluetooth_layout(const HaloView &v) {
  const float cx = CX, top = HALO_H * 0.18f;
  const float row_y = top + RK(120), row_h = RK(64), row_w = fminf(HALO_W - RK(48), RK(380));
  const float media_y = top + RK(270), mw = fminf(HALO_W - RK(40), RK(400)), mh = RK(52), gap = RK(8);
  const float cell = (mw - 4 * gap) / 5;
  const bool on = bt_is_on();

  gl_text_mid(bls_icon, gl_ic24, BLS_IC_BT, bls_mid_ic, cx, top - RK(8), 1, BLS_ACC, 1, &halo_black);
  bls_icon.on_black = true;
  halo_view_commit(bls_icon, v);
  gl_text_mid(bls_title, gl_title, "Bluetooth", bls_mid_title, cx, top + RK(28), 1, BLS_TEXT, 1, &halo_black);
  bls_title.on_black = true;
  halo_view_commit(bls_title, v);

  gl_text_mid(bls_status, gl_t24, bls_status_text(), bls_mid_t24, cx, top + RK(68), 1, BLS_ACC, 1, &halo_black);
  bls_status.on_black = true;
  halo_view_commit(bls_status, v);

  // Power row / hints / media stay below the title block (icon + title + status)
  const float pk = bls_press[BLS_PWR].s.x;
  bls_pwr_bg.kind = HI_RRECT, bls_pwr_bg.x = cx, bls_pwr_bg.y = row_y, bls_pwr_bg.w = row_w, bls_pwr_bg.h = row_h;
  bls_pwr_bg.r = row_h / 2 + (RK(18) - row_h / 2) * pk;
  bls_pwr_bg.scale = 1 - 0.04f * pk, bls_pwr_bg.alpha = 1;
  bls_pwr_bg.color = on ? BLS_ACC : BLS_CARD, bls_pwr_bg.on_black = true;
  halo_view_commit(bls_pwr_bg, v);

  gl_text_base(bls_pwr_lab, gl_t20, "Bluetooth", cx - row_w / 2 + RK(22), row_y + RK(6), 1, on ? BLS_ON : BLS_TEXT, 1,
               &bls_pwr_bg);
  halo_view_commit(bls_pwr_lab, v);
  gl_text_base(bls_pwr_val, gl_t20, on ? "On" : "Off", cx + row_w / 2 - RK(56), row_y + RK(6), 1, on ? BLS_ON : BLS_DIM, 1,
               &bls_pwr_bg);
  halo_view_commit(bls_pwr_val, v);

  gl_text_mid(bls_disc, gl_t20, bls_disc_text(), bls_mid_t20, cx, top + RK(180), 1, BLS_DIM, 1, &halo_black);
  bls_disc.on_black = true;
  halo_view_commit(bls_disc, v);
  gl_text_mid(bls_bond, gl_t20, bls_bond_text(), bls_mid_t20, cx, top + RK(208), 1, BLS_DIM, 1, &halo_black);
  bls_bond.on_black = true;
  halo_view_commit(bls_bond, v);

#if FN_BT
  gl_text_mid(bls_media_lab, gl_t20, bt_is_connected() || bt_is_bonded() ? "Media keys" : "Media (pair for HID)",
              bls_mid_t20, cx, media_y - RK(40), 1, BLS_DIM, 1, &halo_black);
  bls_media_lab.on_black = true;
  halo_view_commit(bls_media_lab, v);
  for (int i = 0; i < 5; i++) {
    const float x = cx - mw / 2 + i * (cell + gap) + cell / 2;
    const float pk2 = bls_press[BLS_PLAY + i].s.x;
    HaloItem &bg = bls_media_bg[i], &tx = bls_media_tx[i];
    bg.kind = HI_RRECT, bg.x = x, bg.y = media_y, bg.w = cell, bg.h = mh, bg.r = RK(16);
    bg.scale = 1 - 0.05f * pk2, bg.alpha = 1, bg.color = BLS_CARD, bg.on_black = true;
    halo_view_commit(bg, v);
    gl_text_mid(tx, gl_t20, BLS_MEDIA_L[i], bls_mid_t20, x, media_y, 1, BLS_TEXT, 1, &bg);
    halo_view_commit(tx, v);
  }
#endif
}

static void bluetooth_draw() {
  halo_item_draw(bls_icon), halo_item_draw(bls_title), halo_item_draw(bls_status);
  halo_item_draw(bls_pwr_bg), halo_item_draw(bls_pwr_lab), halo_item_draw(bls_pwr_val);
  halo_item_draw(bls_disc), halo_item_draw(bls_bond);
#if FN_BT
  halo_item_draw(bls_media_lab);
  for (int i = 0; i < 5; i++) halo_item_draw(bls_media_bg[i]), halo_item_draw(bls_media_tx[i]);
#endif
}
