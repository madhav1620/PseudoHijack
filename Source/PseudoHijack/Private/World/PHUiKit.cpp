#include "World/PHUiKit.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "TextureResource.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
    struct FSlice { float W,H,L,T,R,B; };
    const TMap<FString,FSlice>& Slices()
    {
        static const TMap<FString,FSlice> Table={
        {TEXT("T_HUD_Choice_Focus"),{620,112,74,0,40,0}},
        {TEXT("T_HUD_Choice_Idle"),{620,112,40,0,40,0}},
        {TEXT("T_HUD_NoticePlate"),{1024,64,210,0,210,0}},
        {TEXT("T_HUD_PromptPlate"),{512,72,24,0,200,0}},
        {TEXT("T_HUD_SubtitlePlate"),{1024,96,170,0,170,0}},
        {TEXT("T_HUD_SuspicionBar_Fill"),{304,10,2,2,2,2}},
        {TEXT("T_HUD_SuspicionBar_Track"),{304,10,2,2,2,2}},
        {TEXT("T_HUD_Timer_Fill"),{1024,8,2,0,2,0}},
        {TEXT("T_HUD_Timer_Track"),{1024,8,2,0,2,0}},
        {TEXT("T_HUD_Timing_Band"),{324,40,4,0,4,0}},
        {TEXT("T_UI_FocusBrackets"),{400,144,28,28,28,28}},
        {TEXT("T_UI_FocusBrackets_Light"),{400,144,28,28,28,28}},
        {TEXT("T_UI_Panel_Dark"),{256,256,8,8,8,8}},
        {TEXT("T_UI_Panel_Light"),{256,256,8,8,8,8}},
        {TEXT("T_UI_Slider_Fill"),{512,16,4,0,4,0}},
        {TEXT("T_UI_Slider_Track"),{512,16,4,0,4,0}},
        {TEXT("T_UI_Tile_Dark"),{368,112,60,24,60,24}},
        {TEXT("T_UI_Tile_Focus"),{368,112,60,24,60,24}},
        {TEXT("T_UI_Tile_Idle"),{368,112,60,24,60,24}},
        {TEXT("T_UI_Tile_Locked"),{368,112,60,24,60,24}},
        {TEXT("T_UI_Tile_Soft"),{368,112,60,24,60,24}},
        {TEXT("T_UI_TitleRule_Dark"),{768,12,16,0,16,0}},
        {TEXT("T_UI_TitleRule_Light"),{768,12,16,0,16,0}},
        };
        return Table;
    }

    FSlateFontInfo Font(PHUi::EFont Face,float Pixels)
    {
        static const TCHAR* Names[]={TEXT("Montserrat-Light"),TEXT("Montserrat-Regular"),TEXT("Montserrat-Medium"),
            TEXT("Montserrat-SemiBold"),TEXT("Archivo-Medium"),TEXT("Archivo-SemiBold"),TEXT("Archivo-Bold"),TEXT("Kalam-Regular")};
        static TStrongObjectPtr<UFont> Fonts[UE_ARRAY_COUNT(Names)];
        const int32 I=static_cast<int32>(Face);
        if (!Fonts[I])
        {
            const FString Path=FString::Printf(TEXT("/Game/PHPack/Fonts/%s.%s"),Names[I],Names[I]);
            FTypefaceEntry Entry(TEXT("Default"));
            Entry.Font=FFontData(LoadObject<UFontFace>(nullptr,*Path));
            // Canvas draws nothing from a bare FCompositeFont. It needs a UFont, which also keeps the face loaded.
            auto* Font=NewObject<UFont>();
            Font->FontCacheType=EFontCacheType::Runtime;
            Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.Add(Entry);
            Fonts[I]=TStrongObjectPtr<UFont>(Font);
        }
        // Slate sizes are points at 96 dpi.
        return FSlateFontInfo(Fonts[I].Get(),Pixels*.75f,TEXT("Default"));
    }
}

UTexture2D* PHUi::Texture(const TCHAR* Name,const TCHAR* Folder)
{
    static TMap<FString,TStrongObjectPtr<UTexture2D>> Loaded;
    const FString Path=FString::Printf(TEXT("/Game/PHPack/%s/%s.%s"),Folder,Name,Name);
    if (const auto* Found=Loaded.Find(Path)) return Found->Get();
    auto* Asset=LoadObject<UTexture2D>(nullptr,*Path);
    if (!Asset) UE_LOG(LogTemp,Error,TEXT("PHUi missing %s"),*Path);
    Loaded.Add(Path,TStrongObjectPtr<UTexture2D>(Asset));
    return Asset;
}

PHUi::FPen::FPen(UCanvas* InCanvas) : Canvas(InCanvas)
{
    S=FMath::Min(Canvas->SizeX/1920.f,Canvas->SizeY/1080.f);
    Width=Canvas->SizeX/S;
    Height=Canvas->SizeY/S;
}

static void Tile(UCanvas* Canvas,UTexture2D* Art,FVector2D Pos,FVector2D Size,FVector2D A,FVector2D B,FLinearColor Tint,float Degrees=0)
{
    if (!Art || !Art->GetResource() || Size.X<=0 || Size.Y<=0) return;
    FCanvasTileItem Item(Pos,Art->GetResource(),Size,A,B,Tint);
    Item.BlendMode=SE_BLEND_Translucent;
    if (Degrees!=0) { Item.Rotation=FRotator(0,Degrees,0); Item.PivotPoint=FVector2D(.5,.5); }
    Canvas->DrawItem(Item);
}

void PHUi::FPen::Cover(const TCHAR* Name,const TCHAR* Folder,FLinearColor Tint) const
{
    auto* Art=Texture(Name,Folder);
    if (!Art) return;
    const double View=double(Canvas->SizeX)/Canvas->SizeY, Own=double(Art->GetSizeX())/Art->GetSizeY();
    FVector2D Crop(1,1);
    if (View>Own) Crop.Y=Own/View; else Crop.X=View/Own;
    const FVector2D A=(FVector2D(1,1)-Crop)*.5;
    Tile(Canvas,Art,{0,0},FVector2D(Canvas->SizeX,Canvas->SizeY),A,A+Crop,Tint);
}

void PHUi::FPen::Image(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint,float Degrees) const
{
    Tile(Canvas,Texture(Name),FVector2D(X,Y)*S,FVector2D(W,H)*S,{0,0},{1,1},Tint,Degrees);
}

void PHUi::FPen::Crop(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint) const
{
    auto* Art=Texture(Name);
    if (!Art) return;
    const double View=double(W)/H, Own=double(Art->GetSizeX())/Art->GetSizeY();
    FVector2D Part(1,1);
    if (View>Own) Part.Y=Own/View; else Part.X=View/Own;
    const FVector2D A=(FVector2D(1,1)-Part)*.5;
    Tile(Canvas,Art,FVector2D(X,Y)*S,FVector2D(W,H)*S,A,A+Part,Tint);
}

void PHUi::FPen::Rect(float X,float Y,float W,float H,FLinearColor Tint) const
{
    FCanvasTileItem Item(FVector2D(X,Y)*S,FVector2D(W,H)*S,Tint);
    Item.BlendMode=SE_BLEND_Translucent;
    Canvas->DrawItem(Item);
}

void PHUi::FPen::Panel(const TCHAR* Name,float X,float Y,float W,float H,FLinearColor Tint) const
{
    const FSlice* M=Slices().Find(Name);
    if (!M) { Image(Name,X,Y,W,H,Tint); return; }
    auto* Art=Texture(Name);
    const float K=FMath::Min3(1.f,W/FMath::Max(1.f,M->L+M->R),H/FMath::Max(1.f,M->T+M->B));
    // Whole pixels stop hairline seams between the nine tiles.
    const double PX[]={FMath::RoundToDouble(X*S),FMath::RoundToDouble((X+M->L*K)*S),FMath::RoundToDouble((X+W-M->R*K)*S),FMath::RoundToDouble((X+W)*S)};
    const double PY[]={FMath::RoundToDouble(Y*S),FMath::RoundToDouble((Y+M->T*K)*S),FMath::RoundToDouble((Y+H-M->B*K)*S),FMath::RoundToDouble((Y+H)*S)};
    const double U[]={0,M->L/M->W,1-M->R/M->W,1}, V[]={0,M->T/M->H,1-M->B/M->H,1};
    for (int32 J=0; J<3; ++J) for (int32 I=0; I<3; ++I)
        Tile(Canvas,Art,{PX[I],PY[J]},{PX[I+1]-PX[I],PY[J+1]-PY[J]},{U[I],V[J]},{U[I+1],V[J+1]},Tint);
}

float PHUi::FPen::Measure(const FString& Line,float Size,EFont Face) const
{
    if (!FSlateApplication::IsInitialized()) return Line.Len()*Size*.5f;
    return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Line,Font(Face,Size*S)).X/S;
}

float PHUi::FPen::Text(const FString& Line,float X,float Y,float Size,FLinearColor Tint,EFont Face,EAlign Align,float MaxWidth,bool Shadow) const
{
    float W=Measure(Line,Size,Face);
    if (MaxWidth>0 && W>MaxWidth) { Size*=MaxWidth/W; W=MaxWidth; }
    if (Align==EAlign::Centre) X-=W*.5f; else if (Align==EAlign::Right) X-=W;
    FCanvasTextItem Item(FVector2D(X,Y)*S,FText::FromString(Line),Font(Face,Size*S),Tint);
    Item.BlendMode=SE_BLEND_Translucent;
    if (Shadow) Item.EnableShadow(FLinearColor(0,0,0,.65f*Tint.A),FVector2D(1.5*S,1.5*S));
    Canvas->DrawItem(Item);
    return W;
}

TArray<FString> PHUi::FPen::Wrap(const FString& Text,float Size,EFont Face,float MaxWidth) const
{
    TArray<FString> Words,Lines;
    Text.ParseIntoArrayWS(Words);
    FString Line;
    for (const FString& Word : Words)
    {
        const FString Next=Line.IsEmpty() ? Word : Line+TEXT(" ")+Word;
        if (!Line.IsEmpty() && Measure(Next,Size,Face)>MaxWidth) { Lines.Add(Line); Line=Word; }
        else Line=Next;
    }
    if (!Line.IsEmpty()) Lines.Add(Line);
    return Lines;
}

float PHUi::FPen::Prompt(const TCHAR* Key,const TCHAR* Pad,const FString& Label,float X,float Y,FLinearColor Tint) const
{
    for (const FString& Name : {FString(TEXT("T_KEY_"))+Key,Pad ? FString(TEXT("T_PAD_"))+Pad : FString()})
    {
        if (Name.IsEmpty()) continue;
        const auto* Art=Texture(*Name);
        const float W=Art ? 42.f*Art->GetSizeX()/Art->GetSizeY() : 42.f;
        Image(*Name,X,Y,W,42);
        X+=W+4;
    }
    return X+8+Text(Label,X+4,Y+8,22,Tint,EFont::HudSemiBold,EAlign::Left,0,Tint.GetLuminance()>.5f)+28;
}

float PHUi::FPen::PromptWidth(const TCHAR* Key,const TCHAR* Pad,const FString& Label) const
{
    float X=36+Measure(Label,22,EFont::HudSemiBold);
    for (const FString& Name : {FString(TEXT("T_KEY_"))+Key,FString(TEXT("T_PAD_"))+Pad})
    {
        const auto* Art=Texture(*Name);
        X+=(Art ? 42.f*Art->GetSizeX()/Art->GetSizeY() : 42.f)+4;
    }
    return X;
}

void PHUi::FPen::Minimap(const TCHAR* Plan,FVector2D Centre,float X,float Y,float Side,float Zoom) const
{
    Image(TEXT("T_HUD_MinimapBase"),X,Y,Side,Side);
    auto* Art=Texture(Plan);
    if (Art)
    {
        const FVector2D Size(Art->GetSizeX(),Art->GetSizeY());
        const double Half=Side*.5/Zoom;
        // Draw only the part that lies inside the plan, so the clamped edge never smears.
        const FVector2D A(FMath::Clamp(Centre.X-Half,0.,Size.X),FMath::Clamp(Centre.Y-Half,0.,Size.Y));
        const FVector2D B(FMath::Clamp(Centre.X+Half,0.,Size.X),FMath::Clamp(Centre.Y+Half,0.,Size.Y));
        const FVector2D Pos(X+(A.X-Centre.X+Half)*Zoom,Y+(A.Y-Centre.Y+Half)*Zoom);
        Tile(Canvas,Art,Pos*S,(B-A)*Zoom*S,A/Size,B/Size,FLinearColor(1.8f,1.8f,1.8f,1));
    }
    Image(TEXT("T_HUD_MinimapShade"),X,Y,Side,Side);
    Image(TEXT("T_HUD_MinimapFrame"),X,Y,Side,Side);
}

const TCHAR* PHUi::PlanName(int32 Chapter)
{
    switch (Chapter)
    {
    case 0: return TEXT("T_MAP_Kitchen_Plan");
    case 1: return TEXT("T_MAP_Gate9_Plan");
    case 5: return TEXT("T_MAP_Cargo_Plan");
    case 7: return TEXT("T_MAP_Safehouse_Plan");
    case 8: return TEXT("T_MAP_Study_Plan");
    default: return TEXT("T_MAP_Cabin_Plan");
    }
}

static bool IsRoom(int32 Ch) { return Ch==0 || Ch==1 || Ch==5 || Ch==7 || Ch==8; }

FVector2D PHUi::PlanSize(int32 Chapter) { return IsRoom(Chapter) ? FVector2D(2048,1152) : FVector2D(4096,1536); }

FVector2D PHUi::ToPlan(int32 Chapter,const FVector& P)
{
    return IsRoom(Chapter) ? FVector2D(P.X+224,P.Y-(3000+Chapter*1600)+576) : FVector2D(P.X+1000,P.Y+544);
}
