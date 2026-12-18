#include "MultiplayerBaseHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/NetDriver.h"
#include "GameFramework/PlayerController.h"
#include "MultiplayerBase.h"
#include "MultiplayerBaseGameState.h"
#include "Rules/JoinRules.h"
#include "Rules/ScoreRules.h"
#include "SocketSubsystem.h"

void AMultiplayerBaseHUD::BeginPlay()
{
	Super::BeginPlay();

	// The start screen leaves the viewport taking input for its widgets only; it lasts past the map change.
	if (PlayerOwner)
	{
		PlayerOwner->SetInputMode(FInputModeGameOnly());
		PlayerOwner->SetShowMouseCursor(false);
	}

	UNetDriver* Driver = GetWorld()->GetNetDriver();
	ISocketSubsystem* Sockets = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (GetNetMode() != NM_ListenServer || !Driver || !Driver->GetLocalAddr() || !Sockets)
	{
		return;
	}

	TArray<TSharedPtr<FInternetAddr>> Adapters;
	Sockets->GetLocalAdapterAddresses(Adapters);
	TArray<FString> Addresses;
	for (const TSharedPtr<FInternetAddr>& Adapter : Adapters)
	{
		const FString Address = Adapter->ToString(false);
		// IPv4 only, and not the addresses that no other machine can reach.
		if (Adapter->GetProtocolType() == FNetworkProtocolTypes::IPv4 && !Address.StartsWith(TEXT("127.")) &&
			!Address.StartsWith(TEXT("169.254.")))
		{
			Addresses.AddUnique(Address);
		}
	}
	// The port the game really got: the next free one if the usual one was taken.
	HostLine = FJoinRules::HostLine(Addresses, Driver->GetLocalAddr()->GetPort());
	UE_LOG(LogMultiplayerBase, Log, TEXT("%s"), *HostLine);
}

void AMultiplayerBaseHUD::DrawHUD()
{
	Super::DrawHUD();

	const AMultiplayerBaseGameState* State = GetWorld()->GetGameState<AMultiplayerBaseGameState>();
	if (!State)
	{
		return;
	}
	const TArray<FScoreRules::FEntry> Entries =
		State->ScoreEntries(PlayerOwner ? PlayerOwner->PlayerState.Get() : nullptr);

	float Y = 30.0f;
	DrawText(FRoundRules::Status(State->Phase, State->SecondsLeft), FLinearColor::Yellow, 30.0f, Y,
		GEngine->GetMediumFont(), 1.5f);
	Y += 45.0f;
	for (const FString& Line : FScoreRules::Lines(Entries))
	{
		DrawText(Line, FLinearColor::White, 30.0f, Y, GEngine->GetMediumFont(), 1.5f);
		Y += 30.0f;
	}

	if (!HostLine.IsEmpty())
	{
		DrawText(HostLine, FLinearColor::White, 30.0f, Canvas->SizeY - 50.0f, GEngine->GetMediumFont(), 1.5f);
	}

	if (State->Phase == ERoundPhase::Results)
	{
		const FString Result = FScoreRules::Result(State->WinnerIds, Entries);
		float Width = 0.0f;
		float Height = 0.0f;
		GetTextSize(Result, Width, Height, GEngine->GetLargeFont(), 2.0f);
		DrawText(Result, FLinearColor::Yellow, (Canvas->SizeX - Width) / 2.0f, Canvas->SizeY / 3.0f,
			GEngine->GetLargeFont(), 2.0f);
	}
}
