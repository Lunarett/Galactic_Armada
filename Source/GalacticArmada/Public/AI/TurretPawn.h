
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TurretPawn.generated.h"

class UNiagaraSystem;
class UHealthComponent;
class USkeletalMeshComponent;
class UCannonComponent;
class USphereComponent;
class UPrimitiveComponent;

UENUM()
enum class ETurretState : uint8
{
	Idle		UMETA(DisplayName = "Idle"),
	Aiming		UMETA(DisplayName = "Aiming")
};

UCLASS()
class GALACTICARMADA_API ATurretPawn : public APawn
{
	GENERATED_BODY()

public:
	ATurretPawn();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkeletalMeshComponent> TurretSkeletalMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCannonComponent> CannonComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> TargetDetectionSphere;


	UPROPERTY(EditAnywhere, Category = "Detection", meta = (ClampMin = "0.0"))
	float DetectionRadius = 3000.0f;


	UPROPERTY(EditAnywhere, Category = "Aiming Properties|Rotation", meta = (ClampMin = "0.0"))
	float AimYawSpeed = 90.0f;

	UPROPERTY(EditAnywhere, Category = "Aiming Properties|Rotation", meta = (ClampMin = "0.0"))
	float AimPitchSpeed = 60.0f;

	UPROPERTY(EditAnywhere, Category = "Aiming Properties|Rotation Constraints")
	float AimMinPitch = -10.0f;

	UPROPERTY(EditAnywhere, Category = "Aiming Properties|Rotation Constraints")
	float AimMaxPitch = 45.0f;


	UPROPERTY(EditAnywhere, Category = "Idle Properties|Rotation", meta = (ClampMin = "0.0"))
	float IdleYawSpeed = 30.0f;

	UPROPERTY(EditAnywhere, Category = "Idle Properties|Rotation", meta = (ClampMin = "0.0"))
	float IdlePitchAlignmentSpeed = 30.0f;

	UPROPERTY(EditAnywhere, Category = "Idle Properties|Rotation", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float IdlePitchAngle = 45.0f;


	UPROPERTY(EditAnywhere, Category = "Effects")
	TObjectPtr<UNiagaraSystem> DeathEffect;


	// Read these local angles in the turret's Animation Blueprint.
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rotation")
	float AimYaw = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Rotation")
	float AimPitch = 0.0f;

private:
	ETurretState CurrentTurretState = ETurretState::Idle;
	FVector DesiredAimLocation = FVector::ZeroVector;

	TSet<TWeakObjectPtr<APawn>> PawnsInRange;

public:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void SetAimLocation(const FVector& AimLocation);
	void ClearAim();

	void BeginFire();
	void EndFire();

private:
	void UpdateTurretIdleRotation(const float DeltaTime);
	void UpdateTurretAimRotation(const float DeltaTime);

	UFUNCTION()
	void OnDetectionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                            UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
	                            bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnDetectionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	                          UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleDeath(AActor* DeadActor, AController* InstigatedBy, AActor* DamageCauser);

public:
	FORCEINLINE ETurretState GetCurrentTurretState() const { return CurrentTurretState; }
	FORCEINLINE float GetAimYaw() const { return AimYaw; }
	FORCEINLINE float GetAimPitch() const { return AimPitch; }
	
	const TSet<TWeakObjectPtr<APawn>>& GetPawnsInRange() const { return PawnsInRange; }

	FVector GetAimOrigin() const;
	FVector GetAimDirection() const;
};