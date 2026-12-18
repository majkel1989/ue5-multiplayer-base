#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/BoostRules.h"

#include "MultiplayerBasePickup.generated.h"

class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Something to collect. The host moves it; clients only see where it is (D-5). */
UCLASS()
class AMultiplayerBasePickup : public AActor
{
	GENERATED_BODY()

public:
	AMultiplayerBasePickup();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Called by the host; every copy then shows what it gives, by shape as well as colour (FR-12.d). */
	void SetBoost(EBoost NewBoost);
	EBoost GetBoost() const { return Boost; }

	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnTouched, AMultiplayerBasePickup*, APawn*);

	/** Fires on the host only. */
	FOnTouched OnTouched;

	/** Whether the pawn reaches the pickup where it lies now. */
	bool IsTouching(const APawn& Pawn) const;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Touch;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Shape;

	UFUNCTION()
	void OnRep_Boost();

	UPROPERTY(ReplicatedUsing = OnRep_Boost)
	EBoost Boost = EBoost::None;

	UPROPERTY()
	TObjectPtr<UStaticMesh> SpeedShape;

	UPROPERTY()
	TObjectPtr<UStaticMesh> JumpShape;
};
