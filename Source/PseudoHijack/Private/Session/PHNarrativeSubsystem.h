#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Story/PHStory.h"
#include "PHNarrativeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPHStoryEvent, const FPHStorySnapshot&, Snapshot);

UCLASS()
class UPHNarrativeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    void EnterCabin();
    bool bDrills=false;
    void ReplayPrototype();
    virtual void Deinitialize() override;

    UFUNCTION(BlueprintPure, Category="Story")
    FPHStorySnapshot GetSnapshot() const { return Story.Read(); }

    UFUNCTION(BlueprintCallable, Category="Story")
    EPHCommit AskTara(FGuid SceneInstance, EPHQuestion Question);

    UFUNCTION(BlueprintCallable, Category="Story")
    EPHCommit ExpireQuestion(FGuid SceneInstance);

    UFUNCTION(BlueprintCallable, Category="Story")
    EPHCommit RecordBell(FGuid SceneInstance);

    UPROPERTY(BlueprintAssignable, Category="Story")
    FPHStoryEvent DecisionCommitted;

    UPROPERTY(BlueprintAssignable, Category="Story")
    FPHStoryEvent EvidenceRecorded;

    UPROPERTY(BlueprintAssignable, Category="Story")
    FPHStoryEvent SceneRestored;

private:
    EPHCommit CommitQuestion(FGuid SceneInstance, EPHQuestion Question, bool bTimedOut);
    void Publish(FPHStoryEvent& Event);
    TArray<FPHStorySnapshot> CompletedPrototypes;
    FPHStory Story;
    bool bPublishing = false;
};
