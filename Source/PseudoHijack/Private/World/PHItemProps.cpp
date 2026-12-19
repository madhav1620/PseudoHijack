#include "World/PHInventory.h"
#include "World/PHInteractable.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"

void PHItems::Place(AActor* Rig)
{
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Part=[&](USceneComponent* Parent,FVector P,FVector Size,uint32 Tint,bool Solid=false)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(Rig);
        Mesh->SetupAttachment(Parent);
        Mesh->SetRelativeLocation(P);
        Mesh->SetRelativeScale3D(Size/100.);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCollisionProfileName(Solid ? TEXT("BlockAll") : TEXT("NoCollision"));
        Mesh->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(Tint|0xff000000)));
        Mesh->RegisterComponent();
    };
    constexpr uint32 Dark=0x111d32, Trim=0xaabacd, Gold=0xf8ba48;
    for (const auto& Item : Catalog())
    {
        auto* Tag=NewObject<UPHInteractable>(Rig);
        Tag->SetupAttachment(Rig->GetRootComponent());
        Tag->SetRelativeLocation(Item.Location);
        Tag->Kind=EPHInteraction::Pickup;
        Tag->ReachCm=136;
        Tag->Id=Item.Id;
        Tag->bSingleUse=true;
        Tag->Prompt=FText::FromString(FString::Printf(TEXT("Take %s"),Item.Name));
        Tag->RegisterComponent();
        // Coloured item carriers clipped to the seat-back tray.
        Part(Tag,{5,0,-4},{4,33,26},Dark);
        Part(Tag,{1,0,-4},{6,28,19},Item.Color);
        Part(Tag,{-3,0,0},{2,29,3},Dark);
        Part(Tag,{-4,0,-1},{2,6,6},Gold);
        if (Item.Id==TEXT("Access.CrewCard"))
        {
            Part(Tag,{-4,0,4},{2,12,15},0xe8f1ff);
            Part(Tag,{-5,0,8},{2,12,3},0x0f786e);
        }
        else if (Item.Id==TEXT("Poison.SealedSample"))
        {
            Part(Tag,{-4,0,1},{3,7,14},0xd8d0ec);
            Part(Tag,{-4,0,9},{4,8,4},0x932234);
        }
        else
        {
            for (int S : {-1,1}) Part(Tag,{0,S*6.,7},{3,2,7},Dark);
            Part(Tag,{0,0,11},{3,14,2},Dark);
        }
    }
    auto* Root=Rig->GetRootComponent();
    Part(Root,{1430,-152,77},{51,88,154},Dark,true);
    Part(Root,{1404,-152,80},{4,80,132},Trim);
    Part(Root,{1400,-152,80},{6,74,126},0x25405b);
    Part(Root,{1394,-152,116},{8,58,22},Dark);
    Part(Root,{1389,-152,116},{3,44,5},Gold);
    Part(Root,{1394,-178,76},{6,5,38},Trim);
    for (int I=0; I<3; ++I) Part(Root,{1395,-147,32+I*7.},{6,43,3},Dark);
    auto* Locker=NewObject<UPHInteractable>(Rig);
    Locker->SetupAttachment(Root);
    Locker->SetRelativeLocation({1384,-152,116});
    Locker->Id=TEXT("Locker");
    Locker->Kind=EPHInteraction::Switch;
    Locker->ReachCm=109;
    Locker->RegisterComponent();
    // Green strip appears only after both evidence containers have been deposited.
    Part(Locker,{2,0,0},{4,50,10},0x30da8e);
}
