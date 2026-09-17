#include "HydroArenaGameMode.h"
#include "UObject/ConstructorHelpers.h" // Required to find Blueprints in C++

AHydroArenaGameMode::AHydroArenaGameMode()
{
    static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/MainPlayer/Blueprint/BP_PlayerBoatPawn"));

    // If it finds the file successfully, lock it in as the Default Pawn
    if (PlayerPawnBPClass.Class != nullptr)
    {
        DefaultPawnClass = PlayerPawnBPClass.Class;
    }
}

void AHydroArenaGameMode::BeginPlay()
{
    Super::BeginPlay();
}