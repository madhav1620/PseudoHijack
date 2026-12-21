#include "World/PHPerception.h"
#include "Engine/World.h"

bool FPHPerception::Clear(UWorld* World,const AActor* Target,FVector Eye,FVector Point)
{
    return !World->LineTraceTestByChannel(Eye,Point,ECC_Visibility,FCollisionQueryParams(NAME_None,false,Target));
}

bool FPHPerception::InView(FVector Eye,FVector Forward,FVector Point)
{
    const FVector Delta=Point-Eye;
    return Delta.SizeSquared()<=FMath::Square(SightRange) &&
        FVector::DotProduct(Forward.GetSafeNormal2D(),Delta.GetSafeNormal2D())>=ConeCos;
}

void FPHPerception::Sample(UWorld* World,const AActor* Target,FVector Eye,FVector Forward,FVector Chest,FVector Feet,
    bool Eligible,bool LoudStep,float Dt,const FPHDisguise& Clothes,bool Sprint)
{
    Sensor=Eye;
    Facing=Forward;
    if (!Eligible) SightPath=EPHTrace::Gated;
    else if (FVector::DistSquared(Eye,Chest)>FMath::Square(SightRange)) SightPath=EPHTrace::Range;
    else if (!InView(Eye,Forward,Chest)) SightPath=EPHTrace::Behind;
    else SightPath=Clear(World,Target,Eye,Chest) ? EPHTrace::Clear : EPHTrace::Blocked;

    // Retain the result long enough to read it, but deliver the impulse exactly once.
    StepAge=FMath::Max(0.f,StepAge-Dt);
    if (StepAge==0) StepPath=EPHTrace::None;
    if (LoudStep)
    {
        StepAge=.85f;
        if (FVector::DistSquared(Eye,Feet)>=FMath::Square(HearingRange)) StepPath=EPHTrace::Range;
        else StepPath=Clear(World,Target,Eye,Feet) ? EPHTrace::Clear : EPHTrace::Blocked;
    }
    Update(Dt,SightPath==EPHTrace::Clear,LoudStep && StepPath==EPHTrace::Clear,Clothes,Sprint);
}

void FPHPerception::Update(float Dt,bool Sight,bool Footstep,const FPHDisguise& Clothes,bool Sprint)
{
    bSawTarget=Sight;
    bHeardStep=Footstep;
    Recognition=FMath::Max(0.f,Recognition-Dt);
    SoundTime=FMath::Max(0.f,SoundTime-Dt);
    bKnown=Recognition>0;
    if (Footstep)
    {
        SoundTime=.85f;
        // Noise draws attention but cannot identify the player on its own.
        Suspicion=FMath::Max(Suspicion,FMath::Min(.48f,Suspicion+.23f));
    }
    if (Sight)
    {
        const float Cue=Clothes.Escorted() ? .22f : Clothes.bTee ? .55f : 1.f;
        const float Rate=FMath::Max(bKnown ? 1.15f : Cue,Sprint ? 1.45f : 0.f);
        Suspicion=FMath::Min(1.f,Suspicion+Dt*Rate/.62f);
        if (Suspicion>=.48f) Recognition=6.f;
        Notice=Suspicion>=1 ? EPHNotice::Detected :
            Suspicion>=.48f ? EPHNotice::Suspicious : EPHNotice::Watching;
    }
    else if (SoundTime>0) Notice=EPHNotice::Heard;
    else
    {
        Suspicion=FMath::Max(0.f,Suspicion-Dt*.85f);
        Notice=Suspicion>0 ? EPHNotice::Fading : EPHNotice::Calm;
    }
}

const TCHAR* FPHPerception::Label() const
{
    switch (Notice)
    {
        case EPHNotice::Heard: return TEXT("HEARD FOOTSTEPS");
        case EPHNotice::Watching: return bKnown ? TEXT("RECOGNISED") : TEXT("WATCHING");
        case EPHNotice::Suspicious: return TEXT("SUSPICIOUS");
        case EPHNotice::Detected: return TEXT("SPOTTED");
        case EPHNotice::Fading: return TEXT("LOSING INTEREST");
        default: return TEXT("CLEAR");
    }
}
