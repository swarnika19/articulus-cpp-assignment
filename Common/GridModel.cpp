#include "GridModel.h"

GridModel::GridModel()
: _selected(count(), false)
, _selectedCount(0)
{
}

bool GridModel::inRange(int col, int row)
{
    return col >= 0 && col < cfg::kGridCols && row >= 0 && row < cfg::kGridRows;
}

bool GridModel::isSelected(int col, int row) const
{
    return inRange(col, row) && _selected[index(col, row)];
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (!inRange(col, row)) return;
    const bool old = _selected[index(col, row)];
    if (old == selected) return;
    _selected[index(col, row)] = selected;
    _selectedCount += selected ? 1 : -1;
}

bool GridModel::toggle(int col, int row)
{
    const bool now = !isSelected(col, row);
    setSelected(col, row, now);
    return now;
}

void GridModel::clear()
{
    _selected.assign(count(), false);
    _selectedCount = 0;
}

std::vector<GridPoint> GridModel::selectedPoints() const
{
    std::vector<GridPoint> out;
    out.reserve(_selectedCount);
    for (int r = 0; r < cfg::kGridRows; ++r)
        for (int c = 0; c < cfg::kGridCols; ++c)
            if (_selected[index(c, r)]) out.push_back(GridPoint(c, r));
    return out;
}
