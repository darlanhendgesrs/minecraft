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

inline bool HasPollination(const VoxelWorld& world, Cell soil, bool dryDaylight) {
    if (!dryDaylight) { return false; }
    for (int dy = -3; dy <= 3; ++dy) {
        const int reach = 3 - (dy < 0 ? -dy : dy);
        for (int dx = -reach; dx <= reach; ++dx) {
            if (world.Get({soil.x + dx, soil.y + dy, soil.z + 1}) == Block::MeadowFlower &&
                world.Get({soil.x + dx, soil.y + dy, soil.z}) == Block::Grass) {
                return true;
            }
        }
    }
    return false;
}

constexpr float CropGrowthRate(bool irrigated, bool pollinated) {
    return (irrigated ? 2.f : 1.f) * (pollinated ? 1.5f : 1.f);
}

constexpr Block BerryCropStage(float remaining) {
    return remaining <= 0.f ? Block::BerryRipe :
        remaining <= BerryGrowthSeconds / 2.f ? Block::BerryGrowing : Block::BerrySeedling;
}

constexpr float CerealGrowthSeconds = 48.f;
constexpr int CerealHarvest = 3;

constexpr float RootGrowthSeconds = 60.f;
constexpr int RootHarvest = 4;

constexpr Block CropStage(Block current, float remaining) {
    if (IsRootCrop(current)) {
        return remaining <= 0.f ? Block::RootRipe :
            remaining <= RootGrowthSeconds / 2.f ? Block::RootGrowing : Block::RootSeedling;
    }
    if (!IsCerealCrop(current)) { return BerryCropStage(remaining); }
    return remaining <= 0.f ? Block::CerealRipe :
        remaining <= CerealGrowthSeconds / 2.f ? Block::CerealGrowing : Block::CerealSeedling;
}

inline bool ApplyCompost(float& remaining, int& saplings) {
    if (remaining <= 0.f || saplings <= 0) { return false; }
    --saplings;
    remaining = remaining > 12.f ? remaining - 12.f : 0.f;
    return true;
}

}
