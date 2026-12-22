#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHGameMode.h"
#include "World/PHInteractable.h"
#include "World/PHInventory.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

bool CheckPHGateFive(UWorld* World,APHCharacter* Player);

void RunPHRowTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());

    auto* Story=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    const bool Catch=FParse::Param(FCommandLine::Get(),TEXT("PHCatch"));
    const bool Spill=FParse::Param(FCommandLine::Get(),TEXT("PHSpill"));
    const bool CrowdTest=FParse::Param(FCommandLine::Get(),TEXT("PHCrowd"));
    const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("PHProbe"));
    const bool GuardTest=FParse::Param(FCommandLine::Get(),TEXT("PHGuard"));
    const bool Rear=FParse::Param(FCommandLine::Get(),TEXT("PHRear"));
    const bool Blend=FParse::Param(FCommandLine::Get(),TEXT("PHBlend"));
    const bool Leading=FParse::Param(FCommandLine::Get(),TEXT("PHLead"));
    const bool Silent=FParse::Param(FCommandLine::Get(),TEXT("PHSilent"));
    const bool Timed=FParse::Param(FCommandLine::Get(),TEXT("PHTimedChoices"));
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true,Last=EKeys::Invalid,Wait=0,Peak=0.f,Tasks=0,BeforeTalk=FRotator::ZeroRotator]() mutable
    {
        auto& M=Pawn->Mission;
        auto Check=[&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHRow %s %s at %s"),Label,Ok?TEXT("OK"):TEXT("FAIL"),*Pawn->GetActorLocation().ToString());
        };
        auto Key=[&](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
            Last=Down ? K : EKeys::Invalid;
        };
        if (Last.IsValid()) Key(Last,false);
        auto Go=[&](double X,double Y)
        {
            const FVector Goal(X,Y,Pawn->GetActorLocation().Z);
            Pawn->SetActorLocation(Goal,true);
            Check(TEXT("Walkable"),FVector::Dist2D(Goal,Pawn->GetActorLocation())<2);
        };
        auto Shot=[&](const TCHAR* Name)
        {
            if (Blend || Silent) return;
            FString File=FString(Name)+(Rear ? TEXT("Rear") : TEXT("Low"))+(Leading ? TEXT("Lead") : TEXT("Open"));
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/File+TEXT("37.png"),true,false);
        };
        switch(Stage++)
        {
        case 0:
            Check(TEXT("Bell"),M.Active() && M.Record.Revision==1 &&
                M.Record.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Evidence.Row08.BagBell"))));
            if (Probe) Key(EKeys::F3,true);
            Shot(TEXT("Bell"));
            break;
        case 1:
            if (M.Beat==EPHBeat::Intro && World->GetTimeSeconds()<13) { --Stage; break; }
            Check(TEXT("Start"),M.Beat==EPHBeat::Approach);
            if (Probe)
            {
                Check(TEXT("OverlayOn"),Pawn->bSenseDebug);
                Check(TEXT("GateFive"),CheckPHGateFive(World,Pawn));
            }
            {
                const FVector Eye(1260,340,159), Front(0,-1,0);
                Check(TEXT("Cone"),FPHPerception::InView(Eye,Front,{1250,-18,129}) &&
                    !FPHPerception::InView(Eye,Front,{1260,466,129}) &&
                    !FPHPerception::InView(Eye,Front,{1260,-400,129}));
                Check(TEXT("SolidSeat"),!FPHPerception::Clear(World,Pawn,{660,130,100},{540,130,100}) &&
                    !FPHPerception::Clear(World,Pawn,{660,130,115},{540,130,14}) &&
                    FPHPerception::Clear(World,Pawn,{660,-18,100},{540,-18,100}));
                FPHPerception Watch;
                FPHDisguise Shirt;
                for (int I=0; I<5; ++I) Watch.Update(.1f,false,true,Shirt,true);
                Check(TEXT("SoundOnly"),Watch.Notice==EPHNotice::Heard && Watch.Suspicion<=.48f && !Watch.bKnown);
                Watch.Update(1.f,false,false,Shirt,false);
                Check(TEXT("Quiet"),Watch.Notice==EPHNotice::Calm);
                Watch.Update(.31f,true,false,Shirt,false);
                Check(TEXT("Suspicious"),Watch.Notice==EPHNotice::Suspicious);
                Watch.Update(.2f,false,false,Shirt,false);
                Check(TEXT("Decays"),Watch.Notice==EPHNotice::Fading);
                Watch.Update(1.f,false,false,Shirt,false);
                Shirt.Change(false);
                Watch.Update(.2f,true,false,Shirt,false);
                FPHPerception Fresh;
                Fresh.Update(.2f,true,false,Shirt,false);
                Check(TEXT("RecognisesAfterChange"),Watch.bKnown && Watch.Suspicion>Fresh.Suspicion*1.5f);
                Watch.Update(7.f,false,false,Shirt,false);
                Check(TEXT("Forgets"),!Watch.bKnown && Watch.Notice==EPHNotice::Calm);
                Shirt.VisitLeela();
                Watch.Update(.2f,true,false,Shirt,false);
                Check(TEXT("EscortCue"),Watch.Suspicion<Fresh.Suspicion);
            }
            if (CrowdTest)
            {
                Go(2015,-18);
                Go(2015,466);
                Go(1340,466);
                PC->SetControlRotation(FRotator(-12,0,0));
                Stage=107;
                break;
            }
            Go(1250,-18);
            break;
        case 2:
            Check(TEXT("Sight"),M.FaizSense.Suspicion>0);
            if (Probe) Shot(TEXT("Perception"));
            if (GuardTest)
            {
                Check(TEXT("Investigate"),M.Patrol.Task==EPHGuardTask::Investigate && M.Patrol.Speed>0);
                Go(1370,-18);
                PC->SetControlRotation(FRotator(-12,110,0));
                Stage=100;
            }
            break;
        case 120:
            if (M.Patrol.Watch==EPHWatch::Left) Tasks|=1;
            if (M.Patrol.Watch==EPHWatch::ToRight) Tasks|=2;
            if (!M.CanCatch() && ++Wait<40) { --Stage; break; }
            Check(TEXT("RightWatch"),Tasks==3 && M.CanCatch() && M.WalkWindow()>4 && M.Patrol.Yaw>75);
            Shot(TEXT("Bottle"));
            if (Catch) Key(EKeys::Q,true);
            break;
        case 121:
            if (Spill && M.Bottle==EPHBottle::Rolling && ++Wait<60) { --Stage; break; }
            Check(TEXT("Choice"),Catch ? M.Bottle==EPHBottle::Caught && M.Patrol.Watch==EPHWatch::Right :
                M.Bottle==EPHBottle::Spilled && M.Patrol.Watch==EPHWatch::Spill);
            Check(TEXT("Opening"),M.WalkWindow()>4 && M.Record.Revision==1);
            Shot(Spill ? TEXT("WetFloor") : TEXT("Quiet"));
            Key(EKeys::W,true);
            Last=EKeys::Invalid;
            Wait=0;
            break;
        case 122:
            if (Pawn->GetActorLocation().X>1135 && ++Wait<6) { --Stage; break; }
            Key(EKeys::W,false);
            Check(TEXT("TimedApproach"),M.Retries==1 && M.Route==(Catch ? EPHPath::Timed : EPHPath::Spill) &&
                !Pawn->IsCrouched() && !M.bGroup && M.FaizSense.Suspicion==0);
            Wait=0;
            BeforeTalk=PC->GetControlRotation();
            Key(EKeys::E,true);
            Stage=12;
            break;
        case 107:
            Key(EKeys::LeftShift,true);
            Key(EKeys::W,true);
            Last=EKeys::Invalid;
            break;
        case 108:
            Check(TEXT("EarlyWarning"),M.ReportDelay>0);
            Key(EKeys::W,false);
            Key(EKeys::LeftShift,false);
            break;
        case 109:
            Check(TEXT("Cancelled"),M.ReportDelay==0 && M.Reports==0);
            Go(1340,466);
            break;
        case 110:
            Key(EKeys::LeftShift,true);
            Key(EKeys::W,true);
            Last=EKeys::Invalid;
            break;
        case 111:
            Check(TEXT("Witness"),M.ReportDelay>0 && M.Reports==0);
            Shot(TEXT("Witness"));
            break;
        case 112:
            Key(EKeys::W,false);
            Key(EKeys::LeftShift,false);
            Check(TEXT("ReportSent"),M.Reports==1 && M.ReportFlash>0 && M.Retries==0);
            break;
        case 113:
            Check(TEXT("ReportOnce"),M.Reports==1 && M.ReportDelay==0 && Story->GetSnapshot().Revision==1);
            UE_LOG(LogTemp,Display,TEXT("PHCrowdTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        case 100:
        {
            const auto& G=M.Patrol;
            if (G.Task==EPHGuardTask::Signal && !(Tasks&1))
            {
                Check(TEXT("Communication"),G.Signals==1 && M.Listeners!=0);
                const int Count=World->GetAuthGameMode<APHGameMode>()->AlarmedSeats();
                Check(TEXT("LocalPanic"),Count>0 && Count<60 && M.Reports==0);
                Shot(TEXT("Warning"));
                Tasks|=1;
            }
            if (G.Task==EPHGuardTask::Search && !(Tasks&2))
            {
                Check(TEXT("LastCue"),FMath::Abs(G.LastCue.X-1250)<2 && G.LastCue.Y<0 && G.Speed==0);
                Shot(TEXT("Search"));
                Tasks|=2;
            }
            if (G.Task==EPHGuardTask::Return && !(Tasks&4))
            {
                Tasks|=4;
                if (Probe) Key(EKeys::F3,true);
            }
            if (G.Task==EPHGuardTask::Patrol && G.Position.Y<200 && Tasks==7) Tasks|=8;
            if (G.Task==EPHGuardTask::Patrol && Tasks==15 && G.Position.Y>320) Tasks|=16;
            if (++Wait<55 && Tasks!=31) { --Stage; break; }
            if (Probe) Check(TEXT("OverlayOff"),!Pawn->bSenseDebug);
            Check(TEXT("Calmed"),World->GetAuthGameMode<APHGameMode>()->AlarmedSeats()==0);
            Check(TEXT("Recovery"),Tasks==31 && M.Listeners==0 && M.Retries==0 &&
                G.Signals==1 && M.FaizSense.Notice==EPHNotice::Calm && Story->GetSnapshot().Revision==1);
            UE_LOG(LogTemp,Display,TEXT("PHGuardTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
        case 3:
            Check(TEXT("Retry"),M.Retries==1 && Pawn->GetActorLocation().X>1300 && Story->GetSnapshot().Revision==1);
            if (Catch || Spill)
            {
                for (int FPS : {30,60})
                {
                    FPHGuard Loop;
                    int Openings=0;
                    bool Open=false;
                    for (int Frame=0; Frame<FPS*32; ++Frame)
                    {
                        Loop.Step(1.f/FPS,{},false);
                        if (!Open && Loop.Opening()>0) ++Openings;
                        Open=Loop.Opening()>0;
                    }
                    Check(TEXT("RepeatWatch"),Openings==2);
                    for (int Frame=0; Frame<FPS*15 && !Loop.Opening(); ++Frame)
                        Loop.Step(1.f/FPS,{},false);
                    Check(TEXT("WatchReady"),Loop.Opening()>0);
                    Loop.Step(1.f/FPS,TOptional<FVector>(FVector(1340,466,0)),false);
                    Check(TEXT("Interrupted"),Loop.Opening()==0 && Loop.Task==EPHGuardTask::Investigate);
                    Loop.Step(1.f/FPS,{},true);
                    Check(TEXT("RearPriority"),Loop.Opening()==0 && Loop.Task==EPHGuardTask::Diverted);
                }
                Check(TEXT("ResetSchedule"),M.Bottle==EPHBottle::Ready && M.WalkWindow()==0);
                Stage=120;
            }
            else if (Rear) Go(2015,-18);
            else Key(Blend ? EKeys::Gamepad_FaceButton_Left : EKeys::C,true);
            break;
        case 4:
            if (Rear) Go(2015,466);
            else Check(TEXT("Cover"),Blend ? M.bGroup : Pawn->IsCrouched());
            break;
        case 5: if (Rear) Go(1340,466); break;
        case 6:
            if (Rear)
            {
                Check(TEXT("Rear"),M.bRear);
                Key(EKeys::E,true);
            }
            break;
        case 7:
            if (Rear)
            {
                Check(TEXT("Distraction"),M.Window>10);
                Go(1340,215);
            }
            break;
        case 8: if (Rear)
            {
                Check(TEXT("Diverted"),M.Patrol.Task==EPHGuardTask::Diverted && M.Patrol.Signals==0);
                Go(1340,-18);
            } break;
        case 9: Go(1200,-18); break;
        case 10: Go(1125,-18); break;
        case 11:
            if (Blend) Check(TEXT("Queue"),M.GroupClear() && !M.Reports);
            Check(TEXT("Path"),M.Retries==1 && M.Route==(Rear ? EPHPath::Rear : Blend ? EPHPath::Group : EPHPath::Low));
            Shot(TEXT("Approach"));
            BeforeTalk=PC->GetControlRotation();
            Key(EKeys::E,true);
            break;
        case 12:
            Check(TEXT("Prompt"),M.Beat==EPHBeat::Question && M.Prompt.Id==TEXT("A"));
            Shot(TEXT("Countdown"));
            Key(EKeys::SpaceBar,true);
            break;
        case 13:
            Check(TEXT("Untimed"),M.Prompt.bPaused && M.Prompt.Remaining>10);
            Shot(TEXT("Question"));
            break;
        case 14:
            if (Silent) Key(EKeys::SpaceBar,true);
            else Key(Leading ? EKeys::Two : EKeys::Gamepad_DPad_Down,true);
            break;
        case 15:
            if (Silent && M.Beat==EPHBeat::Question && World->GetTimeSeconds()<33) { --Stage; break; }
            Check(TEXT("QuestionA"),M.Beat==EPHBeat::Testimony && M.Record.Revision==2 &&
                M.Record.Question==(Leading ? EPHQuestion::Lead : EPHQuestion::Open) && M.Record.bTimedOut==Silent);
            Check(TEXT("VoiceOrder"),M.Asking()!=Silent && (Silent || M.Caption().StartsWith(TEXT("ARJUN"))));
            Key(EKeys::One,true);
            break;
        case 16:
            Peak=FMath::Max(Peak,M.MouthWeight());
            if (!M.Asking() && M.MouthWeight()>.2f && Peak==M.MouthWeight()) Shot(TEXT("Tara"));
            if (++Wait<19) { --Stage; break; }
            Check(TEXT("WitnessPerformance"),Peak>.2f && M.MouthWeight()<.01f &&
                M.Caption().StartsWith(TEXT("TARA")) && PC->GetViewTarget()!=Pawn);
            Check(TEXT("SingleCommit"),Story->GetSnapshot().Revision==2 && M.Speaker==0);
            Key(EKeys::Q,true);
            Stage=160;
            break;
        case 160:
            Check(TEXT("ReplaySpeech"),M.SpeakingLine() && M.Asking()!=Silent &&
                M.Speaker==0 && Story->GetSnapshot().Revision==2 && PC->GetViewTarget()!=Pawn);
            Key(EKeys::E,true);
            Stage=17;
            break;
        case 17:
            Check(TEXT("CameraReturn"),PC->GetViewTarget()==Pawn && M.MouthWeight()<.01f &&
                !Pawn->GetMesh()->bHiddenInGame && PC->GetControlRotation().Equals(BeforeTalk,.1));
            Check(TEXT("Leela"),M.Speaker==1 && FString(M.Account(1)).Contains(TEXT("yellow"))==Leading);
            Shot(TEXT("Leela"));
            break;
        case 18: Key(EKeys::Gamepad_FaceButton_Left,true); break;
        case 19:
            Check(TEXT("Joseph"),M.Speaker==2 && FString(M.Account(2)).Contains(TEXT("Yellow"))==Leading);
            break; // Let the shared interact action return to idle between X and E.
        case 20: Key(EKeys::E,true); break;
        case 21:
            Check(TEXT("ReportRecord"),M.Record.Revision==3 && M.Record.Decisions.Num()==1 &&
                M.Record.Evidence.Num()==4 && M.Record.Approach()==M.Route &&
                M.Record.Decisions[0].Challenges==1 && M.Record.Decisions[0].bTimedOut==Silent &&
                M.Record.Evidence[0].Kind==TEXT("Heard") && M.Record.Evidence[1].Source==TEXT("Tara") &&
                M.Record.Evidence[2].Source==TEXT("Leela") && M.Record.Evidence[3].Source==TEXT("Joseph") &&
                M.Record.Evidence[3].Prompt.IsNone()!=Leading);
            if (Catch || Spill) Check(TEXT("RouteRecorded"),M.Route==(Catch ? EPHPath::Timed : EPHPath::Spill));
            Check(TEXT("Report"),M.Beat==EPHBeat::Report && M.Retries==1); Shot(TEXT("Report")); break;
        case 22:
            Key(EKeys::Gamepad_FaceButton_Left,true);
            Stage=130;
            break;
        case 130:
            Check(TEXT("Review"),M.Review.Cursor==0 && M.Review.Pinned==INDEX_NONE);
            Key(EKeys::Two,true);
            break;
        case 131:
            Check(TEXT("Source"),M.Review.Cursor==1);
            Key(EKeys::E,true);
            break;
        case 132:
            Check(TEXT("Deduction"),M.Review.Cursor==2 && M.Review.Pinned==1 &&
                M.Review.Compare(M.Record,1,2).Contains(Leading ? TEXT("supply the colour") : TEXT("Leela handled")));
            Shot(TEXT("Evidence"));
            Key(EKeys::Gamepad_DPad_Down,true);
            break;
        case 133:
            Check(TEXT("SkipPin"),M.Review.Cursor==0);
            Key(EKeys::Gamepad_FaceButton_Left,true);
            break;
        case 134:
            Check(TEXT("Unpin"),M.Review.Pinned==INDEX_NONE);
            Key(EKeys::Q,true);
            break;
        case 135:
            Check(TEXT("ReadOnly"),!M.Review.Active() && M.Beat==EPHBeat::Report &&
                Story->GetSnapshot().Revision==3 && Story->GetSnapshot().Evidence.Num()==4);
            Key(EKeys::Gamepad_FaceButton_Top,true);
            break;
        case 136:
            Check(TEXT("Map"),M.Map.Chapter==1 && M.Map.Reached==1 && M.Map.Steps.Num()==4 &&
                M.Map.Steps[1].Visited==M.RouteName() && M.Map.Steps[2].Slot==(Silent ? 2 : Leading ? 1 : 0) &&
                M.Map.Steps[3].Slot==(Leading ? 1 : 0) && M.Map.Summary.Contains(TEXT("raincoat"))==Leading);
            Shot(TEXT("RouteMap"));
            Key(EKeys::Two,true);
            break;
        case 137:
            Check(TEXT("NoFutureChapter"),M.Map.Chapter==1);
            Key(EKeys::R,true);
            break;
        case 138:
            Check(TEXT("ReplayGuard"),M.Map.Active() && Story->GetSnapshot().Revision==3);
            Key(EKeys::Q,true);
            break;
        case 139:
            Check(TEXT("MapReturn"),!M.Map.Active() && M.Beat==EPHBeat::Report);
            if (Timed)
            {
                // Exercise E off the campaign path using a real A through D history.
                auto Add=[&](FName Id,FName Option)
                {
                    FPHDecisionRecord D;
                    D.Id=Id;
                    D.Option=Option;
                    Check(TEXT("Fixture"),Story->CommitDecision(M.Record.SceneInstance,D)==EPHCommit::Applied);
                };
                Add(TEXT("B"),Leading || Silent ? TEXT("Photo") : TEXT("Aid"));
                Add(TEXT("C"),TEXT("Public"));
                Add(TEXT("D"),TEXT("Recover"));
                M.Record=Story->GetSnapshot();
                Check(TEXT("StartE"),M.Prompt.Begin(M.Record,TEXT("E")));
                M.Beat=EPHBeat::Question;
                Check(TEXT("Warning"),M.Prompt.bWarning==(Leading || Silent));
                if (M.Prompt.bWarning) Key(EKeys::One,true);
                Shot(TEXT("FaizStart"));
                Stage=23;
                break;
            }
            Stage=28;
            break;
        case 23:
            if (Leading || Silent)
            {
                Check(TEXT("BeforeTimer"),M.Prompt.Remaining==12 && M.Record.Decisions.Num()==4);
                Key(EKeys::Gamepad_FaceButton_Left,true);
            }
            break;
        case 24:
            Check(TEXT("CountdownE"),!M.Prompt.bWarning && M.Prompt.Remaining<12);
            Shot(TEXT("FaizTimer"));
            Key(EKeys::Gamepad_FaceButton_Bottom,true);
            break;
        case 25:
        {
            const double Left=M.Prompt.Remaining;
            Check(TEXT("AssistE"),M.Prompt.bPaused && !M.Prompt.Advance(30) && M.Prompt.Remaining==Left);
            // Controller A and Space share a Started action. Release it for a frame first.
            Stage=125;
            break;
        }
        case 125:
            Key(Silent ? EKeys::SpaceBar : Leading ? EKeys::Gamepad_RightTrigger : EKeys::One,true);
            Wait=0;
            Stage=26;
            break;
        case 26:
            if (Silent && Wait==0) Check(TEXT("ResumeE"),!M.Prompt.bPaused);
            if (Silent && M.Beat==EPHBeat::Question && ++Wait<35) { --Stage; break; }
            Check(TEXT("OutcomeE"),M.Beat==EPHBeat::Report && M.Record.Decisions.Num()==5 &&
                M.Record.Option(TEXT("E"))==(Leading ? TEXT("Interrupt") : TEXT("Listen")) &&
                M.Record.Decisions[4].bTimedOut==Silent && M.Record.Decisions[0].bTimedOut==Silent);
            Shot(TEXT("History"));
            Key(EKeys::Two,true);
            break;
        case 27:
        {
            FPHStory Reload;
            Check(TEXT("HistoryE"),Story->GetSnapshot().Decisions.Num()==5 && Reload.Restore(M.Record) &&
                FPHTimedChoice::History(Reload.Read(),TEXT("E"))==(Silent ? TEXT("TIMEOUT   /   LISTEN") :
                Leading ? TEXT("CHOSEN   /   INTERRUPT") : TEXT("CHOSEN   /   LISTEN")));
            FPHTimedChoice Next;
            Check(TEXT("UntimedFG"),!Next.Begin(M.Record,TEXT("F")) && !Next.Begin(M.Record,TEXT("G")));
            Key(EKeys::E,true);
            Stage=140;
            break;
        }
        case 140: Key(EKeys::One,true); break;
        case 141:
            Check(TEXT("HallOriginal"),M.Record.Evidence.IsValidIndex(M.Review.Cursor) &&
                M.Record.Evidence[M.Review.Cursor].Id==TEXT("HallAudio") &&
                M.Review.Reconstruct(M.Record.Evidence[M.Review.Cursor]).Num()==6);
            Shot(TEXT("Hall"));
            Key(EKeys::Gamepad_LeftTrigger,true);
            break;
        case 142:
            Check(TEXT("BackToReport"),!M.Review.Active() && M.Record.Revision==Story->GetSnapshot().Revision);
            Key(EKeys::T,true);
            break;
        case 143:
            Check(TEXT("ChapterThree"),M.Map.Chapter==3 && M.Map.Steps.Num()==4 &&
                M.Map.Steps[2].Slot==(Silent ? 2 : Leading ? 1 : 0));
            Shot(TEXT("ChapterThree"));
            Key(EKeys::One,true);
            break;
        case 144:
            Check(TEXT("EarlierChapter"),M.Map.Chapter==2 && M.Map.Steps.Num()==3 &&
                M.Map.Steps[0].Slot==(Leading || Silent ? 1 : 0));
            Key(EKeys::Gamepad_RightTrigger,true);
            break;
        case 145:
            Check(TEXT("ReturnToThree"),M.Map.Chapter==3);
            Key(EKeys::Gamepad_LeftTrigger,true);
            break;
        case 146:
            Check(TEXT("Unchanged"),!M.Map.Active() && Story->GetSnapshot().Decisions.Num()==5);
            Stage=28;
            break;
        case 28:
            UE_LOG(LogTemp,Display,TEXT("PHRowTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),.4f,true,2.f);
}
#endif
