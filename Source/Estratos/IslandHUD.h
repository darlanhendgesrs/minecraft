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
    void DrawExplorationMap(const class AIslandGameMode& Game);
};
