#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "TurretAnimInstance.generated.h"

class ATurretPawn;

/*
 * UTurretAnimInstance
 * - C++ implementation of obtaining Pitch & Yaw values
 * - Extend with AnimBP and use 'AimPitch' & 'AimYaw' to implement turret movement
 */
UCLASS()
class GALACTICARMADA_API UTurretAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rotation")
	float AimYaw = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rotation")
	float AimPitch = 0.0f;

private:
	TWeakObjectPtr<ATurretPawn> TurretPawn;

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
