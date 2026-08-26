#include "MainHydroBoat.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Math/UnrealMathUtility.h" // Needed for the smooth camera math

AMainHydroBoat::AMainHydroBoat()
{
    // WE NEED TICK BACK ON FOR THE CAMERA!
    PrimaryActorTick.bCanEverTick = true;

    BoatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoatMesh"));
    BoatMesh->SetupAttachment(GetCapsuleComponent());
    BoatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(GetCapsuleComponent());
    SpringArm->TargetArmLength = 1000.0f;
    SpringArm->bUsePawnControlRotation = false;

    // Detach the SpringArm rotation from the boat's physical rotation
    SpringArm->SetUsingAbsoluteRotation(true);

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

    TurnSpeed = 100.0f;
    JumpMaxCount = 2;
    bIsBallCamActive = false; // Start with standard forward camera

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->bOrientRotationToMovement = true;
    MoveComp->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
    MoveComp->MaxWalkSpeed = 2500.0f;
    MoveComp->JumpZVelocity = 1200.0f;
    MoveComp->AirControl = 0.8f;
    MoveComp->GroundFriction = 1.0f;
    MoveComp->BrakingDecelerationWalking = 500.0f;

    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
    bUseControllerRotationYaw = false;
}

void AMainHydroBoat::BeginPlay()
{
    Super::BeginPlay();
}

void AMainHydroBoat::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // If this boat doesn't have a human player, don't waste CPU on camera math!
    if (!IsLocallyControlled()) return;

    FRotator TargetRotation;

    if (bIsBallCamActive && TargetBall != nullptr)
    {
        // 1. BALL CAM: Calculate direction from Boat to Ball
        FVector StartLoc = GetActorLocation();
        FVector TargetLoc = TargetBall->GetActorLocation();
        TargetRotation = (TargetLoc - StartLoc).Rotation();

        // Keep the camera angled slightly downward so we can see the arena floor
        TargetRotation.Pitch = -15.0f;
    }
    else
    {
        // 2. STANDARD CAM: Lock directly behind the boat
        TargetRotation = GetActorRotation();
        TargetRotation.Pitch = -15.0f;
    }

    // 3. APPLY SMOOTH INTERPOLATION (The Rocket League Swoop)
    FRotator CurrentRotation = SpringArm->GetComponentRotation();
    FRotator SmoothRotation = FMath::RInterpTo(CurrentRotation, TargetRotation, DeltaTime, 8.0f);
    SpringArm->SetWorldRotation(SmoothRotation);
}

// --- BLUEPRINT INPUT FUNCTIONS ---
void AMainHydroBoat::ApplyMovementInput(FVector2D MovementVector)
{
    if (Controller != nullptr)
    {
        AddMovementInput(GetActorForwardVector(), MovementVector.Y);
        AddControllerYawInput(MovementVector.X * TurnSpeed * GetWorld()->GetDeltaSeconds());
    }
}

void AMainHydroBoat::TriggerJump()
{
    Jump();
}

void AMainHydroBoat::EndJump()
{
    StopJumping();
}

void AMainHydroBoat::ToggleBallCam()
{
    bIsBallCamActive = !bIsBallCamActive;
}