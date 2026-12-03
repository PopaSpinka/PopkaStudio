// gallery_value.h — a gallery card's number on the watch held wide (gallery_wide.h): what the screen it opens shows, in
// a few characters — the battery's percent, Power's voltage, Settings' brightness, Pomodoro's time left, the vacuum's battery, the
// weather's temperature. "" — the screen has none of these (the look shows the card's line instead). Here, after every screen's
// code: it reads their state (settings.h, pomodoro.h, the power chip's last reading — no bus in the frame).
// Included from face.h (HALO_WATCH_WIDE).

static void gw_value(const FaceLayer &L, bool live, char *out, int n) {
  out[0] = 0;
  if (live) return (void)snprintf(out, n, "%s", fc_temp);
  if (L.tap <= 0 || L.tap >= face_scr_n) return;
  const FaceScreen &T = face_scr[L.tap];
  for (int j = 0; j < T.n; j++) {
    const FaceLayer &M = T.layers[j];
    if (M.hidden) continue;
    if (fl_wx(M.kind) && M.kind != FL_ARC) return (void)snprintf(out, n, "%s", fc_temp);
    switch (M.kind) {
      case FL_BATTERY:
      case FL_BATRING: {
        const HaloBattery b = halo_battery();
        if (b.ok && b.present && b.percent >= 0) snprintf(out, n, "%d%%", b.percent);
        else snprintf(out, n, "—");
        return;
      }
      case FL_CHARGE: {  // the battery's voltage; on USB alone — USB's
        const HaloBattery b = halo_battery();
        const int mv = !b.ok ? 0 : b.present ? b.mv : b.vbus_mv;
        if (mv > 0) snprintf(out, n, "%d.%02d V", mv / 1000, (mv % 1000) / 10);
        else snprintf(out, n, "—");
        return;
      }
#if HAS_DISPLAY
      case FL_DISPLAY:
        snprintf(out, n, "%d%%", (int)(halo_clamp01((dp_fine >= 0 ? (float)dp_fine : (float)dp_value) * (1.0f / DP_STEPS)) * 100 + 0.5f));
        return;
#endif
#if HAS_POMODORO
      case FL_POMODORO: {
        const int s = (int)((pm_left() + 999) / 1000);
        snprintf(out, n, "%d:%02d", s / 60, s % 60);
        return;
      }
#endif
#if HAS_VACUUM
      case FL_VACUUM:  // the vacuum's battery (vacuum.h)
        snprintf(out, n, "%d%%", (int)vs.bat);
        return;
#endif
    }
  }
}
