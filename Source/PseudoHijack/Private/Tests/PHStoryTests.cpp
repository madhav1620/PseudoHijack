#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Story/PHInvestigation.h"
#include "Story/PHChapterMap.h"
#include "World/PHCharacter.h"
#include "World/PHPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHStoryTest, "PseudoHijack.Story.FirstQuestion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPHStoryTest::RunTest(const FString& Parameters)
{
    FPHStory Story;
    TestTrue(TEXT("No active scene"), Story.RecordBell(FGuid()) == EPHCommit::Stale);
    Story.EnterCabin();
    const FGuid Scene = Story.Read().SceneInstance;
    TestTrue(TEXT("Invalid answer"), Story.AskTara(Scene, EPHQuestion::Unasked, false) == EPHCommit::Invalid);
    TestTrue(TEXT("Open"), Story.AskTara(Scene, EPHQuestion::Open, false) == EPHCommit::Applied);
    TestTrue(TEXT("Repeat"), Story.AskTara(Scene, EPHQuestion::Open, false) == EPHCommit::Duplicate);
    TestTrue(TEXT("Late timeout"), Story.AskTara(Scene, EPHQuestion::Open, true) == EPHCommit::Conflict);
    TestTrue(TEXT("Open tag"), Story.Read().Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Story.QuestionA.Open"))));
    TestTrue(TEXT("No timeout on manual answer"), !Story.Read().bTimedOut);
    TestEqual(TEXT("Single commit"), Story.Read().Revision, 1);

    FPHStory Other;
    Other.EnterCabin();
    TestTrue(TEXT("Independent runs"), Other.Read().RunId != Story.Read().RunId);
    TestTrue(TEXT("Timeout"), Other.AskTara(Other.Read().SceneInstance, EPHQuestion::Open, true) == EPHCommit::Applied);
    TestTrue(TEXT("Timeout history"), Other.Read().bTimedOut && Other.Read().Question == EPHQuestion::Open);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHHistoryTest, "PseudoHijack.Story.History",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPHHistoryTest::RunTest(const FString& Parameters)
{
    FPHStory Story;
    Story.EnterCabin();
    const auto Scene=Story.Read().SceneInstance;
    auto Choice=[](FName Id,FName Option,FName Route=NAME_None,bool Timeout=false)
    {
        FPHDecisionRecord D;
        D.Id=Id; D.Option=Option; D.Route=Route; D.bTimedOut=Timeout;
        return D;
    };
    TestTrue(TEXT("No early testimony"),Story.RecordAccounts(Scene)==EPHCommit::Invalid);
    TestTrue(TEXT("No skipped A"),Story.Commit(Scene,Choice(TEXT("B"),TEXT("Photo")))==EPHCommit::Invalid);
    TestTrue(TEXT("Bell"),Story.RecordBell(Scene)==EPHCommit::Applied);
    TestTrue(TEXT("Invalid path"),Story.AskTara(Scene,EPHQuestion::Lead,false,EPHPath::Low,-1)==EPHCommit::Invalid);
    TestTrue(TEXT("Lead"),Story.AskTara(Scene,EPHQuestion::Lead,false,EPHPath::Spill,2)==EPHCommit::Applied);
    TestTrue(TEXT("Repeat route"),Story.AskTara(Scene,EPHQuestion::Lead,false,EPHPath::Spill,2)==EPHCommit::Duplicate);
    TestTrue(TEXT("Cannot replace approach"),Story.AskTara(Scene,EPHQuestion::Lead,false,EPHPath::Rear,2)==EPHCommit::Conflict);
    TestTrue(TEXT("Accounts"),Story.RecordAccounts(Scene)==EPHCommit::Applied && Story.RecordAccounts(Scene)==EPHCommit::Duplicate);
    const auto& S=Story.Read();
    TestTrue(TEXT("Attribution"),S.Revision==3 && S.Evidence.Num()==4 && S.Evidence[1].Prompt==TEXT("Arjun.Yellow") &&
        S.Evidence[0].Prompt.IsNone() && S.Evidence[2].Kind==TEXT("Handled") && S.Evidence[3].Kind==TEXT("Recognised"));
    TestTrue(TEXT("Timeout forbidden"),Story.Commit(Scene,Choice(TEXT("B"),TEXT("Aid"),NAME_None,true))==EPHCommit::Invalid);
    Story.Commit(Scene,Choice(TEXT("B"),TEXT("Aid")));
    Story.Commit(Scene,Choice(TEXT("C"),TEXT("Public")));
    Story.Commit(Scene,Choice(TEXT("D"),TEXT("Help")));
    TestTrue(TEXT("Default E"),Story.Commit(Scene,Choice(TEXT("E"),TEXT("Listen"),NAME_None,true))==EPHCommit::Applied);
    TestTrue(TEXT("No bell route on lead"),Story.Commit(Scene,Choice(TEXT("F"),TEXT("Intervene"),TEXT("R5")))==EPHCommit::Invalid);
    TestTrue(TEXT("No public witness route"),Story.Commit(Scene,Choice(TEXT("F"),TEXT("Intervene"),TEXT("R6")))==EPHCommit::Invalid);
    TestTrue(TEXT("Supported R3"),Story.Commit(Scene,Choice(TEXT("F"),TEXT("Talk"),TEXT("R3")))==EPHCommit::Applied);
    FPHStory Loaded;
    auto Copy=S;
    Copy.Status.Add(TEXT("Hostage"),TEXT("Dead"));
    TestTrue(TEXT("Rebuild rather than trusting status"),Loaded.Restore(Copy) &&
        Loaded.Read().Status.FindRef(TEXT("Hostage"))==TEXT("Safe") && Loaded.Read().Decisions.Num()==6 &&
        Loaded.Read().Decisions[4].bTimedOut && Loaded.Read().Approach()==EPHPath::Spill);
    const auto Active=Loaded.Read().SceneInstance;
    TestTrue(TEXT("Old callback"),Loaded.Commit(Scene,Choice(TEXT("G"),TEXT("Sign")))==EPHCommit::Stale);
    Copy.Decisions[0].Revision=99;
    TestTrue(TEXT("Reject bad order"),!Loaded.Restore(Copy));
    Copy=S;
    Copy.Evidence[0].Source=TEXT("Wrong");
    TestTrue(TEXT("Reject forged provenance"),!Loaded.Restore(Copy) && Loaded.Read().SceneInstance==Active);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHCheckpointTest,"PseudoHijack.Story.Checkpoints",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPHCheckpointTest::RunTest(const FString&)
{
    FPHStory Run;
    Run.EnterCabin();
    const auto Id=Run.Read().SceneInstance;
    Run.RecordBell(Id);
    Run.AskTara(Id,EPHQuestion::Open,true,EPHPath::Spill,2);
    FPHCheckpoint P,Loaded;
    P.State=Run.Read();
    const auto Legacy=P.Encode(0);
    TestTrue(TEXT("Migration on copy"),FPHCheckpoint::Decode(Legacy,Loaded)==EPHRead::Valid &&
        Loaded.Encode()==P.Encode() && Legacy==P.Encode(0));
    TestTrue(TEXT("Pre-boarding save"),FPHCheckpoint::Decode(P.Encode(1),Loaded)==EPHRead::Valid &&
        !Loaded.Boarding.Pen && !Loaded.Boarding.Phone && !Loaded.Boarding.Coat);
    TestTrue(TEXT("Newer schema"),FPHCheckpoint::Decode(P.Encode(3),Loaded)==EPHRead::Future);
    for (int Mask=0; Mask<8; ++Mask)
    {
        auto Sample=P;
        Sample.Boarding={bool(Mask&1),bool(Mask&2),bool(Mask&4)};
        FPHCheckpoint Fresh;
        TestTrue(TEXT("Boarding observations survive reload and clear on replay"),
            FPHCheckpoint::Decode(Sample.Encode(),Loaded)==EPHRead::Valid &&
            Loaded.Encode()==Sample.Encode() && Loaded.Entry(1,Fresh) &&
            !Fresh.Boarding.Pen && !Fresh.Boarding.Phone && !Fresh.Boarding.Coat);
    }
    auto Broken=P.Encode();
    Broken.Last()^=1;
    TestTrue(TEXT("Checksum"),FPHCheckpoint::Decode(Broken,Loaded)==EPHRead::Invalid);
    P.State.Evidence[0].Source=TEXT("Unknown");
    TestTrue(TEXT("Wrong provenance"),FPHCheckpoint::Decode(P.Encode(),Loaded)==EPHRead::Invalid);
    P.State=Run.Read();
    P.State.Decisions[0].Revision++;
    TestTrue(TEXT("Wrong order"),FPHCheckpoint::Decode(P.Encode(),Loaded)==EPHRead::Invalid);
    P.State=Run.Read();
    P.State.Decisions[0].Option=TEXT("Invalid");
    TestTrue(TEXT("Unknown option"),FPHCheckpoint::Decode(P.Encode(),Loaded)==EPHRead::Invalid);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHOutcomesTest, "PseudoHijack.Story.AllHistories",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPHOutcomesTest::RunTest(const FString& Parameters)
{
    const TCHAR* Yes[]={TEXT("Open"),TEXT("Aid"),TEXT("Private"),TEXT("Help"),TEXT("Listen"),TEXT("Talk")};
    const TCHAR* No[]={TEXT("Lead"),TEXT("Photo"),TEXT("Public"),TEXT("Recover"),TEXT("Interrupt"),TEXT("Intervene")};
    const TCHAR* Endings[]={TEXT("EmptySeat"),TEXT("EveningShift"),TEXT("SameName"),TEXT("InMyOwnWords"),
        TEXT("MyVoice"),TEXT("OnTheRecord"),TEXT("BlankSpace")};
    const int Expected[]={24,48,40,12,28,28,12};
    TMap<FName,int32> Counts;
    for (int Bits=0; Bits<64; ++Bits)
    for (const TCHAR* Page : {TEXT("Sign"),TEXT("Silent"),TEXT("Accuse")})
    {
        FPHStory Run;
        Run.EnterCabin();
        Run.RecordBell(Run.Read().SceneInstance);
        auto RoundTrip=[&]()
        {
            FPHCheckpoint P,Loaded;
            P.State=Run.Read();
            const auto Bytes=P.Encode();
            return FPHCheckpoint::Decode(Bytes,Loaded)==EPHRead::Valid &&
                Loaded.State.Ending==P.State.Ending && Run.Restore(Loaded.State) &&
                Run.Read().SceneInstance!=P.State.SceneInstance && Run.Read().RunId==P.State.RunId;
        };
        for (int I=0; I<7; ++I)
        {
            FPHDecisionRecord D;
            D.Id=FName(*FString::Chr(TCHAR('A'+I)));
            D.Option=I==6 ? Page : (Bits & (32>>I)) ? Yes[I] : No[I];
            if (!RoundTrip()) { AddError(TEXT("Pre-commit checkpoint")); return false; }
            const auto Instance=Run.Read().SceneInstance;
            if (Run.Commit(Instance,D)!=EPHCommit::Applied || Run.Commit(Instance,D)!=EPHCommit::Duplicate)
            {
                AddError(FString::Printf(TEXT("Commit failed at %d mask %d"),I,Bits));
                return false;
            }
            if (!RoundTrip()) { AddError(TEXT("Post-commit checkpoint")); return false; }
            if (I==0) Run.RecordAccounts(Run.Read().SceneInstance);
            if (I==6)
            {
                FPHCheckpoint Parent;
                Parent.State=Run.Read();
                Parent.Delivered=3;
                const auto Original=Parent.Encode();
                for (int J=1; J<=4; ++J)
                {
                    FPHCheckpoint Child,Read;
                    const int Count[]={0,1,3,5};
                    if (!Parent.Entry(J,Child) || Child.Parent!=Parent.State.RunId ||
                        Child.State.RunId==Child.Parent || Child.State.Decisions.Num()!=Count[J-1] ||
                        Child.Delivered!=(J==1 ? 0 : 3) || (J==1 && Child.State.Evidence.Num()) ||
                        !Child.State.Ending.IsNone() || FPHCheckpoint::Decode(Child.Encode(),Read)!=EPHRead::Valid ||
                        Original!=Parent.Encode())
                    { AddError(TEXT("Chapter fork")); return false; }
                }
            }
            FPHChapterMap Map;
            Map.Show(Run.Read(),4);
            const int32 ExpectedChapter[]={1,2,2,3,3,4,4};
            const int32 ExpectedSteps[]={3,2,3,2,4,2,4};
            if (Map.Chapter!=ExpectedChapter[I] || Map.Steps.Num()!=ExpectedSteps[I] ||
                (Map.Steps.Last().Stage==TEXT("ENDING"))!=(I==6))
            {
                AddError(FString::Printf(TEXT("Early or missing route details after %s"),*D.Id.ToString()));
                return false;
            }
            for (const auto& Step : Map.Steps)
                if (Step.Slot<0 || Step.Slot>=Step.Count || Step.Visited.IsEmpty())
                {
                    AddError(TEXT("Invalid route selection"));
                    return false;
                }
            const auto& Clues=Run.Read().Evidence;
            auto HasClue=[&](FName Id)
            {
                return Clues.ContainsByPredicate([Id](const FPHEvidenceRecord& E){ return E.Id==Id; });
            };
            if (HasClue(TEXT("CuffPhoto"))!=(I>=1 && !(Bits&16)) ||
                HasClue(TEXT("CabinVideo"))!=(I>=3 && !(Bits&4)) ||
                HasClue(TEXT("HallAudio"))!=(I>=4 || (I>=2 && (Bits&8))))
            {
                AddError(FString::Printf(TEXT("Evidence mismatch after %s mask %d"),*D.Id.ToString(),Bits));
                return false;
            }
            for (int32 J=0; J<Clues.Num(); ++J)
            {
                if (FPHInvestigation::Reconstruct(Clues[J]).IsEmpty() ||
                    !FPHInvestigation::Compare(Run.Read(),J,J).IsEmpty())
                {
                    AddError(TEXT("Missing reconstruction or self-corroboration"));
                    return false;
                }
                for (int32 K=0; K<J; ++K)
                {
                    const auto Finding=FPHInvestigation::Compare(Run.Read(),J,K);
                    if (Finding.IsEmpty() || Finding!=FPHInvestigation::Compare(Run.Read(),K,J))
                    {
                        AddError(TEXT("Missing or order-dependent deduction"));
                        return false;
                    }
                }
            }
            if (I==1 || I==3 || I==5)
            {
                const auto Snapshot=Run.Read();
                if (!Run.Restore(Snapshot) || Run.Read().SceneInstance==Instance || Run.Read().RunId!=Snapshot.RunId ||
                    Run.Read().Revision!=Snapshot.Revision || !Run.Read().Ending.IsNone())
                {
                    AddError(TEXT("Invalid restoration after B, D or F"));
                    return false;
                }
            }
        }
        const auto& S=Run.Read();
        const bool HostageLost=(Bits&1) && !(Bits&6);
        const bool FaizLost=!(Bits&1) && !(Bits&16);
        const bool Documented=(Bits&32) && (!(Bits&16) || !(Bits&4));
        const bool Challenge=(Bits&8) || !(Bits&4);
        const int ExpectedId=HostageLost ? 0 : FaizLost ? 1 : S.Option(TEXT("G"))==TEXT("Accuse") ? 2 :
            S.Option(TEXT("G"))==TEXT("Sign") ? (Documented ? 3 : 4) : (Challenge ? 5 : 6);
        if (S.Ending!=Endings[ExpectedId] || S.Decisions.Num()!=7 || S.Option(TEXT("G"))!=Page ||
            (S.Status.FindRef(TEXT("Hostage"))==TEXT("Dead"))!=HostageLost ||
            (S.Status.FindRef(TEXT("Faiz"))==TEXT("Dead"))!=FaizLost ||
            (S.Status.FindRef(TEXT("CabinPhone"))==TEXT("Crushed"))!=bool(Bits&4) ||
            (S.Relationships.FindRef(TEXT("Leela"))==TEXT("Ready"))!=bool(Bits&16) ||
            S.Status.FindRef(TEXT("HallAudio"))!=TEXT("Available"))
        {
            AddError(FString::Printf(TEXT("Outcome mismatch for mask %d page %s"),Bits,Page));
            return false;
        }
        ++Counts.FindOrAdd(S.Ending);
    }
    for (int I=0; I<7; ++I) TestEqual(Endings[I],Counts.FindRef(Endings[I]),Expected[I]);
    return true;
}

// Standalone development game only. A second StartPlay must see the original session.
void RunPHReloadTest(UWorld* World)
{
    static FGuid FirstScene;
    static FGuid FirstRun;
    UPHNarrativeSubsystem* Session = World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    APHPlayerController* PC = Cast<APHPlayerController>(World->GetFirstPlayerController());
    const FPHStorySnapshot Before = Session->GetSnapshot();
    bool bPass = PC && Cast<APHCharacter>(PC->GetPawn()) && Before.SceneInstance.IsValid();
    if (bPass && !FirstRun.IsValid())
    {
        FirstScene = Before.SceneInstance;
        FirstRun = Before.RunId;
        bPass = Session->RecordBell(FirstScene) == EPHCommit::Applied
            && PC->PresentedStory.Revision == 1
            && Session->RecordBell(FirstScene) == EPHCommit::Duplicate
            && Session->AskTara(FirstScene, EPHQuestion::Lead) == EPHCommit::Applied
            && Session->AskTara(FirstScene, EPHQuestion::Lead) == EPHCommit::Duplicate
            && Session->ExpireQuestion(FirstScene) == EPHCommit::Conflict
            && PC->GetDecisionCount() == 1 && PC->PresentedStory.Revision == 2;
        if (bPass)
        {
            UE_LOG(LogTemp, Display, TEXT("PHTestReload: committed once, reloading Entry"));
            UGameplayStatics::OpenLevel(World, TEXT("/Engine/Maps/Entry"));
            return;
        }
    }
    else if (bPass)
    {
        bPass = Before.RunId == FirstRun && Before.SceneInstance != FirstScene
            && Before.Revision == 2 && PC->PresentedStory.Question == EPHQuestion::Lead
            && Before.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Evidence.Row08.BagBell")))
            && Before.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Story.QuestionA.Lead")))
            && Session->AskTara(FirstScene, EPHQuestion::Open) == EPHCommit::Stale
            && PC->GetDecisionCount() == 0;
    }
    UE_LOG(LogTemp, Display, TEXT("PHTestReload: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"));
    FPlatformMisc::RequestExitWithStatus(false, bPass ? 0 : 1);
}
#endif
