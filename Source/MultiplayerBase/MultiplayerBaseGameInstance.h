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

	/** Tries to join what was typed (FR-2). A computer name is looked up first, without holding up the game. */
	void Join(const FString& Typed);

	const FString& GetStatus() const { return Status.Text; }

	/** What was last typed, so that a failed join does not mean typing it all again. */
	const FString& GetTypedAddress() const { return TypedAddress; }

private:
	/** Name is what was typed instead of the IP address, or empty. */
	void TravelTo(const FString& Ip, int32 Port, const FString& Name);

	void HandleNetworkFailure(
		UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& Error);
	void HandleTravelFailure(UWorld* World, ETravelFailure::Type Type, const FString& Error);

	FJoinStatus Status;
	FString TypedAddress;

	/** Goes up with every Host and Join, so that a lookup that answers late is ignored. */
	uint32 Attempt = 0;

	/** The address being joined, as told to the player; empty when the game was started with one on its command line. */
	FString Address;
};
