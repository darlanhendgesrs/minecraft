#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "IslandSave.generated.h"

UCLASS()
class UIslandSave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY() int32 Version = 1;
    UPROPERTY() int32 TerrainRevision = 1;
    UPROPERTY() int32 LunarNight = 4;
    UPROPERTY() double DayPhase = 0.35;
    UPROPERTY() int32 Seed = 1729;
    UPROPERTY() FVector Position = FVector(50, 50, 320);
    UPROPERTY() int32 Shale = 8;
    UPROPERTY() int32 Crystal = 0;
    UPROPERTY() int32 Wood = 0;
    UPROPERTY() int32 Workbenches = 0;
    UPROPERTY() TArray<int32> ToolUses;
    UPROPERTY() bool bHasGlider = false;
    UPROPERTY() int32 Planks = 0;
    UPROPERTY() bool bHasShovel = false;
    UPROPERTY() bool bHasHoe = false;
    UPROPERTY() int32 Roots = 0;
    UPROPERTY() int32 Grain = 0;
    UPROPERTY() int32 Amber = 0;
    UPROPERTY() int32 Berries = 0;
    UPROPERTY() int32 Saplings = 0;
    UPROPERTY() bool bHasAxe = false;
    UPROPERTY() bool bHasPickaxe = false;
    UPROPERTY() int32 Tool = 0;
    UPROPERTY() TMap<FIntVector, float> PlantedSaplings;
    UPROPERTY() TMap<FIntVector, float> BerryPlots;
    UPROPERTY() bool bHasRepeater = false;
    UPROPERTY() bool bSignalRestored = false;
    UPROPERTY() int32 Selected = 1;
    UPROPERTY() TMap<FIntVector, int32> Edits;
    UPROPERTY() TSet<FIntPoint> ExploredColumns;
};
