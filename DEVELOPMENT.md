# Your own layers and screens

Everything you make for PopkaStudio lives in **a folder of its own**: its code, its fonts, its pictures. PopkaStudio finds
the folder by itself. You change none of PopkaStudio's files, so an update has nothing of yours to break.

```
~/PopkaStudio-mine/            yours: updates never touch it, and it stays when you delete or reinstall PopkaStudio
  projects/                    your projects
  development/
    tea-timer/                 one thing you made: a piece
      piece.json               its passport: the name, the boards, the fonts, what can be changed in the panel
      piece.h                  its code: a layer …
    maze/
      piece.json
      maze.ino                 … or a whole screen
```

`PopkaStudio-mine` is always beside the PopkaStudio folder (on Windows — `C:\Users\you\PopkaStudio-mine`).

There are three kinds of pieces, told apart by their main file:

| Main file | What it is | Where it is in the window |
| --- | --- | --- |
| `piece.h` | **A layer** — a clock, a widget, a decoration. It goes onto any screen of a project; you move it, size it, change its colors | Home → Development |
| `<name>.ino` | **A whole screen** — a firmware of its own: a map, a game, a tool. Nothing of the watch is in it | the start window → Development |
| `project.json` | **A ready project** — a project of PopkaStudio that others open as their own copy | the start window → Development |

## Start one

- **In the window**, a layer — Home → Development → **New piece**. You get a working one (a ring and a clock), already on
  the screen. **Open its folder** in the panel on the right shows its files.
- **In the window**, a whole screen — the start window, your board, Development → **New**. You get a working counter for that
  board and [its own page](#its-page).
- **By hand** — copy `PopkaStudio/development/_starter` (a layer) or `PopkaStudio/development/_screen` (a whole screen)
  to `PopkaStudio-mine/development/<name>/`. The name is small letters, digits and `-`.
- **From somebody else's** — **Make my own copy** in its panel gives you a folder with its code. A folder a friend sent you
  just goes into `PopkaStudio-mine/development/`. A piece is a program: take it from someone you trust.
- **With an AI assistant** (Claude Code, Codex, Cursor…) — open the folder `PopkaStudio-mine` in it and say what you want.
  The `AGENTS.md` there sends it to this guide.

Change a file, save it — and the page shows it: a layer's fields in two seconds and its code in about twenty, a whole screen
in a few. For the code the page needs [Emscripten](https://emscripten.org/docs/getting_started/downloads.html) (a Mac:
`brew install emscripten`; it is big, about 1.5 GB). Without it you see the layer's place and name on the page, or the
screen's picture, and the thing itself on the board after a Load; what came with PopkaStudio is alive on the page anyway. A
mistake is shown with its file and line.

The same from a terminal:

```
popkastudio check tea-timer              # builds it for the page and for the first board it is for
popkastudio check tea-timer amoled206    # … for this board
popkastudio check tea-timer all          # … for all of them
popkastudio load maze                    # a whole screen onto the board on the cable
```

## The passport: piece.json

Nothing in it is required: an empty `{}` works.

```json
{
  "name": "Tea timer",
  "about": "The minute as a ring, the time in the middle",
  "author": "you",
  "stage": "mine",
  "boards": "all",
  "made_for": 466,
  "fonts": {
    "big": "84 digits \":\"",
    "small": "24 latin"
  },
  "fields": {
    "line":  {"color": "#FF8A80", "name": "Ring"},
    "thick": {"number": 16, "min": 2, "max": 40, "step": 1, "unit": "px"},
    "ticks": {"switch": true},
    "shows": {"choice": "minute", "of": ["minute", "hour"]},
    "title": {"text": "tea"}
  }
}
```

| Key | What it says |
| --- | --- |
| `boards` | `"all"`, `"round"`, `"rect"`, or their ids: `["amoled206", "lcd4b"]` — the names of the folders in `PopkaStudio/boards/` |
| `made_for` | The shorter side of the screen you drew it for, px. On the other boards it comes out in the same proportion |
| `stage` | `mine` — only for you; `trial` — for everybody, still being tried; `ready` — finished |
| `shelf` | a category of the Home menu, `"Clock"`: a finished piece stands there instead of Development; a whole screen gets a tile there too, a click opens its page |
| `fonts` | `"24 latin"` — PopkaStudio's own letters (Google Sans Flex), 24 px. `"Mine.ttf 40 digits"` — a font file in your folder. After the size — which letters: `latin`, `digits`, `cyrillic`, `punct`, or your own in quotes; then, if you like, the axes of a variable font: `@wght=300` |
| `images` | `{"cup": "cup.png 120"}` — a picture in your folder and its width on the screen, px |
| `fields` | (a layer) What can be changed in the panel: up to three colors, two texts, and numbers, switches and choices |
| `at` | (a layer) Where a new one appears, from the middle of the screen, in its parts: `[0, 0.25]` — a quarter below |
| `way` | (a whole screen) It is drawn for one way up only: `"portrait"` or `"landscape"` |
| `ru` | The same words in Russian: `{"name": "…", "about": "…", "words": {"Ring": "Кольцо"}}` |

The fonts, the pictures and the fields have the same names in the code. `picture.png` beside it is its picture on the start
window. The page of a whole screen makes it and renews it as the code changes; to have your own there, put `picture.webp` or
`picture.jpg` instead.

## A layer: piece.h

```cpp
struct TeaTimer : Piece {
  float filled = 0;

  // Every frame: say what is on the screen now. (0, 0) is the middle of the layer, px
  void frame(float dt) override {
    const struct tm t = now();
    const float part = choice(shows) == 1 ? t.tm_min / 60.0f : t.tm_sec / 60.0f;
    filled += (part - filled) * fminf(1, dt * 6);
    ring(0, 0, 150, number(thick), filled, color(line), 0x2D2F2F);
    if (on(ticks))
      for (int i = 0; i < 12; i++) circle(175 * sinf(i * 0.5236f), -175 * cosf(i * 0.5236f), 3, 0x5A5A5F);
    text(big, clock(), 0, 0, 0xFFF8EE);
    text(small, words(title), 0, 64, color(line));
  }

  // A finger tapped it: true — the tap was for it
  bool tap(float x, float y) override { return filled = 0, true; }
};
PIECE(TeaTimer)
```

**The fields:** `color(line)`, `number(thick)`, `on(ticks)`, `choice(shows)` (0 — the first of them), `words(title)`.

**What it can show** — from bottom to top; every one takes one more argument, `alpha`, 0…1:

| | |
| --- | --- |
| `circle(x, y, r, color)` | a disc |
| `pill(x, y, w, h, corner, color)` | a rounded rectangle, (x, y) — its middle |
| `ring(x, y, r, width, part, color, track)` | a ring filled by `part`, 0…1, from 12 o'clock; `track` — the color of the rest |
| `arc(x, y, r, width, from, to, color)` | an arc, degrees clockwise from 12 o'clock |
| `text(font, "words", x, y, color, CENTER)` | words, also from the `LEFT` or up to the `RIGHT`; gives their width |
| `roll(r, font, "08:28", x, y, color)` | words whose digits roll when they change; `HaloRoll r;` belongs to your struct |
| `image(picture, x, y, scale)` | a picture |

**What it knows:** `ms()`, `now()` (the date and the time), `clock()` (`"08:28"`), `battery()`, `charging()`, `weather()`,
`steps()`, `screen_w()`, `screen_h()`, `russian()`, `width(font, "words")`, `mix(color, color, 0…1)`, and `still()` —
Always On: one picture a minute, nothing should move. `preview()` — the studio is drawing the picture for its tile: show the
moment that tells best what it is. On its charger the AMOLED 2.06 can turn the whole face one color (the Dock): your colors
turn with it by themselves, pictures keep theirs.

**What it feels:** `tap(x, y)`; a drag — `bool grabs()` that says `true`, and then `void drag(float x, float y, bool
down)` follows the finger; `void command(const char *words)` — the line `piece tea-timer words` from the cable. A drag from
the screen's very bottom stays the watch's own swipe up, unless `bool grabs_bottom()` says `true`.

**Drawing by itself:** `void paint()` with any `halo_…` call: places through `px(x)` and `py(y)`, lengths times `scale()`,
colors through `tinted(color)` (the Dock).
In `frame()` say where it changed: `changed(x0, y0, x1, y1)`. A finger finds your piece where it changed; to be found where
nothing changed now — `covers(x0, y0, x1, y1)`. `paint()` is called on two cores at once, many times a frame: it only draws, it
changes nothing.

**Heavy work** — when a frame takes too long. Most boards have two cores, and `frame()` runs on one of them:

| | |
| --- | --- |
| `share(n, [&](int i, int side) { … });` | in `frame()`: `i` from 0 to n − 1, the two cores taking them one by one (`side` — which of them, 0 or 1). It is back when all are done. An `i` must not touch what another one writes |
| `later([](Piece &p) { … });` | in `frame()`: the other core does it beneath everything else while your frames go on — for what takes longer than one, 16 ms. `static_cast<TeaTimer &>(p)` is you. One at a time |
| `waits()`, `finish()` | it is not done yet; wait until it is. Until then leave alone what it writes |

In the studio's page, and on a board with one core, all of it is simply done at once.

Good to know:

- Say what is there **now**, every frame. What you don't mention any more goes away by itself.
- Up to 32 things at once; for more — `static constexpr int items = 64;` in your struct.
- More files: other `.h` in the folder, `#include "more.h"`. No `.cpp` in a layer.
- `frame()` runs 60 times a second on 6 KB of stack: no big arrays inside functions — make them fields of your struct, it
  lives in the board's large memory (PSRAM) —, `float` and not `double` (`1.5f`, `sinf`), no `delay()`.
- What moves all the time empties the battery. Move when there is a reason.

## A whole screen: &lt;name&gt;.ino

An Arduino sketch that draws with `lib/Halo`, PopkaStudio's own library. Start from `development/_screen`: a counter with a
tap, a hold, a number that rolls and is kept when the power is off.

```cpp
#include <Halo.h>
#include "src/halo_assets.h"  // the fonts and the pictures of piece.json; PIECE_K

static float angle;

static void update(float dt) {  // every frame: what the finger does, what moves
  halo_finger_update();
  angle += dt * (halo_finger.down ? 4 : 1);
  halo_damage_all();  // the whole screen changed
}

static void draw() {  // only draws what is there now
  halo_circle(HALO_W / 2 + 120 * PIECE_K * cosf(angle), HALO_H / 2 + 120 * PIECE_K * sinf(angle), 40 * PIECE_K, 0x7CE38B);
}

void setup() {
  Serial.begin(115200);
  halo_begin(update, draw);
}

void loop() { halo_loop(); }
```

- `src/halo_assets.h` is made from `piece.json`; you don't write it. `PIECE_K` is this screen's share of the one it was
  drawn for (`made_for`): sizes times `PIECE_K` fit every board.
- `HALO_W`, `HALO_H` — the screen; `halo_finger` — the finger (`tap`, `down`, `dragging`, `x`, `y`); `halo_boot_click()` —
  the BOOT button; `halo_imu_read()`, `halo_battery()`, `halo_audio_begin()` — the board's own parts; `Preferences` — what
  stays when the power is off. Everything there is: `lib/Halo/src/Halo.h`.
- Redraw only what changed: that is what keeps 60 frames a second. `HaloItem` and `HaloRoll` see to it themselves (as in
  `_screen`); for your own drawing — `halo_damage(x0, y0, x1, y1)`.
- It is built twice: for the board and for the page. The page has `String`, `Serial`, `Preferences`, `map` and the rest of
  everyday Arduino, but it is plain C++: write a function **above** the place that calls it, and put what only a board has
  (Wi-Fi, Bluetooth, a sensor's library) between `#ifndef __EMSCRIPTEN__` and `#endif`.
- Other `.h` and `.cpp` go beside it or into `src/`.
- A Load puts it **in place of** what was on the board. A Load of any project brings the watch back.

### Its page

Its tile on the start window opens its page:

- **on the left** — its files: a click opens one in your code editor (VS Code, Cursor or Zed; without one — in the plain text
  editor). Below them the log: what it prints with `Serial`, and a line for its commands (`halo_command` in the code);
- **in the middle** — the screen itself, alive; the mouse is a finger. The arrow at the top starts it again;
- **on the right** — the board and **Load**, how big it is, what is on the board now.

Save a file, and the screen renews itself. A mistake is said at the bottom: a click opens the file at that line, and the last
good one goes on meanwhile. On its tile the pen gives it another name, and the bin puts its folder into
`development/.trash` — take it back from there.

## Give it to others

**As a folder.** Send it; they put it into their `PopkaStudio-mine/development/`.

**To everybody, with PopkaStudio.** You need a GitHub account, and no git:

1. In `piece.json` write your name in `"author"` and set `"stage": "trial"`. A picture of it is nice to have.
2. Open **[this page](https://github.com/PopaSpinka/PopkaStudio/upload/main/development)** and drag your folder into it. If
   GitHub asks to make your own copy of the repository (a fork), agree and drag it there.
3. Write what it does and on which board you tried it. Press **Propose changes**, then **Create pull request**.

A new piece is a new folder: it touches nobody's files, so it is easy to take. I look at four things: it builds
(`popkastudio check <name> all`), it does what it says, its code, fonts and pictures are yours to give under the
[MIT license](LICENSE), and there are no passwords or addresses in it. A piece I take comes with the next version, with your name in it; the
pull request itself is then closed, not merged — that is how versions are made here.

## When you change PopkaStudio itself

Sometimes you need another thing: a button in the editor, your own board, a fix. Then change the files in `PopkaStudio/`: an
update carries your changes over into the new version. If they don't fit it, nothing happens until you choose: stay, or
update without them — they are then kept in `PopkaStudio-mine/changes/`. And there is always a way back — the heart's window
→ **Back to …**, or, even when PopkaStudio doesn't start any more:

```
popkastudio back
```

A change that is good for everybody is welcome as a pull request: [CONTRIBUTING.md](CONTRIBUTING.md).
