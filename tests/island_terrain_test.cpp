#include "../Source/Estratos/island_terrain.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld first, repeat, other;
    GenerateIsland(first, 1729);
    GenerateIsland(repeat, 1729);
    GenerateIsland(other, 1730);
    int differences = 0;
    for (int x = -12; x <= 12; ++x) {
        for (int y = -12; y <= 12; ++y) {
            for (int z = -6; z <= 3; ++z) {
                const Cell cell{x,y,z};
                assert(first.Get(cell) == repeat.Get(cell));
                differences += first.Get(cell) != other.Get(cell);
            }
        }
    }
    assert(differences > 0);
    assert(first.Get({-2,0,1}) == Block::Crystal);
    assert(first.Get({2,0,1}) == Block::Crystal);
    GenerateSignalIsland(first);
    assert(first.Get({19,0,0}) == Block::Shale);
    for (int x = 11; x < 15; ++x) {
        assert(first.Get({x,0,0}) == Block::Air);
    }
}
