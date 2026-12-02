#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "IslandCharacter.generated.h"

UCLASS()
class AIslandCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AIslandCharacter();
    void Tick(float DeltaSeconds) override;
};
