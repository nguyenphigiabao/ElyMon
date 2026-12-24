#pragma once

#include <vector>

#include "raylib.h"

namespace elymon {

// Uniform grid of entity ids bucketed by their centre point. Queries return the
// ids of every cell that touches the area; callers expand the area by the
// largest entity radius they care about.
class SpatialGrid {
public:
    void Init(float worldWidth, float worldHeight, float cellSize);
    void Clear();
    void Insert(int id, Vector2 position);  // ids are small indices (0, 1, 2 ...), each inserted at most once

    // Appends candidate ids to `out` (does not clear it).
    void Query(Rectangle area, std::vector<int>& out) const;

    // One cell by its index (0 .. CellCount() - 1): appends its ids to `out`, and the ground it covers.
    int CellCount() const { return static_cast<int>(first_.size()); }
    void AppendCell(int index, std::vector<int>& out) const {
        for (int id = first_[static_cast<std::size_t>(index)]; id >= 0; id = next_[static_cast<std::size_t>(id)]) out.push_back(id);
    }
    Rectangle CellRect(int index) const {
        return {static_cast<float>(index % columns_) * cellSize_, static_cast<float>(index / columns_) * cellSize_, cellSize_, cellSize_};
    }

    int Columns() const { return columns_; }
    int Rows() const { return rows_; }
    float CellSize() const { return cellSize_; }

private:
    int CellCoord(float value, int count) const;

    float cellSize_ = 256.0f;
    float width_ = 0.0f;
    float height_ = 0.0f;
    int columns_ = 0;
    int rows_ = 0;
    // Each cell is a linked list through next_, in insertion order: the grid of a whole new ecology is
    // filled in one frame (a biome shift), so an insert must not allocate.
    std::vector<int> first_, last_;  // per cell, -1 = empty
    std::vector<int> next_;          // per id, -1 = end of its cell
};

}  // namespace elymon
