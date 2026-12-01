# Eight Queens: Interactive 3D Hill Climbing Algorithm Visualizer

Computer Graphics Project 2026, Dr. Hasan Alhajhamad

| Member | ID | Part |
|---|---|---|
| Abood Aqel | 202313199 | Member 1: Scene & Graphics |
| Khattab Zeedan | 202310229 | Member 2: Algorithm & Interaction |

An interactive C++ / FreeGLUT simulation that renders a **real local search** solving the
Eight Queens problem on a 3D chessboard. The user places the queens, the program runs
steepest-ascent **Hill Climbing** (Russell & Norvig, Chapter 4), records every state, and
replays the search step by step, so you can see local minima, plateaus and random restarts.

## Build and run (Windows, VS Code, MSYS2 UCRT64)

1. Install the libraries once, in the **MSYS2 UCRT64** terminal:
   ```
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-devil
   ```
2. Open the project folder in VS Code (File → Open Folder).
3. Press **Ctrl + Shift + B**. This compiles and starts `EightQueens.exe`.

You can also double-click `build.bat`, or run `make run` in the MSYS2 shell.
Linux: `sudo apt install freeglut3-dev libglew-dev libglm-dev libdevil-dev`, then `make run`.

## How to use

1. Click squares to place **one queen per column**. Click a queen again to remove it.
   You can also press **X** for a random board, or use the lecture presets
   (**F2** loads the h = 17 board from slide 10, **F3** loads the h = 1 local minimum from slide 11).
2. Choose the algorithm: **1** Basic, **2** + Sideways, **3** + Random Restart.
3. Press **ANALYZE** (Enter). The whole search runs and is recorded.
4. Use **Next** (N), **Play/Pause** (Space), **Reset** (R), **End** (F) and the speed buttons (+ / −).
5. If the search gets stuck, choose another algorithm. It re-runs from the **same start board**.

| Mouse / key | Action |
|---|---|
| Left click | place / move / remove a queen |
| Left drag, arrow keys | orbit the camera |
| Wheel, PgUp / PgDn | zoom |
| Right click | menu |
| H, A, S, G | heat-map, attack lines, shadows, chart |
| L, O, V | light mode, orbit light, reset camera |
| B | benchmark (1000 random boards per algorithm) |
| P | screenshot (PNG, saved with DevIL) |
| F1 | help |

## The algorithm (lecture: Local Search and Optimization)

- **State:** `board[c]` = row of the queen in column c.
- **Successors:** move one queen to another square in its column (8 × 7 = 56 neighbors).
- **h(n):** number of pairs of queens attacking each other (row or diagonal). Goal: h = 0.
- **Basic steepest-ascent:** move to the best neighbor; stop when no neighbor has a lower h
  (a local minimum of h, which is the same as a local maximum of −h). Ties are broken randomly (slide 7).
- **+ Sideways moves:** if the best neighbor has the same h, move anyway, up to 100 times (slide 14).
- **+ Random restart:** when stuck, start again from a random board (slides 15–17).

The benchmark reproduces the numbers from the lecture: about 14 % of boards solved with the basic
version and about 94 % with sideways moves. It also shows the expected number of steps,
`s + (1/p − 1)·f`.

## Graphics concepts

| Concept | Where |
|---|---|
| 3D modeling, VBO / index buffers | `ChessBoard.cpp` (interleaved VBO), `QueenModel.cpp` (lathe, VBO + IBO) |
| Hierarchical modeling | `QueenModel.cpp`: Queen → Body → Crown → Points[8] / Orb → Finial |
| Geometric transformations (GLM) | `Scene.cpp` queen model matrix `T · R · S`, `QueenModel.cpp` |
| Camera & perspective projection | `Camera.cpp`: `glm::lookAt`, `glm::perspective`, orbit (spherical coordinates), off-center NDC shift |
| Lighting, shading, materials | `Lighting.cpp`: point / directional / spot lights, attenuation, Phong materials, separate specular |
| Texture mapping | `Textures.cpp`: procedural marble (value noise + turbulence), wood loaded with DevIL, mipmaps, `GL_REPEAT`, `GL_MODULATE` |
| Shadows (stencil buffer) | `Shadows.cpp`: planar projection matrix `M = (P·L)I − L Pᵀ` + stencil test |
| Picking (ray casting) | `Picking.cpp`: `glm::unProject` near/far → ray ∩ board plane |
| Blending / transparency | heat-map, attack lines, UI panels |
| Animation | `Simulation.cpp`: smoothstep interpolation, jump arc, lean, restart animation |
| Interaction & events | `main.cpp`: keyboard, special keys, mouse, motion, wheel, pop-up menu, idle at 60 FPS |
| 2D overlay | `UI.cpp`: `gluOrtho2D`, buttons, chart of h, benchmark table |

## Project structure

```
src/
  Config.h            all tunable values (colors, speeds, limits, camera, lights)   shared
  main.cpp            window, GLUT callbacks, frame rendering order                  shared
  ViewOptions.h       on/off switches of the visual layers                           shared
  Camera.*            orbit camera, GLM matrices                                     Abood
  ChessBoard.*        board, frame, table VBOs, overlays, 3D text                    Abood
  QueenModel.*        hierarchical queen model                                       Abood
  Lighting.*          lights, light modes, materials                                 Abood
  Textures.*          procedural marble, DevIL wood, screenshots                     Abood
  Shadows.*           planar shadows with the stencil buffer                         Abood
  Scene.*             draws the world and the animated queens                        Abood
  HillClimbing.*      the search algorithm, recording, benchmark                     Khattab
  Simulation.*        state machine, playback, animation tracks                      Khattab
  Picking.*           mouse ray casting                                              Khattab
  Visualization.*     heat-map, best moves, attack lines, hover                      Khattab
  UI.*                buttons, panels, chart, banners, help                          Khattab
media/wood.jpg        wood texture (loaded with DevIL)
```

## Quick changes (all in `src/Config.h`)

| To change | Edit |
|---|---|
| Sideways limit | `SIDEWAYS_LIMIT` |
| Random ties on/off | `TIE_BREAK_RANDOM` |
| Restart with or without sideways | `RESTART_USES_SIDEWAYS` |
| Animation speed / jump height | `STEP_DURATION`, `HOP_HEIGHT` |
| Square / queen colors and materials | `LIGHT_SQUARE`, `DARK_SQUARE`, `MAT_QUEEN_*` |
| Light positions and spot angle | `SUN_DIRECTION`, `SPOT_POSITION`, `SPOT_CUTOFF` |
| Camera start position | `CAM_DEFAULT_*` |
| Queen smoothness / crown points | `QUEEN_SLICES`, `CROWN_POINTS` |
