#include "Story/PHStory.h"
#include "Story/PHSupport.h"
#include "NativeGameplayTags.h"

UE_DEFINE_GAMEPLAY_TAG_STATIC(CabinScene, "Scene.C01.Row08");
UE_DEFINE_GAMEPLAY_TAG_STATIC(OpenQuestion, "Story.QuestionA.Open");
UE_DEFINE_GAMEPLAY_TAG_STATIC(LeadingQuestion, "Story.QuestionA.Lead");
UE_DEFINE_GAMEPLAY_TAG_STATIC(BagBell, "Evidence.Row08.BagBell");
UE_DEFINE_GAMEPLAY_TAG_STATIC(Accounts, "Evidence.Row08.Accounts");

namespace
{
    struct FRule { FName Id, First, Second; };
    const FRule Rules[]={
        {TEXT("A"),TEXT("Open"),TEXT("Lead")}, {TEXT("B"),TEXT("Aid"),TEXT("Photo")},
        {TEXT("C"),TEXT("Private"),TEXT("Public")}, {TEXT("D"),TEXT("Help"),TEXT("Recover")},
        {TEXT("E"),TEXT("Listen"),TEXT("Interrupt")}, {TEXT("F"),TEXT("Talk"),TEXT("Intervene")},
        {TEXT("G"),TEXT("Sign"),TEXT("Silent")}
    };
    const FName Approaches[]={NAME_None,TEXT("Low"),TEXT("Group"),TEXT("Rear"),TEXT("Timed"),TEXT("Spill")};

    FPHSupport SupportFor(const FPHStorySnapshot& S)
    {
        return {S.Option(TEXT("B"))==TEXT("Aid"),S.Option(TEXT("D"))==TEXT("Help"),S.Option(TEXT("E"))==TEXT("Listen")};
    }

    bool ValidRoute(const FPHStorySnapshot& S,const FPHDecisionRecord& D)
    {
        if (D.Id==TEXT("A"))
        {
            for (FName Name : Approaches) if (Name==D.Route) return D.Challenges>=0;
            return false;
        }
        if (D.Challenges!=0) return false;
        if (D.Route.IsNone()) return true;
        if (D.Id!=TEXT("F")) return false;
        const auto Support=SupportFor(S);
        if (D.Option==TEXT("Talk"))
            return (D.Route==TEXT("R1") && Support.Listened) || (D.Route==TEXT("R2") && Support.Meera) ||
                (D.Route==TEXT("R3") && Support.Meera && Support.Listened);
        return Support.Leela && (D.Route==TEXT("R4") ||
            (D.Route==TEXT("R5") && S.Question==EPHQuestion::Open) ||
            (D.Route==TEXT("R6") && S.Option(TEXT("C"))==TEXT("Private")));
    }
}

FName FPHStorySnapshot::Option(FName Id) const
{
    for (const auto& D : Decisions) if (D.Id==Id) return D.Option;
    return NAME_None;
}

EPHPath FPHStorySnapshot::Approach() const
{
    return Decisions.Num() ? PathFromId(Decisions[0].Route) : EPHPath::None;
}

FName FPHStorySnapshot::PathId(EPHPath Path)
{
    return Approaches[static_cast<int>(Path)];
}

EPHPath FPHStorySnapshot::PathFromId(FName Id)
{
    for (int I=0; I<UE_ARRAY_COUNT(Approaches); ++I)
        if (Id==Approaches[I]) return static_cast<EPHPath>(I);
    return EPHPath::None;
}

FPHStory::FPHStory()
{
    State.RunId=FGuid::NewGuid();
    State.Status.Add(TEXT("Hostage"),TEXT("Held"));
    State.Status.Add(TEXT("Faiz"),TEXT("Active"));
    State.Status.Add(TEXT("HallAudio"),TEXT("Available"));
}

void FPHStory::EnterCabin()
{
    State.Scene=CabinScene;
    State.SceneInstance=FGuid::NewGuid();
}

EPHCommit FPHStory::AskTara(FGuid Instance, EPHQuestion Question, bool bTimedOut, EPHPath Route,int32 Challenges)
{
    if (!Instance.IsValid() || Instance!=State.SceneInstance) return EPHCommit::Stale;
    const int Index=static_cast<int>(Route);
    if (Index<0 || Index>=UE_ARRAY_COUNT(Approaches) ||
        (Question!=EPHQuestion::Open && Question!=EPHQuestion::Lead)) return EPHCommit::Invalid;
    FPHDecisionRecord D;
    D.Id=TEXT("A");
    D.Option=Question==EPHQuestion::Open ? TEXT("Open") : TEXT("Lead");
    D.bTimedOut=bTimedOut;
    D.Route=Approaches[Index];
    D.Challenges=Challenges;
    return Commit(Instance,D);
}

EPHCommit FPHStory::Commit(FGuid Instance,FPHDecisionRecord D)
{
    if (!Instance.IsValid() || Instance!=State.SceneInstance) return EPHCommit::Stale;
    int Index=0;
    while (Index<UE_ARRAY_COUNT(Rules) && Rules[Index].Id!=D.Id) ++Index;
    if (Index>=UE_ARRAY_COUNT(Rules) || Index>State.Decisions.Num()) return EPHCommit::Invalid;
    const auto& Rule=Rules[Index];
    if (D.Option!=Rule.First && D.Option!=Rule.Second && !(D.Id==TEXT("G") && D.Option==TEXT("Accuse")))
        return EPHCommit::Invalid;
    if (D.bTimedOut && (D.Option!=Rule.First || (D.Id!=TEXT("A") && D.Id!=TEXT("E"))))
        return EPHCommit::Invalid;
    if (!ValidRoute(State,D)) return EPHCommit::Invalid;
    if (State.Decisions.IsValidIndex(Index))
    {
        const auto& Old=State.Decisions[Index];
        return Old.Option==D.Option && Old.bTimedOut==D.bTimedOut && Old.Route==D.Route &&
            Old.Challenges==D.Challenges ? EPHCommit::Duplicate : EPHCommit::Conflict;
    }
    D.Revision=++State.Revision;
    State.Decisions.Add(D);
    Apply(D);
    return EPHCommit::Applied;
}

void FPHStory::AddEvidence(FName Id,FName Source,FName Kind,FName Prompt)
{
    auto& E=State.Evidence.AddDefaulted_GetRef();
    E.Id=Id;
    E.Source=Source;
    E.Kind=Kind;
    E.Prompt=Prompt;
    E.Revision=State.Revision;
}

EPHCommit FPHStory::RecordBell(FGuid Instance)
{
    if (!Instance.IsValid() || Instance!=State.SceneInstance) return EPHCommit::Stale;
    if (State.Facts.HasTagExact(BagBell)) return EPHCommit::Duplicate;
    if (State.Decisions.Num()) return EPHCommit::Invalid;
    State.Facts.AddTag(BagBell);
    ++State.Revision;
    AddEvidence(TEXT("BagBell"),TEXT("TaraBag"),TEXT("Heard"));
    return EPHCommit::Applied;
}

EPHCommit FPHStory::RecordAccounts(FGuid Instance)
{
    if (!Instance.IsValid() || Instance!=State.SceneInstance) return EPHCommit::Stale;
    if (State.Facts.HasTagExact(Accounts)) return EPHCommit::Duplicate;
    if (State.Decisions.Num()!=1) return EPHCommit::Invalid;
    State.Facts.AddTag(Accounts);
    ++State.Revision;
    const FName Prompt=State.Question==EPHQuestion::Lead ? FName(TEXT("Arjun.Yellow")) : NAME_None;
    AddEvidence(TEXT("Claim"),TEXT("Tara"),TEXT("Heard"),Prompt);
    AddEvidence(TEXT("Fabric"),TEXT("Leela"),TEXT("Handled"),Prompt);
    AddEvidence(TEXT("Wording"),TEXT("Joseph"),TEXT("Recognised"),Prompt);
    return EPHCommit::Applied;
}

void FPHStory::Apply(const FPHDecisionRecord& D)
{
    auto& Ties=State.Relationships;
    auto& Status=State.Status;
    if (D.Id==TEXT("A"))
    {
        const bool Open=D.Option==TEXT("Open");
        State.Question=Open ? EPHQuestion::Open : EPHQuestion::Lead;
        State.bTimedOut=D.bTimedOut;
        State.Facts.AddTag(Open ? OpenQuestion : LeadingQuestion);
        Ties.Add(TEXT("Witnesses"),Open ? TEXT("Independent") : TEXT("SharedPrompt"));
    }
    else if (D.Id==TEXT("B"))
    {
        const bool Aid=D.Option==TEXT("Aid");
        Ties.Add(TEXT("Leela"),Aid ? TEXT("Ready") : TEXT("Occupied"));
        Status.Add(TEXT("Photo"),Aid ? TEXT("Unavailable") : TEXT("Retained"));
        if (!Aid) AddEvidence(TEXT("CuffPhoto"),TEXT("Photographer"),TEXT("Saw"));
    }
    else if (D.Id==TEXT("C"))
    {
        const bool Private=D.Option==TEXT("Private");
        Ties.Add(TEXT("Joseph"),Private ? TEXT("WillCorrect") : TEXT("PublicAccount"));
        if (Private) AddEvidence(TEXT("HallAudio"),TEXT("JosephPacket"),TEXT("Heard"));
    }
    else if (D.Id==TEXT("D"))
    {
        const bool Help=D.Option==TEXT("Help");
        Ties.Add(TEXT("Meera"),Help ? TEXT("WillIntercede") : TEXT("Withdrawn"));
        Status.Add(TEXT("CabinPhone"),Help ? TEXT("Crushed") : TEXT("Recovered"));
        if (!Help) AddEvidence(TEXT("CabinVideo"),TEXT("MeeraPhone"),TEXT("Saw"));
    }
    else if (D.Id==TEXT("E"))
    {
        if (State.Option(TEXT("C"))==TEXT("Public"))
            AddEvidence(TEXT("HallAudio"),TEXT("JosephPacket"),TEXT("Heard"));
        Ties.Add(TEXT("Faiz"),D.Option==TEXT("Listen") ? TEXT("Listening") : TEXT("Refuses"));
    }
    else if (D.Id==TEXT("F"))
    {
        const auto Choice=D.Option==TEXT("Talk") ? EPHDecision::Talk : EPHDecision::Intervene;
        const auto Result=SupportFor(State).Resolve(Choice);
        Status.Add(TEXT("Hostage"),Result==EPHResult::HostageLost ? TEXT("Dead") : TEXT("Safe"));
        Status.Add(TEXT("Faiz"),Result==EPHResult::FaizLost ? TEXT("Dead") : TEXT("Restrained"));
    }
    else if (D.Id==TEXT("G"))
    {
        const bool Clip=State.Option(TEXT("D"))==TEXT("Recover");
        const bool Documented=State.Question==EPHQuestion::Open && (Clip || State.Option(TEXT("B"))==TEXT("Photo"));
        const bool Challenge=Clip || State.Option(TEXT("C"))==TEXT("Private");
        if (Status.FindChecked(TEXT("Hostage"))==TEXT("Dead")) State.Ending=TEXT("EmptySeat");
        else if (Status.FindChecked(TEXT("Faiz"))==TEXT("Dead")) State.Ending=TEXT("EveningShift");
        else if (D.Option==TEXT("Accuse")) State.Ending=TEXT("SameName");
        else if (D.Option==TEXT("Sign")) State.Ending=Documented ? TEXT("InMyOwnWords") : TEXT("MyVoice");
        else State.Ending=Challenge ? TEXT("OnTheRecord") : TEXT("BlankSpace");
    }
}

bool FPHStory::Restore(const FPHStorySnapshot& Snapshot)
{
    // Rebuild from durable events, never trust cached relationships or casualty flags.
    if (!Snapshot.RunId.IsValid() || Snapshot.Scene!=CabinScene || Snapshot.Decisions.Num()>7) return false;
    FPHStory Copy;
    Copy.EnterCabin();
    Copy.State.RunId=Snapshot.RunId;
    const auto Scene=Copy.State.SceneInstance;
    if (Snapshot.Facts.HasTagExact(BagBell)) Copy.RecordBell(Scene);
    for (const auto& D : Snapshot.Decisions)
    {
        if (D.Revision!=Copy.State.Revision+1 || Copy.Commit(Scene,D)!=EPHCommit::Applied) return false;
        if (D.Id==TEXT("A") && Snapshot.Facts.HasTagExact(Accounts)) Copy.RecordAccounts(Scene);
    }
    if (Snapshot.Revision!=Copy.State.Revision || Snapshot.Evidence.Num()!=Copy.State.Evidence.Num() ||
        Snapshot.Facts!=Copy.State.Facts) return false;
    for (int I=0; I<Snapshot.Evidence.Num(); ++I)
    {
        const auto& A=Snapshot.Evidence[I];
        const auto& B=Copy.State.Evidence[I];
        if (A.Id!=B.Id || A.Kind!=B.Kind || A.Prompt!=B.Prompt || A.Source!=B.Source || A.Revision!=B.Revision)
            return false;
    }
    State=MoveTemp(Copy.State);
    return true;
}
