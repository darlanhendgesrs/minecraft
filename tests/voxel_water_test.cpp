#include "../Source/Estratos/voxel_water.h"

#include <cassert>
#include <vector>

int main() {
    using namespace estratos;
    VoxelWorld world;
    const auto drop = [&world](Cell opening) {
        std::vector<Cell> cells;
        VisitWaterDrop(world, opening, [&](Cell cell) { cells.push_back(cell); });
        return cells;
    };
    world.Set({15,0,1}, Block::Water);
    world.Set({16,0,-2}, Block::Slate);
    assert(drop({17,0,1}).empty());
    auto cells = drop({16,0,1});
    assert(cells.size() == 3 && cells.back().z == -1);
    world.Set({16,0,1}, Block::Slate);
    assert(drop({16,0,1}).empty());
    cells = drop({15,0,0});
    assert(cells.size() == MaxWaterDrop && cells.back().z == 1 - MaxWaterDrop);
    assert(drop({15,0,2}).empty());
    world.Set({0,0,WaterFloor + 1}, Block::Water);
    cells = drop({0,0,WaterFloor});
    assert(cells.size() == 1 && cells.back().z == WaterFloor);
}
