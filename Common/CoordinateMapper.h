#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"

//! Converts between the two coordinate spaces of the applications:
//!  - canvas space: pixels, origin top-left, Y pointing down;
//!  - grid space:   logical units, point (col,row) sits at (col,row), spacing = 1.
//! The grid is square and centered in the canvas, so the mapping is a uniform scale plus a
//! translation (no flip, no rotation). Positions are NOT snapped: grid space is continuous.
class CoordinateMapper
{
public:
    CoordinateMapper();

    //! Recompute the layout for a new canvas size (call on every redraw / resize).
    void update(double canvasWidth, double canvasHeight);

    geom::Point2 gridToCanvas(const geom::Point2& g) const;
    geom::Point2 canvasToGrid(const geom::Point2& c) const;
    //! Convert a length between the two spaces.
    double gridLengthToCanvas(double len) const { return len * _spacing; }
    double canvasLengthToGrid(double len) const { return len / _spacing; }
    //! Pixel distance between neighbouring grid points.
    double spacing() const { return _spacing; }

private:
    double _originX;
    double _originY;
    double _spacing;
};

#endif // CoordinateMapper_h
