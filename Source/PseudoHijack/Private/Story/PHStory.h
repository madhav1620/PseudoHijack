#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "PHStory.generated.h"

UENUM(BlueprintType)
enum class EPHQuestion : uint8
{
    Unasked,
    Open,
    Lead
};

UENUM(BlueprintType)
enum class EPHCommit : uint8
{
    Applied,
    Duplicate,
    Conflict,
    Stale,
    Invalid,
    Busy
};

enum class EPHPath { None, Low, Group, Rear, Timed, Spill };

USTRUCT(BlueprintType)
struct FPHDecisionRecord
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Id;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Option;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Route;
    UPROPERTY(BlueprintReadOnly, Category="Story") bool bTimedOut=false;
    UPROPERTY(BlueprintReadOnly, Category="Story") int32 Challenges=0;
    UPROPERTY(BlueprintReadOnly, Category="Story") int32 Revision=0;
};

USTRUCT(BlueprintType)
struct FPHEvidenceRecord
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Id;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Source;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Kind;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Prompt;
    UPROPERTY(BlueprintReadOnly, Category="Story") int32 Revision=0;
};

// SceneInstance changes even when the same map is loaded again.
USTRUCT(BlueprintType)
struct FPHStorySnapshot
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category="Story")
    FGuid RunId;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    FGuid SceneInstance;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    FGameplayTag Scene;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    int32 Revision = 0;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    EPHQuestion Question = EPHQuestion::Unasked;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    bool bTimedOut = false;

    UPROPERTY(BlueprintReadOnly, Category="Story")
    FGameplayTagContainer Facts;

    UPROPERTY(BlueprintReadOnly, Category="Story") TArray<FPHDecisionRecord> Decisions;
    UPROPERTY(BlueprintReadOnly, Category="Story") TArray<FPHEvidenceRecord> Evidence;
    UPROPERTY(BlueprintReadOnly, Category="Story") TMap<FName,FName> Relationships;
    UPROPERTY(BlueprintReadOnly, Category="Story") TMap<FName,FName> Status;
    UPROPERTY(BlueprintReadOnly, Category="Story") FName Ending;
    FName Option(FName Id) const;
    EPHPath Approach() const;
    static FName PathId(EPHPath Path);
    static EPHPath PathFromId(FName Id);
};

// Value-only rules. Only the game-instance subsystem owns the live record.
class FPHStory
{
public:
    FPHStory();
    void EnterCabin();
    EPHCommit AskTara(FGuid Instance, EPHQuestion Question, bool bTimedOut,
        EPHPath Route=EPHPath::None,int32 Challenges=0);
    EPHCommit Commit(FGuid Instance, FPHDecisionRecord Decision);
    EPHCommit RecordAccounts(FGuid Instance);
    bool Restore(const FPHStorySnapshot& Snapshot);
    EPHCommit RecordBell(FGuid Instance);
    const FPHStorySnapshot& Read() const { return State; }

private:
    void Apply(const FPHDecisionRecord& Decision);
    void AddEvidence(FName Id,FName Source,FName Kind,FName Prompt=NAME_None);
    FPHStorySnapshot State;
};
