#include "World/PHIntervention.h"
#include "Components/StaticMeshComponent.h"

bool FPHIntervention::AtShield(FVector P)
{
    return P.X>=2250 && P.X<2408 && FMath::Abs(P.Y-450)<=64;
}

bool FPHIntervention::InScene() const
{
    return Phase==EPHDrill::Choosing || Phase==EPHDrill::Surrender ||
        Phase==EPHDrill::Cutaway || Phase==EPHDrill::Debrief;
}

bool FPHIntervention::WeaponVisible() const
{
    return Slide.IsValid() && Slide->IsVisible();
}

FPHSupport FPHIntervention::Support() const
{
    // All eight combinations of B, D and E. No campaign fact is read or written.
    constexpr FPHSupport Set[]={
        {true,false,true},{false,true,false},{true,true,true},{false,false,false},
        {true,false,false},{false,false,true},{true,true,false},{false,true,true}
    };
    return Set[Scenario];
}

void FPHIntervention::BeginScene()
{
    if (Phase!=EPHDrill::Waiting) return;
    Phase=EPHDrill::Choosing;
    Scenario=0;
    Refresh();
}

void FPHIntervention::CycleSupport()
{
    if (Phase==EPHDrill::Surrender && Release.Current()==EPHCue::Waiting)
        Release.Paused=!Release.Paused;
    if (Phase!=EPHDrill::Choosing || Selected!=EPHDecision::None) return;
    Scenario=(Scenario+1)%8;
}

void FPHIntervention::Preview(EPHDecision Selection)
{
    if (Phase==EPHDrill::Surrender && Selection==EPHDecision::Talk) Release.Signal(false);
    if (Phase==EPHDrill::Choosing) Selected=Selection;
}

const TCHAR* FPHIntervention::TalkAction() const
{
    const auto S=Support();
    if (S.Listened && S.Meera) return TEXT("Separate the two demands");
    if (S.Listened) return TEXT("Let Faiz finish his account");
    if (S.Meera) return TEXT("Give Meera the floor");
    return TEXT("No opening. The passenger will die.");
}

void FPHIntervention::Confirm()
{
    if (Phase==EPHDrill::Surrender)
    {
        Release.Signal(true);
        return;
    }
    if (Phase==EPHDrill::Debrief)
    {
        if (Outcome!=EPHResult::BothAlive) { Reset(); return; }
        Phase=EPHDrill::Handoff;
        Refresh();
        return;
    }
    if (Phase!=EPHDrill::Choosing || Selected==EPHDecision::None) return;
    Outcome=Support().Resolve(Selected);
    Elapsed=0;
    if (Outcome!=EPHResult::BothAlive) Phase=EPHDrill::Cutaway;
    else if (Selected==EPHDecision::Talk) Phase=EPHDrill::Surrender;
    else Phase=EPHDrill::Ready;
    Refresh();
}
