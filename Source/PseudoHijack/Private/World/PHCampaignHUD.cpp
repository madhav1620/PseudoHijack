#include "World/PHCampaign.h"
#include "World/PHCharacter.h"
#include "World/PHAisle.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

void APHAisleHUD::DrawCampaign(APHCharacter* Player)
{
    const auto& M=Player->Campaign;
    const auto& B=M.Current();
    using K=FPHCampaign::Kind;
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float W=Canvas->SizeX/S,H=Canvas->SizeY/S,C=W/2;
    const FLinearColor Ink(.006f,.014f,.03f,.95f),White(.92f,.96f,1),Amber(1,.64f,.24f),
        Mint(.23f,.91f,.82f),Quiet(.61f,.74f,.85f),Blue(.021f,.068f,.112f,.96f),Red(1,.28f,.21f);
    auto Box=[&](float X,float Y,float L,float D,FLinearColor Color){DrawRect(Color,X*S,Y*S,L*S,D*S);};
    auto Label=[&](FString Line,float X,float Y,float Size,FLinearColor Color,float Limit=1300)
    {
        float Width,Height;
        GetTextSize(Line,Width,Height,GEngine->GetMediumFont(),Size);
        Size*=FMath::Min(1.f,Limit/FMath::Max(1.f,Width));
        DrawText(Line,Color,X*S,Y*S,GEngine->GetMediumFont(),Size*S);
    };
    Box(0,0,W,78,Ink);
    Box(34,20,4,37,Amber);
    Label(TEXT("PSEUDO HIJACK"),54,17,1.3f,White);
    Label(TEXT("VAYU AIR   /   417"),54,42,.86f,Mint);
    Label(FString::Printf(TEXT("%02d    /    %s"),B.Chapter,M.Title(B.Chapter)),C-195,26,1.32f,Amber);
    Label(TEXT("TAB    Evidence       F1    Options"),W-310,30,1.02f,Quiet);
    if (M.Paused())
    {
        Box(C-537,142,1074,527,Ink);
        Box(C-537,142,1074,4,Mint);
        Label(M.Journal?TEXT("CASE FILE   /   FLIGHT 417"):TEXT("ACCESSIBILITY"),C-481,181,1.7f,Amber);
        if (M.Journal)
        {
            for(int I=0;I<6;++I)
            {
                const bool Got=M.Story.Has(static_cast<Seat14C::Proof>(I));
                Label(FString::Printf(TEXT("E%d     %s"),I+1,Got?M.Evidence(I):TEXT("Unknown")),C-480,246+I*52,1.2f,Got?White:Quiet,960);
            }
        }
        else
        {
            Label(TEXT("1   /   D-pad down       Pause decisions and simplify timing"),C-480,247,1.27f,White);
            Label(TEXT("2   /   RT                       Larger captions"),C-480,309,1.27f,White);
            Label(TEXT("3   /   Y                          Gentle camera"),C-480,371,1.27f,White);
            for(int I=0;I<3;++I) Label((I==0?M.Untimed:I==1?M.Large:M.Gentle)?TEXT("ON"):TEXT("OFF"),C+384,247+62*I,1.2f,Mint);
            Label(TEXT("WASD / Left stick    Move       Mouse / Right stick    Look       C / B    Crouch"),C-480,465,1.1f,Quiet);
            Label(TEXT("F5 / D-pad left    Save      F9 / D-pad right    Load      D-pad up    Evidence"),C-480,506,1.1f,Quiet);
        }
        Label(TEXT("E  /  X     Return"),C-480,600,1.14f,Mint);
        return;
    }
    if (M.NoticeTime>0)
    {
        Box(C-496,98,992,48,Ink);
        Label(M.Notice,C-469,111,1.16f,Mint,933);
    }
    if (M.Walking() && !M.Distracted())
    {
        const int Dist=FVector::Dist2D(Player->GetActorLocation(),M.Goal);
        const bool Near=Dist<125;
        FVector2D Target;
        if (!Near && GetOwningPlayerController()->ProjectWorldLocationToScreen(M.Goal,Target))
        {
            float X=FMath::Clamp(float(Target.X/S),48.f,W-48.f);
            float Y=FMath::Clamp(float(Target.Y/S),157.f,H-185.f);
            Box(X-5,Y-5,10,10,Amber);
            Box(X-2,Y-2,4,4,Ink);
        }
        Box(C-490,H-144,980,115,Ink);
        Label(B.Body,C-459,H-125,1.45f,White,810);
        Label(FString::Printf(TEXT("%.1f m"),Dist/100.f),C+356,H-125,1.29f,Amber);
        Label(Near?TEXT("E  /  X     Interact"):B.Chapter==4?TEXT("C / B   Crouch      Move along the left aisle"):
            TEXT("WASD / Left stick    Move       Mouse / Right stick    Look       Follow the amber marker"),C-459,H-75,1.07f,Mint);
        return;
    }
    const int Rows=M.ChoiceCount();
    const float Font=M.Large?1.65f:1.34f;
    TArray<FString> Words,Lines;
    M.Caption().ParseIntoArrayWS(Words);
    FString Line;
    for(const auto& Word : Words)
    {
        FString Next=Line.IsEmpty()?Word:Line+TEXT(" ")+Word;
        float Width,Height;
        GetTextSize(Next,Width,Height,GEngine->GetMediumFont(),Font);
        if (Width>1080 && !Line.IsEmpty()) { Lines.Add(Line); Line=Word; } else Line=Next;
    }
    Lines.Add(Line);
    const float Top=H-156-Lines.Num()*36-Rows*51;
    Box(C-580,Top,1160,H-Top-30,Ink);
    Box(C-580,Top,5,H-Top-30,Amber);
    float Y=Top+22;
    for(auto& L : Lines) { Label(L,C-542,Y,Font,White,1080); Y+=36; }
    Y+=6;
    const TCHAR* Keys[]={TEXT("1  /  Down"),TEXT("2  /  RT"),TEXT("3  /  Y"),TEXT("4  /  LB")};
    for(int I=0;I<Rows;++I)
    {
        Box(C-545,Y,1090,46,Blue);
        Label(Keys[I],C-528,Y+11,1.12f,Mint);
        Label(B.Options[I],C-372,Y+9,M.Large?1.47f:1.23f,White,900);
        Y+=51;
    }
    if (B.Type==K::Timing)
    {
        Box(C-540,H-105,1080,10,Blue);
        Box(C-540+702,H-105,324,10,Mint);
        Box(C-540+1080*M.Pulse,H-112,6,24,White);
        Label(M.Untimed?TEXT("E / X    Continue"):TEXT("E / X    Press inside the green band"),C-540,H-78,1.08f,Mint);
    }
    else if (B.Type==K::Choice && !M.Untimed && M.Remaining>0)
    {
        Box(C-540,H-99,1080,4,Blue);
        Box(C-540,H-99,1080*M.Remaining/7,4,M.Remaining<2?Red:Amber);
        Label(FString::Printf(TEXT("%.1f s     /     Silence is a choice       Space / A    Pause timer"),M.Remaining),C-540,H-79,1.08f,Quiet);
    }
    else Label(B.Type==K::End?TEXT("R / Menu    New story"):Rows?TEXT("Select an answer"):TEXT("E / X    Continue"),C-540,H-83,1.12f,Mint);
}
