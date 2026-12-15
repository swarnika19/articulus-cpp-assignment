#ifndef GridCanvas_h
#define GridCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GridModel.h"

//! Shared base of both applications: owns the grid model and the coordinate mapper, draws the
//! grid and a status area, and provides picking. Derived classes add the problem specific
//! interaction and draw their shapes in drawOverlay().
//!
//! Render order (every redraw): clear -> grid (gray + blue points) -> overlay shapes -> text.
class GridCanvas : public Canvas
{
public:
    GridCanvas();
    virtual ~GridCanvas();
    //! Template method implementing the fixed render sequence.
    void display() override;

protected:
    //! Draw the problem specific shapes (circles, ellipses) on top of the grid.
    virtual void drawOverlay() = 0;
    //! One line of usage help shown at the bottom of the window.
    virtual std::string helpText() const = 0;

    //! Find the grid point nearest to a mouse position.
    //! \return true and the point if the click is within cfg::kPickRadius of a grid point.
    bool pickGridPoint(int mouseX, int mouseY, GridPoint& picked) const;
    //! Set the message line (red when \p isError).
    void setStatus(const std::string& text, bool isError);

    //! Draw shapes given in GRID units; conversion to pixels happens here only.
    void drawGridCircle(const GridCircle& circle, const Color& color, float lineWidth);
    void drawGridEllipse(const geom::Point2& center, double semiMajor, double semiMinor, double angle,
                         const Color& color, float lineWidth);

    GridModel _grid;
    CoordinateMapper _mapper;

private:
    void drawGridPoints();
    void drawStatusArea();

    std::string _status;
    bool _statusIsError;
};

#endif // GridCanvas_h
