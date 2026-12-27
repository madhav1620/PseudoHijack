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
    bool Active=false, Assist=false, Journal=false, Large=false, Untimed=false, Gentle=false;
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
    bool Started=false;
    FString Furthest;
    FVector2f LastMouse=FVector2f(-1,-1);
    void Save();
    void Automate(float Dt);
};
