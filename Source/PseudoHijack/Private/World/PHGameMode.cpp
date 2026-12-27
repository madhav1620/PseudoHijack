#include "World/PHGameMode.h"
#include "World/PHAisle.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"
#include "Session/PHNarrativeSubsystem.h"
#include "World/PHCharacter.h"
#include "World/PHInventory.h"
#include "World/PHPlayerController.h"

#if WITH_DEV_AUTOMATION_TESTS
void RunPHRowReview(UWorld* World);
void RunPHStatementTest(UWorld* World);
void RunPHSaveTest(UWorld* World);
void RunPHWalkthrough(UWorld* World);
void RunPHBoardingRead(UWorld* World);
void RunPHOpeningTest(UWorld* World);
void RunPHInkTest(UPHNarrativeSubsystem* Session);
void RunPHRowTest(UWorld* World);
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
    LoadPassengers();
    CabinSeat=ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Environments/Row09/SM_MonsoonSeat")).Object;
    CabinArm=ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Environments/Row09/SM_MonsoonArm")).Object;
    CabinBay=ConstructorHelpers::FObjectFinder<UStaticMesh>(TEXT("/Game/Environments/Row09/SM_MonsoonBay")).Object;
    HUDClass = APHAisleHUD::StaticClass();
}

void APHGameMode::StartPlay()
{
    auto* Session=GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    Session->EnterCabin();
    bool Lab=Session->bDrills;
    const bool Rehearsal=!Session->bOpenedRehearsal && FParse::Param(FCommandLine::Get(),TEXT("PHRehearsal"));
    if (Rehearsal)
    {
        Session->bOpenedRehearsal=true;
        Session->bDrills=Lab=true;
    }
#if WITH_DEV_AUTOMATION_TESTS
    for (const TCHAR* Flag : {TEXT("PHMovementTest"),TEXT("PHCameraTest"),TEXT("PHInteractionTest"),
        TEXT("PHInventoryTest"),TEXT("PHInterventionTest"),TEXT("PHDisguiseTest"),TEXT("PHTestReload")})
        Lab |= FParse::Param(FCommandLine::Get(),Flag);
#endif
    TArray<FVector> Seats;
    AActor* Rig = Aisle::Build(GetWorld(),Lab,Seats);
    FillSeats(Rig,Seats);
    Super::StartPlay();
    if (auto* PC = GetWorld()->GetFirstPlayerController())
    {
        if (auto* Pawn = Cast<APHCharacter>(PC->GetPawn()))
        {
            if (FPHCampaign::Selected()) Pawn->Campaign.Begin(Pawn,Rig);
            else if (Lab)
            {
                Pawn->SetActorLocationAndRotation(FVector(0,0,92),FRotator::ZeroRotator);
                Pawn->Drill().Build(Rig);
                Pawn->GetInventory()->BindAisle(Rig);
                PC->SetControlRotation(FRotator(-13,0,0));
                if (Rehearsal) Pawn->StartRehearsal();
            }
            else Pawn->Mission.Begin(Pawn,Rig,Session);
        }
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(), TEXT("PHRowReview"))) RunPHRowReview(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHStatementTest"))) RunPHStatementTest(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHSaveTest"))) RunPHSaveTest(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHInkTest"))) RunPHInkTest(Session);
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHOpeningTest"))) RunPHOpeningTest(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHWalkthrough"))) RunPHWalkthrough(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHBoardingRead"))) RunPHBoardingRead(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHRowTest"))) RunPHRowTest(GetWorld());
    else if (FParse::Param(FCommandLine::Get(), TEXT("PHInterventionTest")) ||
        FParse::Param(FCommandLine::Get(), TEXT("PHCueTest")))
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
