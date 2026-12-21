#include "Dialogue/PHTaraDialogue.h"
#include "Inkpot/InkpotStoryInternal.h"
#include "Ink/Choice.h"
#include "Internationalization/StringTableCore.h"
#include "Internationalization/StringTableRegistry.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

FPHTaraDialogue FPHTaraDialogue::Read(const FPHStorySnapshot& Record)
{
    if (!FStringTableRegistry::Get().FindStringTable(TEXT("PHTara")))
    {
        LOCTABLE_FROMFILE_GAME("PHTara", "PH.Dialogue.Tara", "Dialogue/Tara.csv");
    }
    FString Json;
    if (!FFileHelper::LoadFileToString(Json, *(FPaths::ProjectContentDir() / TEXT("Dialogue/Tara.json"))))
        return {};

    const auto Story = MakeShared<FInkpotStoryInternal>(Json, 1);
    if (!Story->IsValidStory()) return {};
    Story->ChoosePathString(TEXT("row_eight"), true, {});
    Story->ContinueMaximally();
    FPHTaraDialogue Result;
    for (const auto& Choice : Story->GetCurrentChoices())
    {
        if (!Choice) return {};
        Result.Options.Add(FName(*Choice->GetText().TrimStartAndEnd()));
    }
    if (Result.Options.Num()!=2 || !Result.Options.Contains(FName(TEXT("Open"))) ||
        !Result.Options.Contains(FName(TEXT("Lead")))) return {};

    const FName Selected = Record.Option(TEXT("A"));
    if (Selected.IsNone()) return Result;
    const int32 Index = Result.Options.IndexOfByKey(Selected);
    if (Index == INDEX_NONE) return {};
    Story->ChooseChoiceIndex(Index);
    Result.Options.Reset();
    Result.LineId = Story->ContinueMaximally().TrimStartAndEnd();
    const auto Table = FStringTableRegistry::Get().FindStringTable(TEXT("PHTara"));
    if (!Table || !Table->FindEntry(FTextKey(*Result.LineId))) return {};
    const auto Subtitle = FText::FromStringTable(TEXT("PHTara"), Result.LineId);
    if (Subtitle.IsEmpty()) return {};
    Result.Caption = TEXT("TARA     ") + Subtitle.ToString();
    return Result;
}
