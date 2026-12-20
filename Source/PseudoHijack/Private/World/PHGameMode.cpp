#include "World/PHGameMode.h"
#include "World/PHAisle.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Session/PHNarrativeSubsystem.h"
#include "World/PHCharacter.h"
#include "World/PHInventory.h"
#include "World/PHPlayerController.h"

#if WITH_DEV_AUTOMATION_TESTS
void RunPHReloadTest(UWorld* World);
void RunPHMovementTest(UWorld* World);
void RunPHCameraTest(UWorld* World);
void RunPHInteractionTest(UWorld* World);
void RunPHInterventionTest(UWorld* World);
void RunPHDisguiseTest(UWorld* World);
void RunPHInventoryTest(UWorld* World);
#endif

APHGameMode::APHGameMode()
{
    PlayerControllerClass = APHPlayerController::StaticClass();
    DefaultPawnClass = APHCharacter::StaticClass();
    HUDClass = APHAisleHUD::StaticClass();
}

void APHGameMode::StartPlay()
{
    GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>()->EnterCabin();
    AActor* Rig = Aisle::Build(GetWorld());
    Super::StartPlay();
    if (auto* PC = GetWorld()->GetFirstPlayerController())
    {
        if (auto* Pawn = Cast<APHCharacter>(PC->GetPawn()))
        {
            Pawn->SetActorLocationAndRotation(FVector(0,0,92),FRotator::ZeroRotator);
            Pawn->Drill().Build(Rig);
            Pawn->GetInventory()->BindAisle(Rig);
        }
        PC->SetControlRotation(FRotator(-13,0,0));
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("PHInterventionTest")))
    {
        RunPHInterventionTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHDisguiseTest")))
    {
        RunPHDisguiseTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHInventoryTest")))
    {
        RunPHInventoryTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHInteractionTest")))
    {
        RunPHInteractionTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHCameraTest")))
    {
        RunPHCameraTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHMovementTest")))
    {
        RunPHMovementTest(GetWorld());
    }
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHTestReload")))
    {
        RunPHReloadTest(GetWorld());
    }
#endif
}
