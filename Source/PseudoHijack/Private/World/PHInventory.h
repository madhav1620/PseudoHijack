#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/SaveGame.h"
#include "PHInventory.generated.h"

class UPHInteractable;

struct FPHItem
{
    FName Id;
    const TCHAR* Name;
    const TCHAR* Seat;
    const TCHAR* Action;
    const TCHAR* Result;
    FVector Location;
    uint32 Color;
};

namespace PHItems
{
    TConstArrayView<FPHItem> Catalog();
    const FPHItem* Find(FName Id);
    void Place(AActor* Rig);
}

USTRUCT()
struct FPHKit
{
    GENERATED_BODY()
    UPROPERTY(SaveGame) TSet<FName> Held;
    UPROPERTY(SaveGame) TSet<FName> Used;

    bool Collect(FName Id);
    bool Use(FName Id);
    bool Valid() const;
    const FPHItem* Next() const;
};

UCLASS()
class UPHAisleSave : public USaveGame
{
    GENERATED_BODY()
public:
    UPROPERTY(SaveGame) int32 Version = 1;
    UPROPERTY(SaveGame) FPHKit Kit;
    UPROPERTY(SaveGame) TSet<FName> Inspections;
    UPROPERTY(SaveGame) bool bCalled = false;
    UPROPERTY(SaveGame) FName Anchor;
};

UCLASS()
class UPHInventory : public UActorComponent
{
    GENERATED_BODY()
public:
    void BindAisle(AActor* Rig);
    bool Apply(UPHInteractable* Target);
    void Toggle();
    void Save();
    void Restore();
    const FPHKit& State() const { return Kit; }
    bool Open() const { return bOpen; }
    bool HasCheckpoint() const { return !Snapshot.IsEmpty(); }
    FString Message() const;

private:
    friend class APHCharacter;
    void Refresh();
    void Notify(FString Text);
    bool CanRetry() const;
    FPHKit Kit;
    TArray<uint8> Snapshot;
    TArray<TWeakObjectPtr<UPHInteractable>> Targets;
    FString Notice;
    double Until = 0;
    bool bOpen = false;
};
