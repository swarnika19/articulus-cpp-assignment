// Console unit tests for the GL-free modules (rasterizer, circle fitter, ellipse fitter, solver).
// Exit code 0 = all tests passed.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "../Common/CircleFitter.h"
#include "../Common/CircleRasterizer.h"
#include "../Common/EllipseFitter.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"

using geom::Point2;

static int g_failed = 0;
static int g_total = 0;

static void check(bool cond, const char* name)
{
    ++g_total;
    std::printf("[%s] %s\n", cond ? "PASS" : "FAIL", name);
    if (!cond) ++g_failed;
}

static bool near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

static std::vector<Point2> circlePoints(double cx, double cy, double r, int n)
{
    std::vector<Point2> v;
    for (int i = 0; i < n; ++i) {
        const double t = 2.0 * geom::kPi * i / n;
        v.push_back(Point2(cx + r * std::cos(t), cy + r * std::sin(t)));
    }
    return v;
}

static std::vector<Point2> ellipsePoints(double cx, double cy, double a, double b, double ang, int n)
{
    std::vector<Point2> v;
    for (int i = 0; i < n; ++i) {
        const double t = 2.0 * geom::kPi * i / n;
        const double ex = a * std::cos(t), ey = b * std::sin(t);
        v.push_back(Point2(cx + ex * std::cos(ang) - ey * std::sin(ang), cy + ex * std::sin(ang) + ey * std::cos(ang)));
    }
    return v;
}

static void testGrid()
{
    GridModel g;
    check(GridModel::count() == 400, "grid has 400 points");
    check(g.selectedCount() == 0, "grid starts with nothing selected");
    check(g.toggle(3, 4) && g.isSelected(3, 4) && g.selectedCount() == 1, "toggle selects");
    check(!g.toggle(3, 4) && !g.isSelected(3, 4) && g.selectedCount() == 0, "toggle deselects");
    g.setSelected(-1, 0, true); g.setSelected(0, 20, true);
    check(g.selectedCount() == 0, "out-of-range selection ignored");
    g.setSelected(1, 1, true); g.setSelected(2, 2, true); g.clear();
    check(g.selectedCount() == 0 && g.selectedPoints().empty(), "clear resets grid");
}

static void testSolver()
{
    const double A[3][3] = { { 0, 2, 1 }, { 1, 1, 0 }, { 3, 0, 1 } };   // zero in the first pivot position
    const double b[3] = { 5, 3, 7 };
    double x[3];
    check(geom::solveLinearSystem<3>(A, b, x), "solver handles zero leading pivot");
    check(near(0 * x[0] + 2 * x[1] + x[2], 5, 1e-9) && near(x[0] + x[1], 3, 1e-9) && near(3 * x[0] + x[2], 7, 1e-9),
          "solver solution satisfies the system");
    const double S[3][3] = { { 1, 2, 3 }, { 2, 4, 6 }, { 1, 0, 1 } };
    check(!geom::solveLinearSystem<3>(S, b, x), "solver rejects singular matrix");
}

static void testRasterizer()
{
    // Every chosen point must be within half a grid step (radially) of the circle, outline only.
    const double cxs[] = { 9.5, 10.0, 7.3, 3.0, 15.2, 0.0, 19.0 };
    const double cys[] = { 9.5, 10.0, 12.1, 4.4, 6.0, 0.0, 19.0 };
    const double rs[] = { 0.4, 1.0, 3.3, 5.0, 8.7, 6.0, 12.5 };
    bool allOk = true, noInterior = true, connected = true;
    for (int i = 0; i < 7; ++i) {
        const GridCircle c(Point2(cxs[i], cys[i]), rs[i]);
        const RasterResult res = CircleRasterizer::rasterize(c);
        if (!res.valid) { allOk = false; continue; }
        for (std::size_t k = 0; k < res.points.size(); ++k) {
            const double d = geom::distance(c.center, Point2(res.points[k].col, res.points[k].row));
            if (std::fabs(d - c.radius) > 0.5 + 1e-9) allOk = false;
            if (d < c.radius - 0.75) noInterior = false;
        }
        if (res.innerRadius > res.outerRadius) allOk = false;
        // each chosen point has a chosen neighbour (8-neighbourhood) -> unbroken outline when fully inside
        if (cxs[i] - rs[i] >= 0 && cxs[i] + rs[i] <= 19 && cys[i] - rs[i] >= 0 && cys[i] + rs[i] <= 19 && rs[i] > 1.5) {
            for (std::size_t k = 0; k < res.points.size(); ++k) {
                bool hasNeighbour = false;
                for (std::size_t j = 0; j < res.points.size(); ++j) {
                    if (j == k) continue;
                    if (std::abs(res.points[j].col - res.points[k].col) <= 1 && std::abs(res.points[j].row - res.points[k].row) <= 1)
                        hasNeighbour = true;
                }
                if (!hasNeighbour) connected = false;
            }
        }
    }
    check(allOk, "rasterizer: radial error <= 0.5 grid step, inner <= outer");
    check(noInterior, "rasterizer: no interior points selected");
    check(connected, "rasterizer: outline has no gaps");

    const RasterResult zero = CircleRasterizer::rasterize(GridCircle(Point2(5, 5), 0.0));
    check(!zero.valid && zero.points.empty(), "rasterizer: zero radius is safe");
    const RasterResult far = CircleRasterizer::rasterize(GridCircle(Point2(-50, -50), 3.0));
    check(!far.valid && far.points.empty(), "rasterizer: circle outside grid gives empty selection");
    const RasterResult huge = CircleRasterizer::rasterize(GridCircle(Point2(10, 10), 1e6));
    check(!huge.valid, "rasterizer: huge circle is safe");
    const RasterResult nan = CircleRasterizer::rasterize(GridCircle(Point2(10, 10), std::sqrt(-1.0)));
    check(!nan.valid, "rasterizer: NaN radius is safe");
    // Exact lattice circle: radius 5 around a grid point must contain the 4 axis points.
    const RasterResult exact = CircleRasterizer::rasterize(GridCircle(Point2(10, 10), 5.0));
    bool hasE = false, hasW = false, hasN = false, hasS = false;
    for (std::size_t k = 0; k < exact.points.size(); ++k) {
        const GridPoint& p = exact.points[k];
        hasE |= (p.col == 15 && p.row == 10); hasW |= (p.col == 5 && p.row == 10);
        hasN |= (p.col == 10 && p.row == 5);  hasS |= (p.col == 10 && p.row == 15);
    }
    check(hasE && hasW && hasN && hasS && near(exact.innerRadius, 5.0, 1e-9) && near(exact.outerRadius, std::sqrt(26.0), 0.5),
          "rasterizer: r=5 about (10,10) hits axis points");
}

static void testCircleFit()
{
    CircleFit f = CircleFitter::fit(std::vector<Point2>());
    check(f.status == FIT_NO_POINTS, "circle: no points");
    std::vector<Point2> p;
    p.push_back(Point2(1, 1));
    check(CircleFitter::fit(p).status == FIT_TOO_FEW_POINTS, "circle: one point");
    p.push_back(Point2(5, 3));
    check(CircleFitter::fit(p).status == FIT_TOO_FEW_POINTS, "circle: two points");
    p.push_back(Point2(5, 3)); p.push_back(Point2(1, 1));
    check(CircleFitter::fit(p).status == FIT_TOO_FEW_POINTS, "circle: repeated points count once");

    std::vector<Point2> line;
    for (int i = 0; i < 6; ++i) line.push_back(Point2(2 + i, 3 + 2 * i));
    check(CircleFitter::fit(line).status == FIT_COLLINEAR, "circle: collinear points rejected");
    std::vector<Point2> three;
    three.push_back(Point2(0, 0)); three.push_back(Point2(1, 0)); three.push_back(Point2(2, 0));
    check(CircleFitter::fit(three).status == FIT_COLLINEAR, "circle: three collinear points rejected");
    std::vector<Point2> nearLine;
    for (int i = 0; i < 6; ++i) nearLine.push_back(Point2(i, 1e-5 * (i % 2)));
    check(!CircleFitter::fit(nearLine).ok(), "circle: nearly collinear points rejected");

    std::vector<Point2> three2;
    three2.push_back(Point2(0, 0)); three2.push_back(Point2(2, 0)); three2.push_back(Point2(1, 1));
    CircleFit t = CircleFitter::fit(three2);
    check(t.ok() && near(t.center.x, 1, 1e-9) && near(t.center.y, 0, 1e-9) && near(t.radius, 1, 1e-9), "circle: 3 points exact");

    CircleFit full = CircleFitter::fit(circlePoints(9.3, 7.1, 6.2, 24));
    check(full.ok() && near(full.center.x, 9.3, 1e-8) && near(full.center.y, 7.1, 1e-8) && near(full.radius, 6.2, 1e-8)
          && full.rmsError < 1e-8, "circle: exact circle recovered");

    // Short arc: refinement must not be worse than algebraic fit and should recover the circle.
    std::vector<Point2> arc;
    for (int i = 0; i < 9; ++i) {
        const double t2 = 0.2 + 0.18 * i;
        arc.push_back(Point2(10 + 6 * std::cos(t2), 10 + 6 * std::sin(t2) + ((i % 2) ? 0.15 : -0.15)));
    }
    const CircleFit alg = CircleFitter::fit(arc, false);
    const CircleFit ref = CircleFitter::fit(arc, true);
    check(alg.ok() && ref.ok() && ref.rmsError <= alg.rmsError + 1e-12, "circle: refinement never worsens error");

    // Grid points sampled from a lattice circle.
    const RasterResult rr = CircleRasterizer::rasterize(GridCircle(Point2(10, 10), 6.0));
    std::vector<Point2> lattice;
    for (std::size_t k = 0; k < rr.points.size(); ++k) lattice.push_back(Point2(rr.points[k].col, rr.points[k].row));
    const CircleFit lf = CircleFitter::fit(lattice);
    check(lf.ok() && near(lf.center.x, 10, 0.15) && near(lf.center.y, 10, 0.15) && near(lf.radius, 6, 0.3),
          "circle: fits rasterized lattice circle");
}

static void testEllipseFit()
{
    check(EllipseFitter::fit(std::vector<Point2>()).status == FIT_NO_POINTS, "ellipse: no points");
    std::vector<Point2> four = ellipsePoints(10, 10, 6, 3, 0.3, 4);
    check(EllipseFitter::fit(four).status == FIT_TOO_FEW_POINTS, "ellipse: four points rejected");
    std::vector<Point2> line;
    for (int i = 0; i < 8; ++i) line.push_back(Point2(i, 2 * i + 1));
    check(EllipseFitter::fit(line).status == FIT_COLLINEAR, "ellipse: collinear rejected");

    struct Case { double cx, cy, a, b, ang; const char* name; };
    const Case cases[] = {
        { 10, 10, 7, 3, 0.0, "ellipse: horizontal" },
        { 9, 11, 7, 3, geom::kPi / 2, "ellipse: vertical" },
        { 10, 9, 8, 4, 0.6, "ellipse: rotated" },
        { 10, 10, 5, 4.8, 1.0, "ellipse: nearly circular" },
    };
    for (int i = 0; i < 4; ++i) {
        const Case& c = cases[i];
        const EllipseFit e = EllipseFitter::fit(ellipsePoints(c.cx, c.cy, c.a, c.b, c.ang, 16));
        bool ok = e.ok() && near(e.center.x, c.cx, 1e-6) && near(e.center.y, c.cy, 1e-6)
               && near(e.semiMajor, std::max(c.a, c.b), 1e-6) && near(e.semiMinor, std::min(c.a, c.b), 1e-6);
        if (ok && i != 3) {
            const double want = std::fmod(c.a >= c.b ? c.ang : c.ang + geom::kPi / 2, geom::kPi);
            double d = std::fabs(e.angle - want);
            d = std::min(d, geom::kPi - d);
            ok = d < 1e-6;
        }
        check(ok, c.name);
    }
    // Poorly distributed: a 5-point exact conic and an arc only.
    std::vector<Point2> five = ellipsePoints(10, 10, 6, 3, 0.4, 5);
    check(EllipseFitter::fit(five).ok(), "ellipse: exactly five points");
    std::vector<Point2> arc;
    for (int i = 0; i < 8; ++i) {
        const double t = 0.1 + 0.3 * i;
        arc.push_back(Point2(10 + 7 * std::cos(t), 10 + 4 * std::sin(t)));
    }
    EllipseFit ea = EllipseFitter::fit(arc);
    check(ea.ok() && near(ea.semiMajor, 7, 1e-5) && near(ea.semiMinor, 4, 1e-5), "ellipse: partial arc of exact ellipse");
    // Ellipse fit of a lattice circle is near-circular.
    std::vector<Point2> sq;
    sq.push_back(Point2(2, 2)); sq.push_back(Point2(5, 2)); sq.push_back(Point2(2, 5)); sq.push_back(Point2(5, 5)); sq.push_back(Point2(3, 4));
    check(EllipseFitter::fit(sq).status != FIT_NO_POINTS, "ellipse: arbitrary 5 grid points do not crash");
}

int main()
{
    testGrid();
    testSolver();
    testRasterizer();
    testCircleFit();
    testEllipseFit();
    std::printf("\n%d / %d checks passed\n", g_total - g_failed, g_total);
    return g_failed == 0 ? 0 : 1;
}
