#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Session/PHCheckpoint.h"
#include "PHNarrativeSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPHStoryEvent, const FPHStorySnapshot&, Snapshot);

UCLASS()
class UPHNarrativeSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    void EnterCabin();
    TSharedRef<FPHCheckpointStore> Saves=MakeShared<FPHCheckpointStore>();
    FPHCheckpoint Resume;
    void StartCampaign();
    void Checkpoint(FName Prompt=NAME_None,EPHPath Path=EPHPath::None,int Attempts=0,int Lines=0);
    bool LoadCheckpoint(FPHCheckpoint Point);
    bool Restoring() const { return bRestoring; }
    bool bDrills=false;
    // Session preferences survive level travel without modifying story checkpoints.
    bool LargeCaptions=false, PauseChoices=false, GentleLook=false, BoostDialogue=false;
    bool bOpenedRehearsal=false;
    EPHCommit CommitQuestion(FGuid SceneInstance, EPHQuestion Question, bool bTimedOut,
        EPHPath Route=EPHPath::None,int32 Challenges=0);
    EPHCommit RecordAccounts(FGuid Instance);
    EPHCommit CommitDecision(FGuid Instance,const FPHDecisionRecord& Decision);
    void ReplayPrototype();
    int32 RecapCount() const { return CompletedPrototypes.Num()+1; }
    const FPHStorySnapshot& Recap(int32 Index) const
    {
        const int32 Previous=CompletedPrototypes.Num()-Index;
        return CompletedPrototypes.IsValidIndex(Previous) ? CompletedPrototypes[Previous] : Story.Read();
    }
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
    void Publish(FPHStoryEvent& Event);
    TArray<FPHStorySnapshot> CompletedPrototypes;
    FPHStory Story;
    bool bPublishing = false;
    bool bRestoring=false,bCampaign=false;
};
