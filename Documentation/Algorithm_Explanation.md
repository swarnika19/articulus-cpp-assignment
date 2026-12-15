# Algorithm Explanation

## Shared foundation

**Grid generation.** `GridModel` stores the 20×20 selection flags (400 booleans, row-major). It knows only logical `(col,row)` positions.

**Coordinate mapping.** `CoordinateMapper` maps grid space (point `(c,r)` at `(c,r)`, spacing 1) to canvas pixels: `spacing = (min(W,H) − 2·margin)/19`, origin chosen so the grid is centered. It is recomputed on every redraw, so resizing works. Mouse positions are converted to *continuous* grid coordinates – nothing is snapped.

**Picking (Problem 2).** `round()` of the continuous grid coordinate gives the nearest lattice point in O(1); the click is accepted only if it is within 0.4 grid units of it.

## Problem 1 – Circle rasterization

1. Mouse down: center = exact mouse position converted to grid space; grid and results reset.
2. Mouse motion (new `glutMotionFunc` forwarding): radius `r = sqrt(dx²+dy²)` in grid units, kept as `double`.
3. Mouse up: rasterize, highlight points, compute inner/outer radii.

**What "nearest point" means.** A point is a good representative if its radial error `|d − r|` is small *and* the set forms a gap-free outline. Taking everything within a tolerance gives thick, uneven rings, so instead the circle is walked along its major axis (like Bresenham, but for a real-valued circle):

* For every grid row `y`: `h = sqrt(r² − (y−cy)²)`. The circle crosses the row at `cx ± h`. If `h ≥ |y−cy|` (arc steeper than 45°) choose the nearest column `round(cx ± h)`.
* For every grid column `x`: symmetric, for the flatter top/bottom arcs, choose `round(cy ± v)`.

Each arc piece is handled in the direction where the lattice is dense relative to the arc, so the radial error of every chosen point is ≤ 0.5 grid step and consecutive points touch (8-neighbourhood). Duplicates (tangent rows, 45° overlap) are merged by a flag array. Points outside the grid are skipped. If a tiny circle hits no row/column, the single closest point is used when its error ≤ 0.5; otherwise the result is empty (reported, no crash). Radius 0 / NaN / infinite → empty.
Complexity O(rows + cols) = O(40) instead of O(400) for the "scan everything" approach.

**Inner and outer circle.** With the same (unsnapped) center: `r_inner = min d_i`, `r_outer = max d_i` over the chosen points – the tightest annulus around the center that contains all highlighted points. The original radius always lies between them (up to half a step).

**Drawing.** Thick (3.5 px) blue original, thin (1.3 px) red inner/outer, blue enlarged highlighted points, gray others. Line width is set around each draw call and restored.

## Problem 2 – Best-fit circle

**Selection.** Click toggles the nearest point; `G` gathers the selected points, `C` clears everything.

**Model.** Circle `(x−a)²+(y−b)²=r²` ⇔ `x²+y²+Ax+By+C=0` with `a=−A/2, b=−B/2, r²=A²/4+B²/4−C`.

**Stage 1 – algebraic least squares.** Minimise `Σ(zᵢ + Axᵢ + Byᵢ + C)²`, `z=x²+y²`. Setting the derivatives to zero gives the 3×3 normal equations

```
[Σx²  Σxy  Σx] [A]     [−Σxz]
[Σxy  Σy²  Σy] [B] = − [−Σyz]   (right side: −Σxz, −Σyz, −Σz)
[Σx   Σy   n ] [C]
```

solved by **Gaussian elimination with partial pivoting** (`geom::solveLinearSystem`, pivot below 1e‑12·max|entry| ⇒ singular). Points are first moved to their centroid and scaled to unit size for numerical stability.

**Stage 2 – geometric refinement.** The algebraic fit is biased on short arcs, so a few Gauss–Newton steps minimise `Σ(dᵢ − r)²` over `(a,b,r)`; each step solves a 3×3 system with the same solver and uses step-halving so the error can never increase.

**Invalid input.**

| Input | Result |
|---|---|
| 0 points | "No points selected" |
| 1–2 points (duplicates count once) | "Not enough distinct points" |
| collinear (covariance eigenvalue ratio < 1e‑12) | rejected |
| almost collinear (ratio < 1e‑6, singular system, r > 1e4·extent) | rejected as unstable |
| r² ≤ 0 or NaN/Inf | degenerate, rejected |

## Extra credit – Best-fit ellipse (E key)

Conic `Ax²+Bxy+Cy²+Dx+Ey+F=0`. Direct least squares (Fitzgibbon et al.) minimises `|Da|²` subject to `4AC−B²=1`, which guarantees an ellipse. Halir–Flusser's stable form splits `D=[D₁|D₂]` (quadratic / linear terms):
`S₁=D₁ᵀD₁, S₂=D₁ᵀD₂, S₃=D₂ᵀD₂`, `T=−S₃⁻¹S₂ᵀ`, `M=C₁⁻¹(S₁+S₂T)`. The solution `a₁` is the eigenvector of the 3×3 matrix `M` with `4a₁a₃−a₂²>0`. Eigenvalues come from the characteristic cubic (closed form + Newton polish), eigenvectors from cross products of rows of `M−λI`; `a₂=Ta₁`. The conic is converted to center `(x₀,y₀)`, principal angle `½·atan2(B,A−C)`, and semi-axes `sqrt(−F′/λ)`; major/minor and angle are normalised. Needs ≥5 distinct, non-collinear points. Drawn as a rotated 72+-segment line loop (`Canvas::drawEllipse`).

## Complexity

| Operation | Cost |
|---|---|
| Render grid | O(400) |
| Pick point | O(1) |
| Rasterize circle | O(rows+cols) (+O(400) only in the tiny-circle fallback) |
| Inner/outer | O(k) |
| Circle fit | O(n) sums + O(1) solve; refinement O(n·iterations) |
| Ellipse fit | O(n) sums + O(1) closed-form solve |
