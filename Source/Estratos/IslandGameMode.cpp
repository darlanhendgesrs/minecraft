#include "IslandGameMode.h"
#include "IslandCharacter.h"

#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "voxel_faces.h"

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

void SpawnChunk(UWorld& World, const estratos::VoxelWorld& Voxels, Cell Origin)
{
    FMeshSection Sections[2];
    estratos::VisitExposedChunkFaces(Voxels, Origin, [&Sections](Cell Position, Cell Normal, Block Material)
    {
        const int32 Section = Material == Block::Crystal ? 1 : 0;
        Sections[Section].AddFace({Position.x-Origin.x, Position.y-Origin.y, Position.z-Origin.z}, Normal);
    });
    if (Sections[0].Vertices.IsEmpty() && Sections[1].Vertices.IsEmpty())
    {
        return;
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
}
}

AIslandGameMode::AIslandGameMode()
{
    DefaultPawnClass = AIslandCharacter::StaticClass();
}

void AIslandGameMode::StartPlay()
{
    Super::StartPlay();
    UWorld& World = *GetWorld();
    estratos::VoxelWorld Voxels;
    for (int X = -10; X <= 10; ++X)
    {
        for (int Y = -8; Y <= 8; ++Y)
        {
            const int Shape = X*X + 2*Y*Y;
            if (Shape > 115) { continue; }
            const int Top = Shape < 35 ? 1 : 0;
            const int Bottom = -1 - (115 - Shape) / 30;
            for (int Z = Bottom; Z <= Top; ++Z)
            {
                const bool Crystal = Z == Top && (X*X + 3*Y*Y) % 17 == 0;
                Voxels.Set({X,Y,Z}, Crystal ? Block::Crystal : Block::Shale);
            }
        }
    }
    for (const int X : {-16, 0})
    {
        for (const int Y : {-16, 0})
        {
            for (const int Z : {-16, 0})
            {
                SpawnChunk(World, Voxels, {X,Y,Z});
            }
        }
    }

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
