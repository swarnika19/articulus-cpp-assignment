#include "MyCanvas.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>

MyCanvas::MyCanvas()
: _showCircle(false)
, _showEllipse(false)
{
    setStatus("Click grid points to select them, then press G (circle) or E (ellipse).", false);
}

MyCanvas::~MyCanvas()
{
}

std::vector<geom::Point2> MyCanvas::selectedCoordinates() const
{
    const std::vector<GridPoint> sel = _grid.selectedPoints();
    std::vector<geom::Point2> pts;
    pts.reserve(sel.size());
    for (std::size_t i = 0; i < sel.size(); ++i) pts.push_back(geom::Point2(sel[i].col, sel[i].row));
    return pts;
}

void MyCanvas::clearFits()
{
    _showCircle = false;
    _showEllipse = false;
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    GridPoint p;
    if (pickGridPoint(x, y, p)) {
        _grid.toggle(p.col, p.row);
        clearFits();
        char buf[100];
        std::snprintf(buf, sizeof(buf), "%d point(s) selected.", _grid.selectedCount());
        setStatus(buf, false);
        refresh();
    }
}

void MyCanvas::generateCircle()
{
    _circle = CircleFitter::fit(selectedCoordinates());
    _showCircle = _circle.ok();
    if (_circle.ok()) {
        char buf[200];
        std::snprintf(buf, sizeof(buf), "Best-fit circle: center (%.2f, %.2f), radius %.2f, RMS error %.3f (grid units)",
                      _circle.center.x, _circle.center.y, _circle.radius, _circle.rmsError);
        setStatus(buf, false);
        std::cout << buf << std::endl;
    } else {
        setStatus(fitStatusMessage(_circle.status), true);
        std::cout << "Circle fit failed: " << fitStatusMessage(_circle.status) << std::endl;
    }
}

void MyCanvas::generateEllipse()
{
    _ellipse = EllipseFitter::fit(selectedCoordinates());
    _showEllipse = _ellipse.ok();
    if (_ellipse.ok()) {
        char buf[220];
        std::snprintf(buf, sizeof(buf), "Best-fit ellipse: center (%.2f, %.2f), axes %.2f x %.2f, angle %.1f deg",
                      _ellipse.center.x, _ellipse.center.y, _ellipse.semiMajor, _ellipse.semiMinor,
                      _ellipse.angle * 180.0 / geom::kPi);
        setStatus(buf, false);
        std::cout << buf << std::endl;
    } else {
        std::string msg = fitStatusMessage(_ellipse.status);
        if (_ellipse.status == FIT_TOO_FEW_POINTS) msg = "Ellipse needs at least 5 distinct points.";
        setStatus(msg, true);
        std::cout << "Ellipse fit failed: " << msg << std::endl;
    }
}

void MyCanvas::onKeyboard(unsigned char key, int, int)
{
    switch (key) {
    case 'g': case 'G':
        generateCircle();
        break;
    case 'e': case 'E':
        generateEllipse();
        break;
    case 'c': case 'C':
        _grid.clear();
        clearFits();
        setStatus("Grid cleared.", false);
        break;
    case 27: // ESC
        std::exit(0);
    default:
        return;
    }
    refresh();
}

void MyCanvas::drawOverlay()
{
    if (_showCircle)
        drawGridCircle(GridCircle(_circle.center, _circle.radius), cfg::kColorRed, cfg::kLineThick * 0.7f);
    if (_showEllipse)
        drawGridEllipse(_ellipse.center, _ellipse.semiMajor, _ellipse.semiMinor, _ellipse.angle,
                        cfg::kColorGreen, cfg::kLineThick * 0.7f);
}

std::string MyCanvas::helpText() const
{
    return "Click: select/deselect   |   G: best-fit circle (red)   |   E: best-fit ellipse (green)   |   C: clear   |   ESC: quit";
}
