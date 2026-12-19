#include "MultiplayerBaseMenu.h"

#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "MultiplayerBaseGameInstance.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

AMultiplayerBaseMenuGameMode::AMultiplayerBaseMenuGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = AMultiplayerBaseMenuHUD::StaticClass();
}

void AMultiplayerBaseMenuHUD::BeginPlay()
{
	Super::BeginPlay();

	UMultiplayerBaseGameInstance* Game = GetGameInstance<UMultiplayerBaseGameInstance>();
	if (!Game || !PlayerOwner || !GEngine->GameViewport)
	{
		return;
	}
	const TWeakObjectPtr<UMultiplayerBaseGameInstance> WeakGame(Game);

	const auto Label = [](const TCHAR* Text, int32 Size) {
		return SNew(STextBlock)
			.Text(FText::FromString(Text))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", Size))
			.Justification(ETextJustify::Center);
	};
	const auto Join = [this, WeakGame]() {
		if (WeakGame.IsValid() && AddressBox)
		{
			WeakGame->Join(AddressBox->GetText().ToString());
		}
	};

	SAssignNew(AddressBox, SEditableTextBox)
		.Text(FText::FromString(Game->GetTypedAddress()))
		.HintText(FText::FromString(TEXT("Host's address or computer name, such as 192.168.1.20")))
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
		.OnTextCommitted_Lambda([Join](const FText&, ETextCommit::Type How) {
			if (How == ETextCommit::OnEnter)
			{
				Join();
			}
		});

	Screen =
		SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
				[SNew(SBox).WidthOverride(520.0f)
						[SNew(SVerticalBox) +
							SVerticalBox::Slot().AutoHeight().Padding(8)[Label(TEXT("MultiplayerBase"), 32)] +
							SVerticalBox::Slot().AutoHeight().Padding(8)
								[SNew(SButton)
										.HAlign(HAlign_Center)
										.OnClicked_Lambda([WeakGame]() {
											if (WeakGame.IsValid())
											{
												WeakGame->Host();
											}
											return FReply::Handled();
										})[Label(TEXT("Host"), 20)]] +
							SVerticalBox::Slot().AutoHeight().Padding(8, 24, 8, 8)[AddressBox.ToSharedRef()] +
							SVerticalBox::Slot().AutoHeight().Padding(8)
								[SNew(SButton)
										.HAlign(HAlign_Center)
										.OnClicked_Lambda([Join]() {
											Join();
											return FReply::Handled();
										})[Label(TEXT("Join"), 20)]] +
							SVerticalBox::Slot().AutoHeight().Padding(8)
								[SNew(STextBlock)
										.AutoWrapText(true)
										.Justification(ETextJustify::Center)
										.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
										.ColorAndOpacity(FLinearColor::Yellow)
										.Text_Lambda([WeakGame]() {
											return FText::FromString(
												WeakGame.IsValid() ? WeakGame->GetStatus() : FString());
										})]]];

	GEngine->GameViewport->AddViewportWidgetContent(Screen.ToSharedRef());

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(AddressBox);
	PlayerOwner->SetInputMode(Mode);
	PlayerOwner->SetShowMouseCursor(true);
}

void AMultiplayerBaseMenuHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// The viewport outlives the map, so the screen has to be taken down by hand.
	if (Screen && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Screen.ToSharedRef());
	}
	Screen.Reset();
	AddressBox.Reset();

	Super::EndPlay(EndPlayReason);
}
