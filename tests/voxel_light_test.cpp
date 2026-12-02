#include "../Source/Estratos/voxel_light.h"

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
}
