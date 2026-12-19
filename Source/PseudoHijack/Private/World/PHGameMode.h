#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PHGameMode.generated.h"

UCLASS()
class APHGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    APHGameMode();
    virtual void StartPlay() override;
};
