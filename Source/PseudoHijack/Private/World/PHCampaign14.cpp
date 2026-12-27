#include "World/PHCampaign.h"
#include "World/PHCharacter.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "InputKeyEventArgs.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraTypes.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Misc/App.h"

bool FPHCampaign::Selected()
{
#if WITH_DEV_AUTOMATION_TESTS
    for (const TCHAR* Flag : {TEXT("PHLegacy"),TEXT("PHRowReview"),TEXT("PHSaveTest"),TEXT("PHStatementTest"),
        TEXT("PHInkTest"),TEXT("PHOpeningTest"),TEXT("PHMovementTest"),TEXT("PHCameraTest"),TEXT("PHRehearsal"),
        TEXT("PHInteractionTest"),TEXT("PHInventoryTest"),TEXT("PHDisguiseTest"),TEXT("PHInterventionTest"),
        TEXT("PHCueTest"),TEXT("PHRowTest"),TEXT("PHWalkthrough"),TEXT("PHBoardingRead"),TEXT("PHTestReload")})
        if (FParse::Param(FCommandLine::Get(),Flag)) return false;
#endif
    return true;
}

namespace
{
    using A14=Seat14C::Answer;
    constexpr A14 Responses[][3]={
        {A14::Report,A14::Observe,A14::Confront},
        {A14::Ask,A14::Smile,A14::Demand},
        {A14::AnswerAnvi,A14::BreatheSuccess},
        {A14::Draw,A14::StayDown,A14::DistractSuccess},
        {A14::Talk,A14::Subdue,A14::Threaten},
        {A14::Deny,A14::Blame,A14::Investigate},
        {A14::Stay,A14::Accept},
        {A14::AssistMirza,A14::SendNaina},
        {A14::Shield,A14::Fire,A14::RetrieveDrive},
        {A14::ShowPage,A14::Fight},
        {A14::Broadcast,A14::Shoot,A14::Deal}
    };
    // Temporary silence defaults. Never decide the final act on the player's behalf.
    constexpr int Fallback[]={2,2,2,2,1,3,1,2,1,1};
    bool InputTest14()
    {
#if WITH_DEV_AUTOMATION_TESTS
        return FApp::IsUnattended() && (FParse::Param(FCommandLine::Get(),TEXT("PH14Input")) ||
            FParse::Param(FCommandLine::Get(),TEXT("PH14Menu")));
#else
        return false;
#endif
    }
    FString Slot14() { return FPaths::ProjectSavedDir()/(InputTest14()?TEXT("Seat14C-QA.txt"):TEXT("Seat14C-v1.txt")); }
}

double FPHCampaign::Lane(int Ch)
{
    return Ch==0 || Ch==1 || Ch==5 || Ch==7 || Ch==8 ? 3000.+Ch*1600. : -18.;
}

bool FPHCampaign::Allowed(const FString& C) const
{
    using enum Seat14C::Ending;
    if (C.IsEmpty()) return true;
    const auto& H=Story.History;
    if (C==TEXT("p1")) return Focus==1;
    if (C==TEXT("p2")) return Focus==2;
    if (C==TEXT("p3")) return Focus==3;
    if (C==TEXT("report")) return H[0]==A14::Report;
    if (C==TEXT("observe")) return Story.KnowsSeats;
    if (C==TEXT("confront")) return Story.LostSpare;
    if (C==TEXT("ask")) return H[1]==A14::Ask;
    if (C==TEXT("demand")) return H[1]==A14::Demand;
    if (C==TEXT("napkin")) return Story.Napkin;
    if (C==TEXT("answer")) return H[2]==A14::AnswerAnvi;
    if (C==TEXT("breathe")) return H[2]==A14::BreatheSuccess;
    if (C==TEXT("draw")) return H[3]==A14::Draw;
    if (C==TEXT("down")) return H[3]==A14::StayDown;
    if (C==TEXT("distract")) return H[3]==A14::DistractSuccess;
    if (C==TEXT("key")) return Story.TrolleyKey;
    if (C==TEXT("rib")) return Story.RibInjury;
    if (C==TEXT("locked")) return !Story.TrolleyKey;
    if (C==TEXT("talk")) return Story.ChotuHelps;
    if (C==TEXT("radio")) return Story.Radio;
    if (C==TEXT("threat")) return H[4]==A14::Threaten;
    if (C==TEXT("intercept")) return Story.Radio || Story.ChotuHelps;
    if (C==TEXT("call")) return Story.Has(Seat14C::Proof::Call);
    if (C==TEXT("stay")) return H[6]==A14::Stay;
    if (C==TEXT("accept")) return H[6]==A14::Accept;
    if (C==TEXT("assist")) return H[7]==A14::AssistMirza;
    if (C==TEXT("door")) return H[7]==A14::SendNaina;
    if (C==TEXT("shield")) return H[8]==A14::Shield;
    if (C==TEXT("duck")) return H[8]==A14::Fire && Story.SaraAlive;
    if (C==TEXT("dead")) return !Story.SaraAlive;
    if (C==TEXT("letter")) return Story.Has(Seat14C::Proof::Letter);
    if (C==TEXT("help")) return Story.ThapaHelps;
    if (C==TEXT("fight")) return !Story.ThapaHelps;
    if (C==TEXT("window")) return Story.Result==WindowSeat;
    if (C==TEXT("shot")) return H[10]==A14::Shoot;
    if (C==TEXT("deal")) return H[10]==A14::Deal;
    if (C==TEXT("weak")) return Story.Result==SmallLosses && H[10]==A14::Broadcast;
    if (C==TEXT("loss")) return Story.Result==SmallLosses;
    if (C==TEXT("last")) return Story.Result==LastTransmission;
    checkNoEntry();
    return false;
}

void FPHCampaign::Begin(APHCharacter* Player,AActor* Rig)
{
    Pawn=Player;
    BuildScript();
    BuildSets(Rig);
    StageBegin(Rig);
#if WITH_DEV_AUTOMATION_TESTS
    FParse::Value(FCommandLine::Get(),TEXT("PH14Test="),Test);
#endif
    Active=true;
    if (!Test && FFileHelper::LoadFileToString(Furthest,*ProgressFile()))
    {
        if (!Furthest.RemoveFromStart(TEXT("14C.1|")) || Furthest.Len()>=Script.Num() || !(Reached=ReachIn(Furthest))) Furthest.Reset();
    }
    Enter(-1);
    const bool MenuTest=InputTest14() && FParse::Param(FCommandLine::Get(),TEXT("PH14Menu"));
    if (MenuTest || !FApp::IsUnattended()) OpenMenu();
    else Started=true;
#if WITH_DEV_AUTOMATION_TESTS
    if (MenuTest) RunMenuTest();
    else if (InputTest14())
    {
        auto* PC=CastChecked<APlayerController>(Pawn->GetController());
        FTimerHandle Handle;
        Pawn->GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Pawn,
            [this,PC,I=0,Down=true]() mutable
        {
            const FKey Steps[]={EKeys::E,EKeys::F5,EKeys::Gamepad_FaceButton_Left,EKeys::F9,
                EKeys::F1,EKeys::One,EKeys::Four,EKeys::F1,EKeys::Tab,EKeys::Tab};
            auto Finish=[](bool Ok)
            {
                UE_LOG(LogTemp,Display,TEXT("PH14 input %s"),Ok?TEXT("PASS"):TEXT("FAIL"));
                FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
            };
            if (I==10) { Finish(Index==1 && Untimed && Muted && !Paused() && Notice.Contains(TEXT("restored"))); return; }
            if (Down && ((I==1 && Index!=1) || (I==3 && Index!=2) || (I==4 && Index!=1) ||
                ((I==5 || I==6) && !Assist) || (I==9 && !Journal))) { Finish(false); return; }
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Steps[I],
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
            if (!Down) ++I;
            Down=!Down;
        }),.12f,true,.8f);
    }
#endif
    UE_LOG(LogTemp,Display,TEXT("PH14 ready beats=%d"),Script.Num());
}

void FPHCampaign::Enter(int PreviousChapter)
{
    Remaining=Seat14C::ChoiceSeconds;
    Pulse=Age=0;
    Retry=false;
    const int Ch=Current().Chapter;
    if (PreviousChapter!=Ch)
    {
        Pawn->UnCrouch();
        const double X[]={1140,1220,2270,1820,1430,1210,680,1250,1200};
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        Pawn->SetActorLocationAndRotation(FVector(X[Ch],Lane(Ch),94),FRotator(0,180,0));
        Pawn->GetController()->SetControlRotation(FRotator(-12,180,0));
        UE_LOG(LogTemp,Display,TEXT("PH14 chapter=%d"),Ch);
        if (Ch>Reached)
        {
            // Chapter select replays this record, so unlocks survive without a manual save.
            Reached=Ch;
            Furthest=Record;
            if (!Test && (!FApp::IsUnattended() || InputTest14()))
                FFileHelper::SaveStringToFile(TEXT("14C.1|")+Furthest,*ProgressFile());
        }
    }
    if (Sara.IsValid()) Sara->SetVisibility(Ch==2,true);
    Echo=Walking() && Story.Grip<=1 && !Story.HallucinationsSuppressed && Ch<8;
    if (Walking()) Goal=FVector(Current().Value,Lane(Ch),100);
    StageEnter(PreviousChapter!=Ch);
}

void FPHCampaign::Flash(const FString& Message)
{
    Notice=Message;
    NoticeTime=3.5f;
}

int FPHCampaign::ChoiceCount() const { return Current().Options.Num(); }

FString FPHCampaign::Caption() const
{
    if (Echo) return TEXT("ANVI     Papa, why didn't you come?");
    if (Current().Type==Kind::End)
    {
        const TCHAR* Name=Story.Result==Seat14C::Ending::WindowSeat ? TEXT("WINDOW SEAT") :
            Story.Result==Seat14C::Ending::SmallLosses ? TEXT("SMALL LOSSES") : TEXT("LAST TRANSMISSION");
        return FString::Printf(TEXT("%s     /     Sara %s     /     Passengers lost: %d     /     Evidence: %d of 6"),
            Name,Story.SaraAlive?TEXT("survived"):TEXT("died"),Story.PassengerDeaths,Story.Count());
    }
    return Current().Body;
}

bool FPHCampaign::Apply(int Option)
{
    const auto& B=Current();
    if (Option<0 || Option>FMath::Max(ChoiceCount(),B.Type==Kind::Timing ? 2 : 1)) return false;
    if (Option==0 && (B.Type!=Kind::Choice || B.Value>=10)) return false;
    if (B.Type==Kind::Choice)
    {
        if (B.Value!=static_cast<int>(Story.Next)) return false;
        if (!Option)
        {
            SilenceMask|=1<<B.Value;
            Option=Fallback[B.Value];
        }
        if (!Story.Choose(Responses[B.Value][Option-1])) return false;
    }
    else if (B.Type==Kind::Timing && Option==2)
    {
        if (B.Value==1) { Story.History[2]=A14::BreatheFailure; --Story.Grip; }
        else if (B.Value==2)
        {
            Story.History[3]=A14::DistractFailure;
            Story.TrolleyKey=false;
            Story.RibInjury=true;
        }
        else return false;
    }
    else if (B.Type==Kind::Puzzle)
    {
        if (!B.Value) Focus=Option;
        else if (B.Chapter==5 && Option==4) {} // leave case
        else if (Option!=B.Value) return false;
        else if (B.Chapter==5 && !Story.Collect(Seat14C::Proof::Drive)) return false;
    }
    else if (B.Type==Kind::Find && Option==1)
    {
        if (!Story.Collect(static_cast<Seat14C::Proof>(B.Value))) return false;
    }
    else if (B.Type==Kind::End) return false;
    do { ++Index; } while (!Allowed(Current().Condition));
    return true;
}

void FPHCampaign::Input(int Option)
{
    const auto& B=Current();
    const int Before=Story.Count();
    if (!Apply(Option)) { Sfx(TEXT("Miss")); Flash(TEXT("Try again. Check each clue.")); return; }
    Record.AppendChar(TCHAR('0'+Option));
    Enter(B.Chapter);
    NoticeTime=0;
    if (Before!=Story.Count()) Sfx(TEXT("Evidence"));
    else if (B.Type==Kind::Timing) Sfx(Option==2 ? TEXT("Miss") : B.Value==1 ? TEXT("Good") : TEXT("Impact"));
    else Sfx(B.Type==Kind::Line ? TEXT("UiNext") : TEXT("UiSelect"));
    if (!Option) Flash(TEXT("You stayed silent."));
    else if (Before!=Story.Count()) Flash(Evidence(B.Type==Kind::Find ? B.Value : B.Chapter==5 ? 3 : 4));
    else if (B.Type==Kind::Timing && Option==2) Flash(TEXT("Missed the moment."));
    else if (B.Type==Kind::Puzzle && B.Value && Option==B.Value) Flash(B.Options[Option-1]);
}

void FPHCampaign::Save()
{
    const bool Ok=!Test && (!FApp::IsUnattended() || InputTest14()) && FFileHelper::SaveStringToFile(TEXT("14C.1|")+Record,*Slot14());
    Flash(Ok?TEXT("Checkpoint saved."):TEXT("Unable to save checkpoint."));
}

bool FPHCampaign::HasCheckpoint() { return IFileManager::Get().FileExists(*Slot14()); }

FString FPHCampaign::ProgressFile()
{
    return FPaths::ProjectSavedDir()/(InputTest14()?TEXT("Seat14C-Progress-QA.txt"):TEXT("Seat14C-Progress.txt"));
}

bool FPHCampaign::Restore()
{
    FString Data;
    if (!FFileHelper::LoadFileToString(Data,*Slot14()) || !Data.RemoveFromStart(TEXT("14C.1|")) || Data.Len()>=Script.Num())
    { Flash(TEXT("No compatible Seat 14C checkpoint.")); return false; }
    if (!Load(Data)) { Flash(TEXT("Checkpoint unreadable.")); return false; }
    Flash(TEXT("Checkpoint restored."));
    return true;
}

bool FPHCampaign::Load(const FString& Data,int StopAt)
{
    // Replays recorded answers. StopAt ends the replay at the first beat of that chapter.
    FPHCampaign Copy=*this;
    Copy.Index=Copy.Focus=Copy.SilenceMask=0;
    Copy.Story={};
    int Anchor=0;
    FString Used;
    for (TCHAR Code : Data)
    {
        const int Ch=Copy.Current().Chapter;
        if (Ch==StopAt) break;
        if (Copy.Walking()) Anchor=Copy.Current().Value;
        if (!Copy.Apply(Code-'0')) return false;
        Used.AppendChar(Code);
        if (Copy.Current().Chapter!=Ch) Anchor=0;
    }
    if (StopAt>=0 && Copy.Current().Chapter!=StopAt) return false;
    Story=Copy.Story;
    Index=Copy.Index;
    Focus=Copy.Focus;
    SilenceMask=Copy.SilenceMask;
    Record=Used;
    Enter(-1);
    if (Anchor) Pawn->SetActorLocation(FVector(Anchor,Lane(Current().Chapter),94));
    return true;
}

void FPHCampaign::Tick(float Dt)
{
    StageTick(Dt);
    if (Test) { Automate(Dt); return; }
    auto* PC=CastChecked<APlayerController>(Pawn->GetController());
    auto Key=[PC](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Action=Key(EKeys::E)||Key(EKeys::Gamepad_FaceButton_Left);
    const int N=Key(EKeys::One)||Key(EKeys::Gamepad_DPad_Down) ? 1 :
        Key(EKeys::Two)||Key(EKeys::Gamepad_RightTrigger) ? 2 :
        Key(EKeys::Three)||Key(EKeys::Gamepad_FaceButton_Top) ? 3 :
        Key(EKeys::Four)||Key(EKeys::Gamepad_LeftShoulder) ? 4 : 0;
    NoticeTime-=Dt;
    if (Key(EKeys::F1)||Key(EKeys::Gamepad_RightThumbstick)) { Assist=!Assist; Journal=false; return; }
    if (!Assist && !Journal && Screen!=EScreen::Play) { TickScreen(); return; }
    if (Screen==EScreen::Play && (Key(EKeys::Tab)||Key(EKeys::Gamepad_DPad_Up))) { Journal=!Journal; Assist=false; return; }
    if (Paused())
    {
        if (Action || Key(EKeys::Q) || Key(EKeys::Escape) || Key(EKeys::Gamepad_LeftTrigger)) Assist=Journal=false;
        else if (Assist && N==1) Untimed=!Untimed;
        else if (Assist && N==2) Large=!Large;
        else if (Assist && N==3) Gentle=!Gentle;
        else if (Assist && N==4) Muted=!Muted;
        return;
    }
    if (Key(EKeys::Escape)||Key(EKeys::Gamepad_Special_Left)) { OpenMenu(); return; }
    if (Key(EKeys::M)||Key(EKeys::Gamepad_LeftThumbstick)) { Show(EScreen::Map); return; }
    if (Echo) { if (Action) Echo=false; return; }
    if (Key(EKeys::F5)||Key(EKeys::Gamepad_DPad_Left)) { Save(); return; }
    if (Key(EKeys::F9)||Key(EKeys::Gamepad_DPad_Right)) { Restore(); return; }
    Age+=Dt;
    const auto& B=Current();
    if (B.Type==Kind::End)
    {
        if (Key(EKeys::R)||Key(EKeys::Gamepad_Special_Right))
        {
            NewStory();
        }
        return;
    }
    if (Walking())
    {
        if (B.Chapter==4 && Pawn->GetActorLocation().X<1170 && !Pawn->IsCrouched())
        {
            Pawn->SetActorLocation(FVector(1430,-18,94));
            Flash(TEXT("Spotted. C / B to crouch before crossing."));
            return;
        }
        if (Action && FVector::Dist2D(Pawn->GetActorLocation(),Goal)<125) Input(1);
        return;
    }
    if (B.Type==Kind::Timing)
    {
        Pulse=FMath::Fmod(Age/(B.Value==1 ? 6.25f : 2.25f),1.f);
        if (Action)
        {
            if (Untimed || (Pulse>=.65f && Pulse<=.95f)) Input(1);
            else if (B.Value<3) Input(2);
            else Flash(TEXT("Wait for the green band, then try again."));
        }
        return;
    }
    if (B.Type==Kind::Choice && (Key(EKeys::SpaceBar)||Key(EKeys::Gamepad_FaceButton_Bottom))) Untimed=!Untimed;
    if (B.Type==Kind::Choice && !Untimed && !Retry)
    {
        Remaining-=Dt;
        if (Remaining<=0)
        {
            if (B.Value==10) { Retry=true; Flash(TEXT("Sen waits. Choose when ready.")); }
            else Input(0);
            return;
        }
    }
    if (N && N<=ChoiceCount()) Input(N);
    else if (!ChoiceCount() && Action) Input(1);
}

void FPHCampaign::Automate(float Dt)
{
#if WITH_DEV_AUTOMATION_TESTS
    // -PH14Watch=2 holds every beat for two seconds, so a run can be recorded and reviewed.
    static const float Watch=[]{ float V=0; FParse::Value(FCommandLine::Get(),TEXT("PH14Watch="),V); return V; }();
    TestAge+=Dt;
    if (Watch>0 && TestAge==Dt)
    {
        FApp::SetUnfocusedVolumeMultiplier(1);
        UAudioMixerBlueprintLibrary::StartRecordingOutput(Pawn,600);
        UE_LOG(LogTemp,Display,TEXT("PH14 recording"));
    }
    if (TestAge>100+Watch*200) { UE_LOG(LogTemp,Error,TEXT("PH14 stalled at %d"),Index); FPlatformMisc::RequestExitWithStatus(false,1); return; }
    Age+=Dt;
    NoticeTime-=Dt;
    if (Watch>0)
    {
        if (Age==Dt) UE_LOG(LogTemp,Display,TEXT("PH14 beat=%d ch=%d echo=%d %s"),Index,Current().Chapter,int(Echo),*Caption().Left(60));
        if (Current().Type==Kind::Timing) Pulse=FMath::Fmod(Age/(Current().Value==1 ? 6.25f : 2.25f),1.f);
        if (Current().Type==Kind::Choice) Remaining=Seat14C::ChoiceSeconds-Age;
        const float Hold=Current().Type==Kind::End ? 6 : Current().Type==Kind::Timing ? (Current().Value==1 ? 5.f : 1.8f) :
            Watch*(Current().Type==Kind::Line && !Echo ? 1.f : 1.5f);
        if (Age<Hold) return;
    }
    if (Age<.12f) return;
    if (Echo) { Echo=false; return; }
    if (!Watch && Test==1 && Age<.18f && (Index==0 || (Current().Type==Kind::Choice && Current().Value==1) || Current().Type==Kind::End))
    {
        Age=.18f;
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Seat14-%d.png"),Index),true,false);
        return;
    }
    const auto& B=Current();
    if (Walking())
    {
        if (B.Chapter==4) Pawn->Crouch();
        const FVector Delta=Goal-Pawn->GetActorLocation();
        if (Delta.Size2D()>75) { Pawn->AddMovementInput(Delta.GetSafeNormal2D()); return; }
    }
    if (B.Type==Kind::End)
    {
        const bool Ok=static_cast<int>(Story.Result)==Test && (Test!=1 || Story.Count()==6);
        if (Watch>0) UAudioMixerBlueprintLibrary::StopRecordingOutput(Pawn,EAudioRecordingExportType::WavFile,TEXT("play"),FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()));
        UE_LOG(LogTemp,Display,TEXT("PH14 %s end=%d evidence=%d"),Ok?TEXT("PASS"):TEXT("FAIL"),int(Story.Result),Story.Count());
        FPlatformMisc::RequestExitWithStatus(false,Ok?0:1);
        return;
    }
    if (B.Type==Kind::Choice)
    {
        constexpr int Route[3][11]={{2,1,2,3,1,1,2,1,1,1,1},{1,3,1,1,3,2,1,2,3,2,2},{3,2,2,2,2,3,2,2,2,1,1}};
        Input(Route[FMath::Clamp(Test,1,3)-1][B.Value]);
    }
    else if (B.Type==Kind::Find && Test==2) Input(2);
    else if (B.Type==Kind::Puzzle) Input(FMath::Max(B.Value,1));
    else Input(1);
#endif
}

void FPHCampaign::Frame(FMinimalViewInfo& View) const
{
    if (Walking() || Current().Type==Kind::End) return;
    auto Shot=[&](FVector Eye,FVector Target,float Fov)
    {
        View.Location=Eye;
        View.Rotation=(Target-Eye).Rotation();
        View.FOV=Fov;
    };
    const double Y=Lane(Current().Chapter);
    switch (ShotId())
    {
    case 1: Shot({645,Y+130,153},{448,Y-56,89},66); break;                 // Anvi at the table
    case 2: Shot({1794,-3,152},{1685,30,144},58); break;                   // Sara with the cup
    case 3: Shot({716,Y-49,152},{539,Y,133},52); break;                    // Sen
    case 4: Shot({610,3075,196},{466,3000,87},33); break;                  // the drawing
    case 5: Shot({1786,-30,158},{1640,-250,118},64); break;                // the empty seat
    case 6: Shot({1800,-66,162},{1590,14,122},62); break;                  // the trolley
    case 7: Shot({1410,-62,158},{1225,-14,140},56); break;                 // Bhairav and Naina
    case 8: Shot({712,-34,164},{560,4,140},52); break;                    // Chotu
    case 9: Shot({506,Y-34,150},{318,Y+50,124},52); break;                 // Meera
    case 10: Shot({-78,-46,162},{-300,-8,132},62); break;                  // Bhairav aims
    default: break;
    }
}
