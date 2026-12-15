#ifndef MyCanvas_h
#define MyCanvas_h

#include "GridCanvas.h"
#include "CircleRasterizer.h"

//! Problem 1 - circle rasterization.
//! Press left button = circle center (exact, never snapped); drag = radius;
//! release = highlight the nearest grid points and show the inner / outer circles.
class MyCanvas : public GridCanvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

protected:
    void drawOverlay() override;
    std::string helpText() const override;

private:
    //! Forget the previous circle and return the grid to its initial (all gray) state.
    void resetResult();
    //! Radius (grid units) between the stored center and a mouse position.
    double radiusTo(int mouseX, int mouseY) const;

    bool _dragging;         //!< Left button currently held.
    bool _hasCircle;        //!< A circle (preview or final) exists.
    bool _rasterized;       //!< Rasterization result is available.
    GridCircle _circle;     //!< User circle in grid units.
    RasterResult _result;
};

#endif // MyCanvas_h
