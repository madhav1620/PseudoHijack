#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PHAisle.generated.h"

namespace Aisle
{
    constexpr double LeftLane = -18, RightLane = 466;
    constexpr double Cart = 610;
    constexpr double RowSpacing = 130;
    constexpr double RowEight = 8*RowSpacing;
    inline const FVector CoatAnchor(2*RowSpacing+25,-168,96);
    constexpr double Panel = 1430;
    AActor* Build(UWorld* World,bool Lab,TArray<FVector>& Seats);
}

UCLASS()
class APHAisleHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
#if WITH_DEV_AUTOMATION_TESTS
    void DrawPerception(class APHCharacter* Player);
#endif
    void DrawStandoff(class APHCharacter* Player);
    void DrawCampaign(class APHCharacter* Player);
    void DrawMission(class APHCharacter* Player);
    void DrawInvestigation(class APHCharacter* Player);
    void DrawChapterMap(class APHCharacter* Player);
};
