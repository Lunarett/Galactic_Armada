
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffectTypes.h"
#include "ShipBoostAbility.generated.h"

/**
 * UShipBoostAbility
 * - Activates the ship's boost movement.
 * - Applies a periodic Gameplay Effect to drain boost energy.
 * - Inhibits energy regeneration while boosting.
 * - Automatically ends when energy reaches zero.
 * - Cleans up effects and delegates when cancelled or ended.
 */
UCLASS()
class GALACTICARMADA_API UShipBoostAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UShipBoostAbility();

protected:
	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		bool bReplicateEndAbility,
		bool bWasCancelled) override;

private:
	// Active periodic Gameplay Effect responsible for draining energy.
	FActiveGameplayEffectHandle DrainEffectHandle;

	// Subscription to boost energy attribute changes.
	FDelegateHandle EnergyChangedHandle;

	// Tracks whether this ability added the boosting tag.
	bool bBoostTagApplied = false;

	// Called whenever boost energy changes.
	void OnBoostEnergyChanged(const FOnAttributeChangeData& Data);
};