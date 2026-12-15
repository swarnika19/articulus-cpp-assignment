#include "MyCanvas.h"

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();   // ownership passes to the Canvas singleton
    canvas->create(cfg::kWindowWidth, cfg::kWindowHeight, "Problem 1 - Circle Rasterization");
    glutMainLoop();
    return 0;
}
