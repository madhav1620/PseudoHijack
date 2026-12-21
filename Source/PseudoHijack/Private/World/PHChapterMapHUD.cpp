#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APHAisleHUD::DrawChapterMap(APHCharacter* Player)
{
    const auto& Map=Player->Mission.Map;
    const float Scale=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float X=(Canvas->SizeX-1300*Scale)*.5f,Y=(Canvas->SizeY-726*Scale)*.5f;
    const FLinearColor Ink(.006f,.013f,.024f,.985f),Paper(.91f,.95f,1),Gold(1,.62f,.22f),
        Mint(.29f,.9f,.75f),Dim(.40f,.54f,.66f),Slate(.021f,.042f,.066f),Line(.09f,.16f,.21f);
    const FLinearColor Path=Map.Run ? Gold : Mint;
    auto Panel=[&](float L,float T,float W,float H,FLinearColor Colour)
    {
        DrawRect(Colour,X+L*Scale,Y+T*Scale,W*Scale,H*Scale);
    };
    auto Text=[&](const FString& Label,float L,float T,float Size,FLinearColor Colour,float Limit,bool Centre=false)
    {
        float W,H;
        GetTextSize(Label,W,H,GEngine->GetMediumFont(),Size);
        if (W>Limit) { Size*=Limit/W; W=Limit; }
        DrawText(Label,Colour,X+(L-(Centre ? W*.5f : 0.f))*Scale,Y+T*Scale,GEngine->GetMediumFont(),Size*Scale);
    };
    DrawRect(FLinearColor(.001f,.005f,.009f,.87f),0,0,Canvas->SizeX,Canvas->SizeY);
    Panel(0,0,1300,726,Ink);
    Panel(0,0,1300,4,Path);
    Text(FString::Printf(TEXT("AAJ 406     /     CHAPTER %02d"),Map.Chapter),36,25,1.09f,Gold,450);
    Text(Map.Title,34,57,1.98f,Paper,730);
    Text(Map.Run ? FString::Printf(TEXT("PREVIOUS RUN   %02d"),Map.Run) : TEXT("CURRENT RUN"),1044,26,1.1f,Path,230);
    for (int32 I=1; I<=4; ++I)
    {
        const float Left=1044+(I-1)*57;
        const bool Selected=I==Map.Chapter;
        Panel(Left,63,48,37,Selected ? Path : Slate);
        Text(I<=Map.Reached ? FString::Printf(TEXT("%02d"),I) : TEXT("--"),Left+24,70,1.f,
            Selected ? Ink : I<=Map.Reached ? Paper : Dim,40,true);
    }
    Panel(36,123,1228,1,Line);
    const float Pitch=410.f/Map.Steps.Num();
    float LastX=0,LastBottom=0;
    for (int32 I=0; I<Map.Steps.Num(); ++I)
    {
        const auto& Step=Map.Steps[I];
        const float Top=135+(I+.5f)*Pitch-25;
        const float Spacing=FMath::Min(305.f,1042.f/Step.Count);
        const float Width=Spacing-16;
        const float First=738-(Step.Count-1)*Spacing*.5f;
        const float Active=First+Step.Slot*Spacing;
        const float Junction=Top-(Pitch-50)*.5f;
        Text(Step.Stage,36,Top+13,1.05f,Dim,160);
        if (I)
        {
            Panel(LastX-1,LastBottom,2,Junction-LastBottom+1,Path);
            const float Left=FMath::Min(LastX,First);
            Panel(Left-1,Junction,FMath::Max(LastX,First+(Step.Count-1)*Spacing)-Left+2,2,Line);
            Panel(FMath::Min(Active,LastX)-1,Junction,FMath::Abs(Active-LastX)+2,2,Path);
        }
        for (int32 J=0; J<Step.Count; ++J)
        {
            const bool Visited=J==Step.Slot;
            const float Mid=First+Spacing*J;
            const float L=Mid-Width*.5f;
            if (I) Panel(Mid-1,Junction,2,Top-Junction,Visited ? Path : Line);
            Panel(L,Top,Width,50,Visited ? Path : Slate);
            if (Visited)
            {
                Text(Step.Visited,Mid,Top+12,1.16f,Ink,Width-14,true);
            }
            else
            {
                Panel(Mid-49,Top+23,12,10,Dim);
                Panel(Mid-47,Top+17,8,7,Dim);
                Panel(Mid-45,Top+19,4,4,Slate);
                Text(TEXT("Locked"),Mid+11,Top+13,1.04f,Dim,Width-40,true);
            }
        }
        LastX=Active;
        LastBottom=Top+50;
    }
    Panel(36,558,1228,84,Slate);
    Panel(36,558,4,84,Path);
    Text(TEXT("RECAP"),58,570,.95f,Path,185);
    Text(Map.Summary,58,601,1.18f,Paper,1180);
    Text(Map.Reached>1 ? TEXT("1 / D-pad down    Previous     2 / RT    Next") :
        TEXT("Unvisited branches stay locked."),36,670,1.07f,Paper,480);
    Text(Map.RunCount==1 ? TEXT("First run this session") :
        Map.Run==Map.RunCount-1 ? TEXT("E / X    Current run") : TEXT("E / X    Previous run"),
        665,670,1.1f,Path,345,true);
    Text(TEXT("Q / LT    Field notes"),1054,670,1.07f,Paper,211);
}
