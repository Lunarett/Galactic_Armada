#include "Player/ShipPlayerState.h"

void AShipPlayerState::AddKill()
{
	++Kills;
}

void AShipPlayerState::AddDeath()
{
	++Deaths;
}

void AShipPlayerState::SetTeamID(const FGenericTeamId& InTeamID)
{
	TeamID = InTeamID.GetId();
}