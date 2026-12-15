#ifndef GridModel_h
#define GridModel_h

#include <vector>
#include "Config.h"

//! Logical position of a grid point (column = X index, row = Y index, both zero based).
struct GridPoint {
    int col, row;
    GridPoint() : col(0), row(0) {}
    GridPoint(int c, int r) : col(c), row(r) {}
};

//! Stores the selection state of the cfg::kGridCols x cfg::kGridRows grid.
//! It only knows logical (column,row) positions; pixel positions come from CoordinateMapper.
class GridModel
{
public:
    GridModel();

    static int cols() { return cfg::kGridCols; }
    static int rows() { return cfg::kGridRows; }
    static int count() { return cfg::kGridCols * cfg::kGridRows; }
    static bool inRange(int col, int row);

    bool isSelected(int col, int row) const;
    void setSelected(int col, int row, bool selected);
    //! Flip the selection of one point; returns the new state.
    bool toggle(int col, int row);
    //! Back to the initial state: everything unselected (gray).
    void clear();

    int selectedCount() const { return _selectedCount; }
    //! All selected points in row-major order.
    std::vector<GridPoint> selectedPoints() const;

private:
    static int index(int col, int row) { return row * cfg::kGridCols + col; }

    std::vector<bool> _selected;
    int _selectedCount;
};

#endif // GridModel_h
