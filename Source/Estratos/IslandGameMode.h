#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "IslandGameMode.generated.h"

UCLASS()
class AIslandGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AIslandGameMode();
    void StartPlay() override;
};
