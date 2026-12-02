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
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;

private:
    UPROPERTY() TObjectPtr<class UCameraComponent> Eyes;
    bool bLogLocomotion = false;
    bool bLastSprinting = false;
    bool bLastCrouched = false;
};
