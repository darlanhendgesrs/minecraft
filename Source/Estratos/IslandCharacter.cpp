#include "IslandCharacter.h"
#include "IslandGameMode.h"
#include "Engine/World.h"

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
    Movement->MaxFlySpeed = 280.f;
    Movement->MaxWalkSpeedCrouched = CrouchSpeed;
    Movement->SetCrouchedHalfHeight(46.f);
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

    auto* Movement = GetCharacterMovement();
    if (RespawnSeconds > 0.f)
    {
        RespawnSeconds -= DeltaSeconds;
        if (RespawnSeconds <= 0.f)
        {
            SetActorLocation(FVector(50, 50, 320), false, nullptr, ETeleportType::ResetPhysics);
            Vitals = {};
            Movement->SetMovementMode(MOVE_Falling);
            if (bLogLocomotion) { UE_LOG(LogTemp, Display, TEXT("ESTRATOS_DEBUG event=player_respawn")); }
        }
        return;
    }

    const FVector Position = GetActorLocation();
    const auto* Game = GetWorld()->GetAuthGameMode<AIslandGameMode>();
    const bool bInWater = Game && Game->IsWaterAt(Position - FVector(0, 0, 45));
    const bool bHeadUnderwater = Game && Game->IsWaterAt(Eyes->GetComponentLocation());
    Vitals.TickBreathing(bHeadUnderwater, DeltaSeconds);
    Vitals.TickCold(Game && Game->IsSnowing() && Game->GetVisiblePrecipitation() > .1, DeltaSeconds);
    if (bInWater != bSwimmingInVoxels)
    {
        bSwimmingInVoxels = bInWater;
        Movement->StopMovementImmediately();
        Movement->SetMovementMode(bInWater ? MOVE_Flying : MOVE_Falling);
        bTrackingFall = false;
        if (bLogLocomotion)
        {
            UE_LOG(LogTemp, Display, TEXT("ESTRATOS_DEBUG event=swim active=%d"), bInWater ? 1 : 0);
        }
    }

    const bool bGliding = Game && Game->HasGlider() && !Game->IsInventoryOpen() &&
        !Game->IsExplorationMapOpen() && !bInWater && !bIsCrouched && Movement->IsFalling() &&
        Movement->Velocity.Z < -45.0 &&
        (Player->IsInputKeyDown(EKeys::LeftAlt) || Player->IsInputKeyDown(EKeys::RightAlt));
    if (bGliding)
    {
        const FRotator Heading(0, Player->GetControlRotation().Yaw, 0);
        const FVector Horizontal(Movement->Velocity.X, Movement->Velocity.Y, 0);
        const FVector Forward = FMath::VInterpTo(Horizontal, Heading.Vector() * 550.0, DeltaSeconds, 3.f);
        Movement->Velocity = FVector(Forward.X, Forward.Y, FMath::Max(Movement->Velocity.Z, -145.0));
        PeakFallZ = Position.Z;
    }

    if (Movement->IsFalling() && !bInWater)
    {
        PeakFallZ = bTrackingFall ? FMath::Max(PeakFallZ, Position.Z) : Position.Z;
        bTrackingFall = true;
    }
    else if (bTrackingFall)
    {
        if (Movement->IsMovingOnGround()) { Vitals.Land(PeakFallZ - Position.Z); }
        bTrackingFall = false;
    }

    if (Vitals.IsDead() || Position.Z < -1200.f)
    {
        BeginRespawn();
        return;
    }

    float MouseX = 0.f;
    float MouseY = 0.f;
    Player->GetInputMouseDelta(MouseX, MouseY);
    AddControllerYawInput(MouseX);
    AddControllerPitchInput(-MouseY);

    const FRotator Yaw(0, Player->GetControlRotation().Yaw, 0);
    const auto Held = [Player](const FKey& Key) { return Player->IsInputKeyDown(Key) ? 1.f : 0.f; };
    const bool bWantsCrouch = !bInWater && (Player->IsInputKeyDown(EKeys::LeftControl) ||
        Player->IsInputKeyDown(EKeys::RightControl));
    if (bWantsCrouch) { Crouch(); }
    else { UnCrouch(); }

    const float Forward = Held(EKeys::W) - Held(EKeys::S);
    const bool bShift = Player->IsInputKeyDown(EKeys::LeftShift) ||
        Player->IsInputKeyDown(EKeys::RightShift);
    const float Sideways = Held(EKeys::D) - Held(EKeys::A);
    const bool bSprint = Vitals.CanSprint(bLastSprinting) && bShift && Forward > 0.f && !bWantsCrouch &&
        !bIsCrouched && Movement->IsMovingOnGround();
    const bool bMoving = Forward != 0.f || Sideways != 0.f;
    const bool bResting = !bMoving && !bInWater && Movement->IsMovingOnGround() &&
        Movement->Velocity.SizeSquared() < 25.0;
    if (Game && Game->UsesSurvivalNeeds())
    {
        Vitals.TickActivity(bMoving, bSprint || bInWater, bResting, DeltaSeconds);
        if (Vitals.IsDead())
        {
            BeginRespawn();
            return;
        }
    }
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

    if (!bGliding)
    {
        AddMovementInput(Yaw.Vector(), Forward);
        AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Sideways);
    }
    if (bInWater)
    {
        const float Up = (bHeadUnderwater ? Held(EKeys::SpaceBar) : 0.f)
            - FMath::Max(Held(EKeys::LeftControl), Held(EKeys::RightControl));
        AddMovementInput(FVector::UpVector, Up);
    }
    else
    {
        if (Player->WasInputKeyJustPressed(EKeys::SpaceBar)) { Jump(); }
        if (!Player->IsInputKeyDown(EKeys::SpaceBar)) { StopJumping(); }
    }
}

void AIslandCharacter::BeginRespawn()
{
    RespawnSeconds = 1.f;
    Vitals.health = 0.0;
    bTrackingFall = false;
    bSwimmingInVoxels = false;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->DisableMovement();
    if (bLogLocomotion) { UE_LOG(LogTemp, Display, TEXT("ESTRATOS_DEBUG event=player_death")); }
}
