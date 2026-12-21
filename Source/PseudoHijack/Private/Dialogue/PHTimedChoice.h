#pragma once

#include "Story/PHStory.h"

// Transient UI state. Only the subsystem commits and retains the answer.
struct FPHTimedChoice
{
    static constexpr double Duration=12.0;
    FGuid Scene;
    FName Id;
    double Remaining=0;
    bool bPaused=false;
    bool bWarning=false;

    bool Begin(const FPHStorySnapshot& Snapshot,FName Decision)
    {
        *this=FPHTimedChoice{};
        const bool Tara=Decision==TEXT("A") && Snapshot.Decisions.IsEmpty();
        const bool Faiz=Decision==TEXT("E") && Snapshot.Decisions.Num()==4;
        if (!Snapshot.SceneInstance.IsValid() || (!Tara && !Faiz)) return false;
        Id=Decision;
        Scene=Snapshot.SceneInstance;
        Remaining=Duration;
        bWarning=Faiz && Snapshot.Option(TEXT("B"))!=TEXT("Aid") && Snapshot.Option(TEXT("D"))!=TEXT("Help");
        return true;
    }

    void Toggle()
    {
        if (Remaining>0 && !bWarning) bPaused=!bPaused;
    }

    bool Advance(double Seconds)
    {
        if (Remaining<=0 || bPaused || bWarning || Seconds<=0) return false;
        Remaining=FMath::Max(0.,Remaining-Seconds);
        return Remaining==0;
    }

    FName Option(int32 Index) const
    {
        if (bWarning || (Index!=0 && Index!=1)) return NAME_None;
        if (Id==TEXT("A")) return Index==0 ? TEXT("Open") : TEXT("Lead");
        if (Id==TEXT("E")) return Index==0 ? TEXT("Listen") : TEXT("Interrupt");
        return NAME_None;
    }

    static FString History(const FPHStorySnapshot& Record,FName Decision)
    {
        for (const auto& D : Record.Decisions)
        {
            if (D.Id!=Decision) continue;
            const TCHAR* Mode=D.bTimedOut ? TEXT("TIMEOUT") : TEXT("CHOSEN");
            return FString::Printf(TEXT("%s   /   %s"),Mode,*D.Option.ToString().ToUpper());
        }
        return {};
    }
};
