#pragma once

#include "voxel_world.h"

namespace estratos {

inline std::uint32_t SampleTerrain(int x, int y, std::uint32_t seed) {
    std::uint32_t value = seed ^ (static_cast<std::uint32_t>(x) * 0x9e3779b9u)
        ^ (static_cast<std::uint32_t>(y) * 0x85ebca6bu);
    value ^= value >> 16;
    value *= 0x7feb352du;
    return value ^ (value >> 15);
}

inline void GenerateIsland(VoxelWorld& world, std::uint32_t seed) {
    for (int x = -10; x <= 10; ++x) {
        for (int y = -8; y <= 8; ++y) {
            const int shape = x*x + 2*y*y;
            const auto variation = SampleTerrain(x, y, seed);
            if (shape > 115 + static_cast<int>(variation % 7)) { continue; }
            const int top = shape < 24 || (shape < 40 && variation % 4 == 0) ? 1 : 0;
            const int bottom = -1 - (115 - shape) / 30;
            const bool guaranteedCrystal = y == 0 && (x == -2 || x == 2);
            for (int z = bottom; z <= top; ++z) {
                const bool crystal = z == top && (guaranteedCrystal || variation % 17 == 0);
                world.Set({x,y,z}, crystal ? Block::Crystal : Block::Shale);
            }
        }
    }
}

inline void GrowForest(VoxelWorld& world, std::uint32_t seed) {
    constexpr Cell roots[] = {{-7,-3,0}, {-7,3,0}, {-3,-5,0}, {-3,5,0}, {2,-5,0}, {2,5,0}, {6,-4,0}, {6,4,0}};
    for (const Cell root : roots) {
        const int ground = world.Get({root.x, root.y, 1}) == Block::Air ? 0 : 1;
        if (world.Get({root.x, root.y, ground}) == Block::Air) { continue; }
        const int crown = ground + 3 + static_cast<int>(SampleTerrain(root.x, root.y, seed) % 2);
        for (int z = ground + 1; z <= crown; ++z) {
            world.Set({root.x, root.y, z}, Block::Bark);
        }
        for (int dz = 0; dz <= 2; ++dz) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dz == 2 && dx*dx + dy*dy > 1) { continue; }
                    const Cell leaf{root.x + dx, root.y + dy, crown + dz};
                    if (world.Get(leaf) == Block::Air) { world.Set(leaf, Block::Leaves); }
                }
            }
        }
    }
}

inline void GenerateSignalIsland(VoxelWorld& world) {
    for (int x = 15; x <= 23; ++x) {
        for (int y = -4; y <= 4; ++y) {
            const int dx = x - 19;
            if (dx*dx + y*y > 16) { continue; }
            for (int z = -2; z <= 0; ++z) {
                world.Set({x,y,z}, Block::Shale);
            }
        }
    }
}

enum class FrontierRegion { Meadow, Ridge, Plateau };
constexpr int LegacyTerrainRevision = 1;
constexpr int RegionalTerrainRevision = 2;
constexpr int CaveTerrainRevision = 3;
constexpr int CurrentTerrainRevision = 4;

inline int SupportedTerrainRevision(int revision) {
    return revision >= LegacyTerrainRevision && revision <= CurrentTerrainRevision
        ? revision : LegacyTerrainRevision;
}

inline bool IsCaveAir(int x, int y, int z) {
    if (y < 3 || y > 5 || x < 89 || x > 108) { return false; }
    if (x <= 94) { return z > 92 - x; }
    return z >= -1 && z <= 1;
}

inline bool IsCaveOre(int x, int y, int z, std::uint32_t seed) {
    if (x < 97 || x > 107 || (y != 2 && y != 6) || z < -1 || z > 1) { return false; }
    return (x == 100 && y == 2 && z == 0) || SampleTerrain(x + z * 37, y, seed) % 4 == 0;
}

inline FrontierRegion RegionAt(int x) {
    return x < 48 ? FrontierRegion::Meadow : (x < 80 ? FrontierRegion::Ridge : FrontierRegion::Plateau);
}

inline int RegionalSurface(int x, int y, std::uint32_t seed) {
    if (x < 28) { return 0; }
    const auto patch = SampleTerrain(x / 8, y / 8 - (y % 8 < 0), seed);
    const int variation = y >= -1 && y <= 1 ? 0 : static_cast<int>(patch % 2);
    // A broad central trail rises by at most one block between adjacent cells.
    const int ramp = x < 48 ? 0 : (x < 88 ? (x - 48) / 10 : 4);
    return ramp + variation;
}

inline bool FrontierIncludes(int x, int y, int revision) {
    if (x >= 24) { return true; }
    // Preserve both original islands and their gap. The other edges open into new terrain.
    return revision >= CurrentTerrainRevision && (x <= -11 || y <= -8 || y >= 8);
}

inline bool FrontierColumnMayExist(int originX, int originY, int revision) {
    constexpr int last = VoxelWorld::ChunkSize - 1;
    return FrontierIncludes(originX, originY, revision) ||
        FrontierIncludes(originX + last, originY + last, revision);
}

// Every frontier column can be generated independently of the order of exploration.
template <typename Visitor>
void VisitFrontierColumn(int originX, int originY, std::uint32_t seed, Visitor visit, int revision = LegacyTerrainRevision) {
    constexpr int size = VoxelWorld::ChunkSize;
    for (int dy = 0; dy < size; ++dy) {
        for (int dx = 0; dx < size; ++dx) {
            const int x = originX + dx;
            const int y = originY + dy;
            if (!FrontierIncludes(x, y, revision)) { continue; }
            const auto variation = SampleTerrain(x / 4, (y / 4) - (y % 4 < 0), seed);
            const bool regional = revision >= RegionalTerrainRevision;
            const auto region = x < -24 ? FrontierRegion::Ridge : RegionAt(x);
            const int top = regional ? (x < 24 ? static_cast<int>(variation % 2) : RegionalSurface(x, y, seed))
                                     : (x < 28 ? 0 : static_cast<int>(variation % 3));
            for (int z = -3; z <= top; ++z) {
                const bool caves = revision >= CaveTerrainRevision;
                if (caves && IsCaveAir(x, y, z)) { continue; }
                Block material = caves && IsCaveOre(x, y, z, seed) ? Block::CrystalOre : Block::Shale;
                if (z == top) {
                    const auto density = regional && region == FrontierRegion::Plateau ? 7u : 29u;
                    if (SampleTerrain(x, y, seed) % density == 0) {
                        material = Block::Crystal;
                    } else if (regional) {
                        material = region == FrontierRegion::Meadow ? Block::Grass : Block::Slate;
                    }
                }
                visit(Cell{x, y, z}, material);
            }
        }
    }
}

}
