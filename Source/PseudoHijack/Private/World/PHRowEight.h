#pragma once

#include "CoreMinimal.h"
#include "Session/PHCheckpoint.h"
#include "Story/PHInvestigation.h"
#include "Story/PHChapterMap.h"
#include "Dialogue/PHTimedChoice.h"
#include "World/PHPerception.h"
#include "World/PHGuard.h"

class APHCharacter;
class UPHNarrativeSubsystem;
class UAudioComponent;

enum class EPHBeat { Intro, Approach, Question, Testimony, Report, Statement, Boarding, Packet, Coat };
enum class EPHMenu { Closed, Save, Load, Replay, Access };
struct FPHSlot
{
    FString Key,Title;
    FPHSavePair Pair;
};
enum class EPHBottle { Ready, Rolling, Caught, Spilled };

struct FPHRowEight
{
    void Begin(APHCharacter* Player,AActor* Rig,UPHNarrativeSubsystem* Session);
    void Tick(float Dt);
    void OpenSlots(EPHMenu Mode);
    static constexpr int AccessCount=4;
    bool Enabled(int Option) const;
    void RetryApproach();
    void ReplaySpeech();
    bool SpeakingLine() const;
    const TCHAR* RetryHint=TEXT("");
    void CloseSlots();
    void ChooseSlot();
    void StepSlot(int Direction);
    FString SaveStatus() const;
    EPHMenu Menu=EPHMenu::Closed;
    bool Confirm=false;
    int Selection=0;
    TArray<FPHSlot> Slots;
    FString Notice;
    void Use();
    void ToggleMap();
    void Answer(int32 Index);
    void ToggleTime();
    void EndConversation();
    void StopOpening();
    bool Asking() const { return Beat==EPHBeat::Testimony && CurrentLine>=0 && CurrentLine<2; }
    float MouthWeight() const;
    bool Active() const { return Pawn!=nullptr; }
    bool Locked() const { return Active() && Beat!=EPHBeat::Approach && Beat!=EPHBeat::Boarding; }
    FPHBoarding Boarding;
    FString BoardingHint() const;
    FString BoardingCaption() const;
    FString Hint() const;
    FString Caption() const;
    const TCHAR* Account(int Index) const;
    const TCHAR* RouteName() const;

    EPHBeat Beat=EPHBeat::Intro;
    EPHPath Route=EPHPath::None;
    FPHStorySnapshot Record;
    FPHInvestigation Review;
    FPHChapterMap Map;
    FString TaraCaption;
    FPHTimedChoice Prompt;
    float Window=0;
    FPHPerception FaizSense;
    FPHGuard Patrol;
#if WITH_DEV_AUTOMATION_TESTS
    const TCHAR* LastRetry=TEXT("None");
    const TCHAR* LastSource=TEXT("None");
#endif
    EPHBottle Bottle=EPHBottle::Ready;
    bool CanCatch() const;
    void CatchBottle();
    float WalkWindow() const;
    int32 Listeners=0;
    void WitnessSprint(FVector Eye,FVector Sighting);
    float ReportDelay=0, ReportFlash=0;
    int32 Reports=0;
    bool GroupClear() const;
    bool bGroup=false,bRear=false;
    int32 Retries=0,Speaker=0;

private:
    enum EFigure { Witness, Crew, Joseph, Faiz, WalkerA, WalkerB };
    void BeginBoarding(AActor* Rig);
    void TickBoarding(float Dt);
    void UseBoarding();
    void SaveBoarding();
    void LeaveBoarding();
    void DropBag(float Height);
    void BuildTray(AActor* Rig);
    void CrashTray(float Age);
    TWeakObjectPtr<USceneComponent> ServiceTray;
    TArray<TWeakObjectPtr<USceneComponent>> BagParts;
    TWeakObjectPtr<USceneComponent> PhoneRig,Traveller,Packet,Pen;
    enum ETempLine { PhoneTurn=8, PenRequest, PenThanks, CabinClaim, CoatPrompt };
    float LineDuration() const;
    bool AskedForPen=false;
    void StartOpening();
    void FinishOpening();
    void MoveOpeningCameras();
    TWeakObjectPtr<class ALevelSequenceActor> Opening;
    TArray<TWeakObjectPtr<class ACameraActor>> Shots;
    TWeakObjectPtr<AActor> PreviousView;
    FRotator PreviousAim=FRotator::ZeroRotator;
    bool bWasHidden=false;
    APHCharacter* Pawn=nullptr;
    UPHNarrativeSubsystem* Story=nullptr;
    TWeakObjectPtr<UAudioComponent> Ring;
    TArray<TWeakObjectPtr<USceneComponent>> Figures;
    float Clock=0,Warning=0;
    bool bBell=false,bRight=false;
    TWeakObjectPtr<USceneComponent> BottleMesh, Water;
    TWeakObjectPtr<USceneComponent> Bags[2];
    float RollTime=0, SpillAge=0;
    void BuildBottle(AActor* Rig);
    void ResetBottle();
    void TickBottle(float Dt);
    void ShowReport();
    void ResetApproach();
    void UpdateGuard(float Dt,bool CanSee);
    void PoseGuard(float Speed);
    void WarnCabin();
    void UpdateGroup(bool Joining);
    bool bWalking[2]={true,true};
    FVector Reporter=FVector::ZeroVector, ReportPoint=FVector::ZeroVector;
    float ReportCooldown=0;
    bool bGuardMoving=false;
    float AlertTime=0;
    TWeakObjectPtr<UAudioComponent> WarningSound;
    void SoundBell();
    void BuildFigures(AActor* Rig);
    TWeakObjectPtr<class USkeletalMeshComponent> Face;
    TWeakObjectPtr<class ACameraActor> Closeup;
    TWeakObjectPtr<UAudioComponent> Voice;
    int32 CurrentLine=INDEX_NONE;
    float LineTime=0, FaceTime=0;
    void SeatWitness(AActor* Rig);
    void StartConversation();
    void PlayLine(int32 Index);
    void TickConversation(float Dt);
    void React();
    bool NearTara() const;
};
