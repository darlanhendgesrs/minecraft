#include "IslandHUD.h"

#include "IslandGameMode.h"
#include "IslandCharacter.h"
#include "Engine/Canvas.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

#include <cmath>

namespace
{
constexpr double BlockSize = 100.0;
const FIntPoint PostBlock(19, 0);
const FIntPoint CaveBlock(89, 4);
const FIntPoint GalleryBlock(116, 4);

const TCHAR* CompassHeading(double Yaw)
{
    // +X is east and +Y is south, matching the map.
    const TCHAR* Headings[] = {TEXT("Leste"), TEXT("Sudeste"), TEXT("Sul"), TEXT("Sudoeste"),
        TEXT("Oeste"), TEXT("Noroeste"), TEXT("Norte"), TEXT("Nordeste")};
    const int32 Octant = FMath::FloorToInt32((FRotator::ClampAxis(Yaw) + 22.5) / 45.0) % 8;
    return Headings[Octant];
}
}

void AIslandHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) { return; }

    const auto* Game = GetWorld()->GetAuthGameMode<AIslandGameMode>();
    if (Game)
    {
        DrawNightSky(*Game);
        const float Flash = static_cast<float>(Game->GetLightningFlash());
        if (Flash > 0.f)
        {
            DrawRect(FLinearColor(.83f, .90f, 1.f, Flash), 0.f, 0.f, Canvas->ClipX, Canvas->ClipY);
        }
    }
    if (Game && Game->IsExplorationMapOpen())
    {
        DrawExplorationMap(*Game);
        return;
    }

    if (Game && Game->IsInventoryOpen())
    {
        const float Left = Canvas->ClipX * .08f;
        const float Top = Canvas->ClipY * .12f;
        DrawRect(FLinearColor(.025f, .05f, .075f, .96f), Left, Top, Canvas->ClipX * .84f, 510.f);
        DrawText(TEXT("Inventario e receitas | I Fechar"), FLinearColor::White, Left + 16.f, Top + 12.f);
        float Y = Top + 42.f;
        for (const FString& Row : Game->DescribeInventory())
        {
            DrawText(Row, FLinearColor(.80f, .90f, .98f), Left + 16.f, Y);
            Y += 26.f;
        }
        return;
    }

    const float X = Canvas->ClipX * .5f;
    const float Y = Canvas->ClipY * .5f;
    const float Progress = Game ? Game->MiningProgress() : 0.f;
    const float Placement = Game ? Game->PlacementAnimation() : 0.f;
    const float Reach = 5.f + 5.f * Placement;
    const FLinearColor Aim = FMath::Lerp(FLinearColor::White, FLinearColor(.61f, 1.f, .77f), Placement);
    DrawLine(X - Reach, Y, X + Reach, Y, Aim, 1.f);
    DrawLine(X, Y - Reach, X, Y + Reach, Aim, 1.f);
    if (Game)
    {
        DrawPrecipitation(*Game);
        if (Progress > 0.f)
        {
            constexpr float Width = 48.f;
            const FLinearColor Amber(1.f, .71f, .29f);
            DrawRect(FLinearColor(.08f, .10f, .14f, .9f), X - Width * .5f, Y + 18.f, Width, 4.f);
            DrawRect(Amber, X - Width * .5f, Y + 18.f, Width * Progress, 4.f);
            const float Stroke = FMath::Sin(Progress * 3.14159265f);
            const float GripX = Canvas->ClipX * .81f;
            const float GripY = Canvas->ClipY * .91f;
            const float TipX = GripX - Canvas->ClipX * (.035f + .065f * Stroke);
            const float TipY = GripY - Canvas->ClipY * (.12f + .08f * Stroke);
            DrawLine(GripX, GripY, TipX, TipY, FLinearColor(.39f, .24f, .13f), 5.f);
            DrawLine(TipX - 12.f, TipY + 3.f, TipX + 9.f, TipY - 5.f, Amber, 4.f);
        }
        const auto* Player = GetOwningPlayerController();
        const auto* Character = Player ? Cast<AIslandCharacter>(Player->GetPawn()) : nullptr;
        if (Character)
        {
            const auto& Vitals = Character->GetVitals();
            const FString Status = Vitals.IsDead() ? FString(TEXT("Renascendo...")) :
                FString::Printf(TEXT("Vida %d  |  Ar %.0f s  |  Alimento %.0f  |  Energia %.0f%s"),
                    FMath::CeilToInt32(Vitals.health), Vitals.air, Vitals.food, Vitals.energy,
                    Vitals.IsChilled() ? TEXT("  |  Frio") : TEXT(""));
            DrawText(Status, FLinearColor::White, 20.f, Canvas->ClipY - 118.f);
        }
        DrawNavigation(*Game);
    }
}

void AIslandHUD::DrawPrecipitation(const AIslandGameMode& Game)
{
    const double Intensity = Game.GetVisiblePrecipitation();
    const bool bSnow = Game.IsSnowing();
    if (Intensity <= 0.01) { return; }

    const double Storm = Game.GetStormStrength();
    const double Time = GetWorld()->GetTimeSeconds();
    const int32 Count = FMath::CeilToInt32(80.0 * Intensity);
    const float Length = static_cast<float>(Canvas->ClipY * (.014 + .018 * Storm));
    const FLinearColor Color = bSnow
        ? FLinearColor(.88f, .94f, 1.f, static_cast<float>(Intensity * .85))
        : FLinearColor(.55f, .72f, .88f, static_cast<float>(Intensity * .45));
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const auto Sample = estratos::SampleTerrain(Index, 0, 31991u);
        const double Horizontal = (Sample & 0xffffu) / 65536.0 + Time * (bSnow ? .045 : .15);
        const double Vertical = (Sample >> 16) / 65536.0 + Time * (bSnow ? .24 + (Index % 3) * .06 : 1.65);
        const float X = static_cast<float>((Horizontal - std::floor(Horizontal)) * Canvas->ClipX);
        const float Y = static_cast<float>((Vertical - std::floor(Vertical)) * Canvas->ClipY);
        if (bSnow)
        {
            const float Size = 2.f + static_cast<float>(Index % 3);
            DrawRect(Color, X, Y, Size, Size);
            continue;
        }
        DrawLine(X, Y, X + Length * (.14 + .28 * Storm), Y + Length, Color, 1.f);
    }
}

void AIslandHUD::DrawNightSky(const AIslandGameMode& Game)
{
    const auto Sky = Game.GetNightSky();
    const auto* Player = GetOwningPlayerController();
    if (!Player || Sky.visibility <= 0.0) { return; }

    FVector Eye;
    FRotator View;
    Player->GetPlayerViewPoint(Eye, View);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(EstratosSkyOcclusion), true, Player->GetPawn());
    const auto ProjectVisible = [&](double Elevation, double Yaw, FVector2D& Screen)
    {
        const FVector Point = Eye + FRotator(Elevation, Yaw, 0).Vector() * 150000.;
        return UGameplayStatics::ProjectWorldToScreen(Player, Point, Screen, true) &&
            Screen.X >= 0 && Screen.X <= Canvas->ClipX && Screen.Y >= 0 && Screen.Y <= Canvas->ClipY &&
            !GetWorld()->LineTraceTestByChannel(Eye, Point, ECC_Visibility, Query);
    };

    for (uint32 Index = 0; Index < 48; ++Index)
    {
        const auto Sample = estratos::SampleTerrain(static_cast<int>(Index), 0, 40871u);
        FVector2D Screen;
        if (ProjectVisible(8. + (Sample % 6500u) * .01, (Sample >> 16) * (360. / 65536.), Screen))
        {
            const float Size = 1.f + static_cast<float>(Index % 3) * .45f;
            DrawRect(FLinearColor(.74f, .84f, 1.f, static_cast<float>(Sky.visibility * (1.0 - Game.GetStormStrength()) * .85)),
                Screen.X - Size * .5, Screen.Y - Size * .5, Size, Size);
        }
    }

    FVector2D Moon;
    if (Sky.moonElevation <= 0.0 || Sky.terminator >= 1.0 ||
        !ProjectVisible(Sky.moonElevation, Sky.moonYaw, Moon)) { return; }

    const float Radius = Canvas->ClipY * .018f;
    const FLinearColor Color(.80f, .88f, 1.f, static_cast<float>(Sky.visibility));
    for (int Row = 0; Row < 24; ++Row)
    {
        const float Height = 2.f * Radius / 24.f;
        const float Y = -Radius + (Row + .5f) * Height;
        const float Edge = FMath::Sqrt(Radius * Radius - Y * Y);
        const float Cut = Edge * static_cast<float>(Sky.terminator);
        const float Left = Sky.waxing ? Cut : -Edge;
        DrawRect(Color, Moon.X + Left, Moon.Y + Y - Height * .5f, Edge - Cut, Height);
    }
}

void AIslandHUD::DrawNavigation(const AIslandGameMode& Game)
{
    const auto* Player = GetOwningPlayerController();
    if (!Player || !Player->GetPawn()) { return; }
    const FVector Position = Player->GetPawn()->GetActorLocation();
    const double Yaw = Player->GetControlRotation().Yaw;
    const auto Selected = Game.GetWaypoint();
    FIntPoint Target = PostBlock;
    const TCHAR* TargetName = TEXT("Posto");
    if (Selected == ExplorationWaypoint::Cave)
    {
        Target = CaveBlock;
        TargetName = TEXT("Caverna");
    }
    else if (Selected == ExplorationWaypoint::Camp)
    {
        Target = Game.GetCampWaypointBlock();
        TargetName = TEXT("Acampamento");
    }
    else if (Selected == ExplorationWaypoint::Gallery)
    {
        Target = GalleryBlock;
        TargetName = TEXT("Galeria");
    }
    const FVector Direction((Target.X + .5) * BlockSize - Position.X,
        (Target.Y + .5) * BlockSize - Position.Y, 0.0);
    const double Distance = Direction.Size();
    const double Turn = FRotator::NormalizeAxis(Direction.Rotation().Yaw - Yaw);
    const TCHAR* Guidance = Distance <= 250.0 ? TEXT("Chegou perto") :
        FMath::Abs(Turn) <= 12.0 ? TEXT("Siga em frente") :
        Turn < 0.0 ? TEXT("Vire a esquerda") : TEXT("Vire a direita");
    const FString Header = FString::Printf(TEXT("Olhando: %s  |  X %d  Y %d"),
        CompassHeading(Yaw), FMath::FloorToInt32(Position.X / BlockSize),
        FMath::FloorToInt32(Position.Y / BlockSize));
    const FString Waypoint = FString::Printf(TEXT("%s: %s  |  %d blocos"),
        TargetName, Guidance, FMath::RoundToInt32(Distance / BlockSize));

    const float top = Canvas->ClipY - 92.f;
    DrawRect(FLinearColor(.025f, .05f, .075f, .9f), 12.f, top, FMath::Min(430.f, static_cast<float>(Canvas->ClipX) - 24.f), 80.f);
    DrawText(Header, FLinearColor::White, 20.f, top + 8.f);
    DrawText(Waypoint, FLinearColor(1.f, .77f, .24f), 20.f, top + 31.f);
    const int Clock = Game.GetClockMinutes();
    DrawText(FString::Printf(TEXT("%02d:%02d  |  %s"), Clock / 60, Clock % 60,
        Game.HasCaveWaypoint() ? TEXT("M Mapa  |  N Alternar destino") : TEXT("M Mapa")),
        FLinearColor::White, 20.f, top + 54.f);
}

void AIslandHUD::DrawExplorationMap(const AIslandGameMode& Game)
{
    const auto& Explored = Game.GetExploredColumns();
    const FIntPoint Player = Game.GetPlayerMapColumn();
    constexpr double Size = estratos::VoxelWorld::ChunkSize;
    FIntPoint Minimum = Player;
    FIntPoint Maximum = Player;
    for (const FIntPoint Column : Explored)
    {
        Minimum.X = FMath::Min(Minimum.X, Column.X);
        Minimum.Y = FMath::Min(Minimum.Y, Column.Y);
        Maximum.X = FMath::Max(Maximum.X, Column.X);
        Maximum.Y = FMath::Max(Maximum.Y, Column.Y);
    }

    const auto WaypointColumn = [&](FIntPoint Block)
    {
        const int32 Span = estratos::VoxelWorld::ChunkSize;
        return FIntPoint(FMath::FloorToInt32(static_cast<double>(Block.X) / Span) * Span,
            FMath::FloorToInt32(static_cast<double>(Block.Y) / Span) * Span);
    };
    const FIntPoint Post = WaypointColumn(PostBlock);
    const FIntPoint Cave = WaypointColumn(CaveBlock);
    const FIntPoint Gallery = WaypointColumn(GalleryBlock);
    const bool bShowGallery = Game.HasGalleryWaypoint() &&
        (Game.GetWaypoint() == ExplorationWaypoint::Gallery || Explored.Contains(Gallery) || Player == Gallery);
    const FIntPoint Camp = WaypointColumn(Game.GetCampWaypointBlock());
    const bool bShowCamp = Game.HasCampWaypoint() &&
        (Game.GetWaypoint() == ExplorationWaypoint::Camp || Explored.Contains(Camp) || Player == Camp);
    Minimum.X = FMath::Min(Minimum.X, Post.X);
    Maximum.X = FMath::Max(Maximum.X, Game.HasCaveWaypoint() ? Cave.X : Post.X);
    Maximum.Y = FMath::Max(Maximum.Y, Post.Y);
    Minimum.Y = FMath::Min(Minimum.Y, Post.Y);
    if (bShowGallery) { Maximum.X = FMath::Max(Maximum.X, Gallery.X); }
    if (bShowCamp)
    {
        Maximum.X = FMath::Max(Maximum.X, Camp.X);
        Maximum.Y = FMath::Max(Maximum.Y, Camp.Y);
        Minimum.Y = FMath::Min(Minimum.Y, Camp.Y);
    }

    const float PanelWidth = Canvas->ClipX * .78f;
    const float PanelHeight = Canvas->ClipY * .72f;
    const float Left = (Canvas->ClipX - PanelWidth) * .5f;
    const float Top = (Canvas->ClipY - PanelHeight) * .5f;
    DrawRect(FLinearColor(.025f, .05f, .075f, .96f), Left, Top, PanelWidth, PanelHeight);
    DrawText(TEXT("Mapa de exploracao"), FLinearColor::White, Left + 20.f, Top + 14.f, nullptr, 1.25f);
    DrawText(FString::Printf(TEXT("%d regioes visitadas  |  Norte ^  |  Leste >  |  M Fechar"), Explored.Num()),
        FLinearColor(.75f, .86f, .95f), Left + 20.f, Top + 40.f);

    const double SpanX = (static_cast<double>(Maximum.X) - Minimum.X) / Size + 1.0;
    const double SpanY = (static_cast<double>(Maximum.Y) - Minimum.Y) / Size + 1.0;
    const double Tile = FMath::Min3(48.0, FMath::Max(1.f, PanelWidth - 40.f) / SpanX,
        FMath::Max(1.f, PanelHeight - 104.f) / SpanY);
    const double X0 = Left + (PanelWidth - SpanX * Tile) * .5;
    const double Y0 = Top + 75.0 + (FMath::Max(1.f, PanelHeight - 104.f) - SpanY * Tile) * .5;
    const auto TilePosition = [&](FIntPoint Column)
    {
        return FVector2D(X0 + (static_cast<double>(Column.X) - Minimum.X) / Size * Tile,
            Y0 + (static_cast<double>(Column.Y) - Minimum.Y) / Size * Tile);
    };

    for (const FIntPoint Column : Explored)
    {
        const auto Point = TilePosition(Column);
        const float Side = static_cast<float>(Tile * .92);
        DrawRect(FLinearColor(.20f, .68f, .45f), Point.X, Point.Y, Side, Side);
    }

    const auto DrawWaypoint = [&](FIntPoint Column, const TCHAR* Label)
    {
        const auto Point = TilePosition(Column);
        DrawText(Label, FLinearColor(.50f, .88f, 1.f), Point.X, Point.Y - 17.f);
        DrawRect(FLinearColor(.16f, .66f, .95f), Point.X + Tile * .1, Point.Y + Tile * .1,
            FMath::Max(4.0, Tile * .2), FMath::Max(4.0, Tile * .2));
    };
    DrawWaypoint(Post, TEXT("Posto"));
    if (Game.HasCaveWaypoint()) { DrawWaypoint(Cave, TEXT("Caverna")); }
    if (bShowGallery) { DrawWaypoint(Gallery, TEXT("Galeria")); }
    if (bShowCamp) { DrawWaypoint(Camp, TEXT("Acampamento")); }

    const auto PlayerTile = TilePosition(Player);
    const double Marker = FMath::Clamp(Tile * .45, 3.0, 14.0);
    DrawRect(FLinearColor(1.f, .77f, .24f), PlayerTile.X + (Tile - Marker) * .5,
        PlayerTile.Y + (Tile - Marker) * .5, Marker, Marker);
    DrawText(TEXT("Verde: visitado  |  Amarelo: voce"), FLinearColor(.75f, .86f, .95f),
        Left + 20.f, Top + PanelHeight - 24.f);
}
