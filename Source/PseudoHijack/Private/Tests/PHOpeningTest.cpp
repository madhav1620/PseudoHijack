#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "Camera/CameraActor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

void RunPHOpeningTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    const bool Skip=FParse::Param(FCommandLine::Get(),TEXT("PHSkipOpening"));
    const FVector Start=Pawn->GetActorLocation();
    const FRotator Aim=PC->GetControlRotation();
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Step=0,Passed=true,LastCamera=TWeakObjectPtr<AActor>()]() mutable
    {
        const auto& M=Pawn->Mission;
        auto Check=[&](const TCHAR* Label,bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHOpening %s %s target=%s"),Label,Ok ? TEXT("OK") : TEXT("FAIL"),*GetNameSafe(PC->GetViewTarget()));
        };
        auto Key=[&](FKey K,bool Down)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto Look=[&](float Amount)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_RightX,
                Amount,World->GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
        };
        auto Cut=[&](const TCHAR* Name)
        {
            auto* View=PC->GetViewTarget();
            Check(Name,M.Locked() && Cast<ACameraActor>(View) && View!=LastCamera.Get());
            LastCamera=View;
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT("65.png"),true,false);
        };
        switch (Step++)
        {
        case 0:
            Cut(TEXT("Aisle"));
            Key(EKeys::W,true);
            Key(EKeys::LeftShift,true);
            Key(EKeys::C,true);
            Look(1);
            break;
        case 1:
            Check(TEXT("InputLock"),FVector::Dist2D(Pawn->GetActorLocation(),Start)<1 && !Pawn->Running() &&
                !Pawn->IsCrouched() && PC->GetControlRotation().Equals(Aim,.1));
            Key(EKeys::W,false);
            Key(EKeys::C,false);
            Key(EKeys::LeftShift,false);
            Look(0);
            if (Skip)
            {
                Check(TEXT("BeforeBell"),M.Record.Revision==0);
                Key(EKeys::Gamepad_FaceButton_Left,true);
                Step=41;
            }
            break;
        case 7: Cut(TEXT("BellInsert")); break;
        case 19: Cut(TEXT("FaizCut")); break;
        case 32: Cut(TEXT("WitnessCut")); break;
        case 41:
            if (Skip) Key(EKeys::Gamepad_FaceButton_Left,false);
            Check(TEXT("Restored"),!M.Locked() && M.Beat==EPHBeat::Approach && PC->GetViewTarget()==Pawn &&
                !LastCamera.IsValid() && !Pawn->GetMesh()->bHiddenInGame && PC->GetControlRotation().Equals(Aim,.1));
            Check(TEXT("SingleBell"),M.Record.Revision==1 && M.Record.Decisions.IsEmpty() &&
                M.Record.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Evidence.Row08.BagBell"))));
            Key(EKeys::W,true);
            Look(.5f);
            break;
        case 42:
            Check(TEXT("Playable"),PC->GetViewTarget()==Pawn && !PC->GetControlRotation().Equals(Aim,.1) &&
                FVector::Dist2D(Pawn->GetActorLocation(),Start)>5);
            Look(0);
            Key(EKeys::W,false);
            UE_LOG(LogTemp,Display,TEXT("PHOpeningTest: %s"),Passed ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExitWithStatus(false,Passed?0:1);
            break;
        }
    }),.25f,true,.35f);
}
#endif
