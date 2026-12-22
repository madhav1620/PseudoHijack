#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"
#include "Containers/Ticker.h"

void RunPHSaveTest(UWorld* World)
{
    auto* PC=World->GetFirstPlayerController();
    auto* Pawn=CastChecked<APHCharacter>(PC->GetPawn());
    auto* Session=World->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    const bool Read=FParse::Param(FCommandLine::Get(),TEXT("PHSaveRead"));
    static int Stage=0;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(Pawn,
        [=,Last=EKeys::Invalid,Wait=0](float) mutable
    {
        auto& M=Pawn->Mission;
        auto& Store=*Session->Saves;
        auto End=[](bool Pass)
        {
            UE_LOG(LogTemp,Display,TEXT("PHSaveTest: %s stage %d"),Pass?TEXT("PASS"):TEXT("FAIL"),Stage);
            FPlatformMisc::RequestExitWithStatus(false,Pass?0:1);
            return false;
        };
        if (!Store.Prefix.StartsWith(TEXT("PH68QA_")) || ++Wait>150 || Store.Failed()) return End(false);
        auto Key=[&](FKey K,bool Down=true)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
            Last=Down ? K : EKeys::Invalid;
        };
        if (Last.IsValid()) { Key(Last,false); return true; }
        if (Store.Busy() || Wait<5) return true;
        const auto Manual=Store.Manual(1);
        auto Pair=Store.Inspect(Manual);
        auto* Disk=IPlatformFeaturesModule::Get().GetSaveGameSystem();
        UE_LOG(LogTemp,Display,TEXT("PHSaveTest step %d menu %d"),Stage,int(M.Menu));
        switch (Stage++)
        {
        case 0:
            if (Read)
            {
                if (Pair.Result!=EPHRead::Valid || !Pair.Backup || Pair.Best.Prompt!=TEXT("A")) return End(false);
                Key(EKeys::F9);
                Stage=10;
                break;
            }
            M.Use();
            Pawn->SetActorLocation(FVector(1125,-18,Pawn->GetActorLocation().Z));
            M.Route=EPHPath::Low;
            M.Retries=2;
            M.Use();
            if (M.Beat!=EPHBeat::Question) return End(false);
            break;
        case 1: Key(EKeys::F5); break;
        case 2:
            if (M.Menu!=EPHMenu::Save || M.Slots.Num()!=3) return End(false);
            Key(EKeys::E);
            break;
        case 3:
            if (!M.Confirm) return End(false);
            Key(EKeys::E);
            break;
        case 4:
            if (Pair.Result!=EPHRead::Valid || Pair.Best.Prompt!=TEXT("A")) return End(false);
            M.Answer(1);
            M.Use();
            M.Use();
            M.Use();
            break;
        case 5:
            // Wait for both story writes to finish before simulating a failed manual write.
            if (Store.Inspect(Store.Auto(M.Record.RunId)).Best.Anchor()!=TEXT("FieldNotes")) return End(false);
            Store.SimulateFull=true;
            Store.Queue(Manual,Session->Resume);
            if (!Store.Failed() || Store.Inspect(Manual).Best.Generation!=1) return End(false);
            Store.SimulateFull=false;
            Store.Retry();
            break;
        case 6:
        {
            if (Pair.Best.Generation!=2 || Pair.Best.Anchor()!=TEXT("FieldNotes")) return End(false);
            auto Bytes=Pair.Best.Encode();
            Bytes.SetNum(29);
            if (!Disk->SaveGame(false,*(Manual+TEXT("_B")),0,Bytes)) return End(false);
            return End(Store.Inspect(Manual).Backup && Store.Inspect(Manual).Best.Generation==1);
        }
        case 10:
            if (M.Menu!=EPHMenu::Load || !Store.Runs().Contains(Store.Auto(Pair.Best.State.RunId))) return End(false);
            if (!M.Slots.ContainsByPredicate([&](const auto& Slot){ return Slot.Key==Manual; })) return End(false);
            while (M.Slots[M.Selection].Key!=Manual) M.StepSlot(1);
            Key(EKeys::E);
            break;
        case 11:
            if (!M.Confirm) return End(false);
            Key(EKeys::E);
            break;
        case 12:
            UE_LOG(LogTemp,Display,TEXT("Recovered prompt beat %d time %.1f path %d retries %d"),
                int(M.Beat),M.Prompt.Remaining,int(M.Route),M.Retries);
            if (M.Beat!=EPHBeat::Question || M.Prompt.Remaining<8 || M.Route!=EPHPath::Low ||
                Session->Resume.Parent!=Pair.Best.State.RunId || M.Retries!=2) return End(false);
            M.Answer(0);
            M.Use();
            M.Use();
            M.Use();
            break;
        case 13:
            if (M.Beat!=EPHBeat::Report) return End(false);
            M.ToggleMap();
            M.OpenSlots(EPHMenu::Replay);
            if (M.Menu!=EPHMenu::Replay) return End(false);
            M.ChooseSlot();
            M.ChooseSlot();
            return false;
        case 14:
        {
            if (M.Record.Decisions.Num() || !Session->Resume.Parent.IsValid()) return End(false);
            Store.Queue(Manual,Session->Resume);
            break;
        }
        case 15:
        {
            const auto Parent=Store.Inspect(Store.Auto(Session->Resume.Parent));
            return End(Parent.Result==EPHRead::Valid && Parent.Best.State.Question==EPHQuestion::Open &&
                Pair.Best.State.RunId==M.Record.RunId && Pair.Best.State.RunId!=Parent.Best.State.RunId);
        }
        default: return End(false);
        }
        return true;
    }),.25f);
}
#endif
