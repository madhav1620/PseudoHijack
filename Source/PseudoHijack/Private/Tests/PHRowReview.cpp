#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// Development-only contact shots from the live cabin. No substitute models or review lighting.
void RunPHRowReview(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Mode=World->GetAuthGameMode<APHGameMode>();
    if (!Mode->CabinSeat || !Mode->CabinArm || !Mode->CabinBay)
    {
        UE_LOG(LogTemp,Error,TEXT("PHRowReview missing sample assets"));
        FPlatformMisc::RequestExitWithStatus(false,1);
        return;
    }
    Pawn->Mission.Use();
    auto* Camera=World->SpawnActor<ACameraActor>();
    Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
    struct FView { const TCHAR* Label; FVector From,Target; float Angle; };
    static const FView Views[]={
        {TEXT("Seats"),{1296,-111,142},{1152,-217,106},76},
        {TEXT("Cabin"),{1262,34,165},{1160,-218,169},76},
        {TEXT("Overhead"),{1198,64,173},{1170,-137,311},67},
        {TEXT("Tray"),{1098,-105,151},{1130,-222,106},85},
        {TEXT("Starboard"),{1240,408,164},{1160,645,116},67},
        {TEXT("Aisle"),{1480,-18,186},{1145,-9,112},76}
    };
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Index=0,Take=false]() mutable
    {
        if (FScreenshotRequest::IsScreenshotRequested()) return;
        if (Index>=UE_ARRAY_COUNT(Views))
        {
            UE_LOG(LogTemp,Display,TEXT("PHRowReview: PASS"));
            FPlatformMisc::RequestExitWithStatus(false,0);
            return;
        }
        const auto& View=Views[Index];
        if (!Take)
        {
            Camera->SetActorLocationAndRotation(View.From,(View.Target-View.From).Rotation());
            Camera->GetCameraComponent()->SetFieldOfView(View.Angle);
            PC->SetViewTarget(Camera);
        }
        else
        {
            const auto File=FPaths::ProjectSavedDir()/FString::Printf(TEXT("Row09-%s.png"),View.Label);
            FScreenshotRequest::RequestScreenshot(File,false,false);
            ++Index;
        }
        Take=!Take;
    }),1.2f,true,1.5f);
}
#endif
