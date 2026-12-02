#include "IslandHUD.h"

#include "Engine/Canvas.h"

void AIslandHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas) { return; }
    const float X = Canvas->ClipX * .5f;
    const float Y = Canvas->ClipY * .5f;
    DrawLine(X - 5, Y, X + 5, Y, FLinearColor::White, 1.f);
    DrawLine(X, Y - 5, X, Y + 5, FLinearColor::White, 1.f);
}
