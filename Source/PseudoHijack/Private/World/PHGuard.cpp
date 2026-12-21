#include "World/PHGuard.h"

void FPHGuard::Enter(EPHGuardTask Next)
{
    Task=Next;
    Age=0;
    if (Task==EPHGuardTask::Signal) ++Signals;
    if (Task==EPHGuardTask::Patrol)
    {
        Pause=1.6f;
        bOutbound=true;
    }
}

void FPHGuard::Turn(float Dt,float Target)
{
    Yaw=FRotator::NormalizeAxis(FMath::FixedTurn(Yaw,Target,Dt*195.f));
}

bool FPHGuard::Move(float Dt,FVector Goal,float Pace)
{
    const FVector Delta=Goal-Position;
    const double Distance=Delta.Size();
    if (Distance<.01) return true;
    const float Bearing=Delta.Rotation().Yaw;
    Turn(Dt,Bearing);
    if (FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,Bearing))>12) return false;
    const double Travel=FMath::Min<double>(Distance,Pace*Dt);
    Position+=Delta*(Travel/Distance);
    Speed=Travel/Dt;
    return Travel>=Distance;
}

void FPHGuard::Step(float Dt,const TOptional<FVector>& Cue,bool Distracted)
{
    Speed=0;
    if (Dt<=0) return;
    Age+=Dt;
    if (Distracted)
    {
        if (Task!=EPHGuardTask::Diverted) Enter(EPHGuardTask::Diverted);
        if (Move(Dt,{1260,370,0},128)) Turn(Dt,15);
        return;
    }
    if (Task==EPHGuardTask::Diverted) Enter(EPHGuardTask::Return);
    if (Cue.IsSet())
    {
        const FVector Source(Cue->X,Cue->Y,0);
        const bool NewArea=FVector::DistSquared2D(Source,LastCue)>FMath::Square(95.);
        LastCue=Source;
        if (Task==EPHGuardTask::Patrol || Task==EPHGuardTask::Return ||
            (Task==EPHGuardTask::Search && NewArea))
            Enter(EPHGuardTask::Investigate);
    }

    switch (Task)
    {
    case EPHGuardTask::Patrol:
        if (Pause>0)
        {
            Pause-=Dt;
            Turn(Dt,-90);
        }
        else if (Move(Dt,bOutbound ? FVector(1260,155,0) : Post,104))
        {
            bOutbound=!bOutbound;
            Pause=1.6f;
        }
        break;
    case EPHGuardTask::Investigate:
    {
        // Approach the sound from inside the crossing. Never cut diagonally through seats.
        const FVector Goal(FMath::Clamp(LastCue.X,1260.,1450.),FMath::Clamp(LastCue.Y,112.,370.),0);
        if (Move(Dt,Goal,145) || Age>=3.8f) Enter(EPHGuardTask::Signal);
        break;
    }
    case EPHGuardTask::Signal:
        Turn(Dt,-130);
        if (Age>=.95f) Enter(EPHGuardTask::Search);
        break;
    case EPHGuardTask::Search:
    {
        const float Bearing=LastCue.Equals(Position,1.) ? -90.f : (LastCue-Position).Rotation().Yaw;
        Turn(Dt,Bearing+54.f*FMath::Sin(Age*2.f));
        if (Age>=4.7f) Enter(EPHGuardTask::Return);
        break;
    }
    case EPHGuardTask::Return:
        if (Move(Dt,Post,112)) Enter(EPHGuardTask::Patrol);
        break;
    case EPHGuardTask::Diverted: break;
    }
}

const TCHAR* FPHGuard::Status() const
{
    switch (Task)
    {
    case EPHGuardTask::Investigate: return TEXT("CHECKING");
    case EPHGuardTask::Signal: return TEXT("SIGNALLING");
    case EPHGuardTask::Search: return TEXT("SEARCHING");
    case EPHGuardTask::Return: return TEXT("RETURNING");
    case EPHGuardTask::Diverted: return TEXT("DISTRACTED");
    default: return TEXT("PATROLLING");
    }
}
