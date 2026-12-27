#include "World/PHCampaign.h"
#include "World/PHCharacter.h"
#include "World/PHAisle.h"
#include "World/PHUiKit.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"

// Drop-in replacement for APHAisleHUD::DrawCampaign. It only reads campaign state.
// Every key, rule, timer and caption is unchanged from the original file.
using namespace PHUi;

namespace
{
    const TCHAR* Proofs[]={TEXT("T_UI_E1_BoardingPass"),TEXT("T_UI_E2_SeatingList"),TEXT("T_UI_E3_Intercept"),
        TEXT("T_UI_E4_KohliDrive"),TEXT("T_UI_E5_CockpitRecording"),TEXT("T_UI_E6_Letter")};

    const TCHAR* Titles[]={TEXT("Window Seat"),TEXT("Gate 9"),TEXT("Seat 14C"),TEXT("Masks"),TEXT("The Turn"),
        TEXT("Cargo"),TEXT("Grass Runway"),TEXT("The Director's House"),TEXT("Peppermint")};

    void Keys(const FPen& P,std::initializer_list<TTuple<const TCHAR*,const TCHAR*,const TCHAR*>> Items,float X,float Y,FLinearColor Tint)
    {
        for (const auto& I : Items) X=P.Prompt(I.Get<0>(),I.Get<1>(),I.Get<2>(),X,Y,Tint);
    }

    // Right edge anchored, so the row keeps clear of the frame at every aspect ratio.
    void KeysRight(const FPen& P,std::initializer_list<TTuple<const TCHAR*,const TCHAR*,const TCHAR*>> Items,float Right,float Y,FLinearColor Tint)
    {
        float X=Right+28;
        for (const auto& I : Items) X-=P.PromptWidth(I.Get<0>(),I.Get<1>(),I.Get<2>());
        Keys(P,Items,X,Y,Tint);
    }

    void DrawMenu(const FPen& P,const FPHCampaign& M)
    {
        P.Cover(TEXT("Menu"));
        P.Image(TEXT("T_UI_HeroShade"),0,0,1920,P.Height);
        P.Image(TEXT("T_UI_Logo_Dark"),118,118,840,252);
        const TCHAR* Items[]={TEXT("Continue"),M.Sure?TEXT("Lose this run?"):TEXT("New story"),TEXT("Chapters"),TEXT("Options"),TEXT("Quit")};
        for (int32 I=0; I<FPHCampaign::MenuItems; ++I)
        {
            const FBox2f B=FPHCampaign::MenuBox(I);
            const bool Focus=I==M.Cursor, Locked=I==0 && !M.CanContinue;
            const float X=B.Min.X,Y=B.Min.Y,W=B.GetSize().X+(Focus?32:0),H=B.GetSize().Y;
            P.Panel(Locked?TEXT("T_UI_Tile_Locked"):Focus?TEXT("T_UI_Tile_Focus"):TEXT("T_UI_Tile_Idle"),X-24,Y-24,W+48,H+48);
            if (Focus) P.Panel(TEXT("T_UI_FocusBrackets"),X-26,Y-26,W+52,H+52);
            P.Text(Items[I],X+24,Y+17,25,Locked?Quiet:White,EFont::MenuMedium,EAlign::Left,W-48);
        }
        Keys(P,{{TEXT("E"),TEXT("X"),M.Sure?TEXT("Start again"):TEXT("Select")}},140,P.Height-100,Ink);
        if (M.Sure) P.Text(TEXT("Move away to keep playing."),140,P.Height-150,22,Ink,EFont::MenuRegular);
    }

    void DrawChapters(const FPen& P,const FPHCampaign& M)
    {
        const TCHAR* Art[]={TEXT("Ch00_WindowSeat"),TEXT("Ch01_Gate9"),TEXT("Ch02_Seat14C"),TEXT("Ch03_Masks"),TEXT("Ch04_TheTurn"),
            TEXT("Ch05_Cargo"),TEXT("Ch06_GrassRunway"),TEXT("Ch07_DirectorsHouse"),TEXT("Ch08_Peppermint")};
        P.Cover(TEXT("MenuSoft"));
        P.Image(TEXT("T_UI_FrostOverlay"),0,0,P.Width,P.Height);
        P.Text(TEXT("Chapters"),140,70,84,Ink,EFont::MenuLight);
        P.Panel(TEXT("T_UI_TitleRule_Dark"),140,206,1640,12);
        for (int32 I=0; I<9; ++I)
        {
            const FBox2f B=FPHCampaign::ChapterBox(I);
            const float X=B.Min.X,Y=B.Min.Y,W=B.GetSize().X,H=B.GetSize().Y;
            const bool Open=I<=M.Reached, Focus=I==M.Cursor;
            P.Image(*FString::Printf(TEXT("T_UI_%s%s"),Art[I],Open?TEXT(""):TEXT("_Locked")),X,Y,W,H);
            if (Focus) P.Image(TEXT("T_UI_ChapterEdge_Focus"),X,Y,W,H);
            if (!Open) { P.Image(TEXT("T_UI_Lock"),X+226,Y+52,42,42); continue; }
            P.Image(TEXT("T_UI_ChapterLabel"),X-20,Y+136,330,46,Focus?Monsoon:FLinearColor(.9f,.93f,.94f));
            P.Text(Titles[I],X+16,Y+145,23,Focus?White:Ink,EFont::MenuMedium,EAlign::Left,250);
        }
        const bool Open=M.Cursor<=M.Reached;
        P.Text(Open?TEXT("Starts here with the choices you made before it."):TEXT("Reach this chapter in the story to unlock it."),140,P.Height-92,24,Ink,EFont::MenuRegular,EAlign::Left,1000);
        KeysRight(P,{{TEXT("E"),TEXT("X"),TEXT("Play chapter")},{TEXT("Q"),TEXT("LT"),TEXT("Back")}},1780,P.Height-100,Ink);
    }

    void DrawFloorPlan(const FPen& P,const FPHCampaign& M,const APHCharacter* Player)
    {
        const int32 Ch=M.Current().Chapter;
        const FString Plan=PlanName(Ch);
        const FVector2D Size=PlanSize(Ch);
        const float K=FMath::Min(1840/Size.X,690/Size.Y),C=P.Width/2,X=C-Size.X*K/2,Y=190;
        P.Rect(0,0,P.Width,P.Height,FLinearColor(.0012f,.0018f,.0024f,.97f));
        P.Text(Titles[Ch],96,60,44,White,EFont::MenuLight);
        P.Image(*Plan,X,Y,Size.X*K,Size.Y*K);
        P.Image(*Plan.Replace(TEXT("_Plan"),TEXT("_Labels")),X,Y,Size.X*K,Size.Y*K);
        auto Mark=[&](const TCHAR* Name,const FVector& World,float Side,float Turn)
        {
            const FVector2D At=ToPlan(Ch,World)*K;
            P.Image(Name,X+At.X-Side/2,Y+At.Y-Side/2,Side,Side,White,Turn);
        };
        P.Image(TEXT("T_HUD_Map_Player"),96,934,38,38);
        P.Text(TEXT("You"),144,940,22,Mist,EFont::HudSemiBold);
        if (M.Walking())
        {
            Mark(TEXT("T_HUD_Map_Goal"),M.Goal,40,0);
            P.Image(TEXT("T_HUD_Map_Goal"),226,934,38,38);
            P.Text(M.Current().Body,274,940,22,Mist,EFont::HudSemiBold,EAlign::Left,1100);
        }
        Mark(TEXT("T_HUD_Map_Player"),Player->GetActorLocation(),48,Player->GetActorRotation().Yaw+90);
        KeysRight(P,{{TEXT("M"),TEXT("LS_Click"),TEXT("Close")}},P.Width-64,P.Height-84,White);
    }

    void DrawCaseFile(const FPen& P,const FPHCampaign& M)
    {
        P.Rect(0,0,P.Width,P.Height,FLinearColor(.004f,.008f,.014f,.72f));
        P.Image(TEXT("T_UI_NightOverlay"),0,0,P.Width,P.Height);
        P.Text(TEXT("Case file"),140,70,84,White,EFont::MenuLight);
        P.Panel(TEXT("T_UI_TitleRule_Light"),140,196,1640,12);
        for (int32 I=0; I<6; ++I)
        {
            const bool Got=M.Story.Has(static_cast<Seat14C::Proof>(I));
            const float X=140+(I%3)*560,Y=244+(I/3)*366;
            P.Crop(Got?Proofs[I]:TEXT("T_UI_Evidence_Unknown"),X,Y,520,226);
            FString Title=TEXT("Not found yet"),Note;
            if (Got) FString(M.Evidence(I)).Split(TEXT("   /   "),&Title,&Note);
            P.Text(Title,X,Y+236,28,Got?White:Mist,EFont::MenuMedium,EAlign::Left,520);
            float Line=Y+274;
            for (const FString& Text : P.Wrap(Note,21,EFont::MenuRegular,520)) { P.Text(Text,X,Line,21,Mist,EFont::MenuRegular); Line+=27; }
        }
        Keys(P,{{TEXT("E"),TEXT("X"),TEXT("Return")},{TEXT("Tab"),TEXT("DUp"),TEXT("Close")}},140,P.Height-84,White);
    }

    void DrawAccessibility(const FPen& P,const FPHCampaign& M)
    {
        P.Rect(0,0,P.Width,P.Height,FLinearColor(.72f,.78f,.82f,.72f));
        P.Image(TEXT("T_UI_FrostOverlay"),0,0,P.Width,P.Height);
        P.Text(TEXT("Options"),140,120,84,Ink,EFont::MenuLight);
        P.Panel(TEXT("T_UI_TitleRule_Dark"),140,250,1640,12);
        const TCHAR* Names[]={TEXT("Pause decisions"),TEXT("Larger captions"),TEXT("Gentle camera"),TEXT("Sound")};
        const TCHAR* Notes[]={TEXT("Choose at your own pace. Timed actions get simpler too."),TEXT("Enlarge subtitles and answers."),TEXT("Slow the mouse and right stick."),TEXT("Turn music, ambience and effects on or off.")};
        const TCHAR* Key[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4")};
        const TCHAR* Pad[]={TEXT("DDown"),TEXT("RT"),TEXT("Y"),TEXT("LB")};
        const bool On[]={M.Untimed,M.Large,M.Gentle,!M.Muted};
        for (int32 I=0; I<4; ++I)
        {
            const float Y=286+I*122;
            P.Panel(TEXT("T_UI_Panel_Light"),140,Y,1640,110);
            P.Prompt(Key[I],Pad[I],FString(),176,Y+34);
            P.Text(Names[I],300,Y+14,32,Ink,EFont::MenuMedium);
            P.Text(Notes[I],300,Y+61,23,Quiet,EFont::MenuRegular);
            P.Text(On[I]?TEXT("On"):TEXT("Off"),1610,Y+37,28,Ink,EFont::MenuMedium,EAlign::Right);
            P.Image(On[I]?TEXT("T_UI_Toggle_On"):TEXT("T_UI_Toggle_Off"),1640,Y+33,104,44);
        }
        Keys(P,{{TEXT("WASD"),TEXT("LS"),TEXT("Move")},{TEXT("Mouse"),TEXT("RS"),TEXT("Look")},{TEXT("C"),TEXT("B"),TEXT("Crouch")},
            {TEXT("F5"),TEXT("DLeft"),TEXT("Save")},{TEXT("F9"),TEXT("DRight"),TEXT("Load")},{TEXT("Tab"),TEXT("DUp"),TEXT("Evidence")}},140,790,Ink);
        Keys(P,{{TEXT("E"),TEXT("X"),TEXT("Return")}},140,P.Height-84,Ink);
    }

    void DrawNotice(const FPen& P,const FPHCampaign& M)
    {
        if (M.NoticeTime<=0) return;
        const float Fade=FMath::Clamp(M.NoticeTime*3.f,0.f,1.f), C=P.Width*.5f;
        const float W=FMath::Min(1200.f,P.Measure(M.Notice,25,EFont::HudSemiBold)+130);
        P.Panel(TEXT("T_HUD_NoticePlate"),C-W/2,116,W,64,FLinearColor(1,1,1,Fade));
        P.Text(M.Notice,C,131,25,White.CopyWithNewOpacity(Fade),EFont::HudSemiBold,EAlign::Centre,1080);
    }

    void DrawEnding(const FPen& P,const FPHCampaign& M)
    {
        using enum Seat14C::Ending;
        const bool Window=M.Story.Result==WindowSeat, Losses=M.Story.Result==SmallLosses;
        P.Cover(Window?TEXT("Menu"):Losses?TEXT("Ch07_DirectorsHouse"):TEXT("Ch08_Peppermint"));
        P.Image(TEXT("T_UI_HeroShade"),0,0,1920*P.Height/1080,P.Height);
        P.Text(Window?TEXT("Window Seat"):Losses?TEXT("Small Losses"):TEXT("Last Transmission"),136,150,84,Ink,EFont::MenuLight,EAlign::Left,700);
        P.Panel(TEXT("T_UI_TitleRule_Dark"),140,282,560,12);
        const TCHAR* Names[]={TEXT("Sara"),TEXT("Passengers lost"),TEXT("Evidence")};
        const FString Values[]={M.Story.SaraAlive?TEXT("Survived"):TEXT("Died"),FString::FromInt(M.Story.PassengerDeaths),FString::Printf(TEXT("%d of 6"),M.Story.Count())};
        for (int32 I=0; I<3; ++I)
        {
            P.Text(Names[I],140,336+I*66,29,Quiet,EFont::MenuRegular);
            P.Text(Values[I],450,336+I*66,29,Ink,EFont::MenuSemiBold);
        }
        Keys(P,{{TEXT("R"),TEXT("Menu"),TEXT("New story")}},140,P.Height-100,Ink);
    }
}

void APHAisleHUD::DrawCampaign(APHCharacter* Player)
{
    const auto& M=Player->Campaign;
    const auto& B=M.Current();
    using K=FPHCampaign::Kind;
    const FPen P(Canvas);
    const float W=P.Width,H=P.Height,C=W*.5f;
    if (M.Paused())
    {
        if (M.Assist) DrawAccessibility(P,M);
        else if (M.Journal) DrawCaseFile(P,M);
        else if (M.Screen==FPHCampaign::EScreen::Menu) DrawMenu(P,M);
        else if (M.Screen==FPHCampaign::EScreen::Chapters) DrawChapters(P,M);
        else DrawFloorPlan(P,M,Player);
        if (!M.Assist && !M.Journal) DrawNotice(P,M);
        return;
    }
    if (B.Type==K::End) { DrawEnding(P,M); DrawNotice(P,M); return; }

    // Low grip drains the edges of the frame. It never covers text or controls.
    if (M.Distracted() || M.Story.Grip<=1) P.Image(TEXT("T_HUD_Vignette_GripLow"),0,0,W,H,FLinearColor(.1f,.12f,.15f,.8f));
    P.Image(TEXT("T_HUD_TopShade"),0,0,W,200);

    // Chapter name, shown for four seconds and never in the way of a timed answer.
    static TWeakObjectPtr<const AHUD> TitleHud;
    static int32 Shown=-1;
    static double Since=0;
    const double Now=GetWorld()->GetRealTimeSeconds();
    if (TitleHud!=this || Shown!=B.Chapter) { TitleHud=this; Shown=B.Chapter; Since=Now; }
    const float Title=FMath::Clamp(float(4.6-(Now-Since))*1.6f,0.f,1.f);
    if (Title>0)
    {
        P.Text(FString::Printf(TEXT("Chapter %d"),B.Chapter),W-64,40,24,Sky.CopyWithNewOpacity(Title),EFont::MenuMedium,EAlign::Right,0,true);
        P.Text(Titles[B.Chapter],W-64,70,56,White.CopyWithNewOpacity(Title),EFont::MenuLight,EAlign::Right,900,true);
    }
    else KeysRight(P,{{TEXT("M"),TEXT("LS_Click"),TEXT("Map")},{TEXT("Tab"),TEXT("DUp"),TEXT("Evidence")},
        {TEXT("F1"),TEXT("RS_Click"),TEXT("Options")},{TEXT("Esc"),TEXT("View"),TEXT("Menu")}},W-56,44,White);
    DrawNotice(P,M);

    if (M.Walking() && !M.Distracted())
    {
        const FVector At=Player->GetActorLocation();
        const float Dist=FVector::Dist2D(At,M.Goal);
        const bool Near=Dist<125;
        P.Image(TEXT("T_HUD_Objective_Active"),56,46,34,34);
        P.Text(B.Body,104,46,M.Large?33:27,White,EFont::HudBold,EAlign::Left,1000,true);
        if (B.Chapter==4) P.Prompt(TEXT("C"),TEXT("B"),TEXT("Crouch and use the left aisle"),56,94);

        // Floor plan. Yaw 0 faces +X, which is right on the plan.
        constexpr float Side=304, Zoom=.42f;
        const float MX=56,MY=H-360;
        const FVector2D Here=ToPlan(B.Chapter,At);
        P.Minimap(PlanName(B.Chapter),Here,MX,MY,Side,Zoom);
        FVector2D Pin=(ToPlan(B.Chapter,M.Goal)-Here)*Zoom;
        const double Reach=FMath::Max(FMath::Abs(Pin.X),FMath::Abs(Pin.Y));
        if (Reach>132) Pin*=132/Reach;
        P.Image(TEXT("T_HUD_Map_Goal"),MX+Side/2+Pin.X-18,MY+Side/2+Pin.Y-18,36,36);
        P.Image(TEXT("T_HUD_Map_Player"),MX+Side/2-20,MY+Side/2-20,40,40,White,Player->GetActorRotation().Yaw+90);
        if (Player->IsCrouched())
        {
            P.Image(TEXT("T_HUD_Status_LowProfile"),MX,MY-46,34,34,Clear);
            P.Text(TEXT("Low profile"),MX+44,MY-42,23,Clear,EFont::HudSemiBold,EAlign::Left,0,true);
        }

        FVector2D Target;
        if (!Near && GetOwningPlayerController()->ProjectWorldLocationToScreen(M.Goal,Target))
        {
            const float X=FMath::Clamp(float(Target.X/P.S),80.f,W-80.f),Y=FMath::Clamp(float(Target.Y/P.S),210.f,H-240.f);
            P.Image(TEXT("T_HUD_Marker_Goal"),X-32,Y-32,64,64);
            P.Text(FString::Printf(TEXT("%.1f m"),Dist/100.f),X,Y+36,22,Amber,EFont::HudBold,EAlign::Centre,0,true);
        }
        if (Near)
        {
            P.Panel(TEXT("T_HUD_PromptPlate"),C-150,H-150,300,64);
            P.Prompt(TEXT("E"),TEXT("X"),TEXT("Interact"),C-104,H-139);
        }
        return;
    }

    // Captions, answers and timed actions share the bottom of the frame.
    const int32 Rows=M.ChoiceCount(), Columns=M.Large?1:Rows==4?2:FMath::Max(Rows,1);
    const int32 Tiers=Rows?FMath::DivideAndRoundUp(Rows,Columns):0;
    const bool Timing=B.Type==K::Timing && !M.Distracted();
    const bool Clock=B.Type==K::Choice && !M.Untimed && M.Remaining>0 && !M.Distracted();
    const float Font=M.Large?44:34, Step=Font*1.32f, Tier=M.Large?92:104;
    FString Speech=M.Caption(), Speaker;
    if (M.Distracted()) { Speaker=TEXT("Anvi"); Speech.RemoveFromStart(TEXT("ANVI     ")); }
    else if (int32 Colon; Speech.FindChar(TEXT(':'),Colon) && Colon>1 && Colon<24 && FChar::IsAlpha(Speech[1]) && Speech.Left(Colon).Equals(Speech.Left(Colon).ToUpper(),ESearchCase::CaseSensitive))
    {
        // "NAINA: Don't open it" becomes a coloured name above the line.
        Speaker=Speech.Left(1)+Speech.Mid(1,Colon-1).ToLower();
        for (int32 I=1; I<Speaker.Len(); ++I) if (Speaker[I-1]==TEXT(' ')) Speaker[I]=FChar::ToUpper(Speaker[I]);
        Speech=Speech.Mid(Colon+1).TrimStart();
    }
    const EFont Face=M.Distracted()?EFont::Hand:EFont::Hud;
    const TArray<FString> Lines=P.Wrap(Speech,Font,Face,M.Large?1560:1320);
    float Y=H-(Timing?196:Clock?176:Rows?88:104)-Tiers*Tier-Lines.Num()*Step-(Rows?22:0);
    if (Tiers>2)
    {
        // Tall stacks push the caption over the bright cabin, so finish the fade just below its last line.
        const float End=Y+Lines.Num()*Step+22;
        P.Image(TEXT("T_HUD_BottomShade"),0,Y-150,W,End-Y+150,FLinearColor(1,1,1,.8f));
        P.Rect(0,End,W,H-End,FLinearColor(.0015f,.0021f,.0033f,.7f));
    }
    else P.Image(TEXT("T_HUD_BottomShade"),0,Y-150,W,H-Y+150);
    if (!Speaker.IsEmpty()) P.Text(Speaker,C,Y-40,27,Sky,EFont::HudSemiBold,EAlign::Centre,0,true);
    for (const FString& Line : Lines) { P.Text(Line,C,Y,Font,White,Face,EAlign::Centre,0,true); Y+=Step; }
    Y+=22;

    if (Rows && !M.Distracted())
    {
        const TCHAR* Key[]={TEXT("1"),TEXT("2"),TEXT("3"),TEXT("4")};
        const TCHAR* Pad[]={TEXT("DDown"),TEXT("RT"),TEXT("Y"),TEXT("LB")};
        const float Wide=Columns==1?1300:FMath::Min(880.f,1700.f/Columns), Text=M.Large?35:Columns==3?25:28;
        for (int32 I=0; I<Rows; ++I)
        {
            const float X=C-Wide*Columns/2+(I%Columns)*Wide, Top=Y+(I/Columns)*Tier;
            P.Panel(TEXT("T_HUD_Choice_Idle"),X-12,Top,Wide+24,Tier-(Tiers>1?6:0));
            P.Prompt(Key[I],Pad[I],FString(),X+68,Top+Tier/2-23);
            const TArray<FString> Answer=P.Wrap(B.Options[I],Text,EFont::HudSemiBold,Wide-250);
            float Line=Top+Tier/2-3-Answer.Num()*Text*.62f;
            for (const FString& Part : Answer) { P.Text(Part,X+174,Line,Text,White,EFont::HudSemiBold); Line+=Text*1.24f; }
        }
        Y+=Tiers*Tier;
    }
    if (Timing)
    {
        if (B.Value==1)
        {
            // The breathing beat runs 6.25 seconds, so the count reaches five inside the safe band.
            const float Ring=360+90*FMath::Sin(M.Pulse*PI);
            P.Image(TEXT("T_HUD_Breath_Core"),C-200,190,400,400);
            P.Image(TEXT("T_HUD_Breath_Ring"),C-Ring/2,390-Ring/2,Ring,Ring);
            P.Text(FString::FromInt(FMath::Clamp(1+int32(M.Pulse*6.25f),1,5)),C,325,104,White,EFont::MenuLight,EAlign::Centre,0,true);
        }
        const float X=C-540;
        P.Image(TEXT("T_HUD_Timing_Track"),X,Y+6,1080,40);
        P.Panel(TEXT("T_HUD_Timing_Band"),X+702,Y+6,324,40);
        P.Image(TEXT("T_HUD_Timing_Needle"),X+1080*M.Pulse-12,Y-18,24,64);
        P.Prompt(TEXT("E"),TEXT("X"),M.Untimed?TEXT("Continue"):TEXT("Press inside the green band"),C-(M.Untimed?110:200),Y+74);
    }
    else if (Clock)
    {
        const FLinearColor Tint=M.Remaining<2?Alert:Amber;
        P.Panel(TEXT("T_HUD_Timer_Track"),C-512,Y+18,1024,8);
        P.Rect(C-512,Y+18,1024*FMath::Clamp(M.Remaining/7.f,0.f,1.f),8,Tint);
        P.Text(FString::Printf(TEXT("%.1f"),M.Remaining),C,Y+34,30,Tint,EFont::HudBold,EAlign::Centre,0,true);
        P.Text(TEXT("Saying nothing is also an answer."),C,Y+76,23,Mist,EFont::Hud,EAlign::Centre,0,true);
        P.Prompt(TEXT("Space"),TEXT("A"),TEXT("Pause timer"),W-390,Y+66);
    }
    else if (!Rows || M.Distracted()) P.Prompt(TEXT("E"),TEXT("X"),TEXT("Continue"),C-106,Y+8);
}
