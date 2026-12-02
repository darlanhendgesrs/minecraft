#pragma once

#include "island_terrain.h"

namespace estratos {

enum class Resource { None, Rock, Crystal, Wood, Sapling };

inline Resource BlockDrop(Block block, Cell position, std::uint32_t seed) {
    switch (block) {
        case Block::Shale:
        case Block::Grass:
        case Block::Slate: return Resource::Rock;
        case Block::Crystal:
        case Block::CrystalOre: return Resource::Crystal;
        case Block::Bark: return Resource::Wood;
        case Block::Leaves: {
            const auto leafSeed = seed ^ (static_cast<std::uint32_t>(position.z) * 0x9e3779b9u);
            return SampleTerrain(position.x, position.y, leafSeed) % 4 == 0
                ? Resource::Sapling : Resource::None;
        }
        case Block::Air: return Resource::None;
    }
    return Resource::None;
}

}
