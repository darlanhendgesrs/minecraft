#include "../Source/Estratos/voxel_light.h"
#include "../Source/Estratos/voxel_faces.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld world;
    world.Set({16,0,0}, Block::CrystalOre);
    assert(SampleVoxelLight(world, {15,0,0}) == 5);
    assert(SampleVoxelLight(world, {14,0,0}) == 4);
    assert(SampleVoxelLight(world, {10,0,0}) == 0);
    world.Set({15,0,0}, Block::Slate);
    assert(SampleVoxelLight(world, {14,0,0}) == 2);
    assert(SampleVoxelLight(world, {15,0,0}) == 0);
    world.Set({16,0,0}, Block::Air);
    assert(SampleVoxelLight(world, {14,0,0}) == 0);
    world.Set({13,0,0}, Block::Crystal);
    assert(SampleVoxelLight(world, {14,0,0}) == 5);
    VoxelWorld seam;
    seam.Set({16,16,0}, Block::Crystal);
    seam.Set({15,15,-1}, Block::Slate);
    seam.Set({14,15,-1}, Block::Slate);
    const auto snapshot = seam.SnapshotForMeshing({0,0,-16});
    const ChunkLightField lighting(snapshot, {0,0,-16});
    int litTops = 0;
    VisitMergedChunkFaces(snapshot, {0,0,-16}, [&](const VoxelQuad& quad) {
        if (quad.normal.z != 1) { return; }
        ++litTops;
        assert(quad.light == SampleVoxelLight(seam, {quad.cell.x, quad.cell.y, 0}));
    }, [&](Cell cell) { return lighting.At(cell); });
    assert(litTops == 2);
    seam.Set({16,16,0}, Block::Air);
    assert(ChunkLightField(seam, {0,0,-16}).At({15,15,0}) == 0);
}
