#include "CoordinateMapper.h"
#include "Config.h"
#include <algorithm>

CoordinateMapper::CoordinateMapper()
: _originX(0.0)
, _originY(0.0)
, _spacing(1.0)
{
    update(cfg::kWindowWidth, cfg::kWindowHeight);
}

void CoordinateMapper::update(double canvasWidth, double canvasHeight)
{
    const double usable = std::min(canvasWidth, canvasHeight) - 2.0 * cfg::kCanvasMargin;
    // The grid spans (N-1) gaps; the spacing is never allowed to collapse to zero.
    _spacing = std::max(1.0, usable / (std::max(cfg::kGridCols, cfg::kGridRows) - 1));
    _originX = (canvasWidth - _spacing * (cfg::kGridCols - 1)) * 0.5;
    _originY = (canvasHeight - _spacing * (cfg::kGridRows - 1)) * 0.5;
}

geom::Point2 CoordinateMapper::gridToCanvas(const geom::Point2& g) const
{
    return geom::Point2(_originX + g.x * _spacing, _originY + g.y * _spacing);
}

geom::Point2 CoordinateMapper::canvasToGrid(const geom::Point2& c) const
{
    return geom::Point2((c.x - _originX) / _spacing, (c.y - _originY) / _spacing);
}
