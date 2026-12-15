#include "GeometryUtils.h"
#include <algorithm>

namespace geom {

double distance(const Point2& a, const Point2& b)
{
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

Point2 centroid(const std::vector<Point2>& pts)
{
    double sx = 0.0, sy = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) { sx += pts[i].x; sy += pts[i].y; }
    const double n = static_cast<double>(pts.size());
    return Point2(sx / n, sy / n);
}

static bool lessXY(const Point2& a, const Point2& b)
{
    return a.x < b.x || (a.x == b.x && a.y < b.y);
}

std::vector<Point2> uniquePoints(const std::vector<Point2>& pts, double tolerance)
{
    std::vector<Point2> sorted(pts);
    std::sort(sorted.begin(), sorted.end(), lessXY);
    std::vector<Point2> out;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        // Sorted order puts duplicates next to each other, so only the last kept point is checked.
        if (!out.empty() && std::fabs(out.back().x - sorted[i].x) <= tolerance
            && std::fabs(out.back().y - sorted[i].y) <= tolerance)
            continue;
        out.push_back(sorted[i]);
    }
    return out;
}

bool isFinite(double v)
{
    return v == v && v - v == 0.0;
}

} // namespace geom
