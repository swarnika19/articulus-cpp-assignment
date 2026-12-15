#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>
#include "GeometryUtils.h"

//! Reason a fit succeeded or failed.
enum FitStatus {
    FIT_OK = 0,
    FIT_NO_POINTS,
    FIT_TOO_FEW_POINTS,   //!< Fewer distinct points than the model needs.
    FIT_COLLINEAR,        //!< Points lie on a straight line.
    FIT_NEARLY_COLLINEAR, //!< Numerically unstable: almost on a line.
    FIT_DEGENERATE        //!< Non-finite or non-positive result, or not the requested shape.
};

//! Human readable text for a FitStatus.
const char* fitStatusMessage(FitStatus status);

//! Result of a circle fit (grid units).
struct CircleFit {
    FitStatus status;
    geom::Point2 center;
    double radius;
    double rmsError;      //!< Root mean square of |distance to center - radius|.
    CircleFit() : status(FIT_NO_POINTS), radius(0.0), rmsError(0.0) {}
    bool ok() const { return status == FIT_OK; }
};

//! Problem 2: best-fit circle of a point set. No OpenGL dependency.
//!
//! Stage 1 - algebraic least squares (Kasa): minimise sum (x^2+y^2+Ax+By+C)^2, which is linear
//!           in (A,B,C) -> 3x3 normal equations solved by Gaussian elimination with partial
//!           pivoting. Centre = (-A/2,-B/2), r = sqrt((A^2+B^2)/4 - C).
//! Stage 2 - geometric refinement (Gauss-Newton on (a,b,r)) minimising sum (dist_i - r)^2,
//!           the true "best fit" measure. Stage 1 is biased for points on a short arc;
//!           stage 2 removes that bias. Steps are only accepted if the error decreases.
//! Points are centred on their centroid and scaled before solving to keep the maths stable.
class CircleFitter
{
public:
    static CircleFit fit(const std::vector<geom::Point2>& points, bool refine = true);
};

#endif // CircleFitter_h
