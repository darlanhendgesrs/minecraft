#include "../Source/Estratos/voxel_faces.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld world;
    const auto facesAt = [&world](Cell chunk) {
        int count = 0;
        VisitExposedChunkFaces(world, chunk, [&](Cell, Cell, Block) { ++count; });
        return count;
    };
    assert(facesAt({0,0,0}) == 0);
    world.Set({0,0,0}, Block::Shale);
    assert(facesAt({0,0,0}) == 6);
    world.Set({-1,0,0}, Block::Crystal);
    assert(facesAt({0,0,0}) == 5);
    assert(facesAt({-16,0,0}) == 5);
    world.Set({1,0,0}, Block::Shale);
    assert(facesAt({0,0,0}) == 9);
    world.Set({-1,0,0}, Block::Air);
    assert(facesAt({0,0,0}) == 10);
    world.Set({0,0,1}, Block::MeadowFlower);
    assert(facesAt({0,0,0}) == 10);
    VoxelWorld waters;
    waters.Set({15,0,0}, Block::Water);
    waters.Set({16,0,0}, Block::Water);
    waters.Set({15,0,-1}, Block::Slate);
    int waterFaces = 0;
    VisitExposedChunkFaces(waters.SnapshotForMeshing({0,0,0}), {0,0,0}, [&](Cell, Cell, Block block) {
        assert(block == Block::Water);
        ++waterFaces;
    });
    assert(waterFaces == 4);
}
