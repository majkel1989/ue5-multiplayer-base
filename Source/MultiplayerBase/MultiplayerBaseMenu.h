#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"

#include "MultiplayerBaseMenu.generated.h"

class SEditableTextBox;
class SWidget;

/** The start screen's rules: no character and no round, only the screen. */
UCLASS()
class AMultiplayerBaseMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMultiplayerBaseMenuGameMode();
};

/** Host, or type an address and join. */
UCLASS()
class AMultiplayerBaseMenuHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	TSharedPtr<SWidget> Screen;
	TSharedPtr<SEditableTextBox> AddressBox;
};
