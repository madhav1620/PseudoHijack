#include "World/PHRowEight.h"
#include "World/PHCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "MovieScene.h"
#include "Tracks/MovieSceneCameraCutTrack.h"
#include "Sections/MovieSceneCameraCutSection.h"

namespace
{
    struct FOpeningShot
    {
        const TCHAR* Name;
        double Start;
        FVector From, To, Focus;
        float Fov;
    };

    // Cabin coordinates are generated at runtime. Bind each cut to this world's camera.
    const FOpeningShot OpeningShots[]={
        {TEXT("Aisle"),0,{1206,474,92},{1203,473,79},{1067,440,38},60},
        {TEXT("Bell"),.78,{1120,151,130},{1116,159,109},{1047,167,99},48},
        {TEXT("Faiz"),3.5,{1376,180,145},{1360,199,148},{1215,330,140},48},
        {TEXT("Witness"),6.5,{1370,24,157},{1350,37,157},{1284,79,149},52}
    };
    constexpr double OpeningLength=10.;
}

void FPHRowEight::BuildTray(AActor* Rig)
{
    auto* Tray=NewObject<USceneComponent>(Rig);
    Tray->SetupAttachment(Rig->GetRootComponent());
    Tray->RegisterComponent();
    ServiceTray=Tray;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Add=[&](FVector P,FVector Size,uint32 Tint)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(Rig);
        Piece->SetupAttachment(Tray);
        Piece->SetStaticMesh(Cube);
        Piece->SetRelativeLocation(P);
        Piece->SetRelativeScale3D(Size/100.);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
            FLinearColor::FromSRGBColor(FColor(0xff000000|Tint)));
        Piece->RegisterComponent();
    };
    Add({0,0,0},{39,26,1.7},0x667786);
    Add({0,0,.8},{36,23,.7},0xb6c0c6);
    for (double S : {-1.,1.})
    {
        Add({18.8*S,0,1.3},{1.5,26,2.2},0x53657b);
        Add({0,12.5*S,1.3},{39,1,2.2},0x53657b);
    }
    CrashTray(1);
}

void FPHRowEight::CrashTray(float Age)
{
    const float Fall=FMath::Clamp(Age/.44f,0.f,1.f);
    const float Bounce=FMath::Max(0.f,1-(Age-.44f)/.45f);
    const float Lift=Age<.44f ? 95*(1-Fall*Fall) : 6*Bounce*FMath::Abs(FMath::Sin(20*(Age-.44f)));
    ServiceTray->SetRelativeLocationAndRotation(FVector(1040+Fall*31,440,2+Lift),
        FRotator(0,Fall*47,46*FMath::Sin(PI*Fall)));
}

void FPHRowEight::StartOpening()
{
    auto* PC=Cast<APlayerController>(Pawn->GetController());
    if (!PC) return;
    Traveller->SetRelativeLocationAndRotation({1284,79,0},FRotator(0,-36,0));
    Traveller->SetVisibility(true,true);
    DropBag(36);
    ServiceTray->SetVisibility(true,true);
    CrashTray(0);
    // Two short metal impacts before the bag bell. A skip cancels this sound as well.
    auto* Clatter=NewObject<USoundWaveProcedural>();
    Clatter->SetSampleRate(24000);
    Clatter->NumChannels=1;
    Clatter->Duration=.95f;
    FRandomStream Noise(406);
    TArray<int16> PCM;
    for (int I=0; I<22800; ++I)
    {
        float Sample=0;
        for (float Start : {.44f,.61f})
        {
            const float T=I/24000.f-Start;
            if (T>=0) Sample+=(Start<.5f ? 1.f : .42f)*(3600*Noise.FRandRange(-1.f,1.f)*FMath::Exp(-48*T)+
                1800*(FMath::Sin(3490*T)+FMath::Sin(8320*T))*FMath::Exp(-15*T));
        }
        PCM.Add(int16(Sample));
    }
    Clatter->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    Ring=UGameplayStatics::SpawnSoundAtLocation(Pawn,Clatter,{1071,440,35});
    if (Ring.IsValid()) Ring->FadeOut(.95f,0);
    PreviousView=PC->GetViewTarget();
    PreviousAim=PC->GetControlRotation();
    ULevelSequence* Sequence=NewObject<ULevelSequence>(GetTransientPackage(),NAME_None,RF_Transient);
    Sequence->Initialize();
    UMovieScene* Scene=Sequence->GetMovieScene();
    const auto Rate=Scene->GetTickResolution();
    Scene->SetPlaybackRange(FFrameNumber(0),Rate.AsFrameNumber(OpeningLength).Value);
    auto* Track=CastChecked<UMovieSceneCameraCutTrack>(Scene->AddCameraCutTrack(UMovieSceneCameraCutTrack::StaticClass()));
    TArray<FMovieSceneObjectBindingID> Bindings;
    for (const auto& Shot : OpeningShots)
    {
        auto* Camera=Pawn->GetWorld()->SpawnActor<ACameraActor>(Shot.From,(Shot.Focus-Shot.From).Rotation());
        if (!Camera) { StopOpening(); return; }
        Shots.Add(Camera);
        Camera->GetCameraComponent()->SetConstraintAspectRatio(false);
        Camera->GetCameraComponent()->SetFieldOfView(Shot.Fov);
        const FGuid Id=Scene->AddPossessable(Shot.Name,ACameraActor::StaticClass());
        Bindings.Add(UE::MovieScene::FRelativeObjectBindingID(Id));
        Track->AddNewCameraCut(Bindings.Last(),Rate.AsFrameNumber(Shot.Start));
    }
    ALevelSequenceActor* Actor=nullptr;
    auto* Player=ULevelSequencePlayer::CreateLevelSequencePlayer(Pawn,Sequence,{},Actor);
    Opening=Actor;
    if (!Player || !Actor) { StopOpening(); return; }
    for (int32 I=0; I<Shots.Num(); ++I) Actor->SetBinding(Bindings[I],{Shots[I].Get()});
    Player->Play();
}

void FPHRowEight::MoveOpeningCameras()
{
    for (int32 I=0; I<Shots.Num(); ++I)
    {
        const auto& Shot=OpeningShots[I];
        if (Clock<Shot.Start || !Shots[I].IsValid()) continue;
        const double End=Shots.IsValidIndex(I+1) ? OpeningShots[I+1].Start : OpeningLength;
        const FVector Eye=FMath::Lerp(Shot.From,Shot.To,FMath::SmoothStep(Shot.Start,End,double(Clock)));
        Shots[I]->SetActorLocationAndRotation(Eye,(Shot.Focus-Eye).Rotation());
    }
}

void FPHRowEight::StopOpening()
{
    if (!Opening.IsValid() && Shots.IsEmpty()) return;
    if (Opening.IsValid())
    {
        if (auto* Player=Opening->GetSequencePlayer()) Player->Stop();
        Opening->Destroy();
        Opening.Reset();
    }
    if (auto* PC=Cast<APlayerController>(Pawn->GetController()))
    {
        PC->SetViewTarget(PreviousView.IsValid() ? PreviousView.Get() : Pawn);
        PC->SetControlRotation(PreviousAim);
    }
    for (auto Camera : Shots) if (Camera.IsValid()) Camera->Destroy();
    Shots.Reset();
    PreviousView.Reset();
}

void FPHRowEight::FinishOpening()
{
    if (Beat!=EPHBeat::Intro) return;
    Traveller->SetVisibility(false,true);
    CrashTray(1);
    DropBag(0);
    if (Ring.IsValid()) Ring->Stop();
    if (!bBell) SoundBell();
    if (Ring.IsValid()) Ring->Stop();
    Ring.Reset();
    StopOpening();
    EndConversation();
    Beat=EPHBeat::Approach;
    Clock=0;
}
