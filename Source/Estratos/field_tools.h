#pragma once

#include "voxel_world.h"

namespace estratos {

enum class Tool : int { Hand, Axe, Pickaxe };

inline double MiningSeconds(Block block, Tool tool) {
    switch (block) {
        case Block::Leaves: return .22;
        case Block::Bark: return tool == Tool::Axe ? .35 : 1.0;
        case Block::Crystal:
        case Block::CrystalOre: return tool == Tool::Pickaxe ? .55 : 1.65;
        case Block::Shale:
        case Block::Slate: return tool == Tool::Pickaxe ? .35 : 1.1;
        case Block::Grass: return .45;
        case Block::Air: return 0.0;
    }
    return 0.0;
}

inline bool CraftTool(Tool tool, bool& owned, int& wood, int& rock) {
    const int woodCost = tool == Tool::Axe ? 2 : 1;
    const int rockCost = tool == Tool::Axe ? 1 : 2;
    if (tool == Tool::Hand || owned || wood < woodCost || rock < rockCost) {
        return false;
    }
    wood -= woodCost;
    rock -= rockCost;
    owned = true;
    return true;
}

template <typename Visitor>
void VisitPlantedTree(Cell root, Visitor visit) {
    for (int z = 0; z < 3; ++z) {
        visit(Cell{root.x, root.y, root.z + z}, Block::Bark);
    }
    for (int z = 2; z <= 3; ++z) {
        for (int y = -1; y <= 1; ++y) {
            for (int x = -1; x <= 1; ++x) {
                if (x == 0 && y == 0 && z == 2) { continue; }
                if (z == 3 && x*x + y*y > 1) { continue; }
                visit(Cell{root.x + x, root.y + y, root.z + z}, Block::Leaves);
            }
        }
    }
}

}
