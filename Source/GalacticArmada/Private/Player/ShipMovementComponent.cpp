#include "Player/ShipMovementComponent.h"
#include "GameplayEffectExtension.h"

DEFINE_LOG_CATEGORY(LogShipMovementComponent)

UShipMovementComponent::UShipMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	// Initialize default values
	RudderAngle = 30.0f;
	RudderSpeed = 10.0f;

	ElevatorAngle = 30.0f;
	ElevatorSpeed = 10.0f;

	FlapAngle = 30.0f;
	FlapSpeed = 10.0f;

	MaxSpeed = 10000.0f;
	MinSpeed = 0.0f;
	Acceleration = 500.0f;
	Deceleration = 300.0f;

	CurrentYawInput = 0.0f;
	CurrentPitchInput = 0.0f;
	CurrentRollInput = 0.0f;
	CurrentThrustInput = 0.0f;
	
	CurrentThrottlePosition = 0.0f;
	
	BoostMaxSpeed = 15000.0f;
	BoostAcceleration = 1500.0f;

	CurrentYaw = 0.0f;
	CurrentPitch = 0.0f;
	CurrentRoll = 0.0f;
	CurrentSpeed = 0.0f;
}

void UShipMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType,
                                           FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsValid(GetOwner()))
	{
		UE_LOG(LogShipMovementComponent, Error, TEXT("Failed to update movement, Owner is invalid"));
		return;
	}

	UpdateRotationMovement(DeltaTime, CurrentRoll, CurrentRollInput, FlapAngle, FlapSpeed, FRotator(0.0f, 0.0f, 1.0f));
	UpdateRotationMovement(DeltaTime, CurrentPitch, -CurrentPitchInput, ElevatorAngle, ElevatorSpeed,
	                       FRotator(1.0f, 0.0f, 0.0f));
	UpdateRotationMovement(DeltaTime, CurrentYaw, CurrentYawInput, RudderAngle, RudderSpeed,
	                       FRotator(0.0f, 1.0f, 0.0f));

	UpdateThrustMovement(DeltaTime);
}

void UShipMovementComponent::SetYawInput(const float InputValue)
{
	CurrentYawInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void UShipMovementComponent::SetPitchInput(const float InputValue)
{
	CurrentPitchInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void UShipMovementComponent::SetRollInput(const float InputValue)
{
	CurrentRollInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void UShipMovementComponent::SetThrottleInput(const float InputValue)
{
	CurrentThrustInput = FMath::Clamp(InputValue, -1.0f, 1.0f);
}

void UShipMovementComponent::SetBoostEnabled(const bool bEnabled)
{
	bBoostEnabled = bEnabled;
}

void UShipMovementComponent::UpdateRotationMovement(const float DeltaSeconds, float& CurrentValue,
                                                    const float InputValue, const float MaxAngle,
                                                    const float Speed, const FRotator& RotationAxis)
{
	const float TargetValue = InputValue * MaxAngle;

	CurrentValue = FMath::FInterpTo(CurrentValue, TargetValue, DeltaSeconds, Speed);

	FHitResult HitResult;
	GetOwner()->AddActorLocalRotation(
		RotationAxis * CurrentValue * DeltaSeconds,
		true,
		&HitResult,
		ETeleportType::TeleportPhysics
	);
}

void UShipMovementComponent::UpdateThrustMovement(const float DeltaSeconds)
{
	float TargetThrottle = 0.0f;

	switch (ThrottleBehaviorProperties.Behavior)
	{
	case EThrottleBehavior::Held:
		TargetThrottle = FMath::Max(0.0f, CurrentThrustInput);
		break;

	case EThrottleBehavior::Step:
		CurrentThrottlePosition = FMath::Clamp(
			CurrentThrottlePosition + CurrentThrustInput * ThrottleBehaviorProperties.StepRate * DeltaSeconds,
			0.0f, 1.0f);
		TargetThrottle = CurrentThrottlePosition;
		break;
	}

	// Boost overrides the normal throttle speed without modifying throttle input.
	const float TargetSpeed = bBoostEnabled
		? BoostMaxSpeed
		: FMath::Lerp(MinSpeed, MaxSpeed, TargetThrottle);

	// Use boost acceleration while boosting.
	// Otherwise, accelerate or decelerate at the normal configured rates.
	const float SpeedChange = bBoostEnabled
		? BoostAcceleration
		: (TargetSpeed > CurrentSpeed ? Acceleration : Deceleration);

	CurrentSpeed = FMath::FInterpConstantTo(CurrentSpeed, TargetSpeed, DeltaSeconds, SpeedChange);

	FHitResult HitResult;
	GetOwner()->AddActorWorldOffset(GetOwner()->GetActorForwardVector() * CurrentSpeed * DeltaSeconds,
									true, &HitResult, ETeleportType::TeleportPhysics);
}
