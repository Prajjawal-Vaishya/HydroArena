#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HydroArenaGameMode.generated.h"

UCLASS()
class HYDROARENA_API AHydroArenaGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AHydroArenaGameMode();

protected:
    virtual void BeginPlay() override;

};