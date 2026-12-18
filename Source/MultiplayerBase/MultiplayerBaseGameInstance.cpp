#include "MultiplayerBaseGameInstance.h"

#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerBase.h"

namespace
{
	const TCHAR* const GameMap = TEXT("/Game/Maps/Arena");
}

void UMultiplayerBaseGameInstance::Init()
{
	Super::Init();
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UMultiplayerBaseGameInstance::HandleNetworkFailure);
		GEngine->OnTravelFailure().AddUObject(this, &UMultiplayerBaseGameInstance::HandleTravelFailure);
	}
}

void UMultiplayerBaseGameInstance::Shutdown()
{
	if (GEngine)
	{
		GEngine->OnNetworkFailure().RemoveAll(this);
		GEngine->OnTravelFailure().RemoveAll(this);
	}
	Super::Shutdown();
}

void UMultiplayerBaseGameInstance::Host()
{
	Status.Clear();
	UGameplayStatics::OpenLevel(this, FName(GameMap), true, TEXT("listen"));
}

void UMultiplayerBaseGameInstance::Join(const FString& Typed)
{
	TypedAddress = Typed;
	if (!FJoinRules::ParseAddress(Typed, Address))
	{
		Status.Refused();
		return;
	}
	if (APlayerController* Player = GetFirstLocalPlayerController())
	{
		Status.Joining(Address);
		Player->ClientTravel(Address, TRAVEL_Absolute);
	}
}

void UMultiplayerBaseGameInstance::HandleNetworkFailure(
	UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type Type, const FString& Error)
{
	// A host also hears of every client that drops; only the joining side has something to tell its player.
	if ((World && World->GetGameInstance() != this) || (NetDriver && NetDriver->GetNetMode() != NM_Client))
	{
		return;
	}
	// The driver keeps the pending name until the host has let us in.
	const bool bJoining = !NetDriver || NetDriver->NetDriverName == NAME_PendingNetDriver;
	const FString Target = Address.IsEmpty() ? FString(TEXT("the host")) : Address;
	Status.Failed(FJoinRules::FailureMessage(Type, Error, bJoining, Target));
	UE_LOG(LogMultiplayerBase, Log, TEXT("Start screen: %s"), *Status.Text);
}

void UMultiplayerBaseGameInstance::HandleTravelFailure(
	UWorld* World, ETravelFailure::Type Type, const FString& Error)
{
	if (World && World->GetGameInstance() != this)
	{
		return;
	}
	Status.Failed(Address.IsEmpty()
			? FString(TEXT("Could not join."))
			: FString::Printf(TEXT("Could not join %s. Check the address."), *Address));
	UE_LOG(LogMultiplayerBase, Log, TEXT("Start screen: %s (%s)"), *Status.Text, *Error);
}
