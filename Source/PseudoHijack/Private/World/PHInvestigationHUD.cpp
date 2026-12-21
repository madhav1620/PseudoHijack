#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APHAisleHUD::DrawInvestigation(APHCharacter* Player)
{
    const auto& M=Player->Mission;
    const auto& S=M.Record;
    const auto& Board=M.Review;
    if (!S.Evidence.IsValidIndex(Board.Cursor)) return;
    const auto& Current=S.Evidence[Board.Cursor];
    const bool Comparing=S.Evidence.IsValidIndex(Board.Pinned);
    const float Scale=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float X=(Canvas->SizeX-1230*Scale)*.5f,Y=(Canvas->SizeY-704*Scale)*.5f;
    const FLinearColor Ink(.006f,.013f,.024f,.985f),Paper(.91f,.95f,1),Gold(1,.62f,.22f),
        Mint(.29f,.9f,.75f),Dim(.49f,.61f,.72f),Slate(.022f,.046f,.075f);
    auto Panel=[&](float L,float T,float Width,float Height,FLinearColor Colour)
    {
        DrawRect(Colour,X+L*Scale,Y+T*Scale,Width*Scale,Height*Scale);
    };
    auto Text=[&](const FString& Line,float L,float T,float Size,FLinearColor Colour,float MaxWidth=1100.f)
    {
        float Width,Height;
        GetTextSize(Line,Width,Height,GEngine->GetMediumFont(),Size);
        if (Width>MaxWidth) Size*=MaxWidth/Width;
        DrawText(Line,Colour,X+L*Scale,Y+T*Scale,GEngine->GetMediumFont(),Size*Scale);
    };
    DrawRect(FLinearColor(.002f,.005f,.012f,.84f),0,0,Canvas->SizeX,Canvas->SizeY);
    Panel(0,0,1230,704,Ink);
    Panel(0,0,1230,4,Gold);
    Text(TEXT("AAJ 406     /     FIELD NOTES"),34,25,1.04f,Gold);
    Text(TEXT("Evidence review"),32,55,1.89f,Paper);
    Text(FString::Printf(TEXT("%02d  SOURCES"),S.Evidence.Num()),1040,49,1.08f,Dim);
    Panel(34,115,1160,1,Slate);
    for (int32 I=0; I<S.Evidence.Num(); ++I)
    {
        const auto& E=S.Evidence[I];
        const float Top=130+I*69;
        const bool Focus=I==Board.Cursor,Pin=I==Board.Pinned;
        Panel(34,Top,313,63,Focus ? FLinearColor(.045f,.109f,.142f) : Slate);
        if (Focus || Pin) Panel(34,Top,5,63,Pin ? Gold : Mint);
        Text(FString::Printf(TEXT("%02d"),I+1),51,Top+18,1.05f,Pin ? Gold : Dim);
        Text(Board.Source(E),92,Top+5,1.19f,Paper,180);
        Text(Board.Channel(E),92,Top+34,.91f,Focus ? Mint : Dim);
        if (Pin) Text(TEXT("PIN"),295,Top+18,1.f,Gold);
    }
    Text(TEXT("RECONSTRUCTION"),391,133,1.02f,Gold);
    Text(Board.Source(Current),389,166,1.68f,Paper);
    const FString Origin=Current.Prompt==TEXT("Arjun.Yellow") ? TEXT("Shared prompt  /  Arjun supplied the colour") :
        Current.Id==TEXT("HallAudio") ? TEXT("Joseph's packet  /  Original and public clip aligned") :
        Current.Id==TEXT("CabinVideo") ? TEXT("Meera's phone  /  Recovered footage") :
        Current.Id==TEXT("CuffPhoto") ? TEXT("Photographer  /  Retained image") :
        Current.Id==TEXT("BagBell") ? TEXT("Row 08  /  Sound cue") :
        S.bTimedOut ? TEXT("Arjun stayed silent  /  No suggested colour") :
        TEXT("Open question  /  No suggested colour");
    Text(Origin,390,215,1.1f,Mint,790);
    const auto Steps=Board.Reconstruct(Current);
    for (int32 I=0; I<Steps.Num(); ++I)
    {
        const float Top=264+I*40;
        if (I+1<Steps.Num()) Panel(401,Top+14,2,40,Slate);
        Panel(398,Top+9,8,8,I+1==Steps.Num() ? Gold : Dim);
        Text(Steps[I],427,Top,1.16f,Paper,754);
    }
    Panel(384,515,809,95,Slate);
    if (Comparing)
    {
        Text(FString::Printf(TEXT("INFERRED     /     %s   +   %s"),Board.Source(S.Evidence[Board.Pinned]),
            Board.Source(Current)),403,528,1.01f,Gold,768);
        Text(Board.Compare(S,Board.Pinned,Board.Cursor),403,567,1.12f,Paper,768);
    }
    else
    {
        Text(TEXT("COMPARE SOURCES"),403,528,1.01f,Gold);
        Text(TEXT("Pin a clue, then select another to see what they establish together."),403,567,1.08f,Paper,768);
    }
    Panel(34,632,1160,1,Slate);
    Text(TEXT("1 / D-pad down    Previous       2 / RT    Next"),34,655,1.08f,Paper);
    Text(Comparing ? TEXT("E / X    Unpin") : TEXT("E / X    Pin clue"),602,655,1.12f,Mint);
    Text(TEXT("Q / LT    Field notes"),976,655,1.08f,Paper);
}
