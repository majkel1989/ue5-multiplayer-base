#include "MultiplayerBasePickup.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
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

	// The engine's sphere is 100 units across.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	UStaticMeshComponent* Shape = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Shape"));
	Shape->SetupAttachment(Touch);
	Shape->SetStaticMesh(Sphere.Object);
	Shape->SetRelativeScale3D(FVector(0.6f));
	Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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
