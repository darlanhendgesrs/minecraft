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
    float remaining = CerealGrowthSeconds;
    int saplings = 0;
    assert(!ApplyCompost(remaining, saplings) && remaining == CerealGrowthSeconds);
    saplings = 5;
    assert(CropStage(Block::CerealSeedling, remaining) == Block::CerealSeedling);
    assert(ApplyCompost(remaining, saplings) && remaining == 36.f);
    assert(ApplyCompost(remaining, saplings) && remaining == 24.f);
    assert(CropStage(Block::CerealSeedling, remaining) == Block::CerealGrowing);
    assert(ApplyCompost(remaining, saplings));
    assert(ApplyCompost(remaining, saplings));
    assert(CropStage(Block::CerealGrowing, remaining) == Block::CerealRipe);
    assert(!ApplyCompost(remaining, saplings) && saplings == 1);
    assert(CropStage(Block::BerryGrowing, 0.f) == Block::BerryRipe);
    assert(CropStage(Block::RootSeedling, RootGrowthSeconds) == Block::RootSeedling);
    assert(CropStage(Block::RootSeedling, 30.f) == Block::RootGrowing);
    assert(CropStage(Block::RootGrowing, 0.f) == Block::RootRipe);
    assert(PlantSubstrate(Block::RootRipe) == Block::TilledSoil);
    assert(!DefinitionFor(Block::RootRipe).solid);
    const Cell pollinatedSoil{15,15,0};
    world.Set({18,15,1}, Block::MeadowFlower);
    assert(!HasPollination(world, pollinatedSoil, true));
    world.Set({18,15,0}, Block::Grass);
    assert(HasPollination(world, pollinatedSoil, true));
    assert(!HasPollination(world, pollinatedSoil, false));
    assert(!HasPollination(world, {14,15,0}, true));
    assert(CropGrowthRate(false, false) == 1.f);
    assert(CropGrowthRate(true, false) == 2.f);
    assert(CropGrowthRate(false, true) == 1.5f);
    assert(CropGrowthRate(true, true) == 3.f);
}
