#pragma once

#include "CoreMinimal.h"
#include "Story/PHSupport.h"

class UPHInteractable;
class UStaticMeshComponent;

enum class EPHDrill { Waiting, Ready, Restraining, Handoff, Safe, Choosing, Surrender, Cutaway, Debrief };
enum class EPHCue { Waiting, Signalled, Missed };

// Performance cues run only after the standoff outcome is locked.
struct FPHReleaseCues
{
    static constexpr float Window=3.f, Beat=4.2f;
    EPHCue Hands=EPHCue::Waiting, Passenger=EPHCue::Waiting;
    float Time=0;
    bool Paused=false;
    bool Second() const { return Time>=Beat; }
    float Left() const { return FMath::Max(0.f,Window-(Second() ? Time-Beat : Time)); }
    EPHCue Current() const { return Second() ? Passenger : Hands; }
    void Signal(bool GuidePassenger)
    {
        if (Second()!=GuidePassenger || Current()!=EPHCue::Waiting) return;
        (GuidePassenger ? Passenger : Hands)=EPHCue::Signalled;
        Paused=false;
    }
    void Advance(float Seconds)
    {
        if (Paused) return;
        Time+=Seconds;
        if (Time>=Window && Hands==EPHCue::Waiting) Hands=EPHCue::Missed;
        if (Time>=Beat+Window && Passenger==EPHCue::Waiting) Passenger=EPHCue::Missed;
    }
};

struct FPHIntervention
{
    void Build(AActor* Rig);
    static bool AtShield(FVector P);
    bool InScene() const;
    void BeginScene();
    void CycleSupport();
    void Preview(EPHDecision Selection);
    void Confirm();
    const FPHReleaseCues& Cues() const { return Release; }
    EPHDecision Choice() const { return Selected; }
    EPHResult Result() const { return Outcome; }
    FPHSupport Support() const;
    bool WeaponVisible() const;
    const TCHAR* TalkAction() const;
    void Reset();
    bool Use(UPHInteractable* Target, FString& Notice);
    void Update(float Seconds, FVector Player);
    static constexpr float Duration=2.4f;
    float Progress() const { return FMath::Clamp(Elapsed/Duration,0.f,1.f); }
    FVector BracePoint() const;
    EPHDrill Stage() const { return Phase; }
    const TCHAR* Objective() const;
    bool Restrained() const { return Phase==EPHDrill::Handoff || Phase==EPHDrill::Safe || (Phase==EPHDrill::Debrief && Outcome==EPHResult::BothAlive); }

private:
    FPHReleaseCues Release;
    void Refresh();
    void Pose(double Alpha);
    EPHDrill Phase = EPHDrill::Waiting;
    float Elapsed = 0;
    int32 Scenario=0;
    EPHDecision Selected=EPHDecision::None;
    EPHResult Outcome=EPHResult::Pending;
    TWeakObjectPtr<UStaticMeshComponent> Slide, Grip;
    TWeakObjectPtr<UPHInteractable> Lead, Threat;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
};
