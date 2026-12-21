#include "World/PHGuard.h"

void FPHGuard::Enter(EPHGuardTask Next)
{
    Task=Next;
    Age=0;
    if (Task==EPHGuardTask::Signal) ++Signals;
    if (Task==EPHGuardTask::Patrol)
    {
        Pause=1.6f;
        Watch=EPHWatch::Post;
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

float FPHGuard::Opening() const
{
    if (Task!=EPHGuardTask::Patrol || (Watch!=EPHWatch::Right && Watch!=EPHWatch::Spill)) return 0;
    return FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw,90.f))<15.f ? Pause : 0.f;
}

void FPHGuard::CheckSpill()
{
    if (Opening()<=0) return;
    Watch=EPHWatch::Spill;
    Pause=5.f;
}

void FPHGuard::FollowSchedule(float Dt)
{
    // Only count usable watch time once the turn is complete. Interruptions
    // return via Post instead of resuming a stale opening in the middle of a scan.
    switch (Watch)
    {
    case EPHWatch::Post:
    case EPHWatch::Left:
        Turn(Dt,-90);
        if (FMath::Abs(Yaw+90)<1 && (Pause-=Dt)<=0)
            Watch=Watch==EPHWatch::Post ? EPHWatch::ToLeft : EPHWatch::ToRight;
        break;
    case EPHWatch::ToLeft:
        if (Move(Dt,{1260,155,0},104)) { Watch=EPHWatch::Left; Pause=1.6f; }
        break;
    case EPHWatch::ToRight:
        if (Move(Dt,Post,104)) { Watch=EPHWatch::Right; Pause=5.4f; }
        break;
    case EPHWatch::Right:
    case EPHWatch::Spill:
        Turn(Dt,90);
        Pause=FMath::Max(0.f,Pause-Dt);
        if (Pause==0) { Watch=EPHWatch::Post; Pause=1.6f; }
        break;
    }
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
        FollowSchedule(Dt);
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
    default:
        switch (Watch)
        {
        case EPHWatch::Right: return TEXT("RIGHT AISLE");
        case EPHWatch::Spill: return TEXT("WET FLOOR");
        case EPHWatch::Left: return TEXT("LEFT AISLE");
        case EPHWatch::ToRight: return TEXT("TURNING AWAY");
        case EPHWatch::ToLeft: return TEXT("CROSSING");
        default: return TEXT("ON WATCH");
        }
    }
}
