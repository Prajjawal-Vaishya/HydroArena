// Copyright Hydro Arena. All Rights Reserved.

#include "HydroBuoyancyComponent.h"
#include "Components/StaticMeshComponent.h"

UHydroBuoyancyComponent::UHydroBuoyancyComponent()
{
	// This component does NOT tick itself.
	// The owning actor calls ApplyBuoyancy() from its own Tick (TG_PrePhysics)
	// so that force application order is deterministic.
	PrimaryComponentTick.bCanEverTick = false;

	// Default 4-corner hull sockets
	SocketNames = {
		FName(TEXT("FrontLeft")),
		FName(TEXT("FrontRight")),
		FName(TEXT("BackLeft")),
		FName(TEXT("BackRight"))
	};
}

void UHydroBuoyancyComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UHydroBuoyancyComponent::ApplyBuoyancy(UStaticMeshComponent* MeshComponent, float DeltaTime)
{
	if (!MeshComponent || SocketNames.Num() == 0)
	{
		bIsSubmerged = false;
		SubmergedRatio = 0.0f;
		return;
	}

	int32 SubmergedCount = 0;
	const FVector Velocity = MeshComponent->GetPhysicsLinearVelocity();

	for (const FName& SocketName : SocketNames)
	{
		// Get world-space position of this socket on the mesh
		const FVector SocketLocation = MeshComponent->GetSocketLocation(SocketName);

		// How deep is this socket below the water surface?
		const float Depth = WaterZHeight - SocketLocation.Z;

		if (Depth > 0.0f)
		{
			SubmergedCount++;

			// Force proportional to submersion depth (deeper = stronger push up)
			float ForceZ = BuoyancyStrength * Depth;

			// Damp vertical velocity to prevent endless bobbing
			ForceZ -= DampingCoefficient * Velocity.Z;

			// Apply at the exact socket world location — this naturally
			// creates pitch and roll as different corners submerge at different depths
			MeshComponent->AddForceAtLocation(
				FVector(0.0f, 0.0f, ForceZ),
				SocketLocation
			);
		}
	}

	// Update state for the owner to read
	SubmergedRatio = static_cast<float>(SubmergedCount) / static_cast<float>(SocketNames.Num());
	bIsSubmerged = SubmergedCount > 0;
}
