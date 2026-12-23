# Contributing

Thank you for wanting to help! PopkaStudio is under the [MIT license](LICENSE): by sending a pull request you agree
that your code is published under it too.

- **Bugs and ideas** — open an [issue](https://github.com/PopaSpinka/PopkaStudio/issues): what you did, what you
  expected, what happened; a screenshot or the Load log helps a lot.
- **Your own layer, screen or project** — the easiest thing to give and to take: it is a folder of its own, and touches
  nobody's files. How to make one and send it from the browser, without git: [DEVELOPMENT.md](DEVELOPMENT.md).
- **Changes to PopkaStudio itself** — pull requests are welcome. Say what yours does and how you tested it: on which
  board, in the editor's preview, on the device itself, and what you couldn't try. If something changes for the boards
  that are already here, say that too.
- **Your board** — welcome as a pull request: its Halo port in `lib/Halo/src/ports/<board>/` and its passport in
  `boards/<board>/board.json`. Or open an issue with its name and a link, or write to lastmail.sk@gmail.com.
- **Not tested by me.** I may take a pull request without trying it on real hardware — often I don't have that
  board. Such boards are listed in [docs/boards.md](docs/boards.md) as **community boards**: tested by the people who
  added them, not by me. Questions about one go to its pull request or an issue, and a fix from anyone who has the
  board is welcome.

A pull request I take is closed, not merged: each version here is made anew from the working repository, and what you
sent goes into it with your name.

## How the code is laid out

| Where | What |
| --- | --- |
| `studio/studio.py` | The helper on your computer: projects, building, Load, Live, updates. Its parts beside it: `pieces.py` and `screens.py` (people's own layers and screens), `keep.py` (updates and the way back) |
| `studio/web/` | The page: plain JavaScript modules in `js/`, no build step. `state.js` — the kinds of layers, `panels.js` — the cards and the panel, `stage.js` — the screen in the middle, `start.js` — the start window |
| `firmware/PopkaWatch/` | The one firmware for every board: each layer and app a `.h`, `face.h` holds them together |
| `lib/Halo/` | The drawing and touch library: the common half in `src/`, each board's own half in `src/ports/<board>/` |
| `boards/<id>/board.json` | A board's passport: its screen, its chip, what it has and what it can show |
| `studio/engine/` | The same firmware compiled for the page (WebAssembly) |
| `development/` | Pieces that came with PopkaStudio, and the two starters |

## What must hold

- **One board's change touches no other board.** What is a board's own goes into its port and its passport.
- **Only what a project has gets into its firmware.** A layer's code and fonts stand under `#if`; a new kind of layer
  needs its flag.
- **The watch's sleep is not changed in passing.** Sleep, Always On, waking, Bluetooth and the battery were tuned by long
  measurements: new code doesn't add its own wake-ups or keep the chip awake.
- **60 frames a second.** In what runs every frame: `float`, not `double`; no `PI`, `sqrtf`, `floorf` and no division where
  a multiplication does; no big objects on the stack (6 KB); redraw only what changed.
- **What is on the watch's screen is in English**, with digits of one width. New words of the editor have a Russian line in
  `studio/web/js/i18n/ru-*.js`.
- **Files of the user are never written over or deleted in silence.**

Try it before you send it: `python studio/studio.py --selfcheck` (the Python in `.venv`) says whether the studio and its page are whole; then open
a project of the board you changed and one of another board, and Load what you can.
