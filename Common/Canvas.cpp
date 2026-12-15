#include "Canvas.h"
#include <algorithm>
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::onMouseMotion(int, int)
{
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    cy = _height - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, cy + 0.5f);
    glEnd();
}

void Canvas::drawPoint(double cx, double cy, float size, const Color& color)
{
    GLfloat previousSize = 1.0f;
    glGetFloatv(GL_POINT_SIZE, &previousSize);
    glPointSize(size);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_POINTS);
    glVertex2d(cx + 0.5, (_height - cy) + 0.5);
    glEnd();
    glPointSize(previousSize);
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    GLfloat currentWidth = 1.0f;
    glGetFloatv(GL_LINE_WIDTH, &currentWidth);
    drawEllipse(cx, cy, radius, radius, 0.0, Color(red, green, blue), currentWidth);
}

void Canvas::drawCircle(double cx, double cy, double radius, const Color& color, float lineWidth)
{
    drawEllipse(cx, cy, radius, radius, 0.0, color, lineWidth);
}

void Canvas::drawEllipse(double cx, double cy, double a, double b, double angle, const Color& color, float lineWidth)
{
    static const double kPi = 3.14159265358979323846;
    static const int kMinSlices = 72;
    static const int kMaxSlices = 720;
    // Larger shapes get more segments so they stay smooth.
    const int slices = std::max(kMinSlices, std::min(kMaxSlices, static_cast<int>(std::max(a, b) * 0.75)));
    const double ca = std::cos(angle), sa = std::sin(angle);

    GLfloat previousWidth = 1.0f;
    glGetFloatv(GL_LINE_WIDTH, &previousWidth);
    glLineWidth(lineWidth);
    glColor3ub(color.r, color.g, color.b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < slices; ++i) {
        const double t = 2.0 * kPi * i / slices;
        const double ex = a * std::cos(t), ey = b * std::sin(t);
        const double x = cx + ex * ca - ey * sa;
        const double y = cy + ex * sa + ey * ca;
        glVertex2d(x + 0.5, (_height - y) + 0.5);
    }
    glEnd();
    glLineWidth(previousWidth);
}

void Canvas::drawText(double x, double y, const std::string& text, const Color& color)
{
    glColor3ub(color.r, color.g, color.b);
    glRasterPos2d(x + 0.5, (_height - y) + 0.5);
    for (std::size_t i = 0; i < text.size(); ++i)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, static_cast<unsigned char>(text[i]));
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

//! GLUT forwards mouse movement made while a button is held (dragging) to the canvas.
void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat pointSize = 10.0f;
    static const GLfloat lineWidth = 1.3f;
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(pointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(lineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
