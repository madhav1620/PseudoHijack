#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APHAisleHUD::DrawStandoff(APHCharacter* Player)
{
    const auto& Scene=Player->Drill();
    const auto Support=Scene.Support();
    const auto Phase=Scene.Stage();
    const auto Choice=Scene.Choice();
    const float Scale=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float W=Canvas->SizeX/Scale,H=Canvas->SizeY/Scale,C=W*.5f;
    const FLinearColor Ink(.005f,.013f,.026f,.95f), White(.91f,.96f,1), Gold(1,.63f,.24f),
        Mint(.33f,.93f,.78f), Risk(1,.34f,.26f);
    auto Rect=[&](float X,float Y,float Width,float Height,FLinearColor Colour)
    {
        DrawRect(Colour,X*Scale,Y*Scale,Width*Scale,Height*Scale);
    };
    auto Text=[&](const FString& Line,float X,float Y,float Size,FLinearColor Colour,bool Centre=false)
    {
        float Width,Height;
        if (Centre) { GetTextSize(Line,Width,Height,GEngine->GetMediumFont(),Size); X-=Width*.5f; }
        DrawText(Line,Colour,X*Scale,Y*Scale,GEngine->GetMediumFont(),Size*Scale);
    };
    const bool Loss=Scene.Result()==EPHResult::HostageLost || Scene.Result()==EPHResult::FaizLost;
    if (Loss) Rect(0,0,W,H,FLinearColor::Black);
    Rect(0,0,W,82,Ink);
    Rect(36,20,4,42,Gold);
    Text(TEXT("AAJ 406    /    STANDOFF"),56,16,1.18f,White);
    Text(TEXT("REHEARSAL    /    STORY UNCHANGED"),56,46,.9f,Gold);
    Text(FString::Printf(TEXT("LEELA   %s       MEERA   %s       FAIZ   %s"),
        Support.Leela ? TEXT("READY") : TEXT("BUSY"),Support.Meera ? TEXT("PRESENT") : TEXT("ABSENT"),
        Support.Listened ? TEXT("LISTENING") : TEXT("CLOSED OFF")),W-429,31,1.02f,White,true);

    if (Phase==EPHDrill::Choosing)
    {
        const float Y=H-201;
        Rect(0,Y,W,201,Ink);
        Text(TEXT("IN COVER    /    NO TIME LIMIT"),C-625,Y+13,1.f,Mint);
        Text(Choice==EPHDecision::None ? TEXT("SPACE / A    Change practice setup") :
            TEXT("Choose either approach to review it"),C+198,Y+13,1.f,White);
        for (int I=0; I<2; ++I)
        {
            const auto Action=I ? EPHDecision::Intervene : EPHDecision::Talk;
            const bool Active=Choice==Action;
            const bool Safe=Support.Resolve(Action)==EPHResult::BothAlive;
            const float X=C-625+I*640;
            Rect(X,Y+48,610,84,Active ? FLinearColor(.085f,.16f,.21f) : FLinearColor(.022f,.044f,.066f));
            Rect(X,Y+48,Active ? 6 : 2,84,Active ? Gold : White*.45f);
            Text(I ? TEXT("2 / RT     INTERVENE") : TEXT("1 / D-PAD DOWN     TALK"),X+22,Y+58,1.12f,Active ? Gold : White);
            const TCHAR* Info=I ? (Safe ? TEXT("Leela can take the passenger. Approach Faiz.") :
                TEXT("No support. Faiz will die.")) : Scene.TalkAction();
            Text(Info,X+22,Y+95,1.05f,Safe ? Mint : Risk);
        }
        Text(TEXT("Q / LT    Leave cover"),C-625,Y+153,1.f,White);
        Text(TEXT("F2 / View    Play story"),C+384,Y+153,1.f,White);
        const bool Fatal=Support.Resolve(Choice)!=EPHResult::BothAlive;
        Text(Choice==EPHDecision::None ? TEXT("Select an approach to preview") :
            Fatal ? TEXT("E / X    Confirm fatal outcome") : TEXT("E / X    Confirm approach"),
            C,Y+151,1.15f,Choice==EPHDecision::None ? White : Fatal ? Risk : Gold,true);
        return;
    }
    if (Phase==EPHDrill::Surrender)
    {
        const auto& Cue=Scene.Cues();
        const bool Second=Cue.Second();
        const bool Waiting=Cue.Current()==EPHCue::Waiting;
        const bool Hit=Cue.Current()==EPHCue::Signalled;
        const float X=C-470,Y=H-192;
        Rect(X,Y,940,160,Ink);
        Rect(X,Y,940*(Waiting ? Cue.Left()/FPHReleaseCues::Window : 1.f),5,Hit || Cue.Paused ? Mint : Gold);
        Text(Second ? TEXT("02   /   PASSENGER") : TEXT("01   /   FAIZ"),X+26,Y+19,1.f,Gold);
        if (Waiting)
        {
            Text(Cue.Paused ? TEXT("PAUSED    /    Space or A to resume") :
                FString::Printf(TEXT("%.1f s    /    Space or A to pause"),FMath::Max(.1f,Cue.Left())),X+583,Y+19,1.f,White);
            Text(Second ? TEXT("E / X     Guide the passenger") : TEXT("1 / D-pad down     Signal hands up"),
                C,Y+56,1.52f,White,true);
            Text(TEXT("Optional signal. Both will survive even if you wait."),C,Y+115,1.06f,Mint,true);
        }
        else
        {
            Text(Hit ? (Second ? TEXT("The passenger follows your lead.") : TEXT("Faiz raises his hands.")) :
                (Second ? TEXT("The passenger shields their head and moves.") : TEXT("Faiz hesitates, then gives in.")),
                C,Y+56,1.4f,White,true);
            Text(Hit ? TEXT("SIGNAL RECEIVED") : TEXT("NO SIGNAL    /    CONTINUING"),C,Y+115,1.f,Hit ? Mint : Gold,true);
        }
        return;
    }
    if (Phase==EPHDrill::Cutaway) return;
    if (Loss)
    {
        Text(Scene.Result()==EPHResult::HostageLost ? TEXT("The passenger died.") : TEXT("Faiz died in the struggle."),
            C,H*.43f,1.9f,Risk,true);
        Text(Scene.Result()==EPHResult::HostageLost ? TEXT("Neither Meera nor a pause from Faiz was available.") :
            TEXT("Leela was still occupied. The aisle was not clear."),C,H*.52f,1.13f,White,true);
    }
    Rect(0,H-165,W,165,Ink);
    Text(Loss ? TEXT("REHEARSAL ENDED") : TEXT("FAIZ RESTRAINED    /    BOTH ALIVE"),C,H-144,1.22f,Loss ? White : Mint,true);
    if (!Loss)
    {
        const auto& Cue=Scene.Cues();
        Text(FString::Printf(TEXT("Hands up   /   %s            Passenger   /   %s"),
            Cue.Hands==EPHCue::Signalled ? TEXT("Signalled") : TEXT("No signal"),
            Cue.Passenger==EPHCue::Signalled ? TEXT("Guided") : TEXT("Moved alone")),C,H-100,1.1f,White,true);
    }
    Text(TEXT("R / Menu    Replay"),C-610,H-51,1.08f,White);
    Text(Loss ? TEXT("E / X    Reset drill") : TEXT("E / X    Leave cover and confirm with Leela"),C,H-53,1.1f,Gold,true);
    Text(TEXT("F2 / View    Play story"),C+386,H-51,1.08f,White);
}
