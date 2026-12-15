#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>

namespace {

int nearestIndex(double v)
{
    return static_cast<int>(std::floor(v + 0.5));
}

} // namespace

RasterResult CircleRasterizer::rasterize(const GridCircle& circle)
{
    RasterResult result;
    const double r = circle.radius;
    if (!geom::isFinite(r) || !geom::isFinite(circle.center.x) || !geom::isFinite(circle.center.y)
        || r < cfg::kMinRadius)
        return result;

    std::vector<bool> chosen(GridModel::count(), false);
    const double cx = circle.center.x;
    const double cy = circle.center.y;

    // Rows: left/right arcs, where |dx| >= |dy|.
    for (int row = 0; row < GridModel::rows(); ++row) {
        const double dy = row - cy;
        const double h2 = r * r - dy * dy;
        if (h2 < 0.0) continue;
        const double h = std::sqrt(h2);
        if (h < std::fabs(dy)) continue;
        for (int side = -1; side <= 1; side += 2) {
            const int col = nearestIndex(cx + side * h);
            if (GridModel::inRange(col, row)) chosen[row * GridModel::cols() + col] = true;
        }
    }
    // Columns: top/bottom arcs, where |dy| > |dx|.
    for (int col = 0; col < GridModel::cols(); ++col) {
        const double dx = col - cx;
        const double v2 = r * r - dx * dx;
        if (v2 < 0.0) continue;
        const double v = std::sqrt(v2);
        if (v <= std::fabs(dx)) continue;
        for (int side = -1; side <= 1; side += 2) {
            const int row = nearestIndex(cy + side * v);
            if (GridModel::inRange(col, row)) chosen[row * GridModel::cols() + col] = true;
        }
    }

    // Tiny circles can fall between grid lines and hit nothing; fall back to the single closest
    // point, accepted only if it respects the same half-step radial error bound.
    if (std::find(chosen.begin(), chosen.end(), true) == chosen.end()) {
        double bestErr = 0.5 + 1e-12;
        int bestIdx = -1;
        for (int row = 0; row < GridModel::rows(); ++row)
            for (int col = 0; col < GridModel::cols(); ++col) {
                const double err = std::fabs(geom::distance(circle.center, geom::Point2(col, row)) - r);
                if (err < bestErr) { bestErr = err; bestIdx = row * GridModel::cols() + col; }
            }
        if (bestIdx >= 0) chosen[bestIdx] = true;
    }

    double lo = 0.0, hi = 0.0;
    for (int row = 0; row < GridModel::rows(); ++row) {
        for (int col = 0; col < GridModel::cols(); ++col) {
            if (!chosen[row * GridModel::cols() + col]) continue;
            const double d = geom::distance(circle.center, geom::Point2(col, row));
            if (result.points.empty()) { lo = hi = d; }
            lo = std::min(lo, d);
            hi = std::max(hi, d);
            result.points.push_back(GridPoint(col, row));
        }
    }
    if (result.points.empty()) return result;

    // Inner / outer circles: tightest annulus around the center that contains every chosen point.
    result.valid = true;
    result.innerRadius = lo;
    result.outerRadius = hi;
    return result;
}
