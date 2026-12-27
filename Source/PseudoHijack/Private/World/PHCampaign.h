#pragma once
#include "CoreMinimal.h"
#include "Story/PHSeat14C.h"

class APHCharacter;
struct FPHCampaign
{
    enum class EScreen { Play, Menu, Chapters, Map };
    enum class Kind { Line, Walk, Choice, Puzzle, Find, Timing, End };
    struct Beat
    {
        int Chapter;
        Kind Type;
        FString Body;
        TArray<FString> Options;
        int Value;
        FString Condition;
    };
    static bool Selected();
    void Begin(APHCharacter* Player,AActor* Rig);
    void Tick(float Dt);
    void Frame(struct FMinimalViewInfo& View) const;
    const Beat& Current() const { return Script[Index]; }
    bool Walking() const { return Active && Current().Type==Kind::Walk; }
    bool Paused() const { return Assist || Journal || Screen!=EScreen::Play; }
    bool Distracted() const { return Echo; }
    bool Active=false, Assist=false, Journal=false, Large=false, Untimed=false, Gentle=false, Muted=false;
    float Remaining=0, Pulse=0, NoticeTime=0;
    FString Notice;
    FVector Goal=FVector::ZeroVector;
    Seat14C::Run Story;
    int Index=0;
    EScreen Screen=EScreen::Play;
    int Cursor=0, Reached=0;
    bool CanContinue=false, Sure=false;
    static constexpr int MenuItems=5;
    // 1920x1080 design pixels, shared by the HUD and the mouse.
    static FBox2f MenuBox(int I);
    static FBox2f ChapterBox(int I);
    static const TCHAR* Title(int Chapter);
    FString Caption() const;
    int ChoiceCount() const;
    static const TCHAR* Evidence(int N);
private:
    APHCharacter* Pawn=nullptr;
    TArray<Beat> Script;
    TWeakObjectPtr<class USkeletalMeshComponent> Sara;
    bool Echo=false;
    FString Record;
    int Focus=0;
    int SilenceMask=0;
    float TestAge=0;
    bool Retry=false;
    int Test=0;
    float Age=0;
    void BuildScript();
    void BuildSets(AActor* Rig);
    void Enter(int PreviousChapter);
    bool Allowed(const FString& Condition) const;
    bool Apply(int Option);
    void Input(int Option);
    void Flash(const FString& Message);
    bool Restore();
    bool Load(const FString& Data,int StopAt=-1);
    static bool HasCheckpoint();
    static FString ProgressFile();
    int ReachIn(const FString& Data) const;
    void Show(EScreen To);
    void OpenMenu();
    void NewStory();
    void PlayChapter(int Chapter);
    bool Point(FVector2f At);
    void Confirm();
    void TickScreen();
    void RunMenuTest();
    // Presentation, in PHCampaignStage.cpp
    struct FMood { float Light=1; FLinearColor Tint=FLinearColor::White; float Colour=1; float Edge=.4f; };
    struct FLamp { TWeakObjectPtr<class UPointLightComponent> Light; float Level; FLinearColor Colour; bool Cabin; };
    struct FCue { TWeakObjectPtr<class USkeletalMeshComponent> Body; int From=0, To=0; };
    struct FTrack { TWeakObjectPtr<class UAudioComponent> Audio; FString Name; float Level=0; };
    static double Lane(int Chapter);
    static FVector MaskOffset();
    static float Exposure();
    int Beatline(const TCHAR* Start) const;
    int ShotId() const;
    FMood Mooded() const;
    void StageBegin(AActor* Rig);
    void StageEnter(bool NewChapter);
    void StageTick(float Dt);
    void Sfx(const TCHAR* Name,float Volume=1);
    void Drive(FTrack& Track,const TCHAR* Name,float Level,float Dt);
    TWeakObjectPtr<AActor> Stage;
    TWeakObjectPtr<class USpotLightComponent> Follow;
    TWeakObjectPtr<class UPointLightComponent> Fill;
    TWeakObjectPtr<class UPostProcessComponent> Grade;
    TWeakObjectPtr<class USkeletalMeshComponent> Anvi;
    TArray<FLamp> Lamps;
    TArray<FCue> Cues;
    FTrack Bed, Score;
    FMood Mood;
    int Shown=-1, LastPanel=0, LastSwitches=0, LastCursor=0, LastSecond=0, Step=0;
    float Beating=0, Walked=0;
    bool Heard=false;
    bool Started=false;
    FString Furthest;
    FVector2f LastMouse=FVector2f(-1,-1);
    void Save();
    void Automate(float Dt);
};
