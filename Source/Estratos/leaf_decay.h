#pragma once

#include "voxel_world.h"

#include <set>
#include <vector>

namespace estratos {

constexpr bool IsTrunk(Block block) { return block == Block::Bark || block == Block::PaleBark; }
constexpr bool IsFoliage(Block block) { return block == Block::Leaves || block == Block::NeedleLeaves; }

inline constexpr Cell LeafNeighbors[] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
inline constexpr int LeafSupportDistance = 5;

template <typename Visitor>
void VisitLeafNeighborhood(const VoxelWorld& world, Cell start, Visitor visit) {
    std::set<Cell> visited{start};
    std::vector<Cell> layer{start};
    for (int depth = 1; depth <= LeafSupportDistance && !layer.empty(); ++depth) {
        std::vector<Cell> next;
        for (const Cell cell : layer) {
            for (const Cell offset : LeafNeighbors) {
                const Cell neighbor{cell.x + offset.x, cell.y + offset.y, cell.z + offset.z};
                const Block block = world.Get(neighbor);
                if (!IsFoliage(block) && !IsTrunk(block)) { continue; }
                if (!visited.insert(neighbor).second) { continue; }
                if (!visit(neighbor, block)) { return; }
                if (IsFoliage(block)) { next.push_back(neighbor); }
            }
        }
        layer.swap(next);
    }
}

inline std::vector<Cell> UnsupportedLeavesAfterCut(const VoxelWorld& world, Cell cut) {
    std::vector<Cell> unsupported;
    VisitLeafNeighborhood(world, cut, [&](Cell leaf, Block block) {
        if (!IsFoliage(block)) { return true; }
        bool supported = false;
        VisitLeafNeighborhood(world, leaf, [&](Cell, Block neighbor) {
            supported = IsTrunk(neighbor);
            return !supported;
        });
        if (!supported) { unsupported.push_back(leaf); }
        return true;
    });
    return unsupported;
}

}
