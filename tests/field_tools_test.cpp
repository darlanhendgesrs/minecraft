#include "../Source/Estratos/field_tools.h"

#include <cassert>
#include <set>
#include <tuple>

int main() {
    using namespace estratos;
    int wood = 2, rock = 3;
    bool axe = false;
    assert(CraftTool(Tool::Axe, axe, wood, rock));
    assert(axe && wood == 0 && rock == 2);
    assert(!CraftTool(Tool::Axe, axe, wood, rock));
    bool pickaxe = false;
    assert(!CraftTool(Tool::Pickaxe, pickaxe, wood, rock));
    assert(!pickaxe && wood == 0 && rock == 2);
    ++wood;
    assert(CraftTool(Tool::Pickaxe, pickaxe, wood, rock));
    assert(pickaxe && wood == 0 && rock == 0);
    assert(MiningSeconds(Block::Bark, Tool::Axe) < MiningSeconds(Block::Bark, Tool::Hand));
    assert(MiningSeconds(Block::CrystalOre, Tool::Pickaxe) < MiningSeconds(Block::CrystalOre, Tool::Axe));
    assert(MiningSeconds(Block::Slate, Tool::Axe) == MiningSeconds(Block::Slate, Tool::Hand));

    wood = 4;
    rock = 3;
    bool shovel = false;
    bool hoe = false;
    assert(CraftTool(Tool::Shovel, shovel, wood, rock));
    assert(CraftTool(Tool::Hoe, hoe, wood, rock));
    assert(wood == 1 && rock == 0);
    assert(MiningSeconds(Block::Sand, Tool::Shovel) < MiningSeconds(Block::Sand, Tool::Hand));
    assert(CanTill(Block::Grass, Block::MeadowTuft, Tool::Hoe));
    assert(!CanTill(Block::Grass, Block::Water, Tool::Hoe));
    assert(!CanTill(Block::Grass, Block::Air, Tool::Shovel));
    assert(!CanMine(Block::CrystalOre, Tool::Hand));
    assert(CanMine(Block::CrystalOre, Tool::Pickaxe));
    assert(CanMine(Block::Crystal, Tool::Hand));
    int planks = 0;
    assert(CraftPlanks(10, wood, planks) == 1 && wood == 0 && planks == 4);
    assert(CraftPlanks(1, wood, planks) == 0 && planks == 4);
    wood = 5;
    assert(CraftPlanks(1, wood, planks) == 1 && wood == 4 && planks == 8);
    assert(CraftPlanks(wood, wood, planks) == 4 && wood == 0 && planks == 24);
    assert(DefinitionFor(Block::Planks).drop == Resource::Planks);

    int benches = 0;
    assert(CraftWorkbench(planks, benches) && planks == 20 && benches == 1);
    int tooFew = 3;
    assert(!CraftWorkbench(tooFew, benches) && tooFew == 3 && benches == 1);
    int uses = 0;
    rock = 1;
    assert(!RepairTool(Tool::Pickaxe, false, uses, rock));
    assert(!RepairTool(Tool::Hand, true, uses, rock));
    assert(RepairTool(Tool::Pickaxe, true, uses, rock));
    assert(uses == ToolMaxUses && rock == 0);
    assert(!RepairTool(Tool::Pickaxe, true, uses, rock));
    assert(DefinitionFor(Block::Workbench).drop == Resource::Workbench);

    int crystals = 1;
    int berries = std::numeric_limits<int>::max() - 2;
    assert(!TradeCrystalForBerries(crystals, berries) && crystals == 1);
    berries = 0;
    assert(TradeCrystalForBerries(crystals, berries) && crystals == 0 && berries == 3);
    assert(!TradeCrystalForBerries(crystals, berries) && berries == 3);

    std::set<std::tuple<int, int, int>> cells;
    int trunks = 0;
    VisitPlantedTree({-16, 0, 1}, [&](Cell cell, Block block) {
        assert(cells.emplace(cell.x, cell.y, cell.z).second);
        assert(cell.z >= 1);
        trunks += block == Block::Bark;
    });
    assert(trunks == 3 && cells.size() > 3);
    int amber = 1;
    int stock = 0;
    assert(TradeAmberForBerries(amber, stock) && amber == 0 && stock == 12);
    assert(!TradeAmberForBerries(amber, stock) && stock == 12);
    bool glider = false;
    int boards = 4;
    int timber = 1;
    assert(!CraftGlider(glider, boards, timber) && boards == 4 && timber == 1);
    ++timber;
    assert(CraftGlider(glider, boards, timber) && glider && boards == 0 && timber == 0);
    assert(!CraftGlider(glider, boards, timber));
}
