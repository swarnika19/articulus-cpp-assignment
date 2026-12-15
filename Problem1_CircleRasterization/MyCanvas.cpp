#include "MyCanvas.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

MyCanvas::MyCanvas()
: _dragging(false)
, _hasCircle(false)
, _rasterized(false)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::resetResult()
{
    _grid.clear();
    _result = RasterResult();
    _circle = GridCircle();
    _hasCircle = false;
    _rasterized = false;
}

double MyCanvas::radiusTo(int mouseX, int mouseY) const
{
    // Radius stays floating point; the pixel position is converted to grid space first.
    return geom::distance(_circle.center, _mapper.canvasToGrid(geom::Point2(mouseX, mouseY)));
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) return;

    if (state == GLUT_DOWN) {
        resetResult();                                                   // new circle: back to initial state
        _circle.center = _mapper.canvasToGrid(geom::Point2(x, y));       // exact position, no snapping
        _circle.radius = 0.0;
        _hasCircle = true;
        _dragging = true;
        setStatus("Dragging... release the mouse button to rasterize.", false);
    } else if (_dragging) {                                              // GLUT_UP
        _circle.radius = radiusTo(x, y);
        _dragging = false;
        _result = CircleRasterizer::rasterize(_circle);
        for (std::size_t i = 0; i < _result.points.size(); ++i)
            _grid.setSelected(_result.points[i].col, _result.points[i].row, true);
        _rasterized = _result.valid;

        char buf[200];
        if (_result.valid) {
            std::snprintf(buf, sizeof(buf), "%d points highlighted | radius %.2f | inner %.2f | outer %.2f (grid units)",
                          _grid.selectedCount(), _circle.radius, _result.innerRadius, _result.outerRadius);
            setStatus(buf, false);
        } else {
            setStatus("No grid point is close enough to this circle (too small or outside the grid).", true);
        }
        std::cout << "Rasterized: " << _grid.selectedCount() << " points" << std::endl;
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_dragging) return;
    _circle.radius = radiusTo(x, y);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    if (key == 27) std::exit(0);   // ESC
}

void MyCanvas::drawOverlay()
{
    if (!_hasCircle) return;
    // Original (preview while dragging, final afterwards): thick blue.
    drawGridCircle(_circle, cfg::kColorBlue, cfg::kLineThick);
    if (_rasterized) {
        // Inner and outer circles around the same (unsnapped) center: thin red.
        drawGridCircle(GridCircle(_circle.center, _result.innerRadius), cfg::kColorRed, cfg::kLineThin);
        drawGridCircle(GridCircle(_circle.center, _result.outerRadius), cfg::kColorRed, cfg::kLineThin);
    }
}

std::string MyCanvas::helpText() const
{
    return "Left-drag: draw circle (press = center, drag = radius)   |   ESC: quit";
}
