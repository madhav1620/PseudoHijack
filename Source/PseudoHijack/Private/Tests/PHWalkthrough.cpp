#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"

// One standalone process, seven Entry loads. Only inputs move the player.
void RunPHWalkthrough(UWorld* World)
{
    static int32 Visit=-1;
    static FGuid PreviousRun;
    ++Visit;
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Session=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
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
                if (Check(TEXT("Opening"),M.Active() && M.Beat==EPHBeat::Intro)) Press(EKeys::F2);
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
            Next(); break;
        case 1:
            if (M.Beat==EPHBeat::Approach) Next();
            break;
        case 2:
            if (Visit==2) Walk(EKeys::W,M.Retries==1);
            else Next();
            break;
        case 3:
            if (Age<4) break;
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
            if (Check(TEXT("Question"),M.Beat==EPHBeat::Question)) Press(Blend ? EKeys::Two : EKeys::One);
            break;
        case 12: case 13: case 14:
            if (Check(TEXT("Witness"),M.Beat==EPHBeat::Testimony && M.Speaker==Step-12)) Press(EKeys::E);
            break;
        case 15:
            if (!Check(TEXT("FieldNotes"),M.Beat==EPHBeat::Report && M.Record.Revision==3 && M.Record.Decisions.Num()==1 && M.Record.Evidence.Num()==4 &&
                M.Record.Question==(Blend ? EPHQuestion::Lead : EPHQuestion::Open))) return;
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
            UE_LOG(LogTemp,Display,TEXT("PHWalkthrough: PASS"));
            FPlatformMisc::RequestExitWithStatus(false,0);
            Next(); break;
        }
    }),.1f,true,.8f);
}
#endif
