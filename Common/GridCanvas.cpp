#include "GridCanvas.h"
#include <cmath>

GridCanvas::GridCanvas()
: _statusIsError(false)
{
}

GridCanvas::~GridCanvas()
{
}

void GridCanvas::display()
{
    clear();
    _mapper.update(_width, _height);   // keeps the grid centered after window resizes
    drawGridPoints();
    drawOverlay();
    drawStatusArea();
    swapBuffers();
}

void GridCanvas::drawGridPoints()
{
    // Unselected points first, selected ones on top so they are never hidden.
    for (int row = 0; row < GridModel::rows(); ++row) {
        for (int col = 0; col < GridModel::cols(); ++col) {
            if (_grid.isSelected(col, row)) continue;
            const geom::Point2 p = _mapper.gridToCanvas(geom::Point2(col, row));
            drawPoint(p.x, p.y, cfg::kPointSizeGray, cfg::kColorGray);
        }
    }
    for (int row = 0; row < GridModel::rows(); ++row) {
        for (int col = 0; col < GridModel::cols(); ++col) {
            if (!_grid.isSelected(col, row)) continue;
            const geom::Point2 p = _mapper.gridToCanvas(geom::Point2(col, row));
            drawPoint(p.x, p.y, cfg::kPointSizeSelected, cfg::kColorBlue);
        }
    }
}

void GridCanvas::drawStatusArea()
{
    const double x = 12.0;
    const double bottom = static_cast<double>(_height);
    drawText(x, bottom - 12.0 - cfg::kStatusLineHeight, _status, _statusIsError ? cfg::kColorRed : cfg::kColorText);
    drawText(x, bottom - 12.0, helpText(), cfg::kColorGray);
}

bool GridCanvas::pickGridPoint(int mouseX, int mouseY, GridPoint& picked) const
{
    // Nearest lattice point by rounding the continuous grid coordinate: O(1) instead of a scan.
    const geom::Point2 g = _mapper.canvasToGrid(geom::Point2(mouseX, mouseY));
    const int col = static_cast<int>(std::floor(g.x + 0.5));
    const int row = static_cast<int>(std::floor(g.y + 0.5));
    if (!GridModel::inRange(col, row)) return false;
    if (geom::distance(g, geom::Point2(col, row)) > cfg::kPickRadius) return false;
    picked = GridPoint(col, row);
    return true;
}

void GridCanvas::setStatus(const std::string& text, bool isError)
{
    _status = text;
    _statusIsError = isError;
}

void GridCanvas::drawGridCircle(const GridCircle& circle, const Color& color, float lineWidth)
{
    const geom::Point2 c = _mapper.gridToCanvas(circle.center);
    drawCircle(c.x, c.y, _mapper.gridLengthToCanvas(circle.radius), color, lineWidth);
}

void GridCanvas::drawGridEllipse(const geom::Point2& center, double semiMajor, double semiMinor, double angle,
                                 const Color& color, float lineWidth)
{
    const geom::Point2 c = _mapper.gridToCanvas(center);
    drawEllipse(c.x, c.y, _mapper.gridLengthToCanvas(semiMajor), _mapper.gridLengthToCanvas(semiMinor),
                angle, color, lineWidth);
}
