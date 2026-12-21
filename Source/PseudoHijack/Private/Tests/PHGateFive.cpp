#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHAisle.h"
#include "Engine/World.h"
#include "CollisionShape.h"

bool CheckPHGateFive(UWorld* World,APHCharacter* Player)
{
    bool Passed=true;
    auto Require=[&](const TCHAR* Name,bool Ok)
    {
        Passed &= Ok;
        UE_LOG(LogTemp,Display,TEXT("PHGate5 %s %s"),Name,Ok ? TEXT("OK") : TEXT("FAIL"));
    };
    const FPHDisguise Default;
    int Seats=0,Blocked=0;
    for (int Row=-3; Row<=18; ++Row)
    {
        for (int Y : {-166,-229,-292,130,193,256,319,580,643,706})
        {
            if (Y<580 && (Row==10 || Row==11)) continue;
            if (Y>0 && Y<580 && (Row==1 || Row==2 || Row==15 || Row==16)) continue;
            ++Seats;
            const double X=Row*Aisle::RowSpacing;
            const FVector Eye(X,Y,137);
            FPHPerception S;
            S.Sample(World,Player,Eye,-FVector::ForwardVector,{X-78,double(Y),110},{X-78,double(Y),14},
                true,true,.1f,Default,true);
            if (S.SightPath==EPHTrace::Blocked && S.StepPath==EPHTrace::Blocked && !S.bSawTarget &&
                !S.bHeardStep && S.Suspicion==0) ++Blocked;
            else UE_LOG(LogTemp,Warning,TEXT("PHGate5 leak row=%d y=%d sight=%d step=%d"),Row,Y,int(S.SightPath),int(S.StepPath));
        }
    }
    UE_LOG(LogTemp,Display,TEXT("PHGate5 solid backs=%d/%d"),Blocked,Seats);
    Require(TEXT("SeatOcclusion"),Seats==190 && Blocked==Seats);
    for (double Y : {Aisle::LeftLane,Aisle::RightLane})
    {
        const FVector Eye(1370,Y,159), Chest(1190,Y,129), Feet(1190,Y,14);
        const FVector Facing=-FVector::ForwardVector;
        FPHPerception S;
        S.Sample(World,Player,Eye,Facing,Chest,Feet,true,true,.1f,Default,true);
        Require(TEXT("OpenLane"),S.bSawTarget && S.bHeardStep);
        S.Sample(World,Player,Eye,-Facing,Chest,Feet,true,false,.1f,Default,false);
        Require(TEXT("ImpulseOnce"),S.SightPath==EPHTrace::Behind && !S.bHeardStep && S.SoundTime>0 && S.Notice==EPHNotice::Heard);
        S.Sample(World,Player,Eye,Facing,Chest,Feet,false,false,1.f,Default,false);
        Require(TEXT("Hidden"),S.SightPath==EPHTrace::Gated && !S.bSawTarget && S.StepPath==EPHTrace::None);
        S.Sample(World,Player,Eye,Facing,Chest-FVector(720,0,0),Feet-FVector(720,0,0),true,true,.1f,Default,false);
        Require(TEXT("Range"),S.SightPath==EPHTrace::Range && S.StepPath==EPHTrace::Range && !S.bHeardStep);
    }

    // Probe the corners of the usable crossing at several simulation rates.
    for (int FPS : {30,60,120})
    {
        const float Dt=1.f/FPS;
        FPHPerception Detector;
        int Frames=0;
        while (Detector.Notice!=EPHNotice::Detected && Frames<FPS)
        {
            Detector.Update(Dt,true,false,Default,false);
            ++Frames;
        }
        // Recognition starts on the next frame after crossing 48%. The remaining
        // suspicion then accumulates 15% faster. Round each stage to a complete tick.
        const int Initial=FMath::CeilToInt(.48*.62*FPS);
        const int Expected=Initial+FMath::CeilToInt((.62*FPS-Initial)/1.15);
        UE_LOG(LogTemp,Display,TEXT("PHGate5 detection fps=%d frames=%d expected=%d"),FPS,Frames,Expected);
        Require(TEXT("DetectionTime"),Frames==Expected && Detector.Notice==EPHNotice::Detected);
        for (double X : {1100.,1600.})
        for (double Y : {-18.,466.})
        {
            FPHGuard Guard;
            const FVector Cue(X,Y,0);
            bool Searched=false,Returned=false,Clearance=true;
            for (int Frame=0; Frame<16*FPS; ++Frame)
            {
                const FVector Before=Guard.Position;
                Guard.Step(Dt,Frame==0 ? TOptional<FVector>(Cue) : TOptional<FVector>(),false);
                if (!Before.Equals(Guard.Position,.01))
                    Clearance &= !World->SweepTestByChannel(Before+FVector(0,0,90),Guard.Position+FVector(0,0,90),
                        FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(32,86),FCollisionQueryParams(NAME_None,false,Player));
                Searched |= Guard.Task==EPHGuardTask::Search;
                if (Guard.Task==EPHGuardTask::Patrol)
                {
                    Returned=Guard.Position.Equals(FPHGuard::Post,.1);
                    break;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("PHGate5 fps=%d x=%.0f y=%.0f clear=%d search=%d home=%d"),
                FPS,X,Y,Clearance,Searched,Returned);
            Require(TEXT("GuardRecovery"),Clearance && Searched && Returned && Guard.Signals==1 && Guard.LastCue.Equals(Cue));
        }
    }
    return Passed;
}
#endif
