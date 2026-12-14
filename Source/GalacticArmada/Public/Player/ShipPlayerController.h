#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputSubsystemInterface.h"
#include "GameFramework/PlayerController.h"
#include "GenericTeamAgentInterface.h"
#include "ShipPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AShipPawn;

/*
 * AShipPlayerController
 * - Handles player input controlling ShipPawn
 */
UCLASS(Abstract)
class GALACTICARMADA_API AShipPlayerController : public APlayerController, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	AShipPlayerController();

	virtual FGenericTeamId GetGenericTeamId() const override;

protected:
	// Input
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	UInputMappingContext* ShipInputMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* ThrottleInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* RollInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* PitchInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* YawInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* PrimaryFireInputAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* SecondaryFireInputAction;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Actions")
	UInputAction* BoostInputAction;

private:
	UPROPERTY()
	AShipPawn* ShipPawn = nullptr;

protected:
	virtual void SetupInputComponent() override;
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	// Input - Locomotion
	void HandleThrottleInput(const FInputActionValue& Value);
	void HandleRollInput(const FInputActionValue& Value);
	void HandlePitchInput(const FInputActionValue& Value);
	void HandleYawInput(const FInputActionValue& Value);

	// Input - Boost
	void HandleBeginBoostInput(const FInputActionValue& Value);
	void HandleEndBoostInput(const FInputActionValue& Value);
	
	// Input - Fire
	void HandleBeginPrimaryFireInput();
	void HandleEndPrimaryFireInput();
	void HandleBeginSecondaryFireInput();
	void HandleEndSecondaryFireInput();
};
