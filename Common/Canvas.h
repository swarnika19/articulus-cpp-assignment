#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#ifdef _WIN32
#include "glut.h"
#else
#include <GL/glut.h>
#endif
#include "Color.h"

//! Canvas represents a 2D window with built-in support for drawing points and circles, as well as
//! receiving and processing window refresh, window resize, mouse input, and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
//!
//! Extensions over the supplied skeleton: mouse-motion events (drag support), sub-pixel circles
//! and ellipses with a line width, variable point size and bitmap text.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse input events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive mouse-motion events while any mouse button is held down (dragging).
    //! The default implementation ignores them.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y);
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a point with sub-pixel position and an explicit size (diameter in pixels).
    void drawPoint(double cx, double cy, float size, const Color& color);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle with floating point center/radius and an explicit line width in pixels.
    void drawCircle(double cx, double cy, double radius, const Color& color, float lineWidth);
    //! Draw an ellipse (semi-axes a along the rotated X direction, b perpendicular) rotated by
    //! \p angle radians (canvas orientation, Y down) around its center.
    void drawEllipse(double cx, double cy, double a, double b, double angle, const Color& color, float lineWidth);
    //! Draw a line of bitmap text whose baseline starts at (x,y) in canvas pixels.
    void drawText(double x, double y, const std::string& text, const Color& color);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
