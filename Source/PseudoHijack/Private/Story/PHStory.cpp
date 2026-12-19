#include "Story/PHStory.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(CabinScene, "Scene.C01.Row08");
UE_DEFINE_GAMEPLAY_TAG_STATIC(OpenQuestion, "Story.QuestionA.Open");
UE_DEFINE_GAMEPLAY_TAG_STATIC(LeadingQuestion, "Story.QuestionA.Lead");
UE_DEFINE_GAMEPLAY_TAG_STATIC(BagBell, "Evidence.Row08.BagBell");

FPHStory::FPHStory()
{
    State.RunId = FGuid::NewGuid();
}

void FPHStory::EnterCabin()
{
    State.Scene = CabinScene;
    State.SceneInstance = FGuid::NewGuid();
}

EPHCommit FPHStory::AskTara(FGuid Instance, EPHQuestion Question, bool bTimedOut)
{
    if (!Instance.IsValid() || Instance != State.SceneInstance)
    {
        return EPHCommit::Stale;
    }
    if ((Question != EPHQuestion::Open && Question != EPHQuestion::Lead) ||
        (bTimedOut && Question != EPHQuestion::Open))
    {
        return EPHCommit::Invalid;
    }
    if (State.Question != EPHQuestion::Unasked)
    {
        return State.Question == Question && State.bTimedOut == bTimedOut
            ? EPHCommit::Duplicate : EPHCommit::Conflict;
    }

    State.Question = Question;
    State.bTimedOut = bTimedOut;
    State.Facts.AddTag(Question == EPHQuestion::Open ? OpenQuestion : LeadingQuestion);
    ++State.Revision;
    return EPHCommit::Applied;
}

EPHCommit FPHStory::RecordBell(FGuid Instance)
{
    if (!Instance.IsValid() || Instance != State.SceneInstance)
    {
        return EPHCommit::Stale;
    }
    if (State.Facts.HasTagExact(BagBell))
    {
        return EPHCommit::Duplicate;
    }

    State.Facts.AddTag(BagBell);
    ++State.Revision;
    return EPHCommit::Applied;
}
