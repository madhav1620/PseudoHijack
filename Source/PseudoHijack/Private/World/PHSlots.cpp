#include "World/PHCharacter.h"
#include "World/PHInventory.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Kismet/GameplayStatics.h"

void APHCharacter::SaveSlot()
{
    if (Mission.Active()) Mission.OpenSlots(EPHMenu::Save);
    else Inventory->Save();
}

void APHCharacter::LoadSlot()
{
    if (Mission.Active()) Mission.OpenSlots(EPHMenu::Load);
    else Inventory->Restore();
}

FString FPHRowEight::SaveStatus() const { return Story->Saves->Message(); }

void FPHRowEight::OpenSlots(EPHMenu Mode)
{
    auto& Disk=*Story->Saves;
    if (Menu!=EPHMenu::Closed || (Mode!=EPHMenu::Access && Disk.Prefix.IsEmpty()) || Story->Restoring()) return;
    if (Disk.Failed() && Mode==EPHMenu::Save) { Disk.Retry(); return; }
    if (!UGameplayStatics::SetGamePaused(Pawn,true)) return;
    Menu=Mode;
    Slots.Reset();
    Selection=0;
    Confirm=false;
    Notice.Reset();
    if (Mode==EPHMenu::Access) return;
    if (Mode==EPHMenu::Replay)
    {
        const auto& Parent=Story->Recap(Map.Run);
        auto Key=Disk.Chapter(Parent.RunId,Map.Chapter);
        Slots.Add({Key,TEXT("CHAPTER 01   /   SOMEONE IN YELLOW"),Disk.Inspect(Key)});
        return;
    }
    if (Mode==EPHMenu::Load)
    {
        for (const auto& Key : Disk.Runs())
            Slots.Add({Key,TEXT("AUTOSAVE"),Disk.Inspect(Key)});
        Slots.Sort([](const FPHSlot& A,const FPHSlot& B){ return A.Pair.Best.Timestamp>B.Pair.Best.Timestamp; });
        const int Other=Slots.IndexOfByPredicate([this](const FPHSlot& Slot){
            return Slot.Pair.Result==EPHRead::Valid && Slot.Pair.Best.State.RunId!=Record.RunId;
        });
        if (Other>=0) Selection=Other;
    }
    for (int I=1; I<=3; ++I)
    {
        const auto Key=Disk.Manual(I);
        Slots.Add({Key,FString::Printf(TEXT("SLOT   %02d"),I),Disk.Inspect(Key)});
    }
}

void FPHRowEight::StepSlot(int Direction)
{
    const int Count=Menu==EPHMenu::Access ? AccessCount : Slots.Num();
    if (!Count) return;
    Selection=(Selection+Direction+Count)%Count;
    Confirm=false;
    Notice.Reset();
}

void FPHRowEight::CloseSlots()
{
    Menu=EPHMenu::Closed;
    Slots.Reset();
    UGameplayStatics::SetGamePaused(Pawn,false);
}

bool FPHRowEight::Enabled(int Option) const
{
    if (!Story) return false;
    switch (Option)
    {
    case 0: return Story->LargeCaptions;
    case 1: return Story->PauseChoices;
    case 2: return Story->GentleLook;
    case 3: return Story->BoostDialogue;
    default: return false;
    }
}

void FPHRowEight::ChooseSlot()
{
    if (Menu==EPHMenu::Access)
    {
        switch (Selection)
        {
        case 0: Story->LargeCaptions=!Story->LargeCaptions; break;
        case 1:
            Story->PauseChoices=!Story->PauseChoices;
            if (Beat==EPHBeat::Question && Story->PauseChoices) Prompt.bPaused=true;
            break;
        case 2: Story->GentleLook=!Story->GentleLook; break;
        case 3: Story->BoostDialogue=!Story->BoostDialogue; break;
        }
        return;
    }
    auto& Disk=*Story->Saves;
    if (Disk.Busy())
    {
        Notice=Disk.Failed() ? TEXT("Unsaved progress. Close and press F5 to retry.") : TEXT("Finishing save. Try again shortly.");
        return;
    }
    auto& Slot=Slots[Selection];
    auto Pair=Disk.Inspect(Slot.Key);
    if (Pair.Result!=Slot.Pair.Result || Pair.Best.Generation!=Slot.Pair.Best.Generation ||
        Pair.Backup!=Slot.Pair.Backup)
    {
        Slot.Pair=Pair;
        Confirm=false;
        Notice=TEXT("Slot updated. Check the selection.");
        return;
    }
    if (Pair.Result==EPHRead::Future || (Menu!=EPHMenu::Save && Pair.Result!=EPHRead::Valid))
    {
        Notice=TEXT("Unavailable. Choose another slot.");
        return;
    }
    if (!Confirm)
    {
        Confirm=true;
        Notice=Menu==EPHMenu::Replay ? TEXT("Start a separate run? The original will stay available.") :
            Menu==EPHMenu::Load ? (Pair.Backup ? TEXT("Damaged copy. Load the backup and leave this run?") :
                TEXT("Leave this run and resume the selected checkpoint?")) :
            Pair.Result==EPHRead::Missing ? TEXT("Save here?") : TEXT("Replace the selected manual save?");
        return;
    }
    if (Menu==EPHMenu::Save)
    {
        auto Point=Story->Resume;
        Point.Timestamp=FDateTime::UtcNow().GetTicks();
        if (Beat==EPHBeat::Approach) Point.Retries=Retries;
        Disk.Queue(Slot.Key,Point);
        CloseSlots();
        return;
    }
    auto Point=Pair.Best;
    if (Menu==EPHMenu::Replay && (Map.Chapter!=1 || Point.State.RunId!=Story->Recap(Map.Run).RunId ||
        !Pair.Best.Entry(Map.Chapter,Point)))
    {
        Notice=TEXT("Chapter entry unavailable.");
        return;
    }
    if (!Story->LoadCheckpoint(Point)) { Notice=TEXT("Cannot resume this save in this build."); return; }
    CloseSlots();
    UGameplayStatics::OpenLevel(Pawn,TEXT("/Engine/Maps/Entry"));
}
