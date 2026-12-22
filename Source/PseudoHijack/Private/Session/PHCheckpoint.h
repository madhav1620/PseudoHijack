#pragma once

#include "Story/PHStory.h"

enum class EPHRead { Missing, Invalid, Future, Valid };

struct FPHBoarding
{
    bool Pen=false,Coat=false,Phone=false;
};

struct FPHCheckpoint
{
    FPHStorySnapshot State;
    FPHBoarding Boarding;
    FGuid Parent;
    int64 Generation=1;
    int64 Timestamp=FDateTime::UtcNow().GetTicks();
    FName Prompt;
    FName Route;
    int32 Retries=0;
    int32 Delivered=0;

    FName Anchor() const;
    int Chapter() const;
    bool Entry(int Number,FPHCheckpoint& Out) const;
    TArray<uint8> Encode(int32 Schema=2) const;
    static EPHRead Decode(const TArray<uint8>& Bytes,FPHCheckpoint& Out);
};

struct FPHSavePair
{
    FPHCheckpoint Best;
    EPHRead Result=EPHRead::Missing;
    bool Backup=false;
    FString Target;
    FString Description() const;
};

struct FPHCheckpointStore : TSharedFromThis<FPHCheckpointStore>
{
    FPHCheckpointStore();
    FString Prefix;
    FString Auto(const FGuid& Run) const;
    FString Manual(int Number) const;
    FString Chapter(const FGuid& Run,int Number) const;
    TArray<FString> Runs() const;
    FPHSavePair Inspect(const FString& Key) const;
    void Queue(const FString& Key,const FPHCheckpoint& Point);
    void Retry();
    bool Busy() const { return Writing || !Pending.IsEmpty(); }
    bool Failed() const { return Error; }
    FString Message() const;
#if WITH_DEV_AUTOMATION_TESTS
    bool SimulateFull=false;
#endif
private:
    struct FJob { FString Key; FPHCheckpoint Point; };
    TArray<FJob> Pending;
    bool Writing=false,Error=false;
    double SavedUntil=0;
    void Pump();
    void Finish(bool Success);
};
