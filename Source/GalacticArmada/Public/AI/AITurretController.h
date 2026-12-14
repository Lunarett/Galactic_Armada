
#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AITurretController.generated.h"

class ATurretPawn;

UCLASS()
class GALACTICARMADA_API AAITurretController : public AAIController
{
	GENERATED_BODY()

public:
	AAITurretController();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Targeting", meta = (ClampMin = "0.0"))
	float TargetSearchInterval = 0.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Firing", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float AimTolerance = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Team")
	FGenericTeamId InitialTeam = FGenericTeamId::NoTeam;

private:
	TWeakObjectPtr<APawn> CurrentTarget;
	double NextTargetSearchTime = 0.0;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetGenericTeamId(const FGenericTeamId& NewTeam) override;

private:
	void TryFire(ATurretPawn& Turret, const APawn& Target);
	
	APawn* SelectTarget(const ATurretPawn& Turret) const;
	bool CanTarget(const ATurretPawn& Turret, const APawn& Candidate) const;
	void SyncDamageTeam() const;
};