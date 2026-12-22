#include "World/PHGameMode.h"
#include "World/PHAisle.h"
#include "World/PHCharacter.h"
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

void APHGameMode::SetGait(USkeletalMeshComponent* Mesh,float Speed,bool ChangeClip,bool Female) const
{
    const bool Moving=Speed!=0;
    if (ChangeClip)
    {
        const FName Clip=Moving ? (Female ? TEXT("Meera_Walk") : TEXT("Arjun_Walk"))
                               : (Female ? TEXT("Meera_Idle") : TEXT("Arjun_Idle"));
        Mesh->PlayAnimation(Motions.FindChecked(Clip),true);
    }
    Mesh->SetPlayRate(Moving ? Speed/(Female ? 95.f : 100.34f) : 1.f);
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
        // The passenger in front of Faiz must be there for the crash cut.
        const bool Captive=Seat.X==9*Aisle::RowSpacing && Seat.Y==319;
        if (Reserved(Seat) || (Rand.FRand()>.62f && !Captive)) continue;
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
        const int BodyIndex=Add(Body,FTransform(FQuat::Identity,Seat,Scale));
        const FRotator Look(Body==2 ? -23.f : Rand.FRandRange(-12.f,3.f),Rand.FRandRange(-16.f,16.f),0);
        const FTransform Rest(Look,Seat+FVector(0,0,133*Scale.Z),Scale);
        const int Index=Add(Bodies+Face,Rest);
        Heads.Add(FGlance{Batches[Bodies+Face],Index,Rest,static_cast<float>(Rand.FRandRange(0.,60.)),
            Batches[Body],BodyIndex,Body});
    }
    for (auto* Batch : Batches) Batch->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("PHCrowd %d passengers across %d seats in %d batches"),Heads.Num(),Seats.Num(),Batches.Num());
    GetWorldTimerManager().SetTimer(GlanceTimer,this,&APHGameMode::Glance,.08f,true);
}

void APHGameMode::ResetPassengers()
{
    for (auto& H : Heads) H.Alarm=H.Attention=H.WatchYaw=H.Focus=0;
}

int32 APHGameMode::AlarmedSeats() const
{
    int32 Count=0;
    for (const auto& H : Heads) if (H.Alarm>0) ++Count;
    return Count;
}

void APHGameMode::StartlePassengers(const AActor* Player,FVector Source)
{
    for (auto& H : Heads)
    {
        const FVector Ear=H.Rest.GetLocation()+FVector(0,0,14);
        if (FVector::DistSquared(Source,Ear)<FMath::Square(480.) &&
            FPHPerception::Clear(GetWorld(),Player,Source,Ear))
        {
            H.Alarm=1.4f+FMath::Fmod(H.Offset,1.7f);
            H.Attention=0;
        }
    }
}

void APHGameMode::Glance()
{
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Player=PC ? Cast<APHCharacter>(PC->GetPawn()) : nullptr;
    if (!Player) return;
    const FVector Origin=Player->GetActorLocation();
    auto& M=Player->Mission;
    const bool Sprint=M.Beat==EPHBeat::Approach && !M.bGroup && M.Window<=0 && !Player->IsCrouched() &&
        Player->GetVelocity().Size2D()>APHCharacter::WalkSpeed+30;
    const FVector Chest=Origin+FVector(0,0,37);
    TArray<UInstancedStaticMeshComponent*,TInlineAllocator<Faces+Bodies>> Dirty;
    for (auto& H : Heads)
    {
        auto* Batch=H.Batch.Get();
        auto* Body=H.Body.Get();
        if (!Batch || !Body) continue;
        const FVector Neck=H.Rest.GetLocation();
        const double Distance=FVector::Distance(Origin,Neck);
        const double Weight=FMath::Clamp((560.-Distance)/220.,0.,1.);
        const float Previous=H.Flinch;
        H.Alarm=FMath::Max(0.f,H.Alarm-.08f);
        H.Flinch=FMath::FInterpConstantTo(Previous,H.Alarm>0 ? 1.f : 0.f,.08f,H.Alarm>0 ? 4.f : 1.5f);
        H.Attention=FMath::Max(0.f,H.Attention-.08f);
        if (!H.Moving && !Weight && !Previous && !H.Flinch) continue;
        H.Moving=Weight>0 || H.Flinch>0;
        const double T=GetWorld()->GetTimeSeconds()+H.Offset;
        const FVector Eye=Neck+FVector(5,0,14);
        if (Sprint && !H.Alarm && Distance<295 && Chest.X>=Eye.X &&
            FPHPerception::Clear(GetWorld(),Player,Eye,Chest))
        {
            H.Attention=1.2f;
            H.WatchYaw=FMath::Clamp(float((Chest-Eye).Rotation().Yaw),-60.f,60.f);
            M.WitnessSprint(Eye,Origin);
        }

        // Reading, resting, checking the aisle or watching the window.
        const double Cycle=.5+.5*FMath::Sin(T*.67);
        const double Side=Neck.Y<0 || (Neck.Y>200 && Neck.Y<400) ? 1. : -1.;
        const double Pitch=H.Routine==2 ? 16*FMath::Pow(Cycle,5.) : H.Routine==0 ? -12*Cycle : 2*FMath::Sin(T*1.3);
        const double Yaw=H.Routine==1 ? Side*28*Cycle : H.Routine==3 ? -Side*19*Cycle : 7*FMath::Sin(.76*T);
        H.Focus=FMath::FInterpConstantTo(H.Focus,H.Attention>0 ? 1.f : 0.f,.08f,3.f);
        const double Look=H.Focus*Weight;
        FRotator Facing=H.Rest.Rotator();
        Facing.Pitch=FMath::Lerp(Facing.Pitch+Weight*Pitch,-4.,Look)-25*H.Flinch;
        Facing.Yaw=FMath::Lerp(Facing.Yaw+Weight*Yaw,double(H.WatchYaw),Look);
        const FVector Floor(Neck.X,Neck.Y,0);
        const FQuat Brace=FRotator(-4*H.Flinch,0,0).Quaternion();
        if (Previous!=H.Flinch)
        {
            Body->UpdateInstanceTransform(H.BodyIndex,FTransform(Brace,Floor,H.Rest.GetScale3D()),false,false,true);
            Dirty.AddUnique(Body);
        }
        const FTransform Pose(Facing,Floor+Brace.RotateVector(Neck-Floor),H.Rest.GetScale3D());
        Batch->UpdateInstanceTransform(H.Index,Pose,false,false,true);
        Dirty.AddUnique(Batch);
    }
    for (auto* Batch : Dirty) Batch->MarkRenderStateDirty();
}
