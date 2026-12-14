#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "GenericTeamAgentInterface.h"
#include "ShipPlayerState.generated.h"

/*
 * AShipPlayerState
 * - Tracks player kills and deaths
 * - Stores the player's team identity
 */
UCLASS()
class GALACTICARMADA_API AShipPlayerState : public APlayerState
{
	GENERATED_BODY()

private:
	UPROPERTY()
	int32 Kills = 0;

	UPROPERTY()
	int32 Deaths = 0;

	// FGenericTeamId is represented internally as an 8-bit identifier.
	UPROPERTY()
	uint8 TeamID = FGenericTeamId::NoTeam.GetId();

public:
	void AddKill();
	void AddDeath();
	void SetTeamID(const FGenericTeamId& InTeamID);

	FORCEINLINE int32 GetKills() const { return Kills; }
	FORCEINLINE int32 GetDeaths() const { return Deaths; }
	FORCEINLINE FGenericTeamId GetTeamID() const { return FGenericTeamId(TeamID); }
};