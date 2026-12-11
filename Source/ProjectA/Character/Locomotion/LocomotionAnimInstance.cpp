#include "LocomotionAnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "KismetAnimationLibrary.h"

void ULocomotionAnimInstance::NativeInitializeAnimation()
{
    Super::NativeInitializeAnimation();

    OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
    if (OwnerCharacter)
    {
        MovementComponent = OwnerCharacter->GetCharacterMovement();
        LocomotionComponent = OwnerCharacter->FindComponentByClass<ULocomotionComponent>();
    }
}

void ULocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    // Fallback in case the AnimInstance initialized before the component was ready
    if (!OwnerCharacter)
    {
        OwnerCharacter = Cast<ACharacter>(TryGetPawnOwner());
        if (OwnerCharacter)
        {
            MovementComponent = OwnerCharacter->GetCharacterMovement();
            LocomotionComponent = OwnerCharacter->FindComponentByClass<ULocomotionComponent>();
        }
    }

    if (!OwnerCharacter || !MovementComponent) return;

    // Safely snapshot Game Thread data
    CachedVelocity = MovementComponent->Velocity;
    CachedAcceleration = MovementComponent->GetCurrentAcceleration();
    CachedActorRotation = OwnerCharacter->GetActorRotation();
    bIsFalling = MovementComponent->IsFalling();

    if (LocomotionComponent)
    {
        RotationMode = LocomotionComponent->GetRotationMode();
        Gait = LocomotionComponent->GetGait();
    }
    
    CachedControlRotation = OwnerCharacter->GetControlRotation();   
}

void ULocomotionAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

    // 1. Horizontal speed (ignoring Z/jumping)
    GroundSpeed = CachedVelocity.Size2D();

    // 2. Only count as "moving" if we have speed AND player input (prevents sliding on stop)
    bIsMoving = (GroundSpeed > 3.0f) && !CachedAcceleration.IsNearlyZero();

    // 3. Strafe angle (-180 to 180): 0 = Forward, 90 = Right, -90 = Left, +/-180 = Backward
    if (GroundSpeed > 3.0f)
    {
        Direction = UKismetAnimationLibrary::CalculateDirection(CachedVelocity, CachedActorRotation);
    }
    else
    {
        Direction = 0.0f;
    }
    
    
    if (!bIsMoving && !bIsFalling  && RotationMode == ERotationMode::Strafe)
    {
        
        const double YawDifference = FRotator::NormalizeAxis(CachedControlRotation.Yaw - CachedActorRotation.Yaw);
        bIsTurningRight = (YawDifference > 15.0f);
        bIsTurningLeft = (YawDifference < -15.0f);
    }
    else
    {
        bIsTurningRight = false;
        bIsTurningLeft = false;
    }
}