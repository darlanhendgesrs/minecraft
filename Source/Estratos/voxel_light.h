#pragma once

#include "voxel_world.h"

#include <set>
#include <vector>

namespace estratos {

constexpr int CrystalLightLevel = 5;

inline int SampleVoxelLight(const VoxelWorld& world, Cell position) {
    if (DefinitionFor(world.Get(position)).solid) { return 0; }

    constexpr Cell directions[] = {{1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
    std::set<Cell> visited{position};
    std::vector<Cell> frontier{position};
    // Search from the sample so the nearest reachable source wins.
    for (int level = CrystalLightLevel; level > 0 && !frontier.empty(); --level) {
        std::vector<Cell> next;
        for (const Cell cell : frontier) {
            for (const Cell direction : directions) {
                const Cell neighbor{cell.x + direction.x, cell.y + direction.y, cell.z + direction.z};
                const Block block = world.Get(neighbor);
                if (block == Block::Crystal || block == Block::CrystalOre) { return level; }
                if (!DefinitionFor(block).solid && visited.insert(neighbor).second) {
                    next.push_back(neighbor);
                }
            }
        }
        frontier.swap(next);
    }
    return 0;
}

}
