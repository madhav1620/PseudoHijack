#include "Session/PHCheckpoint.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Misc/Crc.h"

namespace PHSave
{
    constexpr uint32 Magic=0x50485356;
    constexpr int32 Content=1, Header=20;
    constexpr int Entries[]={0,1,3,5};
    bool Has(const FPHStorySnapshot& S,FName Id)
    {
        return S.Evidence.ContainsByPredicate([Id](const auto& E){ return E.Id==Id; });
    }

    // Persistent IDs are short ASCII tokens. No archive-controlled string or array allocations.
    void Put(FArchive& Ar,FName Id)
    {
        const FString S=Id.ToString();
        uint8 N=uint8(S.Len());
        Ar<<N;
        for (TCHAR C : S) { uint8 Byte=uint8(C); Ar<<Byte; }
    }

    FName Get(FArchive& Ar)
    {
        uint8 N=0;
        Ar<<N;
        if (!N || N>64 || Ar.IsError()) { Ar.SetError(); return {}; }
        TCHAR S[65]={};
        for (int I=0; I<N; ++I)
        {
            uint8 Byte=0;
            Ar<<Byte;
            if (Byte<33 || Byte>126) { Ar.SetError(); return {}; }
            S[I]=TCHAR(Byte);
        }
        return FName(S);
    }
}

int FPHCheckpoint::Chapter() const
{
    const int N=State.Decisions.Num();
    return N>=6 ? 4 : N>=4 ? 3 : N>=2 ? 2 : 1;
}

FName FPHCheckpoint::Anchor() const
{
    if (!State.Revision && Boarding.Pen) return TEXT("AfterPen");
    if (!State.Revision && (Boarding.Phone || Boarding.Coat)) return TEXT("Boarding");
    if (Prompt==TEXT("A")) return TEXT("AskTara");
    if (Prompt==TEXT("E")) return TEXT("ListenToFaiz");
    const FName Steps[]={TEXT("Opening"),TEXT("Testimony"),TEXT("Crossing"),TEXT("AfterC"),
        TEXT("AfterPhone"),TEXT("AfterE"),TEXT("FinalPage"),TEXT("Outcome")};
    if (State.Decisions.IsEmpty() && State.Revision) return TEXT("RowTen");
    if (State.Decisions.Num()==1 && PHSave::Has(State,TEXT("Claim"))) return TEXT("FieldNotes");
    return Steps[State.Decisions.Num()];
}

bool FPHCheckpoint::Entry(int Number,FPHCheckpoint& Out) const
{
    if (Number<1 || Number>4 || State.Decisions.Num()<PHSave::Entries[Number-1]) return false;
    FPHStory Child;
    Child.EnterCabin();
    const auto Scene=Child.Read().SceneInstance;
    if (Number>1 && PHSave::Has(State,TEXT("BagBell"))) Child.RecordBell(Scene);
    for (int I=0; I<PHSave::Entries[Number-1]; ++I)
    {
        if (Child.Commit(Scene,State.Decisions[I])!=EPHCommit::Applied) return false;
        if (!I && PHSave::Has(State,TEXT("Claim"))) Child.RecordAccounts(Scene);
    }
    Out=FPHCheckpoint();
    Out.Parent=State.RunId;
    if (Number>1) Out.Boarding=Boarding;
    Out.State=Child.Read();
    Out.Delivered=Number>1 ? Delivered : 0;
    return true;
}

TArray<uint8> FPHCheckpoint::Encode(int32 Schema) const
{
    using namespace PHSave;
    TArray<uint8> Bytes;
    FMemoryWriter W(Bytes);
    uint32 Tag=Magic,Sum=0;
    int32 Version=Content,Size=0;
    W<<Tag<<Schema<<Version<<Size<<Sum;
    auto Run=State.RunId,Origin=Parent;
    int64 Seq=Generation,Time=Timestamp;
    int32 Attempts=Retries,Lines=Delivered;
    W<<Run<<Origin<<Seq<<Time<<Attempts<<Lines;
    Put(W,Prompt);
    Put(W,Route);
    if (Schema>=2)
    {
        Put(W,Boarding.Pen ? FName(TEXT("Joseph.Pen")) : NAME_None);
        Put(W,Boarding.Coat ? FName(TEXT("Coat.Cuff")) : NAME_None);
        Put(W,Boarding.Phone ? FName(TEXT("Phone.Turn")) : NAME_None);
    }
    uint8 Bell=Has(State,TEXT("BagBell")),Accounts=Has(State,TEXT("Claim")),N=State.Decisions.Num();
    W<<Bell<<Accounts<<N;
    for (auto D : State.Decisions)
    {
        Put(W,D.Id);
        Put(W,Schema==0 && D.Option==TEXT("Open") ? FName(TEXT("Neutral")) : D.Option);
        Put(W,D.Route);
        uint8 Timeout=D.bTimedOut;
        W<<Timeout<<D.Challenges<<D.Revision;
    }
    // The remaining bytes are a deterministic witness to replay, never applied directly.
    Put(W,*FString::Printf(TEXT("C%02d"),Chapter()));
    Put(W,State.Scene.GetTagName());
    Put(W,Anchor());
    int32 Step=State.Revision;
    W<<Step;
    for (auto E : State.Evidence)
    {
        Put(W,E.Id); Put(W,E.Source); Put(W,E.Kind); Put(W,E.Prompt);
        W<<E.Revision;
    }
    for (const auto* Map : {&State.Status,&State.Relationships})
    {
        TArray<FName> Keys;
        Map->GetKeys(Keys);
        Keys.Sort(FNameLexicalLess());
        for (auto Key : Keys) { Put(W,Key); Put(W,Map->FindChecked(Key)); }
    }
    const TCHAR* Speakers[]={TEXT("Tara"),TEXT("Leela"),TEXT("Joseph")};
    for (int I=0; I<Lines && I<3; ++I)
        Put(W,*FString::Printf(TEXT("C01.%s.%s"),Speakers[I],*State.Option(TEXT("A")).ToString()));
    Size=Bytes.Num()-Header;
    Sum=FCrc::MemCrc32(Bytes.GetData()+Header,Size);
    W.Seek(Header-8);
    W<<Size<<Sum;
    return Bytes;
}

EPHRead FPHCheckpoint::Decode(const TArray<uint8>& Bytes,FPHCheckpoint& Out)
{
    using namespace PHSave;
    constexpr auto Bad=EPHRead::Invalid;
    if (Bytes.Num()<Header || Bytes.Num()>65536) return Bad;
    FMemoryReader R(Bytes);
    uint32 Tag=0,Sum=0;
    int32 Schema=0,Version=0,Size=0;
    R<<Tag<<Schema<<Version<<Size<<Sum;
    if (Tag!=Magic) return Bad;
    if (Schema>2 || Version>Content) return EPHRead::Future;
    if (Schema<0 || Version!=Content || Size!=Bytes.Num()-Header ||
        Sum!=FCrc::MemCrc32(Bytes.GetData()+Header,Size)) return Bad;
    FPHCheckpoint P;
    FGuid Run;
    R<<Run<<P.Parent<<P.Generation<<P.Timestamp<<P.Retries<<P.Delivered;
    P.Prompt=Get(R);
    P.Route=Get(R);
    if (Schema>=2)
    {
        P.Boarding.Pen=Get(R)==TEXT("Joseph.Pen");
        P.Boarding.Coat=Get(R)==TEXT("Coat.Cuff");
        P.Boarding.Phone=Get(R)==TEXT("Phone.Turn");
    }
    uint8 Bell=0,Accounts=0,N=0;
    R<<Bell<<Accounts<<N;
    if (R.IsError() || !Run.IsValid() || Run==P.Parent || P.Generation<=0 || P.Generation==MAX_int64 ||
        P.Timestamp<=0 || P.Timestamp>FDateTime::MaxValue().GetTicks() || N>7 || P.Retries<0 ||
        P.Retries>1000000 || P.Delivered<0 || P.Delivered>3 || (!N && P.Delivered) ||
        (P.Delivered==3 && !Accounts)) return Bad;
    FPHStory Copy;
    Copy.EnterCabin();
    auto Scene=Copy.Read().SceneInstance;
    if (Bell) Copy.RecordBell(Scene);
    for (int I=0; I<N; ++I)
    {
        FPHDecisionRecord D;
        D.Id=Get(R);
        D.Option=Get(R);
        D.Route=Get(R);
        if (Schema==0 && D.Option==TEXT("Neutral")) D.Option=TEXT("Open");
        uint8 Timeout=0;
        R<<Timeout<<D.Challenges<<D.Revision;
        D.bTimedOut=Timeout!=0;
        if (R.IsError() || D.Challenges>1000000 || Copy.Commit(Scene,D)!=EPHCommit::Applied) return Bad;
        if (I==0 && Accounts) Copy.RecordAccounts(Scene);
    }
    P.State=Copy.Read();
    P.State.RunId=Run;
    if (P.Prompt==TEXT("A"))
    {
        if (N || !Bell || FPHStorySnapshot::PathFromId(P.Route)==EPHPath::None) return Bad;
    }
    else if (!P.Route.IsNone() || (!P.Prompt.IsNone() && !(P.Prompt==TEXT("E") && N==4))) return Bad;
    if (P.Encode(Schema)!=Bytes) return Bad;
    Out=MoveTemp(P);
    return EPHRead::Valid;
}
