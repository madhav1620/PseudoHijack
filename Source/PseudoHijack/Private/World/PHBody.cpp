#include "World/PHCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "World/PHCameraArm.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // Rounded centimetre offsets from the right side of Walking.fbx. Opposite limb is half a cycle later.
    struct FStep { float Bob, Foot, Lift, Hand, Wrist, Sway; };
    constexpr FStep Steps[] = {
    {2,-2,0,-4,0,0},{2,-13,1,9,5,0},{1,-24,2,21,9,0},{-1,-35,4,29,11,0},
    {-4,-45,7,30,11,1},{-4,-49,11,26,10,2},{-3,-44,14,19,7,3},{1,-29,14,8,4,3},
    {3,-8,9,-2,1,4},{2,15,4,-11,0,4},{0,36,4,-19,-2,4},{-3,42,4,-24,-4,4},
    {-5,35,1,-26,-5,3},{-4,25,0,-23,-5,1},{-1,13,0,-16,-3,1}
    };
    float Sample(float Phase, float FStep::* Field)
    {
        float Frame = FMath::Frac(Phase)*UE_ARRAY_COUNT(Steps);
        int32 I = int32(Frame)%UE_ARRAY_COUNT(Steps);
        return FMath::Lerp(Steps[I].*Field,Steps[(I+1)%UE_ARRAY_COUNT(Steps)].*Field,FMath::Frac(Frame));
    }
}

void APHCharacter::CreateBody()
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Paint(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    for (int I=0; I<24; ++I)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Rig%02d"),I));
        Part->SetupAttachment(RootComponent);
        Part->SetStaticMesh(I==6 ? Box.Object : Ball.Object);
        Part->SetMaterial(0,Paint.Object);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Parts.Add(Part);
    }
}

void APHCharacter::Animate(float Dt)
{
    constexpr uint32 Ink=0x111827, Coat=0x343945, Skin=0xb07553, Hair=0x211a1d, Shoe=0x171924;
    constexpr uint32 Colors[] = {Ink,Coat,Coat,Skin,Skin,Hair,Ink,0x751f27,
        Ink,Ink,Shoe,Coat,Coat,Skin,Skin,Hair,Ink,Ink,Shoe,Coat,Coat,Skin,Skin,Hair};
    if (!Cast<UMaterialInstanceDynamic>(Parts[0]->GetMaterial(0)))
    {
        for (int I=0; I<Parts.Num(); ++I)
        {
            auto* M = Parts[I]->CreateDynamicMaterialInstance(0);
            M->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(Colors[I]|0xff000000)));
        }
    }
    const int32 Fabric = (Outfit.bTee ? 1 : 0) + (Outfit.bApron ? 2 : 0);
    if (LastFabric != Fabric)
    {
        LastFabric = Fabric;
        for (int I : {1,2,7,11,12,19,20})
        {
            uint32 Tint = Outfit.bTee ? 0xece1c7 : Coat;
            if (I==7) Tint = Outfit.bApron ? 0xffbb45 : 0x751f27;
            if (Outfit.bTee && (I==12 || I==20)) Tint = Skin;
            if (Outfit.bApron && I==1) Tint = 0x00a6ab;
            CastChecked<UMaterialInstanceDynamic>(Parts[I]->GetMaterial(0))->SetVectorParameterValue(
                TEXT("Color"),FLinearColor::FromSRGBColor(FColor(Tint|0xff000000)));
        }
    }
    auto Place = [this](int I, FVector P, FVector Size, FRotator R=FRotator::ZeroRotator)
    {
        P.Z -= GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        Parts[I]->SetRelativeTransform(FTransform(R,P,Size/100.));
    };
    auto Bone = [&](int I, FVector A, FVector B, double Width)
    {
        Place(I,(A+B)*0.5,{Width,Width,(A-B).Size()+Width*0.65},FRotationMatrix::MakeFromZ(B-A).Rotator());
    };
    const float Speed = GetVelocity().Size2D();
    const float Walk = FMath::Min(1.f,Speed/100);
    const float Fast = FMath::Clamp((Speed-158)/202,0.f,1.f);
    Stride = FMath::Frac(Stride+Dt*Speed/(165+Fast*50));
    Reach = FMath::Max(0.f,Reach-Dt);
    const float Tuck = Vaulting() ? FMath::Sin(PI*VaultTime) : 0.f;
    Lean = FMath::FInterpTo(Lean,bIsCrouched ? 1.f : 0.f,Dt,14);
    const double Low = FMath::Max(Lean,Tuck);
    const double Bend = Low*23+Fast*10;
    const double Bob = Sample(Stride,&FStep::Bob)*Walk;
    const FVector Hip(-Low*9,(Sample(Stride,&FStep::Sway)-2)*Walk,94+Bob-37*Low);
    const FVector Chest = Hip+FVector(Bend,0,45-11*Low);
    const FVector Head = Chest+FVector(4+Bend*0.45,0,24-6*Low);
    Place(0,Hip,{27,36,24});
    Place(1,(Hip+Chest)*0.5,{30,40,66},FRotator(-Bend,0,0));
    Place(2,Chest-FVector(0,0,5),{27,51,24});
    Bone(3,Chest,Head,14);
    Place(4,Head,{22,18,27});
    Place(5,Head+FVector(-3,0,5),{22,20,21});
    Place(6,Hip+FVector(0,0,4),{24,31,5});
    Place(7,Chest+FVector(-2,0,4),{22,26,10});
    for (int S : {-1,1})
    {
        const int I = S<0 ? 8 : 16;
        const float Phase = Stride + (S<0 ? 0.5f : 0.f);
        auto Offset = [&](float FStep::* Field) {return Sample(Phase,Field)*Walk;};
        FVector Foot(Offset(&FStep::Foot)*(0.88-Low*0.35)+S*5+S*20*Tuck,S*11,9+Offset(&FStep::Lift)*(1+Fast)+10*Tuck);
        const FVector Thigh = Hip+FVector(0,S*10,0);
        const FVector Leg = Thigh-Foot;
        const double Flex = FMath::Sqrt(FMath::Max(12.,43.*43.-Leg.SizeSquared()*0.25));
        const FVector Knee = (Thigh+Foot)*0.5+FVector(Leg.Z,0,-Leg.X).GetSafeNormal()*Flex;
        Bone(I,Thigh,Knee,19);
        Bone(I+1,Knee,Foot,15);
        Place(I+2,Foot+FVector(7,0,-3),{30,14,13});
        FVector Shoulder = Chest+FVector(0,S*22,-3);
        FVector Hand = Shoulder+FVector(Offset(&FStep::Hand)+Low*25+Fast*13, S*4,-53+Offset(&FStep::Wrist)+Low*29+Fast*19);
        if (S>0 && Reach>0) Hand += FVector(44,0,36)*FMath::Sin(Reach*PI/0.6);
        FVector Elbow = (Hand+Shoulder)*0.5 + FVector(-9-Fast*10-Low*10,S*4,-4);
        Bone(I+3,Shoulder,Elbow,15);
        Bone(I+4,Elbow,Hand,12);
        Place(I+5,Hand,{10,9,14});
        Place(I+6,Head+FVector(-1,S*9,0),{5,4,7});
        Place(I+7,Head+FVector(-5,S*7,4),{12,6,12});
    }
    Boom->TargetOffset.Z = 52-10*Lean-50*Tuck;
}
