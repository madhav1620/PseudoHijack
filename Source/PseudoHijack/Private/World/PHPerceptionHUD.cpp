#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

namespace
{
    const TCHAR* TraceName(EPHTrace Trace)
    {
        switch (Trace)
        {
        case EPHTrace::Range: return TEXT("Out of range");
        case EPHTrace::Behind: return TEXT("Outside cone");
        case EPHTrace::Blocked: return TEXT("Blocked");
        case EPHTrace::Clear: return TEXT("Clear");
        case EPHTrace::Gated: return TEXT("Route rule");
        default: return TEXT("No step");
        }
    }
}

void APHAisleHUD::DrawPerception(APHCharacter* Player)
{
    const auto& M=Player->Mission;
    const bool Story=M.Active();
    const auto& Sense=Story ? M.FaizSense : Player->TravellerSense;
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float X=Canvas->SizeX/S-366,Y=225;
    const FLinearColor Ink(.005f,.014f,.026f,.96f), Paper(.88f,.95f,1), Gold(1,.65f,.23f),
        Mint(.31f,.94f,.78f), Coral(1,.34f,.24f), Grid(.1f,.24f,.3f);
    auto Label=[&](FString Line,float A,float B,FLinearColor Color)
    {
        DrawText(Line,Color,(X+A)*S,(Y+B)*S,GEngine->GetMediumFont(),.96f*S);
    };
    auto Rect=[&](float A,float B,float W,float H,FLinearColor Color)
    {
        DrawRect(Color,(X+A)*S,(Y+B)*S,W*S,H*S);
    };
    Rect(0,0,330,338,Ink);
    Rect(0,0,4,34,Mint);
    Label(Story ? TEXT("F3   /   FAIZ") : TEXT("F3   /   TRAVELLER 4D"),15,8,Mint);
    Label(FString::Printf(TEXT("%.0f%% suspicion"),100*Sense.Suspicion),178,8,Paper);
    Rect(15,36,300,3,Grid);
    Rect(15,36,300*Sense.Suspicion,3,Coral);

    // Top down, nose at the top. The arc is the nominal cone, not a visibility guarantee.
    const FVector2D Centre(84,120);
    auto Dot=[&](FVector2D P,float R,FLinearColor Color){ Rect(P.X-R,P.Y-R,R*2,R*2,Color); };
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor Color)
    {
        DrawLine((X+A.X)*S,(Y+A.Y)*S,(X+B.X)*S,(Y+B.Y)*S,Color,1.5f*S);
    };
    auto Map=[&](FVector Offset)
    {
        return Centre+FVector2D(Offset.Y,-Offset.X).GetClampedToMaxSize(FPHPerception::SightRange)*(65./FPHPerception::SightRange);
    };
    const double Half=FMath::Acos(FPHPerception::ConeCos);
    const double Heading=FMath::Atan2(Sense.Facing.Y,Sense.Facing.X);
    FVector2D Last=Centre;
    for (int I=0; I<=24; ++I)
    {
        const double A=Heading-Half+2*Half*I/24.;
        const FVector2D Tip=Centre+FVector2D(FMath::Sin(A),-FMath::Cos(A))*65.;
        Line(Last,Tip,Grid);
        Last=Tip;
    }
    Line(Last,Centre,Grid);
    const FVector Delta=Player->GetActorLocation()-Sense.Sensor;
    const FVector2D P=Map(Delta);
    Line(Centre,P,Sense.bSawTarget ? Coral : Paper);
    Dot(Centre,4,Mint);
    Dot(P,4,Paper);
    if (Story && (M.Patrol.Task==EPHGuardTask::Investigate || M.Patrol.Task==EPHGuardTask::Search ||
        M.Patrol.Task==EPHGuardTask::Signal)) Dot(Map(M.Patrol.LastCue-Sense.Sensor),3,Gold);
    const TCHAR* Sight=TraceName(Sense.SightPath);
    if (Sense.SightPath==EPHTrace::Gated)
    {
        if (M.Window>0) Sight=TEXT("Diversion");
        else if (M.bGroup) Sight=TEXT("Group cover");
        else if (Player->IsCrouched()) Sight=TEXT("Low profile");
    }
    Label(FString::Printf(TEXT("Sight   %s"),Sight),155,58,Sense.bSawTarget ? Coral : Paper);
    Label(FString::Printf(TEXT("Step   %s"),TraceName(Sense.StepPath)),155,87,Sense.StepPath==EPHTrace::Clear ? Gold : Paper);
    Label(FString::Printf(TEXT("Range   %.1f m"),Delta.Size2D()/100.),155,116,Paper);
    Label(FString::Printf(TEXT("Memory   %.1f s"),Sense.Recognition),155,145,Paper);
    Dot({20,201},3,Mint); Label(TEXT("Observer"),30,191,Paper);
    Dot({126,201},3,Paper); Label(TEXT("You"),136,191,Paper);
    Dot({204,201},3,Gold); Label(TEXT("Last cue"),214,191,Paper);
    Rect(15,220,300,1,Grid);
    Label(Sense.Label(),15,232,Gold);
    if (Story)
    {
        Label(FString::Printf(TEXT("Cue   %s     Reports   %d"),M.LastSource,M.Reports),15,265,Paper);
        Label(FString::Printf(TEXT("Last retry   %s"),M.LastRetry),15,298,Paper);
    }
    else
    {
        const auto& Outfit=Player->Clothes();
        Label(Outfit.Escorted() ? TEXT("Water escort") : Outfit.bTee ? TEXT("Plain tee") : TEXT("Charcoal shirt"),15,265,Paper);
        Label(Outfit.bSawChange ? TEXT("4D witnessed the change") : TEXT("4D did not see a change"),15,298,Paper);
    }
}
#endif
