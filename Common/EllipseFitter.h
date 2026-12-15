#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>
#include "CircleFitter.h"   // FitStatus
#include "GeometryUtils.h"

//! Result of an ellipse fit (grid units).
struct EllipseFit {
    FitStatus status;
    geom::Point2 center;
    double semiMajor;     //!< Longer semi-axis.
    double semiMinor;     //!< Shorter semi-axis.
    double angle;         //!< Rotation of the major axis from +X, radians in [0, pi).
    double rmsError;      //!< RMS of the first-order (Sampson) distance of the points to the ellipse.
    EllipseFit() : status(FIT_NO_POINTS), semiMajor(0), semiMinor(0), angle(0), rmsError(0) {}
    bool ok() const { return status == FIT_OK; }
};

//! Extra credit: direct least-squares ellipse fit (Fitzgibbon, Pilu, Fisher) in the numerically
//! stable partitioned form of Halir and Flusser.
//!
//! Minimise |D a|^2 for the conic A x^2 + B xy + C y^2 + D x + E y + F = 0 subject to the
//! ellipse constraint 4AC - B^2 = 1. The result is the eigenvector of a 3x3 matrix whose
//! eigenvalues come from a cubic (solved in closed form), so no iterations and no libraries
//! are needed. The conic is then converted to centre, semi-axes and rotation angle.
//! At least 5 distinct, non-collinear points are required.
class EllipseFitter
{
public:
    static EllipseFit fit(const std::vector<geom::Point2>& points);
};

#endif // EllipseFitter_h
