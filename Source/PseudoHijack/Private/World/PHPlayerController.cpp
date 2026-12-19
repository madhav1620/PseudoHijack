#include "World/PHPlayerController.h"
#include "Engine/GameInstance.h"
#include "Session/PHNarrativeSubsystem.h"

void APHPlayerController::BeginPlay()
{
    Super::BeginPlay();
    Session = GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    Session->DecisionCommitted.AddDynamic(this, &ThisClass::ReceiveDecision);
    Session->EvidenceRecorded.AddDynamic(this, &ThisClass::RefreshStory);
    Session->SceneRestored.AddDynamic(this, &ThisClass::RefreshStory);
    RefreshStory(Session->GetSnapshot());
}

void APHPlayerController::ReceiveDecision(const FPHStorySnapshot& Snapshot)
{
    ++DecisionCount;
    RefreshStory(Snapshot);
}

void APHPlayerController::RefreshStory(const FPHStorySnapshot& Snapshot)
{
    PresentedStory = Snapshot;
}

void APHPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Session.IsValid())
    {
        Session->DecisionCommitted.RemoveDynamic(this, &ThisClass::ReceiveDecision);
        Session->EvidenceRecorded.RemoveDynamic(this, &ThisClass::RefreshStory);
        Session->SceneRestored.RemoveDynamic(this, &ThisClass::RefreshStory);
    }
    Super::EndPlay(Reason);
}
