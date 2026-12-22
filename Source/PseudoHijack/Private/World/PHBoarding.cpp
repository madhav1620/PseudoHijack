#include "World/PHRowEight.h"
#include "World/PHCharacter.h"

#include "World/PHAisle.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    constexpr double Row14=14*Aisle::RowSpacing;
    const FVector Desk(Row14,-87,102), Phone(2040,40,144);
    bool Beside(FVector P,double X) { return FMath::Abs(P.X-X)<115 && P.Y<70 && P.Y>-128; }
}

void FPHRowEight::DropBag(float Height)
{
    for (auto Part : BagParts)
        if (Part.IsValid()) Part->SetRelativeLocation(FVector(0,0,Height));
}

void FPHRowEight::BeginBoarding(AActor* Rig)
{
    Beat=EPHBeat::Boarding;
    Clock=0;
    Figures[Joseph]->SetRelativeLocationAndRotation({Row14-29,-90,0},FRotator(0,58,0));
    Figures[Crew]->SetRelativeLocationAndRotation({391,-92,0},FRotator(0,99,0));
    Figures[Faiz]->SetVisibility(false,true);
    BottleMesh->SetVisibility(false,true);
    ServiceTray->SetVisibility(false,true);
    Traveller->SetVisibility(true,true);
    const auto* CubePath=TEXT("/Engine/BasicShapes/Cube.Cube");
    auto* Cube=LoadObject<UStaticMesh>(nullptr,CubePath);
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Part=[&](USceneComponent* Parent,FVector Pos,FVector Size,uint32 Tint)
    {
        auto* C=NewObject<UStaticMeshComponent>(Rig);
        C->SetupAttachment(Parent);
        C->SetStaticMesh(Cube);
        C->SetRelativeLocation(Pos);
        C->SetAbsolute(false,false,true);
        C->SetRelativeScale3D(Size/100.);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetCanEverAffectNavigation(false);
        C->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(0xff000000|Tint)));
        C->RegisterComponent();
        return C;
    };
    auto Group=[&](FVector P)
    {
        auto* C=NewObject<USceneComponent>(Rig);
        C->SetupAttachment(Rig->GetRootComponent());
        C->SetRelativeLocation(P);
        C->RegisterComponent();
        return C;
    };
    PhoneRig=Group(Phone);
    Part(PhoneRig.Get(),{0,0,0},{1.4,8,16},0x152132);
    Part(PhoneRig.Get(),{.8,-2,5.5},{.45,2.7,3.6},0x536477);
    Part(PhoneRig.Get(),{1,-2,6},{.3,1.7,1.7},0x080f19);
    Part(PhoneRig.Get(),{-.8,0,0},{.3,7.4,15.1},0x879eaa);
    // Joseph's folio rests on a carry-on at the edge of the aisle.
    Packet=Group(Desk);
    Part(Packet.Get(),{0,0,-52},{37,30,96},0x26354a);
    Part(Packet.Get(),{0,0,-4},{38,31,3},0x536578);
    Part(Packet.Get(),{0,0,-2},{34,26,2.8},0x733e38);
    Part(Packet.Get(),{0,0,0},{31,23,1.4},0xe8e1c9);
    Part(Packet.Get(),{-11,0,1},{2,19,.35},0x405976);
    for (int I=0; I<6; ++I)
        Part(Packet.Get(),{-7.+I*2,0,1},{.5,18,.3},0x7b8891);
    for (int I=-1; I<=1; ++I)
        Part(Packet.Get(),{9,I*6.,1},{.45,5,.3},0x294265);
    Pen=Part(Packet.Get(),{5,8,1.55},{14,1.1,1.1},0x132949);
    Pen->SetVisibility(Boarding.Pen,true);
    Part(Pen.Get(),{5,0,.54},{3,.6,.35},0xc1974c)->SetVisibility(Boarding.Pen);
    const double Spawn=Boarding.Coat ? 332 : Boarding.Pen ? 1690 : Boarding.Phone ? 1940 : 2275;
    const float Yaw=Boarding.Coat && Boarding.Pen ? 0 : 180;
    Pawn->SetActorLocationAndRotation({Spawn,-18,94},FRotator(0,Yaw,0));
    Pawn->GetController()->SetControlRotation(FRotator(-9,Yaw,0));
    TickBoarding(0);
}

void FPHRowEight::SaveBoarding()
{
    Story->Resume.Boarding=Boarding;
    Story->Checkpoint();
}

void FPHRowEight::TickBoarding(float Dt)
{
    const FVector P=Pawn->GetActorLocation();
    LineTime+=Dt;
    if (Beat!=EPHBeat::Boarding) return;
    if (!AskedForPen && !Boarding.Pen && !SpeakingLine() && Beside(P,Row14))
    {
        AskedForPen=true;
        PlayLine(PenRequest);
    }
    if (FVector::Dist2D(P,Phone)<290)
    {
        const float Yaw=(P-Phone).Rotation().Yaw;
        PhoneRig->SetRelativeRotation(FRotator(0,Yaw,0));
        Traveller->SetRelativeRotation(FRotator(0,Yaw,0));
        Traveller->SetRelativeLocation(Phone-FRotator(0,Yaw,0).Vector()*33-FVector(0,0,144));
        if (!Boarding.Phone && Beside(P,Phone.X))
        {
            Boarding.Phone=true;
            PlayLine(PhoneTurn);
            SaveBoarding();
        }
    }
}

void FPHRowEight::UseBoarding()
{
    if (Beat==EPHBeat::Packet || Beat==EPHBeat::Coat)
    {
        const bool Lending=Beat==EPHBeat::Packet && !Boarding.Pen;
        if (Beat==EPHBeat::Packet)
        {
            Boarding.Pen=true;
            Pen->SetVisibility(true,true);
        }
        else Boarding.Coat=true;
        EndConversation();
        if (Lending) PlayLine(PenThanks);
        Beat=EPHBeat::Boarding;
        SaveBoarding();
        return;
    }
    const auto P=Pawn->GetActorLocation();
    const bool AtCoat=Beside(P,260);
    if (Boarding.Pen && Beside(P,1370)) { LeaveBoarding(); return; }
    if (!Beside(P,Row14) && !AtCoat) return;
    // Keep Joseph's request audible through the cut to his packet.
    if (AtCoat || CurrentLine!=PenRequest) EndConversation();
    auto* PC=CastChecked<APlayerController>(Pawn->GetController());
    const FVector Eye=AtCoat ? FVector(304,-82,149) : FVector(1958,-38,164);
    const FVector Focus=AtCoat ? FVector(292,-171,80) : FVector(1808,-116,133);
    auto* Shot=Pawn->GetWorld()->SpawnActor<ACameraActor>(Eye,(Focus-Eye).Rotation());
    if (!Shot) return;
    Shot->GetCameraComponent()->SetConstraintAspectRatio(false);
    Shot->GetCameraComponent()->SetFieldOfView(AtCoat ? 50 : 68);
    Closeup=Shot;
    PreviousAim=PC->GetControlRotation();
    PreviousView=PC->GetViewTarget();
    bWasHidden=Pawn->GetMesh()->bHiddenInGame;
    Pawn->GetMesh()->SetHiddenInGame(true);
    Pawn->GetCharacterMovement()->StopMovementImmediately();
    Pawn->ConsumeMovementInputVector();
    PC->SetViewTarget(Shot);
    Beat=AtCoat ? EPHBeat::Coat : EPHBeat::Packet;
    if (!AtCoat && !Boarding.Pen && !SpeakingLine()) { PlayLine(PenRequest); AskedForPen=true; }
}

void FPHRowEight::LeaveBoarding()
{
    EndConversation();
    for (auto Prop : {Packet,PhoneRig,Traveller}) Prop->SetVisibility(false,true);
    Figures[Joseph]->SetRelativeLocationAndRotation({930,45,0},FRotator(0,-15,0));
    Figures[Crew]->SetRelativeLocationAndRotation({983,-85,0},FRotator(0,25,0));
    Figures[Faiz]->SetVisibility(true,true);
    Beat=EPHBeat::Intro;
    Clock=0;
    ResetApproach();
    StartOpening();
}

FString FPHRowEight::BoardingHint() const
{
    const auto P=Pawn->GetActorLocation();
    if (Beside(P,260)) return TEXT("E / X     Inspect the coat at 2C");
    if (Beside(P,Row14)) return Boarding.Pen ? TEXT("E / X     Recheck the packet") : TEXT("E / X     Speak to Joseph");
    if (Boarding.Pen && Beside(P,1370)) return TEXT("E / X     Settle in at row 10 and depart");
    if (P.Y>90) return TEXT("Cross to the left aisle at rows 2, 10 or 15");
    if (!Boarding.Pen) return P.X>Row14 ? TEXT("Walk towards the nose to row 14") : TEXT("Walk towards the tail to row 14");
    return P.X>1370 ? TEXT("Walk towards the nose to row 10") : TEXT("Walk towards the tail to row 10");
}

FString FPHRowEight::BoardingCaption() const
{
    if (LineTime>=FMath::Max(2.8f,LineDuration()+.4f)) return {};
    if (CurrentLine==PhoneTurn) return TEXT("ARJUN     I moved out of the shot. The phone moved with me.");
    if (CurrentLine==PenRequest) return TEXT("JOSEPH     Could I borrow your pen?");
    if (CurrentLine==PenThanks) return TEXT("JOSEPH     Thanks. I'll return it before we land.");
    return {};
}
