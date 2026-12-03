#pragma once

#include "voxel_world.h"

namespace estratos {

constexpr float BerryGrowthSeconds = 36.f;
constexpr int BerryHarvest = 3;

inline bool HasIrrigation(const VoxelWorld& world, Cell soil) {
    for (int dy = -2; dy <= 2; ++dy) {
        for (int dx = -2; dx <= 2; ++dx) {
            if (world.Get({soil.x + dx, soil.y + dy, soil.z}) == Block::Water) {
                return true;
            }
        }
    }
    return false;
}

constexpr Block BerryCropStage(float remaining) {
    return remaining <= 0.f ? Block::BerryRipe :
        remaining <= BerryGrowthSeconds / 2.f ? Block::BerryGrowing : Block::BerrySeedling;
}

}
