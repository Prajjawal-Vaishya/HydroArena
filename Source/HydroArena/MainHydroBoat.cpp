#include "MainHydroBoat.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

AMainHydroBoat::AMainHydroBoat()
{
    // Optimize performance: Disable Tick if you don't need per-frame logic (Movement handles itself)
    PrimaryActorTick.bCanEverTick = false;

    // 1. Configure the Boat Mesh
    BoatMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BoatMesh"));
    BoatMesh->SetupAttachment(GetCapsuleComponent());
    BoatMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // 2. Configure the Camera (AI will have these, but they just remain inactive)
    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(GetCapsuleComponent());
    SpringArm->TargetArmLength = 800.0f;
    SpringArm->bUsePawnControlRotation = false; // We want fixed isometric/arcade camera

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

    // 3. Arcade Boat Physics setup inside CharacterMovementComponent
    TurnSpeed = 100.0f;
    JumpMaxCount = 2; // ENABLES DOUBLE JUMP NATIVELY!

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->bOrientRotationToMovement = true; // Rotates smoothly toward movement direction
    MoveComp->RotationRate = FRotator(0.0f, 600.0f, 0.0f);
    MoveComp->MaxWalkSpeed = 2500.0f;
    MoveComp->JumpZVelocity = 1200.0f;
    MoveComp->AirControl = 0.8f; // Allows steering while double jumping
    MoveComp->GroundFriction = 1.0f; // Lower this to make it "slide" more like water
    MoveComp->BrakingDecelerationWalking = 500.0f; // Gives that drifting deceleration

    // Prevent tipping over
    bUseControllerRotationPitch = false;
    bUseControllerRotationRoll = false;
    bUseControllerRotationYaw = false;
}

void AMainHydroBoat::BeginPlay()
{
    Super::BeginPlay();

    // Only apply input context if this is a human player
    if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }
}

// THIS IS ONLY CALLED FOR THE PLAYER
void AMainHydroBoat::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMainHydroBoat::Move);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AMainHydroBoat::StartJump);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AMainHydroBoat::StopJump);
    }
}

void AMainHydroBoat::Move(const FInputActionValue& Value)
{
    FVector2D MovementVector = Value.Get<FVector2D>();

    if (Controller != nullptr)
    {
        // Add Forward/Backward movement
        AddMovementInput(GetActorForwardVector(), MovementVector.Y);

        // Add Turning (Yaw)
        AddControllerYawInput(MovementVector.X * TurnSpeed * GetWorld()->GetDeltaSeconds());
    }
}

void AMainHydroBoat::StartJump(const FInputActionValue& Value)
{
    Jump(); // Built-in Character function!
}

void AMainHydroBoat::StopJump(const FInputActionValue& Value)
{
    StopJumping();
}