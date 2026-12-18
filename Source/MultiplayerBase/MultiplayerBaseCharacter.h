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

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USpringArmComponent> CameraArm;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(Transient)
	FMultiplayerBaseInput Input;
};
