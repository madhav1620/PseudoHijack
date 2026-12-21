#pragma once
#include "CoreMinimal.h"
#include "World/PHDisguise.h"

enum class EPHNotice { Calm, Heard, Watching, Suspicious, Fading, Detected };

enum class EPHTrace { None, Gated, Range, Behind, Blocked, Clear };

// One observer, one target. Memory is local to the attempt, never a story fact.
struct FPHPerception
{
    float Suspicion=0, Recognition=0, SoundTime=0;
    EPHNotice Notice=EPHNotice::Calm;
    bool bKnown=false, bSawTarget=false, bHeardStep=false;
    static constexpr double SightRange=650., HearingRange=490., ConeCos=.42;
    EPHTrace SightPath=EPHTrace::None, StepPath=EPHTrace::None;
    float StepAge=0;
    FVector Sensor=FVector::ZeroVector, Facing=FVector::ForwardVector;
    void Sample(UWorld* World,const AActor* Target,FVector Eye,FVector Forward,FVector Chest,FVector Feet,
        bool Eligible,bool LoudStep,float Dt,const FPHDisguise& Clothes,bool Sprint);
    static bool Clear(UWorld* World,const AActor* Target,FVector Eye,FVector Point);
    static bool InView(FVector Eye,FVector Forward,FVector Point);
    void Update(float Dt,bool Sight,bool Footstep,const FPHDisguise& Clothes,bool Sprint);
    const TCHAR* Label() const;
};
