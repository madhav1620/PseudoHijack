#pragma once

#include "CoreMinimal.h"

class UPHInteractable;
class UStaticMeshComponent;

// An isolated rehearsal of the supported R4 finish. Never commits B or F.
enum class EPHDrill { Waiting, Ready, Restraining, Handoff, Safe };

struct FPHIntervention
{
    void Build(AActor* Rig);
    void Reset();
    bool Use(UPHInteractable* Target, FString& Notice);
    void Update(float Seconds, FVector Player);
    EPHDrill Stage() const { return Phase; }
    const TCHAR* Objective() const;
    bool Restrained() const { return Phase==EPHDrill::Handoff || Phase==EPHDrill::Safe; }

private:
    void Refresh();
    void Pose(double Progress);
    EPHDrill Phase = EPHDrill::Waiting;
    float Elapsed = 0;
    TWeakObjectPtr<UPHInteractable> Lead, Threat;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
};
