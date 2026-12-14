#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "BoostAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * UBoostAttributeSet
 * - Stores boost energy attributes used by the Gameplay Ability System
 * - Tracks current and maximum boost energy
 * - Provides attribute accessors for Gameplay Abilities and Gameplay Effects
 */
UCLASS()
class GALACTICARMADA_API UBoostAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UBoostAttributeSet();

	ATTRIBUTE_ACCESSORS(UBoostAttributeSet, BoostEnergy)
	ATTRIBUTE_ACCESSORS(UBoostAttributeSet, MaxBoostEnergy)

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Boost")
	FGameplayAttributeData BoostEnergy;

	UPROPERTY(BlueprintReadOnly, Category = "Attributes|Boost")
	FGameplayAttributeData MaxBoostEnergy;

public:
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;
};