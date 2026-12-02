#pragma once

#include "island_terrain.h"

namespace estratos {

inline Resource BlockDrop(Block block, Cell position, std::uint32_t seed) {
    const auto& definition = DefinitionFor(block);
    if (definition.dropInterval == 1) { return definition.drop; }
    const auto leafSeed = seed ^ (static_cast<std::uint32_t>(position.z) * 0x9e3779b9u);
    return SampleTerrain(position.x, position.y, leafSeed) % definition.dropInterval == 0
        ? definition.drop : Resource::None;
}

}
