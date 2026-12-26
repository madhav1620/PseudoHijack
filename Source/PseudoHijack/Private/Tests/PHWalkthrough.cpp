#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "PHProfile.h"

// One standalone process, seven Entry loads. Only inputs move the player.
void RunPHWalkthrough(UWorld* World)
{
    static int32 Visit=-1;
    static FGuid PreviousRun;
    const bool Profile=FParse::Param(FCommandLine::Get(),TEXT("PHProfile"));
    ++Visit;
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Session=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    if (Profile)
    {
        if (!Session->Saves->Prefix.StartsWith(TEXT("PH68QA_")) || FApp::UseFixedTimeStep())
        { FPlatformMisc::RequestExitWithStatus(false,1); return; }
        if (Visit!=0)
        {
            const auto& State=Pawn->Mission;
            if (Visit==3 && State.Beat==EPHBeat::Boarding && State.Boarding.Pen && State.Boarding.Coat &&
                State.Boarding.Phone && !State.Locked() && State.Record.RunId!=PreviousRun)
                PHProfile::Restored(World);
            else FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        Visit=2;
        Session->PauseChoices=true;
        PHProfile::Begin(World);
    }
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Step=0,Age=0,Held=EKeys::Invalid,Tap=EKeys::Invalid]() mutable
    {
        auto& M=Pawn->Mission;
        const FVector P=Pawn->GetActorLocation();
        auto Send=[&](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        auto Check=[&](const TCHAR* Name,bool Ok)
        {
            UE_LOG(LogTemp,Display,TEXT("PHWalk %s %s visit=%d step=%d seconds=%.2f %s"),
                Name,Ok?TEXT("OK"):TEXT("FAIL"),Visit,Step,World->GetTimeSeconds(),*P.ToString());
            if (!Ok) FPlatformMisc::RequestExitWithStatus(false,1);
            return Ok;
        };
        if (Profile && !Tap.IsValid() && PHProfile::Wait(World,Step)) return;
        if (++Age>190) { Check(TEXT("Stalled"),false); return; }
        if (Tap.IsValid()) { Send(Tap,false); Tap=EKeys::Invalid; return; }
        auto Next=[&]() { ++Step; Age=0; };
        auto Press=[&](FKey K) { Send(K,true); Tap=K; Next(); };
        auto Walk=[&](FKey K,bool Arrived)
        {
            if (!Held.IsValid()) { Send(K,true); Held=K; }
            else if (Arrived) { Send(Held,false); Held=EKeys::Invalid; Next(); }
        };
        const bool Rear=Visit==6, Blend=Visit==5;
        const auto Path=Rear ? EPHPath::Rear : Blend ? EPHPath::Group : EPHPath::Low;
        switch (Step)
        {
        case 0:
            if (Visit==0)
            {
                M.OpenSlots(EPHMenu::Access);
                if (!Check(TEXT("AccessPanel"),M.Menu==EPHMenu::Access && M.Slots.IsEmpty())) return;
                M.StepSlot(-1);
                if (!Check(TEXT("AccessWrap"),M.Selection==3)) return;
                for (int I=0; I<M.AccessCount; ++I)
                {
                    M.StepSlot(1);
                    M.ChooseSlot();
                    if (!Check(TEXT("Setting"),M.Enabled(I))) return;
                }
                M.CloseSlots();
                if (Check(TEXT("Boarding"),M.Active() && M.Beat==EPHBeat::Boarding)) Press(EKeys::F2);
                return;
            }
            if (Visit==1 || Visit==3)
            {
                if (Check(TEXT("Training"),!M.Active() && Session->bDrills)) Press(EKeys::F2);
                return;
            }
            if (Visit==4)
            {
                if (Check(TEXT("ReportRoundTrip"),M.Beat==EPHBeat::Report && M.Route==EPHPath::Low &&
                    M.Retries==1 && M.Record.RunId==PreviousRun && M.Record.Question==EPHQuestion::Open))
                    Press(EKeys::R);
                return;
            }
            if (!Check(TEXT("FreshRun"),M.Active() && M.Record.RunId!=PreviousRun &&
                M.Record.Question==EPHQuestion::Unasked && M.Retries==0 && M.Route==EPHPath::None)) return;
            PreviousRun=M.Record.RunId;
            if (!Check(TEXT("FreshBoarding"),M.Beat==EPHBeat::Boarding && !M.Boarding.Pen && !M.Boarding.Coat)) return;
            if (!Profile) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Boarding72.png"),true,false);
            Step=30; break;
        case 30: Walk(EKeys::W,P.X<=1875); break;
        case 31:
            if (Check(TEXT("Phone"),M.Boarding.Phone && !M.Record.Revision)) Press(EKeys::E);
            break;
        case 32:
            if (!Check(TEXT("Packet"),M.Beat==EPHBeat::Packet && M.Locked() && !M.Boarding.Pen)) return;
            if (!Profile) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Packet72.png"),true,false);
            Press(EKeys::Gamepad_FaceButton_Left);
            break;
        case 33:
            if (!Check(TEXT("Pen"),M.Boarding.Pen && !M.Locked() && PC->GetViewTarget()==Pawn)) return;
            if (Visit==2) Next(); else Step=38;
            break;
        case 34: Walk(EKeys::W,P.X<306); break;
        case 35: Press(EKeys::E); break;
        case 36:
            if (!Check(TEXT("Coat"),M.Beat==EPHBeat::Coat)) return;
            if (!Profile) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Coat72.png"),true,false);
            Press(EKeys::E);
            break;
        case 37:
            if (!M.Boarding.Coat) { Check(TEXT("Cuff"),false); return; }
            if (!Held.IsValid() && Session->Saves->Prefix.StartsWith(TEXT("PH68QA_")))
                Session->Saves->Queue(Session->Saves->Manual(3),Session->Resume);
            Walk(EKeys::S,P.X>=1335);
            if (Step==38) Step=39;
            break;
        case 38: Walk(EKeys::W,P.X<=1410); break;
        case 39:
            if (Check(TEXT("Departure"),M.Boarding.Pen && M.Boarding.Coat==(Visit==2) && !M.Record.Revision))
                Press(EKeys::E);
            break;
        case 40:
            if (Check(TEXT("Crash"),M.Beat==EPHBeat::Intro)) { Step=1; Age=0; }
            break;
        case 1:
            if (M.Beat==EPHBeat::Approach) Next();
            break;
        case 2:
            if (Visit==2) Walk(EKeys::W,M.Retries==1);
            else if (Blend) Press(EKeys::R);
            else Next();
            break;
        case 3:
            if (Age<4) break;
            if (Blend && !Check(TEXT("ManualRetry"),M.Caption().StartsWith(TEXT("Row 10")) && M.Boarding.Pen)) return;
            if (!Check(TEXT("Anchor"),P.X>1310 && M.Record.Revision==1 && M.Retries==(Visit==2 ? 1 : 0))) return;
            if (Rear) Next();
            else Press(Blend ? EKeys::E : EKeys::C);
            break;
        case 4: if (Rear) Walk(EKeys::S,P.X>=2000); else Next(); break;
        case 5: if (Rear) Walk(EKeys::A,P.Y>=450); else Next(); break;
        case 6: if (Rear) Walk(EKeys::W,P.X<=1350); else Next(); break;
        case 7:
            if (Rear) Press(EKeys::E);
            else if (Check(TEXT("Cover"),Blend ? M.bGroup : Pawn->IsCrouched())) Next();
            break;
        case 8:
            if (Rear)
            {
                if (M.Window<=0) { Check(TEXT("MissedWindow"),false); return; }
                Walk(EKeys::D,P.Y<=0);
            }
            else Next();
            break;
        case 9: Walk(EKeys::W,P.X<=1135); break;
        case 10:
            if (Check(TEXT("ReachedTara"),M.Route==Path && M.Retries==(Visit==2 ? 1 : 0))) Press(EKeys::E);
            break;
        case 11:
            if (Check(TEXT("Question"),M.Beat==EPHBeat::Question && M.Prompt.bPaused &&
                M.Prompt.Remaining==M.Prompt.Duration && (Profile || M.Enabled(0)))) Press(Blend ? EKeys::Two : EKeys::One);
            break;
        case 12: case 13: case 14:
            if (Check(TEXT("Witness"),M.Beat==EPHBeat::Testimony && M.Speaker==Step-12)) Press(EKeys::E);
            break;
        case 15:
            if (!Check(TEXT("FieldNotes"),M.Beat==EPHBeat::Report && M.Record.Revision==3 && M.Record.Decisions.Num()==1 && M.Record.Evidence.Num()==4 &&
                M.Record.Question==(Blend ? EPHQuestion::Lead : EPHQuestion::Open))) return;
            if (!Check(TEXT("BoardingRecap"),M.Boarding.Pen && M.Boarding.Phone && M.Boarding.Coat==(Visit==2))) return;
            if (Profile)
            {
                if (Session->Saves->Busy()) return;
                M.OpenSlots(EPHMenu::Load);
                if (!Check(TEXT("LoadMenu"),M.Menu==EPHMenu::Load && M.Slots.Num()>=3)) return;
                M.Selection=M.Slots.Num()-1;
                M.ChooseSlot();
                PHProfile::StartLoad();
                M.ChooseSlot();
                Check(TEXT("Loading"),Session->Restoring());
                return;
            }
            if (!Rear) { Press(Blend ? EKeys::R : EKeys::F2); return; }
            Press(EKeys::T); break;
        case 16:
            if (Check(TEXT("ThreeRuns"),M.Map.RunCount==3 && M.Map.Chapter==1 && M.Map.Run==0))
                Press(EKeys::E);
            break;
        case 17:
            if (Check(TEXT("PriorLead"),M.Map.Run==1 && M.Map.Summary.Contains(TEXT("raincoat")) &&
                M.Record.Question==EPHQuestion::Open && Session->GetSnapshot().RunId==PreviousRun))
                Press(EKeys::Gamepad_FaceButton_Left);
            break;
        case 18:
            if (Check(TEXT("PriorLow"),M.Map.Run==2 && M.Map.Steps.Num()==4 &&
                M.Map.Steps[1].Visited==TEXT("Low approach") && Session->Recap(2).Decisions[0].Challenges==1))
                Press(EKeys::E);
            break;
        case 19:
            if (Check(TEXT("CurrentRear"),M.Map.Run==0 && M.Map.Steps.Num()==4 &&
                M.Map.Steps[1].Visited==TEXT("Rear diversion"))) Press(EKeys::Gamepad_LeftTrigger);
            break;
        case 20:
            if (!Check(TEXT("RecapClosed"),!M.Map.Active() && M.Record.RunId==PreviousRun &&
                M.Record.Revision==3 && M.Record.Evidence.Num()==4)) return;
            if (Session->Saves->Busy()) return;
            UE_LOG(LogTemp,Display,TEXT("PHWalkthrough: PASS"));
            FPlatformMisc::RequestExitWithStatus(false,0);
            Next(); break;
        }
    }),.1f,true,.8f);
}

void RunPHBoardingRead(UWorld* World)
{
    auto* Pawn=CastChecked<APHCharacter>(World->GetFirstPlayerController()->GetPawn());
    auto* Session=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    static bool Requested=false;
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,[=,Wait=0]() mutable
    {
        auto& Store=*Session->Saves;
        if (Store.Busy() && !Store.Failed() && Wait++<80) return;
        auto& M=Pawn->Mission;
        const auto Before=Store.Inspect(Store.Manual(3));
        const auto Parent=Store.Inspect(Store.Auto(Before.Best.State.RunId));
        const bool Valid=Store.Prefix.StartsWith(TEXT("PH68QA_")) && Before.Result==EPHRead::Valid &&
            Before.Best.Anchor()==TEXT("AfterPen") && Parent.Result==EPHRead::Valid &&
            Parent.Best.Anchor()==TEXT("FieldNotes") && !Store.Busy();
        if (Valid && !Requested)
        {
            M.OpenSlots(EPHMenu::Load);
            if (M.Menu==EPHMenu::Load && M.Slots.Last().Key==Store.Manual(3))
            {
                M.Selection=M.Slots.Num()-1;
                Requested=true;
                M.ChooseSlot();
                M.ChooseSlot();
                if (Session->Restoring()) return;
            }
        }
        const bool Passed=Valid && Requested && M.Beat==EPHBeat::Boarding && M.Boarding.Pen &&
            M.Boarding.Phone && M.Boarding.Coat && M.Record.Revision==0 && M.Record.Evidence.IsEmpty() &&
            M.Record.RunId!=Before.Best.State.RunId && Session->Resume.Parent==Before.Best.State.RunId;
        UE_LOG(LogTemp,Display,TEXT("PHBoardingRead: %s"),Passed ? TEXT("PASS") : TEXT("FAIL"));
        FPlatformMisc::RequestExitWithStatus(false,Passed ? 0 : 1);
    }),.2f,true,.8f);
}
#endif
