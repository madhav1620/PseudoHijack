#include "World/PHRowEight.h"
#include "World/PHCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    const FVector BottleStart(1306,-116,5);
    constexpr float RollDuration=4.4f;
}

float FPHRowEight::WalkWindow() const
{
    if (Beat!=EPHBeat::Approach || bGroup || bRight || Window>0 || Pawn->IsCrouched()) return 0;
    return Patrol.Opening();
}

void FPHRowEight::BuildBottle(AActor* Rig)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Root=[Rig]()
    {
        auto* C=NewObject<USceneComponent>(Rig);
        C->SetupAttachment(Rig->GetRootComponent());
        C->RegisterComponent();
        return C;
    };
    auto Part=[&](USceneComponent* Parent,UStaticMesh* Shape,FVector Offset,FVector Size,uint32 Color)
    {
        auto* C=NewObject<UStaticMeshComponent>(Rig);
        C->SetupAttachment(Parent);
        C->SetStaticMesh(Shape);
        C->SetRelativeLocation(Offset);
        C->SetRelativeScale3D(Size/100.);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->SetCastShadow(false);
        C->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(Color|0xff000000)));
        C->RegisterComponent();
    };
    BottleMesh=Root();
    Part(BottleMesh.Get(),Ball,{0,0,0},{29,9,9},0x58cee6);
    Part(BottleMesh.Get(),Ball,{0,0,0},{12,9.6,9.6},0xe8ffff);
    Part(BottleMesh.Get(),Cube,{14,0,0},{6,4,4},0x2d83ad);
    Part(BottleMesh.Get(),Cube,{17,0,0},{3,5,5},0xf47445);
    Water=Root();
    Water->SetRelativeLocation({1312,505,1.1});
    Part(Water.Get(),Ball,{0,0,0},{105,61,.45},0x357597);
    Part(Water.Get(),Ball,{35,-19,0},{60,39,.32},0x357597);
    Part(Water.Get(),Ball,{-14,-18,.21},{28,2,.16},0x9acfe1);
    for (int I=0; I<2; ++I)
    {
        Bags[I]=Root();
        Part(Bags[I].Get(),Cube,{0,0,0},{36,24,29},I ? 0x834639 : 0x536f69);
        Part(Bags[I].Get(),Cube,{0,0,16},{12,4,6},0x202433);
        Part(Bags[I].Get(),Cube,{0,-12,0},{6,2,29},0x212741);
    }
}

void FPHRowEight::ResetBottle()
{
    Bottle=EPHBottle::Ready;
    RollTime=SpillAge=0;
    BottleMesh->SetRelativeLocationAndRotation(BottleStart,FRotator::ZeroRotator);
    BottleMesh->SetVisibility(true,true);
    Water->SetVisibility(false,true);
    for (int I=0; I<2; ++I) Bags[I]->SetRelativeLocation({1300.+130*I,536,16});
}

bool FPHRowEight::CanCatch() const
{
    return Beat==EPHBeat::Approach && Bottle==EPHBottle::Rolling && !bGroup &&
        FVector::Dist2D(Pawn->GetActorLocation(),BottleMesh->GetComponentLocation())<132;
}

void FPHRowEight::CatchBottle()
{
    if (!CanCatch()) return;
    Bottle=EPHBottle::Caught;
    BottleMesh->SetVisibility(false,true);
}

void FPHRowEight::TickBottle(float Dt)
{
    if (Bottle==EPHBottle::Ready && Patrol.Opening()>0 && !bGroup && !bRight &&
        FVector::Dist2D(Pawn->GetActorLocation(),BottleStart)<165)
        Bottle=EPHBottle::Rolling;
    if (Bottle==EPHBottle::Rolling)
    {
        RollTime=FMath::Min(RollTime+Dt,RollDuration);
        const double Distance=44*RollTime+23*RollTime*RollTime;
        BottleMesh->SetRelativeLocationAndRotation(BottleStart+FVector(0,Distance,0),
            FRotator(0,0,FMath::RadiansToDegrees(Distance/4.5)));
        if (RollTime<RollDuration) return;
        Bottle=EPHBottle::Spilled;
        Water->SetVisibility(true,true);
        const FVector Eye=Patrol.Position+FVector(0,0,159);
        const FVector Point=BottleMesh->GetComponentLocation();
        if (FPHPerception::InView(Eye,FRotator(0,Patrol.Yaw,0).Vector(),Point) &&
            FPHPerception::Clear(Pawn->GetWorld(),Pawn,Eye,Point))
            Patrol.CheckSpill();
    }
    if (Bottle!=EPHBottle::Spilled) return;
    SpillAge+=Dt;
    const double Spread=FMath::SmoothStep(0.,1.2,double(SpillAge));
    Water->SetRelativeScale3D({Spread,Spread,1});
    // Lift luggage at the edge of the right bank. Leave the lane centre traversable.
    for (int I=0; I<2; ++I)
    {
        const double Time=SpillAge-I*.23;
        const double Lift=FMath::SmoothStep(0.,.55,Time)*(1-FMath::SmoothStep(3.2,4.3,Time));
        Bags[I]->SetRelativeLocation({1300.+130*I,536-32*Lift,16+57*Lift});
    }
}
