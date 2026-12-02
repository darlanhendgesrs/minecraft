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

    std::set<std::tuple<int, int, int>> cells;
    int trunks = 0;
    VisitPlantedTree({-16, 0, 1}, [&](Cell cell, Block block) {
        assert(cells.emplace(cell.x, cell.y, cell.z).second);
        assert(cell.z >= 1);
        trunks += block == Block::Bark;
    });
    assert(trunks == 3 && cells.size() > 3);
}
