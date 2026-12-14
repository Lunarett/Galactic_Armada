#include "AI/TurretAnimInstance.h"
#include "AI/TurretPawn.h"

void UTurretAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	
	// Cache the owning turret to avoid repeatedly casting during animation updates.
	TurretPawn = Cast<ATurretPawn>(TryGetPawnOwner());
}

void UTurretAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	
	// Animation instances may initialize before their owning pawn is available.
	if (!TurretPawn.IsValid())
	{
		TurretPawn = Cast<ATurretPawn>(TryGetPawnOwner());
	}
	
	if (const ATurretPawn* Turret = TurretPawn.Get())
	{
		AimYaw = Turret->GetAimYaw();
		AimPitch = Turret->GetAimPitch();
	}
}