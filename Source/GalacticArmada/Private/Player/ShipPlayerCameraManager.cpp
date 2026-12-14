
#include "Player/ShipPlayerCameraManager.h"
#include "Camera/CameraShakeBase.h"
#include "Player/ShipMovementComponent.h"
#include "Player/ShipPawn.h"

void AShipPlayerCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	Super::UpdateViewTargetInternal(OutVT, DeltaTime);

	// Get the ship currently being viewed by the camera manager.
	const AShipPawn* ShipPawn = Cast<AShipPawn>(OutVT.Target);

	// Detect camera target changes and reset effects belonging to the previous ship.
	if (LastCameraTarget.Get() != OutVT.Target)
	{
		if (ActiveBoostCameraShake.IsValid())
		{
			StopCameraShake(ActiveBoostCameraShake.Get(), true);
			ActiveBoostCameraShake.Reset();
		}

		BoostFOVState.Progress = 0.0f;
		BoostMotionBlurState.Progress = 0.0f;
		BoostChromaticAberrationState.Progress = 0.0f;
		BoostVignetteState.Progress = 0.0f;

		bWasBoosting = false;
		LastCameraTarget = OutVT.Target;
	}

	if (!ShipPawn)
	{
		return;
	}

	// Retrieve the movement component to determine whether the ship is boosting.
	const UShipMovementComponent* MovementComponent = ShipPawn->GetShipMovementComponent();

	if (!MovementComponent)
	{
		return;
	}

	const bool bBoosting = MovementComponent->GetIsBoostEnabled();

	// Update each camera effect independently using its configured transition.
	const float FOVOffset = UpdateEffectValue(
		BoostCameraEffect.FOVOffset,
		BoostFOVState.Progress,
		bBoosting,
		DeltaTime
	);

	const float MotionBlur = UpdateEffectValue(
		BoostCameraEffect.MotionBlurAmount,
		BoostMotionBlurState.Progress,
		bBoosting,
		DeltaTime
	);

	const float ChromaticAberration = UpdateEffectValue(
		BoostCameraEffect.ChromaticAberration,
		BoostChromaticAberrationState.Progress,
		bBoosting,
		DeltaTime
	);

	const float Vignette = UpdateEffectValue(
		BoostCameraEffect.VignetteIntensity,
		BoostVignetteState.Progress,
		bBoosting,
		DeltaTime
	);

	// Apply the FOV offset without modifying the ship's camera component.
	OutVT.POV.FOV += FOVOffset;

	// Read the current camera post-processing values before applying boost effects.
	FPostProcessSettings& PostProcess = OutVT.POV.PostProcessSettings;

	const float InitialMotionBlur = PostProcess.MotionBlurAmount;
	const float InitialChromaticAberration = PostProcess.SceneFringeIntensity;
	const float InitialVignette = PostProcess.VignetteIntensity;

	// Add boost contributions to the ship's existing post-processing settings.
	PostProcess.bOverride_MotionBlurAmount = true;
	PostProcess.MotionBlurAmount = InitialMotionBlur + MotionBlur;

	PostProcess.bOverride_SceneFringeIntensity = true;
	PostProcess.SceneFringeIntensity = InitialChromaticAberration + ChromaticAberration;

	PostProcess.bOverride_VignetteIntensity = true;
	PostProcess.VignetteIntensity = InitialVignette + Vignette;

	OutVT.POV.PostProcessBlendWeight = 1.0f;

	// Start or stop the boost camera shake when the boost state changes.
	if (bBoosting != bWasBoosting)
	{
		if (bBoosting && BoostCameraShake)
		{
			ActiveBoostCameraShake = StartCameraShake(BoostCameraShake);
		}
		else if (!bBoosting && ActiveBoostCameraShake.IsValid())
		{
			StopCameraShake(ActiveBoostCameraShake.Get(), false);
			ActiveBoostCameraShake.Reset();
		}

		bWasBoosting = bBoosting;
	}
}

float AShipPlayerCameraManager::UpdateEffectValue(const FCameraEffectValue& Effect, float& Progress, bool bEnabled,
                                                  float DeltaTime)
{
	// Determine whether the effect should transition toward its target or initial value.
	const float TargetProgress = bEnabled ? 1.0f : 0.0f;

	// Update normalized transition progress. Reversing preserves the current progress.
	Progress = FMath::FInterpConstantTo(Progress, TargetProgress, DeltaTime, Effect.InterpSpeed);

	float Alpha = Progress;

	// Evaluate the optional curve to control the transition shape.
	if (Effect.bUseCurve)
	{
		if (const FRichCurve* RichCurve = Effect.Curve.GetRichCurveConst())
		{
			if (RichCurve->GetNumKeys() > 0)
			{
				Alpha = RichCurve->Eval(Progress);
			}
		}
	}

	// Interpolate between the initial and target effect values.
	return FMath::Lerp(Effect.InitialValue, Effect.Value, Alpha);
}
