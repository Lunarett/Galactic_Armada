
#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "Curves/CurveFloat.h"
#include "ShipPlayerCameraManager.generated.h"

class UCameraShakeBase;

/**
 * FCameraEffectValue
 * - Defines the initial and target values of a camera effect
 * - Controls the transition speed between these values
 * - Supports optional curve-based interpolation
 * - Allows transitions to be reversed without restarting
 */
USTRUCT(BlueprintType)
struct FCameraEffectValue
{
	GENERATED_BODY()

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Value")
	float InitialValue = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Value")
	float Value = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition", meta = (ClampMin = "0.0"))
	float InterpSpeed = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition")
	bool bUseCurve = false;

	// Graph controls initial value to value (0 - 1)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Transition", meta = (EditCondition = "bUseCurve"))
	FRuntimeFloatCurve Curve;
};

/**
 * FCameraEffectProperties
 * - Groups configurable camera effects into a reusable structure
 * - Provides independent transition settings for each effect
 * - Supports FOV adjustments and post-processing effects
 */
USTRUCT(BlueprintType)
struct FCameraEffectProperties
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FOV")
	FCameraEffectValue FOVOffset;


	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Post Processing")
	FCameraEffectValue MotionBlurAmount;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Post Processing")
	FCameraEffectValue ChromaticAberration;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Post Processing")
	FCameraEffectValue VignetteIntensity;
};

/**
 * AShipPlayerCameraManager
 * - Manages dynamic camera effects for the player
 * - Applies configurable camera effects based on ship movement state
 * - Supports independent, reversible transitions using interpolation or curves
 * - Preserves the ship's configured camera positioning and field of view
 */
UCLASS()
class GALACTICARMADA_API AShipPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

protected:
	// Boost
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Boost")
	FCameraEffectProperties BoostCameraEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Camera|Boost")
	TSubclassOf<UCameraShakeBase> BoostCameraShake;

private:
	struct FCameraEffectState
	{
		float Progress = 0.0f;
	};

	FCameraEffectState BoostFOVState;
	FCameraEffectState BoostMotionBlurState;
	FCameraEffectState BoostChromaticAberrationState;
	FCameraEffectState BoostVignetteState;
	
	TWeakObjectPtr<UCameraShakeBase> ActiveBoostCameraShake;
	TWeakObjectPtr<AActor> LastCameraTarget;

	bool bWasBoosting = false;

protected:
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;

private:
	float UpdateEffectValue(const FCameraEffectValue& Effect, float& Progress, bool bEnabled, float DeltaTime);
};
