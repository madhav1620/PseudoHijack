#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "World/PHInteractable.h"
#include "World/PHInventory.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void RunPHInterventionTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Inventory=Pawn->GetInventory();
    auto* Story=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    const bool CueTest=FParse::Param(FCommandLine::Get(),TEXT("PHCueTest"));
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true,Last=EKeys::Invalid,Wait=0]() mutable
    {
        const auto& Kit=Inventory->State();
        auto& Drill=Pawn->Drill();
        auto* Focus=Pawn->InteractionTarget();
        auto Check=[&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHRescue %s %s target=%s held=%d used=%d"),Label,Ok?TEXT("OK"):TEXT("FAIL"),
                Focus ? *Focus->Id.ToString() : TEXT("none"),Kit.Held.Num(),Kit.Used.Num());
        };
        auto Key=[&](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
            Last=Down ? K : EKeys::Invalid;
        };
        if (Last.IsValid()) Key(Last,false);
        auto Go=[&](double X,double Y,double Yaw)
        {
            Pawn->SetActorLocationAndRotation({X,Y,92},FRotator::ZeroRotator);
            PC->SetControlRotation(FRotator(-13,Yaw,0));
        };
        auto Use=[&](FName Id,bool Pad=false)
        {
            Check(*Id.ToString(),Focus && Focus->Id==Id);
            Key(Pad ? EKeys::Gamepad_FaceButton_Left : EKeys::E,true);
        };
        auto Shot=[](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("36.png"),true,false);
        };
        auto Lead=[&]() { Go(2500,390,-15); };
        auto Threat=[&]() { Go(2500,510,16); };
        if (CueTest && Stage==0) Stage=Pawn->Mission.Active() ? 240 : 200;
        switch(Stage++)
        {
        case 200:
            Check(TEXT("DirectEntry"),Drill.Stage()==EPHDrill::Choosing && Pawn->InCover() &&
                Pawn->IsCrouched() && Story->bOpenedRehearsal);
            Shot(TEXT("Rehearsal"));
            Key(EKeys::One,true);
            break;
        case 201: Key(EKeys::E,true); break;
        case 202:
            Check(TEXT("LockedBeforeCues"),Drill.Result()==EPHResult::BothAlive && Drill.Stage()==EPHDrill::Surrender);
            Key(EKeys::SpaceBar,true);
            break;
        case 203:
            Check(TEXT("Paused"),Drill.Cues().Paused);
            Drill.Update(12.f,Pawn->GetActorLocation());
            Check(TEXT("NoExpiry"),Drill.Cues().Hands==EPHCue::Waiting && !Drill.Cues().Second());
            Shot(TEXT("Signal"));
            Key(EKeys::Gamepad_DPad_Down,true);
            break;
        case 204:
            Check(TEXT("HandsUp"),Drill.Cues().Hands==EPHCue::Signalled && !Drill.Cues().Paused);
            Key(EKeys::E,true);
            break;
        case 205:
            Check(TEXT("EarlyInputIgnored"),Drill.Cues().Passenger==EPHCue::Waiting);
            break;
        case 214:
            Check(TEXT("SecondCue"),Drill.Cues().Second() && Drill.Cues().Current()==EPHCue::Waiting);
            Shot(TEXT("Guide"));
            Key(EKeys::Gamepad_FaceButton_Left,true);
            break;
        case 215:
            Check(TEXT("Guided"),Drill.Cues().Passenger==EPHCue::Signalled);
            break;
        case 226:
            Check(TEXT("SafeDebrief"),Drill.Stage()==EPHDrill::Debrief && Drill.Restrained() &&
                Drill.Result()==EPHResult::BothAlive && Story->GetSnapshot().Revision==0);
            Shot(TEXT("CuesDone"));
            Key(EKeys::R,true);
            break;
        case 227:
            Check(TEXT("CleanReplay"),Drill.Stage()==EPHDrill::Choosing && Drill.Cues().Time==0 &&
                Drill.Cues().Hands==EPHCue::Waiting && Drill.Cues().Passenger==EPHCue::Waiting &&
                Drill.Result()==EPHResult::Pending);
            if (!Passed) { Stage=241; break; }
            Key(EKeys::F2,true);
            break;
        case 228: Check(TEXT("LevelTransition"),false); Stage=241; break;
        case 240:
            Check(TEXT("StoryReturn"),Story->bOpenedRehearsal && !Story->bDrills &&
                Pawn->Mission.Beat==EPHBeat::Intro && Story->GetSnapshot().Decisions.IsEmpty());
            break;
        case 241:
            UE_LOG(LogTemp,Display,TEXT("PHCueTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        case 0:
            Check(TEXT("Initial"),Drill.Stage()==EPHDrill::Waiting && !Drill.Restrained() && !Focus);
            Key(EKeys::F5,true);
            break;
        case 1:
            Check(TEXT("Checkpoint"),Inventory->HasCheckpoint());
            Check(TEXT("CommittedFact"),Story->RecordBell(Story->GetSnapshot().SceneInstance)==EPHCommit::Applied);
            Threat();
            break;
        case 2: Use(TEXT("Drill.Faiz")); break;
        case 3:
            Check(TEXT("Unsupported"),Drill.Stage()==EPHDrill::Waiting && Inventory->Message().Contains(TEXT("Unsafe")));
            Shot(TEXT("Warning"));
            break;
        case 4: Lead(); break;
        case 5: Use(TEXT("Drill.Leela"),true); break;
        case 6: Check(TEXT("Ready"),Drill.Stage()==EPHDrill::Ready); Go(1900,466,0); break;
        case 7: Check(TEXT("Abandoned"),Drill.Stage()==EPHDrill::Waiting); Lead(); break;
        case 8: Use(TEXT("Drill.Leela")); break;
        case 9: Threat(); break;
        case 10: Use(TEXT("Drill.Faiz"),true); break;
        case 11:
            Check(TEXT("Started"),Drill.Stage()==EPHDrill::Restraining && !Focus);
            Key(EKeys::Gamepad_DPad_Right,true);
            break;
        case 12:
            Check(TEXT("Retry"),Drill.Stage()==EPHDrill::Waiting && Pawn->GetActorLocation().X<1);
            Lead();
            break;
        case 13: Use(TEXT("Drill.Leela")); break;
        case 14: Threat(); break;
        case 15: Shot(TEXT("Clear")); Use(TEXT("Drill.Faiz")); break;
        case 16: Key(EKeys::Gamepad_FaceButton_Left,true); break;
        case 17:
            Check(TEXT("NoDoublePress"),Drill.Stage()==EPHDrill::Restraining && !Focus);
            Shot(TEXT("Release"));
            break;
        case 18:
        {
            const FVector Point=Drill.BracePoint();
            const FVector R=Pawn->GetMesh()->GetSocketLocation(TEXT("hand_r"));
            const FVector L=Pawn->GetMesh()->GetSocketLocation(TEXT("hand_l"));
            UE_LOG(LogTemp,Display,TEXT("PHRescue brace cm R=%.1f L=%.1f"),(R-Point).Size(),(L-Point).Size());
            Check(TEXT("Brace"),Drill.Stage()==EPHDrill::Restraining && (R-Point).Size()<18 && (L-Point).Size()<18);
            Shot(TEXT("Brace"));
            break;
        }
        case 22:
            Check(TEXT("AliveRestrained"),Drill.Stage()==EPHDrill::Handoff && Drill.Restrained() && !Focus);
            Lead();
            break;
        case 23: Shot(TEXT("Handoff")); break;
        case 25:
            Check(TEXT("Untimed"),Drill.Stage()==EPHDrill::Handoff);
            Use(TEXT("Drill.Leela"),true);
            break;
        case 26:
            Check(TEXT("Safe"),Drill.Stage()==EPHDrill::Safe && Drill.Restrained());
            Check(TEXT("NoStoryWrite"),Story->GetSnapshot().Revision==1 && Pawn->InspectionCount()==0);
            Check(TEXT("NoKitChange"),Kit.Held.IsEmpty() && Kit.Used.IsEmpty() && !Pawn->Clothes().bApron);
            Shot(TEXT("Safe"));
            break;
        case 27: Use(TEXT("Drill.Leela")); break;
        case 28:
            Check(TEXT("Replay"),Drill.Stage()==EPHDrill::Waiting && !Drill.Restrained());
            Go(2320,450,0);
            Key(EKeys::Q,true);
            break;
        case 29:
        {
            Check(TEXT("Cover"),Pawn->InCover() && Pawn->IsCrouched() && Drill.Stage()==EPHDrill::Choosing &&
                Drill.WeaponVisible() && !Focus && World->LineTraceTestByChannel({2358,450,105},{2592,553,149},
                    ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn)));
            int Mask=0;
            bool Valid=true;
            for (int I=0; I<8; ++I)
            {
                const auto S=Drill.Support();
                Mask|=1<<((S.Leela?4:0)+(S.Meera?2:0)+(S.Listened?1:0));
                const auto Talk=S.Resolve(EPHDecision::Talk), Physical=S.Resolve(EPHDecision::Intervene);
                Valid &= Talk==((S.Meera || S.Listened) ? EPHResult::BothAlive : EPHResult::HostageLost);
                Valid &= Physical==(S.Leela ? EPHResult::BothAlive : EPHResult::FaizLost);
                Drill.CycleSupport();
            }
            Check(TEXT("AllSupportSets"),Mask==255 && Valid);
            Shot(TEXT("Standoff"));
            Key(EKeys::One,true);
            break;
        }
        case 30:
            Check(TEXT("Preview"),Drill.Choice()==EPHDecision::Talk && Drill.Result()==EPHResult::Pending);
            Key(EKeys::Gamepad_FaceButton_Left,true);
            break;
        case 31:
            Check(TEXT("Surrender"),Drill.Stage()==EPHDrill::Surrender && Pawn->InCover());
            Key(EKeys::Two,true);
            break;
        case 32: Key(EKeys::Q,true); break;
        case 35:
            Check(TEXT("NoOverride"),Drill.Choice()==EPHDecision::Talk && !Drill.Restrained() && Pawn->InCover());
            Shot(TEXT("Surrender"));
            break;
        case 44:
            if (Drill.Stage()==EPHDrill::Surrender && ++Wait<14) { --Stage; break; }
            Check(TEXT("MissedBoth"),Drill.Cues().Hands==EPHCue::Missed && Drill.Cues().Passenger==EPHCue::Missed &&
                Story->GetSnapshot().Revision==1);
            Check(TEXT("TalkFinish"),Drill.Stage()==EPHDrill::Debrief && Drill.Restrained() &&
                Drill.Result()==EPHResult::BothAlive);
            Shot(TEXT("Restrained"));
            Key(EKeys::E,true);
            break;
        case 45:
            Check(TEXT("ExitCover"),!Pawn->InCover() && !Pawn->IsCrouched() && Drill.Stage()==EPHDrill::Handoff);
            Lead();
            break;
        case 46: Use(TEXT("Drill.Leela")); break;
        case 47: Check(TEXT("SharedHandoff"),Drill.Stage()==EPHDrill::Safe); break;
        case 48: Use(TEXT("Drill.Leela")); Stage=90; break;
        case 90: Check(TEXT("ReplayTalk"),Drill.Stage()==EPHDrill::Waiting); Go(2320,450,0); break;
        case 91: Key(EKeys::Gamepad_LeftTrigger,true); Stage=49; break;
        case 49: Check(TEXT("PadCover"),Drill.Stage()==EPHDrill::Choosing); Key(EKeys::SpaceBar,true); break;
        case 50: Key(EKeys::Gamepad_RightTrigger,true); break;
        case 51:
            Check(TEXT("FatalPreview"),!Drill.Support().Leela && Drill.Choice()==EPHDecision::Intervene &&
                Drill.Result()==EPHResult::Pending);
            Shot(TEXT("Risk"));
            Key(EKeys::E,true);
            break;
        case 55:
            Check(TEXT("FaizLost"),Drill.Stage()==EPHDrill::Debrief && Drill.Result()==EPHResult::FaizLost && !Drill.Restrained());
            Key(EKeys::E,true);
            break;
        case 56: Key(EKeys::Q,true); break;
        case 57: Check(TEXT("ReplayLoss"),Drill.Stage()==EPHDrill::Choosing); Key(EKeys::SpaceBar,true); Stage=92; break;
        case 92: Stage=58; break;
        case 58: Key(EKeys::Gamepad_FaceButton_Bottom,true); Stage=93; break;
        case 93: Stage=59; break;
        case 59: Key(EKeys::SpaceBar,true); break;
        case 60:
            Check(TEXT("NoEscape"),!Drill.Support().Leela && !Drill.Support().Meera && !Drill.Support().Listened);
            Key(EKeys::Gamepad_DPad_Down,true);
            break;
        case 61: Key(EKeys::E,true); break;
        case 65:
            Check(TEXT("HostageLost"),Drill.Result()==EPHResult::HostageLost && !Drill.Restrained());
            Key(EKeys::E,true);
            break;
        case 66: Key(EKeys::Q,true); break;
        case 67: Key(EKeys::Two,true); break;
        case 68: Key(EKeys::E,true); break;
        case 69:
            Check(TEXT("SupportedAction"),Drill.Stage()==EPHDrill::Ready && !Pawn->InCover());
            Threat();
            break;
        case 70: Use(TEXT("Drill.Faiz")); break;
        case 77:
            Check(TEXT("PhysicalFinish"),Drill.Stage()==EPHDrill::Handoff && Drill.Restrained() &&
                Drill.Result()==EPHResult::BothAlive && Story->GetSnapshot().Revision==1 && Kit.Held.IsEmpty());
            UE_LOG(LogTemp,Display,TEXT("PHInterventionTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.4f,true,1.5f);
}
#endif
