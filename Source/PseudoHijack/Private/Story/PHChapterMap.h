#pragma once

#include "Story/PHStory.h"

// Unvisited labels and consequences never enter the display model.
struct FPHRouteStep
{
    FString Stage;
    FString Visited;
    int32 Slot;
    int32 Count;
};

struct FPHChapterMap
{
    TArray<FPHRouteStep> Steps;
    FString Title,Summary;
    int32 Chapter=0,Reached=0;
    int32 Run=0,RunCount=1; // Zero is live. Previous runs are newest first.
    bool Active() const { return Chapter!=0; }
    void Close() { *this=FPHChapterMap{}; }
    void Show(const FPHStorySnapshot& S,int32 Requested=0);
};
