#pragma once
#include "CoreMinimal.h"
#include "World/PHDisguise.h"

enum class EPHNotice { Calm, Heard, Watching, Suspicious, Fading, Detected };

// One observer, one target. Memory is local to the attempt, never a story fact.
struct FPHPerception
{
    float Suspicion=0, Recognition=0, SoundTime=0;
    EPHNotice Notice=EPHNotice::Calm;
    bool bKnown=false, bSawTarget=false, bHeardStep=false;
    static bool Clear(UWorld* World,const AActor* Target,FVector Eye,FVector Point);
    static bool InView(FVector Eye,FVector Forward,FVector Point);
    void Update(float Dt,bool Sight,bool Footstep,const FPHDisguise& Clothes,bool Sprint);
    const TCHAR* Label() const;
};
