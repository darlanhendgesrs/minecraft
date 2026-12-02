#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "IslandHUD.generated.h"

UCLASS()
class AIslandHUD : public AHUD
{
    GENERATED_BODY()

public:
    void DrawHUD() override;

private:
    void DrawPrecipitation(const class AIslandGameMode& Game);
    void DrawNightSky(const class AIslandGameMode& Game);
    void DrawNavigation(const class AIslandGameMode& Game);
    void DrawExplorationMap(const class AIslandGameMode& Game);
};
