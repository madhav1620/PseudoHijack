#include "World/PHInteractable.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

UPHInteractable::UPHInteractable()
{
    InitSphereRadius(5);
    SetCanEverAffectNavigation(false);
    SetGenerateOverlapEvents(false);
    SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    SetCollisionObjectType(ECC_WorldDynamic);
    SetCollisionResponseToAllChannels(ECR_Ignore);
    SetHiddenInGame(true);
}

UPHInteractable* UPHInteractable::FindBest(const APawn& User)
{
    const auto* PC = Cast<APlayerController>(User.GetController());
    if (!PC || PC->GetViewTarget()!=&User) return nullptr;
    FVector Camera;
    FRotator Aim;
    PC->GetPlayerViewPoint(Camera,Aim);
    const FVector Origin = User.GetActorLocation()+FVector(0,0,29);
    FCollisionQueryParams Trace(NAME_None,false,&User);
    const UWorld* World = User.GetWorld();
    TArray<FOverlapResult> Hits;
    World->OverlapMultiByObjectType(Hits,Origin,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldDynamic),
        FCollisionShape::MakeSphere(170),Trace);

    UPHInteractable* Best = nullptr;
    double BestScore = -1;
    int32 Width,Height;
    PC->GetViewportSize(Width,Height);
    for (const auto& Hit : Hits)
    {
        auto* Target = Cast<UPHInteractable>(Hit.GetComponent());
        if (!IsValid(Target) || !Target->bAvailable || Target->Id.IsNone() || Target->Prompt.IsEmpty()) continue;
        const FVector Point = Target->GetComponentLocation();
        const FVector Delta = Point-Origin;
        const double Distance = Delta.Size();
        if (Distance>FMath::Min(Target->ReachCm,170.f)) continue;
        if (FVector::DotProduct(Delta.GetSafeNormal2D(),Aim.Vector().GetSafeNormal2D()) < -0.25) continue;
        FVector2D Screen;
        if (!PC->ProjectWorldLocationToScreen(Point,Screen) || Screen.X<0 || Screen.X>Width ||
            Screen.Y<0 || Screen.Y>Height) continue;

        // The shoulder camera can see around a seat that the marshal cannot reach past.
        if (World->LineTraceTestByChannel(Origin,Point,ECC_Visibility,Trace) ||
            World->LineTraceTestByChannel(Camera,Point,ECC_Visibility,Trace)) continue;
        const double Score = FVector::DotProduct(Aim.Vector(),(Point-Camera).GetSafeNormal()) - Distance/400.;
        if (Score>BestScore)
        {
            BestScore = Score;
            Best = Target;
        }
    }
    return Best;
}

void UPHInteractable::Execute(APawn* User)
{
    bUsed = Kind==EPHInteraction::Switch || Kind==EPHInteraction::Door ? !bUsed : true;
    if (bSingleUse) bAvailable=false;
    OnInteracted.Broadcast(User,bUsed);
}
