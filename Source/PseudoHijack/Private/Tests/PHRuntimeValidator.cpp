#if WITH_DEV_AUTOMATION_TESTS
#include "Session/PHCheckpoint.h"
#include "Story/PHChapterMap.h"
#include "Misc/AutomationTest.h"

namespace PHValidation
{
    const FName Actions[][3]={
        {TEXT("Open"),TEXT("Lead")},{TEXT("Aid"),TEXT("Photo")},
        {TEXT("Private"),TEXT("Public")},{TEXT("Help"),TEXT("Recover")},
        {TEXT("Listen"),TEXT("Interrupt")},{TEXT("Talk"),TEXT("Intervene")},
        {TEXT("Sign"),TEXT("Silent"),TEXT("Accuse")}
    };
    const FName Endings[]={TEXT("EmptySeat"),TEXT("EveningShift"),TEXT("SameName"),
        TEXT("InMyOwnWords"),TEXT("MyVoice"),TEXT("OnTheRecord"),TEXT("BlankSpace")};

    // Check the approved consequences independently of the implementation at every prefix.
    FString Inspect(const FPHStorySnapshot& S,const FString& Path)
    {
        const int N=Path.Len();
        if (S.Decisions.Num()!=N || S.Revision!=N+(N ? 2 : 1)) return TEXT("committed step");
        for (int I=0; I<N; ++I)
        {
            const auto& D=S.Decisions[I];
            if (D.Id!=FName(*FString::Chr('A'+I)) || D.Revision!=(I ? I+3 : 2) ||
                D.Option!=Actions[I][Path[I]-'0'] || D.bTimedOut) return TEXT("decision log");
        }
        auto First=[&](int I){ return N>I && Path[I]=='0'; };
        auto Second=[&](int I){ return N>I && Path[I]=='1'; };
        const bool HostageLost=First(5) && Second(3) && Second(4);
        const bool FaizLost=Second(5) && Second(1);
        TMap<FName,FName> Status,Ties;
        Status.Add(TEXT("Hostage"),N<6 ? TEXT("Held") : HostageLost ? TEXT("Dead") : TEXT("Safe"));
        Status.Add(TEXT("Faiz"),N<6 ? TEXT("Active") : FaizLost ? TEXT("Dead") : TEXT("Restrained"));
        Status.Add(TEXT("HallAudio"),TEXT("Available"));
        if (N) Ties.Add(TEXT("Witnesses"),First(0) ? TEXT("Independent") : TEXT("SharedPrompt"));
        if (N>=2)
        {
            Ties.Add(TEXT("Leela"),First(1) ? TEXT("Ready") : TEXT("Occupied"));
            Status.Add(TEXT("Photo"),First(1) ? TEXT("Unavailable") : TEXT("Retained"));
        }
        if (N>=3) Ties.Add(TEXT("Joseph"),First(2) ? TEXT("WillCorrect") : TEXT("PublicAccount"));
        if (N>=4)
        {
            Ties.Add(TEXT("Meera"),First(3) ? TEXT("WillIntercede") : TEXT("Withdrawn"));
            Status.Add(TEXT("CabinPhone"),First(3) ? TEXT("Crushed") : TEXT("Recovered"));
        }
        if (N>=5) Ties.Add(TEXT("Faiz"),First(4) ? TEXT("Listening") : TEXT("Refuses"));
        for (const auto& Pair : Status) if (S.Status.FindRef(Pair.Key)!=Pair.Value) return Pair.Key.ToString();
        for (const auto& Pair : Ties) if (S.Relationships.FindRef(Pair.Key)!=Pair.Value) return Pair.Key.ToString();
        if (Status.Num()!=S.Status.Num() || Ties.Num()!=S.Relationships.Num()) return TEXT("premature flag");

        const FName Prompt=Second(0) ? FName(TEXT("Arjun.Yellow")) : NAME_None;
        TArray<FPHEvidenceRecord> Expected;
        auto Add=[&](FName Id,FName Source,FName Kind,int Revision,FName Cue=NAME_None)
        {
            auto& E=Expected.AddDefaulted_GetRef();
            E.Id=Id; E.Source=Source; E.Kind=Kind; E.Revision=Revision; E.Prompt=Cue;
        };
        Add(TEXT("BagBell"),TEXT("TaraBag"),TEXT("Heard"),1);
        if (N)
        {
            Add(TEXT("Claim"),TEXT("Tara"),TEXT("Heard"),3,Prompt);
            Add(TEXT("Fabric"),TEXT("Leela"),TEXT("Handled"),3,Prompt);
            Add(TEXT("Wording"),TEXT("Joseph"),TEXT("Recognised"),3,Prompt);
        }
        if (Second(1)) Add(TEXT("CuffPhoto"),TEXT("Photographer"),TEXT("Saw"),4);
        if (First(2)) Add(TEXT("HallAudio"),TEXT("JosephPacket"),TEXT("Heard"),5);
        if (Second(3)) Add(TEXT("CabinVideo"),TEXT("MeeraPhone"),TEXT("Saw"),6);
        if (N>=5 && Second(2)) Add(TEXT("HallAudio"),TEXT("JosephPacket"),TEXT("Heard"),7);
        if (S.Evidence.Num()!=Expected.Num()) return TEXT("missing or extra evidence");
        for (int I=0; I<Expected.Num(); ++I)
        {
            const auto& A=Expected[I];
            const auto& B=S.Evidence[I];
            if (A.Id!=B.Id || A.Source!=B.Source || A.Kind!=B.Kind || A.Prompt!=B.Prompt ||
                A.Revision!=B.Revision) return A.Id.ToString();
        }
        if (S.Facts.Num()!=(N ? 3 : 1) || S.Question!=(!N ? EPHQuestion::Unasked :
            First(0) ? EPHQuestion::Open : EPHQuestion::Lead)) return TEXT("question facts");
        if (N<7) return S.Ending.IsNone() ? FString() : FString(TEXT("premature ending"));

        const bool Documented=First(0) && (Second(1) || Second(3));
        const bool Challenge=First(2) || Second(3);
        const int Ending=HostageLost ? 0 : FaizLost ? 1 : Path[6]=='2' ? 2 :
            First(6) ? (Documented ? 3 : 4) : (Challenge ? 5 : 6);
        if (S.Ending!=Endings[Ending]) return TEXT("ending");
        FPHChapterMap Map;
        Map.Show(S);
        const TCHAR* Labels[]={TEXT("Sign"),TEXT("Stay silent"),TEXT("Accuse")};
        if (Map.Steps.Num()<4 || Map.Steps.Last().Stage!=TEXT("ENDING") ||
            Map.Steps.Last(1).Stage!=TEXT("CHOICE G") || Map.Steps.Last(1).Slot!=Path[6]-'0' ||
            Map.Steps.Last(1).Visited!=Labels[Path[6]-'0']) return TEXT("final page");
        return {};
    }

    struct FValidator
    {
        int Counts[7][3]={};
        int Nodes=0;
        FString Failure;

        bool Visit(const FPHStory& Run,const FString& Path)
        {
            auto Fail=[&](const FString& Rule)
            {
                Failure=FString::Printf(TEXT("Path [%s], %s"),*Path,*Rule);
                return false;
            };
            const int N=Path.Len();
            const auto Problem=Inspect(Run.Read(),Path);
            if (!Problem.IsEmpty()) return Fail(Problem);
            FPHCheckpoint Point,Decoded;
            Point.State=Run.Read();
            Point.Delivered=N ? 3 : 0;
            FPHStory Restored;
            if (FPHCheckpoint::Decode(Point.Encode(),Decoded)!=EPHRead::Valid ||
                !Restored.Restore(Decoded.State) || Restored.Read().RunId!=Run.Read().RunId ||
                !Inspect(Restored.Read(),Path).IsEmpty()) return Fail(TEXT("checkpoint"));
            const auto Scene=Restored.Read().SceneInstance;
            if (N==7)
            {
                for (int I=0; I<7; ++I)
                    if (Restored.Read().Ending==Endings[I]) ++Counts[I][Path[6]-'0'];
                const auto& G=Restored.Read().Decisions.Last();
                FPHDecisionRecord Other=G;
                Other.Option=Actions[6][(Path[6]-'0'+1)%3];
                if (Restored.Commit(Scene,G)!=EPHCommit::Duplicate ||
                    Restored.Commit(Scene,Other)!=EPHCommit::Conflict ||
                    !Inspect(Restored.Read(),Path).IsEmpty()) return Fail(TEXT("rewritten final page"));
                return true;
            }
            ++Nodes;
            FPHDecisionRecord D;
            D.Id=FName(*FString::Chr('A'+N));
            if (Restored.Commit(Scene,D)!=EPHCommit::Invalid) return Fail(TEXT("missing choice accepted"));
            if (N<6)
            {
                FPHDecisionRecord Skip;
                Skip.Id=TEXT("G"); Skip.Option=TEXT("Sign");
                if (Restored.Commit(Scene,Skip)!=EPHCommit::Invalid) return Fail(TEXT("skipped decision"));
            }
            for (int I=0; I<(N==6 ? 3 : 2); ++I)
            {
                FPHStory Next=Restored;
                D.Option=Actions[N][I];
                if (Next.Commit(Run.Read().SceneInstance,D)!=EPHCommit::Stale ||
                    Next.Commit(Scene,D)!=EPHCommit::Applied) return Fail(TEXT("blocked ")+D.Option.ToString());
                if (!N && Next.RecordAccounts(Scene)!=EPHCommit::Applied) return Fail(TEXT("witness join"));
                if (!Visit(Next,Path+FString::Chr('0'+I))) return false;
            }
            return true;
        }
    };
}

FString ValidatePHRuntime()
{
    using namespace PHValidation;
    FPHStory Start;
    Start.EnterCabin();
    Start.RecordBell(Start.Read().SceneInstance);
    FValidator Test;
    if (!Test.Visit(Start,FString())) return Test.Failure;
    if (Test.Nodes!=127) return TEXT("missing decision points");
    const int Expected[][3]={{8,8,8},{16,16,16},{0,0,40},{12,0,0},{28,0,0},{0,28,0},{0,12,0}};
    for (int I=0; I<7; ++I)
    {
        const auto& Row=Test.Counts[I];
        UE_LOG(LogTemp,Display,TEXT("PHRuntime %s sign=%d silent=%d accuse=%d"),*Endings[I].ToString(),Row[0],Row[1],Row[2]);
        for (int J=0; J<3; ++J) if (Row[J]!=Expected[I][J]) return Endings[I].ToString();
    }
    return {};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHRuntimeValidatorTest,"PseudoHijack.Story.RuntimeValidator",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FPHRuntimeValidatorTest::RunTest(const FString&)
{
    const auto Failure=ValidatePHRuntime();
    if (!Failure.IsEmpty()) AddError(Failure);
    return Failure.IsEmpty();
}
#endif
