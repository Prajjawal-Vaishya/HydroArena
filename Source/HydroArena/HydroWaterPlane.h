// Copyright Hydro Arena. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydroWaterPlane.generated.h"

class UStaticMeshComponent;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPhysicalMaterial;

/**
 * Combined water system actor:
 * - Visual plane: panning normals + Fresnel material (assigned in editor)
 * - Collision plane: invisible, PhysMat with configurable restitution for ball bounce
 * - Ripple system: 256x256 render target splat-painted by boat/ball impacts
 *
 * Place one in the level. The actor's Z position auto-syncs to WaterZHeight at BeginPlay.
 */
UCLASS()
class HYDROARENA_API AHydroWaterPlane : public AActor
{
	GENERATED_BODY()

public:
	AHydroWaterPlane();

	// ========================
	// Components
	// ========================

	/** Visible water surface with the panning normal / Fresnel material. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Water|Components")
	TObjectPtr<UStaticMeshComponent> VisualPlane;

	/** Invisible collision surface for ball bouncing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Water|Components")
	TObjectPtr<UStaticMeshComponent> CollisionPlane;

	// ========================
	// Water Settings
	// ========================

	/** World-space Z height of the water surface. Actor Z is synced to this at BeginPlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water")
	float WaterZHeight = 0.0f;

	/** Base material to create a dynamic instance from. Should use panning normals + Fresnel. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Material")
	TObjectPtr<UMaterialInterface> WaterBaseMaterial;

	/** Collision plane bounciness — 0.8 gives natural ball bounce. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Physics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WaterRestitution = 0.8f;

	/** Collision plane friction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Physics", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WaterFriction = 0.3f;

	// ========================
	// Ripple System
	// ========================

	/** Render target resolution (square). 256 is ideal for mobile. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Ripples", meta = (ClampMin = "64", ClampMax = "1024"))
	int32 RippleRTSize = 256;

	/** Material used to stamp ripple splats onto the render target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Ripples")
	TObjectPtr<UMaterialInterface> RippleSplatMaterial;

	/** How quickly ripples fade per frame (0.9 = slow fade, 0.99 = very slow). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Ripples", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float RippleFadeRate = 0.95f;

	/** World-space diameter of the area mapped onto the ripple render target. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Water|Ripples", meta = (ClampMin = "100.0"))
	float ArenaWorldSize = 5000.0f;

	// ========================
	// Runtime State
	// ========================

	/** The ripple render target. Fed into the water material as a texture parameter. */
	UPROPERTY(BlueprintReadOnly, Category = "Water|Runtime")
	TObjectPtr<UTextureRenderTarget2D> RippleRT;

	/** Dynamic material instance of the visual water plane. */
	UPROPERTY(BlueprintReadOnly, Category = "Water|Runtime")
	TObjectPtr<UMaterialInstanceDynamic> WaterMID;

	// ========================
	// API
	// ========================

	/** Paint a ripple splat at a world position onto the render target. */
	UFUNCTION(BlueprintCallable, Category = "Water")
	void DrawRipple(FVector WorldPosition, float Radius, float Intensity);

	/** Get the water surface Z height. */
	UFUNCTION(BlueprintPure, Category = "Water")
	float GetWaterZHeight() const { return WaterZHeight; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

private:
	/** Runtime physical material applied to the collision plane. */
	UPROPERTY()
	TObjectPtr<UPhysicalMaterial> WaterPhysMat;

	/** Dynamic instance of the ripple splat material. */
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> RippleSplatMID;

	/** Converts a world XY position to UV coordinates on the ripple render target. */
	FVector2D WorldToRippleUV(const FVector& WorldPos) const;
};
