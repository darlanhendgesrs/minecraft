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

class ChunkLightField {
    static constexpr int Halo = CrystalLightLevel + 1;
    static constexpr int Side = VoxelWorld::ChunkSize + 2 * Halo;
    static constexpr int Volume = Side * Side * Side;
    static constexpr int Index(int x, int y, int z) { return x + Side * (y + Side * z); }
    Cell corner;
    std::array<std::int8_t, Volume> levels{};

public:
    ChunkLightField(const VoxelWorld& world, Cell origin)
        : corner{origin.x - Halo, origin.y - Halo, origin.z - Halo} {
        std::vector<Cell> queue;
        for (int z = 0; z < Side; ++z) {
            for (int y = 0; y < Side; ++y) {
                for (int x = 0; x < Side; ++x) {
                    const Block block = world.Get({corner.x + x, corner.y + y, corner.z + z});
                    if (block == Block::Crystal || block == Block::CrystalOre) {
                        levels[Index(x,y,z)] = CrystalLightLevel + 1;
                        queue.push_back({x,y,z});
                    } else if (DefinitionFor(block).solid) {
                        levels[Index(x,y,z)] = -1;
                    }
                }
            }
        }
        constexpr Cell directions[] = {{1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}, {0,0,1}, {0,0,-1}};
        for (std::size_t i = 0; i < queue.size(); ++i) {
            const Cell cell = queue[i];
            const int level = levels[Index(cell.x, cell.y, cell.z)] - 1;
            if (level <= 0) { continue; }
            for (const Cell d : directions) {
                const Cell next{cell.x + d.x, cell.y + d.y, cell.z + d.z};
                if (next.x < 0 || next.x >= Side || next.y < 0 || next.y >= Side ||
                    next.z < 0 || next.z >= Side) { continue; }
                auto& target = levels[Index(next.x, next.y, next.z)];
                if (target != 0) { continue; }
                target = static_cast<std::int8_t>(level);
                queue.push_back(next);
            }
        }
    }

    int At(Cell cell) const {
        const int level = levels[Index(cell.x - corner.x, cell.y - corner.y, cell.z - corner.z)];
        return level > 0 && level <= CrystalLightLevel ? level : 0;
    }
};

}
