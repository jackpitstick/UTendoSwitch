# UTendo Switch console software

The console shell and its games, written once in plain C99 (integer math only) and built
for the MSPM0 main board or for a browser preview. Nothing here touches pixels: everything
is drawn as solid rectangles that the RA8875 fills by itself.

**What it does:** a boot screen, a home screen with a tile per game, HOME to pause a game
and go back to the home screen (HOME again resumes it), VOL+/VOL- with an on-screen level,
and three apps:

| App | What it is |
|---|---|
| Demon Tower | Doom-style raycaster: 3 levels, or 2-player split-screen deathmatch |
| Pong | Against the computer until player 2 presses FIRE to take the right paddle |
| Controller Test | Both Joy-Cons live: stick position, every button, raw values (for bring-up) |

## Layout

```
core/            shared by everything
  hal.h          what the hardware provides: fill a rectangle, play a sound, set volume
  pad.h          one controller (stick + buttons) and the HOME / VOL system buttons
  sfx.h          sound effect ids
  app.h          what a game provides to get a home-screen tile
  gfx.c/.h       rectangle merging, circles, rounded boxes, 5x7 font (upper + lower case)
  fixmath.c/.h, sintab.c   fixed-point sin/cos/distance
shell/console.c  boot screen, home screen, HOME suspend/resume, volume
games/demontower Demon Tower (game.c logic, render.c raycaster, art.c sprites, levels.c maps)
games/pong       Pong
apps/ctest       Controller Test
platform/mspm0   board glue: hal_ra8875.c (not yet tested on hardware), console_main.c
platform/web     browser preview: build.sh -> build/index.html
tools/           check_levels.py, preview_art.py, gen_sintab.py
tests/           run_sim.sh: plays the whole console headlessly with sanitizers
```

## Play it on a laptop

Open `platform/web/build/index.html` in a browser. Click the screen to turn it on.

* Console: **Esc** or **H** = HOME, **-** / **=** = volume, stick or **Q**/**E** to pick a tile, FIRE to start
* Player 1: **WASD** move/turn, **Q**/**E** strafe, **Space** fire, **F** use, **Left Shift** run
* Player 2: **arrows**, **,**/**.** strafe, **Enter** fire, **/** use, **Right Shift** run
* The on-screen Joy-Cons, HOME and VOL buttons work with a mouse or touch; gamepads work too.

After changing code, rebuild with `sh platform/web/build.sh` (needs clang with the wasm32
target, wasm-ld from lld, and Python 3):
* Mac: `brew install llvm lld`, then
  `export PATH="$(brew --prefix llvm)/bin:$(brew --prefix lld)/bin:$PATH"`
* Windows: LLVM 20 or newer from the LLVM releases page (tick "add to PATH") + Python, run from Git Bash
* Linux: `sudo apt install clang lld python3`

## Run it on the board

1. Add every `.c` file in `core/`, `shell/`, `games/*/`, `apps/*/` and `platform/mspm0/`
   to the CCS project, next to your `ScreenDriver.c` (`hal_ra8875.c` uses its
   `Write_Dir()` and `LCD_readReg()`).
2. Provide three things (see `platform/mspm0/console_main.c`):
   `g_ticks30` (a timer interrupt adds 1, 30 times a second),
   `read_controllers(Pad *p1, Pad *p2)` (Joy-Con stick ADC + buttons), and
   `read_system_buttons()` (MODE PA24 -> `BTN_HOME`, VOL+ PA15, VOL- PA27).
3. After `screenDriverInit()`, call `utendo_run(seed)`.
4. Raise the SPI0 clock to several MHz after `LCD_Initial()`; at 100 kHz each frame takes seconds.

Size (clang -O2 for Cortex-M0+): about 38 KB code + 11 KB data in flash, about 6 KB RAM.

## Add a game

1. Make `games/yourgame/yourgame.c` with `init`, `tick`, `render`, an `icon` for its tile,
   and optionally `resume`/`repaint` (see `core/app.h`; `games/pong/pong.c` is a short example).
2. Add `extern const App app_yourgame;` to `core/app.h` and `&app_yourgame` to `APPS` in
   `shell/console.c`. It now has a tile, HOME and volume work, and the browser build picks it up.

Drawing tips for the RA8875: each rectangle costs about a dozen register writes, so the
draw-call counter under the browser screen is the number to watch. The display keeps two
layers that keep their contents, so a screen that rarely changes can skip redrawing parts
that didn't change, as long as each change is drawn twice (once per layer). The home
screen, the Demon Tower HUD and the controller test do this.

## Editing Demon Tower

* Levels: edit the text maps in `games/demontower/levels.c`, then run `python3 tools/check_levels.py`.
  `#` stone, `B` brick, `G` marble, `T` tech, `D` door, `X` exit switch, `P`/`Q` starts,
  `S` deathmatch spawn, `i` imp, `d` demon, `b` barrel, `h` health, `a` ammo.
* Sprites: edit the 16x16 text art in `games/demontower/art.c` (`.` = transparent), then
  `python3 tools/preview_art.py` (needs Pillow) to see them.

## Tests

`sh tests/run_sim.sh` builds everything for the PC with address/undefined-behaviour checks
and plays it: boot, home, HOME/resume, volume, ~63,000 frames of Demon Tower, ~26 Pong
matches and the controller test, checking that every rectangle stays on screen.
