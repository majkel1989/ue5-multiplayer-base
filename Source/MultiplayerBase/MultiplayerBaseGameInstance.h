#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Rules/JoinRules.h"

#include "MultiplayerBaseGameInstance.generated.h"

class UNetDriver;

/** Lives from start to quit, so it can tell the start screen why the player is back on it. */
UCLASS()
class UMultiplayerBaseGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	/** Loads the map and lets others join (FR-1). */
	void Host();

	/** Tries to join what was typed (FR-2). */
	void Join(const FString& Typed);

	const FString& GetStatus() const { return Status.Text; }

	/** What was last typed, so that a failed join does not mean typing it all again. */
	const FString& GetTypedAddress() const { return TypedAddress; }

private:
	void HandleNetworkFailure(
		UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);

	FJoinStatus Status;
	FString TypedAddress;

	/** The address being joined; empty when the game was started with one on its command line. */
	FString Address;
};
