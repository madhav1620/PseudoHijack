#pragma once

#include "CoreMinimal.h"
#include "Story/PHStory.h"

class APHCharacter;
class UPHNarrativeSubsystem;
class UAudioComponent;

enum class EPHBeat { Intro, Approach, Question, Testimony, Report };
enum class EPHPath { None, Low, Group, Rear };

struct FPHRowEight
{
    void Begin(APHCharacter* Player,AActor* Rig,UPHNarrativeSubsystem* Session);
    void Tick(float Dt);
    void Use();
    void Answer(EPHQuestion Choice,bool Timeout=false);
    void ToggleTime();
    bool Active() const { return Pawn!=nullptr; }
    bool Locked() const { return Active() && Beat!=EPHBeat::Approach; }
    FString Hint() const;
    FString Caption() const;
    const TCHAR* Account(int Index) const;
    const TCHAR* RouteName() const;

    EPHBeat Beat=EPHBeat::Intro;
    EPHPath Route=EPHPath::None;
    FPHStorySnapshot Record;
    float Remaining=0,Window=0,Exposure=0;
    bool bUntimed=false,bGroup=false,bRear=false;
    int32 Retries=0,Speaker=0;

private:
    APHCharacter* Pawn=nullptr;
    UPHNarrativeSubsystem* Story=nullptr;
    TWeakObjectPtr<UAudioComponent> Ring;
    TArray<TWeakObjectPtr<USceneComponent>> Figures;
    float Clock=0,Warning=0;
    bool bBell=false,bRight=false;
    void ResetApproach();
    void SoundBell();
    void BuildFigures(AActor* Rig);
    void React();
    bool NearTara() const;
};
