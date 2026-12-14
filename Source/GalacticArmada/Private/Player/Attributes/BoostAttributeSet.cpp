#include "Player/Attributes/BoostAttributeSet.h"

#include "GameplayEffectExtension.h"

UBoostAttributeSet::UBoostAttributeSet()
{
	InitMaxBoostEnergy(5.0f);
	InitBoostEnergy(5.0f);
}

void UBoostAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	
	if (Attribute == GetBoostEnergyAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.0f, GetMaxBoostEnergy());
	}
	else if (Attribute == GetMaxBoostEnergyAttribute())
	{
		NewValue = FMath::Max(0.0f, NewValue);
	}
}

void UBoostAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);
	
	if (Data.EvaluatedData.Attribute == GetBoostEnergyAttribute())
	{
		SetBoostEnergy(FMath::Clamp(
			GetBoostEnergy(), 0.0f, GetMaxBoostEnergy()));
	}
	else if (Data.EvaluatedData.Attribute == GetMaxBoostEnergyAttribute())
	{
		SetMaxBoostEnergy(FMath::Max(0.0f, GetMaxBoostEnergy()));

		SetBoostEnergy(FMath::Clamp(
			GetBoostEnergy(), 0.0f, GetMaxBoostEnergy()));
	}
}