#include "MultiplayerBaseGameMode.h"

#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "MultiplayerBase.h"
#include "MultiplayerBaseCharacter.h"
#include "Rules/SpawnRules.h"

AMultiplayerBaseGameMode::AMultiplayerBaseGameMode()
{
	DefaultPawnClass = AMultiplayerBaseCharacter::StaticClass();
}

AActor* AMultiplayerBaseGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<APlayerStart*> Starts;
	TArray<FVector> StartLocations;
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		Starts.Add(*It);
		StartLocations.Add(It->GetActorLocation());
	}

	TArray<FVector> PlayerLocations;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		PlayerLocations.Add(It->GetActorLocation());
	}

	const int32 Chosen = FSpawnRules::ChooseStart(StartLocations, PlayerLocations);
	return Starts.IsValidIndex(Chosen) ? Starts[Chosen] : Super::ChoosePlayerStart_Implementation(Player);
}

bool AMultiplayerBaseGameMode::ShouldSpawnAtStartSpot(AController* Player)
{
	// The engine picks a spot when a player logs in; choose again from where players are at spawn time.
	return false;
}

void AMultiplayerBaseGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);

	UE_LOG(LogMultiplayerBase, Log, TEXT("Spawned %s at %s"), *PlayerPawn->GetName(),
		*PlayerPawn->GetActorLocation().ToCompactString());
}
