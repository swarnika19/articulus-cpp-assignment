#ifndef MyCanvas_h
#define MyCanvas_h

#include "GridCanvas.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

//! Problem 2 - best-fit circle (plus extra-credit best-fit ellipse).
//! Click grid points to toggle them blue/gray.
//!   G = best-fit circle, E = best-fit ellipse (extra credit), C = clear, ESC = quit.
class MyCanvas : public GridCanvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

protected:
    void drawOverlay() override;
    std::string helpText() const override;

private:
    //! Collect the selected points as geometry input (grid units).
    std::vector<geom::Point2> selectedCoordinates() const;
    void generateCircle();
    void generateEllipse();
    //! Remove fitted shapes (they become stale as soon as the selection changes).
    void clearFits();

    bool _showCircle;
    bool _showEllipse;
    CircleFit _circle;
    EllipseFit _ellipse;
};

#endif // MyCanvas_h
