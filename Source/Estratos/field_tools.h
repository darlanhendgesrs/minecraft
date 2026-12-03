#pragma once

#include "voxel_world.h"

#include <algorithm>
#include <limits>

namespace estratos {

struct ToolCost { int wood; int rock; };

constexpr ToolCost CostOf(Tool tool) {
    switch (tool) {
        case Tool::Axe: return {2, 1};
        case Tool::Pickaxe: return {1, 2};
        case Tool::Shovel: return {1, 1};
        case Tool::Hoe: return {2, 2};
        default: return {0, 0};
    }
}

inline bool CraftTool(Tool tool, bool& owned, int& wood, int& rock) {
    const auto cost = CostOf(tool);
    if (cost.wood == 0 || owned || wood < cost.wood || rock < cost.rock) { return false; }
    wood -= cost.wood;
    rock -= cost.rock;
    owned = true;
    return true;
}

inline int CraftPlanks(int requestedBatches, int& wood, int& planks) {
    constexpr int yield = 4;
    const int capacity = (std::numeric_limits<int>::max() - planks) / yield;
    const int batches = std::max(0, std::min({requestedBatches, wood, capacity}));
    wood -= batches;
    planks += batches * yield;
    return batches;
}

constexpr int ToolMaxUses = 64;

inline bool RepairTool(Tool tool, bool nearWorkbench, int& uses, int& rock) {
    if (tool == Tool::Hand || !nearWorkbench || uses >= ToolMaxUses || rock < 1) { return false; }
    --rock;
    uses = ToolMaxUses;
    return true;
}

inline bool CraftWorkbench(int& planks, int& workbenches) {
    if (planks < 4 || workbenches == std::numeric_limits<int>::max()) { return false; }
    planks -= 4;
    ++workbenches;
    return true;
}

constexpr int TradeBerryYield = 3;

inline bool TradeCrystalForBerries(int& crystals, int& berries) {
    if (crystals < 1 || berries > std::numeric_limits<int>::max() - TradeBerryYield) { return false; }
    --crystals;
    berries += TradeBerryYield;
    return true;
}

constexpr int AmberTradeYield = 12;

inline bool TradeAmberForBerries(int& amber, int& berries) {
    if (amber < 1 || berries > std::numeric_limits<int>::max() - AmberTradeYield) { return false; }
    --amber;
    berries += AmberTradeYield;
    return true;
}

inline bool CraftGlider(bool& owned, int& planks, int& wood) {
    if (owned || planks < 4 || wood < 2) { return false; }
    planks -= 4;
    wood -= 2;
    owned = true;
    return true;
}

inline bool CanTill(Block ground, Block above, Tool tool) {
    return tool == Tool::Hoe && (above == Block::Air || IsMeadowPlant(above)) &&
        (ground == Block::Grass || ground == Block::DryGrass || ground == Block::Peat);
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
