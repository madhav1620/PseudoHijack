#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "World/PHGameMode.h"
#include "World/PHInteractable.h"
#include "World/PHInventory.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"

AActor* Aisle::Build(UWorld* World,bool Lab,TArray<FVector>& Seats)
{
    // One instanced batch per finish and collision type. Lengths are centimetres.
    auto* Rig = World->SpawnActor<AActor>();
    auto* Root = NewObject<USceneComponent>(Rig);
    Rig->SetRootComponent(Root);
    Root->RegisterComponent();
    auto* Cube = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sphere = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Paint = LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    TMap<uint32,TArray<FTransform>> Batches;
    constexpr uint32 Solid=0x1000000, Round=0x2000000, Glow=0x4000000, Occluder=0x8000000;
    constexpr uint32 Navy=0x203754, Mist=0xa4b5c6, Ink=0x111b2a, Brass=0xf5ad50, Steel=0x52647b;
    constexpr uint32 Carpet=0x203755; // its own batch, so the pack material reaches only the aisle floor
    constexpr uint32 Proxy=0x10000000;
    const auto* Mode=World->GetAuthGameMode<APHGameMode>();
    const bool Furnished=Mode && Mode->CabinSeat && Mode->CabinArm && Mode->CabinBay;
    constexpr uint32 BagPart=0x20000000;
    bool BuildingBag=false;
    TArray<FTransform> Cushions,Arms,Bays;
    bool ProxyOnly=false;
    auto Box = [&](uint32 Finish, double X,double Y,double Z,double L,double W,double H,double Roll=0,double Pitch=0)
    {
        // Keep the prototype geometry as query proxies for movement, sight and camera sweeps.
        if (ProxyOnly) Finish=Proxy|(Finish&(Solid|Round|Occluder));
        if (BuildingBag) Finish|=BagPart;
        Batches.FindOrAdd(Finish).Emplace(FRotator(Pitch,0,Roll),FVector(X,Y,Z),FVector(L,W,H)/100);
    };
    // Three banks of seats. The original mission route lies in the left aisle.
    constexpr double MidX=1000, Length=3400, MidY=210, Width=1100;
    Box(Solid|Ink,MidX,MidY,-9,Length,Width,18);
    Box(Mist,MidX,MidY,399,Length,Width,8);
    Box(0x46566a,MidX,MidY,387,Length,186,18);
    Box(0x8596a8,MidX,MidY,378,Length,135,4);
    for (int Side : {-1,1})
    {
        const double Lane=Side<0 ? LeftLane : RightLane;
        auto Edge=[&](double Offset) { return MidY+Side*Offset; };
        Box(Solid|Mist,MidX,Edge(545),194,Length,10,402);
        Box(Steel,MidX,Edge(486),328,Length,193,16,Side*44);
        Box(Mist,MidX,Edge(400),343,Length,144,55,Side*8);
        Box(Steel,MidX,Edge(331),341,Length,6,48,Side*8);
        Box(Glow|0x78b9ef,MidX,Edge(317),387,Length,8,6);
        Box(Glow|0xffcd86,MidX,Edge(337),314,Length,5,3);
        Box(Glow|0x8cc7ef,MidX,Edge(91),376,Length,5,4);
        Box(Carpet,MidX,Lane,.3,Length,228,.5);
        for (int S : {-1,1})
        {
            Box(Brass,MidX,Lane+S*102,.8,Length,2,.4);
            Box(Steel,MidX,Lane+S*96,.8,Length,1,.4);
        }
        for (int Row=-4; Row<=19; ++Row)
        {
            const double X=Row*RowSpacing;
            if (Furnished)
            {
                Bays.Emplace(FRotator(0,Side<0 ? 0 : 180,0),FVector(X,Edge(540),0));
                // Cover the sample's embossed 09 with a unique, correctly oriented fascia.
                const double Sign=X-Side*41;
                Box(Ink,Sign,Edge(310),345,37,2.4,23);
                if (Row>=1 && Row<=18)
                {
                    constexpr int Masks[]={63,6,91,79,102,109,125,7,127,111};
                    constexpr double DX[]={0,4,4,0,-4,-4,0}, DZ[]={7,3.5,-3.5,-7,-3.5,3.5,0};
                    for (int Digit=0; Digit<2; ++Digit)
                    {
                        const int Bits=Masks[Digit ? Row%10 : Row/10];
                        for (int I=0; I<7; ++I)
                            if (Bits&(1<<I)) Box(Glow|0x8ca6ac,Sign-Side*((Digit ? 6.5 : -6.5)+DX[I]),
                                Edge(308.55),345+DZ[I],DX[I] ? 1.7 : 8,.7,DX[I] ? 6.6 : 1.7);
                    }
                }
                else Box(Brass,Sign,Edge(308.55),345,18,.7,1.5);
            }
            ProxyOnly=Furnished;
            Box(Ink,X,Edge(327),340,2,5,43,Side*8);
            Box(Ink,X+55,Edge(326),331,17,3,3);
            Box(Mist|Round,X,Edge(540),160,87,12,113);
            Box(Steel|Round,X,Edge(537),160,73,12,98);
            Box(Glow|Round|0x89c7ef,X,Edge(534),160,62,12,86);
            ProxyOnly=false;
            Box(Glow|0x73bcde,X,Lane+Side*109,1,17,3,1);
            Box(Glow|0xffe3bc,X,Lane,393,78,17,3);
        }
    }
    // Flush transverse carpet bands lead to public crossovers.
    for (double X : {-570.,195.,2015.,2535.})
    {
        Box(0x30576c,X,MidY,.65,158,650,.4);
        for (int S : {-1,1})
        {
            Box(0x77b2be,X+S*72,MidY,1,2,650,.3);
            for (int I=-2; I<=2; ++I)
                Box(Glow|0x71b5cc,X+S*64,MidY+I*108,1,5,20,.3);
        }
    }
    auto Bank=[&](double X,double First,int Count,int Side)
    {
        ProxyOnly=Furnished;
        if (ProxyOnly)
            for (int I=0; I<=Count; ++I)
                Arms.Emplace(FVector(X,First+Side*(I-.5)*63,0));
        Box(Solid|Ink,X,First+Side*(Count-1)*31.5,26,79,Count*63.,51);
        for (int Seat=0; Seat<Count; ++Seat)
        {
            const double Y=First+Side*Seat*63;
            Seats.Emplace(X,Y,0);
            if (ProxyOnly) Cushions.Emplace(FVector(X,Y,0));
            const int ArmSide=(Count==4 && Seat>=2) ? -Side : Side;
            Box(Solid|Navy,X-31,Y,88,16,59,115,0,7);
            Box(0x365578,X+6,Y,55,67,57,15);
            Box(Occluder|Navy|Round,X-35,Y,139,24,60,39);
            Box(0x527292,X-44,Y,139,9,48,23,0,7);
            Box(Steel,X-41,Y,99,4,46,36,0,7);
            Box(0x304059,X-43,Y,99,4,42,32,0,7);
            Box(Mist,X-47,Y,112,3,12,4);
            Box(Occluder|Ink,X,Y-ArmSide*30,75,74,6,9);
            Box(Steel,X,Y-ArmSide*30,80,74,6,2);
            Box(0x66acbd,X-42,Y-ArmSide*28,117,5,2,47,0,7);
        }
        ProxyOnly=false;
    };
    for (int Row=-3; Row<=18; ++Row)
    {
        const double X=Row*RowSpacing;
        if (Row!=10 && Row!=11) Bank(X,-166,3,-1);
        if (Row!=1 && Row!=2 && Row!=10 && Row!=11 && Row!=15 && Row!=16)
            Bank(X,130,4,1);
        Bank(X,580,3,1);
    }
    for (double X : {-685.,2685.})
    {
        Box(Solid|Steel,X,MidY,196,13,Width,400);
        const int Direction=X>0 ? -1 : 1;
        const double Front=X+Direction*10;
        for (double Lane : {LeftLane,RightLane})
        {
            Box(Ink,Front,Lane,125,8,172,250);
            for (int S : {-1,1})
                Box(Navy,Front+Direction*4,Lane+S*40,120,5,77,236);
            Box(Glow|0x8eead6,Front+Direction*6,Lane,257,60,11,12);
        }
    }
    if (Lab)
    {
    // The vaulting rig belongs in training. Keep the boarding aisle open to 2C.
    Box(Solid|Steel,Cart,0,42,60,175,74);
    Box(Ink,Cart,0,79,62,177,4);
    for (int S : {-1,1})
    {
        Box(Glow|Brass,Cart+S*31,0,73,3,175,6);
        for (int J=-1; J<=1; ++J)
        {
            Box(Navy,Cart+S*31,J*56,41,3,52,49);
            Box(Mist,Cart+S*33,J*56,57,2,22,4);
        }
        Box(Ink,Cart,S*68,6,49,16,12);
    }
    Box(Solid|Ink,Panel,0,78,45,70,156);
    Box(Brass,Panel-24,0,120,5,63,60);
    Box(Navy,Panel-27,0,120,4,57,54);
    Box(Glow|0xffb754,Panel-30,0,120,3,33,7);

    }
    auto Anchor = [&](FName Id, FVector Point, const TCHAR* Prompt, const TCHAR* Repeat, const TCHAR* Note)
    {
        auto* Target = NewObject<UPHInteractable>(Rig,Id);
        Target->SetupAttachment(Root);
        Target->SetRelativeLocation(Point);
        Target->Id=Id;
        Target->Prompt=FText::FromString(Prompt);
        Target->RepeatPrompt=FText::FromString(Repeat);
        Target->Observation=FText::FromString(Note);
        Target->RegisterComponent();
        return Target;
    };
    if (Lab)
    {
    auto* Call = Anchor(TEXT("CrewPanel"),{Panel-37,0,120},TEXT("Call crew"),TEXT("Reset call"),TEXT(""));
    Call->Kind=EPHInteraction::Switch;
    Call->ReachCm=86;
    }

    // 2C: folded raincoat with a turned sleeve and broken seam.
    const double Coat = 2*RowSpacing+12;
    constexpr uint32 Yellow=0xe69a10, Shade=0x905709;
    Box(Shade,Coat,-166,68,49,49,10);
    Box(Yellow,Coat,-166,76,48,50,10);
    Box(Yellow|Round,Coat-14,-166,86,24,45,20);
    Box(Shade,Coat+7,-166,82,3,48,2);
    Box(Yellow,Coat+13,-159,87,14,43,10,9);
    Box(Shade,Coat+13,-145,86,15,3,11,9);
    Box(Ink,Coat+13,-141,89,6,6,2,8);
    for (int I=-3; I<=3; ++I)
        if (I!=1 && I!=2) Box(Mist,Coat+13+I*2,-144,90.7,1.3,.5,.42);
    Box(Mist,Coat+17,-142,89,.45,5,.45,-34);
    Box(Mist,Coat+17,-139,86,.45,.5,5,9);
    Box(Brass|Round,Coat+13,-140,90,2.6,2.6,1.5);
    Anchor(TEXT("Coat"),CoatAnchor,TEXT("Inspect yellow coat"),TEXT("Recheck coat"),
        TEXT("2C    /    A seam has split along the yellow raincoat's cuff."));

    // 7C: a seat card clipped to the back of the tray.
    const double Card = 7*RowSpacing-47;
    Box(0xe0d3b3,Card,-163,106,3,32,23,0,7);
    Box(0x87322f,Card-2,-163,114,3,32,5,0,7);
    for (int I=0; I<3; ++I) Box(Ink,Card-2,-161,108-I*4,2,20-I*3,1,0,7);
    Anchor(TEXT("Seat"),{Card-6,-160,109},TEXT("Read seat card"),TEXT("Reread seat card"),
        TEXT("7C    /    Aster Air   AAJ 406     Kochi to Delhi"));

    // Row eight: canvas carry-on, webbing, handles and brass bell.
    // Keep the training prop in place. The seated witness needs the aisle seat.
    BuildingBag=!Lab;
    const double BagY = Lab ? 130. : 193.;
    const double Bag = RowEight+12;
    Box(0x722636,Bag,BagY,81,46,42,36);
    Box(0x9d4550|Round,Bag,BagY,98,48,43,16);
    Box(0x441c2a,Bag,BagY-22,80,32,4,20);
    for (int S : {-1,1})
    {
        Box(0x321d25,Bag+S*13,BagY,84,4,47,42);
        Box(Ink,Bag+S*10,BagY-2,110,3,5,16);
    }
    Box(Ink,Bag,BagY-2,117,23,5,4);
    Box(Brass,Bag-5,BagY-26,95,2,2,11);
    Box(Brass|Round,Bag-5,BagY-26,88,10,10,10);
    Box(Shade,Bag-5,BagY-26,85,11,11,2);
    BuildingBag=false;
    Anchor(TEXT("Bag"),{Bag-5,BagY-27,94},TEXT("Inspect canvas bag"),TEXT("Recheck bag"),
        TEXT("ROW 08    /    A small brass bell hangs from the zip."));
    if (Lab)
    {
    // Reversible test stations. The row-eight evidence bag stays independent.
    auto Station = [&](FName Id, FVector P, const TCHAR* Prompt, float Range)
    {
        auto* T = Anchor(Id,P,Prompt,TEXT(""),TEXT(""));
        T->Kind = EPHInteraction::Disguise;
        T->ReachCm = Range;
        return T;
    };
    Station(TEXT("PersonalBag"),{466,-154,107},TEXT("Stow overshirt"),128);
    Box(0x634330,473,-158,104,12,40,31);
    Box(Brass,466,-158,109,3,41,4);
    Box(Ink,473,-158,122,6,19,7);
    Station(TEXT("Joseph"),{466,118,113},TEXT("Joseph / Private talk"),128);
    Box(Brass,473,122,113,8,36,26);
    Box(Ink,467,122,113,5,22,4);

    Station(TEXT("Leela"),{1230,112,115},TEXT("Leela / Carry water"),112);
    Box(Navy,1230,132,49,51,30,98);
    for (int J=-1; J<=1; ++J)
    {
        Box(0x279ac8,1230+J*14,124,111,11,11,26);
        Box(Mist,1230+J*14,124,125,6,6,4);
    }
    Box(Glow|0x1387cb,1340,245,1,6,385,0.5);
    auto* Crossing = Station(TEXT("Crossing"),{1340,154,109},TEXT("Middle crossing"),118);
    auto* Rail = NewObject<UStaticMeshComponent>(Rig);
    Rail->SetupAttachment(Crossing);
    Rail->SetStaticMesh(Cube);
    Rail->SetRelativeLocation({9,11,0});
    Rail->SetRelativeScale3D({3.25,.09,.11});
    Rail->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Rail->SetCollisionResponseToAllChannels(ECR_Ignore);
    Rail->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Rail->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),FLinearColor(1,.21f,.03f));
    Rail->RegisterComponent();
    }
    for (auto& Pair : Batches)
    {
        const uint32 Finish = Pair.Key;
        auto* Mesh = NewObject<UInstancedStaticMeshComponent>(Rig);
        Mesh->SetupAttachment(Root);
        Mesh->SetStaticMesh((Finish&Round) ? Sphere : Cube);
        if (Finish&BagPart) Mesh->ComponentTags.Add(TEXT("TaraBag"));
        Mesh->SetCollisionProfileName((Finish&Solid) ? TEXT("BlockAll") : TEXT("NoCollision"));
        if (!(Finish&Solid))
        {
            // The boom must respect the seat tops, armrests and overhead trim without snagging the pawn.
            Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
            Mesh->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
            if (Finish&Occluder) Mesh->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
        }
        Mesh->SetCanEverAffectNavigation(false);
        if (Finish&Proxy)
        {
            Mesh->SetHiddenInGame(true);
            Mesh->SetCastShadow(false);
            Mesh->AddInstances(Pair.Value,false);
            Mesh->RegisterComponent();
            continue;
        }
        if (Finish==Carpet)
            if (auto* Aisle=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PHPack/Materials/MIR_PH_AisleCarpet.MIR_PH_AisleCarpet")))
            {
                Mesh->SetMaterial(0,Aisle);
                Mesh->AddInstances(Pair.Value,false);
                Mesh->RegisterComponent();
                continue;
            }
        auto* Material = Mesh->CreateDynamicMaterialInstance(0,Paint);
        auto Tint = FLinearColor::FromSRGBColor(FColor(Finish|0xff000000));
        Material->SetVectorParameterValue(TEXT("Color"),Tint*((Finish&Glow) ? 12.f : 1.f));
        Mesh->AddInstances(Pair.Value,false);
        Mesh->RegisterComponent();
    }
    if (Furnished)
    {
        auto Install=[&](UStaticMesh* Asset,const TArray<FTransform>& Parts)
        {
            auto* Batch=NewObject<UInstancedStaticMeshComponent>(Rig);
            Batch->SetupAttachment(Root);
            Batch->SetStaticMesh(Asset);
            Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Batch->SetGenerateOverlapEvents(false);
            Batch->SetCanEverAffectNavigation(false);
            Batch->AddInstances(Parts,false);
            Batch->RegisterComponent();
        };
        Install(Mode->CabinSeat,Cushions);
        Install(Mode->CabinArm,Arms);
        Install(Mode->CabinBay,Bays);
        UE_LOG(LogTemp,Display,TEXT("PHCabin seats=%d arms=%d bays=%d"),Cushions.Num(),Arms.Num(),Bays.Num());
        for (int Row=-3; Row<=18; ++Row)
        for (double Y : {-221.,641.})
        {
            auto* Lamp=NewObject<UPointLightComponent>(Rig);
            Lamp->SetupAttachment(Root);
            if (Y<0 && (Row==10 || Row==11)) continue;
            Lamp->SetRelativeLocation(FVector(Row*RowSpacing+34,Y,234));
            Lamp->SetMaxDrawDistance(680);
            Lamp->SetMaxDistanceFadeRange(180);
            Lamp->SetCastShadows(false);
            Lamp->SetAttenuationRadius(174);
            Lamp->SetIntensity(155);
            Lamp->SetLightColor(FLinearColor(1,.69f,.43f));
            Lamp->RegisterComponent();
        }
    }
    for (double Lane : {LeftLane,RightLane})
    for (int I=-2; I<=9; ++I)
    {
        auto* Light = World->SpawnActor<APointLight>(FVector(I*289.,Lane,275),FRotator::ZeroRotator);
        auto* Bulb = CastChecked<UPointLightComponent>(Light->GetLightComponent());
        Bulb->SetMobility(EComponentMobility::Movable);
        Bulb->SetCastShadows(false);
        Bulb->SetAttenuationRadius(520);
        Bulb->SetIntensity(7200);
        Bulb->SetLightColor(I==2 || I==5 ? FLinearColor(1,.67f,.4f) : FLinearColor(.63f,.81f,1));
    }
    if (Lab) PHItems::Place(Rig);
    return Rig;
}

void APHAisleHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Player = Cast<APHCharacter>(GetOwningPawn());
    if (!Player || !Canvas) return;
#if WITH_DEV_AUTOMATION_TESTS
    if (FParse::Param(FCommandLine::Get(),TEXT("PHRowReview"))) return;
#endif
    if (Player->Campaign.Active) { DrawCampaign(Player); return; }
    if (Player->Mission.Active())
    {
        DrawMission(Player);
#if WITH_DEV_AUTOMATION_TESTS
        if (Player->bSenseDebug && Player->Mission.Beat==EPHBeat::Approach) DrawPerception(Player);
#endif
        return;
    }
    if (Player->Drill().InScene()) { DrawStandoff(Player); return; }
    const float Scale = Canvas->SizeX/1440.f;
    const float Bottom = Canvas->SizeY/Scale;
    const FLinearColor Gold(1,.61f,.21f), White(.9f,.95f,1), Ink(.006f,.013f,.028f,.89f);
    auto Label = [&](FString Text,float X,float Y,float Size,FLinearColor Color)
    {
        DrawText(Text,Color,X*Scale,Y*Scale,GEngine->GetMediumFont(),Size*Scale);
    };
    if (Player->InTaraView())
    {
        const float Bar = FMath::Max(50.f,(Bottom-1440.f/2.35f)*0.5f);
        DrawRect(FLinearColor::Black,0,0,Canvas->SizeX,Bar*Scale);
        DrawRect(FLinearColor::Black,0,(Bottom-Bar)*Scale,Canvas->SizeX,Bar*Scale);
        Label(TEXT("AAJ 406     /     ROW 08"),44,Bar/2-12,1.12f,Gold);
        Label(TEXT("TARA BEDI"),44,Bottom-Bar/2-12,1.15f,White);
        Label(TEXT("T / Y    Return to marshal"),1120,Bottom-Bar/2-12,1.15f,Gold);
        return;
    }
    DrawRect(Ink,40*Scale,40*Scale,374*Scale,83*Scale);
    DrawRect(Gold,40*Scale,40*Scale,4*Scale,83*Scale);
    Label(FString::Printf(TEXT("AAJ 406    /    INSPECTED   %d / 3"),Player->InspectionCount()),61,51,1.07f,Gold);
    const TCHAR* Objective = !Player->Inspected(TEXT("Coat")) ? TEXT("Yellow coat    /    2C") :
        !Player->Inspected(TEXT("Seat")) ? TEXT("Seat card    /    7C") :
        !Player->Inspected(TEXT("Bag")) ? TEXT("Canvas bag    /    Row 8") : TEXT("Reach the call panel");
    Label(Player->PanelOn() ? TEXT("Crew notified") : Objective,61,81,1.45f,White);
    const auto* Inventory=Player->GetInventory();
    const auto& Kit=Inventory->State();
    const auto* Next=Kit.Next();
    const FLinearColor Mint(.27f,.92f,.75f);
    DrawRect(Ink,40*Scale,130*Scale,374*Scale,66*Scale);
    Label(FString::Printf(TEXT("TAB   /   KIT    %d OF 4 CARRIED"),Kit.Held.Num()),61,136,1.02f,Gold);
    FString Task=TEXT("Evidence secured");
    if (Next) Task=FString(TEXT("Locker    /    "))+Next->Action;
    for (const auto& Item : PHItems::Catalog())
    {
        if (Kit.Held.Contains(Item.Id) || Kit.Used.Contains(Item.Id)) continue;
        Task=FString::Printf(TEXT("%s    /    %s"),Item.Seat,Item.Name);
        break;
    }
    Label(Task,61,162,1.12f,Next ? White : Mint);
    const auto& Outfit = Player->Clothes();
    DrawRect(Ink,40*Scale,203*Scale,374*Scale,101*Scale);
    Label(Outfit.bTee ? TEXT("PLAIN TEE") : TEXT("CHARCOAL SHIRT"),61,211,1.06f,Gold);
    Label(Outfit.bSawChange ? TEXT("4D saw the change") : Outfit.Recognises(EPHWitness::Traveller) ?
        TEXT("4D tracks the dark shirt") : TEXT("4D lost you  /  Tara knows you"),61,239,1.f,White);
    Label(Outfit.Escorted() ? (Outfit.Task == EPHWaterTask::Across ? TEXT("Water delivered  /  Walk back") :
        TEXT("Water escort  /  Follow blue line")) : Outfit.bApron ? TEXT("Return apron at blue bottles") :
        Player->GetActorLocation().X<610 ? TEXT("4C bag  /  Crouch for privacy") : TEXT("Leela  /  Blue bottles on right"),61,268,1.f,Mint);
    const FString State = Player->Vaulting()? TEXT("VAULT") : Player->InCover()? TEXT("COVER") :
        Player->bIsCrouched ? TEXT("CROUCH") : Player->GetVelocity().Size2D()<2 ? TEXT("IDLE") :
        Player->Running()? TEXT("RUN") : TEXT("WALK");
    DrawRect(Ink,1166*Scale,40*Scale,234*Scale,48*Scale);
    Label(FString::Printf(TEXT("%s   /   %.1f m/s"),*State,Player->GetVelocity().Size2D()/100),1190,52,1.2f,White);
    const FVector P = Player->GetActorLocation();
    const bool PublicCross = P.X < -465 || FMath::Abs(P.X-195)<90 || FMath::Abs(P.X-2015)<90 || P.X>2415;
    const TCHAR* LaneName = P.Y < 100 ? TEXT("LEFT AISLE") : P.Y > 350 ? TEXT("RIGHT AISLE") : TEXT("CROSSING");
    DrawRect(Ink,1166*Scale,94*Scale,234*Scale,42*Scale);
    Label(PublicCross ? TEXT("CROSSOVER OPEN") : LaneName,1190,104,1.03f,PublicCross ? Mint : Gold);
    const auto& Watch=Player->TravellerSense;
    if (Watch.Suspicion>0)
    {
        DrawRect(Ink,1130*Scale,142*Scale,270*Scale,42*Scale);
        Label(FString::Printf(TEXT("4D   /   %s"),Watch.Label()),1144,152,1.f,Gold);
        DrawRect(Gold,1130*Scale,181*Scale,270*Watch.Suspicion*Scale,3*Scale);
    }
#if WITH_DEV_AUTOMATION_TESTS
    if (Player->bSenseDebug && !Inventory->Open()) DrawPerception(Player);
#endif
    const auto& Drill=Player->Drill();
    const bool Nearby=P.X>1950 && P.Y>130;
    DrawRect(Ink,40*Scale,311*Scale,374*Scale,(Nearby ? 74 : 43)*Scale);
    Label(Nearby ? TEXT("STANDOFF    /    REHEARSAL") : TEXT("Standoff    /    End of right aisle"),61,320,1.f,Gold);
    if (Nearby)
    {
        const bool Waiting=Drill.Stage()==EPHDrill::Waiting;
        Label(Waiting ? TEXT("Q / LT   Cover at the gold rail") : Drill.Objective(),61,350,1.04f,Drill.Restrained() ? Mint : White);
        if (Waiting && FPHIntervention::AtShield(P))
        {
            DrawRect(Ink,490*Scale,(Bottom-182)*Scale,460*Scale,56*Scale);
            Label(TEXT("Q / LT    Take cover and assess"),552,Bottom-167,1.15f,Gold);
        }
    }
    auto* Target = Player->InteractionTarget();
    FString Note=Inventory->Message();
    if (Note.IsEmpty() && (!Target || Target->Observation.EqualTo(Player->LastObservation())))
        Note=Player->LastObservation().ToString();
    if (!Note.IsEmpty())
    {
        float W,H;
        GetTextSize(Note,W,H,GEngine->GetMediumFont(),1.2f);
        DrawRect(Ink,(695-W/2)*Scale,(Bottom-237)*Scale,(W+50)*Scale,47*Scale);
        Label(Note,720-W/2,Bottom-225,1.2f,White);
    }
    if (!Player->Vaulting() && (Target || Player->NearCart()))
    {
        if (Target)
        {
            const FVector Marker=Project(Target->GetComponentLocation());
            const float R=9*Scale;
            for (int S : {-1,1})
            {
                DrawLine(Marker.X-R,Marker.Y,Marker.X,Marker.Y+S*R,Gold,3*Scale);
                DrawLine(Marker.X+R,Marker.Y,Marker.X,Marker.Y+S*R,Gold,3*Scale);
            }
        }
        DrawRect(Ink,490*Scale,(Bottom-182)*Scale,460*Scale,56*Scale);
        FString Prompt = Target ? FString(TEXT("E / X    "))+Target->CurrentPrompt().ToString() :
            (Player->InCover() ? TEXT("Q / LT    Leave     SPACE / A    Vault") : TEXT("Q / LT    Cover     SPACE / A    Vault"));
        float W,H;
        GetTextSize(Prompt,W,H,GEngine->GetMediumFont(),1.25f);
        Label(Prompt,720-W/2,Bottom-167,1.25f,Gold);
    }
    DrawRect(Ink,0, (Bottom-57)*Scale,Canvas->SizeX,57*Scale);
    Label(TEXT("WASD  Move     Mouse  Look     Shift  Run     C  Crouch     Q  Cover     Space  Vault     E  Interact"),40,Bottom-40,1.1f,White);
    Label(TEXT("V / RB  Shoulder     T / Y  Tara"),1070,Bottom-40,1.1f,Gold);
    Label(TEXT("F2    /    Row 08 mission"),60,Nearby ? 396 : 365,1.f,White);
    if (Inventory->Open())
    {
        const float Top=FMath::Max(102.f,(Bottom-438)/2);
        DrawRect(Ink,946*Scale,Top*Scale,454*Scale,428*Scale);
        DrawRect(Gold,946*Scale,Top*Scale,454*Scale,3*Scale);
        Label(TEXT("MARSHAL KIT"),970,Top+18,1.5f,White);
        Label(TEXT("TAB   /   CLOSE"),1230,Top+22,1.f,Gold);
        float Y=Top+72;
        for (const auto& Item : PHItems::Catalog())
        {
            const bool Held=Kit.Held.Contains(Item.Id), Used=Kit.Used.Contains(Item.Id);
            const auto Color=FLinearColor::FromSRGBColor(FColor(Item.Color|0xff000000));
            DrawRect(Color,970*Scale,Y*Scale,5*Scale,41*Scale);
            Label(Item.Name,990,Y,1.15f,White);
            Label(Item.Seat,990,Y+23,0.9f,Gold);
            const bool Evidence=Item.Id==TEXT("Weapon.SealedCase") || Item.Id==TEXT("Poison.SealedSample");
            const TCHAR* Status=Used ? (Evidence ? TEXT("SECURED") : TEXT("USED")) : Held ? TEXT("CARRIED") : TEXT("FIND");
            Label(Status,1260,Y+9,1.f,Used ? Mint : Held ? Gold : White);
            Y+=59;
        }
        Label(TEXT("E   /   Use at the locker left of call panel"),970,Top+311,1.02f,White);
        Label(TEXT("F5   Save checkpoint       F9   Restore"),970,Top+350,1.02f,Gold);
        Label(Inventory->HasCheckpoint()? TEXT("Checkpoint ready   /   This session only") :
            TEXT("No checkpoint   /   This session only"),970,Top+381,0.98f,White);
    }
}
