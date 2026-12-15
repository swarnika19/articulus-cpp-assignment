#ifndef Color_h
#define Color_h

//! Simple 8-bit RGB color (kept free of any OpenGL dependency).
struct Color {
    unsigned char r, g, b;
    Color(unsigned char red = 0, unsigned char green = 0, unsigned char blue = 0)
        : r(red), g(green), b(blue) {}
};

#endif // Color_h
