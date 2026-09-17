// Copyright Hydro Arena. All Rights Reserved.

#include "MyHydroPawn.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "NiagaraComponent.h"
#include "Components/AudioComponent.h"
#include "HydroBuoyancyComponent.h"
#include "Engine/Engine.h"

// ============================================================================
// Constructor
// ============================================================================

AHydroBoatPawn::AHydroBoatPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	// TG_PrePhysics: forces must be queued BEFORE the physics solver runs
	PrimaryActorTick.TickGroup = TG_PrePhysics;

	// ---- Hull Mesh (root, simulates physics) ----
	HullMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HullMesh"));
	SetRootComponent(HullMesh);
	HullMesh->SetSimulatePhysics(true);
	HullMesh->SetEnableGravity(true);
	// Use Pawn object type so the water collision plane can selectively ignore us.
	// The boat floats via buoyancy forces — NOT by sitting on the collision plane.
	HullMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	HullMesh->SetCollisionObjectType(ECC_Pawn);
	HullMesh->SetCollisionResponseToAllChannels(ECR_Block);
	HullMesh->SetLinearDamping(WaterLinearDamping);
	HullMesh->SetAngularDamping(WaterAngularDamping);
	// 150 kg default mass — tune in editor per boat variant
	HullMesh->SetMassOverrideInKg(NAME_None, 150.0f, true);

	// ---- Spring Arm (camera boom) ----
	// Rotation is driven entirely by C++ UpdateCamera() — NOT by pawn rotation.
	// This prevents the camera from spinning during barrel rolls.
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(HullMesh);
	SpringArm->TargetArmLength = SpringArmLength;
	SpringArm->bDoCollisionTest = true;
	SpringArm->bInheritPitch = false;
	SpringArm->bInheritRoll = false;
	SpringArm->bInheritYaw = false;
	SpringArm->bUsePawnControlRotation = false;

	// ---- Camera ----
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->SetFieldOfView(BaseFOV);

	// ---- Niagara Exhaust VFX ----
	// Attach to HullMesh — designers position these on a rear socket in the Blueprint
	EngineExhaust = CreateDefaultSubobject<UNiagaraComponent>(TEXT("EngineExhaust"));
	EngineExhaust->SetupAttachment(HullMesh);
	EngineExhaust->SetAutoActivate(true);

	NitroExhaust = CreateDefaultSubobject<UNiagaraComponent>(TEXT("NitroExhaust"));
	NitroExhaust->SetupAttachment(HullMesh);
	NitroExhaust->SetAutoActivate(false); // Activated by ApplyNitro()

	// ---- Engine Audio ----
	EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudio"));
	EngineAudio->SetupAttachment(HullMesh);
	EngineAudio->SetAutoActivate(true);

	// ---- Buoyancy Component ----
	BuoyancyComponent = CreateDefaultSubobject<UHydroBuoyancyComponent>(TEXT("BuoyancyComponent"));
}

// ============================================================================
// BeginPlay
// ============================================================================

void AHydroBoatPawn::BeginPlay()
{
	Super::BeginPlay();

	// Sync buoyancy component settings with pawn-level tuning variables
	if (BuoyancyComponent)
	{
		BuoyancyComponent->WaterZHeight = WaterZHeight;
		BuoyancyComponent->BuoyancyStrength = BuoyancyForce;
		BuoyancyComponent->DampingCoefficient = BuoyancyDamping;
	}

	// Apply editor-tuned spring arm length
	if (SpringArm)
	{
		SpringArm->TargetArmLength = SpringArmLength;
	}

	// Apply editor-tuned base FOV
	if (Camera)
	{
		Camera->SetFieldOfView(BaseFOV);
	}

	// Start with full nitro fuel
	NitroFuel = NitroMaxFuel;
}

// ============================================================================
// Tick — master loop, executes subsystems in deterministic order
// ============================================================================

void AHydroBoatPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 1. Detect water contact, reset air state, award dodge-land nitro
	UpdateAirState();

	// 2. Apply per-socket buoyancy forces
	ApplyBuoyancy(DeltaTime);

	// 3. Switch linear/angular damping based on water contact
	UpdateDamping();

	// 4. Apply throttle force and steering torque
	ApplyThrottle(DeltaTime);

	// 5. Apply nitro boost (or regenerate fuel)
	ApplyNitro(DeltaTime);

	// 6. Process deferred jump request (after air state is fresh)
	if (bJumpRequested)
	{
		HandleJumpInput();
		bJumpRequested = false;
	}

	// 7. Update camera rotation + FOV + audio pitch
	UpdateCamera(DeltaTime);
}

// ============================================================================
// 1. Air State Detection
// ============================================================================

void AHydroBoatPawn::UpdateAirState()
{
	if (!HullMesh)
	{
		return;
	}

	const bool bWasInDodge = bInDodge;

	// Read submersion state from the buoyancy component
	if (BuoyancyComponent)
	{
		bIsOnWater = BuoyancyComponent->bIsSubmerged;
	}
	else
	{
		// Fallback: manually check socket positions
		static const FName Sockets[] = {
			FName(TEXT("FrontLeft")),
			FName(TEXT("FrontRight")),
			FName(TEXT("BackLeft")),
			FName(TEXT("BackRight"))
		};

		bIsOnWater = false;
		for (const FName& Socket : Sockets)
		{
			if (HullMesh->GetSocketLocation(Socket).Z <= WaterZHeight)
			{
				bIsOnWater = true;
				break;
			}
		}
	}

	if (bIsOnWater)
	{
		// Reset jump counter on water contact
		AirJumpCount = 0;

		// Award nitro fuel for a successful dodge landing
		if (bWasInDodge)
		{
			NitroFuel = FMath::Min(NitroFuel + DodgeLandNitroReward, NitroMaxFuel);
			bInDodge = false;
		}
	}
}

// ============================================================================
// 2. Buoyancy
// ============================================================================

void AHydroBoatPawn::ApplyBuoyancy(float DeltaTime)
{
	if (!BuoyancyComponent || !HullMesh)
	{
		return;
	}

	// Keep buoyancy component in sync with pawn-level tuning
	// (allows runtime tweaks from editor or gameplay code)
	BuoyancyComponent->WaterZHeight = WaterZHeight;
	BuoyancyComponent->BuoyancyStrength = BuoyancyForce;
	BuoyancyComponent->DampingCoefficient = BuoyancyDamping;

	BuoyancyComponent->ApplyBuoyancy(HullMesh, DeltaTime);
}

// ============================================================================
// 3. Damping — water vs. air drag
// ============================================================================

void AHydroBoatPawn::UpdateDamping()
{
	if (!HullMesh)
	{
		return;
	}

	if (bIsOnWater)
	{
		HullMesh->SetLinearDamping(WaterLinearDamping);
		HullMesh->SetAngularDamping(WaterAngularDamping);
	}
	else
	{
		HullMesh->SetLinearDamping(AirLinearDamping);
		HullMesh->SetAngularDamping(AirAngularDamping);
	}
}

// ============================================================================
// 4. Throttle & Steering
// ============================================================================

void AHydroBoatPawn::ApplyThrottle(float DeltaTime)
{
	if (!HullMesh)
	{
		if (GEngine) 
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, TEXT("Hull Mesh Is Null"));
		}
		return;
	}

	const float Mass = HullMesh->GetMass();

	// Forward thrust along the boat's forward vector
	if (FMath::Abs(ThrottleInput) > KINDA_SMALL_NUMBER)
	{
		const FVector Force = GetActorForwardVector() * MaxThrottleForce * ThrottleInput * Mass;
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, FString::Printf(TEXT("Force: %s"), *Force.ToString()));
		}
		HullMesh->AddForce(Force);
	}

	// Yaw torque around the Z axis
	if (FMath::Abs(SteerInput) > KINDA_SMALL_NUMBER)
	{
		float CurrentSpeed = HullMesh->GetComponentVelocity().Size();
		float SpeedMultiplier = FMath::Clamp(CurrentSpeed / 1000.0f, 0.1f, 1.0f);
		const FVector Torque = FVector(0.0f, 0.0f, TurnTorque * SteerInput * SpeedMultiplier);
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::Cyan, FString::Printf(TEXT("Applied Torque: %f"), TurnTorque * SteerInput));
		}
		
		HullMesh->AddTorqueInDegrees(Torque, NAME_None, true);
	}
}

// ============================================================================
// 5. Nitro Boost
// ============================================================================

void AHydroBoatPawn::ApplyNitro(float DeltaTime)
{
	if (!HullMesh)
	{
		return;
	}

	if (bNitroInputHeld && NitroFuel > 0.0f)
	{
		// ---- BOOSTING ----

		// Deplete fuel
		NitroFuel = FMath::Max(NitroFuel - NitroDepletionRate * DeltaTime, 0.0f);

		// Massive forward force overriding standard drag limits
		const FVector BoostForce = GetActorForwardVector() * MaxThrottleForce * NitroForceMultiplier;
		HullMesh->AddForce(BoostForce, NAME_None, true);

		// Activate nitro exhaust VFX
		if (NitroExhaust && !NitroExhaust->IsActive())
		{
			NitroExhaust->Activate(false);
		}

		bNitroActive = true;
	}
	else
	{
		// ---- NOT BOOSTING ----

		// Passive fuel regeneration
		NitroFuel = FMath::Min(NitroFuel + NitroRegenRate * DeltaTime, NitroMaxFuel);

		// Deactivate nitro exhaust (soft — active particles finish their lifetime)
		if (NitroExhaust && NitroExhaust->IsActive())
		{
			NitroExhaust->Deactivate();
		}

		bNitroActive = false;
	}
}

// ============================================================================
// 6. Jump / Dodge State Machine
// ============================================================================

void AHydroBoatPawn::HandleJumpInput()
{
	if (!HullMesh)
	{
		return;
	}

	const float Mass = HullMesh->GetMass();

	if (AirJumpCount == 0)
	{
		// ---- SINGLE JUMP (State 0 → 1) ----
		// Raw Z impulse scaled by mass to break the water surface
		const FVector Impulse(0.0f, 0.0f, SingleJumpImpulse * Mass);
		HullMesh->AddImpulse(Impulse);
		AirJumpCount = 1;
	}
	else if (AirJumpCount == 1)
	{
		if (StickInput.IsNearlyZero(0.1f))
		{
			// ---- DOUBLE JUMP — Neutral (State 1 → 2) ----
			// Extra altitude, no directional component
			const FVector Impulse(0.0f, 0.0f, DoubleJumpImpulse * Mass);
			HullMesh->AddImpulse(Impulse);
		}
		else
		{
			// ---- DIRECTIONAL DODGE (State 1 → 2) ----

			// Kill Z velocity to suspend gravity momentarily
			FVector Velocity = HullMesh->GetPhysicsLinearVelocity();
			Velocity.Z = 0.0f;
			HullMesh->SetPhysicsLinearVelocity(Velocity);

			// Massive XY impulse in the joystick direction
			const FVector DodgeDirection = FVector(StickInput.X, StickInput.Y, 0.0f).GetSafeNormal();
			HullMesh->AddImpulse(DodgeDirection * DodgeImpulse * Mass);

			// Violent barrel roll — torque axis is perpendicular to dodge direction
			// CrossProduct(DodgeDir, Up) gives a horizontal axis for the roll
			const FVector RollAxis = FVector::CrossProduct(DodgeDirection, FVector::UpVector).GetSafeNormal();
			// bVelChange=true: directly sets angular velocity in degrees/sec, ignoring inertia tensor
			HullMesh->AddAngularImpulseInDegrees(RollAxis * DodgeRollTorque, NAME_None, true);

			bInDodge = true;
		}

		AirJumpCount = 2; // No more air actions until water contact
	}
	// AirJumpCount >= 2: all air actions exhausted, ignore input
}

// ============================================================================
// 7. Camera — Rocket League Dual-Cam System
// ============================================================================

void AHydroBoatPawn::UpdateCamera(float DeltaTime)
{
	if (!SpringArm || !Camera)
	{
		return;
	}

	// ---- FOV (same for both cam modes) ----
	const float TargetFOV = bNitroActive ? (BaseFOV + NitroFOVBoost) : BaseFOV;
	Camera->SetFieldOfView(
		FMath::FInterpTo(Camera->FieldOfView, TargetFOV, DeltaTime, FOVInterpSpeed)
	);

	// ---- Audio pitch shift ----
	if (EngineAudio)
	{
		const float TargetPitch = bNitroActive ? NitroPitchMultiplier : 1.0f;
		EngineAudio->SetPitchMultiplier(TargetPitch);
	}

	// ---- Spring arm length (allow runtime tweaks) ----
	SpringArm->TargetArmLength = SpringArmLength;

	// ==== CAMERA ROTATION ====
	FRotator TargetRotation;

	if (bBallCamActive && BallCamTarget != nullptr)
	{
		// ==== BALL CAM ====
		// Get direction from the boat to the ball
		const FVector DirectionToBall = (BallCamTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal();
		TargetRotation = DirectionToBall.Rotation();

		// Clamp pitch so the camera doesn't clip through the floor or flip upside down
		TargetRotation.Pitch = FMath::ClampAngle(TargetRotation.Pitch, -40.0f, 5.0f);
		// Lock roll to 0 so the camera stays perfectly level
		TargetRotation.Roll = 0.0f;
	}
	else
	{
		// ==== FREE CAM ====
// Grab the pure Yaw of the boat, ignoring its physics pitch and roll
		const float BoatYaw = GetActorRotation().Yaw;
		TargetRotation = FRotator(SpringArmPitch, BoatYaw, 0.0f);

		// Force the Spring Arm to use Absolute World Rotation so it doesn't fight the physics hull
		SpringArm->SetUsingAbsoluteRotation(true);

		// Instantly lock camera to the target
		SpringArm->SetWorldRotation(TargetRotation);
	}

	// Apply the rotation instantly, bypassing all interpolation for a rigid arcade feel
	SpringArm->SetWorldRotation(TargetRotation);
}

// ============================================================================
// Blueprint-Callable Input Functions
// ============================================================================

void AHydroBoatPawn::SetMoveInput(FVector2D JoystickValue)
{
	// Y axis = throttle (push up to go forward, down to reverse)
	ThrottleInput = FMath::Clamp(JoystickValue.Y, -1.0f, 1.0f);
	// X axis = steering (push left/right to turn)
	SteerInput = FMath::Clamp(JoystickValue.X, -1.0f, 1.0f);
}

void AHydroBoatPawn::RequestJump()
{
	// Deferred to Tick so UpdateAirState() runs first — guarantees
	// AirJumpCount is fresh before the state machine reads it.
	bJumpRequested = true;
}

void AHydroBoatPawn::SetNitroActive(bool bActive)
{
	bNitroInputHeld = bActive;
}

void AHydroBoatPawn::SetStickInput(FVector2D Value)
{
	StickInput = Value;
}

void AHydroBoatPawn::ToggleBallCam()
{
	bBallCamActive = !bBallCamActive;
}
