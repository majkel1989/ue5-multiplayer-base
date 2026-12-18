#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"

#include "MultiplayerBaseMovement.generated.h"

/**
 * The engine's movement with boosts (FR-12). A client hears about a boost later than the host starts or ends it.
 * If each side simply changed its speed when it knew, they would disagree for that moment and the player would be
 * pulled back. So every move a client sends says which boosts it was made with, and the host plays it the same
 * way, if it granted them.
 */
UCLASS()
class UMultiplayerBaseMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	/** The boosts the moves are made with from now on, as EBoost bits. */
	void UseBoosts(uint8 Boosts);
	uint8 BoostsInUse() const { return InUse; }

	/** On the host: the only boosts a client's move may use. */
	void AllowBoosts(uint8 Boosts) { Allowed = Boosts; }

	virtual float GetMaxSpeed() const override;
	virtual bool DoJump(bool bReplayingMoves, float DeltaTime) override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual bool ClientUpdatePositionAfterServerUpdate() override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

private:
	uint8 InUse = 0;
	uint8 Allowed = 0;
};
