#include "World/PHCampaign.h"
#include "World/PHCharacter.h"
#include "World/PHGameMode.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void FPHCampaign::BuildSets(AActor* Rig)
{
    auto* Mode=Rig->GetWorld()->GetAuthGameMode<APHGameMode>();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    double Y=0;
    auto Box=[&](double X,double D,double Z,double L,double W,double H,uint32 Color,bool Solid=false,const TCHAR* Skin=nullptr)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Rig);
        Part->SetupAttachment(Rig->GetRootComponent());
        Part->SetStaticMesh(Cube);
        Part->SetRelativeLocation(FVector(X,Y+D,Z));
        Part->SetRelativeScale3D(FVector(L,W,H)/100.);
        Part->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        // World-aligned pack materials. Collision, size and position stay exactly as they were.
        auto* Surface=Skin ? LoadObject<UMaterialInterface>(nullptr,
            *FString::Printf(TEXT("/Game/PHPack/Materials/MIR_PH_%s.MIR_PH_%s"),Skin,Skin)) : nullptr;
        if (Surface) Part->SetMaterial(0,Surface);
        else Part->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor(FColor(0xff000000|Color)));
        Part->RegisterComponent();
    };
    // Pack art has no collision. Solid art keeps the original box, hidden, as its collider.
    auto Prop=[&](const TCHAR* Name,double X,double D,double Z,double Yaw=0,FVector Scale=FVector(1))
    {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/PHPack/Meshes/SM_PH_%s.SM_PH_%s"),Name,Name));
        if (!Mesh) { UE_LOG(LogTemp,Error,TEXT("PHPack missing %s"),Name); return; }
        auto* Part=NewObject<UStaticMeshComponent>(Rig);
        Part->SetupAttachment(Rig->GetRootComponent());
        Part->SetStaticMesh(Mesh);
        Part->SetRelativeLocationAndRotation(FVector(X,Y+D,Z),FRotator(0,Yaw,0));
        Part->SetRelativeScale3D(Scale);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(true);
        Part->RegisterComponent();
    };
    auto Block=[&](double X,double D,double Z,double L,double W,double H)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Rig);
        Part->SetupAttachment(Rig->GetRootComponent());
        Part->SetStaticMesh(Cube);
        Part->SetRelativeLocation(FVector(X,Y+D,Z));
        Part->SetRelativeScale3D(FVector(L,W,H)/100.);
        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetCanEverAffectNavigation(false);
        Part->SetHiddenInGame(true);
        Part->RegisterComponent();
    };
    auto Actor=[&](const TCHAR* Role,double X,double D,float Scale=1.f)
    {
        auto* Mesh=Mode->AddRole(Rig,Role,{X,Y+D,1},D==0?0:(D>0?-60:60));
        Mesh->SetRelativeScale3D(FVector(Scale));
        Mesh->SetCastShadow(true);
        return Mesh;
    };
    Sara=Mode->AddRole(Rig,TEXT("Meera"),{1685,30,1},0);
    Sara->SetVisibility(false,true);
    Prop(TEXT("ServiceTrolley"),1620,42,0);
    for (int I=0; I<2; ++I) Prop(TEXT("TeaCup"),1606+I*22,42,100);
    Prop(TEXT("ServiceTrolley"),565,56,0); // the locked trolley in chapter 4
    for (int Ch : {0,1,5,7,8})
    {
        Y=3000.+Ch*1600.;
        const bool Gate=Ch==1, Cargo=Ch==5, Home=Ch==0;
        const uint32 Floor=Home ? 0xac815e : Gate ? 0x44586b : Cargo ? 0x27313e : 0x553636;
        const uint32 Wall=Home ? 0xe5cfac : Gate ? 0x486983 : Cargo ? 0x434d58 : 0x392328;
        const TCHAR* FloorSkin=Home ? TEXT("OakFloor") : Gate ? TEXT("GateCarpet") : Cargo ? TEXT("TreadPlate") : TEXT("Walnut");
        const TCHAR* WallSkin=Home ? TEXT("Plaster") : Gate ? TEXT("CabinShell") : Cargo ? TEXT("HullPanel") : TEXT("PlasterWine");
        Box(800,0,-10,1640,1000,20,Floor,true,FloorSkin);
        Box(800,0,406,1640,1000,12,Wall,false,WallSkin);
        for (int Side : {-1,1})
        {
            Box(800,Side*490,200,1640,20,400,Wall,true,WallSkin);
            Box(800+810*Side,0,200,20,1000,400,Wall,true,WallSkin);
            Box(800,Side*470,12,1600,15,24,0x172535,false,TEXT("DarkAlloy"));
            if (!Cargo)
            {
                Box(800,Side*475,222,1450,14,209,Home||Gate ? 0xa6deed : 0x182d40);
                for(int I=0;I<9;++I) Box(80+180*I,Side*461,220,10,15,235,Wall,false,WallSkin);
            }
        }
        for (int I=0;I<4;++I)
        {
            const double X=215+390*I;
            Box(X,0,392,236,14,5,0xffe7ac);
            auto* Light=NewObject<UPointLightComponent>(Rig);
            Light->SetupAttachment(Rig->GetRootComponent());
            Light->SetRelativeLocation(FVector(X,Y,295));
            Light->SetCastShadows(false);
            Light->SetIntensity(6700);
            Light->SetAttenuationRadius(720);
            Light->SetLightColor(Gate||Cargo?FLinearColor(.63f,.83f,1):FLinearColor(1,.73f,.47f));
            Light->RegisterComponent();
        }
        if (Gate)
        {
            for (int Side : {-1,1})
            for (int I=0;I<8;++I)
            {
                const double X=245+I*126;
                Prop(TEXT("GateSeat"),X,Side*298,0,Side>0?0:180);
                Block(X,Side*298,47,97,80,15);
                Block(X,Side*340,90,97,16,101);
                Block(X,Side*300,21,40,38,42);
            }
            Prop(TEXT("GateDesk"),66,0,0);
            Block(66,0,102,92,455,204);
            Actor(TEXT("Joseph"),895,-92);
            Actor(TEXT("Faiz"),388,120);
            Actor(TEXT("Arjun"),261,-145);
            Actor(TEXT("Leela"),550,-125,.69f);
        }
        else if (Cargo)
        {
            for(int Side : {-1,1})
            for(int I=0;I<7;++I)
            {
                const double Height=90+51*(I%4);
                // Heights of 90, 141, 192 and 243 are a crate, a container, and either with a case on top.
                const double At=180+I*209;
                Block(At,Side*290,Height/2,196,232,Height);
                Prop(I%4<2 ? TEXT("CargoCrate") : TEXT("CargoContainer"),At,Side*290,0);
                if (I%2) Prop(TEXT("CargoCase"),At,Side*290,I%4<2 ? 90 : 184);
            }
            Actor(TEXT("Meera"),798,-105);
            Prop(TEXT("KohliCase"),311,102,0,90);
            Block(311,102,38,84,49,76);
        }
        else
        {
            if (Ch==7) Y+=208; // Keep the path to Thapa open beside the safe.
            const double X=Home ? 446 : Ch==7 ? 820 : 646;
            Prop(Home ? TEXT("KitchenTable") : TEXT("WoodTable"),X,0,0);
            Block(X,0,81,115,305,9);
            for (int Side : {-1,1}) Block(X,Side*122,40,86,13,80);
            if (Home)
            {
                // Anvi's drawing, one and a half times life size so its four circled letters read from the player camera.
                Prop(TEXT("PaperDrawing"),X+20,0,86.5,90,FVector(1.5));
                Prop(TEXT("PendantLamp"),X,0,400);
                Anvi=Actor(TEXT("Leela"),X,-191,.64f);
                for (int I=-2;I<=2;++I)
                {
                    Box(122,I*145,252,95,141,107,0x44655a,true,TEXT("PaintGreen"));
                    Box(171,I*145,252,6,130,95,0x67877c,false,TEXT("PaintGreen"));
                    Box(176,I*145+47,228,6,6,23,0xe8b767);
                }
                // Five units stretched to the original counter, which stays as the collider.
                for (int I=-2;I<=2;++I) Prop(TEXT("KitchenCounter"),130,I*154.6,0,0,FVector(2.14,.99,1.44));
                Block(130,0,65,150,773,130);
                Prop(TEXT("Kettle"),144,222,137);
            }
            else if (Ch==7)
            {
                Prop(TEXT("Safe"),X,0,86);
                Block(X,0,143,83,119,110);
                Actor(TEXT("Faiz"),390,-347);
            }
            else
            {
                for(int Side : {-1,1}) Prop(TEXT("TeaCup"),X,Side*59,86.5);
                Prop(TEXT("PeppermintTin"),X+23,15,86.5,20,FVector(1.4));
                Prop(TEXT("Mints"),X+34,26,86.5,0,FVector(1.4));
                Prop(TEXT("DeskLamp"),X-30,105,86.5,-30);
                Actor(TEXT("Joseph"),X-107,0);
            }
        }
    }
}
