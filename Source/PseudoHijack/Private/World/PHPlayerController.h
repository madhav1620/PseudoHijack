#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Story/PHStory.h"
#include "PHPlayerController.generated.h"

UCLASS()
class APHPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintReadOnly, Category="Story")
    FPHStorySnapshot PresentedStory;

    int32 GetDecisionCount() const { return DecisionCount; }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UFUNCTION()
    void ReceiveDecision(const FPHStorySnapshot& Snapshot);

    UFUNCTION()
    void RefreshStory(const FPHStorySnapshot& Snapshot);

    int32 DecisionCount = 0;
    TWeakObjectPtr<class UPHNarrativeSubsystem> Session;
};
