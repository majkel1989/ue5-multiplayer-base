#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MultiplayerBaseInput.h"

#include "MultiplayerBaseCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
struct FInputActionValue;

/** The placeholder character: basic shapes, a third-person camera and the engine's own movement (D-6). */
UCLASS()
class AMultiplayerBaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AMultiplayerBaseCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Called by the host; every copy of the character then moves at this speed, in cm/s (FR-10.a). */
	void SetRunSpeed(float Speed);

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	/** A client predicts its own movement, so it needs the host's speed, not one of its own. */
	UFUNCTION()
	void OnRep_RunSpeed();

	UPROPERTY(ReplicatedUsing = OnRep_RunSpeed)
	float RunSpeed;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	FMultiplayerBaseInput Input;
};
