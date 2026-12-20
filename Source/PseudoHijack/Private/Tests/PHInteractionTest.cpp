#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHAisle.h"
#include "World/PHInteractable.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void RunPHInteractionTest(UWorld* World)
{
    auto* PC = World->GetFirstPlayerController();
    auto* Pawn = CastChecked<APHCharacter>(PC->GetPawn());
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true]() mutable
    {
        auto Key = [PC](bool Down,FKey K=EKeys::E)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto Capture = [](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("33.png"),true,false);
        };
        auto Go = [&](double X,double Y,double Yaw)
        {
            Pawn->SetActorLocationAndRotation({X,Y,92},FRotator::ZeroRotator);
            PC->SetControlRotation(FRotator(-13,Yaw,0));
        };
        auto* Focus = Pawn->InteractionTarget();
        auto Check = [&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHUse %s %s target=%s count=%d"),Label,Ok?TEXT("OK"):TEXT("FAIL"),
                Focus ? *Focus->Id.ToString() : TEXT("none"),Pawn->InspectionCount());
        };
        switch(Stage++)
        {
        case 0:
            Check(TEXT("Range"),!Focus);
            Go(151,-100,-20);
            break;
        case 1:
        {
            const FVector Origin=Pawn->GetActorLocation()+FVector(0,0,29);
            const FVector Coat=Aisle::CoatAnchor;
            const bool Blocked = World->LineTraceTestByChannel(Origin,Coat,ECC_Visibility,
                FCollisionQueryParams(NAME_None,false,Pawn));
            Check(TEXT("SeatOcclusion"),FVector::Dist(Origin,Coat)<155 && Blocked && !Focus);
            Key(true);
            break;
        }
        case 2:
            Check(TEXT("BlockedPress"),Pawn->InspectionCount()==0);
            Key(false);
            Go(242,-58,-20);
            break;
        case 3:
            Check(TEXT("CoatPrompt"),Focus && Focus->Id==TEXT("Coat"));
            Pawn->SetTaraView(true);
            break;
        case 4:
            Check(TEXT("Cutaway"),!Focus && Pawn->InTaraView());
            Key(true);
            break;
        case 5:
            Check(TEXT("CutawayPress"),Pawn->InspectionCount()==0);
            Key(false);
            Pawn->SetTaraView(false);
            break;
        case 6:
            Capture(TEXT("Coat"));
            Key(true);
            break;
        case 7:
            Check(TEXT("Coat"),Pawn->Inspected(TEXT("Coat")) && !Pawn->LastObservation().IsEmpty());
            Key(false);
            break;
        case 8: Key(true); break;
        case 9:
            Check(TEXT("Repeat"),Pawn->InspectionCount()==1);
            Key(false);
            Go(780,-61,-12);
            break;
        case 10:
            Check(TEXT("SeatPrompt"),Focus && Focus->Id==TEXT("Seat"));
            Capture(TEXT("SeatCard"));
            Key(true,EKeys::Gamepad_FaceButton_Left);
            break;
        case 11:
            Check(TEXT("PadSeat"),Pawn->Inspected(TEXT("Seat")));
            Key(false,EKeys::Gamepad_FaceButton_Left);
            Go(978,24,30);
            break;
        case 12:
            Check(TEXT("BagPrompt"),Focus && Focus->Id==TEXT("Bag"));
            Key(true);
            break;
        case 13:
            Check(TEXT("Bag"),Pawn->Inspected(TEXT("Bag")) && Pawn->InspectionCount()==3);
            Key(false);
            Capture(TEXT("Bag"));
            break;
        case 14: Go(1325,0,0); break;
        case 15:
            Check(TEXT("PanelPrompt"),Focus && Focus->Id==TEXT("CrewPanel"));
            Key(true);
            break;
        case 16:
            Check(TEXT("PanelOn"),Pawn->PanelOn());
            Key(false);
            break;
        case 17: Key(true); break;
        case 18:
            Check(TEXT("Reset"),!Pawn->PanelOn() && Pawn->InspectionCount()==3);
            Key(false);
            // Interrupt a second press during the wind-up, before the contact marker.
            if (Focus)
            {
                FTimerHandle Disable;
                World->GetTimerManager().SetTimer(Disable,FTimerDelegate::CreateWeakLambda(Focus,
                    [Focus](){ Focus->bAvailable=false; }),.1f,false);
            }
            Key(true,EKeys::Gamepad_FaceButton_Left);
            break;
        case 19:
            Key(false,EKeys::Gamepad_FaceButton_Left);
            Check(TEXT("InterruptedBeforeContact"),!Pawn->PanelOn());
            Check(TEXT("Disabled"),!Focus);
            Key(true);
            break;
        case 20:
            Check(TEXT("DisabledPress"),!Pawn->PanelOn());
            Key(false);
            UE_LOG(LogTemp,Display,TEXT("PHInteractionTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.5f,true,1.5f);
}
#endif
