// My piece: a ring that fills as the day (or the hour) goes, the time in the middle.
// Change anything here and save: PopkaStudio builds it and shows it. What a piece can do — DEVELOPMENT.md.
struct MyPiece : Piece {
  HaloRoll digits;    // the time: its digits roll when they change
  float filled = 0;   // how much of the ring is drawn now: it moves to where it should be
  bool other = false;  // a tap on the watch: the hour in place of the day, and back

  // Every frame: what is on the screen now. (0, 0) — the middle of the piece, px
  void frame(float dt) override {
    const struct tm t = now();
    const bool hour = (choice(shows) == 1) != other;
    const float part = hour ? (t.tm_min * 60 + t.tm_sec) / 3600.0f : (t.tm_hour * 60 + t.tm_min) / 1440.0f;
    filled += (part - filled) * (still() ? 1 : fminf(1, dt * 6));  // (Always On: one picture a minute, no motion)

    const float r = 150;
    ring(0, 0, r, number(thick), filled, color(line), color(track));
    if (on(dot)) {
      const float a = filled * 6.2831853f;
      circle(sinf(a) * r, -cosf(a) * r, number(thick) * 0.28f, color(ink));
    }
    roll(digits, big, clock(), 0, -6, color(ink));
    text(small, words(title), 0, 58, color(line));
  }

  // A finger tapped it; true — the tap was for it
  bool tap(float x, float y) override {
    other = !other;
    return true;
  }
};
PIECE(MyPiece)
