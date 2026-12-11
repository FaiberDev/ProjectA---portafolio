#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "LocomotionComponent.h"
#include "LocomotionAnimInstance.generated.h"

class ACharacter;
class UCharacterMovementComponent;

UCLASS()
class PROJECTA_API ULocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

protected:
	// --- Cached References (Game Thread Only) ---
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> MovementComponent;

	UPROPERTY(Transient)
	TObjectPtr<ULocomotionComponent> LocomotionComponent;

	// --- AnimGraph Read-Only Data ---
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float GroundSpeed = 0.0f;

	// Angle in degrees (-180 to 180) between where the character faces and where they move
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	float Direction = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	bool bIsFalling = false;
	
	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|TurnInPlace")
	bool bIsTurningLeft = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion|TurnInPlace")
	bool bIsTurningRight = false;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	ERotationMode RotationMode = ERotationMode::FreeRun;

	UPROPERTY(BlueprintReadOnly, Category = "Locomotion")
	EGait Gait = EGait::Run;

private:
	// Raw snapshot copied on the Game Thread, consumed on the Worker Thread
	FVector CachedVelocity = FVector::ZeroVector;
	FVector CachedAcceleration = FVector::ZeroVector;
	FRotator CachedActorRotation = FRotator::ZeroRotator;
	
	FRotator CachedControlRotation = FRotator::ZeroRotator;
};