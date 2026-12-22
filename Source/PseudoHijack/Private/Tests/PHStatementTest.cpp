#if WITH_DEV_AUTOMATION_TESTS
#include "Session/PHNarrativeSubsystem.h"
#include "World/PHCharacter.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"

FString ValidatePHRuntime();

namespace
{
    // Three independent runs. The two fatal branches must still accept and retain a statement.
    bool PreparePage(FPHCheckpointStore& Store,int Index)
    {
        FPHStory Run;
        Run.EnterCabin();
        const auto Scene=Run.Read().SceneInstance;
        if (Run.RecordBell(Scene)!=EPHCommit::Applied ||
            Run.AskTara(Scene,Index==0 ? EPHQuestion::Open : EPHQuestion::Lead,false,EPHPath::Low,1)!=EPHCommit::Applied ||
            Run.RecordAccounts(Scene)!=EPHCommit::Applied) return false;
        const FName Options[]={TEXT("Photo"),TEXT("Public"),TEXT("Recover"),
            Index==0 ? TEXT("Listen") : TEXT("Interrupt"),Index==2 ? TEXT("Intervene") : TEXT("Talk")};
        for (int I=0; I<5; ++I)
        {
            FPHDecisionRecord D;
            D.Id=FName(*FString::Chr('B'+I));
            D.Option=Options[I];
            if (Run.Commit(Scene,D)!=EPHCommit::Applied) return false;
        }
        FPHCheckpoint Point;
        Point.State=Run.Read();
        Point.Delivered=3;
        Store.Queue(Store.Manual(Index+1),Point);
        return true;
    }
}

void RunPHStatementTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Session=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    auto& Store=*Session->Saves;
    auto End=[](bool Success,const FString& Detail)
    {
        UE_LOG(LogTemp,Display,TEXT("PHStatements: %s %s"),Success ? TEXT("PASS") : TEXT("FAIL"),*Detail);
        FPlatformMisc::RequestExitWithStatus(false,Success ? 0 : 1);
    };
    if (!Store.Prefix.StartsWith(TEXT("PH68QA_"))) { End(false,TEXT("missing isolated test ID")); return; }
    Pawn->Mission.StopOpening();
    Pawn->Mission.Beat=EPHBeat::Statement;
    const bool Prepare=FParse::Param(FCommandLine::Get(),TEXT("PHPreparePages"));
    const bool Verify=FParse::Param(FCommandLine::Get(),TEXT("PHVerifyPages"));
    if (Prepare)
    {
        const auto Failure=ValidatePHRuntime();
        if (!Failure.IsEmpty()) { End(false,Failure); return; }
        for (int I=0; I<3; ++I)
            if (!PreparePage(Store,I)) { End(false,TEXT("fixture creation")); return; }
    }
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Index=0,Stage=0,Age=0](void) mutable
    {
        auto& Disk=*Session->Saves;
        auto& Mission=Pawn->Mission;
        if (++Age>120 || Disk.Failed()) { End(false,TEXT("storage failure or timeout")); return; }
        if (Disk.Busy()) return;
        if (Index==3)
        {
            if (Prepare) UE_LOG(LogTemp,Display,TEXT("PHRuntime: PASS 192 histories, 127 decision points, 7 endings"));
            End(true,Prepare ? TEXT("fixtures") : Verify ? TEXT("reload") : TEXT("choices"));
            return;
        }
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::E};
        const FName Pages[]={TEXT("Sign"),TEXT("Silent"),TEXT("Accuse")};
        const FName Expected[]={TEXT("InMyOwnWords"),TEXT("EmptySeat"),TEXT("EveningShift")};
        auto Key=[&](bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Keys[Index],
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const auto Before=Disk.Inspect(Disk.Manual(Index+1));
        if (Before.Result!=EPHRead::Valid || Before.Best.Anchor()!=TEXT("FinalPage") ||
            !Before.Best.State.Ending.IsNone() || Before.Best.Delivered!=3)
        { End(false,TEXT("invalid pre-statement save")); return; }
        if (Prepare) { ++Index; return; }
        const auto After=Disk.Inspect(Disk.Auto(Before.Best.State.RunId));
        if (Stage==0)
        {
            if ((Verify && (After.Result!=EPHRead::Valid || After.Best.Anchor()!=TEXT("Outcome"))) ||
                !Session->LoadCheckpoint(Verify ? After.Best : Before.Best))
            { End(false,TEXT("restore")); return; }
            Session->EnterCabin();
            Mission.Record=Session->GetSnapshot();
            Stage=Verify ? 3 : 1;
            return;
        }
        if (Stage==1) { Key(true); ++Stage; return; }
        if (Stage==2) { Key(false); ++Stage; return; }
        const auto& S=Mission.Record;
        if (S.RunId!=Before.Best.State.RunId || S.Decisions.Num()!=7 || S.Ending!=Expected[Index] ||
            S.Option(TEXT("G"))!=Pages[Index] || S.Revision!=Before.Best.State.Revision+1 ||
            After.Result!=EPHRead::Valid || After.Best.State.Option(TEXT("G"))!=Pages[Index] ||
            After.Best.State.Ending!=Expected[Index] || After.Best.Delivered!=3)
        { End(false,FString::Printf(TEXT("slot %d result %s"),Index+1,*S.Ending.ToString())); return; }
        UE_LOG(LogTemp,Display,TEXT("PHStatement %s / %s"),*Pages[Index].ToString(),*S.Ending.ToString());
        ++Index;
        Stage=0;
    }),.25f,true,.65f);
}
#endif
