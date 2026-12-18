#include "MultiplayerBaseCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "MultiplayerBaseMovement.h"
#include "Net/UnrealNetwork.h"
#include "Rules/CameraRules.h"
#include "Rules/MatchSettings.h"
#include "UObject/ConstructorHelpers.h"

AMultiplayerBaseCharacter::AMultiplayerBaseCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMultiplayerBaseMovement>(CharacterMovementComponentName))
{
	// A pawn refuses to spawn on a taken spot by default; a player must never end up without one.
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	// The character faces the way it moves; the mouse turns only the camera.
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	RunSpeed = FMatchSettings().RunningSpeed * 100.0f;
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;

	// Engine shapes are 100 units across, so these scales match the capsule.
	const float Radius = GetCapsuleComponent()->GetUnscaledCapsuleRadius();
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));

	// The shapes hang off GetMesh(), which is what the engine smooths between network updates.
	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(GetMesh());
	Body->SetStaticMesh(Cylinder.Object);
	Body->SetRelativeScale3D(FVector(Radius / 50.0f, Radius / 50.0f, HalfHeight / 50.0f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Shows which way the player faces.
	UStaticMeshComponent* Visor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visor"));
	Visor->SetupAttachment(GetMesh());
	Visor->SetStaticMesh(Cube.Object);
	Visor->SetRelativeLocation(FVector(Radius, 0.0f, HalfHeight / 2.0f));
	Visor->SetRelativeScale3D(FVector(0.2f, 0.5f, 0.2f));
	Visor->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
	CameraArm->SetupAttachment(GetCapsuleComponent());
	ThirdPersonArmLocation = FVector(0.0f, 0.0f, HalfHeight / 2.0f);
	CameraDistance = FCameraRules::DefaultDistance;
	CameraArm->SetRelativeLocation(ThirdPersonArmLocation);
	CameraArm->TargetArmLength = CameraDistance;
	CameraArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraArm);
}

void AMultiplayerBaseCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMultiplayerBaseCharacter, RunSpeed);
	DOREPLIFETIME_CONDITION(AMultiplayerBaseCharacter, ActiveBoosts, COND_OwnerOnly);
}

void AMultiplayerBaseCharacter::SetRunSpeed(float Speed)
{
	RunSpeed = Speed;
	OnRep_RunSpeed();
}

void AMultiplayerBaseCharacter::OnRep_RunSpeed()
{
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

UMultiplayerBaseMovement* AMultiplayerBaseCharacter::GetBoostMovement() const
{
	return CastChecked<UMultiplayerBaseMovement>(GetCharacterMovement());
}

void AMultiplayerBaseCharacter::GrantBoost(EBoost Boost)
{
	Boosts.Grant(Boost);
	ApplyBoosts();
}

void AMultiplayerBaseCharacter::AdvanceBoosts(float DeltaSeconds)
{
	Boosts.Advance(DeltaSeconds);
	ApplyBoosts();
}

void AMultiplayerBaseCharacter::EndBoosts()
{
	Boosts.End();
	ApplyBoosts();
}

void AMultiplayerBaseCharacter::ApplyBoosts()
{
	ActiveBoosts = Boosts.Active();
	GetBoostMovement()->AllowBoosts(Boosts.Allowed());
	// A client's own moves say which boosts they use; every other character on the host follows the rules at once.
	if (GetRemoteRole() != ROLE_AutonomousProxy)
	{
		GetBoostMovement()->UseBoosts(ActiveBoosts);
	}
}

void AMultiplayerBaseCharacter::OnRep_ActiveBoosts()
{
	GetBoostMovement()->UseBoosts(ActiveBoosts);
}

void AMultiplayerBaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (!Input.Context)
	{
		Input = FMultiplayerBaseInput::Create(this);
	}

	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(Input.Context, 0);
		}
	}

	UEnhancedInputComponent* Enhanced = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Enhanced->BindAction(Input.Move, ETriggerEvent::Triggered, this, &AMultiplayerBaseCharacter::Move);
	Enhanced->BindAction(Input.Look, ETriggerEvent::Triggered, this, &AMultiplayerBaseCharacter::Look);
	Enhanced->BindAction(Input.Jump, ETriggerEvent::Started, this, &ACharacter::Jump);
	Enhanced->BindAction(Input.Jump, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Enhanced->BindAction(Input.Zoom, ETriggerEvent::Triggered, this, &AMultiplayerBaseCharacter::Zoom);
	Enhanced->BindAction(Input.ToggleView, ETriggerEvent::Started, this, &AMultiplayerBaseCharacter::ToggleView);
}

void AMultiplayerBaseCharacter::ZoomCamera(float WheelSteps)
{
	// In first-person there is no distance to change, and the chosen one must survive the visit.
	if (!bFirstPerson)
	{
		CameraDistance = FCameraRules::Zoom(CameraDistance, WheelSteps);
		CameraArm->TargetArmLength = CameraDistance;
	}
}

void AMultiplayerBaseCharacter::ToggleView()
{
	bFirstPerson = !bFirstPerson;
	CameraArm->TargetArmLength = bFirstPerson ? 0.0f : CameraDistance;
	CameraArm->SetRelativeLocation(bFirstPerson ? FVector(0.0f, 0.0f, BaseEyeHeight) : ThirdPersonArmLocation);

	// Hidden from this player's own camera only; the other players still see the body.
	for (UStaticMeshComponent* Shape : TInlineComponentArray<UStaticMeshComponent*>(this))
	{
		Shape->SetOwnerNoSee(bFirstPerson);
	}
}

void AMultiplayerBaseCharacter::Zoom(const FInputActionValue& Value)
{
	ZoomCamera(Value.Get<float>());
}

void AMultiplayerBaseCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotationMatrix Facing(FRotator(0.0, GetControlRotation().Yaw, 0.0));
	AddMovementInput(Facing.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Axis.X);
}

void AMultiplayerBaseCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}
