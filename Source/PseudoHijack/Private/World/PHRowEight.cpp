#include "World/PHRowEight.h"
#include "InputActionValue.h"
#include "Dialogue/PHTaraDialogue.h"
#include "World/PHCharacter.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "World/PHGameMode.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    const FVector RowTenAnchor(1370,-18,94), Tara(1040,57,0);

}

void FPHRowEight::BuildFigures(AActor* Rig)
{
    auto* Mode=Rig->GetWorld()->GetAuthGameMode<APHGameMode>();
    BuildBottle(Rig);
    BuildTray(Rig);
    SeatWitness(Rig);
    Traveller=Mode->AddRole(Rig,TEXT("Meera"),{2040,77,0},-75);
    Traveller->SetVisibility(false,true);
    Figures.Add(Mode->AddRole(Rig,TEXT("Leela"),{983,-85,0},25));
    Figures.Add(Mode->AddRole(Rig,TEXT("Joseph"),{930,45,0},-15));
    Figures.Add(Mode->AddRole(Rig,TEXT("Faiz"),FPHGuard::Post,-90));
    Figures.Add(Mode->AddRole(Rig,TEXT("Arjun"),RowTenAnchor,180,true));
    Figures.Add(Mode->AddRole(Rig,TEXT("Meera"),RowTenAnchor,180,true));
}

void FPHRowEight::Begin(APHCharacter* Player,AActor* Rig,UPHNarrativeSubsystem* Session)
{
    Pawn=Player;
    Story=Session;
    Story->StartCampaign();
    Record=Story->GetSnapshot();
    Boarding=Story->Resume.Boarding;
    for (auto* Part : Rig->GetComponentsByTag(USceneComponent::StaticClass(),TEXT("TaraBag")))
        BagParts.Add(CastChecked<USceneComponent>(Part));
    BuildFigures(Rig);
    ResetApproach();
    if (Story->Resume.Prompt==TEXT("A") || Story->Resume.Anchor()==TEXT("Testimony"))
        Pawn->SetActorLocation(FVector(1125,-18,RowTenAnchor.Z));
    if (Record.Question!=EPHQuestion::Unasked)
    {
        TaraCaption=FPHTaraDialogue::Read(Record).Caption;
        if (Story->Resume.Anchor()==TEXT("Testimony"))
        {
            Beat=EPHBeat::Testimony;
            Speaker=Story->Resume.Delivered;
            StartConversation();
            React();
        }
        else ShowReport();
    }
    else if (Story->Resume.Prompt==TEXT("A"))
    {
        Route=FPHStorySnapshot::PathFromId(Story->Resume.Route);
        Retries=Story->Resume.Retries;
        Prompt.Begin(Record,TEXT("A"));
        Prompt.bPaused=Story->PauseChoices;
        Beat=EPHBeat::Question;
        StartConversation();
    }
    else if (Story->Resume.Anchor()==TEXT("RowTen"))
    {
        Retries=Story->Resume.Retries;
        Beat=EPHBeat::Approach;
    }
    else
    {
#if WITH_DEV_AUTOMATION_TESTS
        // Focused automation starts at the crash. The full walkthrough starts at boarding.
        for (const TCHAR* Flag : {TEXT("PHRowReview"),TEXT("PHOpeningTest"),TEXT("PHInterventionTest"),
            TEXT("PHCueTest"),TEXT("PHRowTest"),TEXT("PHSaveTest"),TEXT("PHStatementTest")})
            if (FParse::Param(FCommandLine::Get(),Flag)) { StartOpening(); return; }
#endif
        BeginBoarding(Rig);
    }
}

void FPHRowEight::ShowReport()
{
    // The recap itself presents all three statements, even after a skip or level reload.
    Story->RecordAccounts(Record.SceneInstance);
    Record=Story->GetSnapshot();
    Route=Record.Approach();
    Retries=Record.Decisions[0].Challenges;
    Beat=EPHBeat::Report;
}

void FPHRowEight::RetryApproach()
{
    if (Beat!=EPHBeat::Approach || Menu!=EPHMenu::Closed || Story->Restoring()) return;
    ResetApproach();
    RetryHint=TEXT("Row 10     /     Try the left aisle or blend with the group.");
    Warning=2.5f;
}

void FPHRowEight::ResetApproach()
{
    Pawn->Run(FInputActionValue(false));
    Pawn->UnCrouch();
    Pawn->GetCharacterMovement()->StopMovementImmediately();
    Pawn->ConsumeMovementInputVector();
    Pawn->SetActorLocationAndRotation(RowTenAnchor,FRotator(0,180,0));
    Pawn->GetController()->SetControlRotation(FRotator(-12,180,0));
    Route=EPHPath::None;
    FaizSense={};
    Window=0;
    bGroup=bRear=bRight=false;
    Figures[WalkerA]->SetVisibility(false,true);
    Figures[WalkerB]->SetVisibility(false,true);
    Patrol={};
    ResetBottle();
#if WITH_DEV_AUTOMATION_TESTS
    LastSource=TEXT("None");
#endif
    Reports=0;
    ReportDelay=ReportCooldown=ReportFlash=0;
    Pawn->GetWorld()->GetAuthGameMode<APHGameMode>()->ResetPassengers();
    AlertTime=0;
    Listeners=0;
    if (WarningSound.IsValid()) WarningSound->Stop();
    Figures[Crew]->SetRelativeRotation(FRotator(0,25,0));
    Figures[Joseph]->SetRelativeRotation(FRotator(0,-15,0));
    PoseGuard(0);
}

void FPHRowEight::PoseGuard(float Speed)
{
    auto* Mesh=CastChecked<USkeletalMeshComponent>(Figures[Faiz].Get());
    Mesh->SetRelativeLocationAndRotation(Patrol.Position,FRotator(0,Patrol.Yaw,0));
    Pawn->GetWorld()->GetAuthGameMode<APHGameMode>()->SetGait(Mesh,Speed,bGuardMoving!=(Speed>0));
    bGuardMoving=Speed>0;
}

void FPHRowEight::WarnCabin()
{
    AlertTime=2.f;
    Listeners=0;
    const FVector Mouth=Patrol.Position+FVector(0,0,157);
    Pawn->GetWorld()->GetAuthGameMode<APHGameMode>()->StartlePassengers(Pawn,Mouth);
    for (int I : {Crew,Joseph})
    {
        const FVector Ear=Figures[I]->GetComponentLocation()+FVector(0,0,155);
        if (FVector::DistSquared(Ear,Mouth)<FMath::Square(550.) &&
            FPHPerception::Clear(Pawn->GetWorld(),Pawn,Mouth,Ear))
            Listeners|=1<<I;
    }
    // The warning carries the sender's location only. Witnesses never learn the player's position.
    auto* Tone=NewObject<USoundWaveProcedural>();
    Tone->SetSampleRate(24000);
    Tone->NumChannels=1;
    Tone->Duration=.5f;
    TArray<int16> PCM;
    PCM.Reserve(12000);
    for (int I=0; I<12000; ++I)
    {
        const double T=(I%6000)/24000.;
        const double Envelope=T<.17 ? FMath::Square(FMath::Sin(PI*T/.17)) : 0.;
        PCM.Add(int16(3800*Envelope*FMath::Sin(2*PI*T*((I<6000 ? 1440 : 1200)+320*T))));
    }
    Tone->QueueAudio(reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16));
    WarningSound=UGameplayStatics::SpawnSoundAtLocation(Pawn,Tone,Mouth);
    if (WarningSound.IsValid()) WarningSound->FadeOut(.5f,0);
}

void FPHRowEight::WitnessSprint(FVector Eye,FVector Sighting)
{
    if (Beat!=EPHBeat::Approach || Window>0 || bGroup || ReportCooldown>0 || ReportDelay>0) return;
    // One passenger calls attention to a location. No continuous tracking after contact.
    Reporter=Eye;
    ReportPoint=Sighting;
    ReportDelay=.55f;
}

void FPHRowEight::UpdateGuard(float Dt,bool CanSee)
{
    const FVector Eye=Patrol.Position+FVector(0,0,159);
    Pawn->Observe(FaizSense,Dt,Eye,Figures[Faiz]->GetForwardVector(),CanSee);
    TOptional<FVector> Cue;
    ReportCooldown=FMath::Max(0.f,ReportCooldown-Dt);
    ReportFlash=FMath::Max(0.f,ReportFlash-Dt);
    if (ReportDelay>0)
    {
        ReportDelay=FMath::Max(0.f,ReportDelay-Dt);
        if (Window>0 || bGroup || Pawn->IsCrouched() || Pawn->GetVelocity().Size2D()<=APHCharacter::WalkSpeed+30)
            ReportDelay=0;
        else if (ReportDelay==0)
        {
            ReportCooldown=6.f;
            if (FVector::DistSquared(Eye,Reporter)<FMath::Square(620.) &&
                FPHPerception::Clear(Pawn->GetWorld(),Pawn,Reporter,Eye))
            {
                Cue=ReportPoint;
                ++Reports;
                ReportFlash=1.6f;
            }
        }
    }
    // First-hand evidence supersedes a delayed report.
    if (FaizSense.bSawTarget || FaizSense.bHeardStep) Cue=Pawn->GetActorLocation();
#if WITH_DEV_AUTOMATION_TESTS
    if (Cue.IsSet() && Window<=0)
        LastSource=FaizSense.bSawTarget ? TEXT("Sight") : FaizSense.bHeardStep ? TEXT("Footstep") : TEXT("Report");
    const auto Before=Patrol.Task;
#endif
    const int Previous=Patrol.Signals;
    Patrol.Step(Dt,Cue,Window>0);
#if WITH_DEV_AUTOMATION_TESTS
    if (Pawn->bSenseDebug && Before!=Patrol.Task)
        UE_LOG(LogTemp,Display,TEXT("PHSense t=%.2f task=%s at=%s cue=%s last=%s suspicion=%.2f"),
            Clock,Patrol.Status(),*Patrol.Position.ToCompactString(),LastSource,*Patrol.LastCue.ToCompactString(),FaizSense.Suspicion);
#endif
    PoseGuard(Patrol.Speed);
    if (Patrol.Signals!=Previous) WarnCabin();
    AlertTime=FMath::Max(0.f,AlertTime-Dt);
    if (AlertTime==0) Listeners=0;
    for (int I : {Crew,Joseph})
    {
        auto* Actor=Figures[I].Get();
        const float Target=(Listeners & (1<<I)) ? (Patrol.Position-Actor->GetComponentLocation()).Rotation().Yaw :
            (I==Crew ? 25.f : -15.f);
        const float Yaw=FMath::FixedTurn(float(Actor->GetRelativeRotation().Yaw),Target,Dt*140.f);
        Actor->SetRelativeRotation(FRotator(0,Yaw,0));
    }
}

void FPHRowEight::SoundBell()
{
    // Original mono brass cue. Record hearing at the caption, never at bag inspection.
    auto* Tone=NewObject<USoundWaveProcedural>();
    Tone->SetSampleRate(24000);
    Tone->NumChannels=1;
    TArray<int16> Samples;
    Samples.Reserve(24000);
    for (int I=0; I<24000; ++I)
    {
        const double T=I/24000.;
        Samples.Add(int16(9000*FMath::Exp(-6*T)*(FMath::Sin(2*PI*1260*T)+.4*FMath::Sin(2*PI*3155*T))));
    }
    Tone->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    Ring=UGameplayStatics::SpawnSoundAtLocation(Pawn,Tone,{1047,167,92});
    Story->RecordBell(Record.SceneInstance);
    Record=Story->GetSnapshot();
    bBell=true;
}

bool FPHRowEight::NearTara() const
{
    const FVector P=Pawn->GetActorLocation();
    return Route!=EPHPath::None && FVector::Dist2D(P,Tara)<145 && P.Y<96 &&
        !Pawn->GetWorld()->LineTraceTestByChannel(P,Tara+FVector(0,0,125),ECC_Visibility,
            FCollisionQueryParams(NAME_None,false,Pawn));
}

void FPHRowEight::UpdateGroup(bool Joining)
{
    const FVector P=Pawn->GetActorLocation();
    // Stagger the returnees behind the marshal. Fall into single file at row eight
    // so the lead walker cannot clip Tara, Joseph or the bag.
    const double Space=FMath::SmoothStep(1110.,1340.,P.X);
    const float Speed=-Pawn->GetVelocity().X;
    auto* Mode=Pawn->GetWorld()->GetAuthGameMode<APHGameMode>();
    for (int J=0; J<2; ++J)
    {
        auto* Walker=CastChecked<USkeletalMeshComponent>(Figures[WalkerA+J].Get());
        const FVector Slot(P.X+78*(J+1),-18+(J ? -54 : 54)*Space,0);
        Walker->SetRelativeLocation(Slot);
        const float Pace=FMath::Abs(Speed)>2 ? Speed : 0;
        Mode->SetGait(Walker,Pace,Joining || bWalking[J]!=(Pace!=0),J==1);
        bWalking[J]=Pace!=0;
    }
}

bool FPHRowEight::GroupClear() const
{
    if (!bGroup) return false;
    const FVector A=Figures[WalkerA]->GetComponentLocation(), B=Figures[WalkerB]->GetComponentLocation();
    return A.X-Pawn->GetActorLocation().X>=70 && B.X-A.X>=70 &&
        FMath::Abs(A.Y+18)<60 && FMath::Abs(B.Y+18)<60;
}

void FPHRowEight::Tick(float Dt)
{
    if (Menu!=EPHMenu::Closed || Story->Restoring()) return;
    Clock+=Dt;
    if (Beat==EPHBeat::Boarding || Beat==EPHBeat::Packet || Beat==EPHBeat::Coat)
    {
        TickBoarding(Dt);
        return;
    }
    TickConversation(Dt);
    if (Ring.IsValid() && Clock>=2.4f && Beat==EPHBeat::Intro) { Ring->Stop(); Ring.Reset(); }
    if (Beat==EPHBeat::Intro)
    {
        if (Clock-Dt<1.f) CrashTray(Clock);
        if (!bBell)
        {
            const float Fall=FMath::Clamp((Clock-.83f)/.27f,0.f,1.f);
            DropBag(36.f*(1-Fall*Fall));
            if (Clock>=1.1f) SoundBell();
        }
        if (Clock>=6.5 && CurrentLine!=CoatPrompt) PlayLine(CoatPrompt);
        else if (Clock>=3.5 && Clock<6.5 && CurrentLine!=CabinClaim) PlayLine(CabinClaim);
        MoveOpeningCameras();
        if (Clock>=10 || !Opening.IsValid()) FinishOpening();
        return;
    }
    if (Beat==EPHBeat::Question)
    {
        if (Prompt.Advance(Dt)) Answer(0);
        return;
    }
    if (Beat!=EPHBeat::Approach) return;
    const FVector P=Pawn->GetActorLocation();
    Window=FMath::Max(0.f,Window-Dt);
    Warning=FMath::Max(0.f,Warning-Dt);
    if (P.X>1890 && P.Y>350) bRear=true;
    if (P.Y>350) bRight=true;
    if (P.Y<100 && P.X>1550) bRear=bRight=false;
    if (P.X>=1300 && P.Y<100 && !bRight) Route=EPHPath::None;
    if (P.Y>350) Route=EPHPath::None;
    if (bGroup && (Pawn->Running() || Pawn->IsCrouched() || P.X>1490 || P.Y>90))
    {
        bGroup=false;
        Figures[WalkerA]->SetVisibility(false,true);
        Figures[WalkerB]->SetVisibility(false,true);
    }
    if (bGroup) UpdateGroup(false);
    const bool Crossing=P.X<1520 && P.X>1180 && P.Y>98 && P.Y<350;
    const bool Left=P.X<1300 && P.X>1085 && P.Y<=98;
    const bool Hidden=Window>0 || (Left && (Pawn->IsCrouched() || bGroup));
    UpdateGuard(Dt,(Crossing || Left) && !Hidden);
    TickBottle(Dt);
    if (P.Y<100 && bRight && Window>0 && bRear) Route=EPHPath::Rear;
    if (P.X<1230 && P.Y<98 && Route!=EPHPath::Rear && !bRight)
    {
        if (bGroup) Route=EPHPath::Group;
        else if (Pawn->IsCrouched()) Route=EPHPath::Low;
        else if (WalkWindow()>0 && !Pawn->Running() && P.X<=1140 && FaizSense.Suspicion==0)
            Route=Patrol.Watch==EPHWatch::Spill ? EPHPath::Spill : EPHPath::Timed;
    }
    if (FaizSense.Notice==EPHNotice::Detected || (P.X<1120 && Route==EPHPath::None) ||
        (P.X<1190 && P.Y>100) || (P.X<1580 && P.Y<95 && bRight && Route!=EPHPath::Rear && Window<=0))
    {
#if WITH_DEV_AUTOMATION_TESTS
        LastRetry=FaizSense.Notice==EPHNotice::Detected ? TEXT("Detected") :
            P.X<1120 && Route==EPHPath::None ? TEXT("No approach") :
            P.X<1190 && P.Y>100 ? TEXT("Forward limit") : TEXT("Rear timing");
        if (Pawn->bSenseDebug) UE_LOG(LogTemp,Display,TEXT("PHSense retry=%s at=%s"),LastRetry,*P.ToCompactString());
#endif
        RetryHint=FaizSense.Notice==EPHNotice::Detected ?
            TEXT("Faiz spotted you. Crouch before leaving row 10.") :
            P.X<1120 && Route==EPHPath::None ? TEXT("You reached row 08 exposed. Blend at row 10 first.") :
            P.X<1190 && P.Y>100 ? TEXT("The front crossing is watched. Stay in the left aisle.") :
            TEXT("The distraction ended. Cross back while the timer is running.");
        ++Retries;
        ResetApproach();
        Warning=3;
    }
}

void FPHRowEight::ToggleMap()
{
    if (Beat!=EPHBeat::Report || Review.Active()) return;
    if (Map.Active()) { Map.Close(); return; }
    Map.RunCount=Story->RecapCount();
    Map.Show(Story->Recap(0));
}

void FPHRowEight::Use()
{
    if (Beat==EPHBeat::Boarding || Beat==EPHBeat::Packet || Beat==EPHBeat::Coat)
    {
        UseBoarding();
        return;
    }
    if (Beat==EPHBeat::Statement) { Answer(2); return; }
    if (Map.Active())
    {
        Map.Run=(Map.Run+1)%Map.RunCount;
        Map.Show(Story->Recap(Map.Run),Map.Chapter);
        return;
    }
    if (Beat==EPHBeat::Report)
    {
        Review.Inspect(Record);
        return;
    }
    if (Beat==EPHBeat::Intro)
    {
        FinishOpening();
        return;
    }
    if (Beat==EPHBeat::Question && Prompt.bWarning)
    {
        Prompt.bWarning=false;
        return;
    }
    if (Beat==EPHBeat::Testimony)
    {
        if (++Speaker>=3) { EndConversation(); ShowReport(); }
        else
        {
            Story->Checkpoint(NAME_None,EPHPath::None,0,Speaker);
            React();
        }
        return;
    }
    if (Beat!=EPHBeat::Approach) return;
    const FVector P=Pawn->GetActorLocation();
    if (NearTara())
    {
        if (!Prompt.Begin(Record,TEXT("A"))) return;
        Prompt.bPaused=Story->PauseChoices;
        Story->Checkpoint(Prompt.Id,Route,Retries);
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        Pawn->ConsumeMovementInputVector();
        ReportDelay=ReportFlash=0;
        PoseGuard(0);
        if (WarningSound.IsValid()) WarningSound->Stop();
        Beat=EPHBeat::Question;
        StartConversation();
        Figures[WalkerA]->SetVisibility(false,true);
        Figures[WalkerB]->SetVisibility(false,true);
    }
    else if (bRear && P.Y>350 && P.X>1200 && P.X<1640)
        Window=12;
    else if (P.Y<90 && P.X>=1300 && P.X<1480 && !Pawn->IsCrouched() && !bRight)
    {
        bGroup=!bGroup;
        if (bGroup) UpdateGroup(true);
        Figures[WalkerA]->SetVisibility(bGroup,true);
        Figures[WalkerB]->SetVisibility(bGroup,true);
    }
}

void FPHRowEight::Answer(int32 Index)
{
    if (Beat==EPHBeat::Statement)
    {
        const FName Pages[]={TEXT("Sign"),TEXT("Silent"),TEXT("Accuse")};
        if (Index<0 || Index>=UE_ARRAY_COUNT(Pages) || Record.Decisions.Num()!=6) return;
        FPHDecisionRecord D;
        D.Id=TEXT("G");
        D.Option=Pages[Index];
        if (Story->CommitDecision(Record.SceneInstance,D)==EPHCommit::Applied)
            Record=Story->GetSnapshot();
        return;
    }
    if (Map.Active())
    {
        Map.Show(Story->Recap(Map.Run),Map.Chapter+(Index==0 ? -1 : 1));
        return;
    }
    if (Beat==EPHBeat::Report)
    {
        Review.Step(Record,Index==0 ? -1 : 1);
        return;
    }
    if (Beat!=EPHBeat::Question) return;
    const FName Option=Prompt.Option(Index);
    if (Option.IsNone()) return;
    const bool Timeout=Prompt.Remaining<=0;
    if (Prompt.Id==TEXT("E"))
    {
        FPHDecisionRecord Decision;
        Decision.Id=Prompt.Id;
        Decision.Option=Option;
        Decision.bTimedOut=Timeout;
        if (Story->CommitDecision(Prompt.Scene,Decision)==EPHCommit::Applied)
        {
            Record=Story->GetSnapshot();
            Beat=EPHBeat::Report;
        }
        return;
    }
    const auto Choice=Option==TEXT("Open") ? EPHQuestion::Open : EPHQuestion::Lead;
    const auto Commit=Story->CommitQuestion(Prompt.Scene,Choice,Timeout,Route,Retries);
    if (Commit!=EPHCommit::Applied) return;
    Record=Story->GetSnapshot();
    TaraCaption=FPHTaraDialogue::Read(Record).Caption;
    Beat=EPHBeat::Testimony;
    Speaker=0;
    React();
}

void FPHRowEight::React()
{
    // Turn toward Arjun on a leading question, toward each separate source otherwise.
    const bool Lead=Record.Question==EPHQuestion::Lead;
    if (Speaker==0)
    {
        PlayLine(Record.bTimedOut ? 2 : Lead ? 1 : 0);
        return;
    }
    EndConversation();
    PlayLine(2+Speaker*2+(Lead ? 1 : 0));
    const double Independent[]={88,-105,115};
    const double Echo[]={-20,34,-12};
    Figures[Speaker]->SetRelativeRotation(FRotator(0,Lead ? Echo[Speaker] : Independent[Speaker],0));
}

void FPHRowEight::ToggleTime()
{
    if (Beat==EPHBeat::Question) Prompt.Toggle();
}

const TCHAR* FPHRowEight::RouteName() const
{
    switch (Route)
    {
    case EPHPath::Group: return TEXT("Passenger cover");
    case EPHPath::Low: return TEXT("Low approach");
    case EPHPath::Rear: return TEXT("Rear diversion");
    case EPHPath::Timed: return TEXT("Timed walk");
    case EPHPath::Spill: return TEXT("Bottle diversion");
    default: return TEXT("Choose your approach");
    }
}

FString FPHRowEight::Hint() const
{
    const FVector P=Pawn->GetActorLocation();
    if (ReportDelay>0) return TEXT("A passenger noticed you. Slow down to avoid a report.");
    if (ReportFlash>0) return TEXT("A passenger called out your last position.");
    if (NearTara()) return TEXT("E / X     Speak to Tara in gold");
    if (Window>0) return TEXT("Cross to the left aisle at row 10. Reach Tara at 08.");
    if (bRear && P.Y>350 && P.X>1200 && P.X<1640) return TEXT("E / X     Signal a distraction, then cross");
    if (P.Y>350) return bRear ? TEXT("Follow the right aisle towards row 10") : TEXT("Reach the rear crossover past row 14 first");
    if (P.X>1480) return TEXT("Cross behind row 14 to the right aisle");
    if (bGroup) return TEXT("Walk with the group to 08. Running breaks cover.");
    if (Pawn->IsCrouched()) return TEXT("Stay low. Approach the gold shirt at 08.");
    if (CanCatch()) return TEXT("Q / LT    Catch the bottle    /    Let it spill for more time");
    if (WalkWindow()>0) return TEXT("Walk to Tara on the left. Sprinting can give you away.");
    if (P.X>=1300 && P.Y<90 && !bRight) return TEXT("E / X    Blend here, or wait for Faiz to check the right aisle.");
    return TEXT("C / B     Crouch to stay out of sight");
}

FString FPHRowEight::Caption() const
{
    if (Beat==EPHBeat::Intro)
    {
        if (!bBell) return TEXT("[A tray crashes in the aisle]");
        if (Clock<3.5) return TEXT("[Bell rings beside Tara's bag]");
        if (Clock<6.5) return TEXT("FAIZ     Someone else is flying this plane.");
        return TEXT("MEERA     Did you see the man in the yellow raincoat?");
    }
    if (Beat==EPHBeat::Approach && Warning>0 && !CanCatch()) return RetryHint;
    if (Beat==EPHBeat::Approach && Bottle==EPHBottle::Rolling)
        return TEXT("[A bottle rolls toward the right aisle.]");
    if (Beat==EPHBeat::Approach && Bottle==EPHBottle::Spilled && SpillAge<2.2f)
        return TEXT("[Water spills. Passengers lift their bags.]");
    if (Beat==EPHBeat::Approach && AlertTime>.7f)
        return Listeners ? TEXT("[Faiz whistles. Heads turn toward the crossing.]") : TEXT("[Faiz whistles twice.]");
    if (Asking()) return CurrentLine==1 ? TEXT("ARJUN     The man in the yellow raincoat?") :
        TEXT("ARJUN     What did you hear?");
    if (Beat==EPHBeat::Testimony) return Account(Speaker);
    return {};
}

const TCHAR* FPHRowEight::Account(int Index) const
{
    if (Index==0 && !TaraCaption.IsEmpty()) return *TaraCaption;
    static const TCHAR* Open[]={
        TEXT("TARA     I heard someone say it. I was picking up my bag."),
        TEXT("LEELA     I moved a coat back to 2C. The cuff caught on my ring."),
        TEXT("JOSEPH     I remember that question from the hall.")};
    static const TCHAR* Lead[]={
        TEXT("TARA     Yellow? Yes, I heard someone say that. I was picking up my bag."),
        TEXT("LEELA     The yellow raincoat, yes. I put it back on 2C."),
        TEXT("JOSEPH     Yellow raincoat. Those were the words at the hall, too.")};
    return Record.Question==EPHQuestion::Lead ? Lead[Index] : Open[Index];
}
