#include "Session/PHCheckpoint.h"
#include "PlatformFeatures.h"
#include "SaveGameSystem.h"

namespace
{
    ISaveGameSystem* Disk() { return IPlatformFeaturesModule::Get().GetSaveGameSystem(); }
}

FPHCheckpointStore::FPHCheckpointStore()
{
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("PHSaveTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("PHStatementTest")) ||
        FParse::Param(FCommandLine::Get(),TEXT("PHWalkthrough")) ||
        FParse::Param(FCommandLine::Get(),TEXT("PHBoardingRead")))
    {
        FString Token;
        FGuid Id;
        if (FParse::Value(FCommandLine::Get(),TEXT("PHSaveID="),Token) && FGuid::Parse(Token,Id) && Id.IsValid())
            Prefix=TEXT("PH68QA_")+Id.ToString()+TEXT("_");
        return;
    }
#endif
    if (!FApp::IsUnattended() && !GIsEditor) Prefix=TEXT("PH68_");
}

FString FPHCheckpointStore::Manual(int Number) const { return Prefix+FString::Printf(TEXT("Manual%d"),Number); }
FString FPHCheckpointStore::Auto(const FGuid& Run) const { return Prefix+TEXT("Auto_")+Run.ToString(); }
FString FPHCheckpointStore::Chapter(const FGuid& Run,int Number) const
{
    return Prefix+Run.ToString()+FString::Printf(TEXT("_C%d"),Number);
}

TArray<FString> FPHCheckpointStore::Runs() const
{
    TArray<FString> Names,Keys;
    if (Prefix.IsEmpty() || !Disk() || !Disk()->GetSaveGameNames(Names,0)) return Keys;
    const auto Start=Prefix+TEXT("Auto_");
    for (const auto& Name : Names)
    {
        FGuid Id;
        if (Name.StartsWith(Start) && (Name.EndsWith(TEXT("_A")) || Name.EndsWith(TEXT("_B"))) &&
            FGuid::Parse(Name.Mid(Start.Len(),32),Id) && Name.Len()==Start.Len()+34)
            Keys.AddUnique(Auto(Id));
    }
    return Keys;
}

FPHSavePair FPHCheckpointStore::Inspect(const FString& Key) const
{
    FPHSavePair Pair;
    Pair.Target=Key+TEXT("_A");
    if (!Disk() || Prefix.IsEmpty() || !Key.StartsWith(Prefix)) { Pair.Result=EPHRead::Invalid; return Pair; }
    for (const TCHAR* Side : {TEXT("_A"),TEXT("_B")})
    {
        const auto Name=Key+Side;
        if (!Disk()->DoesSaveGameExist(*Name,0)) continue;
        TArray<uint8> Bytes;
        FPHCheckpoint P;
        const auto Read=Disk()->LoadGame(false,*Name,0,Bytes) ? FPHCheckpoint::Decode(Bytes,P) : EPHRead::Invalid;
        if (Read==EPHRead::Future) { Pair.Result=Read; return Pair; }
        if (Read!=EPHRead::Valid || (Key.StartsWith(Prefix+TEXT("Auto_")) && Key!=Auto(P.State.RunId)))
        {
            Pair.Backup=true;
            if (Pair.Result==EPHRead::Missing) Pair.Result=EPHRead::Invalid;
            continue;
        }
        if (Pair.Result!=EPHRead::Valid || P.Generation>Pair.Best.Generation)
        {
            Pair.Best=MoveTemp(P);
            Pair.Result=Read;
            Pair.Target=Key+(Name.EndsWith(TEXT("_A")) ? TEXT("_B") : TEXT("_A"));
        }
    }
    return Pair;
}

FString FPHSavePair::Description() const
{
    if (Result==EPHRead::Future) return TEXT("Requires a newer game version");
    if (Result==EPHRead::Invalid) return TEXT("Damaged save  /  Choose another slot");
    if (Result==EPHRead::Missing) return TEXT("Empty");
    return FString::Printf(TEXT("%s%s    /    %s UTC    /    %s"),Backup ? TEXT("Backup   ") : TEXT(""),
        *FName::NameToDisplayString(Best.Anchor().ToString(),false),*FDateTime(Best.Timestamp).ToString(TEXT("%d/%m %H:%M:%S")),
        *Best.State.RunId.ToString().Left(6));
}

void FPHCheckpointStore::Queue(const FString& Key,const FPHCheckpoint& Point)
{
    if (Prefix.IsEmpty()) return;
    for (int I=Writing ? 1 : 0; I<Pending.Num(); ++I)
    {
        if (Pending[I].Key!=Key) continue;
        Pending[I].Point=Point;
        return;
    }
    Pending.Add(FJob{Key,Point});
    Pump();
}

void FPHCheckpointStore::Pump()
{
    if (Writing || Error || Pending.IsEmpty()) return;
    const auto Pair=Inspect(Pending[0].Key);
    if (!Disk() || Pair.Result==EPHRead::Future || Pair.Target.IsEmpty()) { Error=true; return; }
    auto Point=Pending[0].Point;
    if (Pair.Result==EPHRead::Valid) Point.Generation=Pair.Best.Generation+1;
    TSharedRef<const TArray<uint8>> Data=MakeShared<TArray<uint8>>(Point.Encode());
    FPHCheckpoint Check;
    if (FPHCheckpoint::Decode(*Data,Check)!=EPHRead::Valid) { Error=true; return; }
    Writing=true;
#if WITH_DEV_AUTOMATION_TESTS
    if (SimulateFull) { Finish(false); return; }
#endif
    Disk()->SaveGameAsync(false,*Pair.Target,FPlatformMisc::GetPlatformUserForUserIndex(0),Data,
        [Self=AsShared(),Data](const FString& Name,FPlatformUserId,bool Success)
        {
            TArray<uint8> Written;
            Self->Finish(Success && Disk() && Disk()->LoadGame(false,*Name,0,Written) && Written==*Data);
        });
}

void FPHCheckpointStore::Finish(bool Success)
{
    Writing=false;
    Error=!Success;
    if (Success)
    {
        Pending.RemoveAt(0);
        SavedUntil=FPlatformTime::Seconds()+2.5;
        Pump();
    }
}

void FPHCheckpointStore::Retry()
{
    Error=false;
    Pump();
}

FString FPHCheckpointStore::Message() const
{
    if (Error) return TEXT("Unsaved   /   F5 to retry");
    if (Writing) return TEXT("Saving...");
    if (SavedUntil>FPlatformTime::Seconds()) return TEXT("Saved");
    return {};
}
