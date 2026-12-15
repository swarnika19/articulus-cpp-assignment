# Testing Report

Environment: Linux, g++ (C++11, `-Wall -Wextra`, no warnings), freeglut + Mesa software rendering under Xvfb; mouse/keyboard driven with `xdotool`. Automated math tests: `UnitTests` (38/38 passed). Screenshots are in `Documentation/Screenshots/`.

| Test | Expected result | Actual result | Status |
|---|---|---|---|
| Application startup (P1, P2) | 20×20 gray grid | 400 gray points, centered (`Initial_Grid_*.png`) | Pass |
| Circle drag | Thick blue preview updates | Preview follows the mouse (`Problem1_Dragging_Preview.png`) | Pass |
| Circle rasterization | Nearest points blue, original thick blue, inner/outer thin red | 31 points for r=5.65; inner 5.16, outer 6.14 (`Circle_Rasterization.png`) | Pass |
| Center not snapped | Center equals mouse-down position | Circles centered on the click, not on a grid point | Pass |
| Problem 1 reset | New drag returns grid to gray first | Previous circle and points removed (`Problem1_Second_Circle_Resets.png`) | Pass |
| Small / zero / outside circles | No crash, message | Unit tests: empty result, no crash | Pass |
| Point selection | Click toggles blue/gray | Toggles both ways (`Selected_Points.png`) | Pass |
| Best-fit circle (G) | Circle through the points | 8 lattice points of r=5 → center (10,10), r=5.00, RMS 0 (`Best_Fit_Circle.png`) | Pass |
| Clear (C) | Grid and fitted shapes reset | All gray, shapes removed | Pass |
| No points + G | Message, no crash | "No points selected…" | Pass |
| Two points + G | Message | "Not enough distinct points…" (`Problem2_Invalid_Two_Points.png`) | Pass |
| Three collinear + G | Rejected | "Points are collinear…" (`Problem2_Invalid_Collinear.png`) | Pass |
| Repeated points | Counted once | Unit test | Pass |
| Nearly collinear | Detected | Unit test | Pass |
| Repeated fitting | Works after C | Several G/E/C cycles correct | Pass |
| Ellipse (E): horizontal, vertical, rotated, nearly circular, 5 points, partial arc, collinear | Exact parameters / rejection | Unit tests recover center, axes, angle to 1e‑6 (`Best_Fit_Ellipse.png`) | Pass |
| Invalid input overall | No crash | No crash in any case | Pass |

**Not tested:** compilation with MSVC on Windows (not available in my environment).
