#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cmath>
#include <cstddef>
#include <vector>

//! Small geometry toolbox shared by the rasterizer and the fitting modules.
//! None of these functions depend on OpenGL.
namespace geom {

const double kPi = 3.14159265358979323846;

//! 2D point / vector with double precision.
struct Point2 {
    double x, y;
    Point2() : x(0.0), y(0.0) {}
    Point2(double px, double py) : x(px), y(py) {}
};

//! Euclidean distance between two points.
double distance(const Point2& a, const Point2& b);

//! Arithmetic mean of a non-empty point set.
Point2 centroid(const std::vector<Point2>& pts);

//! Return the input with (near-)duplicate points removed. O(n log n).
std::vector<Point2> uniquePoints(const std::vector<Point2>& pts, double tolerance = 1e-9);

//! True when the value is neither NaN nor infinite.
bool isFinite(double v);

//! Solve the N x N system A x = b by Gaussian elimination with partial pivoting.
//! \return false if the matrix is singular or numerically singular (pivot below a relative
//!         tolerance of 1e-12 times the largest matrix entry); x is then left untouched.
template <std::size_t N>
bool solveLinearSystem(const double (&A)[N][N], const double (&b)[N], double (&x)[N])
{
    double m[N][N + 1];
    double maxAbs = 0.0;
    for (std::size_t i = 0; i < N; ++i) {
        for (std::size_t j = 0; j < N; ++j) {
            m[i][j] = A[i][j];
            if (std::fabs(A[i][j]) > maxAbs) maxAbs = std::fabs(A[i][j]);
        }
        m[i][N] = b[i];
    }
    const double tol = 1e-12 * maxAbs;
    if (maxAbs == 0.0) return false;

    for (std::size_t col = 0; col < N; ++col) {
        // Partial pivoting: bring the largest remaining entry of this column to the diagonal.
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < N; ++r)
            if (std::fabs(m[r][col]) > std::fabs(m[pivot][col])) pivot = r;
        if (std::fabs(m[pivot][col]) <= tol) return false;
        if (pivot != col)
            for (std::size_t c = 0; c <= N; ++c) { double t = m[col][c]; m[col][c] = m[pivot][c]; m[pivot][c] = t; }
        // Eliminate below the pivot.
        for (std::size_t r = col + 1; r < N; ++r) {
            const double f = m[r][col] / m[col][col];
            for (std::size_t c = col; c <= N; ++c) m[r][c] -= f * m[col][c];
        }
    }
    // Back substitution.
    double sol[N];
    for (std::size_t i = N; i-- > 0;) {
        double s = m[i][N];
        for (std::size_t j = i + 1; j < N; ++j) s -= m[i][j] * sol[j];
        sol[i] = s / m[i][i];
    }
    for (std::size_t i = 0; i < N; ++i) {
        if (!isFinite(sol[i])) return false;
        x[i] = sol[i];
    }
    return true;
}

} // namespace geom

#endif // GeometryUtils_h
