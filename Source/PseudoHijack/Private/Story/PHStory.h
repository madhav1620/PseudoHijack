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
};

// Value-only rules. Only the game-instance subsystem owns the live record.
class FPHStory
{
public:
    FPHStory();
    void EnterCabin();
    EPHCommit AskTara(FGuid Instance, EPHQuestion Question, bool bTimedOut);
    EPHCommit RecordBell(FGuid Instance);
    const FPHStorySnapshot& Read() const { return State; }

private:
    FPHStorySnapshot State;
};
