#include "MultiplayerBasePickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AMultiplayerBasePickup::AMultiplayerBasePickup()
{
	bReplicates = true;
	SetReplicatingMovement(true);
	// The map is small: every player always hears where the pickup is.
	bAlwaysRelevant = true;

	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	Touch->InitSphereRadius(50.0f);
	Touch->SetCollisionProfileName(TEXT("OverlapOnlyPawn"));
	Touch->SetGenerateOverlapEvents(true);
	RootComponent = Touch;

	// The engine's shapes are 100 units across.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
	SpeedShape = Cube.Object;
	JumpShape = Cone.Object;
	Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	Shape->SetupAttachment(Touch);
	Shape->SetStaticMesh(Sphere.Object);
	// The shapes' own materials have no colour to set; this one has.
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Plain(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Shape->SetMaterial(0, Plain.Object);
	Shape->SetRelativeScale3D(FVector(0.6f));
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AMultiplayerBasePickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMultiplayerBasePickup, Boost);
}

void AMultiplayerBasePickup::SetBoost(EBoost NewBoost)
{
	Boost = NewBoost;
	OnRep_Boost();
}

void AMultiplayerBasePickup::OnRep_Boost()
{
	// A plain pickup keeps the sphere and the colour it was made with.
	if (Boost != EBoost::None)
	{
		const bool bSpeed = Boost == EBoost::Speed;
		Shape->SetStaticMesh(bSpeed ? SpeedShape : JumpShape);
		Shape->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(
			TEXT("Color"), bSpeed ? FLinearColor(1.0f, 0.25f, 0.0f) : FLinearColor(0.0f, 0.25f, 1.0f));
	}
}

bool AMultiplayerBasePickup::IsTouching(const APawn& Pawn) const
{
	UPrimitiveComponent* Body = Cast<UPrimitiveComponent>(Pawn.GetRootComponent());
	return Body && Body->OverlapComponent(
					   Touch->GetComponentLocation(), Touch->GetComponentQuat(), Touch->GetCollisionShape());
}

void AMultiplayerBasePickup::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);

	// Clients overlap too, on their own copies; only the host's touch counts (D-5).
	APawn* Pawn = Cast<APawn>(OtherActor);
	if (HasAuthority() && Pawn)
	{
		OnTouched.Broadcast(this, Pawn);
	}
}
