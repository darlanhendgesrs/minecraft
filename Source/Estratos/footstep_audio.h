#pragma once

#include "block_catalog.h"

namespace estratos {

struct FootstepProfile {
    double duration;
    double toneHz;
    double texture;
};

constexpr FootstepProfile FootstepFor(Block surface) {
    switch (surface) {
        case Block::Bark:
        case Block::PaleBark:
        case Block::Planks:
        case Block::Workbench: return {.10, 155., .18};
        case Block::Snow: return {.16, 55., .42};
        case Block::Grass:
        case Block::DryGrass:
        case Block::Sand:
        case Block::Peat:
        case Block::TilledSoil: return {.13, 75., .35};
        default: return {.085, 245., .24};
    }
}

constexpr FootstepProfile MiningImpactFor(Block material) {
    switch (DefinitionFor(material).drop) {
        case Resource::Crystal:
        case Resource::Amber: return {.17, 740., .23};
        case Resource::Wood:
        case Resource::Planks:
        case Resource::Workbench: return {.12, 210., .35};
        default: {
            const auto surface = FootstepFor(material);
            return {.11, surface.toneHz * 1.8, surface.texture};
        }
    }
}

}
