#pragma once

#include "CoreMinimal.h"

enum class EPHWitness { Tara, Leela, Traveller };
enum class EPHWaterTask { None, Assigned, Across };

struct FPHDisguise
{
    bool bTee = false;
    bool bSawChange = false;
    bool bApron = false;
    EPHWaterTask Task = EPHWaterTask::None;

    bool Recognises(EPHWitness Who) const
    {
        return Who != EPHWitness::Traveller || bSawChange || !bTee;
    }

    bool Escorted() const { return bApron && Task != EPHWaterTask::None; }
    bool CanMeetJoseph() const { return !bApron; }
    void Change(bool bObserved)
    {
        bTee = !bTee;
        bSawChange |= bObserved;
    }
    void VisitLeela()
    {
        bApron = !bApron;
        Task = bApron ? EPHWaterTask::Assigned : EPHWaterTask::None;
    }
    // Close the barrier only once the capsule is clear on the public side.
    bool UpdateRoute(FVector P)
    {
        if (!Escorted()) return false;
        if (P.Y > 203) Task = EPHWaterTask::Across;
        if (P.Y > 350 || (P.Y < 115 && (P.X < 1100 || P.X > 1530 || P.Y < -25 || Task == EPHWaterTask::Across)))
        {
            Task = EPHWaterTask::None;
            return true;
        }
        return false;
    }
};
