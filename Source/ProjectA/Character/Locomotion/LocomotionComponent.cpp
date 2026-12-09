#include "LocomotionComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

ULocomotionComponent::ULocomotionComponent()
{
    // Event-driven component: no per-frame Tick needed
    PrimaryComponentTick.bCanEverTick = false;
}

void ULocomotionComponent::BeginPlay()
{
    Super::BeginPlay();

    
    // Cache the owner character and its movement component
    OwnerCharacter = Cast<ACharacter>(GetOwner());
    if (OwnerCharacter)
    {
        MovementComponent = OwnerCharacter->GetCharacterMovement();
        InitializeMovementSettings();
        SetRotationMode(CurrentRotationMode);
        SetGait(CurrentGait);
    }
}

void ULocomotionComponent::InitializeMovementSettings()
{
    if (!OwnerCharacter || !MovementComponent) return;

    OwnerCharacter->bUseControllerRotationPitch = false;
    OwnerCharacter->bUseControllerRotationYaw   = false;
    OwnerCharacter->bUseControllerRotationRoll  = false;

    MovementComponent->RotationRate = FRotator(0.0f, RotationRateYaw, 0.0f);
    MovementComponent->MaxAcceleration = MaxAcceleration;
    MovementComponent->BrakingDecelerationWalking = BrakingDeceleration;
    MovementComponent->GroundFriction = 6.0f;
    MovementComponent->bUseSeparateBrakingFriction = true;
    MovementComponent->BrakingFriction = 4.0f;
}

void ULocomotionComponent::SetRotationMode(ERotationMode NewMode)
{
    CurrentRotationMode = NewMode;
    if (!MovementComponent) return;

    if (CurrentRotationMode == ERotationMode::Strafe)
    {
        MovementComponent->bOrientRotationToMovement = false;
        MovementComponent->bUseControllerDesiredRotation = true;
    }
    else
    {
        MovementComponent->bOrientRotationToMovement = true;
        MovementComponent->bUseControllerDesiredRotation = false;
    }
}

void ULocomotionComponent::ToggleRotationMode()
{
    const ERotationMode NextMode = (CurrentRotationMode == ERotationMode::FreeRun)
        ? ERotationMode::Strafe
        : ERotationMode::FreeRun;

    SetRotationMode(NextMode);
}

void ULocomotionComponent::SetGait(EGait NewGait)
{
    CurrentGait = NewGait;
    if (!MovementComponent) return;

    MovementComponent->MaxWalkSpeed = (CurrentGait == EGait::Walk) ? WalkSpeed : RunSpeed;
}

void ULocomotionComponent::ToggleGait()
{
    const EGait NextGait = (CurrentGait == EGait::Run)
        ? EGait::Walk
        : EGait::Run;

    SetGait(NextGait);
}