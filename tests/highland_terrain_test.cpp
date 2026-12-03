#include "../Source/Estratos/island_terrain.h"

#include <cassert>
#include <cstdlib>

int main() {
    using namespace estratos;
    constexpr std::uint32_t seed = 1729;

    assert(HighlandRegionAt(112) == HighlandRegion::Plains);
    assert(HighlandRegionAt(144) == HighlandRegion::Hills);
    assert(HighlandRegionAt(208) == HighlandRegion::Mountains);
    assert(HighlandSurface(175, 0, seed) > HighlandSurface(143, 0, seed));
    assert(HighlandSurface(239, 0, seed) > HighlandSurface(175, 0, seed));

    for (int y = -24; y <= 24; ++y) {
        assert(std::abs(RegionalSurface(111, y, seed) - HighlandSurface(112, y, seed)) <= 1);
        for (int x = 112; x < 384; ++x) {
            assert(std::abs(HighlandSurface(x, y, seed) - HighlandSurface(x + 1, y, seed)) <= 1);
            assert(std::abs(HighlandSurface(x, y, seed) - HighlandSurface(x, y + 1, seed)) <= 1);
        }
    }

    VoxelWorld highland;
    VoxelWorld legacy;
    VisitFrontierColumn(224, 0, seed, [&](Cell cell, Block block) {
        highland.Set(cell, block);
    }, HighlandTerrainRevision);
    VisitFrontierColumn(224, 0, seed, [&](Cell cell, Block block) {
        legacy.Set(cell, block);
    }, AllDirectionsTerrainRevision);

    int slate = 0;
    int shallowOre = 0;
    int deepOre = 0;
    for (int y = 0; y < VoxelWorld::ChunkSize; ++y) {
        for (int x = 224; x < 224 + VoxelWorld::ChunkSize; ++x) {
            assert(legacy.Get({x, y, -4}) == Block::Air);
            for (int z = -12; z <= -4; ++z) {
                const auto block = highland.Get({x, y, z});
                assert(block == Block::Slate || block == Block::CrystalOre);
                if (block == Block::Slate) {
                    ++slate;
                } else if (z <= -8) {
                    ++deepOre;
                } else {
                    ++shallowOre;
                }
            }
        }
    }
    assert(slate > 0);
    assert(deepOre * 4 > shallowOre * 5);

    for (const int originX : {112, 160, 208}) {
        int paleTrunks = 0;
        int needleBlocks = 0;
        VisitFrontierColumn(originX, 0, seed, [&](Cell cell, Block block) {
            if (block == Block::PaleBark) { ++paleTrunks; }
            if (block == Block::NeedleLeaves) { ++needleBlocks; }
            assert(cell.x >= originX && cell.x < originX + VoxelWorld::ChunkSize);
            assert(cell.y >= 0 && cell.y < VoxelWorld::ChunkSize);
            if (cell.y <= 1) {
                assert(cell.z <= HighlandSurface(cell.x, cell.y, seed));
            }
        }, GroveTerrainRevision);
        assert((paleTrunks > 0) == (originX == 112));
        assert((needleBlocks > 0) == (originX == 160));
        VisitFrontierColumn(originX, 0, seed, [](Cell, Block block) {
            assert(block != Block::PaleBark && block != Block::NeedleLeaves);
        }, HighlandTerrainRevision);
    }

    int flowers = 0;
    int tufts = 0;
    VoxelWorld meadow;
    VisitFrontierColumn(112, 0, seed, [&](Cell cell, Block block) {
        meadow.Set(cell, block);
        flowers += block == Block::MeadowFlower;
        tufts += block == Block::MeadowTuft;
    }, MeadowPlantsTerrainRevision);
    assert(flowers > 0 && tufts > flowers);
    for (int x = 112; x < 128; ++x) {
        for (int y = 0; y < 16; ++y) {
            if (IsMeadowPlant(meadow.Get({x, y, HighlandPlainSurface + 1}))) {
                assert(meadow.Get({x, y, HighlandPlainSurface}) == Block::Grass);
            }
        }
    }
    VisitFrontierColumn(112, 0, seed, [](Cell, Block block) {
        assert(!IsMeadowPlant(block));
    }, GroveTerrainRevision);

    for (const auto valleySeed : {0u, seed, 9999u}) {
        const int center = ValleyCenterY(valleySeed);
        assert(HighlandSurfaceForRevision(256, center, valleySeed, ValleyTerrainRevision) == 2);
        for (int x = 223; x < 384; ++x) {
            assert(HighlandSurfaceForRevision(x, 0, valleySeed, ValleyTerrainRevision)
                == HighlandSurface(x, 0, valleySeed));
            for (int y = center - 30; y <= center + 30; ++y) {
                const int surface = HighlandSurfaceForRevision(x, y, valleySeed, ValleyTerrainRevision);
                assert(std::abs(surface - HighlandSurfaceForRevision(x + 1, y, valleySeed, ValleyTerrainRevision)) <= 1);
                assert(std::abs(surface - HighlandSurfaceForRevision(x, y + 1, valleySeed, ValleyTerrainRevision)) <= 1);
            }
        }
        VoxelWorld valley;
        VisitFrontierColumn(256, 32, valleySeed, [&](Cell cell, Block block) {
            valley.Set(cell, block);
        }, ValleyTerrainRevision);
        assert(valley.Get({256, center, 2}) != Block::Air);
        assert(valley.Get({256, center, 3}) == Block::Air);
        VisitFrontierColumn(256, 32, valleySeed, [&](Cell cell, Block block) {
            valley.Set(cell, block);
        }, MeadowPlantsTerrainRevision);
        assert(valley.Get({256, center, 4}) != Block::Air);
    }

    const int center = ValleyCenterY(seed);
    VoxelWorld waterways;
    for (int x = 240; x <= 336; x += VoxelWorld::ChunkSize) {
        VisitFrontierColumn(x, 32, seed, [&](Cell cell, Block block) {
            waterways.Set(cell, block);
        }, WaterwaysTerrainRevision);
    }
    assert(waterways.Get({247, center, WaterSurfaceZ}) != Block::Water);
    for (int x = RiverStartX; x <= 336; ++x) {
        assert(waterways.Get({x, center, WaterSurfaceZ}) == Block::Water);
        assert(waterways.Get({x, center, WaterSurfaceZ + 1}) == Block::Air);
    }
    assert(waterways.Get({256, center + 4, WaterSurfaceZ}) != Block::Water);
    assert(waterways.Get({LakeCenterX, center + 4, WaterSurfaceZ}) == Block::Water);
    assert(waterways.Get({LakeCenterX, center, 0}) == Block::Water);
    VisitFrontierColumn(256, 32, seed, [](Cell, Block block) {
        assert(block != Block::Water);
    }, ValleyTerrainRevision);

    const auto generate = [seed](int x, int y, int revision) {
        VoxelWorld world;
        VisitFrontierColumn(x, y, seed, [&](Cell cell, Block block) {
            world.Set(cell, block);
        }, revision);
        return world;
    };
    constexpr int offshoreX = -97;
    const auto coast = generate(-112, 0, CoastTerrainRevision);
    const auto oldCoast = generate(-112, 0, WaterwaysTerrainRevision);
    assert(coast.Get({offshoreX, 0, WaterSurfaceZ}) == Block::Water);
    assert(coast.Get({offshoreX, 0, -7}) == Block::Water);
    assert(DefinitionFor(coast.Get({offshoreX, 0, -8})).solid);
    assert(oldCoast.Get({offshoreX, 0, WaterSurfaceZ}) != Block::Water);
    assert(generate(-80, 0, CoastTerrainRevision).Get({CoastStartX + 1, 0, WaterSurfaceZ}) != Block::Water);

    const int ravineY = -24 - static_cast<int>(SampleTerrain(1, 0, seed) % 8);
    const int ravineTop = HighlandSurfaceForRevision(256, ravineY, seed, CoastTerrainRevision);
    const auto ravine = generate(256, -32, CoastTerrainRevision);
    const auto oldRavine = generate(256, -32, WaterwaysTerrainRevision);
    assert(RavineDepth(256, ravineY, seed) == 7);
    assert(ravine.Get({256, ravineY, ravineTop}) == Block::Air);
    assert(DefinitionFor(ravine.Get({256, ravineY, ravineTop - 7})).solid);
    assert(DefinitionFor(oldRavine.Get({256, ravineY, ravineTop})).solid);
    assert(RavineDepth(224, ravineY, seed) == 0);
    assert(RavineDepth(288, ravineY, seed) == 0);

    assert(generate(400, 0, OuterBiomesTerrainRevision).Get({400, 0, 4}) == Block::Grass);
    const auto desert = generate(480, 0, OuterBiomesTerrainRevision);
    const int duneTop = OuterBiomeSurface(480, 0, seed, OuterBiome::Desert, 4);
    assert(duneTop > 4);
    assert(desert.Get({480, 0, duneTop}) == Block::Sand);
    assert(desert.Get({480, 0, duneTop - 2}) == Block::Sand);
    assert(generate(512, 0, OuterBiomesTerrainRevision).Get({512, 0, 4}) == Block::DryGrass);
    const int swampY = -12 + static_cast<int>(SampleTerrain(0, 3, seed) % 7);
    const auto swamp = generate(576, -16, OuterBiomesTerrainRevision);
    assert(swamp.Get({591, swampY, -1}) == Block::Peat);
    assert(swamp.Get({591, swampY, WaterSurfaceZ}) == Block::Water);
    assert(generate(480, 0, CoastTerrainRevision).Get({480, 0, duneTop}) != Block::Sand);

    for (int x = 383; x < 640; ++x) {
        const auto surface = [seed](int px, int py) {
            return OuterBiomeSurface(px, py, seed, OuterBiomeAt(px, OuterBiomesTerrainRevision),
                HighlandSurfaceForRevision(px, py, seed, OuterBiomesTerrainRevision));
        };
        assert(std::abs(surface(x, 0) - surface(x + 1, 0)) <= 1);
    }

    for (const int originX : {448, 576}) {
        const auto plants = generate(originX, 0, WildPlantsTerrainRevision);
        const auto previous = generate(originX, 0, OuterBiomesTerrainRevision);
        const auto expected = originX == 448 ? Block::DesertPlant : Block::SwampFungus;
        int count = 0;
        for (int x = originX; x < originX + 16; ++x) {
            for (int y = 0; y < 16; ++y) {
                for (int z = WaterSurfaceZ + 1; z <= HighlandPlainSurface + 7; ++z) {
                    if (plants.Get({x, y, z}) != expected) { continue; }
                    ++count;
                    assert(plants.Get({x, y, z - 1}) == PlantSubstrate(expected));
                    assert(previous.Get({x, y, z}) == Block::Air);
                }
            }
        }
        assert(count > 0);
    }
    assert(SwampFogWeight(575.9, OuterBiomesTerrainRevision) == 0.0);
    assert(SwampFogWeight(582.0, OuterBiomesTerrainRevision) == 0.5);
    assert(SwampFogWeight(588.0, OuterBiomesTerrainRevision) == 1.0);
    assert(SwampFogWeight(600.0, CoastTerrainRevision) == 0.0);
    const auto snow = generate(224, 0, SnowTerrainRevision);
    const auto preSnow = generate(224, 0, WildPlantsTerrainRevision);
    const int peak = HighlandSurfaceForRevision(239, 0, seed, SnowTerrainRevision);
    assert(peak >= SnowLine);
    assert(snow.Get({239, 0, peak}) == Block::Snow);
    assert(preSnow.Get({239, 0, peak}) != Block::Snow);
    assert(snow.Get({239, 0, peak - 1}) == preSnow.Get({239, 0, peak - 1}));
    assert(!IsSnowyHighland(239, SnowLine - 1, SnowTerrainRevision));
    assert(!IsSnowyHighland(480, SnowLine + 1, SnowTerrainRevision));
    assert(RiverCurrentStrength(waterways, {256, center, WaterSurfaceZ}, seed, WaterwaysTerrainRevision) == 1.0);
    assert(RiverCurrentStrength(waterways, {LakeCenterX, center, WaterSurfaceZ}, seed, WaterwaysTerrainRevision) == 0.0);
    assert(RiverCurrentStrength(waterways, {256, center, WaterSurfaceZ + 1}, seed, WaterwaysTerrainRevision) == 0.0);
    assert(RiverCurrentStrength(waterways, {256, center, WaterSurfaceZ}, seed, ValleyTerrainRevision) == 0.0);
    int shortTrunks = 0;
    int tallTrunks = 0;
    for (int originY = -64; originY <= 64; originY += VoxelWorld::ChunkSize) {
        const auto varied = generate(112, originY, VariedGroveTerrainRevision);
        const auto old = generate(112, originY, SnowTerrainRevision);
        for (int x : {116, 123}) {
            for (int y = originY; y < originY + VoxelWorld::ChunkSize; ++y) {
                if (old.Get({x, y, 5}) != Block::PaleBark) { continue; }
                assert(old.Get({x, y, 8}) != Block::PaleBark);
                assert(varied.Get({x, y, 7}) == Block::PaleBark);
                if (varied.Get({x, y, 8}) == Block::PaleBark) {
                    ++tallTrunks;
                    assert(varied.Get({x + 2, y, 8}) == Block::Leaves);
                } else {
                    ++shortTrunks;
                }
            }
        }
    }
    assert(shortTrunks > 0 && tallTrunks > 0);
    for (const auto campSeed : {0u, seed, 9999u}) {
        const int centerY = CampCenterY(campSeed);
        const int originY = centerY > 0 ? 0 : -VoxelWorld::ChunkSize;
        const int floor = HighlandPlainSurface + 1;
        VoxelWorld camp;
        for (int x : {416, 400}) {
            VisitFrontierColumn(x, originY, campSeed, [&](Cell cell, Block block) {
                camp.Set(cell, block);
            }, CampTerrainRevision);
        }
        assert(camp.Get({403, centerY, floor}) == Block::Slate);
        assert(camp.Get({403, centerY, floor + 1}) == Block::Air);
        assert(camp.Get({403, centerY, floor + 4}) == Block::Planks);
        assert(camp.Get({406, centerY, floor + 1}) == Block::Workbench);
        assert(camp.Get({422, centerY, floor + 1}) == Block::Crystal);
        assert(generate(400, originY, VariedGroveTerrainRevision).Get({406, centerY, floor + 1}) == Block::Air);
    }
    VoxelWorld gallery;
    for (const int originX : {128, 112, 96}) {
        VisitFrontierColumn(originX, 0, seed, [&](Cell cell, Block block) {
            gallery.Set(cell, block);
        }, GalleryTerrainRevision);
    }
    for (int x = 106; x <= 133; ++x) {
        for (int z = -1; z <= 1; ++z) { assert(gallery.Get({x, 4, z}) == Block::Air); }
        assert(DefinitionFor(gallery.Get({x, 4, -2})).solid);
        assert(DefinitionFor(gallery.Get({x, 4, 2})).solid);
    }
    assert(gallery.Get({116, 8, 0}) == Block::Air);
    assert(gallery.Get({129, 8, 0}) == Block::Air);
    assert(gallery.Get({116, 9, 0}) == Block::CrystalOre);
    assert(gallery.Get({129, 9, 0}) == Block::CrystalOre);
    assert(DefinitionFor(generate(112, 0, CampTerrainRevision).Get({116, 8, 0})).solid);
    assert(gallery.Get(GalleryCache) == Block::Air);
    assert(generate(128, 0, GallerySuppliesTerrainRevision).Get(GalleryCache) == Block::SupplyCache);
    assert(DefinitionFor(generate(128, 0, GallerySuppliesTerrainRevision).Get({131,7,-2})).solid);
    for (const int originY : {0, -32, -16}) {
        const auto village = generate(432, originY, SettlementTerrainRevision);
        const auto previous = generate(432, originY, GallerySuppliesTerrainRevision);
        assert(village.Get({438, originY, 4}) == Block::Slate);
        assert(previous.Get({438, originY, 4}) == Block::Grass);
        if (originY == -16) {
            assert(village.Get({444, -9, 5}) == Block::Workbench);
            assert(village.Get({446, -9, 5}) == Block::Crystal);
        } else {
            assert(village.Get({440, originY + 6, 5}) == Block::Air);
            assert(village.Get({440, originY + 6, 6}) == Block::Air);
            assert(village.Get({440, originY + 6, 8}) == Block::Planks);
        }
    }
    assert(generate(112, 0, AmberTerrainRevision).Get({127,9,0}) == Block::AmberOre);
    assert(generate(128, 0, AmberTerrainRevision).Get({128,9,0}) == Block::AmberOre);
    assert(generate(128, 0, SettlementTerrainRevision).Get({128,9,0}) != Block::AmberOre);
    assert(!CanMine(Block::AmberOre, Tool::Hand) && CanMine(Block::AmberOre, Tool::Pickaxe));
}
