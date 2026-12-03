#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "survival_vitals.h"
#include "IslandCharacter.generated.h"

UCLASS()
class AIslandCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AIslandCharacter();
    void BeginPlay() override;
    void Tick(float DeltaSeconds) override;

    bool EatRoot() { return Vitals.Eat(16.0, 5.0); }
    bool EatFood(bool bGrain) { return bGrain ? Vitals.EatGrain() : Vitals.EatBerry(); }
    const estratos::SurvivalVitals& GetVitals() const { return Vitals; }

private:
    estratos::SurvivalVitals Vitals;
    bool bTrackingFall = false;
    bool bSwimmingInVoxels = false;
    double PeakFallZ = 0.0;
    float RespawnSeconds = 0.f;
    void BeginRespawn();
    UPROPERTY() TObjectPtr<class UCameraComponent> Eyes;
    bool bLogLocomotion = false;
    bool bLastSprinting = false;
    bool bLastCrouched = false;
};
