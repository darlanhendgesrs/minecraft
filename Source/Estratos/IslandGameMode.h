#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "voxel_world.h"
#include "IslandGameMode.generated.h"

UCLASS()
class AIslandGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AIslandGameMode();
    void StartPlay() override;
    void Tick(float DeltaSeconds) override;

private:
    estratos::VoxelWorld Voxels;
    UPROPERTY() TMap<FIntVector, TObjectPtr<AActor>> ChunkActors;
    void RebuildChunk(FIntVector Origin);
    int32 ShaleCount = 8;
    int32 CrystalCount = 0;
    estratos::Block SelectedBlock = estratos::Block::Shale;
    void RefreshCell(estratos::Cell Cell);
};
