
#include "AI/TurretPawn.h"
#include "NiagaraFunctionLibrary.h"
#include "AI/AITurretController.h"
#include "Components/CannonComponent.h"
#include "Components/HealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"

ATurretPawn::ATurretPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	
	AIControllerClass = AAITurretController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	TurretSkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TurretMesh"));
	SetRootComponent(TurretSkeletalMesh);

	CannonComponent = CreateDefaultSubobject<UCannonComponent>(TEXT("Cannon"));
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));

	TargetDetectionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("TargetDetectionSphere"));
	TargetDetectionSphere->SetupAttachment(TurretSkeletalMesh);
	TargetDetectionSphere->InitSphereRadius(DetectionRadius);
	TargetDetectionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TargetDetectionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	TargetDetectionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TargetDetectionSphere->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Overlap);
	TargetDetectionSphere->SetGenerateOverlapEvents(true);
}

void ATurretPawn::BeginPlay()
{
	Super::BeginPlay();

	if (HealthComponent)
	{
		HealthComponent->OnDeath.AddDynamic(this, &ATurretPawn::HandleDeath);
	}

	if (TargetDetectionSphere)
	{
		TargetDetectionSphere->SetSphereRadius(DetectionRadius);
		TargetDetectionSphere->OnComponentBeginOverlap.AddDynamic(this, &ATurretPawn::OnDetectionBeginOverlap);
		TargetDetectionSphere->OnComponentEndOverlap.AddDynamic(this, &ATurretPawn::OnDetectionEndOverlap);

		TArray<AActor*> OverlappingActors;
		TargetDetectionSphere->GetOverlappingActors(OverlappingActors, APawn::StaticClass());

		for (AActor* Actor : OverlappingActors)
		{
			if (APawn* Pawn = Cast<APawn>(Actor); IsValid(Pawn) && Pawn != this)
			{
				PawnsInRange.Add(Pawn);
			}
		}
	}
}

void ATurretPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	switch (CurrentTurretState)
	{
		case ETurretState::Idle:
			UpdateTurretIdleRotation(DeltaTime);
			break;
		case ETurretState::Aiming:
			UpdateTurretAimRotation(DeltaTime);
			break;
		default:
			break;
	}
}

void ATurretPawn::SetAimLocation(const FVector& AimLocation)
{
	DesiredAimLocation = AimLocation;
	CurrentTurretState = ETurretState::Aiming;
}

void ATurretPawn::ClearAim()
{
	CurrentTurretState = ETurretState::Idle;
}

void ATurretPawn::BeginFire()
{
	if (CannonComponent)
	{
		// Hard code 0 because we use only 1 cannon on the turret
		// Only if turret uses more than 1 type of cannons then the value would change...
		CannonComponent->BeginCannonFire(0);
	}
}

void ATurretPawn::EndFire()
{
	if (CannonComponent)
	{
		CannonComponent->EndCannonFire(0);
	}
}

FVector ATurretPawn::GetAimOrigin() const
{
	return TurretSkeletalMesh->GetComponentLocation();
}

FVector ATurretPawn::GetAimDirection() const
{
	return GetActorQuat().RotateVector(FRotator(AimPitch, AimYaw, 0.0f).Vector());
}

void ATurretPawn::UpdateTurretIdleRotation(const float DeltaTime)
{
	AimYaw = FRotator::NormalizeAxis(AimYaw + IdleYawSpeed * DeltaTime);
	AimPitch = FMath::FInterpConstantTo(AimPitch, IdlePitchAngle, DeltaTime, IdlePitchAlignmentSpeed);
}

void ATurretPawn::UpdateTurretAimRotation(const float DeltaTime)
{
	const FVector LocalAim = GetActorTransform().InverseTransformVectorNoScale(
		DesiredAimLocation - GetAimOrigin());
	const FRotator DesiredRotation = LocalAim.Rotation();

	const float YawDelta = FMath::FindDeltaAngleDegrees(AimYaw, DesiredRotation.Yaw);
	const float Pitch = FMath::Clamp(DesiredRotation.Pitch, FMath::Min(AimMinPitch, AimMaxPitch),
									FMath::Max(AimMinPitch, AimMaxPitch));

	// Apply calculated rotation to animation data
	AimYaw = FRotator::NormalizeAxis(FMath::FInterpConstantTo(AimYaw, AimYaw + YawDelta, DeltaTime, AimYawSpeed));
	AimPitch = FMath::FInterpConstantTo(AimPitch, Pitch, DeltaTime, AimPitchSpeed);
}

void ATurretPawn::OnDetectionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                          UPrimitiveComponent* OtherComp, int32 OtherBodyIndex,
                                          bool bFromSweep, const FHitResult& SweepResult)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor); IsValid(Pawn) && Pawn != this)
	{
		PawnsInRange.Add(Pawn);
	}
}

void ATurretPawn::OnDetectionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                        UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APawn* Pawn = Cast<APawn>(OtherActor))
	{
		if (!TargetDetectionSphere->IsOverlappingActor(Pawn))
		{
			PawnsInRange.Remove(Pawn);
		}
	}
}

void ATurretPawn::HandleDeath(AActor* DeadActor, AController* InstigatedBy, AActor* DamageCauser)
{
	EndFire();
	ClearAim();

	if (DeathEffect != nullptr)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), DeathEffect, GetActorLocation(),
													   GetActorRotation());
	}

	Destroy();
}
