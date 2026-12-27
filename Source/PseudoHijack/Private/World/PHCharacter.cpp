#include "World/PHCharacter.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "World/PHInteractable.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "World/PHInventory.h"
#include "World/PHAisle.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "World/PHCameraArm.h"
#include "Camera/CameraActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

APHCharacter::APHCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    Inventory = CreateDefaultSubobject<UPHInventory>(TEXT("Inventory"));
    GetCapsuleComponent()->InitCapsuleSize(32, 90);
    bUseControllerRotationYaw = false;
    auto* Movement = GetCharacterMovement();
    Movement->GetNavAgentPropertiesRef().bCanCrouch = true;
    Movement->SetCrouchedHalfHeight(60);
    Movement->MaxWalkSpeed = WalkSpeed;
    Movement->MaxWalkSpeedCrouched = 86;
    Movement->MaxStepHeight = 22;
    Movement->bOrientRotationToMovement = true;
    Movement->RotationRate = FRotator(0,540,0);
    Boom = CreateDefaultSubobject<UPHCameraArm>(TEXT("Follow"));
    Boom->SetupAttachment(RootComponent);
    auto* Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("AisleCamera"));
    Camera->SetupAttachment(Boom);
    Camera->FieldOfView = 78;
    CreateBody();
    LoadWitnessAssets();
}

void APHCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* Enhanced = CastChecked<UEnhancedInputComponent>(Input);
    auto* Local = CastChecked<APlayerController>(Controller)->GetLocalPlayer();
    auto* System = Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
    if (Controls) System->RemoveMappingContext(Controls);
    Controls = NewObject<UInputMappingContext>(this);
    auto Action = [this](EInputActionValueType Type)
    {
        auto* A = NewObject<UInputAction>(Controls);
        A->ValueType = Type;
        return A;
    };
    auto* Walk = Action(EInputActionValueType::Axis2D);
    Walk->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
    auto Map = [this,Walk](FKey Key, bool Y, bool Negative)
    {
        auto& Binding = Controls->MapKey(Walk, Key);
        if (Negative) Binding.Modifiers.Add(NewObject<UInputModifierNegate>(Controls));
        if (Y) Binding.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Controls));
    };
    Map(EKeys::W,true,false);
    Map(EKeys::S,true,true);
    Map(EKeys::A,false,true);
    Map(EKeys::D,false,false);
    auto* PadLook = Action(EInputActionValueType::Axis2D);
    auto* Mouse = Action(EInputActionValueType::Axis2D);
    Controls->MapKey(Walk,EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));
    Controls->MapKey(PadLook,EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(Controls));
    Controls->MapKey(Mouse,EKeys::Mouse2D);
    Enhanced->BindAction(Walk,ETriggerEvent::Triggered,this,&ThisClass::Move);
    Enhanced->BindAction(Mouse,ETriggerEvent::Triggered,this,&ThisClass::Look);
    Enhanced->BindAction(PadLook,ETriggerEvent::Triggered,this,&ThisClass::Stick);
    auto Button = [&](FKey Key, FKey Pad)
    {
        auto* A = Action(EInputActionValueType::Boolean);
        Controls->MapKey(A,Key);
        Controls->MapKey(A,Pad);
        A->bTriggerWhenPaused=Key==EKeys::One || Key==EKeys::Two || Key==EKeys::E || Key==EKeys::Q || Key==EKeys::F1;
        return A;
    };
    auto* Sprint = Button(EKeys::LeftShift,EKeys::Gamepad_LeftShoulder);
    for (auto Event : {ETriggerEvent::Started,ETriggerEvent::Completed,ETriggerEvent::Canceled})
        Enhanced->BindAction(Sprint,Event,this,&ThisClass::Run);
    Enhanced->BindAction(Button(EKeys::C,EKeys::Gamepad_FaceButton_Right),ETriggerEvent::Started,this,&ThisClass::Duck);
    if (FPHCampaign::Selected())
    {
        Enhanced->BindAction(Button(EKeys::V,EKeys::Gamepad_RightShoulder),ETriggerEvent::Started,this,&ThisClass::SwapShoulder);
        System->AddMappingContext(Controls,0);
        return;
    }
    Enhanced->BindAction(Button(EKeys::Q,EKeys::Gamepad_LeftTrigger),ETriggerEvent::Started,this,&ThisClass::Cover);
    Enhanced->BindAction(Button(EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Bottom),ETriggerEvent::Started,this,&ThisClass::Vault);
    Enhanced->BindAction(Button(EKeys::E,EKeys::Gamepad_FaceButton_Left),ETriggerEvent::Started,this,&ThisClass::Interact);
    Enhanced->BindAction(Button(EKeys::V,EKeys::Gamepad_RightShoulder),ETriggerEvent::Started,this,&ThisClass::SwapShoulder);
    Enhanced->BindAction(Button(EKeys::T,EKeys::Gamepad_FaceButton_Top),ETriggerEvent::Started,this,&ThisClass::ToggleTara);
    Enhanced->BindAction(Button(EKeys::Tab,EKeys::Gamepad_DPad_Up),ETriggerEvent::Started,Inventory.Get(),&UPHInventory::Toggle);
    Enhanced->BindAction(Button(EKeys::F5,EKeys::Gamepad_DPad_Left),ETriggerEvent::Started,this,&ThisClass::SaveSlot);
    Enhanced->BindAction(Button(EKeys::F9,EKeys::Gamepad_DPad_Right),ETriggerEvent::Started,this,&ThisClass::LoadSlot);
    Enhanced->BindAction(Button(EKeys::One,EKeys::Gamepad_DPad_Down),ETriggerEvent::Started,this,&ThisClass::OpenQuestion);
    Enhanced->BindAction(Button(EKeys::Two,EKeys::Gamepad_RightTrigger),ETriggerEvent::Started,this,&ThisClass::LeadQuestion);
    Enhanced->BindAction(Button(EKeys::R,EKeys::Gamepad_Special_Right),ETriggerEvent::Started,this,&ThisClass::RestartMission);
    Enhanced->BindAction(Button(EKeys::F2,EKeys::Gamepad_Special_Left),ETriggerEvent::Started,this,&ThisClass::SwitchMode);
    Enhanced->BindAction(Button(EKeys::F1,EKeys::Gamepad_RightThumbstick),ETriggerEvent::Started,this,&ThisClass::AccessOptions);
#if WITH_DEV_AUTOMATION_TESTS
    auto* Debug=Action(EInputActionValueType::Boolean);
    Controls->MapKey(Debug,EKeys::F3);
    Enhanced->BindAction(Debug,ETriggerEvent::Started,this,&ThisClass::ToggleSenseDebug);
#endif
    System->AddMappingContext(Controls,0);
}

#if WITH_DEV_AUTOMATION_TESTS
void APHCharacter::ToggleSenseDebug()
{
    bSenseDebug=!bSenseDebug;
    UE_LOG(LogTemp,Display,TEXT("PHSense overlay %s"),bSenseDebug ? TEXT("ON") : TEXT("OFF"));
}
#endif

void APHCharacter::OpenQuestion()
{
    if (Mission.Menu!=EPHMenu::Closed) { Mission.StepSlot(-1); return; }
    if (Intervention.InScene()) Intervention.Preview(EPHDecision::Talk);
    else if (Mission.Active()) Mission.Answer(0);
}

void APHCharacter::LeadQuestion()
{
    if (Mission.Menu!=EPHMenu::Closed) { Mission.StepSlot(1); return; }
    if (Intervention.InScene()) Intervention.Preview(EPHDecision::Intervene);
    else if (Mission.Active()) Mission.Answer(1);
}

void APHCharacter::AccessOptions()
{
    if (!Mission.Active()) return;
    if (Mission.Menu==EPHMenu::Access) Mission.CloseSlots();
    else Mission.OpenSlots(EPHMenu::Access);
}

void APHCharacter::RestartMission()
{
    if (Mission.Active() && Mission.Beat==EPHBeat::Approach) { Mission.RetryApproach(); return; }
    if (Intervention.Stage()==EPHDrill::Debrief)
    {
        Intervention.Reset();
        Intervention.BeginScene();
        return;
    }
    if (!Mission.Active() || Mission.Beat!=EPHBeat::Report || Mission.Review.Active() || Mission.Map.Active()) return;
    GetWorld()->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>()->ReplayPrototype();
    UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"));
}

void APHCharacter::SwitchMode()
{
    if (Mission.Map.Active() || Mission.Review.Active()) return;
    if (Intervention.InScene() && Intervention.Stage()!=EPHDrill::Choosing &&
        Intervention.Stage()!=EPHDrill::Debrief) return;
    if (Mission.Active() && Mission.Beat!=EPHBeat::Intro && Mission.Beat!=EPHBeat::Report &&
        Mission.Beat!=EPHBeat::Boarding) return;
    auto* Session=GetWorld()->GetGameInstance()->GetSubsystem<UPHNarrativeSubsystem>();
    Session->bDrills=Mission.Active();
    UGameplayStatics::OpenLevel(this,TEXT("/Engine/Maps/Entry"));
}

void APHCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    Mission.StopOpening();
    Mission.EndConversation();
    if (IsValid(TaraCamera)) TaraCamera->Destroy();
    if (auto* PC = Cast<APlayerController>(Controller))
        if (auto* System = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
            if (Controls) System->RemoveMappingContext(Controls);
    Super::EndPlay(Reason);
}

void APHCharacter::UpdateBodyVisibility(const FVector& Eye)
{
    // Hysteresis stops the rig flashing at the boundary of tight cover.
    const bool Hide = FVector::Dist2D(Eye,GetActorLocation()) < (bBodyHidden ? 72. : 58.);
    if (Hide == bBodyHidden) return;
    bBodyHidden = Hide;
    GetMesh()->SetVisibility(!Hide);
}

void APHCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime,OutResult);
    if (Intervention.InScene())
    {
        OutResult.Location=FVector(2385,451,185);
        OutResult.Rotation=FRotator(-12,0,0);
        OutResult.FOV=81;
    }
    if (Campaign.Active) Campaign.Frame(OutResult);
    UpdateBodyVisibility(OutResult.Location);
}

void APHCharacter::SwapShoulder()
{
    if (!bTaraView && !Mission.Locked() && !Intervention.InScene()) Boom->SwapShoulder();
}

void APHCharacter::ToggleTara()
{
    if (Mission.Active()) Mission.ToggleMap();
    else SetTaraView(!bTaraView);
}

bool APHCharacter::SetTaraView(bool bEnabled)
{
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC || !PC->IsLocalController() || Vaulting()) return false;
    if (bEnabled == bTaraView) return true;
    if (Intervention.InScene() || Gesture.Kind==EPHGesture::Assist) return false;
    if (bEnabled)
    {
        if (!IsValid(TaraCamera))
        {
            // Row eight, seated on the right and leaning out toward the aisle.
            const FVector Eye(Aisle::RowEight,83,133);
            const FRotator Aim = (FVector(Aisle::Cart,0,98)-Eye).Rotation();
            TaraCamera = GetWorld()->SpawnActor<ACameraActor>(Eye,Aim);
            if (!TaraCamera) return false;
            TaraCamera->GetCameraComponent()->SetConstraintAspectRatio(false);
            TaraCamera->GetCameraComponent()->SetFieldOfView(63);
        }
        ConsumeMovementInputVector();
        GetCharacterMovement()->StopMovementImmediately();
        UpdateBodyVisibility(TaraCamera->GetActorLocation());
        PC->SetViewTarget(TaraCamera);
    }
    else PC->SetViewTarget(this);
    bTaraView = bEnabled;
    return true;
}

void APHCharacter::Move(const FInputActionValue& Value)
{
    if (Intervention.InScene() || Vaulting() || bTaraView || Mission.Locked() || Gesture.Kind==EPHGesture::Assist) return;
    if (Campaign.Active && (!Campaign.Walking() || Campaign.Paused() || Campaign.Distracted())) return;
    const auto Axis = Value.Get<FVector2D>().GetClampedToMaxSize(1);
    const auto Yaw = FRotator(0,GetControlRotation().Yaw,0);
    const FVector Direction = Yaw.RotateVector(FVector(Axis.Y,Axis.X,0));
    if (!bCover) AddMovementInput(Direction);
    else if (FMath::Abs(GetActorLocation().Y) < 47 || Direction.Y*GetActorLocation().Y < 0)
        AddMovementInput(FVector::RightVector,Direction.Y);
}

void APHCharacter::Look(const FInputActionValue& Value)
{
    if (bTaraView || Intervention.InScene() || Mission.Locked() || (Campaign.Active && Campaign.Paused())) return;
    auto R = GetControlRotation();
    auto V = Value.Get<FVector2D>();
    if ((Campaign.Active && Campaign.Gentle) || (Mission.Active() && Mission.Enabled(2))) V*=.6;
    R.Yaw += V.X*0.14;
    R.Pitch = FMath::Clamp(FRotator::NormalizeAxis(R.Pitch)+V.Y*0.14,-40.,25.);
    Controller->SetControlRotation(R);
}

void APHCharacter::Stick(const FInputActionValue& Value)
{
    Look(FInputActionValue(Value.Get<FVector2D>() * (960.*GetWorld()->GetDeltaSeconds())));
}

void APHCharacter::Run(const FInputActionValue& Value)
{
    bRun = Value.Get<bool>() && !Mission.Locked() && !Intervention.InScene();
    GetCharacterMovement()->MaxWalkSpeed = bRun ? SprintSpeed : WalkSpeed;
}

void APHCharacter::Duck()
{
    if (Campaign.Active && Campaign.Paused()) return;
    if (Intervention.InScene() || Vaulting() || bTaraView || Mission.Locked() || Gesture.Kind==EPHGesture::Assist) return;
    bCover = false;
    if (bIsCrouched) UnCrouch(); else Crouch();
}

bool APHCharacter::NearCart() const
{
    if (Mission.Active()) return false;
    const auto P = GetActorLocation();
    return FMath::Abs(P.X-Aisle::Cart) < 148 && FMath::Abs(P.Y) < 85;
}

UPHInteractable* APHCharacter::InteractionTarget() const
{
    if (Vaulting() || bTaraView || bCover || Gesture.Kind==EPHGesture::Assist) return nullptr;
    return UPHInteractable::FindBest(*this);
}

bool APHCharacter::PanelOn() const
{
    return Panel.IsValid() && Panel->bUsed;
}

void APHCharacter::StartRehearsal()
{
    SetActorLocationAndRotation(FVector(2358,450,92),FRotator::ZeroRotator);
    bCover=true;
    Crouch();
    Intervention.BeginScene();
}

void APHCharacter::Cover()
{
    if (Mission.Menu!=EPHMenu::Closed) { Mission.CloseSlots(); return; }
    if (Mission.Active() && Mission.Beat==EPHBeat::Testimony) { Mission.ReplaySpeech(); return; }
    if (Mission.Beat==EPHBeat::Boarding) return;
    if (Mission.Map.Active()) { Mission.Map.Close(); return; }
    if (Mission.Review.Active()) { Mission.Review.Close(); return; }
    if (Intervention.InScene())
    {
        if (Intervention.Stage()==EPHDrill::Choosing)
        {
            Intervention.Reset();
            bCover=false;
            UnCrouch();
        }
        return;
    }
    if (Mission.Active() && Mission.CanCatch())
    {
        Mission.CatchBottle();
        return;
    }
    if (Vaulting() || bTaraView || Mission.Locked() || Gesture.Kind==EPHGesture::Assist) return;
    if (bCover) { bCover = false; UnCrouch(); return; }
    if (!Mission.Active() && Intervention.Stage()==EPHDrill::Waiting && FPHIntervention::AtShield(GetActorLocation()) &&
        !Gesture.Pending.IsValid() && !Inventory->Open() && GetCharacterMovement()->IsMovingOnGround())
    {
        const FVector Mark(2358,450,GetActorLocation().Z);
        GetCharacterMovement()->StopMovementImmediately();
        ConsumeMovementInputVector();
        SetActorLocation(Mark,true);
        if (FVector::Dist2D(GetActorLocation(),Mark)>2) return;
        SetActorRotation(FRotator::ZeroRotator);
        bCover=true;
        Crouch();
        Intervention.BeginScene();
        return;
    }
    if (!NearCart() || !GetCharacterMovement()->IsMovingOnGround()) return;
    auto P = GetActorLocation();
    P.X = Aisle::Cart + (P.X < Aisle::Cart ? -69 : 69);
    P.Y = FMath::Clamp(P.Y,-46.,46.);
    GetCharacterMovement()->StopMovementImmediately();
    SetActorLocation(P,true);
    bCover = true;
    Crouch();
}

void APHCharacter::Vault()
{
    if (Mission.Map.Active() && Mission.Map.Chapter==1) { Mission.OpenSlots(EPHMenu::Replay); return; }
    if (Intervention.InScene()) { Intervention.CycleSupport(); return; }
    if (Mission.Active()) { Mission.ToggleTime(); return; }
    if (Gesture.Kind==EPHGesture::Assist || bTaraView || Vaulting() || !NearCart() || !GetCharacterMovement()->IsMovingOnGround()) return;
    // Flying automatically ends crouch. Resolve the full capsule before sampling the arc.
    UnCrouch();
    GetCharacterMovement()->UnCrouch(false);
    if (IsCrouched()) return;
    LaunchPoint = GetActorLocation();
    Landing = LaunchPoint;
    Landing.X = Aisle::Cart + (LaunchPoint.X < Aisle::Cart ? 114 : -114);
    Landing.Y = FMath::Clamp(Landing.Y,-50.,50.);
    const auto* Capsule = GetCapsuleComponent();
    if (GetWorld()->OverlapBlockingTestByChannel(Landing,FQuat::Identity,ECC_Pawn,
        Capsule->GetCollisionShape(),FCollisionQueryParams(NAME_None,false,this))) return;
    GetCharacterMovement()->StopMovementImmediately();
    GetCharacterMovement()->SetMovementMode(MOVE_Flying);
    SetActorRotation(FRotator(0,Landing.X > LaunchPoint.X ? 0 : 180,0));
    bCover = false;
    VaultTime = 0;
}

void APHCharacter::Interact()
{
    if (Mission.Menu!=EPHMenu::Closed) { Mission.ChooseSlot(); return; }
    if (Intervention.InScene())
    {
        Intervention.Confirm();
        if (!Intervention.InScene())
        {
            bCover=false;
            UnCrouch();
            GetController()->SetControlRotation(FRotator(-12,0,0));
        }
        return;
    }
    if (Mission.Active())
    {
        const auto Before = Mission.Beat;
        const bool Group = Mission.bGroup;
        const float Window = Mission.Window;
        Mission.Use();
        if (Before==EPHBeat::Approach && (Before!=Mission.Beat || Group!=Mission.bGroup || Window!=Mission.Window))
        {
            Gesture={};
            Gesture.Kind=EPHGesture::Signal;
        }
        return;
    }
    if (Gesture.Kind==EPHGesture::Assist || Gesture.Pending.IsValid()) return;
    auto* Target=InteractionTarget();
    if (!Target) return;
    if (Target->Id==TEXT("Drill.Faiz"))
    {
        // The restraint owns its full timeline. Unsupported attempts only issue the warning.
        CommitInteraction(Target);
        return;
    }
    Gesture={};
    Gesture.Pending=Target;
    Gesture.Point=Target->GetComponentLocation();
    Gesture.Kind=EPHGesture::Reach;
    if (Target->Id==TEXT("PersonalBag") || Target->Id==TEXT("Leela"))
    {
        Gesture.Kind=EPHGesture::Change;
        Gesture.Contact=.27f;
    }
    else if (Target->Kind==EPHInteraction::Intervention || Target->Kind==EPHInteraction::Disguise)
        Gesture.Kind=EPHGesture::Signal;
    const FVector Facing=(Gesture.Point-GetActorLocation()).GetSafeNormal2D();
    if (!Facing.IsNearlyZero()) SetActorRotation(Facing.Rotation());
}

void APHCharacter::CommitInteraction(UPHInteractable* Target)
{
    if (Target->Kind==EPHInteraction::Intervention)
    {
        FString Notice;
        const bool Accepted=Intervention.Use(Target,Notice);
        if (!Notice.IsEmpty()) Inventory->Notify(MoveTemp(Notice));
        if (!Accepted) { Gesture={}; return; }
        if (Intervention.Stage()==EPHDrill::Restraining)
        {
            Gesture={};
            Gesture.Kind=EPHGesture::Assist;
            Gesture.Point=GetActorLocation();
            ConsumeMovementInputVector();
            GetCharacterMovement()->StopMovementImmediately();
            SetActorRotation(FRotator::ZeroRotator);
        }
    }
    else if (Target->Kind==EPHInteraction::Disguise ? !UseStation(Target) : !Inventory->Apply(Target))
    {
        Gesture={};
        return;
    }
    if (Target->Kind==EPHInteraction::Inspect) Inspections.Add(Target->Id);
    if (Target->Id==TEXT("CrewPanel")) Panel=Target;
    Observation=Target->Observation;
    ObservationTime=3.5f;
    Target->Execute(this);
}

void APHCharacter::UpdateGesture(float Dt)
{
    if (!Gesture.Active()) return;
    if (Gesture.Kind==EPHGesture::Assist)
    {
        if (Intervention.Stage()!=EPHDrill::Restraining) { Gesture={}; return; }
        // Align on the accessible side of the platform. Never cross a blocker.
        FVector End=Intervention.BracePoint()-FVector(48,0,0);
        End.Z=GetActorLocation().Z;
        const FVector Start(Gesture.Point.X,Gesture.Point.Y,End.Z);
        const float T=FMath::SmoothStep(0.f,.27f,Intervention.Progress());
        SetActorLocation(FMath::Lerp(Start,End,T),true);
        return;
    }
    if (Vaulting() || bTaraView || bCover) { Gesture={}; return; }
    const float Previous=Gesture.Age;
    Gesture.Age+=Dt;
    if (Previous<Gesture.Contact && Gesture.Age>=Gesture.Contact && !Mission.Active())
    {
        // Consume the marker before callbacks. A stale prompt must never redirect the action.
        auto* Target=Gesture.Pending.Get();
        Gesture.Pending.Reset();
        if (!Target || Target!=InteractionTarget()) { Gesture={}; return; }
        CommitInteraction(Target);
    }
    if (Gesture.Age>=Gesture.Contact+.32f) Gesture={};
}

namespace
{
    const FVector TravellerEye(520,103,144), TravellerFacing(0,-1,0);
}

bool APHCharacter::TravellerCanSee() const
{
    const FVector Chest=GetActorLocation()+FVector(0,0,37);
    return !bIsCrouched && FPHPerception::InView(TravellerEye,TravellerFacing,Chest) &&
        FPHPerception::Clear(GetWorld(),this,TravellerEye,Chest);
}

void APHCharacter::Observe(FPHPerception& Sense,float Dt,FVector Eye,FVector Direction,bool CanSee) const
{
    const FVector Chest=GetActorLocation()+FVector(0,0,37);
    const FVector Feet=GetActorLocation()-FVector(0,0,78);
    Sense.Sample(GetWorld(),this,Eye,Direction,Chest,Feet,CanSee,bLoudStep,Dt,Outfit,
        GetVelocity().Size2D()>WalkSpeed+30);
}

void APHCharacter::Tick(float Dt)
{
    Super::Tick(Dt);
    if (Campaign.Active)
    {
        Campaign.Tick(Dt);
        GetCharacterMovement()->MaxWalkSpeed=(bRun ? SprintSpeed : WalkSpeed)*(Campaign.Story.RibInjury ? .72f : 1.f);
        Animate(Dt);
        return;
    }
    if (Mission.Active()) Mission.Tick(Dt);
    else Observe(TravellerSense,Dt,TravellerEye,TravellerFacing,!bIsCrouched);
    bLoudStep=false;
    Intervention.Update(Dt,GetActorLocation());
    UpdateGesture(Dt);
    if (Outfit.UpdateRoute(GetActorLocation()))
    {
        RefreshOutfit();
        Inventory->Notify(TEXT("Escort ended. Return the apron to Leela."));
    }
    if (ObservationTime>0 && (ObservationTime-=Dt)<=0) Observation=FText::GetEmpty();
    if (Vaulting())
    {
        VaultTime = FMath::Min(1.f,VaultTime+Dt/0.85f);
        const float T = FMath::SmoothStep(0.23f,0.77f,VaultTime);
        FVector P = FMath::Lerp(LaunchPoint,Landing,T);
        P.Z += 87 * FMath::SmoothStep(0.f,0.23f,FMath::Min(VaultTime,1-VaultTime));
        FHitResult Hit;
        SetActorLocation(P,true,&Hit);
        if (Hit.bBlockingHit || VaultTime >= 1)
        {
            if (Hit.bBlockingHit)
            {
                UE_LOG(LogTemp,Display,TEXT("Vault blocked at %.2f by %s"),VaultTime,*GetNameSafe(Hit.GetComponent()));
                SetActorLocation(LaunchPoint);
            }
            VaultTime = -1;
            GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            UnCrouch();
        }
    }
    const float LastStride=Stride;
    Animate(Dt);
    if (GetVelocity().Size2D()>WalkSpeed+30 && GetCharacterMovement()->IsMovingOnGround() &&
        !bIsCrouched && (Stride<LastStride || (LastStride<.5f && Stride>=.5f)))
    {
        // A carpet impact and its perception stimulus share the same stride event.
        bLoudStep=true;
        auto* Impact=NewObject<USoundWaveProcedural>();
        Impact->SetSampleRate(24000);
        Impact->NumChannels=1;
        Impact->Duration=.105f;
        TArray<int16> Samples;
        Samples.Reserve(2400);
        FRandomStream Noise(54);
        for (int I=0; I<2400; ++I)
        {
            const float T=I/24000.f;
            Samples.Add(int16(4200*FMath::Exp(-52*T)*(FMath::Sin(720*T)+.16f*(Noise.FRand()-.5f))));
        }
        Impact->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        if (auto* Audio=UGameplayStatics::SpawnSound2D(this,Impact)) Audio->FadeOut(.1f,0.f);
    }
}
