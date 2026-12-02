#include "IslandCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

AIslandCharacter::AIslandCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Camera->SetupAttachment(GetCapsuleComponent());
    Camera->SetRelativeLocation(FVector(0, 0, 64));
    Camera->bUsePawnControlRotation = true;
    GetCharacterMovement()->MaxWalkSpeed = 475.f;
    GetCharacterMovement()->JumpZVelocity = 525.f;
}

void AIslandCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* Player = Cast<APlayerController>(GetController());
    if (!Player) { return; }

    float MouseX = 0.f;
    float MouseY = 0.f;
    Player->GetInputMouseDelta(MouseX, MouseY);
    AddControllerYawInput(MouseX);
    AddControllerPitchInput(-MouseY);

    const FRotator Yaw(0, Player->GetControlRotation().Yaw, 0);
    const auto Held = [Player](const FKey& Key) { return Player->IsInputKeyDown(Key) ? 1.f : 0.f; };
    AddMovementInput(Yaw.Vector(), Held(EKeys::W) - Held(EKeys::S));
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Held(EKeys::D) - Held(EKeys::A));
    if (Player->WasInputKeyJustPressed(EKeys::SpaceBar)) { Jump(); }
    if (!Player->IsInputKeyDown(EKeys::SpaceBar)) { StopJumping(); }

    if (GetActorLocation().Z < -1200.f)
    {
        GetCharacterMovement()->StopMovementImmediately();
        SetActorLocation(FVector(50, 50, 320), false, nullptr, ETeleportType::ResetPhysics);
    }
}
