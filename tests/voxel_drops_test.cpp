#include "../Source/Estratos/voxel_drops.h"

#include <cassert>

int main() {
    using namespace estratos;
    constexpr Cell cell{-5, 0, 3};
    assert(BlockDrop(Block::Bark, cell, 1729) == Resource::Wood);
    assert(BlockDrop(Block::CrystalOre, cell, 1729) == Resource::Crystal);
    assert(BlockDrop(Block::Air, cell, 1729) == Resource::None);

    int saplings = 0;
    for (int x = -16; x < 16; ++x) {
        const Cell leaf{x, 4, 5};
        const auto drop = BlockDrop(Block::Leaves, leaf, 1729);
        assert(drop == BlockDrop(Block::Leaves, leaf, 1729));
        assert(drop == Resource::None || drop == Resource::Sapling);
        saplings += drop == Resource::Sapling;
    }
    assert(saplings > 0 && saplings < 32);
}
