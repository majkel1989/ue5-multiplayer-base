#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

#include "MultiplayerBasePickup.generated.h"

class USphereComponent;

/** Something to collect. The host moves it; clients only see where it is (D-5). */
UCLASS()
class AMultiplayerBasePickup : public AActor
{
	GENERATED_BODY()

public:
	AMultiplayerBasePickup();

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTouched, AMultiplayerBasePickup*, APawn*);

	/** Fires on the host only. */
	FOnTouched OnTouched;

	/** Whether the pawn reaches the pickup where it lies now. */
	bool IsTouching(const APawn& Pawn) const;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Touch;
};
