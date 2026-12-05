#include "../Source/Estratos/leaf_decay.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld world;
    const Cell cut{15,0,0};
    world.Set({16,0,0}, Block::Leaves);
    world.Set({17,0,0}, Block::NeedleLeaves);
    world.Set({18,0,0}, Block::PaleBark);
    assert(UnsupportedLeavesAfterCut(world, cut).empty());
    world.Set({18,0,0}, Block::Air);
    world.Set({18,1,0}, Block::Bark);
    const auto fallen = UnsupportedLeavesAfterCut(world, cut);
    assert(fallen.size() == 2);
    assert(fallen.front().x == 16 && fallen.back().x == 17);
}
