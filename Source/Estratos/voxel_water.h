#pragma once

#include "voxel_world.h"

namespace estratos {

inline constexpr int MaxWaterDrop = 8;
inline constexpr int WaterFloor = -12;

// A new opening accepts water from above or from a face-connected neighbor.
template <typename Visitor>
void VisitWaterDrop(const VoxelWorld& world, Cell opening, Visitor visit) {
    constexpr Cell inlets[] = {{0,0,1}, {1,0,0}, {-1,0,0}, {0,1,0}, {0,-1,0}};
    bool hasInlet = false;
    for (const Cell inlet : inlets) {
        if (world.Get({opening.x + inlet.x, opening.y + inlet.y, opening.z + inlet.z}) == Block::Water) {
            hasInlet = true;
            break;
        }
    }
    if (!hasInlet) { return; }

    for (int step = 0; step < MaxWaterDrop && opening.z >= WaterFloor; ++step, --opening.z) {
        if (world.Get(opening) != Block::Air) { break; }
        visit(opening);
    }
}

}
