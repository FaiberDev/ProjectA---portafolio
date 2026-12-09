// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LocomotionComponent.generated.h"

class ACharacter;
class UCharacterMovementComponent;

UENUM( BlueprintType )
enum class ERotationMode : uint8
{
	FreeRun UMETA( DisplayName = "Free Run (Orient to Movement)" ),
	Strafe UMETA( DisplayName = "Strafe (Orient to Camera)" ),
	
};

UENUM( BlueprintType )
enum class EGait : uint8
{
	Walk UMETA( DisplayName = "Walk" ),
	Run UMETA( DisplayName = "Run" ),
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PROJECTA_API ULocomotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	ULocomotionComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	
	// --- Tunable Settings (Edit in Blueprint, Read in C++) ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|Speed")
	float WalkSpeed = 200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|Speed")
	float RunSpeed = 500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|Feel")
	float RotationRateYaw = 540.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|Feel")
	float MaxAcceleration = 1500.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|Feel")
	float BrakingDeceleration = 1200.0f;
	
	
	// --- Runtime State ---
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|State")
	ERotationMode CurrentRotationMode = ERotationMode::FreeRun;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Locomotion|State")
	EGait CurrentGait = EGait::Walk;
	

private:
	UPROPERTY(Transient)
	TObjectPtr<ACharacter> OwnerCharacter;
	
	UPROPERTY(Transient)
	TObjectPtr<UCharacterMovementComponent> MovementComponent;
	
	void InitializeMovementSettings();

public:	
	// Called every frame
	
	// API 
	UFUNCTION(BlueprintCallable, Category = "Locomotion")
	void SetRotationMode(ERotationMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "Locomotion")
	void ToggleRotationMode();

	UFUNCTION(BlueprintCallable, Category = "Locomotion")
	void SetGait(EGait NewGait);

	UFUNCTION(BlueprintCallable, Category = "Locomotion")
	void ToggleGait();

	// Fast getters for C++ AnimInstance (Phase 2)
	FORCEINLINE ERotationMode GetRotationMode() const { return CurrentRotationMode; }
	FORCEINLINE EGait GetGait() const { return CurrentGait; }

		
};
