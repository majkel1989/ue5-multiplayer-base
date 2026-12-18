#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Rules/BoostRules.h"
#include "Rules/MatchSettings.h"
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

	/** The host's own, from its config file. */
	FMatchSettings Settings;

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
	virtual void StartPlay() override;

	virtual void Tick(float DeltaSeconds) override;

	/** Keeps the score of whoever leaves while a round is on (FR-9.a). */
	virtual void Logout(AController* Exiting) override;

	/** Reads the match settings and applies them, before anyone comes in (FR-10). */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/** Places one pickup on a free spot and listens for who touches it. Null when no spot is free. */
	AMultiplayerBasePickup* SpawnPickup(EBoost Boost = EBoost::None);

	/** Moves the round on and tells every player where it stands. */
	void AdvanceRound(float DeltaSeconds, int32 Players);

protected:
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;

private:
	/** The only place a point is given (FR-5). */
	void HandlePickupTouched(AMultiplayerBasePickup* Pickup, APawn* Pawn);

	void StartRound();
	void MovePickup(AMultiplayerBasePickup* Pickup);

	/** Where pickups can lie: the map's Target Points, or built-in places when it has none. */
	TArray<FVector> PickupSpots() const;

	/**
	 * A spot without a pickup, away from the players and from Avoid; a high one first if bMayBeHigh.
	 * False when there is none.
	 */
	bool FindFreeSpot(TArray<FVector> Avoid, bool bMayBeHigh, FVector& OutSpot) const;

	FRoundRules Round;
};
