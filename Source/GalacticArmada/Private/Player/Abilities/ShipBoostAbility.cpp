#include "Player/Abilities/ShipBoostAbility.h"

#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GameplayTagContainer.h"

#include "Player/Attributes/BoostAttributeSet.h"
#include "Player/ShipMovementComponent.h"
#include "Player/ShipPawn.h"

namespace
{
	FGameplayTag GetBoostingTag()
	{
		return FGameplayTag::RequestGameplayTag(
			FName(TEXT("State.Movement.Boosting")));
	}
}

UShipBoostAbility::UShipBoostAbility()
{
	// Each ship maintains its own boost ability state.
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
}

void UShipBoostAbility::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	AShipPawn* Ship = ActorInfo
		                  ? Cast<AShipPawn>(ActorInfo->AvatarActor.Get())
		                  : nullptr;

	UAbilitySystemComponent* ASC = ActorInfo
		                               ? ActorInfo->AbilitySystemComponent.Get()
		                               : nullptr;

	// Validate the ship, its movement component, and the drain effect.
	if (!IsValid(Ship) ||
		!ASC ||
		!Ship->GetShipMovementComponent() ||
		!Ship->GetBoostDrainEffectClass())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Boost cannot start without energy.
	const float CurrentEnergy = ASC->GetNumericAttribute(
		UBoostAttributeSet::GetBoostEnergyAttribute());

	if (CurrentEnergy <= 0.0f)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Commit the ability before applying its effects.
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Prepare the periodic drain Gameplay Effect.
	const FGameplayEffectSpecHandle DrainSpec =
		ASC->MakeOutgoingSpec(
			Ship->GetBoostDrainEffectClass(),
			1.0f,
			ASC->MakeEffectContext());

	if (!DrainSpec.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Mark the ship as boosting.
	// GE_BoostRegen uses this tag to inhibit regeneration.
	ASC->AddLooseGameplayTag(GetBoostingTag());
	bBoostTagApplied = true;

	// Listen for changes to boost energy.
	EnergyChangedHandle =
		ASC->GetGameplayAttributeValueChangeDelegate(
			   UBoostAttributeSet::GetBoostEnergyAttribute())
		   .AddUObject(
			   this,
			   &UShipBoostAbility::OnBoostEnergyChanged);

	// Start draining energy through GAS.
	DrainEffectHandle =
		ASC->ApplyGameplayEffectSpecToSelf(*DrainSpec.Data.Get());

	if (!DrainEffectHandle.IsValid())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	// Activate boost movement.
	Ship->GetShipMovementComponent()->SetBoostEnabled(true);
}

void UShipBoostAbility::OnBoostEnergyChanged(
	const FOnAttributeChangeData& Data)
{
	// Ignore energy changes while energy remains available.
	if (Data.NewValue > 0.0f || !IsActive())
	{
		return;
	}

	// Energy depleted: terminate boost.
	K2_EndAbility();
}

void UShipBoostAbility::EndAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	bool bReplicateEndAbility,
	bool bWasCancelled)
{
	UAbilitySystemComponent* ASC = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;

	if (ASC)
	{
		// Remove the periodic energy drain effect.
		if (DrainEffectHandle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(DrainEffectHandle);
			DrainEffectHandle.Invalidate();
		}

		// Unsubscribe from energy attribute changes.
		if (EnergyChangedHandle.IsValid())
		{
			ASC->GetGameplayAttributeValueChangeDelegate(UBoostAttributeSet::GetBoostEnergyAttribute()).Remove(
				EnergyChangedHandle);
			EnergyChangedHandle.Reset();
		}

		// Removing the tag resumes energy regeneration.
		if (bBoostTagApplied)
		{
			ASC->RemoveLooseGameplayTag(GetBoostingTag());
			bBoostTagApplied = false;
		}
	}

	// Always disable boost movement when the ability ends.
	if (ActorInfo)
	{
		if (const AShipPawn* Ship = Cast<AShipPawn>(ActorInfo->AvatarActor.Get()))
		{
			if (UShipMovementComponent* Movement = Ship->GetShipMovementComponent())
			{
				Movement->SetBoostEnabled(false);
			}
		}
	}

	Super::EndAbility(
		Handle,
		ActorInfo,
		ActivationInfo,
		bReplicateEndAbility,
		bWasCancelled);
}
