#include "IslandHUD.h"

#include "IslandGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"

void AIslandHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) { return; }

    const auto* Game = GetWorld()->GetAuthGameMode<AIslandGameMode>();
    if (Game && Game->IsExplorationMapOpen())
    {
        DrawExplorationMap(*Game);
        return;
    }

    const float X = Canvas->ClipX * .5f;
    const float Y = Canvas->ClipY * .5f;
    DrawLine(X - 5, Y, X + 5, Y, FLinearColor::White, 1.f);
    DrawLine(X, Y - 5, X, Y + 5, FLinearColor::White, 1.f);
    DrawText(TEXT("M Mapa"), FLinearColor::White, 20.f, Canvas->ClipY - 36.f);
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

    const float PanelWidth = Canvas->ClipX * .78f;
    const float PanelHeight = Canvas->ClipY * .72f;
    const float Left = (Canvas->ClipX - PanelWidth) * .5f;
    const float Top = (Canvas->ClipY - PanelHeight) * .5f;
    DrawRect(FLinearColor(.025f, .05f, .075f, .96f), Left, Top, PanelWidth, PanelHeight);
    DrawText(TEXT("Mapa de exploracao"), FLinearColor::White, Left + 20.f, Top + 14.f, nullptr, 1.25f);
    DrawText(FString::Printf(TEXT("%d regioes visitadas  |  Leste >  |  M Fechar"), Explored.Num()),
        FLinearColor(.75f, .86f, .95f), Left + 20.f, Top + 40.f);

    const double SpanX = (static_cast<double>(Maximum.X) - Minimum.X) / Size + 1.0;
    const double SpanY = (static_cast<double>(Maximum.Y) - Minimum.Y) / Size + 1.0;
    const double Tile = FMath::Min3(48.0, FMath::Max(1.f, PanelWidth - 40.f) / SpanX,
        FMath::Max(1.f, PanelHeight - 92.f) / SpanY);
    const double X0 = Left + (PanelWidth - SpanX * Tile) * .5;
    const double Y0 = Top + 64.0 + (FMath::Max(1.f, PanelHeight - 92.f) - SpanY * Tile) * .5;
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

    const auto PlayerTile = TilePosition(Player);
    const double Marker = FMath::Clamp(Tile * .45, 3.0, 14.0);
    DrawRect(FLinearColor(1.f, .77f, .24f), PlayerTile.X + (Tile - Marker) * .5,
        PlayerTile.Y + (Tile - Marker) * .5, Marker, Marker);
    DrawText(TEXT("Verde: visitado  |  Amarelo: voce"), FLinearColor(.75f, .86f, .95f),
        Left + 20.f, Top + PanelHeight - 24.f);
}
