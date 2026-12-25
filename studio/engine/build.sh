#!/bin/bash
# The page's engine: firmware/PopkaWatch built for the browser (WebAssembly). The sketch and lib/Halo's drawing half
# go in unchanged; halo_web.cpp stands in for the hardware half (the panel, the touch chip, the buttons), shim/ for
# Arduino and ESP-IDF; studio_api.h — the editor's calls into the sketch.
#
#   studio/engine/build.sh                           → studio/web/build/PopkaWatch.js + .wasm (the round watch)
#   studio/engine/build.sh ID ENGINE FONTS [DEFINE…]  → studio/web/ENGINE/ (studio.py runs it so, from the passport:
#       its "engine" folder, the fonts its page has beyond the template's — round | rect | compact | square | watch, and what names the board
#       to the compiler; ENGINE_OUT — another folder for the result; PIECES — the folder with the pieces of development/
#       it has written: pieces_in.h, their code, their fonts' halo.conf.new)
#
# Needs Emscripten (em++): brew install emscripten. The Wi-Fi password never gets in: shim/HaloClock.h stands in for
# the board's (the computer's clock), and no shared Wi-Fi file is on the include path.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
# Windows (Git Bash): native tools need D:/... paths instead of /d/...; emcc converts -I flags itself,
# but paths embedded as string literals in the wrapper (#include below) stay POSIX-style and fail to resolve.
if command -v cygpath >/dev/null 2>&1; then ROOT="$(cygpath -m "$ROOT")"; fi
ENGINE="$ROOT/studio/engine"
SKETCH="$ROOT/firmware/PopkaWatch"
# Which board: none — the round one (web/build, as it always was); else — as its passport says (studio.py)
BOARD="${1:-amoled175}"
ENGINE_DIR="${2:-build}"
FONTS="${3:-round}"
EXTRA=()
for d in "${@:4}"; do EXTRA+=("-D$d"); done
case "$BOARD$ENGINE_DIR" in *[!A-Za-z0-9_/-]*|*..*) echo "build.sh: a board's id and folder are letters, digits, - and /" >&2; exit 1 ;; esac
case "$FONTS" in round|rect|compact|square|watch) ;; *) echo "build.sh: fonts are round, rect, compact, square or watch, not '$FONTS'" >&2; exit 1 ;; esac
OUT="${ENGINE_OUT:-$ROOT/studio/web/$ENGINE_DIR}"
TMP="$ROOT/build/PopkaStudio/engine"
[ "$ENGINE_DIR" = build ] || TMP="$TMP-$(basename "$ENGINE_DIR")"
PY="${PY:-python3}"
command -v em++ >/dev/null || { echo "em++ not found: brew install emscripten" >&2; exit 1; }

HALO="$ROOT/lib/Halo/src"
# One build of an engine at a time: two studios starting together (26 Nov 2026 — a test copy and the app) built the
# same engine in the same folder, and its .js and .wasm came from different builds — the page hung on "Loading the
# board's code…" and the app's studio stopped. The second waits for the first (a lock older than 10 minutes — a build
# that was killed — is taken over)
LOCK="$TMP.lock"
mkdir -p "$(dirname "$LOCK")"
for _ in $(seq 1 900); do
  mkdir "$LOCK" 2>/dev/null && break
  [ -n "$(find "$LOCK" -maxdepth 0 -mmin +10 2>/dev/null)" ] && rmdir "$LOCK" 2>/dev/null
  sleep 1
done
trap 'rmdir "$LOCK" 2>/dev/null' EXIT INT TERM HUP
mkdir -p "$OUT" "$TMP/out"
# The .ino as a C++ file (as the Arduino build does: Arduino.h first), then the editor's calls
WRAP="$TMP/PopkaWatch.sketch.cpp"
# The sketch's time() is the computer's clock moved by the zone picked in the editor (studio_clock): localtime here is
# always the computer's zone, so the page shows the board's wall clock
printf '#include <Arduino.h>\n#include <sys/time.h>\nstatic int st_time_shift;\nstatic time_t st_demo_t;\nstatic inline time_t web_time(time_t *p) { time_t t = st_demo_t ? st_demo_t : (time)(nullptr) + st_time_shift; if (p) *p = t; return t; }\n#define time(p) web_time(p)\n#include "%s"\n#include "%s"\n' "$SKETCH/PopkaWatch.ino" "$ENGINE/studio_api.h" > "$WRAP"
SRCS=("$ENGINE/halo_web.cpp" "$HALO/halo_draw.cpp" "$HALO/halo_ui.cpp" "$HALO/halo_list.cpp" "$HALO/halo_nav.cpp"
      "$HALO/halo_roll.cpp")
# A small watch (studio.py: its passport's "fonts_k", the LCD 1.83's): its page's fonts at that share of their sizes, as
# its firmware's — the template's too
K="${HALO_FONTS_K:-}"
# The board's own fonts, baked by halo_assets.py (~4 s) only when their list, the baker or a font file changed since the
# last build of this engine (12 Dec 2026: baked anew every time)
bake() {  # bake DIR [CONF-FLAG] (none — its halo.conf.new is there already)
  mkdir -p "$1/assets"
  [ -z "${2:-}" ] || "$PY" "$ROOT/studio/studio.py" "$2" "$1/assets/halo.conf.new" ${K:+"$K"}
  if [ -f "$1/src/halo_assets.cpp" ] && cmp -s "$1/assets/halo.conf.new" "$1/assets/halo.conf" \
     && [ -z "$(find "$ROOT/tools/halo_assets.py" "$ROOT/tools/fonts" "$SKETCH/mappick" -newer "$1/src/halo_assets.cpp" -print -quit)" ]; then
    rm -f "$1/assets/halo.conf.new"
  else
    mv -f "$1/assets/halo.conf.new" "$1/assets/halo.conf"
    "$PY" "$ROOT/tools/halo_assets.py" "$1" >/dev/null
  fi
  SRCS+=("$1/src/halo_assets.cpp")
}
if [ -n "$K" ]; then  # (the template's fonts — the gallery's — at that share, in place of firmware/PopkaWatch's own)
  bake "$TMP/template" --template-conf
else
  SRCS+=("$SKETCH/src/halo_assets.cpp")
fi
SRCS+=("$WRAP")
if [ "$FONTS" != round ]; then  # a rectangle's own fonts (gallery_rect.h), beside the template's; a small one's — at its sizes
  bake "$TMP/rect" "--$FONTS-conf"
else  # the round board's own fonts (ROUND_APP_FONTS): only its firmwares with the layer have them, its page — always
  bake "$TMP/round" --round-conf
fi
PIECES_AT=()
if [ -n "${PIECES:-}" ]; then  # the pieces of development/ (studio.py build_engine): their fonts and pictures, their code
  if command -v cygpath >/dev/null 2>&1; then PIECES="$(cygpath -m "$PIECES")"; fi
  HALO_PX_LE="${PIECES_LE:-}" bake "$PIECES"
  PIECES_AT=(-I"$PIECES")
fi
# As on the board: Halo and the sketch are built "O3, fast-math" (their #pragma GCC optimize, which clang ignores)
FLAGS=(-O3 -ffast-math -std=gnu++17 -I"$ENGINE/shim" -I"$HALO" -I"$ROOT/lib/ArduinoJson/src" -I"$ROOT/lib/Soft3D/src"
       -I"$SKETCH" -Wno-unknown-pragmas -Wno-ignored-pragmas -Wno-ignored-attributes -Wno-unused-function
       -Wno-unused-variable -Wno-deprecated-declarations -Wno-nan-infinity-disabled)
EXPORTS='["_main","_web_frame","_web_touch","_web_command","_web_rgba","_web_dirty","_web_clock_ms","_studio_font","_studio_icons",'
EXPORTS+='"_studio_set","_studio_pin","_studio_boxes","_studio_radii","_studio_places","_studio_bases","_studio_open","_studio_stub","_studio_face",'
EXPORTS+='"_studio_main","_studio_side","_studio_scroll","_studio_tap","_studio_fn","_studio_clock","_studio_lang","_studio_page","_studio_pages","_studio_city","_studio_weather","_studio_timer_view","_web_finger_y","_web_nav_pull","_malloc","_free"]'

echo "building PopkaWatch for the browser…"
em++ "${FLAGS[@]}" ${PIECES_AT[@]+"${PIECES_AT[@]}"} ${EXTRA[@]+"${EXTRA[@]}"} "${SRCS[@]}" \
  -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createHalo -sENVIRONMENT=web,node \
  -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=33554432 -sSTACK_SIZE=1048576 \
  -sEXPORTED_FUNCTIONS="$EXPORTS" \
  -sEXPORTED_RUNTIME_METHODS='["HEAPU8","HEAPF32","stringToNewUTF8","UTF8ToString"]' \
  -o "$TMP/out/PopkaWatch.js"
# Into the page's folder only when whole, by renaming (6 Nov 2026): a page opening while this builds — another
# studio.py starting, the Mac app's window — took a half-written engine and broke ("Aborted()", no tile pictures)
mv -f "$TMP/out/PopkaWatch.wasm" "$OUT/PopkaWatch.wasm"
mv -f "$TMP/out/PopkaWatch.js" "$OUT/PopkaWatch.js"
ls -l "$OUT/PopkaWatch.js" "$OUT/PopkaWatch.wasm" | awk '{printf "%s  %d KB\n", $NF, $5/1024}'
