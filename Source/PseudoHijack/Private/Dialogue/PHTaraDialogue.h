#pragma once

#include "Story/PHStory.h"

// A short-lived projection. No Ink state or choice indices enter a save.
struct FPHTaraDialogue
{
    TArray<FName> Options;
    FString LineId;
    FString Caption;

    static FPHTaraDialogue Read(const FPHStorySnapshot& Record);
};
