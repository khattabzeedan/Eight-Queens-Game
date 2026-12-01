# Eight Queens: Interactive 3D Hill Climbing Visualizer

Computer Graphics Project 2026, Dr. Hasan Alhajhamad

| Member | ID | Part |
|---|---|---|
| Abood Aqel | 202313199 | Scene & Graphics (`Scene.cpp`) |
| Khattab Zeedan | 202310229 | Algorithm & Interaction (`Search.*`, `Interface.cpp`) |

A C++ / FreeGLUT program that compares two local-search algorithms on the Eight Queens problem
on a 3D crystal board. Both algorithms start from **the same board**:

- **Basic:** steepest-ascent hill climbing. It moves to the best neighbor and stops when no neighbor
  has a lower h, which is usually a **local minimum**.
- **Developed:** Random Restart + Sideways moves. It may move to a neighbor with the **same** h,
  up to 100 times in a row. If it is still stuck, it starts again from a new random board. It always reaches the
  **global minimum** (h = 0).

h = number of pairs of queens that attack each other.

## Run (Windows, VS Code, MSYS2 UCRT64)

1. Install once, in the MSYS2 UCRT64 terminal:
   `pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-freeglut mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm`
2. Open the folder in VS Code (the folder that contains `src`, `media` and `.vscode`).
3. Press **Ctrl + Shift + B**. Or double-click `build.bat`.

## Use

Click squares to place one queen per column (click a queen again to remove it), or press **Random**.
Press **Run**, then choose **Basic** or **Developed** and step with **Prev** / **Next** / **Play**.
**Edit** goes back to the board. **Reset** restarts the replay. **Slower** and **Faster** change the speed.
Drag to orbit the camera, and use the wheel to zoom.

The chart at the bottom shows h for every step of both algorithms, drawn upside down:
higher = fewer attacks. The Basic curve stops on a small hill (local minimum), and the Developed curve reaches the top (h = 0).

## Graphics concepts

| Concept | Where |
|---|---|
| Hierarchical modeling | `Scene.cpp` `queenModel()`: base → body → collar → crown → 8 points + orb |
| Transformations, GLM | queen model matrix, `glm::lookAt`, `glm::perspective`, shadow matrix |
| Camera & projection | orbit camera (spherical coordinates) + zoom |
| Lighting & materials | key point light + blue directional fill, Phong materials, separate specular |
| Texture mapping | procedural crystal texture with mipmaps |
| Stencil buffer | mirror reflection of the queens in the board, planar shadow of the board |
| Blending & fog | translucent crystal squares, attack lines, fog |
| Picking | `glm::unProject` ray ∩ board plane |
| Animation | smoothstep glide + jump arc for every queen move and restart |
| Interaction | mouse buttons, drag, wheel, keyboard (Enter, Space, N, R, Esc) |
| Sound | `PlaySound` (Windows built-in) for moves, restarts and results |

## Files

```
src/Search.h, Search.cpp   algorithm (Basic and Developed), records every step   Khattab
src/Scene.cpp              board, queens, lights, reflection, shadow, camera      Abood
src/Interface.cpp          buttons, information panel, chart, sound               Khattab
src/App.h, main.cpp        shared state, GLUT callbacks, playback, animation      shared
media/*.wav                sounds
```

The whole program is under 500 lines.
