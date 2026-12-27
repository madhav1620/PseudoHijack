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
    auto Box=[&](double X,double D,double Z,double L,double W,double H,uint32 Color,bool Solid=false)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Rig);
        Part->SetupAttachment(Rig->GetRootComponent());
        Part->SetStaticMesh(Cube);
        Part->SetRelativeLocation(FVector(X,Y+D,Z));
        Part->SetRelativeScale3D(FVector(L,W,H)/100.);
        Part->SetCollisionEnabled(Solid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor(FColor(0xff000000|Color)));
        Part->RegisterComponent();
    };
    auto Actor=[&](const TCHAR* Role,double X,double D,float Scale=1.f)
    {
        auto* Mesh=Mode->AddRole(Rig,Role,{X,Y+D,1},D==0?0:(D>0?-60:60));
        Mesh->SetRelativeScale3D(FVector(Scale));
    };
    Sara=Mode->AddRole(Rig,TEXT("Meera"),{1685,30,1},0);
    Sara->SetVisibility(false,true);
    Box(1620,42,50,63,50,100,0x486378);
    Box(1620,42,102,65,52,4,0xd2d3ca);
    for (int I=0; I<3; ++I) Box(1600+I*15,42,109,10,10,12,0xeed9b7);
    for (int Ch : {0,1,5,7,8})
    {
        Y=3000.+Ch*1600.;
        const bool Gate=Ch==1, Cargo=Ch==5, Home=Ch==0;
        const uint32 Floor=Home ? 0xac815e : Gate ? 0x44586b : Cargo ? 0x27313e : 0x553636;
        const uint32 Wall=Home ? 0xe5cfac : Gate ? 0x486983 : Cargo ? 0x434d58 : 0x392328;
        Box(800,0,-10,1640,1000,20,Floor,true);
        Box(800,0,406,1640,1000,12,Wall);
        for (int Side : {-1,1})
        {
            Box(800,Side*490,200,1640,20,400,Wall,true);
            Box(800+810*Side,0,200,20,1000,400,Wall,true);
            Box(800,Side*470,12,1600,15,24,0x172535);
            if (!Cargo)
            {
                Box(800,Side*475,222,1450,14,209,Home||Gate ? 0xa6deed : 0x182d40);
                for(int I=0;I<9;++I) Box(80+180*I,Side*461,220,10,15,235,Wall);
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
                Box(X,Side*298,47,97,80,15,0x144870,true);
                Box(X,Side*340,90,97,16,101,0x185986,true);
                Box(X,Side*300,21,40,38,42,0x667986,true);
            }
            Box(66,0,102,92,455,204,0x11354f,true);
            Box(111,0,156,5,438,10,0xf6a73b);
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
                Box(180+I*209,Side*290,Height/2,196,232,Height,0x4d5355,true);
                Box(180+I*209,Side*290,Height/2,22,235,Height+2,0xb17739);
            }
            Actor(TEXT("Meera"),798,-105);
            Box(311,102,38,84,49,76,0x192131,true);
            Box(311,102,66,86,51,6,0xeaaa50);
        }
        else
        {
            if (Ch==7) Y+=208; // Keep the path to Thapa open beside the safe.
            const double X=Home ? 446 : Ch==7 ? 820 : 646;
            Box(X,0,81,115,305,9,0x966144,true);
            for (int Side : {-1,1}) Box(X,Side*122,40,86,13,80,0x552d20,true);
            Box(X+20,0,87,47,60,2,0xf1dec0);
            if (Home)
            {
                Box(X+20,0,89,37,6,1,0x235d96);
                Box(X+19,0,89,8,47,1,0x235d96);
                for(int I=0;I<7;++I) Box(X+5+I*5,0,90,2,2,1,0xf8b73e);
                Actor(TEXT("Leela"),X,-191,.64f);
                for (int I=-2;I<=2;++I)
                {
                    Box(122,I*145,252,95,141,107,0x44655a,true);
                    Box(171,I*145,252,6,130,95,0x67877c);
                    Box(176,I*145+47,228,6,6,23,0xe8b767);
                    Box(207,I*145,68,7,132,110,0x47796e);
                    Box(213,I*145,108,7,55,5,0xf1c276);
                }
                Box(144,222,158,32,41,41,0xa35e38);
                Box(144,222,181,34,44,5,0xfcc878);
                Box(141,190,165,14,27,11,0x754033);
                Box(144,242,177,10,8,44,0x372b1b);
                Box(144,224,197,10,44,8,0x372b1b);
                Box(130,0,65,150,773,130,0x286663,true);
                Box(130,0,133,155,784,9,0xf4e6ce);
            }
            else if (Ch==7)
            {
                Box(X,0,143,83,119,110,0x1c2836,true);
                Box(X+43,0,143,6,98,95,0x445363);
                Actor(TEXT("Faiz"),390,-347);
            }
            else
            {
                for(int Side : {-1,1}) Box(X,Side*59,95,16,16,18,0xe7d5ae);
                Box(X+23,15,92,16,23,10,0x497860);
                Actor(TEXT("Joseph"),X-107,0);
            }
        }
    }
}
