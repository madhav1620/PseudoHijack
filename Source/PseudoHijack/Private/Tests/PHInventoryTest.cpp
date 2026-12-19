#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHInteractable.h"
#include "World/PHInventory.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void RunPHInventoryTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Inventory=Pawn->GetInventory();
    auto* Story=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true,Last=EKeys::Invalid,Case=TWeakObjectPtr<UPHInteractable>()]() mutable
    {
        const auto& Kit=Inventory->State();
        const auto Items=PHItems::Catalog();
        auto* Focus=Pawn->InteractionTarget();
        auto Check=[&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHKit %s %s target=%s held=%d used=%d"),Label,Ok?TEXT("OK"):TEXT("FAIL"),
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
        auto Take=[&](int I)
        {
            Check(Items[I].Seat,Focus && Focus->Id==Items[I].Id);
            Key(I==1? EKeys::Gamepad_FaceButton_Left:EKeys::E,true);
        };
        auto Shot=[](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("34.png"),true,false);
        };
        switch(Stage++)
        {
        case 0:
        {
            FPHKit Test;
            Check(TEXT("Unknown"),!Test.Collect(TEXT("Unknown")));
            Check(TEXT("Duplicate"),Test.Collect(Items[0].Id) && !Test.Collect(Items[0].Id));
            Check(TEXT("SingleUse"),Test.Use(Items[0].Id) && !Test.Use(Items[0].Id) && !Test.Collect(Items[0].Id));
            Test.Used.Add(Items[3].Id);
            Check(TEXT("ImpossibleOrder"),!Test.Valid());
            Key(EKeys::F9,true);
            break;
        }
        case 1: Check(TEXT("NoCheckpoint"),!Inventory->HasCheckpoint() && Kit.Held.IsEmpty()); Go(1320,-152,0); break;
        case 2: Check(TEXT("Locker"),Focus && Focus->Id==TEXT("Locker")); Key(EKeys::E,true); break;
        case 3: Check(TEXT("MissingItem"),Kit.Used.IsEmpty()); Go(8,-24,-17); break;
        case 4: Shot(TEXT("Pickup")); Take(0); break;
        case 5: Check(TEXT("Removed"),Kit.Held.Num()==1 && !Focus); Go(268,24,17); break;
        case 6: Take(1); break;
        case 7: Check(TEXT("Card"),Kit.Held.Num()==2); Key(EKeys::F5,true); break;
        case 8:
            Check(TEXT("Saved"),Inventory->HasCheckpoint());
            Check(TEXT("Commit"),Story->RecordBell(Story->GetSnapshot().SceneInstance)==EPHCommit::Applied);
            Go(690,24,30);
            break;
        case 9: Case=Focus; Take(2); break;
        case 10:
            Check(TEXT("Case"),Kit.Held.Num()==3);
            Check(TEXT("PropHidden"),Case.IsValid() && Case->GetNumChildrenComponents()>0 &&
                !Case->GetChildComponent(0)->IsVisible());
            Key(EKeys::F9,true);
            break;
        case 11:
            Check(TEXT("Restore"),Kit.Held.Num()==2 && !Kit.Held.Contains(Items[2].Id) &&
                FMath::Abs(Pawn->GetActorLocation().X-400)<1);
            Check(TEXT("StoryPreserved"),Story->GetSnapshot().Revision==1);
            Check(TEXT("PropRestored"),Case.IsValid() && Case->GetNumChildrenComponents()>0 &&
                Case->GetChildComponent(0)->IsVisible());
            Go(690,24,30);
            break;
        case 12: Take(2); break;
        case 13: Go(1050,-24,-22); break;
        case 14: Take(3); break;
        case 15: Check(TEXT("Full"),Kit.Held.Num()==4); Key(EKeys::Tab,true); break;
        case 16: Check(TEXT("Open"),Inventory->Open()); Shot(TEXT("Inventory")); break;
        case 17: Go(1320,-152,0); break;
        case 18: Key(EKeys::E,true); break;
        case 19: Check(TEXT("Latch"),Kit.Used.Contains(Items[0].Id)); Key(EKeys::Gamepad_DPad_Left,true); break;
        case 20: Key(EKeys::E,true); break;
        case 21: Check(TEXT("Unlock"),Kit.Used.Num()==2); Key(EKeys::Gamepad_DPad_Right,true); break;
        case 22:
            Check(TEXT("RestoreUsed"),Kit.Used.Num()==1 && Kit.Held.Num()==3 && Kit.Next()==&Items[1]);
            Go(1320,-152,0);
            break;
        case 23: Key(EKeys::E,true); break;
        case 24: break;
        case 25: Key(EKeys::E,true); break;
        case 26: break;
        case 27: Key(EKeys::E,true); break;
        case 28:
            Check(TEXT("Secured"),!Focus && Kit.Held.IsEmpty() && Kit.Used.Num()==4 && Kit.Valid());
            Shot(TEXT("Secured"));
            break;
        case 29: Go(8,-24,-17); Key(EKeys::Gamepad_DPad_Up,true); break;
        case 30:
            Check(TEXT("NoRespawn"),!Focus && !Inventory->Open());
            UE_LOG(LogTemp,Display,TEXT("PHInventoryTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.4f,true,1.5f);
}
#endif
