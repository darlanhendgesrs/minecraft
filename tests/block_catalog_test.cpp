#include "../Source/Estratos/block_catalog.h"

#include <cassert>

int main() {
    using namespace estratos;
    static_assert(static_cast<int>(Block::Air) == 0 && static_cast<int>(Block::CrystalOre) == 7);
    for (int id = 0; id < static_cast<int>(BlockCatalog.size()); ++id) {
        assert(IsKnownBlock(id));
        const auto& block = DefinitionFor(static_cast<Block>(id));
        assert(block.solid == (id != 0 && PlantSubstrate(block.id) == Block::Air && block.id != Block::Water));
        assert(block.dropInterval >= 1);
    }
    assert(DefinitionFor(Block::PaleBark).drop == Resource::Wood);
    assert(DefinitionFor(Block::NeedleLeaves).drop == Resource::Sapling);
    assert(!IsKnownBlock(-1) && !IsKnownBlock(255));
    assert(!DefinitionFor(static_cast<Block>(255)).solid);
    assert(MiningSeconds(Block::Shale, Tool::Pickaxe) == .35);
    assert(MiningSeconds(Block::Bark, Tool::Axe) == .35);
    assert(MiningSeconds(Block::Bark, Tool::Pickaxe) == 1.0);
    assert(DefinitionFor(Block::Leaves).dropInterval == 4);
}
