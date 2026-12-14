#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/MovementComponent.h"
#include "ShipMovementComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogShipMovementComponent, Log, All);

UENUM(BlueprintType)
enum class EThrottleBehavior : uint8
{
	Held,
	Step
};

USTRUCT(BlueprintType)
struct FThrottleBehaviorProperties
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Throttle")
	EThrottleBehavior Behavior = EThrottleBehavior::Held;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Throttle",
		meta = (EditCondition = "Behavior == EThrottleBehavior::Step", EditConditionHides, ClampMin = "0.0"))
	float StepRate = 0.5f;
};

UCLASS()
class GALACTICARMADA_API UShipMovementComponent : public UMovementComponent
{
	GENERATED_BODY()

public:
	UShipMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
	                           FActorComponentTickFunction* ThisTickFunction) override;

protected:
	// Thrust Properties
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Thrust")
	FThrottleBehaviorProperties ThrottleBehaviorProperties;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Thrust")
	float MaxSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Thrust")
	float MinSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Thrust")
	float Acceleration;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Thrust")
	float Deceleration;


	// Boost Properties
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Boost", meta = (ClampMin = "0.0"))
	float BoostMaxSpeed;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Boost", meta = (ClampMin = "0.0"))
	float BoostAcceleration;
	
	
	// Roll Properties
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Roll")
	float FlapAngle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Roll")
	float FlapSpeed;


	// Pitch Properties
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Pitch")
	float ElevatorAngle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Pitch")
	float ElevatorSpeed;


	// Yaw Properties
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Yaw")
	float RudderAngle;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement Properties|Yaw")
	float RudderSpeed;

private:
	float CurrentThrottlePosition;
	
	float CurrentThrustInput;
	float CurrentRollInput;
	float CurrentPitchInput;
	float CurrentYawInput;
	
	float CurrentSpeed;
	float CurrentRoll;
	float CurrentPitch;
	float CurrentYaw;
	
	bool bBoostEnabled = false;

public:
	void SetYawInput(float InputValue);
	void SetPitchInput(float InputValue);
	void SetRollInput(float InputValue);
	void SetThrottleInput(float InputValue);
	
	void SetBoostEnabled(const bool bEnabled);

private:
	void UpdateRotationMovement(const float DeltaSeconds, float& CurrentValue, const float InputValue,
	                            const float MaxAngle, const float Speed,
	                            const FRotator& RotationAxis);
	void UpdateThrustMovement(float DeltaSeconds);

public:
	FORCEINLINE bool GetIsBoostEnabled() const { return bBoostEnabled; }
	
	FORCEINLINE float GetShipMinSpeed() const { return MinSpeed; }
	FORCEINLINE float GetShipMaxSpeed() const { return MaxSpeed; }

	FORCEINLINE float GetShipCurrentSpeed() const { return CurrentSpeed; }

	FORCEINLINE float GetShipCurrentRoll() const { return CurrentRoll; }
	FORCEINLINE float GetShipCurrentPitch() const { return CurrentPitch; }
	FORCEINLINE float GetShipCurrentYaw() const { return CurrentYaw; }
};