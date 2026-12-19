#include "MultiplayerBaseGameInstance.h"

#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "IPAddress.h"
#include "Kismet/GameplayStatics.h"
#include "MultiplayerBase.h"
#include "SocketSubsystem.h"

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
	++Attempt;
	Status.Clear();
	UGameplayStatics::OpenLevel(this, FName(GameMap), true, TEXT("listen"));
}

void UMultiplayerBaseGameInstance::Join(const FString& Typed)
{
	const uint32 ThisAttempt = ++Attempt;
	TypedAddress = Typed;
	FJoinAddress Target;
	if (!FJoinRules::ParseAddress(Typed, Target))
	{
		Status.Refused();
		return;
	}
	if (!Target.bIsName)
	{
		TravelTo(Target.Host, Target.Port, FString());
		return;
	}

	Status.LookingFor(Target.Host);
	const TWeakObjectPtr<UMultiplayerBaseGameInstance> WeakThis(this);
	ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)
		->GetAddressInfoAsync(
			[WeakThis, ThisAttempt, Target](FAddressInfoResult Found)
			{
				// This runs on a worker thread: take the text and go back to the game's own.
				const FString Ip = Found.Results.IsEmpty() ? FString() : Found.Results[0].Address->ToString(false);
				AsyncTask(ENamedThreads::GameThread,
					[WeakThis, ThisAttempt, Target, Ip]()
					{
						UMultiplayerBaseGameInstance* Game = WeakThis.Get();
						if (!Game || Game->Attempt != ThisAttempt)
						{
							return;
						}
						if (Ip.IsEmpty())
						{
							Game->Status.NotFound(Target.Host);
							UE_LOG(LogMultiplayerBase, Log, TEXT("Start screen: %s"), *Game->Status.Text);
							return;
						}
						Game->TravelTo(Ip, Target.Port, Target.Host);
					});
			},
			*Target.Host, nullptr, EAddressInfoFlags::Default, FNetworkProtocolTypes::IPv4);
}

void UMultiplayerBaseGameInstance::TravelTo(const FString& Ip, int32 Port, const FString& Name)
{
	if (APlayerController* Player = GetFirstLocalPlayerController())
	{
		const FString Url = FString::Printf(TEXT("%s:%d"), *Ip, Port);
		Address = Name.IsEmpty() ? Url : FString::Printf(TEXT("%s (%s)"), *Name, *Url);
		Status.Joining(Address);
		Player->ClientTravel(Url, TRAVEL_Absolute);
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
