// Copyright Hydro Arena. All Rights Reserved.
#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HydroBuoyancyComponent.generated.h"
class UStaticMeshComponent;
/**
 * Reusable buoyancy component that applies per-socket upward forces when
 * sockets on the owning mesh dip below the water surface.
 *
 * Attach to any actor with a UStaticMeshComponent (boat, ball, debris).
 * Call ApplyBuoyancy() from the owner's Tick — this component does NOT tick itself
 * to keep execution order explicit (forces must run in TG_PrePhysics).
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))

class HYDROARENA_API UHydroBuoyancyComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UHydroBuoyancyComponent();


	// ========================
	// Tuning
	// ========================

	/** Socket names on the target mesh to sample for depth. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	TArray<FName> SocketNames;

	/** World-space Z height of the water surface. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float WaterZHeight = 0.0f;

	/** Upward force applied per unit of submersion depth (Newtons per cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float BuoyancyStrength = 8000.0f;

	/** Damping coefficient applied to vertical velocity to reduce oscillation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float DampingCoefficient = 50.0f;


	// ========================
	// State (read by owner)
	// ========================

	/** True if at least one socket is below the water surface. */
	UPROPERTY(BlueprintReadOnly, Category = "Buoyancy|State")
	bool bIsSubmerged = false;

	/** Ratio of submerged sockets to total sockets (0.0 = fully airborne, 1.0 = fully submerged). */
	UPROPERTY(BlueprintReadOnly, Category = "Buoyancy|State")
	float SubmergedRatio = 0.0f;


	// ========================
	// API
	// ========================
	/**
	 * Samples socket positions on MeshComponent, applies upward forces at
	 * any socket that is below WaterZHeight, and updates bIsSubmerged / SubmergedRatio.
	 *
	 * Call this once per frame from the owning actor's Tick (TG_PrePhysics).
	 *
	 * @param MeshComponent  The physics-simulating mesh to apply forces to.
	 * @param DeltaTime      Frame delta (currently unused, reserved for future integration).
	 */
	
	void ApplyBuoyancy(UStaticMeshComponent* MeshComponent, float DeltaTime);


protected:
	virtual void BeginPlay() override;
};