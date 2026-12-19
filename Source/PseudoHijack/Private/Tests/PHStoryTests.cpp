#if WITH_DEV_AUTOMATION_TESTS

#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Session/PHNarrativeSubsystem.h"
#include "World/PHCharacter.h"
#include "World/PHPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPHStoryTest, "PseudoHijack.Story.FirstQuestion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPHStoryTest::RunTest(const FString& Parameters)
{
    FPHStory Story;
    TestTrue(TEXT("No active scene"), Story.RecordBell(FGuid()) == EPHCommit::Stale);
    Story.EnterCabin();
    const FGuid Scene = Story.Read().SceneInstance;
    TestTrue(TEXT("Invalid answer"), Story.AskTara(Scene, EPHQuestion::Unasked, false) == EPHCommit::Invalid);
    TestTrue(TEXT("Open"), Story.AskTara(Scene, EPHQuestion::Open, false) == EPHCommit::Applied);
    TestTrue(TEXT("Repeat"), Story.AskTara(Scene, EPHQuestion::Open, false) == EPHCommit::Duplicate);
    TestTrue(TEXT("Late timeout"), Story.AskTara(Scene, EPHQuestion::Open, true) == EPHCommit::Conflict);
    TestTrue(TEXT("Open tag"), Story.Read().Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Story.QuestionA.Open"))));
    TestTrue(TEXT("No timeout on manual answer"), !Story.Read().bTimedOut);
    TestEqual(TEXT("Single commit"), Story.Read().Revision, 1);

    FPHStory Other;
    Other.EnterCabin();
    TestTrue(TEXT("Independent runs"), Other.Read().RunId != Story.Read().RunId);
    TestTrue(TEXT("Timeout"), Other.AskTara(Other.Read().SceneInstance, EPHQuestion::Open, true) == EPHCommit::Applied);
    TestTrue(TEXT("Timeout history"), Other.Read().bTimedOut && Other.Read().Question == EPHQuestion::Open);
    return true;
}

// Standalone development game only. A second StartPlay must see the original session.
void RunPHReloadTest(UWorld* World)
{
    static FGuid FirstScene;
    static FGuid FirstRun;
    UPHNarrativeSubsystem* Session = World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    APHPlayerController* PC = Cast<APHPlayerController>(World->GetFirstPlayerController());
    const FPHStorySnapshot Before = Session->GetSnapshot();
    bool bPass = PC && Cast<APHCharacter>(PC->GetPawn()) && Before.SceneInstance.IsValid();
    if (bPass && !FirstRun.IsValid())
    {
        FirstScene = Before.SceneInstance;
        FirstRun = Before.RunId;
        bPass = Session->RecordBell(FirstScene) == EPHCommit::Applied
            && PC->PresentedStory.Revision == 1
            && Session->RecordBell(FirstScene) == EPHCommit::Duplicate
            && Session->AskTara(FirstScene, EPHQuestion::Lead) == EPHCommit::Applied
            && Session->AskTara(FirstScene, EPHQuestion::Lead) == EPHCommit::Duplicate
            && Session->ExpireQuestion(FirstScene) == EPHCommit::Conflict
            && PC->GetDecisionCount() == 1 && PC->PresentedStory.Revision == 2;
        if (bPass)
        {
            UE_LOG(LogTemp, Display, TEXT("PHTestReload: committed once, reloading Entry"));
            UGameplayStatics::OpenLevel(World, TEXT("/Engine/Maps/Entry"));
            return;
        }
    }
    else if (bPass)
    {
        bPass = Before.RunId == FirstRun && Before.SceneInstance != FirstScene
            && Before.Revision == 2 && PC->PresentedStory.Question == EPHQuestion::Lead
            && Before.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Evidence.Row08.BagBell")))
            && Before.Facts.HasTagExact(FGameplayTag::RequestGameplayTag(TEXT("Story.QuestionA.Lead")))
            && Session->AskTara(FirstScene, EPHQuestion::Open) == EPHCommit::Stale
            && PC->GetDecisionCount() == 0;
    }
    UE_LOG(LogTemp, Display, TEXT("PHTestReload: %s"), bPass ? TEXT("PASS") : TEXT("FAIL"));
    FPlatformMisc::RequestExitWithStatus(false, bPass ? 0 : 1);
}
#endif
