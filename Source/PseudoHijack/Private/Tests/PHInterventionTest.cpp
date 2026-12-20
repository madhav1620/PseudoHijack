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
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true,Last=EKeys::Invalid]() mutable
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
        switch(Stage++)
        {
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
            UE_LOG(LogTemp,Display,TEXT("PHInterventionTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.4f,true,1.5f);
}
#endif
