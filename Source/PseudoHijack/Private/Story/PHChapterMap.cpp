#include "Story/PHChapterMap.h"

void FPHChapterMap::Show(const FPHStorySnapshot& S,int32 Requested)
{
    Steps.Reset();
    Summary.Reset();
    Title.Reset();
    const auto& History=S.Decisions;
    const int32 N=History.Num();
    Reached=N>=6 ? 4 : N>=4 ? 3 : N>=2 ? 2 : N;
    Chapter=Requested==0 ? Reached : FMath::Clamp(Requested,1,Reached);
    if (!Reached) { Close(); return; }

    auto Add=[this](const TCHAR* Stage,const FString& Label,int32 Slot=0,int32 Count=1)
    {
        Steps.Add(FPHRouteStep{Stage,Label,Slot,Count});
    };
    auto Evidence=[&](FName Id)
    {
        return S.Evidence.ContainsByPredicate([Id](const FPHEvidenceRecord& E){ return E.Id==Id; });
    };
    if (Chapter==1)
    {
        Title=TEXT("Someone in Yellow");
        if (Evidence(TEXT("BagBell"))) Add(TEXT("CUE"),TEXT("Bell beside Tara's bag"));
        const auto& A=History[0];
        const TCHAR* Routes[]={TEXT("Low approach"),TEXT("Passenger cover"),TEXT("Rear diversion"),
            TEXT("Timed walk"),TEXT("Bottle diversion")};
        const int32 Path=static_cast<int32>(S.Approach())-1;
        if (Path>=0 && Path<UE_ARRAY_COUNT(Routes))
            Add(TEXT("APPROACH"),Routes[Path],Path,UE_ARRAY_COUNT(Routes));
        const bool Lead=A.Option==TEXT("Lead");
        Add(TEXT("QUESTION A"),A.bTimedOut ? TEXT("Silence / timeout") : Lead ? TEXT("Leading question") :
            TEXT("Open question"),A.bTimedOut ? 2 : Lead ? 1 : 0,3);
        Summary=FString::Printf(TEXT("Challenges: %d     /     "),A.Challenges);
        Summary+=A.bTimedOut ? TEXT("You waited. Tara spoke first.") : Lead ?
            TEXT("You asked about a yellow raincoat.") : TEXT("You asked what Tara heard.");
        if (Evidence(TEXT("Claim")) && Evidence(TEXT("Fabric")) && Evidence(TEXT("Wording")))
        {
            Add(TEXT("WITNESSES"),Lead ? TEXT("Shared wording") : TEXT("Separate accounts"),Lead ? 1 : 0,2);
            Summary+=Lead ? TEXT(" The phrase spread to all three accounts.") :
                TEXT(" The three accounts kept their own wording.");
        }
    }
    else if (Chapter==2)
    {
        Title=TEXT("A Clear Aisle");
        const bool Aid=History[1].Option==TEXT("Aid");
        Add(TEXT("CHOICE B"),Aid ? TEXT("Help Leela") : TEXT("Keep the photo"),Aid ? 0 : 1,2);
        Add(TEXT("RESULT"),Aid ? TEXT("Traveller moved clear") : TEXT("Cuff image retained"));
        Summary=Aid ? TEXT("You helped Leela move the injured traveller.") : TEXT("You kept the photographer's image.");
        if (N>=3)
        {
            const bool Private=History[2].Option==TEXT("Private");
            Add(TEXT("CHOICE C"),Private ? TEXT("Speak privately") : TEXT("Stay in public"),Private ? 0 : 1,2);
            Summary+=Private ? TEXT(" Joseph shared his recording in private.") :
                TEXT(" Joseph read his statement in public.");
        }
    }
    else if (Chapter==3)
    {
        Title=TEXT("Seventeen Seconds");
        const bool Help=History[3].Option==TEXT("Help");
        Add(TEXT("CHOICE D"),Help ? TEXT("Steady the hostage") : TEXT("Recover the phone"),Help ? 0 : 1,2);
        Add(TEXT("PHONE"),Help ? TEXT("Crushed") : TEXT("Video preserved"));
        Summary=Help ? TEXT("You helped the hostage. The phone broke.") : TEXT("You recovered Meera's cabin video.");
        if (N>=5)
        {
            const auto& E=History[4];
            const bool Listen=E.Option==TEXT("Listen");
            Add(TEXT("CHOICE E"),E.bTimedOut ? TEXT("Silence / timeout") : Listen ? TEXT("Listen") :
                TEXT("Interrupt"),E.bTimedOut ? 2 : Listen ? 0 : 1,3);
            Add(TEXT("RESPONSE"),Listen ? TEXT("Faiz paused") : TEXT("Faiz turned away"));
            Summary+=E.bTimedOut ? TEXT(" You stayed quiet and heard Faiz out.") :
                Listen ? TEXT(" You chose to listen to Faiz.") : TEXT(" You cut Faiz short.");
        }
    }
    else
    {
        Title=TEXT("Whose Voice?");
        const auto& F=History[5];
        const bool Talk=F.Option==TEXT("Talk");
        Add(TEXT("CHOICE F"),Talk ? TEXT("Talk") : TEXT("Intervene"),Talk ? 0 : 1,2);
        const TCHAR* Routes[]={TEXT("Evening shift"),TEXT("Folded letter"),TEXT("Two demands"),
            TEXT("Clear aisle"),TEXT("The bell"),TEXT("The witness")};
        for (int32 I=0; I<UE_ARRAY_COUNT(Routes); ++I)
            if (F.Route==FName(*FString::Printf(TEXT("R%d"),I+1))) Add(TEXT("APPROACH"),Routes[I],I,6);
        const bool PassengerLost=S.Status.FindRef(TEXT("Hostage"))==TEXT("Dead");
        const bool FaizLost=S.Status.FindRef(TEXT("Faiz"))==TEXT("Dead");
        Add(TEXT("STANDOFF"),PassengerLost ? TEXT("Passenger lost") : FaizLost ? TEXT("Faiz lost") : TEXT("Both survived"));
        Summary=PassengerLost ? TEXT("The passenger died. Faiz was restrained.") :
            FaizLost ? TEXT("The passenger escaped. Faiz died.") : TEXT("The passenger survived. Faiz was restrained.");
        if (N>=7)
        {
            const FName Page=History[6].Option;
            const int32 Index=Page==TEXT("Sign") ? 0 : Page==TEXT("Silent") ? 1 : 2;
            Add(TEXT("CHOICE G"),Index==0 ? TEXT("Sign") : Index==1 ? TEXT("Stay silent") : TEXT("Accuse"),Index,3);
            const TPair<FName,const TCHAR*> Ends[]={
                {TEXT("EmptySeat"),TEXT("An empty seat")},{TEXT("EveningShift"),TEXT("The evening shift")},
                {TEXT("SameName"),TEXT("The same name")},{TEXT("InMyOwnWords"),TEXT("In my own words")},
                {TEXT("MyVoice"),TEXT("My voice")},{TEXT("OnTheRecord"),TEXT("On the record")},
                {TEXT("BlankSpace"),TEXT("Blank space")}};
            for (const auto& End : Ends) if (S.Ending==End.Key) Add(TEXT("ENDING"),End.Value);
        }
    }
}
