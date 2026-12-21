#include "World/PHInventory.h"
#include "World/PHCharacter.h"
#include "World/PHInteractable.h"
#include "Engine/World.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

TConstArrayView<FPHItem> PHItems::Catalog()
{
    // Display order is also the locker's required sequence. Only IDs are saved.
    static const FPHItem Items[] = {
        {TEXT("Tool.RepairKit"),TEXT("Repair kit"),TEXT("1C"),TEXT("Repair latch"),TEXT("Latch repaired"),{77,-156,110},0xf08532},
        {TEXT("Access.CrewCard"),TEXT("Crew keycard"),TEXT("3D"),TEXT("Unlock locker"),TEXT("Locker unlocked"),{337,120,110},0x36d6bf},
        {TEXT("Weapon.SealedCase"),TEXT("Weapon case"),TEXT("6D"),TEXT("Secure weapon case"),TEXT("Weapon case secured"),{727,120,110},0x7c9bb9},
        {TEXT("Poison.SealedSample"),TEXT("Poison sample"),TEXT("9C"),TEXT("Secure sealed sample"),TEXT("Evidence secured"),{1117,-156,110},0xa36ed6}
    };
    return MakeArrayView(Items);
}

const FPHItem* PHItems::Find(FName Id)
{
    for (const auto& Item : Catalog()) if (Item.Id==Id) return &Item;
    return nullptr;
}

const FPHItem* FPHKit::Next() const
{
    for (const auto& Item : PHItems::Catalog()) if (!Used.Contains(Item.Id)) return &Item;
    return nullptr;
}

bool FPHKit::Collect(FName Id)
{
    if (!PHItems::Find(Id) || Held.Contains(Id) || Used.Contains(Id)) return false;
    Held.Add(Id);
    return true;
}

bool FPHKit::Use(FName Id)
{
    const auto* Required = Next();
    if (!Required || Required->Id!=Id || !Held.Remove(Id)) return false;
    Used.Add(Id);
    return true;
}

bool FPHKit::Valid() const
{
    for (FName Id : Held) if (!PHItems::Find(Id) || Used.Contains(Id)) return false;
    FPHKit Expected;
    for (int32 I=0; I<Used.Num(); ++I)
    {
        const auto* Item=Expected.Next();
        if (!Item || !Used.Contains(Item->Id)) return false;
        Expected.Used.Add(Item->Id);
    }
    return true;
}

void UPHInventory::BindAisle(AActor* Rig)
{
    TInlineComponentArray<UPHInteractable*> Components(Rig);
    Targets.Reset();
    for (auto* Target : Components)
    {
        Targets.Add(Target);
        if (Target->Id == TEXT("Crossing"))
            CastChecked<APHCharacter>(GetOwner())->WaterBarrier = CastChecked<UStaticMeshComponent>(Target->GetChildComponent(0));
    }
    Refresh();
}

void UPHInventory::Refresh()
{
    for (const auto& Weak : Targets)
    {
        auto* T = Weak.Get();
        if (!T) continue;
        if (T->Kind==EPHInteraction::Pickup)
        {
            T->bUsed = Kit.Held.Contains(T->Id) || Kit.Used.Contains(T->Id);
            T->bAvailable = !T->bUsed;
            T->SetVisibility(T->bAvailable,true);
        }
        else if (T->Id==TEXT("Locker"))
        {
            const FPHItem* Next = Kit.Next();
            T->bAvailable = Next!=nullptr;
            if (Next)
            {
                T->Prompt=FText::FromString(Kit.Held.Contains(Next->Id) ? FString(Next->Action) :
                    FString::Printf(TEXT("Need %s  /  %s"),Next->Name,Next->Seat));
            }
            T->SetVisibility(!Next,true);
        }
    }
}

void UPHInventory::Notify(FString Text)
{
    Notice=MoveTemp(Text);
    Until=GetWorld()->GetTimeSeconds()+2.7;
}

FString UPHInventory::Message() const
{
    return GetWorld()->GetTimeSeconds()<Until ? Notice : FString();
}

bool UPHInventory::Apply(UPHInteractable* Target)
{
    if (Target->Kind==EPHInteraction::Pickup)
    {
        if (!Kit.Collect(Target->Id)) return false;
        Notify(FString::Printf(TEXT("Collected    /    %s"),PHItems::Find(Target->Id)->Name));
    }
    else if (Target->Id==TEXT("Locker"))
    {
        const auto* Next=Kit.Next();
        if (!Next) return false;
        if (!Kit.Use(Next->Id))
        {
            Notify(FString::Printf(TEXT("Find the %s at %s"),Next->Name,Next->Seat));
            return false;
        }
        Notify(Next->Result);
    }
    else
    {
        Notice.Reset();
        return true;
    }
    Refresh();
    return true;
}

void UPHInventory::Toggle()
{
    if (CastChecked<APHCharacter>(GetOwner())->Drill().InScene()) return;
    if (CastChecked<APHCharacter>(GetOwner())->Mission.Active()) return;
    if (!CastChecked<APHCharacter>(GetOwner())->InTaraView()) bOpen=!bOpen;
}

bool UPHInventory::CanRetry() const
{
    const auto* P=CastChecked<APHCharacter>(GetOwner());
    return !P->Vaulting() && !P->InCover() && !P->InTaraView() && P->GetCharacterMovement()->IsMovingOnGround();
}

namespace
{
    struct FAnchor { FName Id; double X; };
    const FAnchor Anchors[] = {{TEXT("Entry"),0},{TEXT("BeforeCart"),400},
        {TEXT("AfterCart"),800},{TEXT("EvidenceBay"),1310}};
}

void UPHInventory::Save()
{
    if (CastChecked<APHCharacter>(GetOwner())->Mission.Active()) return;
    if (!CanRetry()) { Notify(TEXT("Leave cover or finish moving first")); return; }
    const auto* P=CastChecked<APHCharacter>(GetOwner());
    auto* SaveData=NewObject<UPHAisleSave>();
    SaveData->Kit=Kit;
    SaveData->Inspections=P->Inspections;
    SaveData->bCalled=P->PanelOn();
    const double X=P->GetActorLocation().X;
    const auto* Best=&Anchors[0];
    for (const auto& A : Anchors)
        if (FMath::Abs(A.X-X)<FMath::Abs(Best->X-X)) Best=&A;
    SaveData->Anchor=Best->Id;
    TArray<uint8> Bytes;
    if (!UGameplayStatics::SaveGameToMemory(SaveData,Bytes))
    {
        Notify(TEXT("Checkpoint failed"));
        return;
    }
    Snapshot=MoveTemp(Bytes);
    Notify(TEXT("Checkpoint saved for this session"));
}

void UPHInventory::Restore()
{
    if (CastChecked<APHCharacter>(GetOwner())->Mission.Active()) return;
    if (!CanRetry()) { Notify(TEXT("Leave cover or finish moving first")); return; }
    if (Snapshot.IsEmpty()) { Notify(TEXT("Save a checkpoint first")); return; }
    const auto* Data=Cast<UPHAisleSave>(UGameplayStatics::LoadGameFromMemory(Snapshot));
    if (!Data || Data->Version!=1 || !Data->Kit.Valid())
    {
        Notify(TEXT("Invalid checkpoint"));
        return;
    }
    const FAnchor* Start=nullptr;
    for (const auto& A : Anchors) if (A.Id==Data->Anchor) Start=&A;
    TSet<FName> Known;
    for (const auto& Weak : Targets)
        if (Weak.IsValid() && Weak->Kind==EPHInteraction::Inspect) Known.Add(Weak->Id);
    if (!Start || !Data->Inspections.Difference(Known).IsEmpty())
    {
        Notify(TEXT("Checkpoint unavailable"));
        return;
    }
    auto* P=CastChecked<APHCharacter>(GetOwner());
    P->UnCrouch();
    P->GetCharacterMovement()->UnCrouch(false);
    P->GetCharacterMovement()->StopMovementImmediately();
    P->ConsumeMovementInputVector();
    P->SetActorLocationAndRotation(FVector(Start->X,0,92),FRotator::ZeroRotator);
    P->GetController()->SetControlRotation(FRotator(-13,0,0));
    P->Observation=FText::GetEmpty();
    P->Gesture={};
    P->Drill().Reset();
    if (P->Outfit.bApron)
    {
        P->Outfit.VisitLeela();
        P->RefreshOutfit();
    }
    Kit=Data->Kit;
    P->Inspections=Data->Inspections;
    for (const auto& Weak : Targets)
    {
        auto* T=Weak.Get();
        if (!T) continue;
        if (T->Id==TEXT("Leela")) T->Prompt=FText::FromString(TEXT("Leela / Carry water"));
        if (T->Kind==EPHInteraction::Inspect) T->bUsed=P->Inspected(T->Id);
        if (T->Id==TEXT("CrewPanel")) { T->bUsed=Data->bCalled; P->Panel=T; }
    }
    Refresh();
    Notify(TEXT("Checkpoint restored"));
}
