#include "MultiplayerBaseHUD.h"

#include "Engine/Engine.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Rules/ScoreRules.h"

void AMultiplayerBaseHUD::DrawHUD()
{
	Super::DrawHUD();

	const AGameStateBase* GameState = GetWorld()->GetGameState();
	if (!GameState)
	{
		return;
	}

	TArray<FScoreRules::FEntry> Entries;
	for (const APlayerState* Player : GameState->PlayerArray)
	{
		if (Player)
		{
			const bool bIsViewer = PlayerOwner && PlayerOwner->PlayerState == Player;
			Entries.Add({Player->GetPlayerId(), FMath::RoundToInt32(Player->GetScore()), bIsViewer});
		}
	}

	float Y = 30.0f;
	for (const FString& Line : FScoreRules::Lines(MoveTemp(Entries)))
	{
		DrawText(Line, FLinearColor::White, 30.0f, Y, GEngine->GetMediumFont(), 1.5f);
		Y += 30.0f;
	}
}
