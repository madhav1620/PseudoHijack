#include "Session/PHNarrativeSubsystem.h"

void UPHNarrativeSubsystem::Publish(FPHStoryEvent& Event)
{
    TGuardValue<bool> Guard(bPublishing, true);
    Event.Broadcast(Story.Read());
}

void UPHNarrativeSubsystem::ReplayPrototype()
{
    if (bRestoring || bPublishing || Story.Read().Question==EPHQuestion::Unasked) return;
    CompletedPrototypes.Add(Story.Read());
    Story=FPHStory();
}

void UPHNarrativeSubsystem::EnterCabin()
{
    check(IsInGameThread());
    if (!bPublishing)
    {
        bRestoring=false;
        Story.EnterCabin();
        Publish(SceneRestored);
    }
}

EPHCommit UPHNarrativeSubsystem::AskTara(FGuid SceneInstance, EPHQuestion Question)
{
    return CommitQuestion(SceneInstance, Question, false);
}

EPHCommit UPHNarrativeSubsystem::ExpireQuestion(FGuid SceneInstance)
{
    return CommitQuestion(SceneInstance, EPHQuestion::Open, true);
}

EPHCommit UPHNarrativeSubsystem::CommitQuestion(FGuid SceneInstance, EPHQuestion Question, bool bTimedOut, EPHPath Route, int32 Challenges)
{
    check(IsInGameThread());
    if (bRestoring || bPublishing)
    {
        return EPHCommit::Busy;
    }
    const EPHCommit Result = Story.AskTara(SceneInstance, Question, bTimedOut, Route, Challenges);
    if (Result == EPHCommit::Applied)
    {
        Checkpoint();
        Publish(DecisionCommitted);
    }
    else if (Result == EPHCommit::Conflict)
    {
        UE_LOG(LogTemp, Display, TEXT("Ignored conflicting question A at revision %d"), Story.Read().Revision);
    }
    return Result;
}

EPHCommit UPHNarrativeSubsystem::RecordBell(FGuid SceneInstance)
{
    check(IsInGameThread());
    if (bRestoring || bPublishing)
    {
        return EPHCommit::Busy;
    }
    const EPHCommit Result = Story.RecordBell(SceneInstance);
    if (Result == EPHCommit::Applied)
    {
        Checkpoint();
        Publish(EvidenceRecorded);
    }
    return Result;
}

EPHCommit UPHNarrativeSubsystem::RecordAccounts(FGuid Instance)
{
    check(IsInGameThread());
    if (bRestoring || bPublishing) return EPHCommit::Busy;
    const auto Result=Story.RecordAccounts(Instance);
    if (Result==EPHCommit::Applied)
    {
        Checkpoint(NAME_None,EPHPath::None,0,3);
        Publish(EvidenceRecorded);
    }
    return Result;
}

EPHCommit UPHNarrativeSubsystem::CommitDecision(FGuid Instance,const FPHDecisionRecord& Decision)
{
    check(IsInGameThread());
    if (bRestoring || bPublishing) return EPHCommit::Busy;
    const auto Result=Story.Commit(Instance,Decision);
    if (Result==EPHCommit::Applied)
    {
        Checkpoint(NAME_None,EPHPath::None,0,Resume.Delivered);
        Publish(DecisionCommitted);
    }
    return Result;
}

void UPHNarrativeSubsystem::Deinitialize()
{
    DecisionCommitted.Clear();
    EvidenceRecorded.Clear();
    SceneRestored.Clear();
    Super::Deinitialize();
}
