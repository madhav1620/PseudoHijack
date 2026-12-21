#pragma once

#include "Story/PHStory.h"

// A transient reading of a committed snapshot. Pins never become evidence.
struct FPHInvestigation
{
    int32 Cursor=INDEX_NONE;
    int32 Pinned=INDEX_NONE;
    bool Active() const { return Cursor!=INDEX_NONE; }
    void Close() { Cursor=Pinned=INDEX_NONE; }
    void Inspect(const FPHStorySnapshot& S);
    void Step(const FPHStorySnapshot& S,int32 Direction);
    static const TCHAR* Source(const FPHEvidenceRecord& E);
    static const TCHAR* Channel(const FPHEvidenceRecord& E);
    static TArray<FString> Reconstruct(const FPHEvidenceRecord& E);
    static FString Compare(const FPHStorySnapshot& S,int32 First,int32 Second);
};
