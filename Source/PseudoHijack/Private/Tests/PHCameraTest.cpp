#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHCameraArm.h"
#include "World/PHAisle.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void RunPHCameraTest(UWorld* World)
{
    auto* PC = World->GetFirstPlayerController();
    auto* Pawn = CastChecked<APHCharacter>(PC->GetPawn());
    auto* Arm = Pawn->FindComponentByClass<UPHCameraArm>();
    const FRotator Home(-13,0,0);
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Passed=true,Before=FVector::ZeroVector,Position=FVector::ZeroVector]() mutable
    {
        const FVector Eye = PC->PlayerCameraManager->GetCameraLocation();
        const FVector Pivot = Arm->GetComponentLocation()+Arm->TargetOffset;
        auto Key = [PC](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto Capture = [](const TCHAR* Name)
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("32.png"),true,false);
        };
        auto Axis = [PC,World](FKey K,float Amount)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Amount,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
        };
        auto Check = [&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHCamera %s %s at %s"),Label,Ok?TEXT("OK"):TEXT("FAIL"),*Eye.ToString());
        };
        const bool Clear = !World->OverlapBlockingTestByChannel(Eye,FQuat::Identity,ECC_Camera,
            FCollisionShape::MakeSphere(10.f),FCollisionQueryParams(NAME_None,false,Pawn));
        auto Seat = [&]()
        {
            return Clear && Arm->IsCollisionFixApplied() && FVector::Dist(Eye,Pivot)<145 &&
                !World->LineTraceTestByChannel(Pivot,Eye,ECC_Camera,FCollisionQueryParams(NAME_None,false,Pawn));
        };
        switch(Stage++)
        {
        case 0:
            Check(TEXT("Right"),Clear && Eye.Y>50 && Eye.X < -190);
            Capture(TEXT("Shoulder"));
            PC->SetControlRotation(FRotator(0,90,0));
            break;
        case 1:
            Check(TEXT("LeftBank"),Seat() && Eye.Y<0);
            Capture(TEXT("Seat"));
            Key(EKeys::C,true);
            break;
        case 2:
            Check(TEXT("CrouchLeft"),Pawn->IsCrouched() && Seat());
            Key(EKeys::C,false);
            Key(EKeys::V,true);
            PC->SetControlRotation(FRotator(0,-90,0));
            break;
        case 3:
            Check(TEXT("CrouchRight"),Seat() && Eye.Y>0 && Arm->SocketOffset.Y < -50);
            Key(EKeys::V,false);
            Key(EKeys::C,true);
            break;
        case 4:
            Check(TEXT("RightBank"),!Pawn->IsCrouched() && Seat());
            Key(EKeys::C,false);
            PC->SetControlRotation(Home);
            break;
        case 5: break;
        case 6:
            Check(TEXT("Recovery"),Clear && Eye.Y < -50 && Eye.X < -190);
            Capture(TEXT("Left"));
            Before=Eye;
            Position=Pawn->GetActorLocation();
            Key(EKeys::T,true);
            break;
        case 7:
            Check(TEXT("Tara"),Clear && Pawn->InTaraView() && PC->GetViewTarget()!=Pawn &&
                Eye.Equals(FVector(Aisle::RowEight,83,133),1.));
            Capture(TEXT("Tara"));
            Key(EKeys::T,false);
            Key(EKeys::W,true);
            Key(EKeys::C,true);
            Key(EKeys::V,true);
            Axis(EKeys::Gamepad_RightX,1.f);
            break;
        case 8:
            Check(TEXT("Locked"),Pawn->GetActorLocation().Equals(Position,0.1) && !Pawn->IsCrouched()
                && Arm->SocketOffset.Y < -50 && PC->GetControlRotation().Equals(Home,0.1));
            Axis(EKeys::Gamepad_RightX,0.f);
            Key(EKeys::W,false);
            Key(EKeys::C,false);
            Key(EKeys::V,false);
            Key(EKeys::Gamepad_FaceButton_Top,true);
            break;
        case 9:
            Check(TEXT("Return"),!Pawn->InTaraView() && PC->GetViewTarget()==Pawn &&
                PC->GetControlRotation().Equals(Home,0.1) && Before.Equals(Eye,1.));
            Key(EKeys::Gamepad_FaceButton_Top,false);
            Key(EKeys::Gamepad_RightShoulder,true);
            break;
        case 10:
            Key(EKeys::Gamepad_RightShoulder,false);
            Check(TEXT("PadShoulder"),Eye.Y>50);
            Axis(EKeys::Gamepad_RightX,1.f);
            break;
        case 11:
            Check(TEXT("StickOrbit"),!PC->GetControlRotation().Equals(Home,0.1));
            Axis(EKeys::Gamepad_RightX,0.f);
            PC->SetControlRotation(Home);
            Axis(EKeys::MouseX,45.f);
            break;
        case 12:
            Check(TEXT("MouseOrbit"),!PC->GetControlRotation().Equals(Home,0.1));
            UE_LOG(LogTemp,Display,TEXT("PHCameraTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),0.55f,true,1.5f);
}
#endif
