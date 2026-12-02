#include "IslandCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
constexpr float WalkSpeed = 475.f;
constexpr float SprintSpeed = 690.f;
constexpr float CrouchSpeed = 225.f;
constexpr float StandingEyeOffset = 64.f;
constexpr float CrouchedEyeOffset = 25.f;
}

AIslandCharacter::AIslandCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetCapsuleComponent());
    Eyes->SetRelativeLocation(FVector(0, 0, StandingEyeOffset));
    Eyes->bUsePawnControlRotation = true;

    auto* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxWalkSpeedCrouched = CrouchSpeed;
    Movement->CrouchedHalfHeight = 46.f;
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->JumpZVelocity = 525.f;
}

void AIslandCharacter::BeginPlay()
{
    Super::BeginPlay();
    bLogLocomotion = FParse::Param(FCommandLine::Get(), TEXT("EstratosDebug"));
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
    auto* Movement = GetCharacterMovement();
    const bool bWantsCrouch = Player->IsInputKeyDown(EKeys::LeftControl) ||
        Player->IsInputKeyDown(EKeys::RightControl);
    if (bWantsCrouch) { Crouch(); }
    else { UnCrouch(); }

    const float Forward = Held(EKeys::W) - Held(EKeys::S);
    const bool bShift = Player->IsInputKeyDown(EKeys::LeftShift) ||
        Player->IsInputKeyDown(EKeys::RightShift);
    const bool bSprint = bShift && Forward > 0.f && !bWantsCrouch &&
        !bIsCrouched && Movement->IsMovingOnGround();
    Movement->MaxWalkSpeed = bSprint ? SprintSpeed : WalkSpeed;
    // Use the effective stance: the engine can reject standing under a low ceiling.
    Eyes->SetRelativeLocation(FVector(0, 0, bIsCrouched ? CrouchedEyeOffset : StandingEyeOffset));

    if (bLogLocomotion && (bSprint != bLastSprinting || bIsCrouched != bLastCrouched))
    {
        UE_LOG(LogTemp, Display, TEXT("ESTRATOS_DEBUG event=locomotion sprint=%d crouched=%d"),
            bSprint ? 1 : 0, bIsCrouched ? 1 : 0);
    }
    bLastSprinting = bSprint;
    bLastCrouched = bIsCrouched;

    AddMovementInput(Yaw.Vector(), Forward);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Held(EKeys::D) - Held(EKeys::A));
    if (Player->WasInputKeyJustPressed(EKeys::SpaceBar)) { Jump(); }
    if (!Player->IsInputKeyDown(EKeys::SpaceBar)) { StopJumping(); }

    if (GetActorLocation().Z < -1200.f)
    {
        Movement->StopMovementImmediately();
        SetActorLocation(FVector(50, 50, 320), false, nullptr, ETeleportType::ResetPhysics);
    }
}
