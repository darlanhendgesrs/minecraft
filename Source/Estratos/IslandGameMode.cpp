#include "IslandGameMode.h"
#include "voxel_drops.h"
#include "voxel_light.h"
#include "voxel_water.h"
#include "leaf_decay.h"
#include "voxel_farming.h"
#include "Async/Async.h"
#include "IslandCharacter.h"
#include "IslandSave.h"
#include "IslandHUD.h"
#include "Kismet/GameplayStatics.h"

#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "footstep_audio.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PointLight.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "voxel_faces.h"
#include "chunk_streaming.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "island_terrain.h"

#include <cmath>

DEFINE_LOG_CATEGORY_STATIC(LogEstratosDebug, Log, All);

#define ESTRATOS_DEBUG(...) \
    do { if (bLogDebugEvents) { UE_LOG(LogEstratosDebug, Display, __VA_ARGS__); } } while (false)

namespace
{
constexpr float CellSize = 100.f;
const FVector BeaconPosition(1950, 50, 170);
constexpr TCHAR SaveSlot[] = TEXT("EstratosV1");
using estratos::Cell;
using estratos::Block;

const TCHAR* ToolLabel(estratos::Tool Tool)
{
    switch (Tool)
    {
        case estratos::Tool::Axe: return TEXT("Machado");
        case estratos::Tool::Shovel: return TEXT("Pa");
        case estratos::Tool::Hoe: return TEXT("Enxada");
        case estratos::Tool::Pickaxe: return TEXT("Picareta");
        default: return TEXT("Mao");
    }
}

const TCHAR* MaterialLabel(Block Material)
{
    switch (Material)
    {
        case Block::Wire: return TEXT("Condutor");
        case Block::SwitchOff: return TEXT("Interruptor");
        case Block::PulseButton: return TEXT("Botao");
        case Block::PressureSensor: return TEXT("Sensor");
        case Block::SignalRepeater: return TEXT("Repetidor de circuito");
        case Block::AndGate: return TEXT("Porta E");
        case Block::LampOff: return TEXT("Lampada");
        case Block::CircuitClock: return TEXT("Relogio de circuito");
        case Block::Crystal: return TEXT("Cristal");
        case Block::Bark: return TEXT("Madeira");
        case Block::Planks: return TEXT("Tabuas");
        case Block::Workbench: return TEXT("Bancada");
        default: return TEXT("Rocha");
    }
}

FVector ToVector(Cell CellPosition)
{
    return FVector(CellPosition.x, CellPosition.y, CellPosition.z);
}

struct FMeshSection
{
    TArray<FVector> Vertices;
    TArray<FVector> Normals;
    TArray<int32> Triangles;

    void AddPlant(Cell Position, Cell Origin, double Bottom, double Top, double HalfWidth)
    {
        const FVector Center = (ToVector(Position) - ToVector(Origin) + FVector(.5, .5, 0)) * CellSize;
        for (const double Slope : {-1.0, 1.0})
        {
            const FVector Side(HalfWidth, HalfWidth * Slope, 0);
            const FVector Low = Center + FVector(0, 0, Bottom);
            const FVector High = Center + FVector(0, 0, Top);
            const FVector Normal = FVector(-Slope, 1, 0).GetSafeNormal();
            for (const double Facing : {-1.0, 1.0})
            {
                const int32 First = Vertices.Num();
                const FVector Edge = Side * Facing;
                Vertices.Append({Low - Edge, Low + Edge, High + Edge, High - Edge});
                Normals.Append({Normal * Facing, Normal * Facing, Normal * Facing, Normal * Facing});
                Triangles.Append({First, First + 1, First + 2, First, First + 2, First + 3});
            }
        }
    }

    void AddQuad(const estratos::VoxelQuad& Quad, Cell Origin)
    {
        const FVector Normal = ToVector(Quad.normal);
        const FVector U = ToVector(Quad.width) * CellSize;
        const FVector V = ToVector(Quad.height) * CellSize;
        const FVector LocalCell = ToVector(Quad.cell) - ToVector(Origin);
        const FVector Corner = (LocalCell + (Normal + Normal.GetAbs()) * .5) * CellSize;
        const int32 First = Vertices.Num();
        for (const FVector& Offset : {FVector::ZeroVector, U, U + V, V})
        {
            Vertices.Add(Corner + Offset);
            Normals.Add(Normal);
        }
        if (FVector::DotProduct(FVector::CrossProduct(U, V), Normal) > 0)
        {
            Triangles.Append({First, First+2, First+1, First, First+3, First+2});
        }
        else
        {
            Triangles.Append({First, First+1, First+2, First, First+2, First+3});
        }
    }
};

TArray<estratos::VoxelQuad> BuildChunkQuads(const estratos::VoxelWorld& Voxels, Cell Origin)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_BuildChunkQuads);
    TArray<estratos::VoxelQuad> Quads;
    const estratos::ChunkLightField Light(Voxels, Origin);
    estratos::VisitMergedChunkFaces(Voxels, Origin, [&Quads](const estratos::VoxelQuad& Quad)
    {
        Quads.Add(Quad);
    }, [&Light](Cell Position) { return Light.At(Position); });
    return Quads;
}

AActor* SpawnChunk(UWorld& World, Cell Origin, const TArray<estratos::VoxelQuad>& Quads, bool bCrystalLighting)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_ApplyChunkMeshAndCollision);
    constexpr int Materials = static_cast<int>(estratos::BlockCatalog.size()) - 1;
    FMeshSection Sections[Materials * (estratos::CrystalLightLevel + 1)];
    for (const auto& Quad : Quads)
    {
        const int32 Section = static_cast<int32>(Quad.material) - 1 + Materials * Quad.light;
        if (Quad.material == Block::MeadowFlower)
        {
            Sections[static_cast<int32>(Block::MeadowTuft) - 1].AddPlant(Quad.cell, Origin, 0, 24, 2);
            Sections[Section].AddPlant(Quad.cell, Origin, 19, 34, 9);
        }
        else if (Quad.material == Block::DesertPlant)
        {
            Sections[Section].AddPlant(Quad.cell, Origin, 0, 62, 10);
            Sections[Section].AddPlant(Quad.cell, Origin, 17, 38, 19);
        }
        else if (Quad.material == Block::SwampFungus)
        {
            Sections[Section].AddPlant(Quad.cell, Origin, 0, 12, 3);
            Sections[Section].AddPlant(Quad.cell, Origin, 11, 19, 12);
        }
        else if (estratos::IsRootCrop(Quad.material))
        {
            const bool bRipe = Quad.material == Block::RootRipe;
            const int32 Foliage = static_cast<int32>(Block::RootGrowing) - 1;
            Sections[bRipe ? Foliage : Section].AddPlant(Quad.cell, Origin, 0,
                Quad.material == Block::RootSeedling ? 12 : 27, 16);
            if (bRipe) { Sections[Section].AddPlant(Quad.cell, Origin, 0, 10, 9); }
        }
        else if (estratos::IsCerealCrop(Quad.material))
        {
            const double Height = Quad.material == Block::CerealRipe ? 67.0 :
                Quad.material == Block::CerealGrowing ? 42.0 : 17.0;
            Sections[Section].AddPlant(Quad.cell, Origin, 0, Height, 11);
        }
        else if (estratos::IsBerryCrop(Quad.material))
        {
            const bool bRipe = Quad.material == Block::BerryRipe;
            const bool bSeedling = Quad.material == Block::BerrySeedling;
            const int32 Foliage = static_cast<int32>(Block::BerryGrowing) - 1;
            Sections[bRipe ? Foliage : Section].AddPlant(Quad.cell, Origin, 0, bSeedling ? 16 : 43, bSeedling ? 8 : 18);
            if (bRipe) { Sections[Section].AddPlant(Quad.cell, Origin, 24, 39, 13); }
        }
        else if (Quad.material == Block::MeadowTuft)
        {
            Sections[Section].AddPlant(Quad.cell, Origin, 0, 24, 13);
        }
        else
        {
            Sections[Section].AddQuad(Quad, Origin);
        }
    }
    if (Quads.IsEmpty())
    {
        return nullptr;
    }

    AActor* Chunk = World.SpawnActor<AActor>();
    if (!Chunk) { return nullptr; }
    auto* Mesh = NewObject<UProceduralMeshComponent>(Chunk);
    Chunk->AddInstanceComponent(Mesh);
    Chunk->SetRootComponent(Mesh);
    Mesh->SetRelativeLocation(ToVector(Origin) * CellSize);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->bUseComplexAsSimpleCollision = true;

    auto* BaseMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Sections); ++Index)
    {
        const FMeshSection& Section = Sections[Index];
        if (Section.Vertices.IsEmpty()) { continue; }
        {
            TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_PrepareCollisionSection);
            Mesh->CreateMeshSection_LinearColor(Index, Section.Vertices, Section.Triangles,
                Section.Normals, TArray<FVector2D>(), TArray<FLinearColor>(),
                TArray<FProcMeshTangent>(), estratos::BlockCatalog[Index % Materials + 1].solid);
        }
        if (BaseMaterial)
        {
            auto* Tint = UMaterialInstanceDynamic::Create(BaseMaterial, Mesh);
            const auto& Color = estratos::BlockCatalog[Index % Materials + 1].color;
            const float Level = static_cast<float>(Index / Materials) / estratos::CrystalLightLevel;
            const FLinearColor Base(Color[0], Color[1], Color[2]);
            Tint->SetVectorParameterValue(TEXT("Color"),
                FMath::Lerp(Base, FLinearColor(.35f, .66f, 1.f), .42f * Level));
            Mesh->SetMaterial(Index, Tint);
        }
    }
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_RegisterChunkMesh);
        Mesh->RegisterComponent();
    }
    if (bCrystalLighting)
    {
        const auto* Source = Quads.FindByPredicate([](const estratos::VoxelQuad& Quad)
        {
            return Quad.material == Block::LampOn || Quad.material == Block::CrystalOre || Quad.material == Block::Crystal;
        });
        if (Source)
        {
            auto* Light = NewObject<UPointLightComponent>(Chunk);
            Chunk->AddInstanceComponent(Light);
            Light->SetupAttachment(Mesh);
            Light->SetMobility(EComponentMobility::Movable);
            const FVector Normal = ToVector(Source->normal);
            const FVector FaceCenter = ToVector(Source->cell) - ToVector(Origin)
                + (Normal + Normal.GetAbs() + ToVector(Source->width) + ToVector(Source->height)) * .5;
            Light->SetRelativeLocation((FaceCenter + Normal * .18) * CellSize);
            Light->SetAttenuationRadius(320.f);
            Light->SetIntensity(340.f);
            Light->SetLightColor(Source->material == Block::LampOn ? FColor(255, 197, 89) : FColor(86, 169, 255));
            Light->SetCastShadows(false);
            Light->RegisterComponent();
        }
    }
    return Chunk;
}

Cell CellAt(const FVector& Position)
{
    return {FMath::FloorToInt32(Position.X / CellSize), FMath::FloorToInt32(Position.Y / CellSize),
            FMath::FloorToInt32(Position.Z / CellSize)};
}

FIntVector ChunkOrigin(Cell Position)
{
    constexpr int Size = estratos::VoxelWorld::ChunkSize;
    const auto Align = [](int Coordinate) { return Size * (Coordinate / Size - (Coordinate % Size < 0)); };
    return {Align(Position.x), Align(Position.y), Align(Position.z)};
}
}

AIslandGameMode::AIslandGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = AIslandCharacter::StaticClass();
    HUDClass = AIslandHUD::StaticClass();
}

void AIslandGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld& World = *GetWorld();
    if (!FParse::Value(FCommandLine::Get(), TEXT("EstratosSeed="), Seed))
    {
        Seed = 1729;
    }
    bLogDebugEvents = FParse::Param(FCommandLine::Get(), TEXT("EstratosDebug"));
    bAuditFrontier = FParse::Param(FCommandLine::Get(), TEXT("EstratosAuditFrontier"));
    if (bAuditFrontier)
    {
        Seed = 1729;
        ResumePosition = FVector(2950, 50, 230);
        estratos::GenerateIsland(Voxels, static_cast<uint32>(Seed));
        estratos::GrowForest(Voxels, static_cast<uint32>(Seed));
        estratos::GenerateSignalIsland(Voxels);
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT START scenario=frontier_walk seed=%d revision=%d"), Seed, TerrainRevision);
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT COMMAND spawn fixture_block_x=29 target_block_x=40"));
    }
    else
    {
        LoadProgress();
    }
    ESTRATOS_DEBUG(TEXT("event=session_start seed=%d revision=%d audit=%d position=%s"),
        Seed, TerrainRevision, bAuditFrontier, *ResumePosition.ToString());
    UpdateVisibleChunks(ChunkOrigin(CellAt(ResumePosition)));

    if (bAuditFrontier)
    {
        bAuditFrontierInitiallyAbsent = Voxels.Get({48, 0, -3}) == Block::Air;
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT CHECK frontier_initially_absent=%d"),
            bAuditFrontierInitiallyAbsent ? 1 : 0);
    }

    World.SpawnActor<ASkyAtmosphere>(FVector(0, 0, -10000), FRotator::ZeroRotator);
    SunActor = World.SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-38, 155, 0));
    auto* SunComponent = CastChecked<UDirectionalLightComponent>(SunActor->GetLightComponent());
    SunComponent->SetMobility(EComponentMobility::Movable);
    SunComponent->SetAtmosphereSunLight(true);
    SunComponent->SetLightColor(FColor(255, 242, 211));
    SunComponent->SetIntensity(4.f);

    auto* Sky = World.SpawnActor<ASkyLight>(FVector(0, 0, 500), FRotator::ZeroRotator);
    SkyFill = Sky->GetLightComponent();
    SkyFill->SetMobility(EComponentMobility::Movable);
    SkyFill->SetIntensity(1.25f);
    SkyFill->SetLowerHemisphereColor(FLinearColor(.16f, .20f, .24f));
    SkyFill->SetRealTimeCaptureEnabled(true);
    auto* Fill = World.SpawnActor<APointLight>(FVector(-1000, -900, 850), FRotator::ZeroRotator);
    LocalFill = CastChecked<UPointLightComponent>(Fill->GetLightComponent());
    LocalFill->SetMobility(EComponentMobility::Movable);
    LocalFill->SetAttenuationRadius(4000.f);
    LocalFill->SetIntensity(14000.f);
    LocalFill->SetCastShadows(false);
    UpdateDayLighting();

    if (TerrainRevision >= estratos::OuterBiomesTerrainRevision && !bAuditFrontier)
    {
        if (auto* Fog = World.SpawnActor<AExponentialHeightFog>(FVector(0, 0, 350), FRotator::ZeroRotator))
        {
            SwampFog = Fog->GetComponent();
            SwampFog->SetFogDensity(0.f);
            SwampFog->SetFogHeightFalloff(.35f);
            SwampFog->SetStartDistance(700.f);
            SwampFog->SetFogInscatteringColor(FLinearColor(.28f, .34f, .31f));
            UpdateSwampFog(ResumePosition.X);
        }
    }

    if (TerrainRevision >= estratos::HighlandTerrainRevision && !bAuditFrontier) { SpawnClouds(); }
    if (TerrainRevision >= estratos::CampTerrainRevision && !bAuditFrontier) { SpawnCampTrader(); }

    if (TerrainRevision >= estratos::CaveTerrainRevision)
    {
        auto* CaveGlow = World.SpawnActor<APointLight>(FVector(10050, 450, 120), FRotator::ZeroRotator);
        auto* Glow = CastChecked<UPointLightComponent>(CaveGlow->GetLightComponent());
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetAttenuationRadius(650.f);
        Glow->SetIntensity(2500.f);
        Glow->SetLightColor(FColor(130, 195, 255));
        Glow->SetCastShadows(false);
    }

    auto* Station = World.SpawnActor<AStaticMeshActor>(BeaconPosition, FRotator::ZeroRotator);
    auto* Tower = Station->GetStaticMeshComponent();
    Tower->SetMobility(EComponentMobility::Movable);
    Tower->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Tower->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
        TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
    Station->SetActorScale3D(FVector(.45, .45, 1.4));

    auto* Beacon = World.SpawnActor<APointLight>(BeaconPosition + FVector(0,0,85), FRotator::ZeroRotator);
    BeaconLight = CastChecked<UPointLightComponent>(Beacon->GetLightComponent());
    BeaconLight->SetMobility(EComponentMobility::Movable);
    BeaconLight->SetCastShadows(false);
    BeaconLight->SetAttenuationRadius(600.f);
    BeaconLight->SetIntensity(4500.f);
    UpdateBeacon();

    if (auto* Player = World.GetFirstPlayerController())
    {
        if (!Player->GetPawn())
        {
            RestartPlayerAtTransform(Player, FTransform(ResumePosition));
        }
        if (APawn* Pawn = Player->GetPawn())
        {
            Pawn->SetActorLocation(ResumePosition, false, nullptr, ETeleportType::ResetPhysics);
        }
    }
}

void AIslandGameMode::LoadProgress()
{
    auto* Save = Cast<UIslandSave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, 0));
    if (Save && Save->Version == 1)
    {
        Seed = Save->Seed;
        DayPhase = estratos::NormalizeDayPhase(Save->DayPhase);
        LunarNight = FMath::Clamp(Save->LunarNight, 0, estratos::LunarCycleNights - 1);
        TerrainRevision = estratos::SupportedTerrainRevision(Save->TerrainRevision);
        ResumePosition = Save->Position;
        ShaleCount = FMath::Max(0, Save->Shale);
        CrystalCount = FMath::Max(0, Save->Crystal);
        WoodCount = FMath::Max(0, Save->Wood);
        SaplingCount = FMath::Max(0, Save->Saplings);
        AmberCount = FMath::Max(0, Save->Amber);
        BerryCount = FMath::Max(0, Save->Berries);
        GrainCount = FMath::Max(0, Save->Grain);
        RootCount = FMath::Max(0, Save->Roots);
        bHasGlider = Save->bHasGlider;
        PlankCount = FMath::Max(0, Save->Planks);
        WorkbenchCount = FMath::Max(0, Save->Workbenches);
        for (int32 Index = 1; Index < static_cast<int32>(ToolUses.size()); ++Index)
        {
            ToolUses[Index] = Save->ToolUses.IsValidIndex(Index)
                ? FMath::Clamp(Save->ToolUses[Index], 0, estratos::ToolMaxUses) : estratos::ToolMaxUses;
        }
        if (Save->Selected == static_cast<int32>(Block::Workbench)) { SelectedBlock = Block::Workbench; }
        bHasShovel = Save->bHasShovel;
        bHasHoe = Save->bHasHoe;
        if (bHasShovel && Save->Tool == static_cast<int32>(estratos::Tool::Shovel)) { EquippedTool = estratos::Tool::Shovel; }
        if (bHasHoe && Save->Tool == static_cast<int32>(estratos::Tool::Hoe)) { EquippedTool = estratos::Tool::Hoe; }
        if (Save->Selected == static_cast<int32>(Block::Planks)) { SelectedBlock = Block::Planks; }
        bHasAxe = Save->bHasAxe;
        bHasPickaxe = Save->bHasPickaxe;
        if (bHasAxe && Save->Tool == static_cast<int32>(estratos::Tool::Axe)) { EquippedTool = estratos::Tool::Axe; }
        if (bHasPickaxe && Save->Tool == static_cast<int32>(estratos::Tool::Pickaxe)) { EquippedTool = estratos::Tool::Pickaxe; }
        PlantedSaplings = Save->PlantedSaplings;
        BerryPlots = Save->BerryPlots;
        if (Save->Selected == static_cast<int32>(Block::Crystal)) { SelectedBlock = Block::Crystal; }
        if (Save->Selected == static_cast<int32>(Block::Bark)) { SelectedBlock = Block::Bark; }
        Edits = Save->Edits;
        ExploredColumns = Save->ExploredColumns;
        bHasRepeater = Save->bHasRepeater;
        bSignalRestored = Save->bSignalRestored;
    }
    estratos::GenerateIsland(Voxels, static_cast<uint32>(Seed));
    estratos::GrowForest(Voxels, static_cast<uint32>(Seed));
    estratos::GenerateSignalIsland(Voxels);
    ESTRATOS_DEBUG(TEXT("event=save_load result=%s seed=%d revision=%d edits=%d visited=%d wood=%d saplings=%d"),
        Save && Save->Version == 1 ? TEXT("loaded") : TEXT("new_world"),
        Seed, TerrainRevision, Edits.Num(), ExploredColumns.Num(), WoodCount, SaplingCount);
    for (const auto& Edit : Edits)
    {
        if (estratos::IsKnownBlock(Edit.Value))
        {
            const Cell Target{Edit.Key.X, Edit.Key.Y, Edit.Key.Z};
            const Block Material = static_cast<Block>(Edit.Value);
            Voxels.Set(Target, Material);
            if (estratos::IsCircuit(Material)) { Signals.emplace(Target, 0); }
        }
    }
}

void AIslandGameMode::SaveProgress(const FVector& Position) const
{
    auto* Save = CastChecked<UIslandSave>(UGameplayStatics::CreateSaveGameObject(UIslandSave::StaticClass()));
    Save->Seed = Seed;
    Save->DayPhase = DayPhase;
    Save->LunarNight = LunarNight;
    Save->TerrainRevision = TerrainRevision;
    Save->Position = Position;
    Save->Shale = ShaleCount;
    Save->Crystal = CrystalCount;
    Save->Wood = WoodCount;
    Save->Saplings = SaplingCount;
    Save->Amber = AmberCount;
    Save->Berries = BerryCount;
    Save->Grain = GrainCount;
    Save->Roots = RootCount;
    Save->bHasGlider = bHasGlider;
    Save->Planks = PlankCount;
    Save->Workbenches = WorkbenchCount;
    for (const int32 Uses : ToolUses) { Save->ToolUses.Add(Uses); }
    Save->bHasShovel = bHasShovel;
    Save->bHasHoe = bHasHoe;
    Save->bHasAxe = bHasAxe;
    Save->bHasPickaxe = bHasPickaxe;
    Save->Tool = static_cast<int32>(EquippedTool);
    Save->PlantedSaplings = PlantedSaplings;
    Save->BerryPlots = BerryPlots;
    Save->Selected = static_cast<int32>(SelectedBlock);
    Save->Edits = Edits;
    Save->ExploredColumns = ExploredColumns;
    Save->bHasRepeater = bHasRepeater;
    Save->bSignalRestored = bSignalRestored;
    const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, SaveSlot, 0);
    ESTRATOS_DEBUG(TEXT("event=save_write success=%d edits=%d visited=%d wood=%d saplings=%d day_phase=%.4f position=%s"),
        bSaved, Edits.Num(), ExploredColumns.Num(), WoodCount, SaplingCount, DayPhase, *Position.ToString());
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(3, 3.f, bSaved ? FColor::Green : FColor::Red,
            bSaved ? TEXT("Progresso salvo.") : TEXT("Falha ao salvar."));
    }
}

FIntPoint AIslandGameMode::GetCampWaypointBlock() const
{
    const Cell Station = estratos::CampWorkbenchCell(static_cast<uint32>(Seed));
    return FIntPoint(Station.x - 1, Station.y);
}

bool AIslandGameMode::IsWaterAt(const FVector& Position) const
{
    return Voxels.Get(CellAt(Position)) == Block::Water;
}

bool AIslandGameMode::WriteBlock(Cell Position, Block Material)
{
    const Block Before = Voxels.Get(Position);
    if (!Voxels.Set(Position, Material)) { return false; }
    ESTRATOS_DEBUG(TEXT("event=voxel_edit x=%d y=%d z=%d before=%d after=%d"),
        Position.x, Position.y, Position.z, static_cast<int32>(Before), static_cast<int32>(Material));
    const FIntVector Key(Position.x, Position.y, Position.z);
    Edits.Add(Key, static_cast<int32>(Material));
    if (estratos::IsCircuit(Material)) { Signals.try_emplace(Position, 0); }
    else if (estratos::IsCircuit(Before)) { Signals.erase(Position); ButtonUntil.Remove(Key); }
    return true;
}

void AIslandGameMode::UpdateCircuit(Cell Feet, float DeltaSeconds)
{
    if (Signals.empty()) { CircuitElapsed = 0.f; return; }
    CircuitElapsed += DeltaSeconds;
    if (CircuitElapsed < .2f) { return; }
    CircuitElapsed = FMath::Fmod(CircuitElapsed, .2f);
    const double Now = GetWorld()->GetTimeSeconds();
    auto Next = estratos::StepCircuit(Voxels, Signals, [&](Cell Target, Block Source)
    {
        if (Source == Block::PressureSensor)
        {
            return Feet.x == Target.x && Feet.y == Target.y && Feet.z == Target.z + 1;
        }
        if (Source == Block::CircuitClock) { return FMath::Fmod(Now, 6.0) < 3.0; }
        const auto* Until = ButtonUntil.Find(FIntVector(Target.x, Target.y, Target.z));
        return Until && Now < *Until;
    });
    Signals.swap(Next);
    TSet<FIntVector> ChangedChunks;
    for (const auto& [Target, Level] : Signals)
    {
        const Block Material = Voxels.Get(Target);
        if (Material != Block::LampOff && Material != Block::LampOn) { continue; }
        if (WriteBlock(Target, Level > 0 ? Block::LampOn : Block::LampOff))
        {
            ChangedChunks.Add(ChunkOrigin(Target));
        }
    }
    for (const auto& Chunk : ChangedChunks) { RebuildChunk(Chunk); }
}

bool AIslandGameMode::UseCircuit(Cell Target)
{
    auto Found = Signals.find(Target);
    if (Found == Signals.end()) { return false; }
    const Block Material = Voxels.Get(Target);
    if (Material == Block::SwitchOff || Material == Block::SwitchOn)
    {
        WriteBlock(Target, Material == Block::SwitchOff ? Block::SwitchOn : Block::SwitchOff);
        RefreshCell(Target);
    }
    else if (Material == Block::PulseButton)
    {
        ButtonUntil.Add(FIntVector(Target.x, Target.y, Target.z), GetWorld()->GetTimeSeconds() + 2.0);
    }
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(8, 2.f, FColor::Cyan,
            FString::Printf(TEXT("Sinal atual: %d / %d"), Found->second, estratos::MaxSignal));
    }
    return true;
}

void AIslandGameMode::RebuildChunk(FIntVector Origin)
{
    if (ChunkMeshJob.IsValid() && MeshJobOrigin == Origin) { bMeshJobInvalidated = true; }
    ChunksWithoutFaces.Remove(Origin);
    if (!ChunkActors.Contains(Origin) && !IsChunkVisible(Origin)) { return; }
    ApplyChunkMesh(Origin, BuildChunkQuads(Voxels, {Origin.X, Origin.Y, Origin.Z}));
}

void AIslandGameMode::ApplyChunkMesh(FIntVector Origin, const TArray<estratos::VoxelQuad>& Quads)
{
    const bool bReplaced = ChunkActors.Contains(Origin);
    AActor* Replacement = nullptr;
    if (!Quads.IsEmpty())
    {
        Replacement = SpawnChunk(*GetWorld(), {Origin.X, Origin.Y, Origin.Z}, Quads, !bAuditFrontier);
        if (!Replacement)
        {
            UE_LOG(LogTemp, Warning, TEXT("Falha ao criar a malha do chunk %s."), *Origin.ToString());
            return;
        }
    }

    // Only remove the old collider after the new component is registered.
    if (TObjectPtr<AActor> Existing; ChunkActors.RemoveAndCopyValue(Origin, Existing))
    {
        Existing->SetActorEnableCollision(false);
        Existing->Destroy();
    }
    if (Replacement)
    {
        ChunkActors.Add(Origin, Replacement);
    }
    else
    {
        ChunksWithoutFaces.Add(Origin);
    }
    ESTRATOS_DEBUG(TEXT("event=chunk_mesh x=%d y=%d z=%d quads=%d collider=%d replaced=%d"),
        Origin.X, Origin.Y, Origin.Z, Quads.Num(), Replacement != nullptr, bReplaced);
}

bool AIslandGameMode::IsChunkVisible(FIntVector Origin) const
{
    return estratos::ChunkDistance({Origin.X, Origin.Y, Origin.Z},
        {ViewOrigin.X, ViewOrigin.Y, ViewOrigin.Z}) <= estratos::LoadChunkDistance;
}

bool AIslandGameMode::NeedsChunk(FIntVector Origin) const
{
    return IsChunkVisible(Origin) && !ChunkActors.Contains(Origin) && !ChunksWithoutFaces.Contains(Origin);
}

void AIslandGameMode::UpdateFrontierPrefetch()
{
    constexpr int Size = estratos::VoxelWorld::ChunkSize;
    if (FrontierJob.IsValid())
    {
        if (!FrontierJob.IsReady()) { return; }
        FFrontierBatch Ready = FrontierJob.Get();
        FrontierJob = TFuture<FFrontierBatch>();
        for (auto& Entry : Ready)
        {
            if (!GeneratedFrontierColumns.Contains(Entry.Key))
            {
                PrefetchedFrontier.Add(Entry.Key, MoveTemp(Entry.Value));
            }
        }
    }

    for (auto It = PrefetchedFrontier.CreateIterator(); It; ++It)
    {
        const auto Key = It.Key();
        if (estratos::ChunkDistance({Key.X, Key.Y, 0}, {ViewOrigin.X, ViewOrigin.Y, 0}) > 3 * Size)
        {
            It.RemoveCurrent();
        }
    }

    TArray<FIntPoint> Missing;
    const FIntPoint Ahead(ViewOrigin.X + FrontierDirection.X * 2 * Size,
        ViewOrigin.Y + FrontierDirection.Y * 2 * Size);
    for (int32 Cross = -Size; Cross <= Size; Cross += Size)
    {
        const FIntPoint Column(Ahead.X + FrontierDirection.Y * Cross, Ahead.Y + FrontierDirection.X * Cross);
        if (estratos::FrontierColumnMayExist(Column.X, Column.Y, TerrainRevision) &&
            !GeneratedFrontierColumns.Contains(Column) && !PrefetchedFrontier.Contains(Column))
        {
            Missing.Add(Column);
        }
    }
    if (Missing.IsEmpty()) { return; }

    const uint32 WorldSeed = static_cast<uint32>(Seed);
    FrontierJob = Async(EAsyncExecution::ThreadPool, [Columns = MoveTemp(Missing), WorldSeed, Revision = TerrainRevision]()
    {
        TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_PrefetchFrontier);
        FFrontierBatch Batch;
        for (const FIntPoint Column : Columns)
        {
            auto& Blocks = Batch.Add(Column);
            estratos::VisitFrontierColumn(Column.X, Column.Y, WorldSeed,
                [&Blocks](Cell Position, Block Material) { Blocks.Add({Position, Material}); }, Revision);
        }
        return Batch;
    });
}

void AIslandGameMode::GenerateNearbyFrontier(FIntVector Origin)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_GenerateFrontier);
    constexpr int Size = estratos::VoxelWorld::ChunkSize;
    TSet<FIntVector> ChangedBoundaries;
    for (int32 Dy = -Size; Dy <= Size; Dy += Size)
    {
        for (int32 Dx = -Size; Dx <= Size; Dx += Size)
        {
            const FIntPoint Column(Origin.X + Dx, Origin.Y + Dy);
            if (!estratos::FrontierColumnMayExist(Column.X, Column.Y, TerrainRevision) || GeneratedFrontierColumns.Contains(Column)) { continue; }
            GeneratedFrontierColumns.Add(Column);
            const auto ApplyBlock = [this](Cell Position, Block Material)
            {
                const FIntVector Key(Position.x, Position.y, Position.z);
                if (!Edits.Contains(Key)) { Voxels.Set(Position, Material); }
            };
            TArray<FFrontierBlock> Cached;
            const bool bPrefetched = PrefetchedFrontier.RemoveAndCopyValue(Column, Cached);
            if (bPrefetched)
            {
                for (const FFrontierBlock& BlockData : Cached)
                {
                    ApplyBlock(BlockData.Position, BlockData.Material);
                }
            }
            else
            {
                estratos::VisitFrontierColumn(Column.X, Column.Y, static_cast<uint32>(Seed), ApplyBlock, TerrainRevision);
            }
            ESTRATOS_DEBUG(TEXT("event=frontier_generate x=%d y=%d revision=%d prefetched=%d"),
                Column.X, Column.Y, TerrainRevision, bPrefetched);
            for (const int32 Z : {-Size, 0})
            {
                for (int32 Y = -Size; Y <= Size; Y += Size)
                {
                    for (int32 X = -Size; X <= Size; X += Size)
                    {
                        ChangedBoundaries.Add(FIntVector(Column.X + X, Column.Y + Y, Z));
                    }
                }
            }
        }
    }
    for (const FIntVector Chunk : ChangedBoundaries)
    {
        ChunksWithoutFaces.Remove(Chunk);
        if (ChunkMeshJob.IsValid() && MeshJobOrigin == Chunk) { bMeshJobInvalidated = true; }
        if (ChunkActors.Contains(Chunk)) { RebuildChunk(Chunk); }
    }
}

void AIslandGameMode::UpdateVisibleChunks(FIntVector Origin)
{
    TRACE_CPUPROFILER_EVENT_SCOPE(Estratos_UpdateVisibleChunks);
    if (TerrainRevision >= estratos::AllDirectionsTerrainRevision)
    {
        const int32 Dx = Origin.X - ViewOrigin.X;
        const int32 Dy = Origin.Y - ViewOrigin.Y;
        if (Dx != 0 || Dy != 0)
        {
            FrontierDirection = FMath::Abs(Dx) >= FMath::Abs(Dy)
                ? FIntPoint(Dx < 0 ? -1 : 1, 0) : FIntPoint(0, Dy < 0 ? -1 : 1);
        }
    }
    ViewOrigin = Origin;
    GenerateNearbyFrontier(Origin);
    PendingChunks.Reset();
    const auto Distance = [Origin](FIntVector Key)
    {
        return estratos::ChunkDistance({Key.X, Key.Y, Key.Z}, {Origin.X, Origin.Y, Origin.Z});
    };
    for (auto It = ChunkActors.CreateIterator(); It; ++It)
    {
        if (Distance(It.Key()) > estratos::RetainChunkDistance)
        {
            ESTRATOS_DEBUG(TEXT("event=chunk_unload x=%d y=%d z=%d"), It.Key().X, It.Key().Y, It.Key().Z);
            It.Value()->SetActorEnableCollision(false);
            It.Value()->Destroy();
            It.RemoveCurrent();
        }
    }
    for (auto It = ChunksWithoutFaces.CreateIterator(); It; ++It)
    {
        if (Distance(*It) > estratos::RetainChunkDistance) { It.RemoveCurrent(); }
    }
    Voxels.VisitChunkOrigins([this, &Distance](Cell Chunk)
    {
        const FIntVector Key(Chunk.x, Chunk.y, Chunk.z);
        if (!NeedsChunk(Key)) { return; }
        // Nearby chunks must have collision before movement can reach them.
        if (Distance(Key) <= estratos::ImmediateChunkDistance)
        {
            RebuildChunk(Key);
        }
        else
        {
            PendingChunks.Add(Key);
        }
    });
    PendingChunks.Sort([&Distance](FIntVector A, FIntVector B) { return Distance(A) > Distance(B); });
}

void AIslandGameMode::LoadNextPendingChunk()
{
    if (ChunkMeshJob.IsValid())
    {
        if (!ChunkMeshJob.IsReady()) { return; }
        auto Quads = ChunkMeshJob.Get();
        ChunkMeshJob = TFuture<TArray<estratos::VoxelQuad>>();
        if (!bMeshJobInvalidated && NeedsChunk(MeshJobOrigin))
        {
            ApplyChunkMesh(MeshJobOrigin, Quads);
        }
        else if (NeedsChunk(MeshJobOrigin))
        {
            PendingChunks.AddUnique(MeshJobOrigin);
        }
    }

    while (!PendingChunks.IsEmpty())
    {
        const FIntVector Origin = PendingChunks.Pop();
        if (!NeedsChunk(Origin)) { continue; }
        const Cell Chunk{Origin.X, Origin.Y, Origin.Z};
        MeshJobOrigin = Origin;
        bMeshJobInvalidated = false;
        ChunkMeshJob = Async(EAsyncExecution::ThreadPool,
            [Snapshot = Voxels.SnapshotForMeshing(Chunk), Chunk]()
            {
                return BuildChunkQuads(Snapshot, Chunk);
            });
        return;
    }
}

void AIslandGameMode::RefreshCell(Cell Position)
{
    RefreshColumn(Position, Position.z);
}

void AIslandGameMode::RefreshColumn(Cell Top, int BottomZ)
{
    RefreshRegion(Top, {Top.x, Top.y, BottomZ}, Top);
}

void AIslandGameMode::RefreshRegion(Cell Edited, Cell Low, Cell High)
{
    const FIntVector Origin = ChunkOrigin(Edited);
    RebuildChunk(Origin);
    constexpr int Reach = estratos::CrystalLightLevel + 1;
    constexpr int Size = estratos::VoxelWorld::ChunkSize;
    const FIntVector Min = ChunkOrigin({Low.x - Reach, Low.y - Reach, Low.z - Reach});
    const FIntVector Max = ChunkOrigin({High.x + Reach, High.y + Reach, High.z + Reach});
    for (int Z = Min.Z; Z <= Max.Z; Z += Size)
    {
        for (int Y = Min.Y; Y <= Max.Y; Y += Size)
        {
            for (int X = Min.X; X <= Max.X; X += Size)
            {
                const FIntVector Neighbor(X, Y, Z);
                if (Neighbor == Origin) { continue; }
                if (ChunkMeshJob.IsValid() && MeshJobOrigin == Neighbor) { bMeshJobInvalidated = true; }
                ChunksWithoutFaces.Remove(Neighbor);
                if (ChunkActors.Contains(Neighbor)) { RebuildChunk(Neighbor); }
            }
        }
    }
}

void AIslandGameMode::UpdateBeacon()
{
    BeaconLight->SetLightColor(bSignalRestored ? FColor::Green : FColor(255, 110, 30));
}

void AIslandGameMode::SpawnCampTrader()
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Base) { return; }
    const Cell Station = estratos::CampWorkbenchCell(static_cast<uint32>(Seed));
    const FVector Foot = (ToVector(Station) + FVector(-.5, .5, 0)) * CellSize;
    CampTrader = GetWorld()->SpawnActor<AActor>();
    if (!CampTrader) { return; }

    const auto AddPart = [&](FVector Offset, FVector Scale, FLinearColor Color)
    {
        auto* Part = NewObject<UStaticMeshComponent>(CampTrader.Get());
        CampTrader->AddInstanceComponent(Part);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetStaticMesh(Cube);
        if (auto* Root = CampTrader->GetRootComponent()) { Part->SetupAttachment(Root); }
        else { CampTrader->SetRootComponent(Part); }
        if (auto* Tint = UMaterialInstanceDynamic::Create(Base, Part))
        {
            Tint->SetVectorParameterValue(TEXT("Color"), Color);
            Part->SetMaterial(0, Tint);
        }
        Part->RegisterComponent();
        Part->SetWorldLocation(Foot + Offset);
        Part->SetWorldScale3D(Scale);
    };
    AddPart(FVector(0, 0, 62), FVector(.48, .54, 1.24), FLinearColor(.19, .40, .52));
    AddPart(FVector(0, 0, 146), FVector(.42, .42, .44), FLinearColor(.64, .44, .31));
    AddPart(FVector(0, 0, 171), FVector(.56, .56, .10), FLinearColor(.30, .20, .46));
    CampTrader->SetActorHiddenInGame(true);
}

void AIslandGameMode::UpdateCampTrade(APlayerController& Player, const FVector& Position)
{
    if (!CampTrader) { return; }
    const Cell Station = estratos::CampWorkbenchCell(static_cast<uint32>(Seed));
    const bool bStationReady = IsChunkVisible(ChunkOrigin(Station)) && Voxels.Get(Station) == Block::Workbench;
    CampTrader->SetActorHiddenInGame(!bStationReady);
    if (!bStationReady || bInventoryOpen || bMapOpen ||
        FVector::DistSquared(Position, CampTrader->GetActorLocation()) > FMath::Square(250.0))
    {
        return;
    }
    const TCHAR* Offer = TEXT("Comerciante | E: cristal por 3 bagas | Shift+E: ambar por 12");
    if (Player.WasInputKeyJustPressed(EKeys::E))
    {
        const bool bAmber = Player.IsInputKeyDown(EKeys::LeftShift) || Player.IsInputKeyDown(EKeys::RightShift);
        const bool bTraded = bAmber ? estratos::TradeAmberForBerries(AmberCount, BerryCount)
            : estratos::TradeCrystalForBerries(CrystalCount, BerryCount);
        ESTRATOS_DEBUG(TEXT("event=camp_trade success=%d crystals=%d berries=%d"), bTraded, CrystalCount, BerryCount);
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(8, 2.f, bTraded ? FColor::Green : FColor::Yellow,
                bTraded ? TEXT("Troca concluida.") : TEXT("Troca indisponivel. Confira o saldo."));
        }
    }
    if (GEngine) { GEngine->AddOnScreenDebugMessage(12, .2f, FColor::White, Offer); }
}

void AIslandGameMode::SpawnMiningFragments(const FVector& Impact, const FVector& Normal, Block Material)
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Base) { return; }
    auto* Tint = UMaterialInstanceDynamic::Create(Base, this);
    if (!Tint) { return; }
    const auto& Color = estratos::DefinitionFor(Material).color;
    Tint->SetVectorParameterValue(TEXT("Color"), FLinearColor(Color[0], Color[1], Color[2]));
    const FVector Origin = Impact + Normal * 6.0;
    constexpr int FragmentLimit = 36;
    for (int Index = 0; Index < 6 && MiningFragments.Num() < FragmentLimit; ++Index)
    {
        auto* Actor = GetWorld()->SpawnActor<AStaticMeshActor>();
        if (!Actor) { continue; }
        auto* Mesh = Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0, Tint);
        Actor->SetActorLocation(Origin);
        Actor->SetActorScale3D(FVector(.05 + .012 * (Index % 3)));
        const FVector Scatter((Index % 3 - 1) * 90.0, (Index / 3 == 0 ? -1.0 : 1.0) * 75.0,
            95.0 + Index * 15.0);
        MiningFragments.Add(FMiningFragment{TWeakObjectPtr<AStaticMeshActor>(Actor), Origin, Normal * 130.0 + Scatter, 0.f});
    }
}

void AIslandGameMode::UpdateMiningFragments(float DeltaSeconds)
{
    for (int Index = MiningFragments.Num() - 1; Index >= 0; --Index)
    {
        auto& Fragment = MiningFragments[Index];
        Fragment.Age += DeltaSeconds;
        auto* Actor = Fragment.Actor.Get();
        if (!Actor || Fragment.Age >= .42f)
        {
            if (Actor) { Actor->Destroy(); }
            MiningFragments.RemoveAtSwap(Index);
            continue;
        }
        const double Time = Fragment.Age;
        Actor->SetActorLocation(Fragment.Origin + Fragment.Velocity * Time - FVector(0, 0, 490.0 * Time * Time));
        Actor->SetActorRotation(FRotator(Time * 220.0, Time * 130.0, Time * 160.0));
    }
}

void AIslandGameMode::SpawnClouds()
{
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Base = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    if (!Cube || !Base) { return; }
    auto* White = UMaterialInstanceDynamic::Create(Base, this);
    White->SetVectorParameterValue(TEXT("Color"), FLinearColor(.93f, .96f, 1.f));

    for (int32 Index = 0; Index < 12; ++Index)
    {
        auto* Cloud = GetWorld()->SpawnActor<AStaticMeshActor>();
        if (!Cloud) { continue; }
        auto* Mesh = Cloud->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0, White);
        const bool bMain = Index % 2 == 0;
        Cloud->SetActorScale3D(bMain ? FVector(17, 7, .8) : FVector(8, 8, .7));
        Clouds.Add(Cloud);
    }
    UpdateClouds(ResumePosition);
}

void AIslandGameMode::UpdateClouds(const FVector& Position)
{
    if (Clouds.IsEmpty()) { return; }
    constexpr double Period = 32000.0;
    const double Drift = static_cast<double>(GetWorld()->GetTimeSeconds()) * 115.0;
    const auto WrapNear = [](double WorldCoordinate, double Center)
    {
        const double Delta = WorldCoordinate - Center;
        return Center + Delta - Period * std::floor(Delta / Period + .5);
    };
    for (int32 Index = 0; Index < Clouds.Num(); ++Index)
    {
        const int32 Group = Index / 2;
        const auto Sample = estratos::SampleTerrain(Group, 0, static_cast<uint32>(Seed));
        const double X = WrapNear(1500.0 + Group * 5340.0 + Drift, Position.X);
        const double Y = WrapNear(500.0 + static_cast<double>(Sample % 28000u), Position.Y);
        const bool bMain = Index % 2 == 0;
        Clouds[Index]->SetActorLocation(FVector(X + (bMain ? 0.0 : 550.0),
            Y + (bMain ? 0.0 : 300.0), 3600.0 + Group * 210.0 + (bMain ? 0.0 : 75.0)));
    }
}

void AIslandGameMode::UpdateDayLighting()
{
    if (!SunActor || !SkyFill || !LocalFill) { return; }
    const auto Light = estratos::EvaluateDayLighting(DayPhase);
    SunActor->SetActorRotation(FRotator(Light.sunPitch, 155, 0));
    const float Warmth = static_cast<float>(Light.twilight);
    SunActor->GetLightComponent()->SetLightColor(FLinearColor(1.f, .91f - .28f * Warmth, .77f - .41f * Warmth));
    const double WeatherShade = 1.0 - .29 * Weather.rain - .21 * Weather.storm;
    SunActor->GetLightComponent()->SetIntensity(static_cast<float>(4.0 * Light.daylight * WeatherShade));
    SkyFill->SetIntensity(static_cast<float>(0.12 + 1.13 * Light.daylight * WeatherShade));
    LocalFill->SetIntensity(static_cast<float>(1000.0 + 13000.0 * Light.daylight));
}

void AIslandGameMode::UpdateThunder(double ElapsedSeconds)
{
    constexpr double SoundDelay = .85;
    constexpr double SoundDuration = 1.8;
    const double PreviousAge = LightningAge;
    LightningAge = estratos::SecondsSinceLightning(ElapsedSeconds, static_cast<uint32>(Seed));
    if (PreviousAge < SoundDelay && LightningAge >= SoundDelay && LightningAge < SoundDelay + .5)
    {
        PlayThunder();
        ESTRATOS_DEBUG(TEXT("event=thunder elapsed=%.2f"), ElapsedSeconds);
    }
    if (IsValid(ThunderAudio.Get()) && LightningAge >= SoundDelay + SoundDuration)
    {
        ThunderAudio->Stop();
        ThunderAudio = nullptr;
    }
}

void AIslandGameMode::UpdateFootsteps(const AIslandCharacter& Character, float DeltaSeconds)
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (IsValid(FootstepAudio.Get()) && Now >= FootstepStopTime)
    {
        FootstepAudio->Stop();
        FootstepAudio = nullptr;
    }
    if (IsValid(MiningAudio.Get()) && Now >= MiningStopTime)
    {
        MiningAudio->Stop();
        MiningAudio = nullptr;
    }
    const auto* Movement = Character.GetCharacterMovement();
    const double Speed = Movement->Velocity.Size2D();
    if (!Movement->IsMovingOnGround() || Speed < 30.0)
    {
        FootstepDistance = 0.0;
        return;
    }
    constexpr double Stride = 175.0;
    FootstepDistance += Speed * DeltaSeconds;
    if (FootstepDistance < Stride) { return; }
    FootstepDistance = FMath::Fmod(FootstepDistance, Stride);
    const double FootOffset = Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    const FVector Origin = Character.GetActorLocation() - FVector(0, 0, FootOffset);
    const Block Surface = Voxels.Get(CellAt(Origin - FVector(0, 0, 6)));
    if (!estratos::DefinitionFor(Surface).solid) { return; }

    const auto Profile = estratos::FootstepFor(Surface);
    if (IsValid(FootstepAudio.Get())) { FootstepAudio->Stop(); }
    FootstepAudio = PlayVoxelImpact(Origin, Profile, 1.f);
    FootstepStopTime = Now + Profile.duration + .05;
}

UAudioComponent* AIslandGameMode::PlayVoxelImpact(const FVector& Origin, estratos::FootstepProfile Profile, float Volume)
{
    constexpr int32 Rate = 22050;
    constexpr double Tau = 6.283185307179586;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(FMath::RoundToInt32(Profile.duration * Rate));
    double Filtered = 0.0;
    for (int32 Index = 0; Index < Samples.Num(); ++Index)
    {
        ImpactNoise = ImpactNoise * 1664525u + 1013904223u;
        const double Noise = static_cast<double>(ImpactNoise >> 16) / 32768.0 - 1.0;
        Filtered += Profile.texture * (Noise - Filtered);
        const double Time = static_cast<double>(Index) / Rate;
        const double Fade = 1.0 - Time / Profile.duration;
        const double Attack = FMath::Min(Time * 300.0, 1.0);
        const double Tone = std::sin(Tau * Profile.toneHz * Time) * .22;
        Samples[Index] = static_cast<int16>(8500.0 * Attack * Fade * Fade * (Filtered + Tone));
    }
    if (!ImpactAttenuation)
    {
        ImpactAttenuation = NewObject<USoundAttenuation>(this);
        auto& Settings = ImpactAttenuation->Attenuation;
        Settings.bAttenuate = true;
        Settings.bSpatialize = true;
        Settings.AttenuationShapeExtents = FVector(100);
        Settings.FalloffDistance = 900.f;
    }
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = static_cast<float>(Profile.duration);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    return UGameplayStatics::SpawnSoundAtLocation(this, Wave, Origin, FRotator::ZeroRotator,
        Volume, 1.f, 0.f, ImpactAttenuation.Get());
}

void AIslandGameMode::UpdateAmbientMusic(double Now)
{
    if (IsValid(AmbientMusic.Get()) && Now >= MusicStopTime)
    {
        AmbientMusic->Stop();
        AmbientMusic = nullptr;
    }
    if (Now < NextMusicTime) { return; }
    NextMusicTime = Now + 54.0;

    constexpr int32 Rate = 22050;
    constexpr int32 NoteCount = 8;
    constexpr double Beat = 1.15;
    constexpr double NoteDuration = 2.8;
    constexpr double Duration = (NoteCount - 1) * Beat + NoteDuration;
    constexpr double Tau = 6.283185307179586;
    constexpr double DayNotes[] = {220.0, 329.63, 440.0, 369.99, 293.66, 329.63, 246.94, 220.0};
    constexpr double NightNotes[] = {164.81, 246.94, 293.66, 220.0, 196.0, 246.94, 185.0, 164.81};
    const auto& Notes = estratos::EvaluateDayLighting(DayPhase).daylight >= .4 ? DayNotes : NightNotes;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(FMath::RoundToInt32(Duration * Rate));

    for (int32 Index = 0; Index < Samples.Num(); ++Index)
    {
        const double Time = static_cast<double>(Index) / Rate;
        double Mix = 0.0;
        for (int32 Note = 0; Note < NoteCount; ++Note)
        {
            const double Age = Time - Note * Beat;
            if (Age < 0.0 || Age >= NoteDuration) { continue; }
            const double Tail = 1.0 - Age / NoteDuration;
            const double Envelope = FMath::Min(Age / .18, 1.0) * Tail * Tail;
            const double Phase = Tau * Notes[Note] * Age;
            Mix += Envelope * (std::sin(Phase) + .22 * std::sin(Phase * 2.0) + .14 * std::sin(Phase * .5));
        }
        Samples[Index] = static_cast<int16>(Mix * 3600.0);
    }

    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = static_cast<float>(Duration);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    AmbientMusic = UGameplayStatics::SpawnSound2D(this, Wave, .32f);
    MusicStopTime = Now + Duration + .1;
}

void AIslandGameMode::PlayThunder()
{
    constexpr int32 Rate = 22050;
    constexpr int32 SampleCount = 39690;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(SampleCount);

    uint32 NoiseState = static_cast<uint32>(Seed) ^ 0x7cf61a43u;
    double Rumbling = 0.0;
    for (int32 Index = 0; Index < SampleCount; ++Index)
    {
        NoiseState = NoiseState * 1664525u + 1013904223u;
        const double Noise = static_cast<double>(NoiseState >> 16) / 32768.0 - 1.0;
        Rumbling += .025 * (Noise - Rumbling);
        const double Progress = static_cast<double>(Index) / SampleCount;
        const double Envelope = FMath::Min(Progress * 38.0, 1.0) * (1.0 - Progress) * (1.0 - Progress);
        Samples[Index] = static_cast<int16>(12000.0 * Envelope * (Rumbling + .12 * Noise));
    }

    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels = 1;
    Wave->Duration = static_cast<float>(SampleCount) / Rate;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
    ThunderAudio = UGameplayStatics::SpawnSound2D(this, Wave);
}

void AIslandGameMode::UpdateRainShelter()
{
    bShelteredFromRain = false;
    bSnowing = false;
    if (Weather.rain <= 0.0) { return; }
    const auto* Player = GetWorld()->GetFirstPlayerController();
    if (!Player || !Player->GetPawn()) { return; }
    FVector Eye;
    FRotator View;
    Player->GetPlayerViewPoint(Eye, View);
    const Cell ViewCell = CellAt(Eye);
    bSnowing = estratos::IsSnowyHighland(ViewCell.x, ViewCell.z - 1, TerrainRevision);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(EstratosRainShelter), true, Player->GetPawn());
    bShelteredFromRain = GetWorld()->LineTraceTestByChannel(Eye, Eye + FVector(0, 0, 6000),
        ECC_Visibility, Query);
}

void AIslandGameMode::UpdateSwampFog(double PlayerX)
{
    if (!SwampFog) { return; }
    const double Weight = estratos::SwampFogWeight(PlayerX / CellSize, TerrainRevision);
    const auto Light = estratos::EvaluateDayLighting(DayPhase);
    const float Density = static_cast<float>(Weight * (.055 - .025 * Light.daylight));
    if (FMath::Abs(Density - AppliedFogDensity) >= .001f || (Density == 0.f && AppliedFogDensity > 0.f))
    {
        SwampFog->SetFogDensity(Density);
        AppliedFogDensity = Density;
    }
}

void AIslandGameMode::FinishFrontierAudit(bool bPassed, const TCHAR* Reason)
{
    bAuditFinished = true;
    UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT RESULT %s scenario=frontier_walk reason=%s"),
        bPassed ? TEXT("PASS") : TEXT("FAIL"), Reason);
    FPlatformMisc::RequestExit(false);
}

void AIslandGameMode::TickFrontierAudit(AIslandCharacter* Character, float DeltaSeconds)
{
    if (bAuditFinished) { return; }
    AuditElapsed += DeltaSeconds;
    if (AuditElapsed > 15.f)
    {
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT STATE position=%s"),
            Character ? *Character->GetActorLocation().ToString() : TEXT("no_pawn"));
        FinishFrontierAudit(false, TEXT("timeout"));
        return;
    }
    if (!Character) { return; }
    if (!bAuditFrontierInitiallyAbsent)
    {
        FinishFrontierAudit(false, TEXT("frontier_already_generated"));
        return;
    }

    const FVector Position = Character->GetActorLocation();
    const bool bGrounded = Character->GetCharacterMovement()->IsMovingOnGround();
    if (!bAuditStartedWalking)
    {
        if (!bGrounded) { return; }
        bAuditStartedWalking = true;
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT COMMAND walk direction=east start=%s"), *Position.ToString());
    }
    if (!bGrounded || Position.X < 2800.0)
    {
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_AUDIT STATE position=%s grounded=%d"), *Position.ToString(), bGrounded ? 1 : 0);
        FinishFrontierAudit(false, TEXT("lost_ground_or_respawned"));
        return;
    }
    if (Position.X >= 4050.0)
    {
        const FIntVector Current = ChunkOrigin(CellAt(Position));
        const bool bCrossed = Current.X == 32;
        const bool bGenerated = Voxels.Get({48, 0, -3}) != Block::Air;
        const bool bTracked = ExploredColumns.Contains(FIntPoint(Current.X, Current.Y));
        UE_LOG(LogTemp, Display,
            TEXT("ESTRATOS_AUDIT CHECK position=%s chunk_x=%d new_frontier=%d visited=%d grounded=1"),
            *Position.ToString(), Current.X, bGenerated ? 1 : 0, bTracked ? 1 : 0);
        FinishFrontierAudit(bCrossed && bGenerated && bTracked,
            bCrossed && bGenerated && bTracked ? TEXT("checks_passed") : TEXT("frontier_or_map_check_failed"));
        return;
    }
    Character->AddMovementInput(FVector::ForwardVector, 1.f);
}

estratos::Tool AIslandGameMode::EffectiveTool() const
{
    return ToolUses[static_cast<int>(EquippedTool)] > 0 ? EquippedTool : estratos::Tool::Hand;
}

void AIslandGameMode::WearTool()
{
    auto& Uses = ToolUses[static_cast<int>(EquippedTool)];
    if (EquippedTool != estratos::Tool::Hand && Uses > 0)
    {
        --Uses;
        if (Uses == 0 && GEngine)
        {
            GEngine->AddOnScreenDebugMessage(8, 3.f, FColor::Yellow, TEXT("Ferramenta gasta. Use R junto a uma bancada."));
        }
    }
}

bool AIslandGameMode::HasWorkbenchNear(FVector Position) const
{
    const Cell Feet = CellAt(Position);
    constexpr double Radius = 250.0;
    for (int Z = -3; Z <= 3; ++Z)
    {
        for (int Y = -3; Y <= 3; ++Y)
        {
            for (int X = -3; X <= 3; ++X)
            {
                const Cell Target{Feet.x + X, Feet.y + Y, Feet.z + Z};
                if (Voxels.Get(Target) == Block::Workbench &&
                    FVector::DistSquared(Position, (ToVector(Target) + FVector(.5)) * CellSize) <= Radius * Radius)
                {
                    return true;
                }
            }
        }
    }
    return false;
}

TArray<FString> AIslandGameMode::DescribeInventory() const
{
    const TCHAR* Detail = SelectedBlock == Block::Workbench ? TEXT("Estacao de reparo") : SelectedBlock == Block::Planks ? TEXT("Bloco de construcao fabricado") : SelectedBlock == Block::Crystal ? TEXT("Material de sinal; picareta acelera a coleta") :
        SelectedBlock == Block::Bark ? TEXT("Material de ferramentas; machado acelera a coleta") :
        TEXT("Material de construcao; picareta acelera a coleta");
    return {
        FString::Printf(TEXT("1 Rocha: %d | bloco de construcao"), ShaleCount),
        FString::Printf(TEXT("2 Cristal: %d | construcoes e repetidor"), CrystalCount),
        FString::Printf(TEXT("3 Madeira: %d | blocos e ferramentas"), WoodCount),
        FString::Printf(TEXT("Ambar: %d | Shift+E com o comerciante"), AmberCount),
        FString::Printf(TEXT("Bagas: %d | F come | Y planta ou colhe em solo preparado"), BerryCount),
        FString::Printf(TEXT("Graos: %d | X planta cereal ou colhe | Q aduba com muda"), GrainCount),
        FString::Printf(TEXT("Raizes: %d | Z planta ou colhe | V come"), RootCount),
        FString::Printf(TEXT("Mudas: %d | G planta no topo de um bloco de solo"), SaplingCount),
        FString::Printf(TEXT("Equipado: %s | 5 Mao, 6 Machado, 7 Picareta, 8 Pa, 9 Enxada"), ToolLabel(EquippedTool)),
        FString::Printf(TEXT("J Machado | 2 madeiras + 1 rocha | %s"), bHasAxe ? TEXT("fabricado") : TEXT("disponivel para fabricar")),
        FString::Printf(TEXT("L Picareta | 1 madeira + 2 rochas | %s"), bHasPickaxe ? TEXT("fabricada") : TEXT("disponivel para fabricar")),
        FString::Printf(TEXT("B Pa | 1 madeira + 1 rocha | %s"), bHasShovel ? TEXT("fabricada") : TEXT("a fabricar")),
        FString::Printf(TEXT("H Enxada | 2 madeiras + 2 rochas | %s | T prepara solo"), bHasHoe ? TEXT("fabricada") : TEXT("a fabricar")),
        FString::Printf(TEXT("4 Tabuas: %d | P fabrica 4 por madeira | Shift+P fabrica o maximo"), PlankCount),
        FString::Printf(TEXT("0 Bancada: %d | U fabrica por 4 tabuas"), WorkbenchCount),
        FString::Printf(TEXT("Usos: %d | R repara junto a bancada por 1 rocha"),
            ToolUses[static_cast<int>(EquippedTool)]),
        FString::Printf(TEXT("Planador | %s"), bHasGlider ? TEXT("segure Alt durante a queda") : TEXT("; : 4 tabuas e 2 madeiras")),
        FString::Printf(TEXT("Selecionado: %s | %s"), MaterialLabel(SelectedBlock), Detail)
    };
}

void AIslandGameMode::UpdateInventoryControls(APlayerController& Player)
{
    if (Player.WasInputKeyJustPressed(EKeys::I))
    {
        bInventoryOpen = !bInventoryOpen;
        if (bInventoryOpen) { bMapOpen = false; }
    }
    if (Player.WasInputKeyJustPressed(EKeys::One)) { SelectedBlock = Block::Shale; }
    if (Player.WasInputKeyJustPressed(EKeys::Two)) { SelectedBlock = Block::Crystal; }
    if (Player.WasInputKeyJustPressed(EKeys::Three)) { SelectedBlock = Block::Bark; }
    if (Player.WasInputKeyJustPressed(EKeys::Four)) { SelectedBlock = Block::Planks; }
    if (Player.WasInputKeyJustPressed(EKeys::Zero)) { SelectedBlock = Block::Workbench; }
    if (Player.WasInputKeyJustPressed(EKeys::O))
    {
        CircuitSelection = (CircuitSelection + 1) % UE_ARRAY_COUNT(estratos::CircuitPalette);
        SelectedBlock = estratos::CircuitPalette[CircuitSelection];
    }
    const int32 Scroll = int32(Player.WasInputKeyJustPressed(EKeys::MouseScrollUp)) -
        int32(Player.WasInputKeyJustPressed(EKeys::MouseScrollDown));
    if (Scroll != 0)
    {
        constexpr Block Slots[] = {Block::Shale, Block::Crystal, Block::Bark, Block::Planks, Block::Workbench};
        constexpr int32 SlotCount = UE_ARRAY_COUNT(Slots);
        int32 Selected = 0;
        for (int32 Index = 0; Index < SlotCount; ++Index)
        {
            if (Slots[Index] == SelectedBlock) { Selected = Index; break; }
        }
        SelectedBlock = Slots[(Selected + Scroll + SlotCount) % SlotCount];
    }

    using estratos::Tool;
    const auto Before = EquippedTool;
    if (Player.WasInputKeyJustPressed(EKeys::Five)) { EquippedTool = Tool::Hand; }
    if (bHasAxe && Player.WasInputKeyJustPressed(EKeys::Six)) { EquippedTool = Tool::Axe; }
    if (bHasPickaxe && Player.WasInputKeyJustPressed(EKeys::Seven)) { EquippedTool = Tool::Pickaxe; }
    if (bHasShovel && Player.WasInputKeyJustPressed(EKeys::Eight)) { EquippedTool = Tool::Shovel; }
    if (bHasHoe && Player.WasInputKeyJustPressed(EKeys::Nine)) { EquippedTool = Tool::Hoe; }
    const auto TryCraftTool = [&](const FKey& Key, Tool Item, bool& Owned)
    {
        if (!Player.WasInputKeyJustPressed(Key)) { return; }
        const bool bCrafted = estratos::CraftTool(Item, Owned, WoodCount, ShaleCount);
        if (bCrafted)
        {
            EquippedTool = Item;
            ToolUses[static_cast<int>(Item)] = estratos::ToolMaxUses;
        }
        ESTRATOS_DEBUG(TEXT("event=tool_craft item=%s success=%d wood=%d rock=%d"),
            ToolLabel(Item), bCrafted, WoodCount, ShaleCount);
        if (GEngine && !bCrafted)
        {
            const auto Cost = estratos::CostOf(Item);
            GEngine->AddOnScreenDebugMessage(8, 2.f, FColor::Yellow,
                FString::Printf(TEXT("Requer %d madeira e %d rocha ou ja fabricado."), Cost.wood, Cost.rock));
        }
    };
    TryCraftTool(EKeys::J, Tool::Axe, bHasAxe);
    TryCraftTool(EKeys::L, Tool::Pickaxe, bHasPickaxe);
    TryCraftTool(EKeys::B, Tool::Shovel, bHasShovel);
    TryCraftTool(EKeys::H, Tool::Hoe, bHasHoe);
    if (bInventoryOpen && Player.WasInputKeyJustPressed(EKeys::P))
    {
        const bool bBatch = Player.IsInputKeyDown(EKeys::LeftShift) || Player.IsInputKeyDown(EKeys::RightShift);
        const int Crafted = estratos::CraftPlanks(bBatch ? WoodCount : 1, WoodCount, PlankCount);
        ESTRATOS_DEBUG(TEXT("event=plank_craft batches=%d planks=%d"), Crafted, PlankCount);
    }
    if (bInventoryOpen && Player.WasInputKeyJustPressed(EKeys::Semicolon) && !bHasGlider)
    {
        const bool bCrafted = estratos::CraftGlider(bHasGlider, PlankCount, WoodCount);
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(8, 2.f, bCrafted ? FColor::Green : FColor::Yellow,
                bCrafted ? TEXT("Planador fabricado. Segure Alt durante a queda.") : TEXT("Requer 4 tabuas e 2 madeiras."));
        }
        ESTRATOS_DEBUG(TEXT("event=glider_craft success=%d"), bCrafted);
    }
    if (bInventoryOpen && Player.WasInputKeyJustPressed(EKeys::U))
    {
        const bool bCrafted = estratos::CraftWorkbench(PlankCount, WorkbenchCount);
        if (bCrafted) { SelectedBlock = Block::Workbench; }
        ESTRATOS_DEBUG(TEXT("event=workbench_craft success=%d"), bCrafted);
    }
    if (Player.WasInputKeyJustPressed(EKeys::R) && Player.GetPawn())
    {
        const bool bRepaired = estratos::RepairTool(EquippedTool,
            HasWorkbenchNear(Player.GetPawn()->GetActorLocation()),
            ToolUses[static_cast<int>(EquippedTool)], ShaleCount);
        if (bRepaired) { MiningBlock = Block::Air; }
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(8, 2.f, bRepaired ? FColor::Green : FColor::Yellow,
                bRepaired ? TEXT("Ferramenta reparada.") : TEXT("Equipe uma ferramenta gasta e leve 1 rocha a bancada."));
        }
    }
    if (Before != EquippedTool)
    {
        MiningBlock = Block::Air;
        ESTRATOS_DEBUG(TEXT("event=tool_equip tool=%d"), static_cast<int32>(EquippedTool));
    }
}

bool AIslandGameMode::TryPlantSapling(Cell Position)
{
    const FIntVector Key(Position.x, Position.y, Position.z);
    const auto Soil = Voxels.Get({Position.x, Position.y, Position.z - 1});
    if (SaplingCount <= 0 || PlantedSaplings.Contains(Key) || Voxels.Get(Position) != Block::Air ||
        (Soil != Block::Grass && Soil != Block::Shale))
    {
        ESTRATOS_DEBUG(TEXT("event=sapling_plant result=rejected position=%s"), *Key.ToString());
        return false;
    }
    PlantedSaplings.Add(Key, 12.f);
    --SaplingCount;
    ESTRATOS_DEBUG(TEXT("event=sapling_plant result=ok position=%s balance=%d"), *Key.ToString(), SaplingCount);
    return true;
}

bool AIslandGameMode::CanPollinateCrops() const
{
    return Weather.rain <= .01 && estratos::EvaluateDayLighting(DayPhase).daylight >= .4;
}

void AIslandGameMode::UpdateFarmPlots(float DeltaSeconds)
{
    if (BerryPlots.IsEmpty()) { FarmUpdateElapsed = 0.f; return; }
    FarmUpdateElapsed += DeltaSeconds;
    if (FarmUpdateElapsed < .25f) { return; }
    const float Elapsed = FarmUpdateElapsed;
    FarmUpdateElapsed = 0.f;
    const bool bDryDaylight = CanPollinateCrops();
    for (auto It = BerryPlots.CreateIterator(); It; ++It)
    {
        const auto Key = It.Key();
        const Cell Crop{Key.X, Key.Y, Key.Z};
        if (!IsChunkVisible(ChunkOrigin(Crop))) { continue; }
        const Cell Soil{Crop.x, Crop.y, Crop.z - 1};
        const auto Current = Voxels.Get(Crop);
        if (!estratos::IsCrop(Current) || Voxels.Get(Soil) != Block::TilledSoil)
        {
            if (estratos::IsCrop(Current) && WriteBlock(Crop, Block::Air)) { RefreshCell(Crop); }
            It.RemoveCurrent();
            continue;
        }
        if (It.Value() <= 0.f) { continue; }
        const bool bPollinated = estratos::IsBerryCrop(Current) &&
            estratos::HasPollination(Voxels, Soil, bDryDaylight);
        const float Speed = estratos::CropGrowthRate(estratos::HasIrrigation(Voxels, Soil), bPollinated);
        It.Value() = FMath::Max(0.f, It.Value() - Elapsed * Speed);
        if (WriteBlock(Crop, estratos::CropStage(Current, It.Value()))) { RefreshCell(Crop); }
    }
}

void AIslandGameMode::UseFarmPlot(Cell Soil, Block Seedling, bool bCompost)
{
    if (Voxels.Get(Soil) != Block::TilledSoil) { return; }
    const Cell Crop{Soil.x, Soil.y, Soil.z + 1};
    const FIntVector Key(Crop.x, Crop.y, Crop.z);
    const auto Current = Voxels.Get(Crop);
    if (bCompost)
    {
        auto* Remaining = BerryPlots.Find(Key);
        if (estratos::IsCrop(Current) && Remaining && estratos::ApplyCompost(*Remaining, SaplingCount))
        {
            if (WriteBlock(Crop, estratos::CropStage(Current, *Remaining))) { RefreshCell(Crop); }
            ESTRATOS_DEBUG(TEXT("event=crop_compost position=%s remaining=%.1f"), *Key.ToString(), *Remaining);
        }
        return;
    }
    const bool bRoot = Seedling == Block::RootSeedling;
    const bool bCereal = Seedling == Block::CerealSeedling;
    const Block Ripe = estratos::CropStage(Seedling, 0.f);
    int32& Supply = bRoot ? RootCount : (bCereal ? GrainCount : BerryCount);
    const int32 Harvest = bRoot ? estratos::RootHarvest : (bCereal ? estratos::CerealHarvest : estratos::BerryHarvest);
    if (Current == Ripe && Supply <= TNumericLimits<int32>::Max() - Harvest)
    {
        WriteBlock(Crop, Block::Air);
        Supply += Harvest;
        BerryPlots.Remove(Key);
        RefreshCell(Crop);
        ESTRATOS_DEBUG(TEXT("event=crop_harvest position=%s crop=%d total=%d"), *Key.ToString(), static_cast<int32>(Ripe), Supply);
    }
    else if (Seedling == Block::BerrySeedling && estratos::IsBerryCrop(Current) &&
        Current != Block::BerryRipe && GEngine)
    {
        const bool bPollinated = estratos::HasPollination(Voxels, Soil, CanPollinateCrops());
        GEngine->AddOnScreenDebugMessage(8, 2.f, FColor::Green,
            bPollinated ? TEXT("Bagas em crescimento. Polinizacao ativa.") : TEXT("Bagas em crescimento."));
    }
    else if (Current == Block::Air && Supply > 0)
    {
        WriteBlock(Crop, Seedling);
        --Supply;
        BerryPlots.Add(Key, bRoot ? estratos::RootGrowthSeconds :
            (bCereal ? estratos::CerealGrowthSeconds : estratos::BerryGrowthSeconds));
        RefreshCell(Crop);
        ESTRATOS_DEBUG(TEXT("event=crop_plant position=%s crop=%d"), *Key.ToString(), static_cast<int32>(Seedling));
    }
}

void AIslandGameMode::UpdateSaplings(const AIslandCharacter& Character, float DeltaSeconds)
{
    const FBox PlayerBounds = Character.GetCapsuleComponent()->Bounds.GetBox();
    for (auto It = PlantedSaplings.CreateIterator(); It; ++It)
    {
        const auto Root = It.Key();
        const Cell Position{Root.X, Root.Y, Root.Z};
        if (!IsChunkVisible(ChunkOrigin(Position))) { continue; }
        const auto Soil = Voxels.Get({Position.x, Position.y, Position.z - 1});
        if (Soil != Block::Grass && Soil != Block::Shale)
        {
            ++SaplingCount;
            It.RemoveCurrent();
            continue;
        }
        It.Value() = FMath::Max(0.f, It.Value() - DeltaSeconds);
        if (It.Value() > 0) { continue; }

        bool bCanGrow = true;
        estratos::VisitPlantedTree(Position, [&](Cell Target, Block)
        {
            const FVector Min = ToVector(Target) * CellSize;
            bCanGrow &= Voxels.Get(Target) == Block::Air &&
                !FBox(Min, Min + FVector(CellSize)).Intersect(PlayerBounds);
        });
        if (!bCanGrow) { continue; }
        TSet<FIntVector> ChangedChunks;
        estratos::VisitPlantedTree(Position, [&](Cell Target, Block Material)
        {
            if (WriteBlock(Target, Material))
            {
                ChangedChunks.Add(ChunkOrigin(Target));
                constexpr Cell Neighbors[] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
                for (const Cell Offset : Neighbors)
                {
                    ChangedChunks.Add(ChunkOrigin({Target.x+Offset.x, Target.y+Offset.y, Target.z+Offset.z}));
                }
            }
        });
        for (const FIntVector Chunk : ChangedChunks) { RebuildChunk(Chunk); }
        ESTRATOS_DEBUG(TEXT("event=sapling_grow position=%s"), *Root.ToString());
        It.RemoveCurrent();
    }
}

float AIslandGameMode::MiningProgress() const
{
    if (MiningBlock == Block::Air) { return 0.f; }
    const double Duration = estratos::MiningSeconds(MiningBlock, EffectiveTool());
    return Duration > 0.0 ? static_cast<float>(FMath::Clamp(MiningElapsed / Duration, 0.0, 1.0)) : 0.f;
}

float AIslandGameMode::PlacementAnimation() const
{
    const double Age = GetWorld()->GetTimeSeconds() - LastPlacementTime;
    return static_cast<float>(FMath::Clamp(1.0 - Age / .22, 0.0, 1.0));
}

bool AIslandGameMode::ContinueMining(Cell Position, Block Material, float DeltaSeconds)
{
    if (Material == Block::Air) { MiningBlock = Block::Air; return false; }
    const auto Tool = EffectiveTool();
    if (!estratos::CanMine(Material, Tool))
    {
        MiningBlock = Block::Air;
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(7, .12f, FColor::Yellow, TEXT("Use uma picareta para extrair o minerio."));
        }
        return false;
    }
    const FIntVector Target(Position.x, Position.y, Position.z);
    if (MiningBlock != Material || MiningTarget != Target)
    {
        MiningBlock = Material;
        MiningTarget = Target;
        MiningElapsed = 0.f;
        ESTRATOS_DEBUG(TEXT("event=mining_start target=%s tool=%d seconds=%.2f"),
            *Target.ToString(), static_cast<int32>(Tool), estratos::MiningSeconds(Material, Tool));
    }
    MiningElapsed += DeltaSeconds;
    const double Required = estratos::MiningSeconds(Material, Tool);
    if (MiningElapsed < Required)
    {
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(7, .12f, FColor::White,
                FString::Printf(TEXT("Extraindo: %d%%"), FMath::FloorToInt32(100.0 * MiningElapsed / Required)));
        }
        return false;
    }
    MiningBlock = Block::Air;
    return true;
}

void AIslandGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateMiningFragments(DeltaSeconds);
    if (!bAuditFrontier) { UpdateAmbientMusic(GetWorld()->GetTimeSeconds()); }
    LunarNight = estratos::AdvanceLunarNight(LunarNight, DayPhase - .25, DeltaSeconds);
    DayPhase = estratos::AdvanceDayPhase(DayPhase, DeltaSeconds);
    if (!bAuditFrontier)
    {
        const double Elapsed = GetWorld()->GetTimeSeconds();
        Weather = estratos::EvaluateWeather(Elapsed, static_cast<uint32>(Seed));
        UpdateThunder(Elapsed);
    }
    LightingUpdateElapsed += DeltaSeconds;
    const bool bUpdateLighting = LightingUpdateElapsed >= .2f;
    if (bUpdateLighting)
    {
        LightingUpdateElapsed = 0.f;
        UpdateDayLighting();
        UpdateRainShelter();
    }
    auto* Player = GetWorld()->GetFirstPlayerController();
    auto* Character = Player ? Cast<AIslandCharacter>(Player->GetPawn()) : nullptr;
    if (!Character)
    {
        if (bAuditFrontier) { TickFrontierAudit(nullptr, DeltaSeconds); }
        return;
    }
    if (Character->GetVitals().IsDead()) { return; }
    const FVector PlayerLocation = Character->GetActorLocation();
    const double FeetOffset = Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 5.0;
    const Cell Feet = CellAt(PlayerLocation - FVector(0, 0, FeetOffset));
    const double Current = estratos::RiverCurrentStrength(Voxels, Feet, static_cast<uint32>(Seed), TerrainRevision);
    if (Current > 0.0 && DeltaSeconds > 0.f)
    {
        constexpr double CurrentSpeed = 85.0; // Unreal units per second, east along the channel.
        Character->AddActorWorldOffset(FVector(CurrentSpeed * Current * DeltaSeconds, 0, 0), true);
    }
    UpdateClouds(Character->GetActorLocation());
    UpdateSwampFog(Character->GetActorLocation().X);
    const FIntVector PlayerChunk = ChunkOrigin(CellAt(Character->GetActorLocation()));
    if (PlayerChunk != ViewOrigin)
    {
        ESTRATOS_DEBUG(TEXT("event=player_chunk from=%s to=%s position=%s"),
            *ViewOrigin.ToString(), *PlayerChunk.ToString(), *Character->GetActorLocation().ToString());
        UpdateVisibleChunks(PlayerChunk);
    }
    if (bLogDebugEvents && bUpdateLighting)
    {
        const Cell LightCell = CellAt(Character->GetActorLocation());
        const int Level = estratos::SampleVoxelLight(Voxels, LightCell);
        if (Level != LastDebugVoxelLight)
        {
            LastDebugVoxelLight = Level;
            ESTRATOS_DEBUG(TEXT("event=voxel_light level=%d x=%d y=%d z=%d"),
                Level, LightCell.x, LightCell.y, LightCell.z);
        }
    }
    PlayerMapColumn = FIntPoint(PlayerChunk.X, PlayerChunk.Y);
    // Flying or falling through an empty column does not reveal unexplored land.
    if (Character->GetCharacterMovement()->IsMovingOnGround() && !ExploredColumns.Contains(PlayerMapColumn))
    {
        ExploredColumns.Add(PlayerMapColumn);
        ESTRATOS_DEBUG(TEXT("event=map_discover x=%d y=%d total=%d"),
            PlayerMapColumn.X, PlayerMapColumn.Y, ExploredColumns.Num());
    }
    if (Player->WasInputKeyJustPressed(EKeys::M))
    {
        bMapOpen = !bMapOpen;
        if (bMapOpen) { bInventoryOpen = false; }
        ESTRATOS_DEBUG(TEXT("event=map_toggle open=%d visited=%d"), bMapOpen, ExploredColumns.Num());
    }
    if (HasCaveWaypoint() && Player->WasInputKeyJustPressed(EKeys::N))
    {
        switch (Waypoint)
        {
            case ExplorationWaypoint::Post: Waypoint = ExplorationWaypoint::Cave; break;
            case ExplorationWaypoint::Cave:
                Waypoint = HasCampWaypoint() ? ExplorationWaypoint::Camp : ExplorationWaypoint::Post;
                break;
            case ExplorationWaypoint::Camp:
                Waypoint = HasGalleryWaypoint() ? ExplorationWaypoint::Gallery : ExplorationWaypoint::Post;
                break;
            case ExplorationWaypoint::Gallery: Waypoint = ExplorationWaypoint::Post; break;
        }
        ESTRATOS_DEBUG(TEXT("event=waypoint target=%s"), Waypoint == ExplorationWaypoint::Camp ? TEXT("camp") :
            Waypoint == ExplorationWaypoint::Gallery ? TEXT("gallery") :
            Waypoint == ExplorationWaypoint::Cave ? TEXT("cave") : TEXT("post"));
    }
    UpdateFrontierPrefetch();
    LoadNextPendingChunk();
    if (bAuditFrontier)
    {
        TickFrontierAudit(Character, DeltaSeconds);
        return;
    }

    UpdateInventoryControls(*Player);
    UpdateCircuit(Feet, DeltaSeconds);
    UpdateFootsteps(*Character, DeltaSeconds);
    UpdateCampTrade(*Player, Character->GetActorLocation());
    if (Player->WasInputKeyJustPressed(EKeys::F))
    {
        const bool bEatGrain = Player->IsInputKeyDown(EKeys::LeftShift) || Player->IsInputKeyDown(EKeys::RightShift);
        int32& Supply = bEatGrain ? GrainCount : BerryCount;
        if (Supply > 0 && Character->EatFood(bEatGrain))
        {
            --Supply;
            ESTRATOS_DEBUG(TEXT("event=eat grain=%d remaining=%d"), bEatGrain, Supply);
        }
    }
    if (Player->WasInputKeyJustPressed(EKeys::V) && RootCount > 0 && Character->EatRoot())
    {
        --RootCount;
        ESTRATOS_DEBUG(TEXT("event=eat_root remaining=%d"), RootCount);
    }
    UpdateSaplings(*Character, DeltaSeconds);
    UpdateFarmPlots(DeltaSeconds);
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(1, .2f, FColor::Cyan,
            FString::Printf(TEXT("1 Rocha: %d | 2 Cristal: %d | 3 Madeira: %d | Mudas: %d | Selecao: %s | %s | I Inventario"),
                ShaleCount, CrystalCount, WoodCount, SaplingCount, MaterialLabel(SelectedBlock), ToolLabel(EquippedTool)));
    }
    if (!bHasRepeater && !bSignalRestored && ShaleCount >= 2 && CrystalCount >= 2 &&
        Player->WasInputKeyJustPressed(EKeys::C))
    {
        ShaleCount -= 2;
        CrystalCount -= 2;
        bHasRepeater = true;
        ESTRATOS_DEBUG(TEXT("event=craft item=repeater shale=%d crystals=%d"), ShaleCount, CrystalCount);
    }
    if (bHasRepeater && FVector::Dist(Character->GetActorLocation(), BeaconPosition) < 225.f &&
        Player->WasInputKeyJustPressed(EKeys::E))
    {
        bHasRepeater = false;
        bSignalRestored = true;
        ESTRATOS_DEBUG(TEXT("event=beacon_restored"));
        UpdateBeacon();
    }
    if (GEngine)
    {
        const TCHAR* Goal = bSignalRestored ? TEXT("Sinal restabelecido! K: salvar.") :
            bHasRepeater ? TEXT("Construa uma ponte e use E junto ao posto. K: salvar.") :
            TEXT("C: fabricar repetidor (2 cristais + 2 rochas). K: salvar.");
        GEngine->AddOnScreenDebugMessage(2, .2f, bSignalRestored ? FColor::Green : FColor::White, Goal);
    }
    if (Player->WasInputKeyJustPressed(EKeys::K)) { SaveProgress(Character->GetActorLocation()); }
    if (bMapOpen || bInventoryOpen) { MiningBlock = Block::Air; return; }
    const bool bRemove = Player->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool bPlace = Player->WasInputKeyJustPressed(EKeys::RightMouseButton);
    const bool bPlant = Player->WasInputKeyJustPressed(EKeys::G);
    if (!bRemove) { MiningBlock = Block::Air; }
    const bool bTill = Player->WasInputKeyJustPressed(EKeys::T);
    const bool bRoot = Player->WasInputKeyJustPressed(EKeys::Z);
    const bool bCereal = Player->WasInputKeyJustPressed(EKeys::X);
    const bool bCompost = Player->WasInputKeyJustPressed(EKeys::Q);
    const bool bCrop = bRoot || bCereal || bCompost || Player->WasInputKeyJustPressed(EKeys::Y);
    const bool bOpen = Player->WasInputKeyJustPressed(EKeys::E);
    if (!bRemove && !bPlace && !bPlant && !bTill && !bCrop && !bOpen) { return; }

    FVector Eye;
    FRotator View;
    Player->GetPlayerViewPoint(Eye, View);
    FHitResult Hit;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Character);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + View.Vector() * 600.f, ECC_Visibility, Query))
    {
        MiningBlock = Block::Air;
        if (bPlace || bPlant || Player->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        {
            ESTRATOS_DEBUG(TEXT("event=voxel_action action=%s result=no_target"),
                bRemove ? TEXT("remove") : bPlant ? TEXT("plant") : TEXT("place"));
        }
        return;
    }
    if (bOpen)
    {
        const Cell Cache = CellAt(Hit.ImpactPoint - Hit.ImpactNormal);
        if (UseCircuit(Cache)) { return; }
        constexpr int LootCrystals = 2;
        constexpr int LootBerries = 4;
        if (Voxels.Get(Cache) == Block::SupplyCache &&
            CrystalCount <= TNumericLimits<int32>::Max() - LootCrystals &&
            BerryCount <= TNumericLimits<int32>::Max() - LootBerries &&
            WriteBlock(Cache, Block::Air))
        {
            CrystalCount += LootCrystals;
            BerryCount += LootBerries;
            RefreshCell(Cache);
            ESTRATOS_DEBUG(TEXT("event=gallery_cache_open crystals=%d berries=%d"), CrystalCount, BerryCount);
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(8, 3.f, FColor::Green, TEXT("Suprimentos: 2 cristais e 4 bagas."));
            }
        }
        return;
    }
    const Cell Position = CellAt(Hit.ImpactPoint + Hit.ImpactNormal * ((bRemove || bTill || bCrop) ? -1.f : 1.f));
    if (bCrop)
    {
        if (Hit.ImpactNormal.Z > .5) { UseFarmPlot(Position, bRoot ? Block::RootSeedling :
                (bCereal ? Block::CerealSeedling : Block::BerrySeedling), bCompost); }
        return;
    }
    if (bTill)
    {
        const Cell Above{Position.x, Position.y, Position.z + 1};
        if (Hit.ImpactNormal.Z > .5 && estratos::CanTill(Voxels.Get(Position), Voxels.Get(Above), EffectiveTool()))
        {
            if (estratos::IsMeadowPlant(Voxels.Get(Above))) { WriteBlock(Above, Block::Air); }
            if (Voxels.Get(Position) == Block::Grass && GrainCount < TNumericLimits<int32>::Max())
            {
                ++GrainCount;
                if (GEngine) { GEngine->AddOnScreenDebugMessage(8, 2.f, FColor::Green, TEXT("Grao coletado. X planta no canteiro.")); }
            }
            if (Voxels.Get(Position) == Block::Peat && RootCount < TNumericLimits<int32>::Max())
            {
                ++RootCount;
                if (GEngine) { GEngine->AddOnScreenDebugMessage(8, 2.f, FColor::Green, TEXT("Raiz coletada. Z planta no canteiro.")); }
            }
            WriteBlock(Position, Block::TilledSoil);
            WearTool();
            RefreshColumn(Above, Position.z);
        }
        return;
    }
    if (bRemove)
    {
        const Block Removed = Voxels.Get(Position);
        if (Removed == Block::SupplyCache)
        {
            MiningBlock = Block::Air;
            if (GEngine) { GEngine->AddOnScreenDebugMessage(7, .2f, FColor::Yellow, TEXT("E abre o bau de suprimentos.")); }
            return;
        }
        // Keep the respawn surface available after terrain edits.
        if (Position.x == 0 && Position.y == 0 && Position.z == 1) { return; }
        if (!ContinueMining(Position, Removed, DeltaSeconds)) { return; }
        if (WriteBlock(Position, Block::Air))
        {
            const auto Profile = estratos::MiningImpactFor(Removed);
            if (IsValid(MiningAudio.Get())) { MiningAudio->Stop(); }
            MiningAudio = PlayVoxelImpact(Hit.ImpactPoint, Profile, 1.4f);
            SpawnMiningFragments(Hit.ImpactPoint, Hit.ImpactNormal, Removed);
            MiningStopTime = GetWorld()->GetTimeSeconds() + Profile.duration + .05;
            if (EffectiveTool() != estratos::Tool::Hand) { WearTool(); }
            if (Removed == Block::Leaves &&
                estratos::SampleTerrain(Position.x, Position.y, static_cast<uint32>(Seed) ^
                    static_cast<uint32>(Position.z) * 0x9e3779b9u) % 4u == 0 &&
                BerryCount < TNumericLimits<int32>::Max())
            {
                ++BerryCount;
                ESTRATOS_DEBUG(TEXT("event=berry_collect balance=%d"), BerryCount);
            }
            using estratos::Resource;
            const auto Drop = estratos::BlockDrop(Removed, Position, static_cast<uint32>(Seed));
            switch (Drop)
            {
                case Resource::Rock: ++ShaleCount; break;
                case Resource::Amber: if (AmberCount < TNumericLimits<int32>::Max()) { ++AmberCount; } break;
                case Resource::Crystal: ++CrystalCount; break;
                case Resource::Wood: ++WoodCount; break;
                case Resource::Sapling: ++SaplingCount; break;
                case Resource::Workbench: ++WorkbenchCount; break;
                case Resource::Planks: ++PlankCount; break;
                case Resource::None: break;
            }
            ESTRATOS_DEBUG(TEXT("event=block_drop x=%d y=%d z=%d resource=%d wood=%d saplings=%d"),
                Position.x, Position.y, Position.z, static_cast<int32>(Drop), WoodCount, SaplingCount);
            int BottomZ = Position.z;
            estratos::VisitWaterDrop(Voxels, Position, [this, &BottomZ](Cell WetCell)
            {
                WriteBlock(WetCell, Block::Water);
                BottomZ = WetCell.z;
            });
            Cell Low{Position.x, Position.y, BottomZ};
            Cell High = Position;
            if (estratos::IsTrunk(Removed) || estratos::IsFoliage(Removed))
            {
                const auto Leaves = estratos::UnsupportedLeavesAfterCut(Voxels, Position);
                int32 Bursts = 0;
                for (const Cell Leaf : Leaves)
                {
                    const Block LeafMaterial = Voxels.Get(Leaf);
                    if (!WriteBlock(Leaf, Block::Air)) { continue; }
                    if (Bursts++ < 4)
                    {
                        SpawnMiningFragments((ToVector(Leaf) + FVector(.5)) * CellSize, FVector::DownVector, LeafMaterial);
                    }
                    Low = {FMath::Min(Low.x, Leaf.x), FMath::Min(Low.y, Leaf.y), FMath::Min(Low.z, Leaf.z)};
                    High = {FMath::Max(High.x, Leaf.x), FMath::Max(High.y, Leaf.y), FMath::Max(High.z, Leaf.z)};
                }
            }
            RefreshRegion(Position, Low, High);
        }
        return;
    }

    if (bPlant)
    {
        const bool bPlanted = Hit.ImpactNormal.Z > .5 && TryPlantSapling(Position);
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(8, 2.f, bPlanted ? FColor::Green : FColor::Yellow,
                bPlanted ? TEXT("Muda plantada. Cresce em 12 s com espaco livre.") :
                TEXT("Para plantar, use uma muda sobre rocha ou grama desocupada."));
        }
        return;
    }
    const FVector Min = ToVector(Position) * CellSize;
    const FBox NewBlock(Min, Min + FVector(CellSize));
    int32& Supply = SelectedBlock == Block::Workbench ? WorkbenchCount :
        SelectedBlock == Block::Crystal ? CrystalCount :
        (SelectedBlock == Block::Bark ? WoodCount : (SelectedBlock == Block::Planks ? PlankCount : ShaleCount));
    const bool bOccupied = estratos::DefinitionFor(Voxels.Get(Position)).solid;
    const bool bOverlapsPlayer = NewBlock.Intersect(Character->GetCapsuleComponent()->Bounds.GetBox());
    if (Supply > 0 && !bOccupied && !bOverlapsPlayer && WriteBlock(Position, SelectedBlock))
    {
        LastPlacementTime = GetWorld()->GetTimeSeconds();
        --Supply;
        RefreshCell(Position);
    }
    else
    {
        ESTRATOS_DEBUG(TEXT("event=voxel_action action=place result=%s x=%d y=%d z=%d"),
            Supply <= 0 ? TEXT("no_material") : bOccupied ? TEXT("occupied") : TEXT("player_overlap"),
            Position.x, Position.y, Position.z);
    }
}

#undef ESTRATOS_DEBUG
