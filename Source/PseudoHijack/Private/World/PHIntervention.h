#pragma once

#include "CoreMinimal.h"

class UPHInteractable;
class UStaticMeshComponent;

// Drill-only support values. The future campaign supplies B, D and E from its story record.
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
enum class EPHDrill { Waiting, Ready, Restraining, Handoff, Safe, Choosing, Surrender, Cutaway, Debrief };

struct FPHIntervention
{
    void Build(AActor* Rig);
    static bool AtShield(FVector P);
    bool InScene() const;
    void BeginScene();
    void CycleSupport();
    void Preview(EPHDecision Selection);
    void Confirm();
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
