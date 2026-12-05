#pragma once

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "day_cycle.h"
#include "weather_cycle.h"
#include "field_tools.h"
#include "island_terrain.h"
#include "GameFramework/GameModeBase.h"
#include "voxel_faces.h"
#include "voxel_circuits.h"
#include "footstep_audio.h"
#include "IslandGameMode.generated.h"

enum class ExplorationWaypoint { Post, Cave, Camp, Gallery };

UCLASS()
class AIslandGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AIslandGameMode();
    void StartPlay() override;
    void Tick(float DeltaSeconds) override;

    bool IsExplorationMapOpen() const { return bMapOpen; }
    const TSet<FIntPoint>& GetExploredColumns() const { return ExploredColumns; }
    FIntPoint GetPlayerMapColumn() const { return PlayerMapColumn; }
    bool HasCaveWaypoint() const { return TerrainRevision >= 3; }
    bool HasCampWaypoint() const { return TerrainRevision >= estratos::CampTerrainRevision; }
    bool HasGalleryWaypoint() const { return TerrainRevision >= estratos::GalleryTerrainRevision; }
    int GetClockMinutes() const { return estratos::ClockMinutes(DayPhase); }
    ExplorationWaypoint GetWaypoint() const { return Waypoint; }
    FIntPoint GetCampWaypointBlock() const;

    bool UsesSurvivalNeeds() const { return !bAuditFrontier; }
    bool HasGlider() const { return bHasGlider; }
    bool IsWaterAt(const FVector& Position) const;
    float MiningProgress() const;
    float PlacementAnimation() const;
    bool IsInventoryOpen() const { return bInventoryOpen; }
    TArray<FString> DescribeInventory() const;

    estratos::NightSky GetNightSky() const { return estratos::EvaluateNightSky(DayPhase, LunarNight); }

    double GetVisiblePrecipitation() const { return bShelteredFromRain ? 0.0 : Weather.rain; }
    bool IsSnowing() const { return bSnowing; }
    double GetLightningFlash() const { return estratos::LightningFlash(LightningAge); }
    double GetStormStrength() const { return Weather.storm; }

private:
    bool bLogDebugEvents = false;
    int LastDebugVoxelLight = -1;
    bool bAuditFrontier = false;
    bool bAuditStartedWalking = false;
    bool bAuditFinished = false;
    bool bAuditFrontierInitiallyAbsent = false;
    float AuditElapsed = 0.f;
    void TickFrontierAudit(class AIslandCharacter* Character, float DeltaSeconds);
    void FinishFrontierAudit(bool bPassed, const TCHAR* Reason);
    estratos::VoxelWorld Voxels;
    UPROPERTY() TSet<FIntPoint> ExploredColumns;
    FIntPoint PlayerMapColumn = FIntPoint(0, 0);
    bool bMapOpen = false;
    ExplorationWaypoint Waypoint = ExplorationWaypoint::Post;
    UPROPERTY() TMap<FIntVector, TObjectPtr<AActor>> ChunkActors;
    TSet<FIntVector> ChunksWithoutFaces;
    TArray<FIntVector> PendingChunks;
    TFuture<TArray<estratos::VoxelQuad>> ChunkMeshJob;
    FIntVector MeshJobOrigin = FIntVector::ZeroValue;
    bool bMeshJobInvalidated = false;
    void ApplyChunkMesh(FIntVector Origin, const TArray<estratos::VoxelQuad>& Quads);
    void LoadNextPendingChunk();
    bool NeedsChunk(FIntVector Origin) const;
    void RebuildChunk(FIntVector Origin);
    FIntPoint FrontierDirection = FIntPoint(1, 0);
    FIntVector ViewOrigin = FIntVector::ZeroValue;
    int32 LunarNight = 4;
    double DayPhase = estratos::InitialDayPhase;
    estratos::Weather Weather;
    double LightningAge = estratos::WeatherCycleSeconds;
    UPROPERTY() TObjectPtr<class UAudioComponent> ThunderAudio;
    void UpdateThunder(double ElapsedSeconds);
    void UpdateFootsteps(const class AIslandCharacter& Character, float DeltaSeconds);
    UPROPERTY() TObjectPtr<class UAudioComponent> FootstepAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> MiningAudio;
    UPROPERTY() TObjectPtr<class USoundAttenuation> ImpactAttenuation;
    double MiningStopTime = 0.0;
    UAudioComponent* PlayVoxelImpact(const FVector& Origin, estratos::FootstepProfile Profile, float Volume);
    double FootstepStopTime = 0.0;
    double FootstepDistance = 0.0;
    uint32 ImpactNoise = 1729u;
    void PlayThunder();
    void UpdateAmbientMusic(double Now);
    UPROPERTY() TObjectPtr<class UAudioComponent> AmbientMusic;
    double NextMusicTime = 12.0;
    double MusicStopTime = 0.0;
    bool bSnowing = false;
    bool bShelteredFromRain = false;
    void UpdateRainShelter();
    float LightingUpdateElapsed = 0.f;
    UPROPERTY() TObjectPtr<class ADirectionalLight> SunActor;
    UPROPERTY() TObjectPtr<class USkyLightComponent> SkyFill;
    UPROPERTY() TObjectPtr<class UPointLightComponent> LocalFill;
    void UpdateDayLighting();
    void UpdateSwampFog(double PlayerX);
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> SwampFog;
    float AppliedFogDensity = 0.f;
    struct FMiningFragment
    {
        TWeakObjectPtr<class AStaticMeshActor> Actor;
        FVector Origin;
        FVector Velocity;
        float Age = 0.f;
    };
    TArray<FMiningFragment> MiningFragments;
    void SpawnMiningFragments(const FVector& Impact, const FVector& Normal, estratos::Block Material);
    void UpdateMiningFragments(float DeltaSeconds);
    UPROPERTY() TArray<TObjectPtr<class AStaticMeshActor>> Clouds;
    UPROPERTY() TObjectPtr<AActor> CampTrader;
    void SpawnCampTrader();
    void UpdateCampTrade(APlayerController& Player, const FVector& Position);
    void SpawnClouds();
    void UpdateClouds(const FVector& Position);
    int32 TerrainRevision = estratos::CurrentTerrainRevision;
    int32 Seed = 1729;
    FVector ResumePosition = FVector(50, 50, 320);
    TMap<FIntVector, int32> Edits;
    void LoadProgress();
    void SaveProgress(const FVector& Position) const;
    estratos::CircuitSignals Signals;
    TMap<FIntVector, double> ButtonUntil;
    float CircuitElapsed = 0.f;
    int32 CircuitSelection = -1;
    void UpdateCircuit(estratos::Cell Feet, float DeltaSeconds);
    bool UseCircuit(estratos::Cell Target);
    bool WriteBlock(estratos::Cell Cell, estratos::Block Block);
    struct FFrontierBlock
    {
        estratos::Cell Position;
        estratos::Block Material;
    };
    using FFrontierBatch = TMap<FIntPoint, TArray<FFrontierBlock>>;
    TFuture<FFrontierBatch> FrontierJob;
    FFrontierBatch PrefetchedFrontier;
    void UpdateFrontierPrefetch();
    TSet<FIntPoint> GeneratedFrontierColumns;
    void GenerateNearbyFrontier(FIntVector Origin);
    void UpdateVisibleChunks(FIntVector Origin);
    bool IsChunkVisible(FIntVector Origin) const;
    bool bHasRepeater = false;
    bool bSignalRestored = false;
    UPROPERTY() TObjectPtr<class UPointLightComponent> BeaconLight;
    void UpdateBeacon();
    bool bInventoryOpen = false;
    int32 WorkbenchCount = 0;
    std::array<int32, 5> ToolUses{};
    estratos::Tool EffectiveTool() const;
    void WearTool();
    bool HasWorkbenchNear(FVector Position) const;
    bool bHasGlider = false;
    int32 PlankCount = 0;
    bool bHasShovel = false;
    bool bHasHoe = false;
    bool bHasAxe = false;
    bool bHasPickaxe = false;
    estratos::Tool EquippedTool = estratos::Tool::Hand;
    TMap<FIntVector, float> PlantedSaplings;
    FIntVector MiningTarget = FIntVector::ZeroValue;
    estratos::Block MiningBlock = estratos::Block::Air;
    double LastPlacementTime = -1.0;
    float MiningElapsed = 0.f;
    void UpdateSaplings(const class AIslandCharacter& Character, float DeltaSeconds);
    bool TryPlantSapling(estratos::Cell Position);
    bool ContinueMining(estratos::Cell Position, estratos::Block Block, float DeltaSeconds);
    void UpdateInventoryControls(class APlayerController& Player);
    int32 ShaleCount = 8;
    int32 CrystalCount = 0;
    int32 WoodCount = 0;
    TMap<FIntVector, float> BerryPlots;
    float FarmUpdateElapsed = 0.f;
    bool CanPollinateCrops() const;
    void UpdateFarmPlots(float DeltaSeconds);
    void UseFarmPlot(estratos::Cell Soil, estratos::Block Seedling, bool bCompost);
    int32 RootCount = 0;
    int32 GrainCount = 0;
    int32 AmberCount = 0;
    int32 BerryCount = 0;
    int32 SaplingCount = 0;
    estratos::Block SelectedBlock = estratos::Block::Shale;
    void RefreshCell(estratos::Cell Cell);
    void RefreshColumn(estratos::Cell Top, int BottomZ);
    void RefreshRegion(estratos::Cell Origin, estratos::Cell Low, estratos::Cell High);
};
