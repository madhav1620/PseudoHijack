#pragma once

#include "CoreMinimal.h"
#include "Components/SphereComponent.h"
#include "PHInteractable.generated.h"

UENUM(BlueprintType)
enum class EPHInteraction : uint8
{
    Inspect, Switch, Door, Pickup, Disguise, Distraction, Accident, Intervention
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPHInteractionEvent, APawn*, User, bool, bNowActive);

// Place the anchor on the accessible surface. A separate mesh supplies blocking collision.
UCLASS(ClassGroup=(Gameplay), meta=(BlueprintSpawnableComponent))
class UPHInteractable : public USphereComponent
{
    GENERATED_BODY()
public:
    UPHInteractable();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FName Id;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    EPHInteraction Kind = EPHInteraction::Inspect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FText Prompt;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FText RepeatPrompt;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    FText Observation;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction", meta=(ClampMin="1",ClampMax="170"))
    float ReachCm = 155;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    bool bAvailable = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction")
    bool bSingleUse = false;

    UPROPERTY(BlueprintReadOnly, Category="Interaction")
    bool bUsed = false;

    UPROPERTY(BlueprintAssignable, Category="Interaction")
    FPHInteractionEvent OnInteracted;

    const FText& CurrentPrompt() const { return bUsed && !RepeatPrompt.IsEmpty() ? RepeatPrompt : Prompt; }
    static UPHInteractable* FindBest(const APawn& User);

private:
    friend class APHCharacter;
    void Execute(APawn* User);
};
