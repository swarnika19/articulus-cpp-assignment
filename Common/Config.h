#ifndef Config_h
#define Config_h

#include "Color.h"

//! Central place for every tunable constant used by the applications.
namespace cfg {

// ----- Grid ---------------------------------------------------------------------------------
static const int    kGridCols = 20;          //!< Number of grid columns.
static const int    kGridRows = 20;          //!< Number of grid rows.
static const double kCanvasMargin = 60.0;    //!< Empty border around the grid, in pixels.
static const double kPickRadius = 0.40;      //!< Max click distance to a grid point, in grid units.

// ----- Window -------------------------------------------------------------------------------
static const int kWindowWidth = 700;         //!< Initial window width in pixels.
static const int kWindowHeight = 700;        //!< Initial window height in pixels.

// ----- Appearance ---------------------------------------------------------------------------
static const float kPointSizeGray = 8.0f;
static const float kPointSizeSelected = 12.0f;
static const float kLineThin = 1.3f;
static const float kLineThick = 3.5f;
static const float kStatusLineHeight = 18.0f;

static const Color kColorGray(127, 127, 127);
static const Color kColorBlue(0, 0, 255);
static const Color kColorRed(220, 0, 0);
static const Color kColorGreen(0, 150, 0);
static const Color kColorText(40, 40, 40);

// ----- Numerics -----------------------------------------------------------------------------
static const double kMinRadius = 1e-9;       //!< Radii below this are treated as "no circle".

} // namespace cfg

#endif // Config_h
