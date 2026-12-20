#include "World/PHCharacter.h"
#include "World/PHCameraArm.h"
#include "World/PHLocomotion.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    enum EClip { Idle, Walk, Jog, LowIdle, LowWalk, Left, Right, ClipCount };
    // Centimetres per complete stride, from ArtSource/Retarget/report.json.
    constexpr float WalkLength = 100.34f * 40 / 30;
    constexpr float JogLength = 614.03f * 28 / 30;
    constexpr float LowLength = 61.22f * 2;
}

void APHCharacter::CreateBody()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> Body(TEXT("/Game/Characters/Cabin/SK_Arjun"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ivory(TEXT("/Game/Characters/Cabin/Arjun_eee8dc"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Teal(TEXT("/Game/Characters/Cabin/Leela_12abac"));
    Tee = Ivory.Object;
    Apron = Teal.Object;
    auto* Visual = GetMesh();
    Visual->SetSkeletalMesh(Body.Object);
    Visual->SetRelativeLocation(FVector(0,0,-90));
    Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Visual->SetGenerateOverlapEvents(false);
    Visual->SetCanEverAffectNavigation(false);
    Visual->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

    for (int32 I=0; I<Visual->GetNumMaterials(); ++I)
    {
        auto* Material = Visual->GetMaterial(I);
        if (Material && Material->GetName() == TEXT("Arjun_343e49"))
        {
            Shirt = Material;
            ShirtSlot = I;
            break;
        }
    }
    for (const TCHAR* Name : {TEXT("Idle"),TEXT("Walk"),TEXT("Jog"),TEXT("CrouchIdle"),
                               TEXT("CrouchWalk"),TEXT("TurnLeft90"),TEXT("TurnRight90")})
    {
        ConstructorHelpers::FObjectFinder<UAnimSequence> Asset(
            *FString::Printf(TEXT("/Game/Characters/Cabin/A_Arjun_%s"),Name));
        Clips.Add(Asset.Object);
    }
    Visual->SetAnimInstanceClass(UPHLocomotion::StaticClass());
}

void APHCharacter::Animate(float Dt)
{
    const int32 Fabric = (Outfit.bTee ? 1 : 0) + (Outfit.bApron ? 2 : 0);
    if (LastFabric != Fabric && ShirtSlot != INDEX_NONE)
    {
        LastFabric = Fabric;
        GetMesh()->SetMaterial(ShirtSlot,Outfit.bApron ? Apron.Get() : (Outfit.bTee ? Tee.Get() : Shirt.Get()));
    }
    IdleTime = FMath::Fmod(IdleTime+Dt,110.f);
    Reach = FMath::Max(0.f,Reach-Dt);
    const float Speed = GetVelocity().Size2D();
    const float Tuck = Vaulting() ? FMath::Sin(PI*VaultTime) : 0.f;
    const auto Ease = [Dt](float Current, float Target, float Duration)
    {
        return FMath::FInterpConstantTo(Current,Target,Dt,1.f/Duration);
    };
    Lean = Ease(Lean,bIsCrouched ? 1.f : 0.f,.2f);
    CoverAlpha = Ease(CoverAlpha,bCover ? 1.f : 0.f,.18f);
    MoveAlpha = Ease(MoveAlpha,FMath::Clamp(Speed/38.f,0.f,1.f),.13f);
    RunAlpha = Ease(RunAlpha,FMath::SmoothStep(165.f,325.f,Speed),.15f);
    const float Length = FMath::Lerp(FMath::Lerp(WalkLength,JogLength,RunAlpha),LowLength,Lean);
    Stride = FMath::Frac(Stride+Dt*Speed/Length);
    Boom->TargetOffset.Z = 52-10*Lean-50*Tuck;

    // Free look is independent of collision and interaction facing. Turn the visual
    // body in quarter steps only after settling, then follow movement in world space.
    const float Yaw = GetActorRotation().Yaw;
    const float View = GetControlRotation().Yaw;
    const bool CanTurn = !bTaraView && !Vaulting() && !bCover && !bIsCrouched &&
                         !Mission.Locked() && Speed<2 && Reach<=0;
    StillTime = CanTurn ? StillTime+Dt : 0;
    if (StillTime>.18f && TurnAngle==0)
    {
        const float Delta = FMath::FindDeltaAngleDegrees(Yaw+BodyOffset,View);
        if (FMath::Abs(Delta)>78)
        {
            TurnStart = BodyOffset;
            TurnAngle = FMath::Sign(Delta)*90;
            bLeftPivot = TurnAngle<0;
            TurnTime = 0;
        }
    }
    if (!CanTurn)
    {
        TurnAngle = 0;
        if (!FMath::IsNearlyZero(BodyOffset))
        {
            BodyOffset += FMath::FindDeltaAngleDegrees(Yaw,LastYaw);
            BodyOffset = FMath::FixedTurn(BodyOffset,0.f,Dt*540.f);
        }
    }
    else if (TurnAngle!=0)
    {
        TurnTime = FMath::Min(1.f,TurnTime+Dt);
        BodyOffset = TurnStart+TurnAngle*FMath::SmoothStep(0.f,1.f,TurnTime);
        if (TurnTime>=1) TurnAngle = 0;
    }
    LastYaw = Yaw;
    PivotWeight = Ease(PivotWeight,TurnAngle!=0 ? 1.f : 0.f,.11f);
    BodyOffset = FRotator::NormalizeAxis(BodyOffset);
    GetMesh()->SetRelativeRotation(FRotator(0,BodyOffset,0));
}

// Snapshot UObject state on the game thread. Only active clips are decompressed.
struct FPHLocomotionProxy final : FAnimInstanceProxy
{
    explicit FPHLocomotionProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}
    struct FSample { UAnimSequence* Clip; double Time; float Weight; };
    TArray<FSample,TInlineAllocator<6>> Samples;
    float Cover = 0, Reach = 0;
#if WITH_DEV_AUTOMATION_TESTS
    bool bMeasure = false;
    double Micros = 0;
    int32 Frames = 0, Loads = 0;
#endif

    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance,Dt);
        Samples.Reset();
        const auto* P = Cast<APHCharacter>(Instance->TryGetPawnOwner());
        if (!P || P->Clips.Num()!=ClipCount) return;
        auto Add = [&](EClip Index, float Weight, float Phase)
        {
            UAnimSequence* Asset = P->Clips[Index];
            if (Weight>.0001f && Asset)
                Samples.Add({Asset,double(Phase)*Asset->GetPlayLength(),Weight});
        };
        const float Tuck = P->Vaulting() ? FMath::Sin(PI*P->VaultTime) : 0.f;
        const float Low = FMath::Max(P->Lean,Tuck);
        const float Move = P->MoveAlpha;
        const float HighIdle = (1-Low)*(1-Move);
        Add(P->bLeftPivot ? Left : Right,HighIdle*P->PivotWeight,P->TurnTime);
        Add(Idle,HighIdle*(1-P->PivotWeight),FMath::Frac(P->IdleTime/2.5f));
        Add(Walk,(1-Low)*Move*(1-P->RunAlpha),P->Stride);
        Add(Jog,(1-Low)*Move*P->RunAlpha,P->Stride);
        Add(LowIdle,Low*(1-Move),FMath::Frac(P->IdleTime*30/88));
        Add(LowWalk,Low*Move,P->Stride);
        Cover = P->CoverAlpha;
        Reach = FMath::Sin(PI*P->Reach/.6f);
#if WITH_DEV_AUTOMATION_TESTS
        bMeasure = FParse::Param(FCommandLine::Get(),TEXT("PHMovementTest"));
#endif
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
#if WITH_DEV_AUTOMATION_TESTS
        const double Start = bMeasure ? FPlatformTime::Seconds() : 0;
#endif
        if (Samples.IsEmpty()) { Output.ResetToRefPose(); return true; }
        float Total = 0;
        for (const auto& S : Samples)
        {
            FPoseContext Other(Output);
            FAnimationPoseData Data(Total>0 ? Other : Output);
            S.Clip->GetAnimationPose(Data,FAnimExtractContext(S.Time));
            if (Total>0)
            {
                const float Alpha = S.Weight/(Total+S.Weight);
                for (auto I : Output.Pose.ForEachBoneIndex())
                    Output.Pose[I].BlendWith(Other.Pose[I],Alpha);
            }
            Total += S.Weight;
        }
        // Pitch around component Y so the arm and spine offsets survive bone roll.
        auto Pitch = [&](FName Name, float Degrees)
        {
            if (FMath::IsNearlyZero(Degrees)) return;
            const auto& Bones = Output.Pose.GetBoneContainer();
            auto I = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
            if (!I.IsValid()) return;
            FQuat Parent = FQuat::Identity;
            for (auto J=Bones.GetParentBoneIndex(I); J.IsValid(); J=Bones.GetParentBoneIndex(J))
                Parent = Output.Pose[J].GetRotation()*Parent;
            auto& Local = Output.Pose[I];
            Local.SetRotation((FQuat(Parent.UnrotateVector(FVector::RightVector),
                FMath::DegreesToRadians(Degrees))*Local.GetRotation()).GetNormalized());
        };
        Pitch(TEXT("spine_02"),10*Cover);
        Pitch(TEXT("upperarm_r"),-57*Reach);
#if WITH_DEV_AUTOMATION_TESTS
        if (bMeasure)
        {
            Micros += (FPlatformTime::Seconds()-Start)*1.e6;
            Loads += Samples.Num();
            if (++Frames%120==0)
                UE_LOG(LogTemp,Display,TEXT("PHMotion %d frames, %.2f clips, %.2f us/pose"),Frames,double(Loads)/Frames,Micros/Frames);
        }
#endif
        return true;
    }
};

FAnimInstanceProxy* UPHLocomotion::CreateAnimInstanceProxy() { return new FPHLocomotionProxy(this); }
void UPHLocomotion::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete static_cast<FPHLocomotionProxy*>(Proxy); }
