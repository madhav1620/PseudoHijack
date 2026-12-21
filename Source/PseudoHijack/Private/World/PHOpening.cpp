#include "World/PHRowEight.h"
#include "World/PHCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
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
        {TEXT("Aisle"),0,{1590,-18,207},{1500,-18,187},{1050,3,114},68},
        {TEXT("Bell"),1.1,{1142,163,123},{1123,166,109},{1047,167,92},42},
        {TEXT("Faiz"),3.5,{1218,126,137},{1232,176,145},{1260,340,145},46},
        {TEXT("Witness"),6.5,{1126,44,148},{1103,62,147},{1045,123,140},55}
    };
    constexpr double OpeningLength=10.;
}

void FPHRowEight::StartOpening()
{
    auto* PC=Cast<APlayerController>(Pawn->GetController());
    if (!PC) return;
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
    if (!bBell) SoundBell();
    if (Ring.IsValid()) Ring->Stop();
    Ring.Reset();
    StopOpening();
    Beat=EPHBeat::Approach;
    Clock=0;
}
