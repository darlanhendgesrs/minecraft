#pragma once

#include "voxel_world.h"

#include <algorithm>
#include <cstdint>

namespace estratos {

inline std::int64_t ChunkDistance(Cell a, Cell b) {
    const auto distance = [](int from, int to) {
        const auto delta = static_cast<std::int64_t>(from) - to;
        return delta < 0 ? -delta : delta;
    };
    return std::max({distance(a.x, b.x), distance(a.y, b.y), distance(a.z, b.z)});
}

constexpr int ImmediateChunkDistance = VoxelWorld::ChunkSize;
constexpr int LoadChunkDistance = 2 * VoxelWorld::ChunkSize;
constexpr int RetainChunkDistance = 3 * VoxelWorld::ChunkSize;

}
