#include "Session/PHNarrativeSubsystem.h"

void UPHNarrativeSubsystem::StartCampaign()
{
    if (Saves->Prefix.IsEmpty())
    {
        if (Resume.State.RunId!=Story.Read().RunId)
        {
            Resume=FPHCheckpoint();
            Resume.State=Story.Read();
        }
        return;
    }
    // The recap list is read-only. No facts or unlocks enter the live story.
    if (!bCampaign)
    {
        TArray<FPHCheckpoint> Archive;
        for (const auto& Key : Saves->Runs())
        {
            auto Pair=Saves->Inspect(Key);
            if (Pair.Result==EPHRead::Valid && Pair.Best.Anchor()==TEXT("FieldNotes"))
                Archive.Add(MoveTemp(Pair.Best));
        }
        Archive.Sort([](const auto& A,const auto& B){ return A.Timestamp<B.Timestamp; });
        for (auto& P : Archive) CompletedPrototypes.Add(MoveTemp(P.State));
    }
    bCampaign=true;
    if (Resume.State.RunId==Story.Read().RunId) return;
    Resume=FPHCheckpoint();
    Resume.State=Story.Read();
    Saves->Queue(Saves->Chapter(Resume.State.RunId,1),Resume);
}

void UPHNarrativeSubsystem::Checkpoint(FName Prompt,EPHPath Path,int Attempts,int Lines)
{
    if (!bCampaign || bDrills || bRestoring) return;
    Resume.State=Story.Read();
    Resume.Timestamp=FDateTime::UtcNow().GetTicks();
    Resume.Prompt=Prompt;
    Resume.Route=FPHStorySnapshot::PathId(Path);
    Resume.Retries=Attempts;
    Resume.Delivered=Lines;
    Saves->Queue(Saves->Auto(Resume.State.RunId),Resume);
    const int N=Resume.State.Decisions.Num();
    if ((N==1 && Lines==3) || N==3 || N==5)
        Saves->Queue(Saves->Chapter(Resume.State.RunId,(N+3)/2),Resume);
}

bool UPHNarrativeSubsystem::LoadCheckpoint(FPHCheckpoint Point)
{
    if (bPublishing || bRestoring || Saves->Busy()) return false;
    bool Supported=Point.State.Decisions.Num()<=1;
#if WITH_DEV_AUTOMATION_TESTS
    // Late chapter fixtures may only enter the isolated development scene.
    if (Saves->Prefix.StartsWith(TEXT("PH68QA_")) && FParse::Param(FCommandLine::Get(),TEXT("PHStatementTest")))
        Supported=Point.Anchor()==TEXT("FinalPage") || Point.Anchor()==TEXT("Outcome");
#endif
    if (!Supported) return false;
    FPHStory Copy;
    if (!Copy.Restore(Point.State)) return false;
    const auto Key=Saves->Auto(Point.State.RunId);
    const auto Latest=Saves->Inspect(Key);
    if (Latest.Result==EPHRead::Future) return false;
    // Loading a past point creates a branch, even with the same decision count.
    if (Latest.Result==EPHRead::Valid && Latest.Best.Timestamp>Point.Timestamp)
    {
        Point.Parent=Point.State.RunId;
        Point.State.RunId=FGuid::NewGuid();
        if (!Copy.Restore(Point.State)) return false;
    }
    if (Resume.Anchor()==TEXT("FieldNotes") && Resume.State.RunId!=Point.State.RunId)
        CompletedPrototypes.Add(Resume.State);
    CompletedPrototypes.RemoveAll([&](const auto& S){ return S.RunId==Point.State.RunId; });
    bRestoring=true;
    Story=MoveTemp(Copy);
    Resume=MoveTemp(Point);
    if (Key!=Saves->Auto(Resume.State.RunId) || Latest.Result!=EPHRead::Valid)
    {
        FPHCheckpoint Start;
        Resume.Entry(1,Start);
        Start.State.RunId=Resume.State.RunId;
        Start.Parent=Resume.Parent;
        Saves->Queue(Saves->Chapter(Start.State.RunId,1),Start);
        Saves->Queue(Saves->Auto(Resume.State.RunId),Resume);
    }
    return true;
}
