#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Rules/RoundRules.h"

#include "MultiplayerBaseGameMode.generated.h"

class AMultiplayerBasePickup;

/** The host's rules. It exists only on the server (D-5). */
UCLASS()
class AMultiplayerBaseGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMultiplayerBaseGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
	virtual void StartPlay() override;

	virtual void Tick(float DeltaSeconds) override;

	/** Places the prototype's one pickup and listens for who touches it. */
	AMultiplayerBasePickup* SpawnPickup();

	/** Moves the round on and tells every player where it stands. */
	void AdvanceRound(float DeltaSeconds, int32 Players);

protected:
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;

private:
	/** The only place a point is given (FR-5). */
	void HandlePickupTouched(AMultiplayerBasePickup* Pickup, APawn* Pawn);

	void StartRound();
	void MovePickup(AMultiplayerBasePickup* Pickup);

	FRoundRules Round;
};
