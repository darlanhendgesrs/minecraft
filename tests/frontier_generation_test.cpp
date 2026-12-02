#include "../Source/Estratos/island_terrain.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld eastFirst, westFirst;
    const auto generate = [](VoxelWorld& world, int x, int y, int seed) {
        VisitFrontierColumn(x, y, seed, [&](Cell position, Block material) {
            world.Set(position, material);
        });
    };
    generate(eastFirst, 32, -16, 1729);
    generate(eastFirst, 16, -16, 1729);
    generate(westFirst, 16, -16, 1729);
    generate(westFirst, 32, -16, 1729);
    assert(eastFirst.Get({23,-1,0}) == Block::Air);
    assert(eastFirst.Get({24,-1,0}) != Block::Air);
    assert(eastFirst.Get({47,-1,-3}) != Block::Air);
    for (int x = 16; x < 48; ++x) {
        for (int y = -16; y < 0; ++y) {
            for (int z = -4; z <= 3; ++z) {
                assert(eastFirst.Get({x,y,z}) == westFirst.Get({x,y,z}));
            }
        }
    }
    VoxelWorld regional, regionalReverse;
    const auto grow = [](VoxelWorld& world, int x) {
        VisitFrontierColumn(x, 0, 1729, [&](Cell position, Block material) {
            world.Set(position, material);
        }, RegionalTerrainRevision);
    };
    for (int x = 16; x <= 96; x += 16) { grow(regional, x); }
    for (int x = 96; x >= 16; x -= 16) { grow(regionalReverse, x); }
    int grass = 0, slate = 0, plateauCrystals = 0;
    for (int x = 24; x < 112; ++x) {
        const int z = RegionalSurface(x, 0, 1729);
        if (x > 24) { assert(z - RegionalSurface(x-1, 0, 1729) <= 1); }
        assert(regional.Get({x,0,z}) != Block::Air);
        for (int y = 0; y < 16; ++y) {
            for (int level = -3; level <= 6; ++level) {
                const Cell cell{x,y,level};
                const Block block = regional.Get(cell);
                assert(block == regionalReverse.Get(cell));
                grass += block == Block::Grass;
                slate += block == Block::Slate;
                plateauCrystals += x >= 80 && block == Block::Crystal;
            }
        }
    }
    assert(grass > 0 && slate > 0 && plateauCrystals > 0);
    assert(regional.Get({23,0,0}) == Block::Air);
    VoxelWorld cave;
    for (const int x : {96, 80}) {
        VisitFrontierColumn(x, 0, 1729, [&](Cell position, Block material) {
            cave.Set(position, material);
        }, CaveTerrainRevision);
    }
    for (int x = 89; x <= 108; ++x) {
        const int floor = x <= 94 ? 92 - x : -2;
        assert(cave.Get({x,4,floor}) != Block::Air);
        for (int dz = 1; dz <= 2; ++dz) { assert(cave.Get({x,4,floor+dz}) == Block::Air); }
    }
    assert(cave.Get({100,4,2}) != Block::Air);
    assert(cave.Get({100,2,0}) == Block::CrystalOre);
    assert(regional.Get({100,4,0}) != Block::Air);
    assert(SupportedTerrainRevision(1) == 1 && SupportedTerrainRevision(2) == 2);
    assert(SupportedTerrainRevision(42) == LegacyTerrainRevision);
    VoxelWorld allDirections;
    for (const Cell column : {Cell{-16,0,0}, Cell{0,-16,0}, Cell{0,0,0}, Cell{16,0,0}}) {
        assert(FrontierColumnMayExist(column.x, column.y, CurrentTerrainRevision));
        VisitFrontierColumn(column.x, column.y, 1729, [&](Cell position, Block material) {
            allDirections.Set(position, material);
        }, CurrentTerrainRevision);
    }
    assert(allDirections.Get({-11,0,0}) != Block::Air);
    assert(allDirections.Get({0,-8,0}) != Block::Air);
    assert(allDirections.Get({0,8,0}) != Block::Air);
    assert(allDirections.Get({24,0,0}) != Block::Air);
    assert(allDirections.Get({12,0,0}) == Block::Air);
    assert(allDirections.Get({0,0,0}) == Block::Air);
    assert(!FrontierColumnMayExist(-16, 0, CaveTerrainRevision));
    assert(!FrontierIncludes(0, -8, CaveTerrainRevision));
    assert(SupportedTerrainRevision(CaveTerrainRevision) == CaveTerrainRevision);
}
