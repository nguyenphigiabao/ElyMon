#include "world/SpatialGrid.h"

#include <algorithm>
#include <cmath>

namespace elymon {

void SpatialGrid::Init(float worldWidth, float worldHeight, float cellSize) {
    cellSize_ = std::max(1.0f, cellSize);
    width_ = std::max(1.0f, worldWidth);
    height_ = std::max(1.0f, worldHeight);
    columns_ = std::max(1, static_cast<int>(std::ceil(width_ / cellSize_)));
    rows_ = std::max(1, static_cast<int>(std::ceil(height_ / cellSize_)));
    first_.assign(static_cast<std::size_t>(columns_ * rows_), -1);
    last_.assign(first_.size(), -1);
    next_.clear();
}

void SpatialGrid::Clear() {
    std::fill(first_.begin(), first_.end(), -1);
    std::fill(last_.begin(), last_.end(), -1);
    next_.clear();
}

int SpatialGrid::CellCoord(float value, int count) const {
    return std::clamp(static_cast<int>(std::floor(value / cellSize_)), 0, count - 1);
}

void SpatialGrid::Insert(int id, Vector2 position) {
    if (first_.empty() || id < 0) return;
    const std::size_t cell = static_cast<std::size_t>(CellCoord(position.y, rows_) * columns_ + CellCoord(position.x, columns_));
    if (static_cast<std::size_t>(id) >= next_.size()) next_.resize(static_cast<std::size_t>(id) + 1, -1);
    next_[static_cast<std::size_t>(id)] = -1;
    if (last_[cell] >= 0) next_[static_cast<std::size_t>(last_[cell])] = id;
    else first_[cell] = id;
    last_[cell] = id;
}

void SpatialGrid::Query(Rectangle area, std::vector<int>& out) const {
    if (first_.empty()) return;
    if (area.x > width_ || area.y > height_ || area.x + area.width < 0.0f || area.y + area.height < 0.0f) return;

    const int x0 = CellCoord(area.x, columns_);
    const int x1 = CellCoord(area.x + area.width, columns_);
    const int y0 = CellCoord(area.y, rows_);
    const int y1 = CellCoord(area.y + area.height, rows_);
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            AppendCell(y * columns_ + x, out);
        }
    }
}

}  // namespace elymon
