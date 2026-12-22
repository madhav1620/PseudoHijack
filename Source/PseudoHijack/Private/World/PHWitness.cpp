#include "World/PHCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"
#include "World/PHVoiceKeys.inl"

void APHCharacter::LoadWitnessAssets()
{
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> WitnessMesh(TEXT("/Game/Characters/Witness/SK_TaraSeat"));
    SeatedTara=WitnessMesh.Object;
    // Each speaker has an open and a leading variant. Silence omits the question.
    for (const TCHAR* Name : {TEXT("AskOpen"),TEXT("AskLead"),TEXT("TaraOpen"),TEXT("TaraLead"),
                              TEXT("LeelaOpen"),TEXT("LeelaLead"),TEXT("JosephOpen"),TEXT("JosephLead"),
                              TEXT("PhoneTurn"),TEXT("PenRequest"),TEXT("PenThanks"),TEXT("CabinClaim"),TEXT("CoatPrompt")})
    {
        ConstructorHelpers::FObjectFinder<USoundWave> Recording(
            *FString::Printf(TEXT("/Game/Audio/VO/Scratch/VO_Temp_%s"),Name));
        ScratchLines.Add(Recording.Object);
    }
}

void FPHRowEight::SeatWitness(AActor* Rig)
{
    auto* Body=NewObject<USkeletalMeshComponent>(Rig);
    Body->SetupAttachment(Rig->GetRootComponent());
    Body->SetSkeletalMesh(Pawn->SeatedTara);
    Body->SetRelativeLocation({1040,130,0});
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetCanEverAffectNavigation(false);
    Body->RegisterComponent();
    Face=Body;
    Figures.Add(Body);
}

void FPHRowEight::StartConversation()
{
    auto* PC=Cast<APlayerController>(Pawn->GetController());
    if (!PC || !Face.IsValid()) return;
    const FVector Eye(1103,62,147);
    const FRotator Aim=(FVector(1045,123,140)-Eye).Rotation();
    auto* Shot=Pawn->GetWorld()->SpawnActor<ACameraActor>(Eye,Aim);
    if (!Shot) return;
    Closeup=Shot;
    PreviousView=PC->GetViewTarget();
    PreviousAim=PC->GetControlRotation();
    bWasHidden=Pawn->GetMesh()->bHiddenInGame;
    Shot->GetCameraComponent()->SetConstraintAspectRatio(false);
    Shot->GetCameraComponent()->SetFieldOfView(55);
    Pawn->GetMesh()->SetHiddenInGame(true);
    PC->SetViewTarget(Shot);
    FaceTime=0;
}

void FPHRowEight::EndConversation()
{
    if (Voice.IsValid()) Voice->Stop();
    Voice.Reset();
    CurrentLine=INDEX_NONE;
    if (Face.IsValid()) Face->ClearMorphTargets();
    if (Closeup.IsValid() || PreviousView.IsValid())
    {
        if (auto* PC=Cast<APlayerController>(Pawn->GetController()))
        {
            PC->SetViewTarget(PreviousView.IsValid() ? PreviousView.Get() : Pawn);
            PC->SetControlRotation(PreviousAim);
        }
        Pawn->GetMesh()->SetHiddenInGame(bWasHidden);
        if (Closeup.IsValid()) Closeup->Destroy();
        Closeup.Reset();
        PreviousView.Reset();
    }
}

float FPHRowEight::LineDuration() const
{
    if (!Pawn || !Pawn->ScratchLines.IsValidIndex(CurrentLine)) return 0;
    const auto* Wave=Pawn->ScratchLines[CurrentLine].Get();
    return Wave ? Wave->GetDuration() : (Asking() ? 1.3f : 3.f);
}

bool FPHRowEight::SpeakingLine() const
{
    return CurrentLine!=INDEX_NONE && LineTime<LineDuration()+.14f;
}

void FPHRowEight::ReplaySpeech()
{
    if (Beat!=EPHBeat::Testimony || Menu!=EPHMenu::Closed) return;
    if (Face.IsValid()) Face->ClearMorphTargets();
    React();
}

void FPHRowEight::PlayLine(int32 Index)
{
    if (Voice.IsValid()) Voice->Stop();
    Voice.Reset();
    CurrentLine=Index;
    LineTime=0;
    USoundWave* Sound=Pawn->ScratchLines[Index];
    if (!Sound) return;
    auto* Player=UGameplayStatics::CreateSound2D(Pawn,Sound,Enabled(3) ? 1.24f : .86f);
    if (!Player) return; // Captions and pose timing still work with audio disabled.
    Voice=Player;
    if (!FApp::UseFixedTimeStep())
    {
        Player->OnAudioPlaybackPercentNative.AddWeakLambda(Pawn,
            [this](const UAudioComponent* Source,const USoundWave* Wave,float Fraction)
            {
                if (Voice.Get()==Source && Wave && Fraction>0 && Fraction<1)
                    LineTime=FMath::Max(LineTime,Fraction*Wave->GetDuration());
            });
    }
    Player->Play();
}

float FPHRowEight::MouthWeight() const
{
    return Face.IsValid() ? Face->GetMorphTarget(TEXT("Speak")) : 0.f;
}

void FPHRowEight::TickConversation(float Dt)
{
    if (Beat!=EPHBeat::Question && Beat!=EPHBeat::Testimony) return;
    FaceTime+=Dt;
    LineTime+=Dt;
    if (Asking() && !SpeakingLine()) PlayLine(CurrentLine+2);
    if (!Face.IsValid() || !Closeup.IsValid()) return;
    auto* Body=Face.Get();
    const bool Speaking=(CurrentLine==2 || CurrentLine==3) && LineTime<LineDuration();
    float Open=0,Roundness=0;
    if (Speaking)
    {
        const TConstArrayView<FSpeechKey> Keys=CurrentLine==3 ?
            TConstArrayView<FSpeechKey>(TaraLeadKeys) : TConstArrayView<FSpeechKey>(TaraOpenKeys);
        // Map the phoneme track to the cooked take, including its closed-mouth tail.
        const float Ms=LineTime*Keys.Last().Ms/FMath::Max(LineDuration(),.001f);
        // Anticipate the next phone briefly, with a closed mouth across pauses.
        for (int32 I=1; I<Keys.Num(); ++I)
        {
            const auto& A=Keys[I-1];
            const auto& B=Keys[I];
            if (Ms>=B.Ms) continue;
            const float Alpha=FMath::SmoothStep(float(FMath::Max(A.Ms,B.Ms-56)),float(B.Ms),Ms);
            Open=FMath::Lerp(A.Open,B.Open,Alpha);
            Roundness=FMath::Lerp(A.Round,B.Round,Alpha);
            break;
        }
    }
    const float BlinkPhase=FMath::Fmod(FaceTime+.75f,3.2f);
    const float Blink=1-FMath::SmoothStep(.012f,.105f,FMath::Abs(BlinkPhase-.11f));
    const float Reaction=Speaking ? FMath::SmoothStep(0.f,.23f,LineTime)*(1-FMath::SmoothStep(.42f,1.1f,LineTime)) : 0;
    Body->SetMorphTarget(TEXT("Speak"),Open);
    Body->SetMorphTarget(TEXT("Round"),Roundness);
    Body->SetMorphTarget(TEXT("Blink"),Blink);
    Body->SetMorphTarget(TEXT("Concern"),.25f+Reaction*(CurrentLine==3 ? .74f : .35f));
    Body->SetMorphTarget(TEXT("Nod"),.12f+.1f*FMath::Sin(FaceTime*2.5f)+.69f*Reaction);
}
