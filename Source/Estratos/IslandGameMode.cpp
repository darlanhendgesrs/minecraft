#include "IslandGameMode.h"
#include "IslandCharacter.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "voxel_faces.h"
#include "island_terrain.h"

namespace
{
constexpr float CellSize = 100.f;
using estratos::Cell;
using estratos::Block;

FVector ToVector(Cell CellPosition)
{
    return FVector(CellPosition.x, CellPosition.y, CellPosition.z);
}

struct FMeshSection
{
    TArray<FVector> Vertices;
    TArray<FVector> Normals;
    TArray<int32> Triangles;

    void AddFace(Cell Position, Cell Direction)
    {
        const FVector Normal = ToVector(Direction);
        const FVector Reference = Direction.z == 0 ? FVector::UpVector : FVector::ForwardVector;
        const FVector U = FVector::CrossProduct(Reference, Normal);
        const FVector V = FVector::CrossProduct(Normal, U);
        const FVector Center = (ToVector(Position) + FVector(.5) + Normal * .5) * CellSize;
        const int32 First = Vertices.Num();
        for (const FVector& Offset : {-U-V, U-V, U+V, -U+V})
        {
            Vertices.Add(Center + Offset * (CellSize * .5));
            Normals.Add(Normal);
        }
        Triangles.Append({First, First+2, First+1, First, First+3, First+2});
    }
};

AActor* SpawnChunk(UWorld& World, const estratos::VoxelWorld& Voxels, Cell Origin)
{
    FMeshSection Sections[2];
    estratos::VisitExposedChunkFaces(Voxels, Origin, [&Sections](Cell Position, Cell Normal, Block Material)
    {
        const int32 Section = Material == Block::Crystal ? 1 : 0;
        Sections[Section].AddFace({Position.x-Origin.x, Position.y-Origin.y, Position.z-Origin.z}, Normal);
    });
    if (Sections[0].Vertices.IsEmpty() && Sections[1].Vertices.IsEmpty())
    {
        return nullptr;
    }

    AActor* Chunk = World.SpawnActor<AActor>();
    auto* Mesh = NewObject<UProceduralMeshComponent>(Chunk);
    Chunk->AddInstanceComponent(Mesh);
    Chunk->SetRootComponent(Mesh);
    Mesh->RegisterComponent();
    Chunk->SetActorLocation(ToVector(Origin) * CellSize);
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    Mesh->bUseComplexAsSimpleCollision = true;

    auto* BaseMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    const FLinearColor Colors[] = {FLinearColor(.28f, .52f, .34f), FLinearColor(.16f, .75f, .95f)};
    for (int32 Index = 0; Index < 2; ++Index)
    {
        const FMeshSection& Section = Sections[Index];
        if (Section.Vertices.IsEmpty()) { continue; }
        Mesh->CreateMeshSection_LinearColor(Index, Section.Vertices, Section.Triangles,
            Section.Normals, TArray<FVector2D>(), TArray<FLinearColor>(),
            TArray<FProcMeshTangent>(), true);
        if (BaseMaterial)
        {
            auto* Tint = UMaterialInstanceDynamic::Create(BaseMaterial, Mesh);
            Tint->SetVectorParameterValue(TEXT("Color"), Colors[Index]);
            Mesh->SetMaterial(Index, Tint);
        }
    }
    return Chunk;
}

Cell CellAt(const FVector& Position)
{
    return {FMath::FloorToInt(Position.X / CellSize), FMath::FloorToInt(Position.Y / CellSize),
            FMath::FloorToInt(Position.Z / CellSize)};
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
}

void AIslandGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld& World = *GetWorld();
    if (!FParse::Value(FCommandLine::Get(), TEXT("EstratosSeed="), Seed))
    {
        Seed = 1729;
    }
    estratos::GenerateIsland(Voxels, static_cast<uint32>(Seed));
    UpdateVisibleChunks(FIntVector::ZeroValue);

    auto* Sun = World.SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-50, -30, 0));
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->GetLightComponent()->SetIntensity(3.f);
    auto* Fill = World.SpawnActor<APointLight>(FVector(-1000, -900, 850), FRotator::ZeroRotator);
    auto* FillComponent = CastChecked<UPointLightComponent>(Fill->GetLightComponent());
    FillComponent->SetMobility(EComponentMobility::Movable);
    FillComponent->SetAttenuationRadius(4000.f);
    FillComponent->SetIntensity(14000.f);
    FillComponent->SetCastShadows(false);

    if (auto* Player = World.GetFirstPlayerController())
    {
        if (!Player->GetPawn())
        {
            RestartPlayerAtTransform(Player, FTransform(FVector(50, 50, 320)));
        }
        if (auto* Pawn = Player->GetPawn())
        {
            Pawn->SetActorLocation(FVector(50, 50, 320), false, nullptr, ETeleportType::ResetPhysics);
        }
    }
}

void AIslandGameMode::RebuildChunk(FIntVector Origin)
{
    if (TObjectPtr<AActor> Existing; ChunkActors.RemoveAndCopyValue(Origin, Existing))
    {
        Existing->SetActorEnableCollision(false);
        Existing->Destroy();
    }
    if (!IsChunkVisible(Origin)) { return; }
    if (AActor* Chunk = SpawnChunk(*GetWorld(), Voxels, {Origin.X, Origin.Y, Origin.Z}))
    {
        ChunkActors.Add(Origin, Chunk);
    }
}

bool AIslandGameMode::IsChunkVisible(FIntVector Origin) const
{
    constexpr int Radius = 2 * estratos::VoxelWorld::ChunkSize;
    return FMath::Abs(Origin.X - ViewOrigin.X) <= Radius &&
        FMath::Abs(Origin.Y - ViewOrigin.Y) <= Radius &&
        FMath::Abs(Origin.Z - ViewOrigin.Z) <= Radius;
}

void AIslandGameMode::UpdateVisibleChunks(FIntVector Origin)
{
    ViewOrigin = Origin;
    for (auto It = ChunkActors.CreateIterator(); It; ++It)
    {
        if (!IsChunkVisible(It.Key()))
        {
            It.Value()->SetActorEnableCollision(false);
            It.Value()->Destroy();
            It.RemoveCurrent();
        }
    }
    Voxels.VisitChunkOrigins([this](Cell Chunk)
    {
        const FIntVector Key(Chunk.x, Chunk.y, Chunk.z);
        if (IsChunkVisible(Key) && !ChunkActors.Contains(Key)) { RebuildChunk(Key); }
    });
}

void AIslandGameMode::RefreshCell(Cell Position)
{
    const FIntVector Origin = ChunkOrigin(Position);
    RebuildChunk(Origin);
    for (const Cell Direction : {Cell{1,0,0}, Cell{-1,0,0}, Cell{0,1,0}, Cell{0,-1,0}, Cell{0,0,1}, Cell{0,0,-1}})
    {
        const FIntVector Neighbor = ChunkOrigin({Position.x+Direction.x, Position.y+Direction.y, Position.z+Direction.z});
        if (Neighbor != Origin) { RebuildChunk(Neighbor); }
    }
}

void AIslandGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = GetWorld()->GetFirstPlayerController();
    auto* Character = Player ? Cast<AIslandCharacter>(Player->GetPawn()) : nullptr;
    if (!Character) { return; }
    const FIntVector PlayerChunk = ChunkOrigin(CellAt(Character->GetActorLocation()));
    if (PlayerChunk != ViewOrigin) { UpdateVisibleChunks(PlayerChunk); }

    if (Player->WasInputKeyJustPressed(EKeys::One)) { SelectedBlock = Block::Shale; }
    if (Player->WasInputKeyJustPressed(EKeys::Two)) { SelectedBlock = Block::Crystal; }
    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(1, .2f, FColor::Cyan,
            FString::Printf(TEXT("1 Rocha: %d | 2 Cristal: %d | Selecionado: %s"),
                ShaleCount, CrystalCount, SelectedBlock == Block::Shale ? TEXT("Rocha") : TEXT("Cristal")));
    }
    const bool bRemove = Player->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    const bool bPlace = Player->WasInputKeyJustPressed(EKeys::RightMouseButton);
    if (!bRemove && !bPlace) { return; }

    FVector Eye;
    FRotator View;
    Player->GetPlayerViewPoint(Eye, View);
    FHitResult Hit;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(Character);
    if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Eye + View.Vector() * 600.f, ECC_Visibility, Query))
    {
        return;
    }
    const Cell Position = CellAt(Hit.ImpactPoint + Hit.ImpactNormal * (bRemove ? -1.f : 1.f));
    if (bRemove)
    {
        const Block Removed = Voxels.Get(Position);
        if (Voxels.Set(Position, Block::Air))
        {
            ++(Removed == Block::Crystal ? CrystalCount : ShaleCount);
            RefreshCell(Position);
        }
        return;
    }

    const FVector Min = ToVector(Position) * CellSize;
    const FBox NewBlock(Min, Min + FVector(CellSize));
    int32& Supply = SelectedBlock == Block::Crystal ? CrystalCount : ShaleCount;
    if (Supply > 0 && Voxels.Get(Position) == Block::Air && !NewBlock.Intersect(Character->GetCapsuleComponent()->Bounds.GetBox()))
    {
        Voxels.Set(Position, SelectedBlock);
        --Supply;
        RefreshCell(Position);
    }
}
