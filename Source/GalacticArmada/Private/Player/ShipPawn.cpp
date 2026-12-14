#include "Player/ShipPawn.h"
#include "AbilitySystemComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Abilities/GameplayAbility.h"
#include "Camera/CameraComponent.h"
#include "Components/CannonComponent.h"
#include "Components/HealthComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/Attributes/BoostAttributeSet.h"
#include "Player/ShipMovementComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogShipPawn, Log, All)

AShipPawn::AShipPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	// Set AI Controller
	// TODO: When you implement the AI uncomment this line
	//AIControllerClass = AShipAIController::StaticClass();

	// Initialize Ship Mesh
	ShipMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ShipMesh"));
	ShipMesh->SetSimulatePhysics(true);
	ShipMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ShipMesh->SetCollisionObjectType(ECC_Vehicle);
	ShipMesh->OnComponentHit.AddDynamic(this, &AShipPawn::OnShipCollision);
	SetRootComponent(ShipMesh);

	// Initialize Spring Arm
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 2000.0f;
	SpringArm->bEnableCameraRotationLag = true;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 5.0f;
	SpringArm->CameraRotationLagSpeed = 10.0f;

	// Initialize Camera Component
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComponent->SetupAttachment(SpringArm);

	// Initialize Ship Movement Component
	ShipMovementComponent = CreateDefaultSubobject<UShipMovementComponent>(TEXT("ShipMovement"));

	// Initialize Cannon Component
	CannonComponent = CreateDefaultSubobject<UCannonComponent>(TEXT("Cannon"));

	// Initialize Health Component
	HealthComponent = CreateDefaultSubobject<UHealthComponent>(TEXT("Health"));
	HealthComponent->SetMaxHealth(100.0f);
	HealthComponent->OnDeath.AddDynamic(this, &AShipPawn::OnPawnDied);

	// Initialize Gameplay System Ability Component
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));

	// Initialize Boost Attribute Set
	BoostAttributeSet = CreateDefaultSubobject<UBoostAttributeSet>(TEXT("BoostAttributeSet"));
}

void AShipPawn::BeginPlay()
{
	Super::BeginPlay();

	// The ship owns its abilities and is also the actor executing them.
	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	// Grant the configured boost ability to the ship.
	if (BoostAbilityClass)
	{
		AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(BoostAbilityClass, 1));
	}

	// Apply boost regeneration gameplay effect
	if (BoostRegenerationEffectClass)
	{
		const FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
		const FGameplayEffectSpecHandle EffectSpec = AbilitySystemComponent->MakeOutgoingSpec(
													 BoostRegenerationEffectClass, 1.0f, EffectContext);

		if (EffectSpec.IsValid())
		{
			AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*EffectSpec.Data.Get());
		}
	}
}

UAbilitySystemComponent* AShipPawn::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AShipPawn::SetThrottle(const float InThrottle)
{
	if (ShipMovementComponent)
	{
		ShipMovementComponent->SetThrottleInput(InThrottle);
	}
}

void AShipPawn::SetRoll(const float InRoll)
{
	if (ShipMovementComponent)
	{
		ShipMovementComponent->SetRollInput(InRoll);
	}
}

void AShipPawn::SetPitch(const float InPitch)
{
	if (ShipMovementComponent)
	{
		ShipMovementComponent->SetPitchInput(InPitch);
	}
}

void AShipPawn::SetYaw(const float InYaw)
{
	if (ShipMovementComponent)
	{
		ShipMovementComponent->SetYawInput(InYaw);
	}
}

void AShipPawn::BeginBoost()
{
	if (AbilitySystemComponent && BoostAbilityClass)
	{
		// Activate the ship's boost ability through GAS.
		AbilitySystemComponent->TryActivateAbilityByClass(BoostAbilityClass);
	}
}

void AShipPawn::EndBoost()
{
	if (AbilitySystemComponent && BoostAbilityClass)
	{
		// Cancel the boost ability when boosting is no longer requested.
		AbilitySystemComponent->CancelAbility(BoostAbilityClass->GetDefaultObject<UGameplayAbility>());
	}
}

void AShipPawn::BeginPrimaryFire()
{
	if (CannonComponent)
	{
		CannonComponent->BeginCannonFire(0);
	}
}

void AShipPawn::BeginSecondaryFire()
{
	if (CannonComponent)
	{
		CannonComponent->BeginCannonFire(1);
	}
}

void AShipPawn::EndPrimaryFire()
{
	if (CannonComponent)
	{
		CannonComponent->EndCannonFire(0);
	}
}

void AShipPawn::EndSecondaryFire()
{
	if (CannonComponent)
	{
		CannonComponent->EndCannonFire(1);
	}
}

void AShipPawn::ClearCollisionCooldown()
{
	bIsCollisionCooldown = false;
	CollisionCooldownTimerHandle.Invalidate();
}

void AShipPawn::OnShipCollision(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                FVector NormalImpulse, const FHitResult& Hit)
{
	if (bIsCollisionCooldown)
	{
		return;
	}

	if (IsValid(OtherActor) && OtherActor != this)
	{
		const float Speed = FVector::DotProduct(GetVelocity(), GetActorForwardVector());
		const float Damage = FMath::GetMappedRangeValueClamped(
			FVector2D(ShipMovementComponent->GetShipMinSpeed(), ShipMovementComponent->GetMaxSpeed()),
			FVector2D((HealthComponent->GetMaxHealth() / 2.0f), HealthComponent->GetMaxHealth()), Speed);

		// Apply Damage To Self
		if (Damage > 0)
		{
			UGameplayStatics::ApplyPointDamage(this, Damage, GetActorLocation(), Hit, GetController(), this, nullptr);
		}

		// Spawn Impact Particle Effects
		if (CollisionImpactParticleEffect)
		{
			if (UNiagaraComponent* SpawnedImpactEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				this, CollisionImpactParticleEffect, Hit.ImpactPoint, Hit.ImpactNormal.Rotation()))
			{
				SpawnedImpactEffect->SetAutoDestroy(true);
			}
		}

		// Play Camera Shake
		if (ImpactCameraShake)
		{
			UGameplayStatics::PlayWorldCameraShake(this, ImpactCameraShake, Hit.ImpactPoint, 0.0f, 5000.0f);
		}

		// Begin Cooldown - Cool down is to avoid super fast spam when colliding with something (i.e: Wall)
		bIsCollisionCooldown = true;
		GetWorld()->GetTimerManager().SetTimer(CollisionCooldownTimerHandle, this, &AShipPawn::ClearCollisionCooldown,
		                                       0.3f, false);
	}
}

void AShipPawn::OnPawnDied(AActor* DeadActor, AController* KillerController, AActor* DamageCauser)
{
	if (ExplosionParticleEffect)
	{
		if (UNiagaraComponent* SpawnedExplosionEffect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			this, ExplosionParticleEffect, GetActorLocation(), GetActorRotation()))
		{
			SpawnedExplosionEffect->SetAutoDestroy(true);
		}
	}

	Destroy();
}
