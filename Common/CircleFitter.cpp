#include "CircleFitter.h"
#include <algorithm>
#include <cmath>

const char* fitStatusMessage(FitStatus status)
{
    switch (status) {
    case FIT_OK:               return "OK";
    case FIT_NO_POINTS:        return "No points selected. Click grid points first.";
    case FIT_TOO_FEW_POINTS:   return "Not enough distinct points for this fit.";
    case FIT_COLLINEAR:        return "Points are collinear: no unique fit exists.";
    case FIT_NEARLY_COLLINEAR: return "Points are almost collinear: fit is numerically unstable.";
    case FIT_DEGENERATE:       return "Degenerate result: points do not define a valid shape.";
    }
    return "Unknown error";
}

namespace {

const double kCollinearRatio = 1e-12;      // lambda_min / lambda_max of the point covariance
const double kNearlyCollinearRatio = 1e-6;
const double kMaxRadiusFactor = 1e4;       // radius / point-cloud extent above which a fit is rejected
const int    kMaxRefineIterations = 50;

double sumSquaredResiduals(const std::vector<geom::Point2>& p, double a, double b, double r)
{
    double sum = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const double e = std::sqrt((p[i].x - a) * (p[i].x - a) + (p[i].y - b) * (p[i].y - b)) - r;
        sum += e * e;
    }
    return sum;
}

//! Gauss-Newton refinement of (a,b,r) on already normalised points.
void refineGeometric(const std::vector<geom::Point2>& p, double& a, double& b, double& r)
{
    double sse = sumSquaredResiduals(p, a, b, r);
    for (int iter = 0; iter < kMaxRefineIterations; ++iter) {
        double jtj[3][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        double rhs[3] = { 0, 0, 0 };
        for (std::size_t i = 0; i < p.size(); ++i) {
            const double dx = p[i].x - a, dy = p[i].y - b;
            const double d = std::sqrt(dx * dx + dy * dy);
            if (d < 1e-12) continue;
            const double e = d - r;
            const double g[3] = { -dx / d, -dy / d, -1.0 };   // d(e)/d(a,b,r)
            for (int j = 0; j < 3; ++j) {
                rhs[j] -= g[j] * e;
                for (int k = 0; k < 3; ++k) jtj[j][k] += g[j] * g[k];
            }
        }
        double delta[3];
        if (!geom::solveLinearSystem<3>(jtj, rhs, delta)) return;
        // Step halving guarantees the error never increases.
        double step = 1.0;
        bool improved = false;
        for (int h = 0; h < 10; ++h, step *= 0.5) {
            const double na = a + step * delta[0], nb = b + step * delta[1], nr = r + step * delta[2];
            const double nsse = sumSquaredResiduals(p, na, nb, nr);
            if (nr > 0.0 && nsse < sse) { a = na; b = nb; r = nr; sse = nsse; improved = true; break; }
        }
        if (!improved) return;
        if (std::fabs(delta[0]) + std::fabs(delta[1]) + std::fabs(delta[2]) < 1e-13) return;
    }
}

} // namespace

CircleFit CircleFitter::fit(const std::vector<geom::Point2>& input, bool refine)
{
    CircleFit out;
    if (input.empty()) { out.status = FIT_NO_POINTS; return out; }

    const std::vector<geom::Point2> pts = geom::uniquePoints(input);   // repeated points count once
    if (pts.size() < 3) { out.status = FIT_TOO_FEW_POINTS; return out; }

    // Normalise: centroid to the origin, largest distance to 1.
    const geom::Point2 m = geom::centroid(pts);
    double scale = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) scale = std::max(scale, geom::distance(pts[i], m));
    if (!(scale > 0.0)) { out.status = FIT_TOO_FEW_POINTS; return out; }

    std::vector<geom::Point2> p(pts.size());
    double suu = 0, suv = 0, svv = 0, su = 0, sv = 0, suz = 0, svz = 0, sz = 0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const double u = (pts[i].x - m.x) / scale, v = (pts[i].y - m.y) / scale;
        p[i] = geom::Point2(u, v);
        const double z = u * u + v * v;
        suu += u * u; suv += u * v; svv += v * v; su += u; sv += v;
        suz += u * z; svz += v * z; sz += z;
    }
    const double n = static_cast<double>(p.size());

    // Collinearity test from the eigenvalues of the 2x2 covariance matrix.
    const double mean = 0.5 * (suu + svv);
    const double disc = std::sqrt(0.25 * (suu - svv) * (suu - svv) + suv * suv);
    const double ratio = (mean - disc) / (mean + disc);
    if (ratio < kCollinearRatio) { out.status = FIT_COLLINEAR; return out; }
    if (ratio < kNearlyCollinearRatio) { out.status = FIT_NEARLY_COLLINEAR; return out; }

    // Normal equations of  x^2 + y^2 + A x + B y + C = 0  in the least squares sense.
    const double N[3][3] = { { suu, suv, su }, { suv, svv, sv }, { su, sv, n } };
    const double rhs[3] = { -suz, -svz, -sz };
    double abc[3];
    if (!geom::solveLinearSystem<3>(N, rhs, abc)) { out.status = FIT_NEARLY_COLLINEAR; return out; }

    double a = -0.5 * abc[0];
    double b = -0.5 * abc[1];
    const double r2 = a * a + b * b - abc[2];
    if (!geom::isFinite(r2) || r2 <= 0.0) { out.status = FIT_DEGENERATE; return out; }
    double r = std::sqrt(r2);

    if (refine) refineGeometric(p, a, b, r);

    if (!geom::isFinite(a) || !geom::isFinite(b) || !geom::isFinite(r) || r <= 0.0) {
        out.status = FIT_DEGENERATE; return out;
    }
    if (r > kMaxRadiusFactor) { out.status = FIT_NEARLY_COLLINEAR; return out; }

    out.status = FIT_OK;
    out.center = geom::Point2(m.x + scale * a, m.y + scale * b);
    out.radius = scale * r;
    out.rmsError = scale * std::sqrt(sumSquaredResiduals(p, a, b, r) / n);
    return out;
}
