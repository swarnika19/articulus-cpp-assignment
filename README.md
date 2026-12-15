# Articulus C++ Assignment – Circle Rasterization & Best-Fit Circle / Ellipse

**Candidate:** Swarnikkaa  
**Environment:** Windows, Visual Studio 2013 or newer (project retargets automatically), OpenGL + GLUT (supplied `glut32`), C++11, no third-party libraries.

## What is included

| Project | What it does |
|---|---|
| `Problem1` | 20×20 grid; drag a circle; nearest grid points turn blue; original (thick blue) + inner/outer (thin red) circles |
| `Problem2` | 20×20 grid; click to select; **G** best-fit circle; **C** clear; **E** best-fit ellipse (extra credit) |
| `UnitTests` | Console tests for the math (38 checks) |

## Build and run (Windows)

1. Open `Articulus.sln` in Visual Studio. If asked, accept **Retarget Solution** (any installed toolset / Windows SDK).
2. Choose **Win32** (the supplied `glut32.lib` is 32-bit) and **Debug** or **Release**.
3. **Build → Build Solution** (F7). `glut32.dll` is copied next to the executables automatically.
4. Run: right-click `Problem1` or `Problem2` → *Set as Startup Project* → F5, or start `bin\<Config>\Problem1.exe` / `Problem2.exe`.

Command line alternative: `build_windows.bat` (from a VS Developer Command Prompt).  
Linux/macOS: install `cmake`, `freeglut` and GLU dev packages, then `./build_linux.sh`.

## Controls

**Problem 1** – hold the left mouse button to set the circle center (exact, not snapped) and drag to set the radius; release to rasterize. Dragging again resets everything. `ESC` quits.

**Problem 2** – left click toggles a point blue/gray · `G` best-fit circle (red) · `E` best-fit ellipse (green, ≥5 points) · `C` clear · `ESC` quit. Invalid input (0–2 points, collinear, …) shows a red message instead of a shape. Changing the selection removes the (now stale) fitted shapes.

## Design

```
Canvas (skeleton, extended)  ←  GridCanvas (grid, picking, status, render order)  ←  MyCanvas (per problem)
GridModel · CoordinateMapper · GeometryUtils · Config   (shared, no OpenGL)
CircleRasterizer (P1) · CircleFitter (P2) · EllipseFitter (extra)   (pure math, no OpenGL)
```

* Skeleton extensions: mouse-motion callback (`glutMotionFunc` → `Canvas::onMouseMotion`), sub-pixel circle/ellipse drawing with line width, point size, text.
* Canvas space (pixels) and grid space (logical units) are separate; `CoordinateMapper` is the only place that converts. All shapes are stored in grid units, so they stay correct when the window is resized.
* All constants (grid size, margins, colors, line widths, pick radius) live in `Common/Config.h`.

## Algorithms (details in `Documentation/Algorithm_Explanation.md`)

* **Rasterization:** for each grid row/column intersect the circle with that line and pick the nearest lattice point along the major axis – O(rows+cols), radial error ≤ 0.5 grid step, no gaps, no interior points. Inner/outer radii = min/max distance from the (unsnapped) center to the chosen points.
* **Best-fit circle:** Kasa algebraic least squares → 3×3 normal equations → Gaussian elimination with partial pivoting; then Gauss–Newton refinement of the geometric error.
* **Best-fit ellipse:** direct least squares (Fitzgibbon / Halir–Flusser), closed-form 3×3 eigen-solution, conversion to center, axes and angle.

## Known limitations

* Win32 only on Windows because the supplied `glut32.lib` is 32-bit.
* Ellipse needs ≥5 distinct points; points on a straight line or almost on one are rejected.
* Radii are in grid units in the status text; the window can be resized, but a very small window clamps the grid spacing to 1 px.
* Developed and verified on Linux with freeglut (see `Documentation/Testing_Report.md`); the Visual Studio files follow the supplied project settings but could not be compiled on Windows in my environment.
