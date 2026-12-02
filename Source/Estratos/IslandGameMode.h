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
    void RefreshCell(estratos::Cell Cell);
};
