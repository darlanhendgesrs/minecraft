#include "../Source/Estratos/voxel_world.h"

#include <cassert>
#include <iostream>

int main() {
    using namespace estratos;
    VoxelWorld world;
    const Cell west{-1, -1, -1};
    const Cell inner{-16, -16, -16};
    const Cell beyond{-17, -16, -16};
    const Cell origin{0, 0, 0};

    assert(world.Get(west) == Block::Air);
    assert(!world.Set(west, Block::Air));
    assert(world.Set(west, Block::Shale));
    assert(world.Set(inner, Block::Crystal));
    assert(world.ChunkCount() == 1);
    assert(world.Set(beyond, Block::Shale));
    assert(world.Set(origin, Block::Crystal));
    assert(world.ChunkCount() == 3);
    assert(world.Get(west) == Block::Shale);
    assert(world.Get(inner) == Block::Crystal);
    assert(world.Get(beyond) == Block::Shale);
    assert(world.Get(origin) == Block::Crystal);
    assert(world.Set(west, Block::Crystal));
    assert(!world.Set(west, Block::Crystal));
    assert(world.Set(inner, Block::Air));
    assert(world.ChunkCount() == 3);
    assert(world.Set(west, Block::Air));
    assert(world.ChunkCount() == 2);
    assert(world.Get(west) == Block::Air);
    assert(world.Get(beyond) == Block::Shale);
    assert(world.Get(origin) == Block::Crystal);
    std::cout << "R01 OK\n";
}
