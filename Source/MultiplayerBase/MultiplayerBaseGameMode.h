#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "MultiplayerBaseGameMode.generated.h"

/** The host's rules. It exists only on the server (D-5). */
UCLASS()
class AMultiplayerBaseGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMultiplayerBaseGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;

protected:
	virtual bool ShouldSpawnAtStartSpot(AController* Player) override;
};
