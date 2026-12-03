#pragma once

#include "voxel_world.h"

#include <algorithm>
#include <cstdlib>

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
constexpr int AllDirectionsTerrainRevision = 4;
constexpr int HighlandTerrainRevision = 5;
constexpr int GroveTerrainRevision = 6;
constexpr int MeadowPlantsTerrainRevision = 7;
constexpr int ValleyTerrainRevision = 8;
constexpr int WaterwaysTerrainRevision = 9;
constexpr int CoastTerrainRevision = 10;
constexpr int OuterBiomesTerrainRevision = 11;
constexpr int WildPlantsTerrainRevision = 12;
constexpr int SnowTerrainRevision = 13;
constexpr int VariedGroveTerrainRevision = 14;
constexpr int CampTerrainRevision = 15;
constexpr int GalleryTerrainRevision = 16;
constexpr int GallerySuppliesTerrainRevision = 17;
constexpr int SettlementTerrainRevision = 18;
constexpr int AmberTerrainRevision = 19;
constexpr int CurrentTerrainRevision = AmberTerrainRevision;
constexpr Cell GalleryCache{131, 7, -1};

inline int SupportedTerrainRevision(int revision) {
    return revision >= LegacyTerrainRevision && revision <= CurrentTerrainRevision
        ? revision : LegacyTerrainRevision;
}

inline bool IsCaveAir(int x, int y, int z) {
    if (y < 3 || y > 5 || x < 89 || x > 108) { return false; }
    if (x <= 94) { return z > 92 - x; }
    return z >= -1 && z <= 1;
}

inline bool IsAbandonedGalleryAir(int x, int y, int z) {
    if (z < -1 || z > 1 || x < 109 || x > 133) { return false; }
    if (y >= 3 && y <= 5) { return true; }
    const bool chamber = (x >= 114 && x <= 119) || (x >= 126 && x <= 133);
    return chamber && y >= 1 && y <= 8;
}

inline Block AbandonedGalleryFixture(int x, int y, int z) {
    if (z == -2 && IsAbandonedGalleryAir(x, y, -1)) { return Block::Slate; }
    if ((x == 111 || x == 123) && (y == 2 || y == 6) && z >= -1 && z <= 1) {
        return Block::Bark;
    }
    if ((x == 116 || x == 129) && y == 9 && z == 0) { return Block::CrystalOre; }
    return Block::Air;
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

constexpr int HighlandPlainSurface = 4;

enum class HighlandRegion { Plains, Hills, Mountains };

inline HighlandRegion HighlandRegionAt(int x) {
    return x < 144 ? HighlandRegion::Plains :
        (x < 208 ? HighlandRegion::Hills : HighlandRegion::Mountains);
}

inline int HighlandSurface(int x, int y, std::uint32_t seed) {
    const auto region = HighlandRegionAt(x);
    if (region == HighlandRegion::Plains) { return HighlandPlainSurface; }

    const int phase = region == HighlandRegion::Hills ? x - 144 : (x - 208) % 64;
    const int distanceFromEdge = std::min(phase, 63 - phase);
    const auto ridgeSeed = SampleTerrain(region == HighlandRegion::Hills ? 0 : (x - 208) / 64 + 1, 0, seed);
    const int divisor = region == HighlandRegion::Hills ? 6 + static_cast<int>(ridgeSeed % 2)
                                                       : 3 + static_cast<int>(ridgeSeed % 2);
    // Each ridge returns to the same elevation before the next biome or repeat.
    const int height = distanceFromEdge / divisor;
    const int transverse = static_cast<int>(std::min<std::int64_t>(8,
        y < 0 ? -static_cast<std::int64_t>(y) : y)) / 3;
    return HighlandPlainSurface + std::max(0, height - transverse);
}

inline int ValleyCenterY(std::uint32_t seed) {
    return 32 + static_cast<int>(SampleTerrain(0, 0, seed) % 8);
}

inline int HighlandSurfaceForRevision(int x, int y, std::uint32_t seed, int revision) {
    const int surface = HighlandSurface(x, y, seed);
    constexpr int valleyEntranceX = 224;
    if (revision < ValleyTerrainRevision || x < valleyEntranceX) {
        return surface;
    }
    const auto distance = std::abs(static_cast<std::int64_t>(y) - ValleyCenterY(seed));
    const auto shoulder = std::max<std::int64_t>(0, distance - 3) / 2;
    const int entrance = std::max(0, 12 - (x - valleyEntranceX) / 2);
    // A flat floor keeps the valley traversable; the entrance and banks rise gradually.
    const std::int64_t ceiling = 2 + shoulder + entrance;
    return static_cast<int>(std::min<std::int64_t>(surface, ceiling));
}

constexpr int RiverStartX = 248;
constexpr int LakeCenterX = 320;
constexpr int WaterSurfaceZ = 1;

inline double RiverCurrentStrength(const VoxelWorld& world, Cell feet, std::uint32_t seed, int revision) {
    if (revision < WaterwaysTerrainRevision || feet.x < RiverStartX ||
        std::abs(static_cast<std::int64_t>(feet.y) - ValleyCenterY(seed)) > 1 ||
        feet.z != WaterSurfaceZ || world.Get(feet) != Block::Water) {
        return 0.0;
    }
    const auto distance = std::abs(static_cast<std::int64_t>(feet.x) - LakeCenterX);
    return std::clamp((distance - 8.0) / 10.0, 0.0, 1.0);
}

inline int WaterwayBedCeiling(int x, int y, std::uint32_t seed) {
    // The lake widens the river channel and deepens near its center.
    const auto distanceToLake = std::abs(static_cast<std::int64_t>(x) - LakeCenterX);
    const auto lakeRadius = std::max<std::int64_t>(0, 9 - distanceToLake / 2);
    const auto distanceToCenter = std::abs(static_cast<std::int64_t>(y) - ValleyCenterY(seed));
    const auto bank = std::max<std::int64_t>(0, distanceToCenter - 1 - lakeRadius);
    const int depth = lakeRadius >= 5 && distanceToCenter < lakeRadius - 2 ? 1 : 0;
    return static_cast<int>(std::min<std::int64_t>(14, bank - depth));
}

constexpr int CoastStartX = -72;

inline int RavineDepth(int x, int y, std::uint32_t seed) {
    constexpr int startX = 224;
    constexpr int endX = 288;
    if (x <= startX || x >= endX) { return 0; }

    const int centerY = -24 - static_cast<int>(SampleTerrain(1, 0, seed) % 8);
    const auto distance = std::abs(static_cast<std::int64_t>(y) - centerY);
    const int lengthTaper = std::min(x - startX, endX - x) / 3;
    const int wallDepth = 7 - 2 * static_cast<int>(std::min<std::int64_t>(4, distance));
    return std::max(0, std::min(wallDepth, lengthTaper));
}

constexpr int SwampStartX = 576;

enum class OuterBiome { None, Field, Desert, Savanna, Swamp };

inline OuterBiome OuterBiomeAt(int x, int revision) {
    if (revision < OuterBiomesTerrainRevision || x < 384) { return OuterBiome::None; }
    if (x < 448) { return OuterBiome::Field; }
    if (x < 512) { return OuterBiome::Desert; }
    if (x < SwampStartX) { return OuterBiome::Savanna; }
    return OuterBiome::Swamp;
}

inline double SwampFogWeight(double blockX, int revision) {
    if (revision < OuterBiomesTerrainRevision) { return 0.0; }
    const double depth = std::clamp((blockX - SwampStartX) / 12.0, 0.0, 1.0);
    return depth * depth * (3.0 - 2.0 * depth);
}

constexpr int SnowLine = 9;

inline bool IsSnowyHighland(int x, int surfaceZ, int revision) {
    return revision >= SnowTerrainRevision && x >= 208 &&
        OuterBiomeAt(x, revision) == OuterBiome::None && surfaceZ >= SnowLine;
}

inline int OuterBiomeSurface(int x, int y, std::uint32_t seed, OuterBiome biome, int surface) {
    switch (biome) {
        case OuterBiome::Field:
            return std::min(surface, HighlandPlainSurface + std::max(0, 10 - (x - 384)));
        case OuterBiome::Desert: {
            const int position = x - 448;
            const int dune = std::min(position, 63 - position) / (5 + static_cast<int>(seed % 3));
            return HighlandPlainSurface + dune;
        }
        case OuterBiome::Savanna:
            return HighlandPlainSurface + std::min(x - 512, 575 - x) / 12;
        case OuterBiome::Swamp: {
            const int phase = (x - SwampStartX) % 32;
            const int basin = std::min(phase, 31 - phase);
            const int center = -12 + static_cast<int>(SampleTerrain(0, 3, seed) % 7);
            const auto distance = std::abs(static_cast<std::int64_t>(y) - center);
            const int bank = static_cast<int>(std::min<std::int64_t>(4, distance / 3));
            return std::min(HighlandPlainSurface, HighlandPlainSurface - basin / 3 + bank);
        }
        case OuterBiome::None:
            return surface;
    }
    return surface;
}

inline Block OuterBiomeCover(OuterBiome biome) {
    switch (biome) {
        case OuterBiome::Field: return Block::Grass;
        case OuterBiome::Desert: return Block::Sand;
        case OuterBiome::Savanna: return Block::DryGrass;
        case OuterBiome::Swamp: return Block::Peat;
        case OuterBiome::None: return Block::Air;
    }
    return Block::Air;
}

inline bool FrontierIncludes(int x, int y, int revision) {
    if (x >= 24) { return true; }
    // Preserve both original islands and their gap. The other edges open into new terrain.
    return revision >= AllDirectionsTerrainRevision && (x <= -11 || y <= -8 || y >= 8);
}

inline bool FrontierColumnMayExist(int originX, int originY, int revision) {
    constexpr int last = VoxelWorld::ChunkSize - 1;
    return FrontierIncludes(originX, originY, revision) ||
        FrontierIncludes(originX + last, originY + last, revision);
}

template <typename Visitor>
void VisitHighlandGrove(int originX, int originY, std::uint32_t seed, int revision, Visitor& visit) {
    if (originX < 112 || originX >= 208) { return; }
    const bool conifers = HighlandRegionAt(originX) == HighlandRegion::Hills;
    const auto layout = SampleTerrain(originX, originY, seed);
    // Keep roots away from chunk edges and preserve a clear east-west route near Y=0.
    const int rootY = originY + 6 + static_cast<int>(layout % 4);
    for (const int offset : {4, 11}) {
        const int rootX = originX + offset;
        const int ground = HighlandSurface(rootX, rootY, seed);
        const bool varied = revision >= VariedGroveTerrainRevision;
        const bool hasHeadroom = !conifers || ground + 7 < VoxelWorld::ChunkSize;
        const bool tall = varied && hasHeadroom && SampleTerrain(rootX, rootY, seed ^ 0x7d8b15a3u) % 2 == 0;
        const int height = (conifers ? 5 : 3) + (tall ? 1 : 0);
        for (int dz = 1; dz <= height; ++dz) {
            visit(Cell{rootX, rootY, ground + dz}, conifers ? Block::Bark : Block::PaleBark);
        }
        for (int dz = height - 1; dz <= height + 1; ++dz) {
            const int radius = conifers ? height + 1 - dz : (tall && dz < height + 1 ? 2 : 1);
            for (int dy = -radius; dy <= radius; ++dy) {
                for (int dx = -radius; dx <= radius; ++dx) {
                    if (dz <= height && dx == 0 && dy == 0) { continue; }
                    if (std::abs(dx) + std::abs(dy) > radius + (conifers ? 0 : 1)) { continue; }
                    visit(Cell{rootX + dx, rootY + dy, ground + dz},
                          conifers ? Block::NeedleLeaves : Block::Leaves);
                }
            }
        }
    }
}

inline int CampCenterY(std::uint32_t seed) {
    return SampleTerrain(0, 7, seed) % 2 == 0 ? 8 : -8;
}

inline Cell CampWorkbenchCell(std::uint32_t seed) {
    return {406, CampCenterY(seed), HighlandPlainSurface + 2};
}

template <typename Visitor>
void VisitExplorationCamp(int originX, int originY, std::uint32_t seed, Visitor& visit) {
    if (originX != 400 && originX != 416) { return; }
    const int center = CampCenterY(seed);
    if (originY != (center > 0 ? 0 : -VoxelWorld::ChunkSize)) { return; }

    const int floor = HighlandPlainSurface + 1;
    const int entrance = originX + 3;
    constexpr int width = 5;
    for (int x = entrance; x < entrance + width; ++x) {
        for (int y = center - 2; y <= center + 2; ++y) {
            visit(Cell{x, y, floor}, Block::Slate);
            visit(Cell{x, y, floor + 4}, Block::Planks);
        }
    }
    for (int z = floor + 1; z < floor + 4; ++z) {
        for (const int x : {entrance, entrance + width - 1}) {
            visit(Cell{x, center - 2, z}, Block::Bark);
            visit(Cell{x, center + 2, z}, Block::Bark);
        }
        for (int y = center - 1; y <= center + 1; ++y) {
            visit(Cell{entrance + width - 1, y, z}, Block::Planks);
        }
    }
    if (originX == 400) {
        visit(CampWorkbenchCell(seed), Block::Workbench);
    } else {
        visit(Cell{entrance + width - 2, center, floor + 1}, Block::Crystal);
    }
}

// Each lot owns its footprint, so it can be streamed independently.
template <typename Visitor>
void VisitFieldSettlement(int originX, int originY, Visitor& visit) {
    if (originX != 432 || (originY != -32 && originY != -16 && originY != 0)) { return; }
    constexpr int ground = HighlandPlainSurface;
    for (int y = originY; y < originY + VoxelWorld::ChunkSize; ++y) {
        visit(Cell{438, y, ground}, Block::Slate);
        visit(Cell{439, y, ground}, Block::Slate);
    }
    const bool plaza = originY == -16;
    const int front = originY + 4;
    for (int y = front; y <= front + 6; ++y) {
        for (int x = 440; x <= 446; ++x) {
            visit(Cell{x, y, ground}, Block::Planks);
            if (plaza) { continue; }
            visit(Cell{x, y, ground + 4}, Block::Planks);
            if (x != 440 && x != 446 && y != front && y != front + 6) { continue; }
            for (int z = 1; z <= 3; ++z) {
                if (x == 440 && y >= front + 2 && y <= front + 3 && z <= 2) { continue; }
                visit(Cell{x, y, ground + z}, z == 1 ? Block::Slate : Block::Bark);
            }
        }
    }
    if (plaza) {
        visit(Cell{444, front + 3, ground + 1}, Block::Workbench);
        visit(Cell{446, front + 3, ground + 1}, Block::Crystal);
    }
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
            const bool highlands = revision >= HighlandTerrainRevision && x >= 112;
            int top = highlands ? HighlandSurfaceForRevision(x, y, seed, revision)
                : regional ? (x < 24 ? static_cast<int>(variation % 2) : RegionalSurface(x, y, seed))
                           : (x < 28 ? 0 : static_cast<int>(variation % 3));
            const auto biome = OuterBiomeAt(x, revision);
            const auto cover = OuterBiomeCover(biome);
            top = OuterBiomeSurface(x, y, seed, biome, top);
            const bool waterways = revision >= WaterwaysTerrainRevision && x >= RiverStartX;
            if (waterways) {
                top = std::min(top, WaterwayBedCeiling(x, y, seed));
            }
            const bool coast = revision >= CoastTerrainRevision && x <= CoastStartX;
            if (coast) {
                const auto offshore = static_cast<std::int64_t>(CoastStartX) - x;
                top = -static_cast<int>(std::min<std::int64_t>(8, offshore / 3));
            }
            if (revision >= CoastTerrainRevision) { top -= RavineDepth(x, y, seed); }
            const int bottom = highlands || coast ? -12 : -3;
            for (int z = bottom; z <= top; ++z) {
                const bool caves = revision >= CaveTerrainRevision;
                if (revision >= AmberTerrainRevision && x >= 127 && x <= 128 && y == 9 && z == 0) {
                    visit(Cell{x, y, z}, Block::AmberOre);
                    continue;
                }
                const bool gallery = revision >= GalleryTerrainRevision;
                if (revision >= GallerySuppliesTerrainRevision && x == GalleryCache.x &&
                    y == GalleryCache.y && z == GalleryCache.z) {
                    visit(GalleryCache, Block::SupplyCache);
                    continue;
                }
                if ((caves && IsCaveAir(x, y, z)) || (gallery && IsAbandonedGalleryAir(x, y, z))) { continue; }
                if (gallery) {
                    const Block fixture = AbandonedGalleryFixture(x, y, z);
                    if (fixture != Block::Air) {
                        visit(Cell{x, y, z}, fixture);
                        continue;
                    }
                }
                Block material = caves && IsCaveOre(x, y, z, seed) ? Block::CrystalOre : Block::Shale;
                if (highlands && z < -3) {
                    const auto ore = SampleTerrain(x + z * 37, y, seed);
                    const auto interval = z <= -8 ? 13u : 37u;
                    material = ore % interval == 0 ? Block::CrystalOre : Block::Slate;
                }
                if (z == top && IsSnowyHighland(x, top, revision)) {
                    material = Block::Snow;
                } else if (cover != Block::Air && z >= top - (biome == OuterBiome::Desert ? 2 : 0)) {
                    material = cover;
                } else if (z == top) {
                    const auto density = regional && !highlands && region == FrontierRegion::Plateau ? 7u : 29u;
                    if (SampleTerrain(x, y, seed) % density == 0) {
                        material = Block::Crystal;
                    } else if (regional) {
                        material = (highlands ? HighlandRegionAt(x) != HighlandRegion::Mountains
                                              : region == FrontierRegion::Meadow) ? Block::Grass : Block::Slate;
                    }
                }
                visit(Cell{x, y, z}, material);
                if (revision >= MeadowPlantsTerrainRevision && x >= 112 && x < 144 &&
                    z == top && material == Block::Grass) {
                    const auto plant = SampleTerrain(x, y, seed ^ 0x39df732bu) % 20;
                    if (plant < 4) {
                        visit(Cell{x, y, z + 1}, plant == 0 ? Block::MeadowFlower : Block::MeadowTuft);
                    }
                }
            }
            if (revision >= WildPlantsTerrainRevision && top >= WaterSurfaceZ) {
                const auto patch = SampleTerrain(x, y, seed ^ 0x84a691c5u);
                if (biome == OuterBiome::Desert && patch % 23 == 0) {
                    visit(Cell{x, y, top + 1}, Block::DesertPlant);
                } else if (biome == OuterBiome::Swamp && patch % 13 == 0) {
                    visit(Cell{x, y, top + 1}, Block::SwampFungus);
                }
            }
            if (waterways || coast) {
                for (int z = top + 1; z <= WaterSurfaceZ; ++z) {
                    visit(Cell{x, y, z}, Block::Water);
                }
            }
        }
    }
    if (revision >= SettlementTerrainRevision) { VisitFieldSettlement(originX, originY, visit); }
    if (revision >= CampTerrainRevision) { VisitExplorationCamp(originX, originY, seed, visit); }
    if (revision >= GroveTerrainRevision) { VisitHighlandGrove(originX, originY, seed, revision, visit); }
}

}
