// Copyright Hydro Arena. All Rights Reserved.

#include "HydroWaterPlane.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Canvas.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

AHydroWaterPlane::AHydroWaterPlane()
{
	PrimaryActorTick.bCanEverTick = true;
	// Tick after physics so ripple painting reads final positions
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	// ---- Visual water surface ----
	VisualPlane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualPlane"));
	SetRootComponent(VisualPlane);
	VisualPlane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualPlane->SetCastShadow(false);

	// ---- Invisible collision floor (ball bounces off this) ----
	CollisionPlane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CollisionPlane"));
	CollisionPlane->SetupAttachment(VisualPlane);
	CollisionPlane->SetVisibility(false);
	CollisionPlane->SetHiddenInGame(true);
	CollisionPlane->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	// Block everything EXCEPT pawns (boats).
	// Boats float via buoyancy forces and must pass through this plane.
	// The ball (PhysicsBody) bounces off this with the 0.8 restitution PhysMat.
	CollisionPlane->SetCollisionObjectType(ECC_WorldStatic);
	CollisionPlane->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionPlane->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	CollisionPlane->SetGenerateOverlapEvents(false);
}

void AHydroWaterPlane::BeginPlay()
{
	Super::BeginPlay();

	// ---- Sync actor Z to WaterZHeight ----
	FVector Location = GetActorLocation();
	Location.Z = WaterZHeight;
	SetActorLocation(Location);

	// ---- Physical material for ball bouncing ----
	WaterPhysMat = NewObject<UPhysicalMaterial>(this);
	WaterPhysMat->Restitution = WaterRestitution;
	WaterPhysMat->bOverrideRestitutionCombineMode = true;
	WaterPhysMat->RestitutionCombineMode = EFrictionCombineMode::Max;
	WaterPhysMat->Friction = WaterFriction;
	CollisionPlane->SetPhysMaterialOverride(WaterPhysMat);

	// ---- Dynamic water material ----
	if (WaterBaseMaterial)
	{
		WaterMID = UMaterialInstanceDynamic::Create(WaterBaseMaterial, this);
		VisualPlane->SetMaterial(0, WaterMID);
	}

	// ---- Ripple render target (256x256, single-channel float) ----
	RippleRT = UKismetRenderingLibrary::CreateRenderTarget2D(
		GetWorld(),
		RippleRTSize, RippleRTSize,
		ETextureRenderTargetFormat::RTF_R16f,
		FLinearColor::Black,
		false // bAutoGenerateMipMaps — off for mobile perf
	);

	// Feed the ripple RT into the water material so it can offset normals
	if (WaterMID && RippleRT)
	{
		WaterMID->SetTextureParameterValue(TEXT("RippleTexture"), RippleRT);
	}

	// ---- Ripple splat material instance ----
	if (RippleSplatMaterial)
	{
		RippleSplatMID = UMaterialInstanceDynamic::Create(RippleSplatMaterial, this);
	}
}

void AHydroWaterPlane::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// Future: could do a full-screen fade pass here to dissipate ripples over time.
	// For V1, ripples persist until overwritten by new splats.
	// A simple approach: draw a full-screen black quad with very low opacity each frame
	// to gradually darken the RT. This requires a fade material set up in the editor.
}

void AHydroWaterPlane::DrawRipple(FVector WorldPosition, float Radius, float Intensity)
{
	if (!RippleRT || !RippleSplatMID)
	{
		return;
	}

	const FVector2D UV = WorldToRippleUV(WorldPosition);
	const float RTSize = static_cast<float>(RippleRTSize);

	// Convert world-space radius to render target pixel radius
	const float PixelRadius = (Radius / ArenaWorldSize) * RTSize;

	// Set intensity on the splat material
	RippleSplatMID->SetScalarParameterValue(TEXT("Intensity"), FMath::Clamp(Intensity, 0.0f, 1.0f));

	// ---- Draw the splat onto the render target ----
	UCanvas* Canvas = nullptr;
	FVector2D CanvasSize;
	FDrawToRenderTargetContext Context;

	UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(
		GetWorld(), RippleRT, Canvas, CanvasSize, Context
	);

	if (Canvas)
	{
		// Center the splat on the UV position
		const FVector2D DrawPos = UV * CanvasSize - FVector2D(PixelRadius, PixelRadius);
		const FVector2D DrawSize(PixelRadius * 2.0f, PixelRadius * 2.0f);

		Canvas->K2_DrawMaterial(
			RippleSplatMID,
			DrawPos,
			DrawSize,
			FVector2D(0.0f, 0.0f), // CoordinatePosition
			FVector2D(1.0f, 1.0f)  // CoordinateSize
		);
	}

	UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(GetWorld(), Context);
}

FVector2D AHydroWaterPlane::WorldToRippleUV(const FVector& WorldPos) const
{
	// Map world XY centered on this actor to 0..1 UV space
	const FVector ActorLoc = GetActorLocation();
	const float HalfSize = ArenaWorldSize * 0.5f;

	const float U = FMath::Clamp((WorldPos.X - ActorLoc.X + HalfSize) / ArenaWorldSize, 0.0f, 1.0f);
	const float V = FMath::Clamp((WorldPos.Y - ActorLoc.Y + HalfSize) / ArenaWorldSize, 0.0f, 1.0f);

	return FVector2D(U, V);
}
