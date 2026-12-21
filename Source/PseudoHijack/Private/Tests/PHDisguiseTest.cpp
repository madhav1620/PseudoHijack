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

void RunPHDisguiseTest(UWorld* World)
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
        const auto& Look=Pawn->Clothes();
        auto* Focus=Pawn->InteractionTarget();
        auto Check=[&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHOutfit %s %s target=%s held=%d used=%d"),Label,Ok?TEXT("OK"):TEXT("FAIL"),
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
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("35.png"),true,false);
        };
        auto Cross=[&]()
        {
            Pawn->SetActorLocation({1340,230,92},true);
            return Pawn->GetActorLocation().Y>205;
        };
        switch(Stage++)
        {
        case 0:
        {
            FPHDisguise DisguiseRules;
            Check(TEXT("Plain"),!Look.bTee && !Look.Escorted() && Look.CanMeetJoseph());
            DisguiseRules.Change(false);
            Check(TEXT("ShirtOnly"),!DisguiseRules.Escorted() && !DisguiseRules.Recognises(EPHWitness::Traveller));
            DisguiseRules.VisitLeela();
            Check(TEXT("Abandon"),DisguiseRules.UpdateRoute({950,0,92}) && !DisguiseRules.Escorted() && !DisguiseRules.CanMeetJoseph());
            DisguiseRules.VisitLeela();
            DisguiseRules.VisitLeela();
            Check(TEXT("RightExit"),DisguiseRules.UpdateRoute({1340,466,92}) && !DisguiseRules.Escorted());
            Check(TEXT("Commit"),Story->RecordBell(Story->GetSnapshot().SceneInstance)==EPHCommit::Applied);
            Go(402,-69,-35);
            break;
        }
        case 1: Shot(TEXT("Shirt")); Key(EKeys::C,true); break;
        case 2: Check(TEXT("Hidden"),Pawn->bIsCrouched); Use(TEXT("PersonalBag")); break;
        case 3:
            Check(TEXT("LostCue"),Look.bTee && !Look.Recognises(EPHWitness::Traveller));
            Check(TEXT("FabricContact"),(Pawn->GetMesh()->GetSocketLocation(TEXT("hand_l"))-
                Pawn->GetMesh()->GetSocketLocation(TEXT("hand_r"))).Size()<36);
            Check(TEXT("Face"),Look.Recognises(EPHWitness::Tara) && Look.Recognises(EPHWitness::Leela));
            Key(EKeys::C,true);
            break;
        case 4: Shot(TEXT("Tee")); Key(EKeys::V,true); break;
        case 5: Shot(TEXT("Shoulder")); Key(EKeys::V,true); break;
        case 6: Use(TEXT("PersonalBag"),true); break;
        case 7: Check(TEXT("Observed"),!Look.bTee && Look.bSawChange); Shot(TEXT("Seen")); break;
        case 8: Use(TEXT("PersonalBag")); break;
        case 9:
            Check(TEXT("Remembered"),Look.bTee && Look.Recognises(EPHWitness::Traveller));
            Go(1340,65,90);
            break;
        case 10: Use(TEXT("Crossing")); break;
        case 11: Shot(TEXT("Denied")); Check(TEXT("Closed"),!Cross()); break;
        case 12: Go(1210,35,55); break;
        case 13: Use(TEXT("Leela"),true); break;
        case 14:
            Check(TEXT("Volunteer"),Look.Escorted() && Look.bApron && !Look.CanMeetJoseph());
            Check(TEXT("Independent"),Story->GetSnapshot().Revision==1 && Kit.Held.IsEmpty() && Kit.Used.IsEmpty());
            Go(1340,65,90);
            break;
        case 15: Shot(TEXT("Escort")); Check(TEXT("Open"),Cross()); break;
        case 16:
            Check(TEXT("Delivered"),Look.Task==EPHWaterTask::Across);
            Pawn->SetActorLocation({1340,65,92},true);
            break;
        case 17:
            Check(TEXT("Ended"),!Look.Escorted() && Look.bApron && !Cross());
            Go(402,33,35);
            break;
        case 18: Use(TEXT("Joseph")); break;
        case 19: Check(TEXT("Denied"),Inventory->Message().Contains(TEXT("Joseph waits"))); Go(1210,35,55); break;
        case 20: Use(TEXT("Leela")); break;
        case 21: Check(TEXT("Returned"),!Look.bApron && Look.CanMeetJoseph()); Go(402,33,35); break;
        case 22: Use(TEXT("Joseph"),true); break;
        case 23: Check(TEXT("Private"),Inventory->Message().Contains(TEXT("speak privately"))); Go(1210,35,55); break;
        case 24: Use(TEXT("Leela")); break;
        case 25: Check(TEXT("Reassigned"),Look.Escorted()); Key(EKeys::F5,true); break;
        case 26: Check(TEXT("Saved"),Inventory->HasCheckpoint()); Key(EKeys::Gamepad_DPad_Right,true); break;
        case 27:
            Check(TEXT("Retry"),!Look.bApron && !Look.Escorted() && Look.bSawChange && Look.bTee);
            Check(TEXT("Story"),Story->GetSnapshot().Revision==1 && Kit.Valid() && Pawn->InspectionCount()==0);
            Go(1340,65,90);
            break;
        case 28:
            Check(TEXT("Relocked"),!Cross());
            UE_LOG(LogTemp,Display,TEXT("PHDisguiseTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.4f,true,1.5f);
}
#endif
