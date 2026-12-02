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
}
