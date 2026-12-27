#include "World/PHCampaign.h"
#include "World/PHCharacter.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "TimerManager.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"

// Main menu, chapter select and floor plan. Story rules stay in PHCampaign14.cpp.
FBox2f FPHCampaign::MenuBox(int I)
{
    const FVector2f At(140,474+I*86);
    return FBox2f(At,At+FVector2f(320,64));
}

FBox2f FPHCampaign::ChapterBox(int I)
{
    const FVector2f At(230-(I/3)*62+(I%3)*540,268+(I/3)*222);
    return FBox2f(At,At+FVector2f(494,182));
}

int FPHCampaign::ReachIn(const FString& Data) const
{
    FPHCampaign Copy=*this;
    Copy.Index=Copy.Focus=Copy.SilenceMask=0;
    Copy.Story={};
    for (TCHAR Code : Data)
        if (Copy.Current().Type==Kind::End || !Copy.Apply(Code-'0')) return 0;
    return Copy.Current().Chapter;
}

void FPHCampaign::Show(EScreen To)
{
    Screen=To;
    Sure=false;
    LastMouse=FVector2f(-1,-1);
    Cursor=To==EScreen::Chapters ? FMath::Min(Current().Chapter,Reached) : To==EScreen::Menu && !CanContinue ? 1 : 0;
    // A menu needs the pointer. Play needs the camera to own the mouse.
    auto* PC=CastChecked<APlayerController>(Pawn->GetController());
    const bool Pointer=To==EScreen::Menu || To==EScreen::Chapters;
    if (PC->bShowMouseCursor==Pointer) return;
    PC->SetShowMouseCursor(Pointer);
    if (Pointer)
    {
        FInputModeGameAndUI Mode;
        Mode.SetHideCursorDuringCapture(false);
        PC->SetInputMode(Mode);
    }
    else PC->SetInputMode(FInputModeGameOnly());
}

void FPHCampaign::OpenMenu()
{
    CanContinue=Started || HasCheckpoint() || !Furthest.IsEmpty();
    Show(EScreen::Menu);
}

void FPHCampaign::NewStory()
{
    Story={};
    Index=Focus=SilenceMask=0;
    Record.Reset();
    Started=true;
    Enter(-1);
    NoticeTime=0;
    Show(EScreen::Play);
}

void FPHCampaign::PlayChapter(int Chapter)
{
    if (Chapter<0 || Chapter>Reached) return;
    // The current run wins, so replaying a chapter keeps the choices the player just made.
    const FString Source=Started && Chapter<=Current().Chapter ? Record : Furthest;
    if (!Load(Source,Chapter)) { Flash(TEXT("This chapter could not be loaded.")); return; }
    Started=true;
    NoticeTime=0;
    Show(EScreen::Play);
}

bool FPHCampaign::Point(FVector2f At)
{
    const bool Grid=Screen==EScreen::Chapters;
    for (int I=0; I<(Grid ? 9 : MenuItems); ++I)
        if ((Grid ? ChapterBox(I) : MenuBox(I)).IsInside(At))
        {
            if (Cursor!=I) { Cursor=I; Sure=false; }
            return true;
        }
    return false;
}

void FPHCampaign::Confirm()
{
    if (Screen==EScreen::Chapters) { PlayChapter(Cursor); return; }
    if (Cursor!=1) Sure=false;
    switch (Cursor)
    {
    case 0:
        if (Started) Show(EScreen::Play);
        else if (HasCheckpoint() ? Restore() : !Furthest.IsEmpty() && Load(Furthest)) { Started=true; Show(EScreen::Play); }
        break;
    case 1:
        if (Started && Index>0 && !Sure) Sure=true; // one wrong press must not lose the run
        else NewStory();
        break;
    case 2: Show(EScreen::Chapters); break;
    case 3: Assist=true; break;
    case 4: UKismetSystemLibrary::QuitGame(Pawn,CastChecked<APlayerController>(Pawn->GetController()),EQuitPreference::Quit,false); break;
    default: break;
    }
}

void FPHCampaign::TickScreen()
{
    auto* PC=CastChecked<APlayerController>(Pawn->GetController());
    auto Any=[PC](std::initializer_list<FKey> Keys) { for (const FKey& K : Keys) if (PC->WasInputKeyJustPressed(K)) return true; return false; };
    const bool Back=Any({EKeys::Q,EKeys::Escape,EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_Special_Left});
    if (Screen==EScreen::Map)
    {
        if (Back || Any({EKeys::M,EKeys::Gamepad_LeftThumbstick,EKeys::E,EKeys::Gamepad_FaceButton_Left})) Show(EScreen::Play);
        return;
    }
    if (Back)
    {
        if (Screen==EScreen::Chapters) { OpenMenu(); Cursor=2; }
        else if (Started) Show(EScreen::Play);
        return;
    }
    const int X=int(Any({EKeys::D,EKeys::Right,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_LeftStick_Right}))-int(Any({EKeys::A,EKeys::Left,EKeys::Gamepad_DPad_Left,EKeys::Gamepad_LeftStick_Left}));
    const int Y=int(Any({EKeys::S,EKeys::Down,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_LeftStick_Down}))-int(Any({EKeys::W,EKeys::Up,EKeys::Gamepad_DPad_Up,EKeys::Gamepad_LeftStick_Up}));
    if (Screen==EScreen::Chapters)
    {
        if (X) Cursor=FMath::Clamp(Cursor+X,0,8);
        if (Y && Cursor+Y*3>=0 && Cursor+Y*3<9) Cursor+=Y*3;
    }
    else if (Y)
    {
        Sure=false;
        const int First=CanContinue ? 0 : 1, Count=MenuItems-First;
        Cursor=First+(FMath::Max(Cursor,First)-First+Y+Count)%Count;
    }
    float MX,MY;
    bool Over=false;
    // Automated runs ignore the desktop pointer; the test calls Point directly.
    if (!FApp::IsUnattended() && PC->GetMousePosition(MX,MY))
    {
        int SX,SY;
        PC->GetViewportSize(SX,SY);
        const float S=FMath::Max(.01f,FMath::Min(SX/1920.f,SY/1080.f));
        const FVector2f At(MX,MY);
        const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
        // A resting pointer must not fight the keyboard.
        if (Click || (LastMouse.X>=0 && At!=LastMouse)) Over=Point(At/S);
        LastMouse=At;
        if (Over && Click) { Confirm(); return; }
    }
    if (Any({EKeys::E,EKeys::Enter,EKeys::Gamepad_FaceButton_Left,EKeys::Gamepad_FaceButton_Bottom})) Confirm();
}

#if WITH_DEV_AUTOMATION_TESTS
void FPHCampaign::RunMenuTest()
{
    // Fresh user folder. Drives the real key handling, then checks the state each key should leave.
    struct FStep { FKey Key; TFunction<bool()> Check; const TCHAR* Shot; };
    using enum EScreen;
    auto Steps=MakeShared<TArray<FStep>>();
    auto Add=[&](FKey K,TFunction<bool()> C,const TCHAR* Shot=nullptr) { Steps->Add({K,MoveTemp(C),Shot}); };
    Add(EKeys::E,[this]{ return Screen==Play && Started && Index==0; });
    Add(EKeys::Escape,[this]{ return Screen==Menu && Cursor==0; },TEXT("Menu"));
    Add(EKeys::S,[this]{ return Cursor==1; });
    Add(EKeys::S,[this]{ return Cursor==2; });
    Add(EKeys::E,[this]{ return Screen==Chapters && Cursor==0; });
    Add(EKeys::D,[this]{ return Cursor==1; });
    Add(EKeys::E,[this]{ return Screen==Chapters && Current().Chapter==0; }); // locked
    Add(EKeys::Q,[this]{ return Screen==Menu && Cursor==2; });
    Add(EKeys::Gamepad_DPad_Down,[this]{ return Cursor==3; });
    Add(EKeys::Gamepad_FaceButton_Left,[this]{ return Assist; });
    Add(EKeys::Two,[this]{ return Large; });
    Add(EKeys::Escape,[this]{ return !Assist && Screen==Menu; });
    Add(EKeys::Escape,[this]
    {
        const bool Ok=Screen==Play;
        while (Current().Chapter<4) Input(Current().Type==Kind::Puzzle ? FMath::Max(Current().Value,1) : 1);
        return Ok && Reached==4;
    });
    Add(EKeys::M,[this]{ return Screen==Map && Paused(); },TEXT("Map"));
    Add(EKeys::M,[this]{ return Screen==Play; });
    Add(EKeys::Tab,[this]{ return Journal; });
    Add(EKeys::Escape,[this]{ return !Journal && Screen==Play; });
    Add(EKeys::Gamepad_Special_Left,[this]{ return Screen==Menu; });
    Add(EKeys::S,[this]{ return Cursor==1; });
    Add(EKeys::E,[this]{ return Screen==Menu && Sure && Current().Chapter==4; },TEXT("Restart"));
    Add(EKeys::S,[this]{ return Cursor==2 && !Sure; });
    Add(EKeys::E,[this]{ return Screen==Chapters && Cursor==4; });
    Add(EKeys::W,[this]{ return Cursor==1; },TEXT("Chapters"));
    Add(EKeys::E,[this]{ return Screen==Play && Current().Chapter==1 && Reached==4 && Record.Len()>0; });
    Add(EKeys::Escape,[this]
    {
        // Pointer hit areas use the same boxes the HUD draws.
        const bool A=Point(MenuBox(4).GetCenter()) && Cursor==4, B=!Point({1700,60}) && Cursor==4;
        Cursor=2;
        return A && B;
    });
    Add(EKeys::Enter,[this]{ return Screen==Chapters && Point(ChapterBox(3).GetCenter()) && Cursor==3; });
    Add(EKeys::E,[this]
    {
        FString Saved;
        return Screen==Play && Current().Chapter==3 && FFileHelper::LoadFileToString(Saved,*ProgressFile()) && ReachIn(Saved.RightChop(6))==4;
    });
    // Longest layouts, with Larger captions still on. Idle keys let chapter titles and notices clear.
    auto Capture=[&](int Chapter,Kind Type,const TCHAR* Shot)
    {
        Add(EKeys::Zero,[this,Chapter,Type]
        {
            while (Current().Type!=Kind::End && !(Current().Chapter==Chapter && Current().Type==Type && ChoiceCount()>2 && (Type!=Kind::Puzzle || Current().Body.Len()>150)))
                Input(Current().Type==Kind::Puzzle ? FMath::Max(Current().Value,1) : 1);
            return Large && Current().Chapter==Chapter;
        });
        for (int I=0; I<8; ++I) Add(EKeys::Zero,[]{ return true; });
        Add(EKeys::Zero,[]{ return true; },Shot);
    };
    Capture(4,Kind::Puzzle,TEXT("LargePuzzle"));
    Capture(5,Kind::Choice,TEXT("LargeChoice"));
    Capture(5,Kind::Puzzle,TEXT("LargeFour"));
    FTimerHandle Handle;
    Pawn->GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Pawn,[this,Steps,I=0,Phase=0]() mutable
    {
        auto* PC=CastChecked<APlayerController>(Pawn->GetController());
        auto Finish=[](bool Ok) { UE_LOG(LogTemp,Display,TEXT("PH14 menu %s"),Ok?TEXT("PASS"):TEXT("FAIL")); FPlatformMisc::RequestExitWithStatus(false,Ok?0:1); };
        if (I==Steps->Num()) { Finish(true); return; }
        const FStep& S=(*Steps)[I];
        if (I==0 && Phase==0 && !(Screen==Menu && Cursor==1 && !CanContinue))
        {
            UE_LOG(LogTemp,Display,TEXT("PH14 menu start screen=%d cursor=%d continue=%d mouse=%s"),int(Screen),Cursor,int(CanContinue),*LastMouse.ToString());
            Finish(false);
            return;
        }
        if (Phase<2) PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),S.Key,Phase?IE_Released:IE_Pressed,Phase?0.f:1.f,false,FPlatformTime::Cycles64()));
        else if (Phase==2)
        {
            if (!S.Check()) { UE_LOG(LogTemp,Display,TEXT("PH14 menu step %d key %s"),I,*S.Key.ToString()); Finish(false); return; }
            if (S.Shot) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("%s.png"),S.Shot),true,false);
        }
        if (++Phase==4) { Phase=0; ++I; }
    }),.15f,true,3.f);
}
#endif
