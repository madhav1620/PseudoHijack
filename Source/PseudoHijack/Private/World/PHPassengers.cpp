#include "World/PHGameMode.h"
#include "World/PHAisle.h"
#include "Animation/AnimSequence.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    constexpr int Bodies=4, Faces=6;
    bool Reserved(const FVector& P)
    {
        const int R=FMath::RoundToInt(P.X/Aisle::RowSpacing);
        // Coat, baggage, inventory and training stations along the port aisle.
        if (P.Y==-166) return R==1 || R==2 || R==3 || R==4 || R==7 || R==9;
        if (P.Y==130) return R>=3 && R<=9;
        return R==8 && P.Y==193; // Tara's bag
    }
}

void APHGameMode::LoadPassengers()
{
    for (int I=0; I<Bodies+Faces; ++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Characters/Passengers/SM_%s%d"),
            I<Bodies ? TEXT("Seat") : TEXT("Head"),I<Bodies ? I : I-Bodies);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(*Path);
        Modules.Add(Mesh.Object);
    }
    for (const TCHAR* Name : {TEXT("Leela"),TEXT("Joseph"),TEXT("Faiz"),TEXT("Arjun"),TEXT("Meera")})
    {
        ConstructorHelpers::FObjectFinder<USkeletalMesh> Mesh(*FString::Printf(TEXT("/Game/Characters/Cabin/SK_%s"),Name));
        Roles.Add(Name,Mesh.Object);
    }
    for (const TCHAR* Name : {TEXT("Arjun_Idle"),TEXT("Meera_Idle"),TEXT("Arjun_Walk"),TEXT("Meera_Walk")})
    {
        ConstructorHelpers::FObjectFinder<UAnimSequence> Clip(*FString::Printf(TEXT("/Game/Characters/Cabin/A_%s"),Name));
        Motions.Add(Name,Clip.Object);
    }
}

USkeletalMeshComponent* APHGameMode::AddRole(AActor* Rig,FName Name,FVector Point,double Yaw,bool Walking)
{
    auto* Mesh=NewObject<USkeletalMeshComponent>(Rig);
    Mesh->SetupAttachment(Rig->GetRootComponent());
    Mesh->SetRelativeLocationAndRotation(Point,FRotator(0,Yaw,0));
    Mesh->SetSkeletalMesh(Roles.FindChecked(Name));
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
    Mesh->RegisterComponent();
    const bool Female=Name==TEXT("Leela") || Name==TEXT("Meera");
    const FName Clip=Walking ? (Female ? TEXT("Meera_Walk") : TEXT("Arjun_Walk"))
                            : (Female ? TEXT("Meera_Idle") : TEXT("Arjun_Idle"));
    Mesh->PlayAnimation(Motions.FindChecked(Clip),true);
    Mesh->SetPosition(Female ? .37f : Name==TEXT("Joseph") ? .71f : .05f,false);
    if (Walking)
    {
        // Swap outerwear on both extras so neither wears the marshal's uniform.
        for (int I=0; I<Mesh->GetNumMaterials(); ++I)
        {
            auto* M=Mesh->GetMaterial(I);
            if (M && (M->GetName()==TEXT("Arjun_343e49") || M->GetName()==TEXT("Meera_a94629")))
            {
                for (const auto& Slot : Roles.FindChecked(Female ? TEXT("Arjun") : TEXT("Meera"))->GetMaterials())
                    if (Slot.MaterialInterface && Slot.MaterialInterface->GetName()==(Female ? TEXT("Arjun_eee8dc") : TEXT("Meera_a94629")))
                        Mesh->SetMaterial(I,Slot.MaterialInterface);
            }
        }
    }
    return Mesh;
}

void APHGameMode::SetGuardGait(USkeletalMeshComponent* Guard,float Speed,bool ChangeClip) const
{
    const bool Moving=Speed>0;
    if (ChangeClip) Guard->PlayAnimation(Motions.FindChecked(Moving ? TEXT("Arjun_Walk") : TEXT("Arjun_Idle")),true);
    Guard->SetPlayRate(Moving ? Speed/100.34f : 1.f);
}

void APHGameMode::FillSeats(AActor* Rig,const TArray<FVector>& Seats)
{
    TArray<UInstancedStaticMeshComponent*> Batches;
    for (auto Mesh : Modules)
    {
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(Rig);
        Batch->SetupAttachment(Rig->GetRootComponent());
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetStaticMesh(Mesh);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetNumCustomDataFloats(3);
        Batch->ComponentTags.Add(TEXT("Passenger"));
        Batches.Add(Batch);
    }

    constexpr uint32 Palette[]={0x804263,0x828c85,0x525379,0x704f41,0x326351,0xb46b4e,
        0x9e8291,0xa3adb8,0x496482,0x47434c,0x836898,0xeee0d2};
    FRandomStream Rand(4719);
    int LastFace=-1,LastBody=-1,LastTint=-1;
    auto Different=[&](int& Last,int Count)
    {
        const int Pick=Rand.RandRange(0,Count-2);
        Last=Pick+(Last>=0 && Pick>=Last);
        return Last;
    };
    for (const auto& Seat : Seats)
    {
        if (Reserved(Seat) || Rand.FRand()>.62f) continue;
        const int Body=Different(LastBody,Bodies);
        const int Face=Different(LastFace,Faces);
        const auto Tint=FLinearColor::FromSRGBColor(FColor(0xff000000|Palette[Different(LastTint,UE_ARRAY_COUNT(Palette))]));
        const FVector Scale(Rand.FRandRange(.96f,1.f),Rand.FRandRange(.93f,1.f),Rand.FRandRange(.99f,1.04f));
        auto Add=[&](int Part,const FTransform& Pose)
        {
            auto* Batch=Batches[Part];
            const int I=Batch->AddInstance(Pose);
            Batch->SetCustomDataValue(I,0,Tint.R,false);
            Batch->SetCustomDataValue(I,1,Tint.G,false);
            Batch->SetCustomDataValue(I,2,Tint.B,false);
            return I;
        };
        Add(Body,FTransform(FQuat::Identity,Seat,Scale));
        const FRotator Look(Body==2 ? -23.f : Rand.FRandRange(-12.f,3.f),Rand.FRandRange(-16.f,16.f),0);
        const FTransform Rest(Look,Seat+FVector(0,0,133*Scale.Z),Scale);
        const int Index=Add(Bodies+Face,Rest);
        Heads.Add(FGlance{Batches[Bodies+Face],Index,Rest,static_cast<float>(Rand.FRandRange(0.,60.))});
    }
    for (auto* Batch : Batches) Batch->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("PHCrowd %d passengers across %d seats in %d batches"),Heads.Num(),Seats.Num(),Batches.Num());
    GetWorldTimerManager().SetTimer(GlanceTimer,this,&APHGameMode::Glance,.08f,true);
}

void APHGameMode::Glance()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->GetPawn()) return;
    const FVector Origin=PC->GetPawn()->GetActorLocation();
    TArray<UInstancedStaticMeshComponent*,TInlineAllocator<Faces>> Dirty;
    for (auto& H : Heads)
    {
        auto* Batch=H.Batch.Get();
        if (!Batch) continue;
        const double Weight=FMath::Clamp((560.-FVector::Distance(Origin,H.Rest.GetLocation()))/220.,0.,1.);
        if (!H.Moving && !Weight) continue;
        H.Moving=Weight>0;
        const double T=GetWorld()->GetTimeSeconds()+H.Offset;
        FTransform Pose=H.Rest;
        Pose.SetRotation(H.Rest.GetRotation()*FRotator(2*Weight*FMath::Sin(T*1.3),
            9*Weight*FMath::Sin(.76*T)*FMath::Sin(.31*T),0).Quaternion());
        Batch->UpdateInstanceTransform(H.Index,Pose,false,false,true);
        Dirty.AddUnique(Batch);
    }
    for (auto* Batch : Dirty) Batch->MarkRenderStateDirty();
}
