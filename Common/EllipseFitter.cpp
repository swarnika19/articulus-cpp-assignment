#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>

namespace {

typedef double Vec3[3];
typedef double Mat3[3][3];

const double kCollinearRatio = 1e-12;
const double kNearlyCollinearRatio = 1e-8;

void cross(const double* a, const double* b, double* out)
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

double norm3(const double* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

//! Real roots of x^3 + c2 x^2 + c1 x + c0 = 0 (closed form, polished with Newton steps).
int realCubicRoots(double c2, double c1, double c0, double* roots)
{
    const double p = c1 - c2 * c2 / 3.0;
    const double q = 2.0 * c2 * c2 * c2 / 27.0 - c2 * c1 / 3.0 + c0;
    const double disc = q * q / 4.0 + p * p * p / 27.0;
    int n = 0;
    if (p >= 0.0 || disc > 0.0) {
        const double s = std::sqrt(std::max(disc, 0.0));
        roots[n++] = std::cbrt(-q / 2.0 + s) + std::cbrt(-q / 2.0 - s) - c2 / 3.0;
    } else {
        const double m = 2.0 * std::sqrt(-p / 3.0);
        double arg = 3.0 * q / (p * m);
        arg = std::max(-1.0, std::min(1.0, arg));
        const double theta = std::acos(arg) / 3.0;
        for (int k = 0; k < 3; ++k)
            roots[n++] = m * std::cos(theta - 2.0 * geom::kPi * k / 3.0) - c2 / 3.0;
    }
    for (int i = 0; i < n; ++i) {
        for (int it = 0; it < 3; ++it) {
            const double x = roots[i];
            const double f = ((x + c2) * x + c1) * x + c0;
            const double df = (3.0 * x + 2.0 * c2) * x + c1;
            if (df != 0.0) roots[i] = x - f / df;
        }
    }
    return n;
}

//! Eigenvector of M for eigenvalue lambda: the null space of (M - lambda I) is orthogonal to its
//! rows, so it is the cross product of two independent rows (the pair with the largest norm).
bool eigenVector(Mat3 M, double lambda, double* v)
{
    double rows[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) rows[i][j] = M[i][j] - (i == j ? lambda : 0.0);
    double best[3] = { 0, 0, 0 };
    double bestNorm = 0.0;
    for (int i = 0; i < 3; ++i) {
        double c[3];
        cross(rows[i], rows[(i + 1) % 3], c);
        const double nn = norm3(c);
        if (nn > bestNorm) { bestNorm = nn; best[0] = c[0]; best[1] = c[1]; best[2] = c[2]; }
    }
    if (!(bestNorm > 1e-300)) return false;
    for (int i = 0; i < 3; ++i) v[i] = best[i] / bestNorm;
    return true;
}

} // namespace

EllipseFit EllipseFitter::fit(const std::vector<geom::Point2>& input)
{
    EllipseFit out;
    if (input.empty()) { out.status = FIT_NO_POINTS; return out; }
    const std::vector<geom::Point2> pts = geom::uniquePoints(input);
    if (pts.size() < 5) { out.status = FIT_TOO_FEW_POINTS; return out; }

    // Normalise the data (centroid to origin, RMS distance 1).
    const geom::Point2 m = geom::centroid(pts);
    double s2 = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double dx = pts[i].x - m.x, dy = pts[i].y - m.y;
        s2 += dx * dx + dy * dy;
    }
    const double scale = std::sqrt(s2 / pts.size());
    if (!(scale > 0.0)) { out.status = FIT_TOO_FEW_POINTS; return out; }

    std::vector<geom::Point2> p(pts.size());
    double cxx = 0, cxy = 0, cyy = 0;
    Mat3 S1 = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
    Mat3 S2 = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
    Mat3 S3 = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double x = (pts[i].x - m.x) / scale, y = (pts[i].y - m.y) / scale;
        p[i] = geom::Point2(x, y);
        cxx += x * x; cxy += x * y; cyy += y * y;
        const double d1[3] = { x * x, x * y, y * y };   // quadratic part of the design matrix
        const double d2[3] = { x, y, 1.0 };             // linear part
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b) {
                S1[a][b] += d1[a] * d1[b];
                S2[a][b] += d1[a] * d2[b];
                S3[a][b] += d2[a] * d2[b];
            }
    }

    // Collinearity check via the covariance eigenvalues.
    const double mean = 0.5 * (cxx + cyy);
    const double dsc = std::sqrt(0.25 * (cxx - cyy) * (cxx - cyy) + cxy * cxy);
    const double ratio = (mean - dsc) / (mean + dsc);
    if (ratio < kCollinearRatio) { out.status = FIT_COLLINEAR; return out; }
    if (ratio < kNearlyCollinearRatio) { out.status = FIT_NEARLY_COLLINEAR; return out; }

    // T = -S3^-1 S2^T (solved column by column), then M = S1 + S2 T.
    Mat3 T;
    for (int k = 0; k < 3; ++k) {
        const double rhs[3] = { -S2[k][0], -S2[k][1], -S2[k][2] };
        double col[3];
        if (!geom::solveLinearSystem<3>(S3, rhs, col)) { out.status = FIT_NEARLY_COLLINEAR; return out; }
        for (int i = 0; i < 3; ++i) T[i][k] = col[i];
    }
    Mat3 M;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            double v = S1[i][j];
            for (int k = 0; k < 3; ++k) v += S2[i][k] * T[k][j];
            M[i][j] = v;
        }
    // Apply the inverse of the constraint matrix C1 = [[0,0,2],[0,-1,0],[2,0,0]].
    Mat3 R;
    for (int j = 0; j < 3; ++j) { R[0][j] = 0.5 * M[2][j]; R[1][j] = -M[1][j]; R[2][j] = 0.5 * M[0][j]; }

    // Eigenvalues from the characteristic polynomial, eigenvectors by cross products.
    const double tr = R[0][0] + R[1][1] + R[2][2];
    const double minors = (R[0][0] * R[1][1] - R[0][1] * R[1][0]) + (R[0][0] * R[2][2] - R[0][2] * R[2][0])
                        + (R[1][1] * R[2][2] - R[1][2] * R[2][1]);
    const double det = R[0][0] * (R[1][1] * R[2][2] - R[1][2] * R[2][1])
                     - R[0][1] * (R[1][0] * R[2][2] - R[1][2] * R[2][0])
                     + R[0][2] * (R[1][0] * R[2][1] - R[1][1] * R[2][0]);
    double roots[3];
    const int nRoots = realCubicRoots(-tr, minors, -det, roots);

    double a1[3] = { 0, 0, 0 };
    double bestCond = 0.0;
    bool found = false;
    for (int i = 0; i < nRoots; ++i) {
        double v[3];
        if (!eigenVector(R, roots[i], v)) continue;
        const double cond = 4.0 * v[0] * v[2] - v[1] * v[1];   // > 0 only for ellipses
        if (cond > bestCond) { bestCond = cond; a1[0] = v[0]; a1[1] = v[1]; a1[2] = v[2]; found = true; }
    }
    if (!found) { out.status = FIT_DEGENERATE; return out; }

    // Conic coefficients A..F (normalised coordinates).
    double a2[3];
    for (int i = 0; i < 3; ++i) a2[i] = T[i][0] * a1[0] + T[i][1] * a1[1] + T[i][2] * a1[2];
    const double A = a1[0], B = a1[1], C = a1[2], D = a2[0], E = a2[1], F = a2[2];

    // Conic -> centre, semi-axes, angle.
    const double det2 = 4.0 * A * C - B * B;
    if (!(det2 > 0.0)) { out.status = FIT_DEGENERATE; return out; }
    const double x0 = (-2.0 * C * D + B * E) / det2;
    const double y0 = (-2.0 * A * E + B * D) / det2;
    const double Fc = F + 0.5 * (D * x0 + E * y0);               // constant term at the centre
    const double theta = 0.5 * std::atan2(B, A - C);             // principal axis direction
    const double ct = std::cos(theta), st = std::sin(theta);
    const double lu = A * ct * ct + B * st * ct + C * st * st;   // quadratic form along the axis
    const double lv = A * st * st - B * st * ct + C * ct * ct;   // ... and across it
    if (lu == 0.0 || lv == 0.0 || !(-Fc / lu > 0.0) || !(-Fc / lv > 0.0)) { out.status = FIT_DEGENERATE; return out; }
    double au = std::sqrt(-Fc / lu), av = std::sqrt(-Fc / lv);
    double angle = theta;
    if (av > au) { std::swap(au, av); angle += 0.5 * geom::kPi; }
    angle = std::fmod(angle, geom::kPi);
    if (angle < 0.0) angle += geom::kPi;

    if (!geom::isFinite(x0) || !geom::isFinite(y0) || !geom::isFinite(au) || !geom::isFinite(av)) {
        out.status = FIT_DEGENERATE; return out;
    }

    // Quality: RMS first-order (Sampson) distance of the points to the conic.
    double sum = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const double x = p[i].x, y = p[i].y;
        const double f = A * x * x + B * x * y + C * y * y + D * x + E * y + F;
        const double gx = 2.0 * A * x + B * y + D, gy = B * x + 2.0 * C * y + E;
        const double g = std::sqrt(gx * gx + gy * gy);
        if (g > 1e-300) sum += (f / g) * (f / g);
    }

    out.status = FIT_OK;
    out.center = geom::Point2(m.x + scale * x0, m.y + scale * y0);
    out.semiMajor = scale * au;
    out.semiMinor = scale * av;
    out.angle = angle;
    out.rmsError = scale * std::sqrt(sum / p.size());
    return out;
}
