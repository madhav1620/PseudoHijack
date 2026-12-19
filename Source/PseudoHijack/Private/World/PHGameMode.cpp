#include "World/PHGameMode.h"
#include "Engine/GameInstance.h"
#include "Session/PHNarrativeSubsystem.h"
#include "World/PHCharacter.h"
#include "World/PHPlayerController.h"

#if WITH_DEV_AUTOMATION_TESTS
void RunPHReloadTest(UWorld* World);
#endif

APHGameMode::APHGameMode()
{
    PlayerControllerClass = APHPlayerController::StaticClass();
    DefaultPawnClass = APHCharacter::StaticClass();
}

void APHGameMode::StartPlay()
{
    GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>()->EnterCabin();
    Super::StartPlay();
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("PHTestReload")))
    {
        RunPHReloadTest(GetWorld());
    }
#endif
}
