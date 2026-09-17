// Copyright Hydro Arena. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "MyHydroPawn.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UNiagaraComponent;
class UAudioComponent;
class UHydroBuoyancyComponent;

/**
 * Core gameplay pawn: a physics-simulating boat hull with buoyancy,
 * nitro boost, Rocket League-style dual camera, and a three-stage
 * aerial jump/dodge system.
 *
 * All heavy math runs in C++ Tick (TG_PrePhysics).
 * Blueprint handles input binding via Enhanced Input and calls the
 * BlueprintCallable functions below.
 *
 * To use:
 *  1. Create a Blueprint child of this class.
 *  2. Assign a Static Mesh to HullMesh.
 *  3. Add sockets: FrontLeft, FrontRight, BackLeft, BackRight on the mesh.
 *  4. In the BP Event Graph, bind Enhanced Input Actions and call
 *     SetThrottleInput, SetSteerInput, RequestJump, SetNitroActive,
 *     SetStickInput, ToggleBallCam.
 *  5. Assign Niagara systems to EngineExhaust and NitroExhaust in the editor.
 *  6. Set BallCamTarget to the ball actor at runtime (e.g., from BP BeginPlay).
 */
UCLASS()
class HYDROARENA_API AHydroBoatPawn : public APawn
{
	GENERATED_BODY()

public:
	AHydroBoatPawn();

	virtual void Tick(float DeltaTime) override;

	// ================================================================
	// COMPONENTS
	// ================================================================

	/** The boat hull — root component, simulates physics. Assign mesh in editor. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> HullMesh;

	/** Camera boom. Rotation is driven by C++ — does NOT inherit pawn pitch/roll/yaw. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	/** Chase camera attached to the spring arm. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> Camera;

	/** Base engine exhaust VFX (always active while on water). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> EngineExhaust;

	/** High-velocity nitro exhaust VFX (activated during boost). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> NitroExhaust;

	/** Engine audio source for pitch modulation during nitro. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UAudioComponent> EngineAudio;

	/** Per-socket buoyancy system. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHydroBuoyancyComponent> BuoyancyComponent;

	// ================================================================
	// BALL REFERENCE
	// ================================================================

	/** The game ball actor. Set from Blueprint at runtime. Used by Ball Cam. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ball")
	TObjectPtr<AActor> BallCamTarget;

	// ================================================================
	// BUOYANCY TUNING
	// ================================================================

	/** World-space Z height of the water surface. Synced to BuoyancyComponent each tick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float WaterZHeight = 0.0f;

	/** Upward force per unit of submersion depth. Higher = stiffer float. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float BuoyancyForce = 8000.0f;

	/** Vertical velocity damping to reduce bobbing oscillation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buoyancy")
	float BuoyancyDamping = 50.0f;

	// ================================================================
	// MOVEMENT TUNING
	// ================================================================

	/** Maximum forward thrust force (Newtons). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MaxThrottleForce = 5000.0f;

	/** Yaw torque applied for steering (degree-seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float TurnTorque = 800.0f;

	/** Linear drag when hull is touching the water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WaterLinearDamping = 1.5f;

	/** Rotational drag when hull is touching the water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WaterAngularDamping = 3.0f;

	/** Linear drag when fully airborne. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float AirLinearDamping = 0.1f;

	/** Rotational drag when fully airborne. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float AirAngularDamping = 0.1f;

	// ================================================================
	// NITRO TUNING
	// ================================================================

	/** Maximum nitro fuel capacity. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroMaxFuel = 100.0f;

	/** Fuel consumed per second while boost is held. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroDepletionRate = 25.0f;

	/** Fuel regenerated per second when not boosting. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroRegenRate = 8.0f;

	/** Boost force = MaxThrottleForce * NitroForceMultiplier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroForceMultiplier = 3.0f;

	/** Degrees added to BaseFOV during nitro for speed sensation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroFOVBoost = 15.0f;

	/** Nitro fuel rewarded when a dodge lands successfully on the water. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float DodgeLandNitroReward = 15.0f;

	/** Engine audio pitch multiplier when nitro is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Nitro")
	float NitroPitchMultiplier = 1.4f;

	// ================================================================
	// AERIAL TUNING
	// ================================================================

	/** Z-axis impulse for the first jump (multiplied by hull mass). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerial")
	float SingleJumpImpulse = 600.0f;

	/** Z-axis impulse for neutral double jump (multiplied by hull mass). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerial")
	float DoubleJumpImpulse = 450.0f;

	/** XY impulse for directional dodge (multiplied by hull mass). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerial")
	float DodgeImpulse = 1200.0f;

	/** Angular impulse for barrel roll during dodge (degrees, bVelChange=true). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerial")
	float DodgeRollTorque = 720.0f;

	// ================================================================
	// CAMERA TUNING
	// ================================================================

	/** Default camera field of view in degrees. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float BaseFOV = 90.0f;

	/** Speed of FOV interpolation (higher = snappier). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float FOVInterpSpeed = 5.0f;

	/** Distance of the camera behind the boat. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float SpringArmLength = 600.0f;

	/** Pitch angle of the camera looking down at the boat (negative = looking down). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float SpringArmPitch = -15.0f;

	/** Rotation interpolation speed in Free Cam mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float CamRotationSpeed = 8.0f;

	/** Rotation interpolation speed in Ball Cam mode (faster to track the ball). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float BallCamRotationSpeed = 12.0f;

	// ================================================================
	// BLUEPRINT-CALLABLE INPUT API
	// (Blueprint binds Enhanced Input Actions → calls these functions)
	// ================================================================

	/** Set forward throttle. 0 = idle, 1 = full forward. */
	UFUNCTION(BlueprintCallable, Category = "Hydro|Input")
	void SetMoveInput(FVector2D JoystickValue);

	/** Request a jump. Deferred to Tick so air state is up to date. */
	UFUNCTION(BlueprintCallable, Category = "Hydro|Input")
	void RequestJump();

	/** Set nitro boost held state. true = boosting, false = released. */
	UFUNCTION(BlueprintCallable, Category = "Hydro|Input")
	void SetNitroActive(bool bActive);

	/** Feed raw stick XY for dodge direction. Only read during the jump frame. */
	UFUNCTION(BlueprintCallable, Category = "Hydro|Input")
	void SetStickInput(FVector2D Value);

	/** Toggle between Free Cam and Ball Cam modes. */
	UFUNCTION(BlueprintCallable, Category = "Hydro|Camera")
	void ToggleBallCam();

	// ================================================================
	// BLUEPRINT-READABLE STATE
	// (Blueprint reads these for HUD, animations, UI feedback)
	// ================================================================

	/** Current nitro fuel level (0 to NitroMaxFuel). */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	float NitroFuel = 100.0f;

	/** Current air jump state: 0 = on water, 1 = single jumped, 2 = used all air actions. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	int32 AirJumpCount = 0;

	/** True when any hull socket is touching or below the water surface. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	bool bIsOnWater = true;

	/** True when nitro boost is currently applying force. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	bool bNitroActive = false;

	/** True between a directional dodge and the next water contact. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	bool bInDodge = false;

	/** True when Ball Cam mode is active. */
	UPROPERTY(BlueprintReadOnly, Category = "Hydro|State")
	bool bBallCamActive = false;

protected:
	virtual void BeginPlay() override;

private:
	// ---- Internal input state (set by BlueprintCallable functions) ----
	float ThrottleInput = 0.0f;
	float SteerInput = 0.0f;
	FVector2D StickInput = FVector2D::ZeroVector;
	bool bNitroInputHeld = false;
	bool bJumpRequested = false;

	// ---- Tick subsystems (executed in order) ----
	void UpdateAirState();
	void ApplyBuoyancy(float DeltaTime);
	void UpdateDamping();
	void ApplyThrottle(float DeltaTime);
	void ApplyNitro(float DeltaTime);
	void HandleJumpInput();
	void UpdateCamera(float DeltaTime);
};
