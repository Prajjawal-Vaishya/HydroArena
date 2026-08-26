#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "MainHydroBoat.generated.h"

class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class AActor; // Forward declare for the Ball

UCLASS()
class HYDROARENA_API AMainHydroBoat : public ACharacter
{
    GENERATED_BODY()

public:
    AMainHydroBoat();

protected:
    virtual void BeginPlay() override;

public:
    virtual void Tick(float DeltaTime) override;

    // --- COMPONENTS ---
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* BoatMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    USpringArmComponent* SpringArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    UCameraComponent* Camera;

    // --- MOVEMENT TUNING ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hydro Movement")
    float TurnSpeed;

    // --- ROCKET LEAGUE CAMERA ---
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hydro Camera")
    AActor* TargetBall; // We will assign the physics ball to this in Blueprints

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hydro Camera")
    bool bIsBallCamActive;

    // --- BLUEPRINT INPUT EXPOSURE ---
    UFUNCTION(BlueprintCallable, Category = "Hydro Input")
    void ApplyMovementInput(FVector2D MovementVector);

    UFUNCTION(BlueprintCallable, Category = "Hydro Input")
    void TriggerJump();

    UFUNCTION(BlueprintCallable, Category = "Hydro Input")
    void EndJump();

    UFUNCTION(BlueprintCallable, Category = "Hydro Input")
    void ToggleBallCam();
};