#pragma once

#include "CoreMinimal.h"

enum class EPHGuardTask { Patrol, Investigate, Signal, Search, Return, Diverted };

enum class EPHWatch { Post, ToLeft, Left, ToRight, Right, Spill };

// Coordinates in the open middle crossover, between the backs and feet of rows 9 and 12.
struct FPHGuard
{
    static inline const FVector Post{1260,340,0};
    FVector Position=Post, LastCue=FVector::ZeroVector;
    EPHGuardTask Task=EPHGuardTask::Patrol;
    float Yaw=-90, Speed=0;
    int32 Signals=0;

    EPHWatch Watch=EPHWatch::Post;
    float Opening() const;
    void CheckSpill();
    void Step(float Dt,const TOptional<FVector>& Cue,bool Distracted);
    const TCHAR* Status() const;

private:
    float Age=0, Pause=1.6f;
    void FollowSchedule(float Dt);
    void Enter(EPHGuardTask Next);
    bool Move(float Dt,FVector Goal,float Pace);
    void Turn(float Dt,float Target);
};
