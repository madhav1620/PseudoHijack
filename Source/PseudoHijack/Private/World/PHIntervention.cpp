#include "World/PHIntervention.h"
#include "World/PHInteractable.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    constexpr double RescueLineX = 2620, LeadY = 355, ThreatY = 553;

    constexpr uint32 RescueInk=0x172236, Skin=0xaf7655, Hair=0x271e20;
}

void FPHIntervention::Build(AActor* Rig)
{
    auto Station=[&](FName Id,double Y)
    {
        auto* T=NewObject<UPHInteractable>(Rig);
        T->SetupAttachment(Rig->GetRootComponent());
        T->SetRelativeLocation({RescueLineX-33,Y,116});
        T->Kind=EPHInteraction::Intervention;
        T->Id=Id;
        T->ReachCm=130;
        T->RegisterComponent();
        return T;
    };
    Lead=Station(TEXT("Drill.Leela"),LeadY);
    Threat=Station(TEXT("Drill.Faiz"),ThreatY);
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Part=[&](uint32 Color,bool Barrier=false)
    {
        auto* M=NewObject<UStaticMeshComponent>(Rig);
        M->SetupAttachment(Rig->GetRootComponent());
        M->SetStaticMesh(Barrier ? Box : Ball);
        M->SetCanEverAffectNavigation(false);
        M->SetCollisionProfileName(Barrier ? TEXT("BlockAll") : TEXT("NoCollision"));
        M->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(Color|0xff000000)));
        M->RegisterComponent();
        return M;
    };
    // Low platform keeps the player clear of the moving figures and the public crossover open.
    auto* Base=Part(RescueInk,true);
    Base->SetRelativeLocation({RescueLineX+9,454,13});
    Base->SetRelativeScale3D({.91,2.85,.26});
    for (uint32 Shirt : {0x148f91u,0xe6ab51u,0xa53b36u})
    {
        for (uint32 Tint : {Shirt,Skin,Hair,RescueInk}) Parts.Add(Part(Tint));
        for (int Side=0; Side<2; ++Side)
            for (uint32 Tint : {RescueInk,RescueInk,Shirt,Skin,Skin}) Parts.Add(Part(Tint));
    }
    Parts.Add(Part(0x99b5c9));
    // A fixed galley shield leaves room to walk around either end of the counter.
    auto BoxPart=[&](uint32 Tint,FVector At,FVector Size,bool Solid=false)
    {
        auto* Mesh=Part(Tint,Solid);
        Mesh->SetStaticMesh(Box);
        Mesh->SetRelativeLocation(At);
        Mesh->SetRelativeScale3D(Size/100.);
        return Mesh;
    };
    BoxPart(RescueInk,{2425,450,63},{34,94,126},true);
    BoxPart(0x70869d,{2425,450,125},{36,96,4});
    for (double Z : {34.,71.,108.})
    {
        BoxPart(0x354d65,{2407,450,Z-10},{2,85,33});
        BoxPart(0xc4d4df,{2405,450,Z},{3,24,3});
    }
    BoxPart(0xe69a10,{2405,450,120},{2,87,4});
    Slide=BoxPart(0x242732,FVector::ZeroVector,{24,4,5});
    Grip=BoxPart(0x151622,FVector::ZeroVector,{6,4,12});
    Reset();
}

FVector FPHIntervention::BracePoint() const
{
    const double Down=FMath::SmoothStep(.32,.82,double(Progress()));
    return {RescueLineX-26,ThreatY,128-39*Down};
}

void FPHIntervention::Pose(double Alpha)
{
    // Each figure uses the same torso, head, hair, hips and two sets of paired limbs.
    int32 Index=0;
    auto Place=[&](FVector P,FVector Size,FRotator R=FRotator::ZeroRotator)
    {
        if (auto* Mesh=Parts[Index++].Get())
            Mesh->SetRelativeTransform(FTransform(R,P,Size/100.));
    };
    auto Bone=[&](FVector A,FVector B,double Width)
    {
        Place((A+B)*.5,{Width,Width,(A-B).Size()+Width*.7},FRotationMatrix::MakeFromZ(B-A).Rotator());
    };
    const bool Peaceful=Selected==EPHDecision::Talk && Outcome==EPHResult::BothAlive;
    const bool HandsUp=Release.Hands==EPHCue::Signalled;
    const bool Guided=Release.Passenger==EPHCue::Signalled;
    const double Raise=Peaceful ? FMath::SmoothStep(.30,.50,Alpha)*(1-FMath::SmoothStep(.60,.88,Alpha)) : 0.;
    FVector WeaponHand=FVector::ZeroVector;
    const double ReleaseAlpha=FMath::SmoothStep(.12,.38,Alpha);
    const double Kneel=FMath::SmoothStep(.32,.82,Alpha);
    const double Walk=Peaceful ? FMath::SmoothStep(.54,1.,Alpha) : FMath::SmoothStep(.33,1.,Alpha);
    for (int Figure=0; Figure<3; ++Figure)
    {
        const bool Person=Figure==1, Faiz=Figure==2;
        const double Down=Faiz ? Kneel : 0.;
        const double Step=Person ? FMath::Sin(Walk*2*PI) : 0.;
        const FVector Origin(RescueLineX,Faiz ? ThreatY : Person ? 496-80*Walk : LeadY,26);
        const FVector Hip=Origin+FVector(0,0,88-39*Down);
        const FVector Shoulder=Hip+FVector(-6*Down,0,46);
        const FVector Head=Shoulder+FVector(-3,0,24);
        Place((Hip+Shoulder)*.5,{32,46,67});
        Place(Head,{24,21,30});
        Place(Head+FVector(3,0,8),{23,23,18});
        Place(Hip,{29,37,24});
        for (int S : {-1,1})
        {
            const FVector Knee=Origin+FVector(-5-22*Down,S*11.+Step*S*6,47-13*Down);
            const FVector Foot=Origin+FVector(20*Down,S*12.+Step*S*14,7+FMath::Max(0.,Step*S*6));
            Bone(Hip+FVector(0,S*10.,0),Knee,18);
            Bone(Knee,Foot,14);
            const FVector Arm=Shoulder+FVector(0,S*20.,0);
            FVector Hand=Arm+FVector(-9,0,-52);
            if (Faiz)
            {
                const FVector Start=S<0 ? Arm+FVector(-17,-41,0) : Hand;
                Hand=FMath::Lerp(Start,Hip+FVector(-26,S*5.,14),ReleaseAlpha);
                Hand=FMath::Lerp(Hand,Arm+FVector(-9,S*17.,HandsUp ? 32. : 9.),Raise);
                if (S>0) WeaponHand=Arm+FVector(-28,6,-12);
                if (S>0) Hand=FMath::Lerp(WeaponHand,Hand,FMath::SmoothStep(.09,.28,Alpha));
            }
            else if (Person && Peaceful && S<0)
            {
                Hand+=FVector(-13,0,22*(1-Walk));
                if (!Guided) Hand+=FVector(-12,0,64)*FMath::SmoothStep(.85,.93,Alpha)*(1-FMath::SmoothStep(.93,1.,Alpha));
            }
            else if (Figure==0 && S>0)
                Hand+=FVector(-12,27,41)*(Phase==EPHDrill::Ready ? 1. : Walk);
            else if (Person) Hand+=FVector(-13,0,22*(1-Walk));
            const FVector Elbow=(Arm+Hand)*.5+FVector(9,S*5.,-3);
            Bone(Arm,Elbow,13);
            Bone(Elbow,Hand,10);
            Place(Hand,{11,10,12});
        }
    }
    Place({RescueLineX-26,ThreatY,128-39*Kneel},{12,23,7});
    Parts.Last()->SetVisibility(Kneel>.8 && Raise<.1);
    const double Drop=FMath::SmoothStep(.09,.27,Alpha);
    const FVector At=FMath::Lerp(WeaponHand,FVector(2606,598,30),Drop);
    const FRotator Angle(0,Drop*58,Drop*90);
    Slide->SetRelativeLocationAndRotation(At+Angle.RotateVector({-6,0,6}),Angle);
    Grip->SetRelativeLocationAndRotation(At,Angle);
    const bool Visible=InScene() || Phase==EPHDrill::Restraining || Phase==EPHDrill::Ready;
    Slide->SetVisibility(Visible && Phase!=EPHDrill::Debrief);
    Grip->SetVisibility(Slide->IsVisible());
}

const TCHAR* FPHIntervention::Objective() const
{
    switch (Phase)
    {
    case EPHDrill::Waiting: return TEXT("Signal Leela in teal");
    case EPHDrill::Ready: return TEXT("Aisle clear  /  Approach Faiz");
    case EPHDrill::Restraining: return TEXT("Passenger moving to safety");
    case EPHDrill::Handoff: return TEXT("Confirm with Leela");
    default: return TEXT("Passenger safe  /  Faiz alive");
    }
}

void FPHIntervention::Refresh()
{
    if (!Lead.IsValid() || !Threat.IsValid()) return;
    Lead->bAvailable=!InScene() && Phase!=EPHDrill::Ready && Phase!=EPHDrill::Restraining;
    Threat->bAvailable=Phase==EPHDrill::Waiting || Phase==EPHDrill::Ready;
    Lead->Prompt=FText::FromString(Phase==EPHDrill::Safe ? TEXT("Replay drill") :
        Phase==EPHDrill::Handoff ? TEXT("Confirm handoff") : TEXT("Signal Leela"));
    Threat->Prompt=FText::FromString(Phase==EPHDrill::Ready ? TEXT("Intervene") : TEXT("Check aisle"));
    Pose(Restrained() ? 1. : 0.);
}

void FPHIntervention::Reset()
{
    Release={};
    Phase=EPHDrill::Waiting;
    Selected=EPHDecision::None;
    Outcome=EPHResult::Pending;
    Elapsed=0;
    if (Lead.IsValid()) Lead->bUsed=false;
    if (Threat.IsValid()) Threat->bUsed=false;
    Refresh();
}

bool FPHIntervention::Use(UPHInteractable* Target,FString& Notice)
{
    if (!Target || !Target->bAvailable) return false;
    if (Target==Threat.Get() && Phase==EPHDrill::Waiting)
    {
        Notice=TEXT("Unsafe to intervene. Signal Leela on the left first.");
        return false;
    }
    if (Target==Lead.Get() && Phase==EPHDrill::Waiting)
    {
        Phase=EPHDrill::Ready;
        Notice=TEXT("Leela   /   The aisle is clear. I'll take the passenger.");
    }
    else if (Target==Threat.Get() && Phase==EPHDrill::Ready)
    {
        Phase=EPHDrill::Restraining;
        Notice=TEXT("Arjun   /   Let go. Stay with me, Faiz.");
    }
    else if (Target==Lead.Get() && Phase==EPHDrill::Handoff)
    {
        Phase=EPHDrill::Safe;
        Notice=TEXT("Leela   /   The passenger is safe. Faiz is alive and restrained.");
    }
    else if (Target==Lead.Get() && Phase==EPHDrill::Safe)
    {
        Reset();
        Notice=TEXT("Drill reset. Signal Leela when ready.");
    }
    else return false;
    Refresh();
    return true;
}

void FPHIntervention::Update(float Seconds,FVector Player)
{
    if (Phase==EPHDrill::Ready && (Player.X<2180 || Player.Y<160)) Reset();
    if (Phase==EPHDrill::Surrender)
    {
        Release.Advance(Seconds);
        const float Alpha=Release.Time/(2*FPHReleaseCues::Beat);
        if (Alpha<1) Pose(Alpha);
        else
        {
            Phase=EPHDrill::Debrief;
            Refresh();
        }
        return;
    }
    if (Phase==EPHDrill::Cutaway)
    {
        Elapsed+=Seconds;
        if (Elapsed>=1.4f)
        {
            Phase=EPHDrill::Debrief;
            Refresh();
        }
        return;
    }
    if (Phase!=EPHDrill::Restraining) return;
    Elapsed+=Seconds;
    if (Progress()<1) Pose(Progress());
    else
    {
        Phase=EPHDrill::Handoff;
        Refresh();
    }
}
