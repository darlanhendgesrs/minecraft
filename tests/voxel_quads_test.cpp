#include "../Source/Estratos/voxel_faces.h"

#include <cassert>
#include <set>
#include <tuple>

using namespace estratos;
using Face = std::tuple<int, int, int, int, int, int, Block>;

int VerifyCoverage(const VoxelWorld& world, Cell origin) {
    std::set<Face> expected;
    VisitExposedChunkFaces(world, origin, [&](Cell cell, Cell normal, Block material) {
        expected.emplace(cell.x, cell.y, cell.z, normal.x, normal.y, normal.z, material);
    });
    int quads = 0;
    VisitMergedChunkFaces(world, origin, [&](const VoxelQuad& quad) {
        ++quads;
        const int width = quad.width.x + quad.width.y + quad.width.z;
        const int height = quad.height.x + quad.height.y + quad.height.z;
        for (int u = 0; u < width; ++u) {
            for (int v = 0; v < height; ++v) {
                const Cell cell{
                    quad.cell.x + u * (quad.width.x != 0) + v * (quad.height.x != 0),
                    quad.cell.y + u * (quad.width.y != 0) + v * (quad.height.y != 0),
                    quad.cell.z + u * (quad.width.z != 0) + v * (quad.height.z != 0)
                };
                assert(expected.erase({cell.x, cell.y, cell.z,
                    quad.normal.x, quad.normal.y, quad.normal.z, quad.material}) == 1);
            }
        }
    });
    assert(expected.empty());
    return quads;
}

int main() {
    VoxelWorld world;
    for (int y = 0; y < 16; ++y) {
        for (int x = -16; x < 0; ++x) {
            world.Set({x, y, 0}, Block::Shale);
        }
    }
    assert(VerifyCoverage(world, {-16, 0, 0}) == 6);

    world.Set({0, 0, 0}, Block::Crystal);
    world.Set({-3, 5, 0}, Block::Air);
    world.Set({-4, 5, 0}, Block::Crystal);
    assert(VerifyCoverage(world, {-16, 0, 0}) > 6);
    assert(VerifyCoverage(world, {0, 0, 0}) == 5);
    const auto snapshot = world.SnapshotForMeshing({-16, 0, 0});
    assert(VerifyCoverage(snapshot, {-16, 0, 0}) == VerifyCoverage(world, {-16, 0, 0}));
    world.Set({0, 0, 0}, Block::Air);
    assert(snapshot.Get({0, 0, 0}) == Block::Crystal);
    assert(world.Get({0, 0, 0}) == Block::Air);
}
