
# simpleplatformer
Collision detection in a 2D platform game

This is an SDL3 port of [2D Platform Games Part 11: Collision Detection Edge Cases for The Uninitiated](https://katyscode.wordpress.com/2013/02/19/2d-platform-games-part-11-collision-detection-edge-cases-for-the-uninitiated/) by Katy Coe. Some rendering, documentation, and maths were provided by robot.

The original was built on Direct2D through Katy's Simple2D library. This port keeps the
game's collision solver (`UpdateObjects()`) line for line, with its comments, and replaces
only what it ran on: geometry, timing, input and drawing.
<img width="642" height="512" alt="Capture-sdl3-simpleplatformer" src="https://github.com/user-attachments/assets/da3b7262-d228-4479-8777-6e63f63dde50" />
## Building

1. Clone with submodules (SDL3 is built from `extern/SDL`):
   ```
   git clone --recurse-submodules <repo>
   ```
   or, in an existing clone, `git submodule update --init`.
2. Open `VisualC/SimplePlatformer.sln` in Visual Studio 2022 and build (x64 Debug or Release).

The solution builds three projects:

| Project | What it is |
|---|---|
| `SimplePlatformer` | the game |
| `SDL3` | SDL3, from the submodule |
| `CoreTests` | unit and scripted simulation tests (no SDL needed) |

## Running

```
VisualC\x64\Debug\SimplePlatformer.exe [level.ssf]
```

Without an argument it loads `simplelevels/level1.ssf`. Images are read from `assets/` and
levels from `simplelevels/`; both are found relative to the executable, so it can be started
from any folder.

### Controls

| Key | Action |
|---|---|
| Left / Right | move |
| Up / Down | climb ladders |
| Space | jump |
| B | show the bounding boxes of the objects being collision tested this frame |
| S | show collision statistics (per solver iteration: nearby objects, speculative contact steps, contacts, candidate moves) |
| PageDown / `]` | next level in the folder |
| PageUp / `[` | previous level |
| R | respawn at the level start |
| F5 | reload the current level from disk (e.g. after saving it in the level editor) |
| Escape | quit |

### Exploring the collision code

| Key | Action |
|---|---|
| C | collision overlay for the last step: swept bounds per solver iteration (yellow), objects tested (cyan), each resolved intersection (magenta, listed top-left with its size and how it changed the move), the 8 collision points (red = inside an intersection) |
| P | pause / resume |
| `.` | single step while paused |
| `-` / `=` | slower / faster (x1, x0.5, x0.25, x0.1) |
| F1 | panel of Part 11 fix switches and solver settings |
| 1 – 7 | turn a Part 11 fix off or on. Off restores the code from *before* the article fixed it |
| 8 | crush test: contact counts (`top + bottom > 2`, the repository code) or flags (`top && bottom`, as shown in the article) |
| 9 / 0 | fewer / more contact solver iterations (1–8, original 3) |
| Backspace | restore all fixes and settings |

The switches stay set when you change level, so you can turn a fix off and load its
test level. What happens in this port (also checked by `CoreTests`):

| Switch off | Level | Result |
|---|---|---|
| 3 Only moving platforms crush | `wedge` | jump onto the rising ramp and walk into the gap: the player is killed by two static platforms |
| 4 Wedged: keep previous position | `wedge` | the player is left a few pixels lower in the gap (the article's large throw-back doesn't happen with this level) |
| 7 Jump relative to moving platform | `jez01` | jumping off the fast rising platform, it overtakes the player who then falls through it instead of landing on it again. The death the article describes doesn't reproduce with the fixed timestep |
| 1 + 7 (with 8 = flags) | `jez01` | the player keeps landing back on the platform while jumping up through it - in the scripted run 70 rides instead of 10 - consistent with the Part 8 snap-to-the-top problem |
| solver iterations = 1 | `wedge` | the wedge can't be resolved and the player is pushed out through the bottom of the ramp |

### Levels and the Part 11 edge cases

| Level | Shows |
|---|---|
| `big-pass-thru-test`, `big-pass-thru-test-2` | thick and steep pass-through platforms |
| `wedge` | being stuck between two sloped platforms without being killed or thrown back |
| `1-default` | being propelled up a ladder when entering it from the side while jumping |
| `test world 1-v1` | jumping while moving down a steep slope; accelerating on ice |
| `jez01` | jumping off a fast upward-moving platform |

## Layout

| Path | Contents |
|---|---|
| `src/SimplePlatformer.cpp` | the game simulation: `LoadLevel`, `Step` (the original `UpdateObjects`), `spawnPlayer` |
| `src/SurfaceTypes.cpp` | physics and collision rules for each surface type |
| `src/Geometry2D.cpp` | convex polygon geometry replacing Direct2D (intersection, point tests, transforms) |
| `src/Animation.cpp`, `include/GameClock.h` | Simple2D's `Animation`, and the fixed timestep both run on |
| `src/SimplePlatform.cpp` | platforms, including moving ones |
| `src/GameRenderer.cpp` | drawing (the original `DrawScene`) |
| `src/main.cpp` | window, input, level switching, time controls |
| `include/SimplePlatformer.h` | `CollisionOptions` (fix switches) and `SolverDebug` (what the solver did) |
| `include/FixSwitches.h` | the table of fix switches used by the keys and the F1 panel |
| `include/SimpleLevelFile.h` | level file format; identical copy used by the level editor |
| `tests/` | `CoreTests` |
| `tools/splevel2ssf` | converts the original Boost `.splevel` files in `levels/` to `.ssf` |

### Differences from the original

- **Fixed timestep.** The simulation advances in 1/60 s steps, and moving platforms and
  animations use simulation time, so a level plays out the same way every time.
- **Geometry.** All shapes are convex, so Direct2D's geometry intersection is replaced by
  convex polygon clipping. Point tests keep Direct2D's 0.25px tolerance, which the solver
  depends on because the player's collision points lie on the edge of the player's outline.
- **Divisions by zero.** A few of them in the original are guarded: the walk animation
  speed when standing still, the parallax with a level exactly one screen wide, and
  animations with a zero interval.

## Tests

Run `VisualC\x64\Debug\CoreTests.exe` from `VisualC/` (or pass the levels folder as an
argument). It checks the geometry against hand-worked cases and every object in every
level, the animation and platform behaviour, and scripted runs of the game: landing on
every level, walking and jumping, the wedge, jumping off `jez01`'s fast platform, the
effect of switching fixes off, and the solver debug capture.

## Level files

`simplelevels/*.ssf` are plain `key:value` text files, read and written by
[Simple2DPlatformLevelEditor](https://github.com/sabdul-khabir/Simple2DPlatformLevelEditor).
They were converted from the original Boost archives in `levels/` with:

```
splevel2ssf levels\level1.splevel simplelevels\level1.ssf
```
