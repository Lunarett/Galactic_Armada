
#include "AI/AITurretController.h"
#include "AI/TurretPawn.h"
#include "Components/HealthComponent.h"
#include "Engine/World.h"
#include "GenericTeamAgentInterface.h"

AAITurretController::AAITurretController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AAITurretController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	CurrentTarget.Reset();
	NextTargetSearchTime = 0.0;

	if (GetGenericTeamId() == FGenericTeamId::NoTeam)
	{
		SetGenericTeamId(InitialTeam);
	}

	SyncDamageTeam();
}

void AAITurretController::OnUnPossess()
{
	if (ATurretPawn* Turret = Cast<ATurretPawn>(GetPawn()); IsValid(Turret) && !Turret->IsActorBeingDestroyed())
	{
		Turret->EndFire();
		Turret->ClearAim();
	}

	CurrentTarget.Reset();

	Super::OnUnPossess();
}

void AAITurretController::SetGenericTeamId(const FGenericTeamId& NewTeam)
{
	Super::SetGenericTeamId(NewTeam);
	SyncDamageTeam();
}

void AAITurretController::SyncDamageTeam() const
{
	// Synchronize the controller's team with the health component's damage filtering.
	// This prevents targeting and damage handling from using different team identities.
	if (const ATurretPawn* Turret = Cast<ATurretPawn>(GetPawn()))
	{
		if (UHealthComponent* Health = Turret->FindComponentByClass<UHealthComponent>())
		{
			const FGenericTeamId Team = GetGenericTeamId();
			Health->SetTeamId(Team == FGenericTeamId::NoTeam ? INDEX_NONE : Team.GetId());
		}
	}
}

void AAITurretController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HasAuthority())
	{
		return;
	}

	ATurretPawn* Turret = Cast<ATurretPawn>(GetPawn());
	if (!IsValid(Turret))
	{
		CurrentTarget.Reset();
		return;
	}

	const double CurrentTime = GetWorld()->GetTimeSeconds();

	// Target selection runs periodically rather than every tick.
	// Aiming and firing decisions are still updated every frame.
	if (CurrentTime >= NextTargetSearchTime)
	{
		CurrentTarget = SelectTarget(*Turret);
		NextTargetSearchTime = CurrentTime + TargetSearchInterval;
	}

	APawn* Target = CurrentTarget.Get();

	if (!IsValid(Target) || !Turret->GetPawnsInRange().Contains(TWeakObjectPtr<APawn>(Target)))
	{
		CurrentTarget.Reset();
		Turret->EndFire();
		Turret->ClearAim();
		return;
	}

	Turret->SetAimLocation(Target->GetActorLocation());
	TryFire(*Turret, *Target);
}

void AAITurretController::TryFire(ATurretPawn& Turret, const APawn& Target)
{
	const FVector ToTarget = Target.GetActorLocation() - Turret.GetAimOrigin();
	const FVector DesiredDirection = ToTarget.GetSafeNormal();

	// Compare the turret's current direction with the direction toward the target.
	// The dot product approaches 1 when both directions are aligned.
	// Cosine converts the angular tolerance into the equivalent dot-product threshold.
	const float AimDot = FVector::DotProduct(Turret.GetAimDirection(), DesiredDirection);
	const float MinAimDot = FMath::Cos(FMath::DegreesToRadians(AimTolerance));

	// The cannon component handles its own fire rate, timers and projectile spawning.
	// The controller only determines whether firing is currently permitted.
	if (!DesiredDirection.IsNearlyZero() && AimDot >= MinAimDot && CanTarget(Turret, Target))
	{
		Turret.BeginFire();
	}
	else
	{
		Turret.EndFire();
	}
}

APawn* AAITurretController::SelectTarget(const ATurretPawn& Turret) const
{
	const TSet<TWeakObjectPtr<APawn>>& PawnsInRange = Turret.GetPawnsInRange();

	// Keep the current target while it remains valid and visible.
	// This prevents the turret from constantly switching between nearby enemies.
	if (APawn* Target = CurrentTarget.Get(); IsValid(Target))
	{
		if (PawnsInRange.Contains(TWeakObjectPtr<APawn>(Target)) && CanTarget(Turret, *Target))
		{
			return Target;
		}
	}

	APawn* BestCandidate = nullptr;
	double BestDistanceSquared = TNumericLimits<double>::Max();

	// The pawn maintains this set through detection sphere overlap events.
	// No additional sphere queries are required during target selection.
	for (const TWeakObjectPtr<APawn>& WeakPawn : PawnsInRange)
	{
		APawn* Candidate = WeakPawn.Get();

		if (!IsValid(Candidate) || !CanTarget(Turret, *Candidate))
		{
			continue;
		}

		// Compare squared distances to avoid calculating square roots.
		// The closest valid hostile pawn becomes the next target.
		const double DistanceSquared = FVector::DistSquared(Turret.GetAimOrigin(), Candidate->GetActorLocation());

		if (DistanceSquared < BestDistanceSquared)
		{
			BestDistanceSquared = DistanceSquared;
			BestCandidate = Candidate;
		}
	}

	return BestCandidate;
}

bool AAITurretController::CanTarget(const ATurretPawn& Turret, const APawn& Candidate) const
{
	if (&Candidate == &Turret)
	{
		return false;
	}

	const AController* CandidateController = Candidate.GetController();
	const IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(CandidateController);

	// Only consider pawns whose controllers expose a valid Unreal team identity.
	if (!TeamAgent || TeamAgent->GetGenericTeamId() == FGenericTeamId::NoTeam)
	{
		return false;
	}

	// Let Unreal's team attitude system determine whether the candidate is hostile.
	if (GetTeamAttitudeTowards(*CandidateController) != ETeamAttitude::Hostile)
	{
		return false;
	}

	if (const UHealthComponent* Health = Candidate.FindComponentByClass<UHealthComponent>())
	{
		if (Health->GetIsDead())
		{
			return false;
		}
	}

	// Ignore the candidate itself because we only want to detect obstacles
	// between the turret and its target, not collisions with the target.
	FCollisionQueryParams Params(SCENE_QUERY_STAT(TurretSight), false, &Turret);
	Params.AddIgnoredActor(&Candidate);

	return !GetWorld()->LineTraceTestByChannel(
		Turret.GetAimOrigin(),
		Candidate.GetActorLocation(),
		ECC_Visibility,
		Params
	);
}