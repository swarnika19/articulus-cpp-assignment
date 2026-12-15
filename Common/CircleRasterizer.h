#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <vector>
#include "GeometryUtils.h"
#include "GridModel.h"

//! A circle expressed in GRID units (not pixels).
struct GridCircle {
    geom::Point2 center;
    double radius;
    GridCircle() : radius(0.0) {}
    GridCircle(const geom::Point2& c, double r) : center(c), radius(r) {}
};

//! Outcome of rasterizing a circle onto the grid.
struct RasterResult {
    std::vector<GridPoint> points;  //!< Grid points that best represent the circumference.
    bool valid;                     //!< False if nothing could be rasterized (r ~ 0 or no hits).
    double innerRadius;             //!< Min distance from the circle center to a chosen point.
    double outerRadius;             //!< Max distance from the circle center to a chosen point.
    RasterResult() : valid(false), innerRadius(0.0), outerRadius(0.0) {}
};

//! Problem 1: picks the grid points that best approximate a user drawn circle.
//!
//! Strategy ("axis-major nearest point"): a circle is easiest to walk along its major axis.
//!  - On the left/right parts (|dx| >= |dy|) the circle is a function x(y). For every grid
//!    ROW we compute both intersections of the circle with that row and take the nearest
//!    grid column.
//!  - On the top/bottom parts (|dy| > |dx|) we do the same per grid COLUMN.
//! The radial error of every chosen point is at most half a grid step, there are no gaps in
//! the outline and nothing inside the circle is selected. Cost: O(rows + cols), not O(400).
class CircleRasterizer
{
public:
    static RasterResult rasterize(const GridCircle& circle);
};

#endif // CircleRasterizer_h
