#include "../Source/Estratos/voxel_farming.h"
#include "../Source/Estratos/voxel_faces.h"

#include <cassert>

int main() {
    using namespace estratos;
    VoxelWorld world;
    const Cell soil{15, 15, 15};
    const Cell crop{15, 15, 16};
    world.Set(soil, Block::TilledSoil);
    world.Set({17, 15, 16}, Block::Water);
    assert(!HasIrrigation(world, soil));
    world.Set({17, 15, 15}, Block::Water);
    assert(HasIrrigation(world, soil));
    assert(BerryCropStage(36.f) == Block::BerrySeedling);
    assert(BerryCropStage(18.f) == Block::BerryGrowing);
    assert(BerryCropStage(0.f) == Block::BerryRipe);
    world.Set(crop, Block::BerryRipe);
    const auto renderedPlants = [&] {
        int count = 0;
        VisitMergedChunkFaces(world.SnapshotForMeshing({0,0,16}), {0,0,16}, [&](const VoxelQuad& quad) {
            if (quad.material == Block::BerryRipe) {
                assert(quad.normal.x == 0 && quad.normal.y == 0 && quad.normal.z == 0);
                assert(!DefinitionFor(quad.material).solid);
                ++count;
            }
        });
        return count;
    };
    assert(renderedPlants() == 1);
    world.Set(soil, Block::Air);
    assert(renderedPlants() == 0);
}
