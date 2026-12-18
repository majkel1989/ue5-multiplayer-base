#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"

#include "MultiplayerBaseHUD.generated.h"

/** The scores as plain text. It only shows what the host reported. */
UCLASS()
class AMultiplayerBaseHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	virtual void BeginPlay() override;

private:
	/** On the host's screen only: what the others type to join (FR-1.b). Empty elsewhere. */
	FString HostLine;
};
