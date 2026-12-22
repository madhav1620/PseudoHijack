#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void APHAisleHUD::DrawMission(APHCharacter* Player)
{
    const auto& M=Player->Mission;
    const FVector P=Player->GetActorLocation();
    const float S=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
    const float W=Canvas->SizeX/S,H=Canvas->SizeY/S,C=W*.5f;
    const FLinearColor Ink(.006f,.013f,.024f,.94f),Paper(.91f,.95f,1),Gold(1,.62f,.22f),
        Mint(.29f,.9f,.75f),Red(1,.24f,.15f);
    auto Panel=[&](float X,float Y,float L,float D,FLinearColor Tint)
    {
        DrawRect(Tint,X*S,Y*S,L*S,D*S);
    };
    auto Text=[&](FString Line,float X,float Y,float Size,FLinearColor Color,bool Center=false)
    {
        float Width,Height;
        GetTextSize(Line,Width,Height,GEngine->GetMediumFont(),Size);
        DrawText(Line,Color,(X-(Center ? Width*.5f : 0))*S,Y*S,GEngine->GetMediumFont(),Size*S);
    };
    auto Subtitle=[&](const FString& Line,float Top)
    {
        if (Line.IsEmpty()) return;
        float Width,Height;
        GetTextSize(Line,Width,Height,GEngine->GetMediumFont(),1.f);
        const float Size=FMath::Min(M.Enabled(0) ? 1.78f : 1.26f,(W-140)/FMath::Max(Width,1.f));
        const float Half=FMath::Max(300.f,Width*Size*.5f+34);
        Panel(C-Half,Top,Half*2,68,Ink);
        Text(Line,C,Top+(68-Height*Size)*.5f,Size,Paper,true);
    };
    if (M.Menu==EPHMenu::Access)
    {
        const float X=C-470,Y=H*.5f-290;
        Panel(0,0,W,H,FLinearColor(.003f,.008f,.016f,.76f));
        Panel(X,Y,940,580,Ink);
        Panel(X,Y,940,4,Gold);
        Text(TEXT("Chapter controls"),X+40,Y+24,1.8f,Paper);
        Text(TEXT("PAUSED    /    THIS SESSION"),X+610,Y+36,1.08f,Gold);
        const TCHAR* Labels[]={TEXT("Large subtitles"),TEXT("Pause choices on arrival"),
            TEXT("Slower camera"),TEXT("Boost speech")};
        const TCHAR* Details[]={TEXT("Enlarge English dialogue and sound captions."),
            TEXT("Choose at your own pace. Space / A resumes the timer."),
            TEXT("Reduce mouse and right stick sensitivity by 40%."),
            TEXT("Raise the voice level from the next line.")};
        for (int I=0; I<M.AccessCount; ++I)
        {
            const float Row=Y+91+I*91;
            const bool Focus=I==M.Selection;
            Panel(X+36,Row,868,82,Focus ? FLinearColor(.04f,.116f,.145f) : FLinearColor(.017f,.032f,.052f));
            if (Focus) Panel(X+36,Row,5,82,Gold);
            Text(Labels[I],X+60,Row+8,1.25f,Focus ? Gold : Paper);
            Text(Details[I],X+60,Row+45,1.04f,Paper);
            Text(M.Enabled(I) ? TEXT("ON") : TEXT("OFF"),X+813,Row+24,1.2f,Mint);
        }
        Text(TEXT("1 / D-pad down    Previous        2 / RT    Next        E / X    Toggle        Q / LT    Back"),C,Y+470,1.07f,Gold,true);
        Text(TEXT("WASD / LS    Move       Shift / LB    Sprint       C / B    Crouch       V / RB    Shoulder"),C,Y+523,1.04f,Paper,true);
        return;
    }
    if (M.Menu!=EPHMenu::Closed)
    {
        Panel(0,0,W,H,FLinearColor(.003f,.008f,.016f,.82f));
        const float X=C-465,Y=H*.5f-255;
        Panel(X,Y,930,510,Ink);
        Panel(X,Y,930,4,Gold);
        Text(M.Menu==EPHMenu::Load ? TEXT("Resume a checkpoint") : M.Menu==EPHMenu::Save ?
            TEXT("Save your progress") : TEXT("Replay chapter"),X+40,Y+25,1.8f,Paper);
        Text(FString::Printf(TEXT("%02d   /   %02d"),M.Selection+1,M.Slots.Num()),X+775,Y+35,1.1f,Gold);
        const int First=FMath::Clamp(M.Selection-1,0,FMath::Max(0,M.Slots.Num()-3));
        for (int I=First; I<FMath::Min(First+3,M.Slots.Num()); ++I)
        {
            const auto& Slot=M.Slots[I];
            const float Top=Y+94+90*(I-First);
            const bool Selected=I==M.Selection;
            Panel(X+40,Top,850,79,Selected ? FLinearColor(.04f,.116f,.145f) : FLinearColor(.017f,.032f,.052f));
            if (Selected) Panel(X+40,Top,4,79,Gold);
            Text(Slot.Title,X+62,Top+10,1.f,Selected ? Gold : Mint);
            Text(Slot.Pair.Description(),X+62,Top+39,1.11f,Paper);
        }
        Text(!M.Notice.IsEmpty() ? M.Notice : M.Menu==EPHMenu::Replay ? TEXT("Your choices and evidence stay with this run.") :
            TEXT("1 / D-pad down    Previous          2 / RT    Next"),X+40,Y+378,1.11f,Gold);
        Text(M.Confirm ? TEXT("E / X    Confirm") : TEXT("E / X    Select"),X+40,Y+444,1.2f,Mint);
        Text(TEXT("Q / LT    Cancel"),X+690,Y+444,1.2f,Paper);
        return;
    }
    if (M.Beat==EPHBeat::Statement)
    {
        const float X=C-510,Y=H*.5f-168;
        Panel(X,Y,1020,336,Ink);
        Panel(X,Y,1020,4,Gold);
        Text(TEXT("CHAPTER 04     /     THE RETURNED PEN"),X+40,Y+34,1.12f,Gold);
        FPHChapterMap Recap;
        Recap.Show(M.Record);
        Text(Recap.Summary,X+40,Y+88,1.25f,Paper);
        if (M.Record.Ending.IsNone())
        {
            Text(TEXT("Choose your statement"),X+40,Y+146,1.8f,Paper);
            Text(TEXT("1   /   Sign"),X+40,Y+248,1.32f,Mint);
            Text(TEXT("2   /   Stay silent"),X+321,Y+248,1.32f,Mint);
            Text(TEXT("E   /   Accuse"),X+704,Y+248,1.32f,Mint);
        }
        else if (Recap.Steps.Num()>=2)
        {
            Text(Recap.Steps.Last().Visited,X+40,Y+146,1.8f,Paper);
            Text(Recap.Steps.Last(1).Visited,X+40,Y+248,1.32f,Mint);
        }
        return;
    }
    if (M.Map.Active())
    {
        DrawChapterMap(Player);
        return;
    }
    if (M.Beat==EPHBeat::Report && M.Review.Active())
    {
        DrawInvestigation(Player);
        return;
    }
    auto SaveHint=[&]()
    {
        const auto Status=M.SaveStatus();
        Text(Status.IsEmpty() ? TEXT("F5   Save     /     F9   Load") : Status,C,46,1.08f,Status.StartsWith(TEXT("Unsaved")) ? Red : Mint,true);
    };
    if (M.Beat==EPHBeat::Boarding)
    {
        Panel(36,32,516,133,Ink);
        Panel(36,32,4,133,Gold);
        Text(TEXT("AAJ 406    /    KOCHI  -  DELHI    /    BOARDING"),59,48,1.02f,Gold);
        Text(M.Boarding.Pen ? TEXT("Return to row 10") : TEXT("Find Joseph at row 14"),59,80,1.48f,Paper);
        Text(M.Boarding.Coat ? TEXT("2C    /    Torn cuff inspected") :
            TEXT("Optional    /    Inspect the coat at 2C"),59,126,1.02f,Mint);
        Panel(W-305,32,269,94,Ink);
        Text(FString::Printf(TEXT("ROW  %02d    /    %s"),FMath::Clamp(FMath::RoundToInt(P.X/Aisle::RowSpacing),1,18),
            P.Y<98 ? TEXT("LEFT") : P.Y>350 ? TEXT("RIGHT") : TEXT("CROSSING")),W-282,49,1.09f,Gold);
        Text(TEXT("F2 / View    Training"),W-282,85,1.f,Paper);
        Panel(C-139,32,278,54,Ink);
        SaveHint();
        Panel(W-305,132,269,49,Ink);
        Text(TEXT("F1 / R3    Controls"),W-282,144,1.04f,Mint);
        Subtitle(M.BoardingCaption(),H-185);
        Panel(C-426,H-101,852,64,Ink);
        Text(M.BoardingHint(),C,H-84,1.25f,Gold,true);
        return;
    }
    if (M.Beat==EPHBeat::Packet || M.Beat==EPHBeat::Coat)
    {
        const bool File=M.Beat==EPHBeat::Packet;
        if (File && !M.Boarding.Pen)
        {
            Subtitle(TEXT("JOSEPH     Could I borrow your pen?"),H-105);
        }
        const float X=W-544,Y=H*.5f-203;
        Panel(X,Y,500,406,Ink);
        Panel(X,Y,500,4,Gold);
        Text(File ? TEXT("ROW 14    /    JOSEPH") : TEXT("SEAT 2C    /    LEFT AISLE"),X+28,Y+26,1.07f,Gold);
        Text(File ? TEXT("Sagar Hall inquiry") : TEXT("Yellow raincoat"),X+28,Y+75,1.62f,Paper);
        Text(File ? TEXT("Hearing packet    /    Delhi") : TEXT("A seam has come apart."),X+28,Y+126,1.12f,Mint);
        Panel(X+28,Y+174,444,1,Mint);
        Text(File ? TEXT("Statements     Three signatures") : TEXT("A loose thread hangs from the cuff."),X+28,Y+195,1.1f,Paper);
        Text(File ? TEXT("Question         Speaker uncredited") : TEXT("The coat is here. Who wore it?"),X+28,Y+235,1.1f,Paper);
        if (File) Text(TEXT("Audio               Attachment unopened"),X+28,Y+275,1.1f,Paper);
        Text(File && !M.Boarding.Pen ? TEXT("E / X    Lend Joseph your pen") :
            TEXT("E / X    Back to the aisle"),X+28,Y+339,1.2f,Gold);
        return;
    }
    if (M.Beat==EPHBeat::Report)
    {
        Panel(0,0,W,H,FLinearColor(.003f,.008f,.016f,.85f));
        SaveHint();
        const float X=C-520,Y=H*.5f-270;
        Panel(X,Y,1040,540,Ink);
        Panel(X,Y,1040,4,Gold);
        Text(TEXT("AAJ 406     /     CHAPTER 01                                      FIELD NOTES     /     08"),X+42,Y+30,1.15f,Gold);
        Text(TEXT("Someone in Yellow"),X+42,Y+70,2.1f,Paper);
        Text(TEXT("A   /   ")+FPHTimedChoice::History(M.Record,TEXT("A")),X+696,Y+65,1.06f,Gold);
        if (!M.Record.Option(TEXT("E")).IsNone())
            Text(TEXT("E   /   ")+FPHTimedChoice::History(M.Record,TEXT("E")),X+696,Y+103,1.06f,Gold);
        Text(TEXT("MEERA     Did you see the man in the yellow raincoat?"),X+42,Y+120,1.06f,Paper);
        Text(M.Record.bTimedOut ? TEXT("ARJUN     [Stayed silent]") : M.Record.Question==EPHQuestion::Lead ?
            TEXT("ARJUN     The man in the yellow raincoat?") : TEXT("ARJUN     What did you hear?"),X+42,Y+152,1.22f,Mint);
        for (int I=0; I<3; ++I) Text(M.Account(I),X+42,Y+216+I*52,1.15f,Paper);
        Text(FString::Printf(TEXT("Approach    /    %s          Challenges    /    %d"),M.RouteName(),M.Retries),X+42,Y+391,1.f,Gold);
        Text(M.Record.Relationships.FindRef(TEXT("Witnesses"))==TEXT("Independent") ?
            TEXT("Sources    /    Three separate accounts") :
            TEXT("Sources    /    Arjun supplied the wording before the three accounts"),X+42,Y+425,1.f,Paper);
        if (M.Boarding.Pen)
        {
            Panel(X,Y+551,1040,58,Ink);
            FString Notes=TEXT("BOARDING    /    Joseph kept the pen");
            if (M.Boarding.Phone) Notes+=TEXT("    /    Phone followed me");
            if (M.Boarding.Coat) Notes+=TEXT("    /    Torn cuff at 2C");
            Text(Notes,C,Y+567,1.04f,Paper,true);
        }
        Text(TEXT("E / X    Evidence"),X+42,Y+474,1.14f,Mint);
        Text(TEXT("T / Y    Chapter map"),X+261,Y+474,1.14f,Gold);
        Text(TEXT("R / Menu    New run         F2 / View    Training cabin"),X+525,Y+474,1.02f,Paper);
        return;
    }

    if (M.Beat==EPHBeat::Question)
    {
        const auto& Q=M.Prompt;
        const bool IsTaraPrompt=Q.Id==TEXT("A");
        const float X=C-610,Y=H-300;
        const int32 Seconds=FMath::CeilToInt(Q.Remaining);
        const FLinearColor Accent=Q.bPaused ? Mint : Seconds<=3 ? Red : Gold;
        Panel(X,Y,1220,260,Ink);
        if (Q.bWarning)
        {
            Panel(X,Y,6,260,Red);
            Text(TEXT("FAIZ     /     BEFORE YOU ANSWER"),X+36,Y+26,1.1f,Gold);
            Text(TEXT("Listening is your last chance to save both lives."),X+36,Y+79,1.5f,Paper);
            Text(TEXT("If you interrupt, someone will die."),X+36,Y+128,1.2f,Paper);
            Text(TEXT("E / X     Start the countdown"),X+36,Y+201,1.16f,Mint);
            return;
        }
        Panel(X,Y,1220,5,FLinearColor(.12f,.16f,.19f));
        Panel(X,Y,1220*Q.Remaining/Q.Duration,5,Accent);
        Text(IsTaraPrompt ? TEXT("TARA BEDI     /     ROW 08") : TEXT("FAIZ     /     STANDOFF"),X+30,Y+23,1.13f,Paper);
        Text(Q.bPaused ? FString::Printf(TEXT("PAUSED   %02d s"),Seconds) : FString::Printf(TEXT("%02d s LEFT"),Seconds),
            C,Y+20,1.32f,Accent,true);
        Text(Q.bPaused ? TEXT("Space / A     Resume timer") : TEXT("Space / A     Pause timer"),X+894,Y+24,1.06f,Paper);
        for (int32 I=0; I<2; ++I)
        {
            const float Left=X+22+I*594;
            Panel(Left,Y+65,582,132,FLinearColor(.023f,.044f,.064f));
            Text(I ? TEXT("2    /    RT") : TEXT("1    /    D-pad down"),Left+20,Y+76,1.f,Gold);
            const TCHAR* Take=IsTaraPrompt ? (I ? TEXT("Yellow raincoat waala?") : TEXT("Aapne kya suna?")) :
                (I ? TEXT("Usse abhi chhodo.") : TEXT("Bhai ki last shift mein kya hua?"));
            const TCHAR* English=IsTaraPrompt ? (I ? TEXT("The man in the yellow raincoat?") : TEXT("What did you hear?")) :
                (I ? TEXT("Let them go now.") : TEXT("What happened on his last shift?"));
            Text(Take,Left+20,Y+109,1.34f,Paper);
            Text(English,Left+20,Y+153,M.Enabled(0) ? 1.36f : 1.14f,Mint);
        }
        Text(Q.bPaused ? TEXT("Timer paused. Choose either answer or resume the countdown.") :
            IsTaraPrompt ? TEXT("If time runs out, you stay silent and Tara speaks first.   /   OPEN") :
                   TEXT("If time runs out, you stay silent and hear Faiz out.   /   LISTEN"),C,Y+213,1.12f,Paper,true);
        return;
    }
    if (M.Beat==EPHBeat::Intro)
    {
        Panel(0,0,W,66,Ink);
        Panel(0,H-66,W,66,Ink);
        Text(TEXT("AAJ 406    /    SOMEONE IN YELLOW"),42,21,1.08f,Gold);
        Text(TEXT("F9 / D-pad right    Load"),C,21,1.f,Mint,true);
        Text(TEXT("F2 / View    Training cabin"),W-304,21,1.f,Paper);
        Subtitle(M.Caption(),H-150);
        Text(TEXT("F1 / R3    Controls"),42,H-45,1.06f,Paper);
        Text(TEXT("E / X    Skip opening"),W-258,H-45,1.06f,Gold);
        return;
    }
    SaveHint();
    Panel(36,34,404,90,Ink);
    Panel(36,34,4,90,Gold);
    Text(TEXT("AAJ 406     /     SOMEONE IN YELLOW"),58,48,1.f,Gold);
    Text(M.Beat==EPHBeat::Approach ? TEXT("Reach Tara at row 08") : TEXT("The first witness"),58,78,1.38f,Paper);
    if (M.Beat==EPHBeat::Approach)
    {
        const int Row=FMath::Clamp(FMath::RoundToInt(P.X/Aisle::RowSpacing),1,18);
        Panel(W-318,34,282,90,Ink);
        Text(FString::Printf(TEXT("ROW  %02d     /     %s"),Row,P.Y<98 ? TEXT("LEFT") :
            P.Y>350 ? TEXT("RIGHT") : TEXT("CROSSING")),W-297,48,1.1f,Paper);
        const float Gap=M.WalkWindow();
        const FString Status=M.FaizSense.Suspicion>0 ? FString(M.FaizSense.Label()) : M.Window>0 ?
            FString::Printf(TEXT("CLEAR     %.1f s"),M.Window) :
            Gap>0 ? FString::Printf(TEXT("LEFT OPEN   %.1f s"),Gap) : M.bGroup ? TEXT("BLENDING") :
            Player->IsCrouched() ? TEXT("LOW PROFILE") : TEXT("EXPOSED");
        Text(Status,W-297,83,1.1f,M.FaizSense.Suspicion>0 ? Red : Mint);
        if (M.FaizSense.Suspicion>0) Panel(W-318,120,282*M.FaizSense.Suspicion,4,Red);
        else if (M.Window>0) Panel(W-318,120,282*M.Window/12,4,Mint);

        Panel(W-318,130,282,40,Ink);
        Text(FString::Printf(TEXT("FAIZ    /    %s"),M.Patrol.Status()),W-297,138,1.f,Gold);

        if (Gap>0 && M.FaizSense.Suspicion<=0) Panel(W-318,120,282*Gap/5.4f,4,Mint);
        if (M.CanCatch())
        {
            Panel(W-318,176,282,48,Ink);
            // The rolling bottle can be below the shoulder camera at the seat edge.
            Panel(W-293,183,10,5,Gold);
            Panel(W-295,189,14,4,Mint);
            Panel(W-298,193,20,23,Mint);
            Panel(W-298,199,20,8,Ink);
            Text(TEXT("Q / LT    CATCH"),W-258,189,1.04f,Gold);
        }
        else if (M.Bottle==EPHBottle::Spilled)
        {
            Panel(W-318,176,282,40,Ink);
            Text(TEXT("WET FLOOR   /   RIGHT"),W-297,184,1.f,Gold);
        }
        else if (M.Bottle==EPHBottle::Caught && Gap>0)
        {
            Panel(W-318,176,282,40,Ink);
            Text(TEXT("BOTTLE SECURED"),W-297,184,1.f,Mint);
        }

        // Top-down cabin strip. Fixed numbered rows, no omniscient enemy markers.
        Panel(36,139,188,366,Ink);
        const float Top=190;
        Text(TEXT("NOSE     /     01"),56,151,.94f,Gold);
        for (float X : {105.f,179.f}) Panel(X,Top,3,278,Paper*.55f);
        for (int I : {2,10,16}) Panel(105,Top+I*16,77,5,Mint);
        for (int I : {2,4,6,8,10,14})
        {
            const float Y=Top+I*16;
            Text(FString::Printf(TEXT("%02d"),I),53,Y-9,1.f,I==8 ? Gold : Paper);
            Panel(99,Y,15,3,I==8 ? Gold : Paper);
            Panel(173,Y,15,3,Paper);
        }
        Text(TEXT("TARA"),119,Top+118,.85f,Gold);
        const float DotX=105+74*FMath::Clamp(float((P.Y+18)/484),0.f,1.f);
        const float DotY=Top+16*FMath::Clamp(float(P.X/Aisle::RowSpacing),0.f,17.f);
        Panel(DotX-7,DotY-7,15,15,Ink);
        Panel(DotX-5,DotY-5,11,11,Mint);
        Text(TEXT("REAR"),55,469,.9f,Paper);
        Panel(36,511,188,76,Ink);
        Text(TEXT("R / Menu    Retry"),50,520,1.f,Gold);
        Text(TEXT("F1 / R3    Controls"),50,552,.96f,Paper);
        Panel(C-400,H-147,800,52,Ink);
        Text(M.Hint(),C,H-135,1.16f,Gold,true);
        Panel(0,H-64,W,64,Ink);
        Text(TEXT("C / B    Move low         E / X    Blend at 10         Rear route    Cross behind 14 and distract at 10"),C,H-44,1.08f,Paper,true);
    }
    Subtitle(M.Caption(),H-(M.Beat==EPHBeat::Approach ? 231 : 163));
    if (M.Beat==EPHBeat::Testimony)
    {
        Panel(C-399,H-85,798,49,Ink);
        Text(TEXT("Q / LT    Replay"),C-370,H-73,1.08f,Mint);
        Text(M.SpeakingLine() ? TEXT("E / X    Skip") : M.Speaker==2 ? TEXT("E / X    Field notes") :
            TEXT("E / X    Next witness"),C,H-73,1.12f,Gold,true);
        Text(TEXT("F1 / R3    Controls"),C+182,H-73,1.08f,Paper);
    }
}
