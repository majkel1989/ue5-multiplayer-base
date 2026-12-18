#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MultiplayerBaseInput.h"
#include "Rules/BoostRules.h"

#include "MultiplayerBaseCharacter.generated.h"

class UCameraComponent;
class UMultiplayerBaseMovement;
class USpringArmComponent;
struct FInputActionValue;

/** The placeholder character: basic shapes, a third-person camera and the engine's own movement (D-6). */
UCLASS()
class AMultiplayerBaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMultiplayerBaseCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Called by the host; every copy of the character then moves at this speed, in cm/s (FR-10.a). */
	void SetRunSpeed(float Speed);

	/** Called by the host only (FR-12.c). Time runs through AdvanceBoosts; EndBoosts stops every boost at once. */
	void GrantBoost(EBoost Boost);
	void AdvanceBoosts(float DeltaSeconds);
	void EndBoosts();

	UMultiplayerBaseMovement* GetBoostMovement() const;

	/** This player's own camera, never sent to the host (FR-11). Positive steps come nearer. */
	void ZoomCamera(float WheelSteps);
	void ToggleView();

private:
	void Zoom(const FInputActionValue& Value);
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	/** A client predicts its own movement, so it needs the host's speed, not one of its own. */
	UFUNCTION()
	void OnRep_RunSpeed();

	UPROPERTY(ReplicatedUsing = OnRep_RunSpeed)
	float RunSpeed;

	/** Passes what the host's rules say on to the movement and to the player's own game. */
	void ApplyBoosts();

	UFUNCTION()
	void OnRep_ActiveBoosts();

	/** The boosts that are on, as EBoost bits. */
	UPROPERTY(ReplicatedUsing = OnRep_ActiveBoosts)
	uint8 ActiveBoosts = 0;

	/** Kept on the host only. */
	FBoostRules Boosts;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	/** Where the camera arm starts in third-person, relative to the capsule. */
	FVector ThirdPersonArmLocation;
	/** The third-person distance, kept while in first-person. */
	float CameraDistance;
	bool bFirstPerson = false;

	UPROPERTY(Transient)
	FMultiplayerBaseInput Input;
};
