#pragma once

#include "CoreMinimal.h"

enum class EPHDecision { None, Talk, Intervene };
enum class EPHResult { Pending, BothAlive, HostageLost, FaizLost };
struct FPHSupport
{
    bool Leela=true, Meera=false, Listened=true;
    EPHResult Resolve(EPHDecision Choice) const
    {
        if (Choice==EPHDecision::Talk) return Meera || Listened ? EPHResult::BothAlive : EPHResult::HostageLost;
        if (Choice==EPHDecision::Intervene) return Leela ? EPHResult::BothAlive : EPHResult::FaizLost;
        return EPHResult::Pending;
    }
};
