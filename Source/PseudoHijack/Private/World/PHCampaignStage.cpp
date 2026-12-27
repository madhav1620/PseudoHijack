#include "World/PHCampaign.h"
#include "World/PHAisle.h"
#include "World/PHCharacter.h"
#include "World/PHGameMode.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Sound/SoundWave.h"

// Cast, light and sound for each beat. Presentation only: no story rule reads anything here.
int FPHCampaign::Beatline(const TCHAR* Start) const
{
    const int Found=Script.IndexOfByPredicate([Start](const Beat& B){ return B.Body.StartsWith(Start); });
    if (Found==INDEX_NONE) UE_LOG(LogTemp,Error,TEXT("PH14 staging cannot find: %s"),Start);
    return Found;
}

namespace
{
    // Review builds can tune these from the command line.
    float Tune(const TCHAR* Name,float Value)
    {
#if WITH_DEV_AUTOMATION_TESTS
        FParse::Value(FCommandLine::Get(),Name,Value);
#endif
        return Value;
    }
}

FVector FPHCampaign::MaskOffset() { return FVector(3.5,0,2.2); }
float FPHCampaign::Exposure() { static const float Bias=Tune(TEXT("PH14Exposure="),2.2f); return Bias; }

void FPHCampaign::StageBegin(AActor* Rig)
{
    Stage=Rig;
    // Every lamp keeps its colour. An even falloff removes the burnt patches that inverse-square lamps left on walls.
    auto Add=[this](UPointLightComponent* L,bool Cabin,float Level)
    {
        L->bUseInverseSquaredFalloff=false;
        L->LightFalloffExponent=Cabin ? 2.2f : 2.f;
        L->MarkRenderStateDirty();
        Lamps.Add({L,Level,L->GetLightColor(),Cabin});
    };
    TInlineComponentArray<UPointLightComponent*> Own(Rig);
    for (auto* L : Own)
    {
        if (Cast<USpotLightComponent>(L)) continue;
        const bool Cabin=L->GetComponentLocation().Y<2000;
        if (Cabin) Lamps.Add({L,L->Intensity,L->GetLightColor(),true});
        else { L->SetAttenuationRadius(860); Add(L,false,1.5f); }
    }
    for (TActorIterator<APointLight> It(Rig->GetWorld()); It; ++It)
        Add(CastChecked<UPointLightComponent>(It->GetLightComponent()),true,2.8f);

    // One shadowed light follows Arjun, so he and the people near him stand on the floor.
    auto* Down=NewObject<USpotLightComponent>(Rig);
    Down->SetupAttachment(Rig->GetRootComponent());
    Down->SetMobility(EComponentMobility::Movable);
    Down->SetRelativeRotation(FRotator(-90,0,0));
    Down->bUseInverseSquaredFalloff=false;
    Down->LightFalloffExponent=1.4f;
    Down->SetAttenuationRadius(560);
    Down->SetInnerConeAngle(20);
    Down->SetOuterConeAngle(66);
    Down->SetCastShadows(true);
    Down->SetIntensity(1);
    Down->RegisterComponent();
    Follow=Down;
    // A faint light at the lens keeps faces readable under the ceiling lamps.
    auto* Front=NewObject<UPointLightComponent>(Rig);
    Front->SetupAttachment(Rig->GetRootComponent());
    Front->SetMobility(EComponentMobility::Movable);
    Front->bUseInverseSquaredFalloff=false;
    Front->LightFalloffExponent=1.2f;
    Front->SetAttenuationRadius(620);
    Front->SetSpecularScale(0);
    Front->SetCastShadows(false);
    Front->SetIntensity(.3f);
    Front->RegisterComponent();
    Fill=Front;
    Pawn->GetMesh()->SetCastShadow(true);

    // Exposure stays put, so a dark room is dark instead of being lifted back to grey.
    auto* Post=NewObject<UPostProcessComponent>(Rig);
    Post->SetupAttachment(Rig->GetRootComponent());
    Post->bUnbound=true;
    auto& G=Post->Settings;
    G.bOverride_AutoExposureMethod=true; G.AutoExposureMethod=AEM_Manual;
    G.bOverride_AutoExposureApplyPhysicalCameraExposure=true; G.AutoExposureApplyPhysicalCameraExposure=false;
    G.bOverride_AutoExposureBias=true;
    G.bOverride_BloomIntensity=true; G.BloomIntensity=.28f;
    G.bOverride_MotionBlurAmount=true; G.MotionBlurAmount=0;
    G.bOverride_VignetteIntensity=true;
    G.bOverride_ColorSaturation=true;
    G.bOverride_AmbientOcclusionIntensity=true; G.AmbientOcclusionIntensity=.75f;
    G.bOverride_AmbientOcclusionRadius=true; G.AmbientOcclusionRadius=70;
    Post->RegisterComponent();
    Grade=Post;

    auto Loop=[Rig]
    {
        auto* A=NewObject<UAudioComponent>(Rig);
        A->bAutoActivate=false;
        A->bAutoDestroy=false;
        A->bAllowSpatialization=false;
        A->bIsUISound=true;
        A->RegisterComponent();
        return A;
    };
    Bed.Audio=Loop();
    Score.Audio=Loop();

    auto* Mode=Rig->GetWorld()->GetAuthGameMode<APHGameMode>();
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto* Coating=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/PHPack/Materials/M_PH_Coat.M_PH_Coat"));
    check(Coating);
    enum { Plain, Masked };
    // Role, coat, look, first and last beat, position along the aisle, offset from the lane, facing.
    auto Place=[&](const TCHAR* Role,const TCHAR* Coat,int Look,const TCHAR* From,const TCHAR* To,double X,double D,double Yaw,double Z=1,float Scale=1)
    {
        FCue Cue;
        Cue.From=Beatline(From);
        Cue.To=To ? Beatline(To) : Cue.From;
        if (Cue.From<0 || Cue.To<Cue.From) { UE_LOG(LogTemp,Error,TEXT("PH14 staging order: %s"),From); return; }
        auto* Body=Mode->AddRole(Rig,Role,{X,Lane(Script[Cue.From].Chapter)+D,Z},Yaw);
        Body->SetRelativeScale3D(FVector(Scale));
        Body->SetCastShadow(true);
        if (Coat)
        {
            for (int I=0; I<Body->GetNumMaterials(); ++I)
            {
                const auto* M=Body->GetMaterial(I);
                const FString Name=M ? M->GetName() : FString();
                if (Name.EndsWith(TEXT("_343e49")) || Name.EndsWith(TEXT("_51553a")) || Name.EndsWith(TEXT("_a94629")))
                    Body->CreateDynamicMaterialInstance(I,Coating)->SetVectorParameterValue(TEXT("Color"),
                        FLinearColor(FColor::FromHex(Coat)));
            }
        }
        if (Look==Masked)
        {
            Body->TickAnimation(0,false);
            Body->RefreshBoneTransforms();
            auto* Cloth=NewObject<UStaticMeshComponent>(Rig);
            Cloth->SetupAttachment(Body,TEXT("Head"));
            Cloth->SetStaticMesh(Ball);
            Cloth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cloth->SetCastShadow(false);
            Cloth->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),FLinearColor(FColor::FromHex(TEXT("2a1518"))));
            Cloth->RegisterComponent();
            const FVector Face=Body->GetSocketLocation(TEXT("Head"))+Body->GetComponentQuat().RotateVector(MaskOffset());
            Cloth->SetWorldLocationAndRotation(Face,Body->GetComponentRotation());
            Cloth->SetWorldScale3D(FVector(.225,.222,.15));
        }
        Body->SetVisibility(false,true);
        Cue.Body=Body;
        Cues.Add(Cue);
    };
    const TCHAR *Bhairav=TEXT("23262b"), *Jaggu=TEXT("6b2a22"), *Chotu=TEXT("7a6a3c"), *Feroz=TEXT("3d4a3a");
    // Chapter 2
    Place(TEXT("Leela"),nullptr,Plain,TEXT("Find 14C"),TEXT("Count to five"),1540,-34,10);
    // Chapter 3. The four men stand once Bhairav speaks.
    Place(TEXT("Faiz"),Bhairav,Masked,TEXT("BHAIRAV: Sit down"),TEXT("Your hand is on"),1215,-2,0);
    Place(TEXT("Leela"),nullptr,Plain,TEXT("Naina freezes"),TEXT("Your hand is on"),1262,-46,35);
    Place(TEXT("Arjun"),Jaggu,Masked,TEXT("JAGGU: (laughing)"),TEXT("Feign a heart"),1620,18,-12);
    Place(TEXT("Faiz"),Feroz,Masked,TEXT("BHAIRAV: Sit down"),TEXT("A folded seating"),1500,484,0);
    Place(TEXT("Arjun"),Chotu,Masked,TEXT("BHAIRAV: Sit down"),TEXT("Your hand is on"),960,16,0,1,.94f);
    // Chapter 4
    Place(TEXT("Arjun"),Chotu,Masked,TEXT("Arjun asks to use"),TEXT("You remember the"),1262,6,180,1,.94f);
    Place(TEXT("Faiz"),Feroz,Masked,TEXT("Arjun asks to use"),TEXT("VOICE: Let him"),900,484,0);
    Place(TEXT("Arjun"),Chotu,Masked,TEXT("Now Chotu is alone"),TEXT("Sara saw what"),560,-6,0,1,.94f);
    Place(TEXT("Faiz"),Bhairav,Masked,TEXT("Bhairav is on a satellite"),TEXT("VOICE: Let him"),330,-8,150);
    // Chapter 5. Meera is a memory: same face, colourless coat.
    Place(TEXT("Meera"),TEXT("aebac4"),Plain,TEXT("In the dark, Arjun"),TEXT("Meera is sitting"),318,58,-20);
    // Chapter 6
    Place(TEXT("Faiz"),Bhairav,Masked,TEXT("After landing"),TEXT("Bhairav aims at"),-330,-66,32);
    Place(TEXT("Meera"),nullptr,Plain,TEXT("After landing"),TEXT("Bhairav aims at"),-255,52,-150);
    Place(TEXT("Meera"),nullptr,Plain,TEXT("A round grazes"),nullptr,-300,104,-25);
    Place(TEXT("Meera"),nullptr,Plain,TEXT("Sara ducks on"),nullptr,-300,104,-25);
    Place(TEXT("Meera"),nullptr,Plain,TEXT("Sara gives you"),nullptr,-300,104,-25);
    Place(TEXT("Joseph"),nullptr,Plain,TEXT("E5: Mirza"),nullptr,-300,104,-25);
    // Chapter 7. Each timed move clears the guard it names.
    Place(TEXT("Faiz"),TEXT("2c3a4c"),Plain,TEXT("The lights come on"),TEXT("Balwant blocks"),700,40,0);
    Place(TEXT("Meera"),TEXT("2c3a4c"),Plain,TEXT("The lights come on"),TEXT("Rekha closes"),640,-90,12);
    Place(TEXT("Arjun"),TEXT("2c3a4c"),Plain,TEXT("The lights come on"),TEXT("Step aside as"),590,-205,18);
    Place(TEXT("Arjun"),TEXT("2c3a4c"),Plain,TEXT("The lights come on"),TEXT("Step aside as"),560,-20,6);
    // Chapter 8
    Place(TEXT("Leela"),nullptr,Plain,TEXT("Anvi stands behind"),TEXT("Sen offers you"),430,84,-14,1,.64f);
    Mood=Mooded();
}

FPHCampaign::FMood FPHCampaign::Mooded() const
{
    const FString& B=Current().Body;
    const int Ch=Current().Chapter;
    auto Past=[this](const TCHAR* Start){ return Index>=Beatline(Start); };
    const FLinearColor White(1,1,1), Warm(1,.93f,.82f), Cold(.74f,.86f,1), Red(1,.66f,.56f);
    // Light level, tint, colour, edge darkening
    if (B.StartsWith(TEXT("The kitchen. Morning"))|| B.StartsWith(TEXT("ANVI: See?"))) return {1.f,Warm,1.f,.35f};
    if (B.StartsWith(TEXT("Sen is arrested"))) return {1.f,Warm,1.05f,.35f};
    switch (Ch)
    {
    case 0: return Past(TEXT("The kettle screams")) ? FMood{.2f,Cold,.35f,.8f} : FMood{1.f,Warm,1.06f,.35f};
    case 1: return {1.f,FLinearColor(1,.96f,.9f),.85f,.4f};
    case 2: return Past(TEXT("Pihu drops")) ? FMood{.62f,Cold,.6f,.7f} : FMood{.95f,FLinearColor(1,.95f,.88f),1.f,.35f};
    case 3: return Past(TEXT("BHAIRAV: Sit down")) ? FMood{.6f,Red,.88f,.6f} : FMood{.6f,White,.9f,.5f};
    case 4: return {.5f,Cold,.85f,.6f};
    case 5: return Past(TEXT("In the dark, Arjun")) && !Past(TEXT("Time slips")) ? FMood{.34f,Cold,.45f,.8f} : FMood{.7f,White,.85f,.55f};
    case 6: return Past(TEXT("After landing")) ? FMood{.55f,Warm,.85f,.55f} : FMood{.6f,Red,.88f,.6f};
    case 7: return Past(TEXT("The lights come on")) ? FMood{.85f,White,1.f,.45f} : FMood{.36f,Cold,.6f,.7f};
    default: return {.75f,FLinearColor(1,.95f,.86f),.95f,.55f};
    }
}

int FPHCampaign::ShotId() const
{
    if (Walking() || Current().Type==Kind::End) return 0;
    const int Ch=Current().Chapter;
    auto Within=[this](const TCHAR* From,const TCHAR* To){ return Index>=Beatline(From) && Index<=Beatline(To); };
    if (Ch==0 && Index<5) return 1;
    if (Ch==2 && Within(TEXT("Naina and Sara"),TEXT("NAINA: Tea"))) return 6;
    if (Ch==2 && Story.Next==Seat14C::Decision::Coffee && Index>=Beatline(TEXT("Sara looks at"))) return 2;
    if (Ch==3 && (Within(TEXT("BHAIRAV: Sit down"),TEXT("BHAIRAV: Sit down")) || Within(TEXT("Naina freezes"),TEXT("BHAIRAV: Then land")))) return 7;
    if (Ch==4 && Within(TEXT("Now Chotu is alone"),TEXT("You recover"))) return 8;
    if (Ch==5 && Within(TEXT("In the dark, Arjun"),TEXT("Meera is sitting"))) return 9;
    if (Ch==6 && Within(TEXT("After landing"),TEXT("Bhairav aims at"))) return 10;
    if (Ch==8 && Story.Result==Seat14C::Ending::Pending) return 3;
    if (Current().Body.StartsWith(TEXT("Sen is arrested"))) return 5;
    if (Story.Result==Seat14C::Ending::LastTransmission && (Current().Body.StartsWith(TEXT("ANVI")) || Current().Body.StartsWith(TEXT("The kitchen")))) return 4;
    return 0;
}

void FPHCampaign::Sfx(const TCHAR* Name,float Volume)
{
    if (Muted || !Stage.IsValid()) return;
    auto* Sound=LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/PHPack/Audio/S_%s.S_%s"),Name,Name));
    if (!Sound) { UE_LOG(LogTemp,Error,TEXT("PH14 missing sound %s"),Name); return; }
    UGameplayStatics::PlaySound2D(Stage.Get(),Sound,Volume*1.6f);
}

void FPHCampaign::StageEnter(bool NewChapter)
{
    if (!Stage.IsValid()) return;
    for (auto& C : Cues)
        if (C.Body.IsValid()) C.Body->SetVisibility(Index>=C.From && Index<=C.To && Allowed(Script[C.From].Condition),true);
    if (Anvi.IsValid()) Anvi->SetVisibility(Index<Beatline(TEXT("The kettle screams")) || Current().Chapter==8,true);
    const int Now=ShotId();
    if (NewChapter && Current().Chapter!=4) Pawn->UnCrouch();
    if (NewChapter || Now!=Shown)
    {
        Pawn->GetMesh()->SetVisibility(Now!=9,true);
        Shown=Now;
        // Tell the renderer about the cut, otherwise the old picture smears into the new one.
        if (auto* PC=Cast<APlayerController>(Pawn->GetController())) if (PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        Mood=Mooded();
    }
    static const struct { const TCHAR *Line,*Sound; float Volume; } Table[]={
        {TEXT("The kettle screams"),TEXT("Kettle"),1},{TEXT("SEN: Did you sleep"),TEXT("Phone"),1},
        {TEXT("Sen meets Arjun"),TEXT("Tin"),1},{TEXT("Takeoff."),TEXT("Takeoff"),1},{TEXT("ROHAN: Sir"),TEXT("Radio"),.6f},
        {TEXT("20,000 feet"),TEXT("Chime"),1},{TEXT("BHAIRAV: Sit down"),TEXT("Sting"),1},{TEXT("Naina freezes"),TEXT("Bang"),1},
        {TEXT("MIRZA: (over"),TEXT("Radio"),.8f},{TEXT("Mirza opens"),TEXT("Latch"),1},{TEXT("A shot hits"),TEXT("Shot"),1},
        {TEXT("Naina's key"),TEXT("Latch"),1},{TEXT("Inside are zip"),TEXT("Hatch"),.6f},{TEXT("You recover"),TEXT("Radio"),.8f},
        {TEXT("BHAIRAV: And the man"),TEXT("Radio"),1},{TEXT("VOICE:"),TEXT("Tin"),.7f},{TEXT("Sara opens the floor"),TEXT("Hatch"),1},
        {TEXT("Time slips away"),TEXT("ShotFar"),1},{TEXT("Sen's voice"),TEXT("Shot"),.8f},{TEXT("After landing"),TEXT("Landing"),1},
        {TEXT("A round grazes"),TEXT("Shot"),1},{TEXT("Sara ducks on"),TEXT("Shot"),1},{TEXT("Sara falls"),TEXT("Shot"),1},
        {TEXT("Inside is Operation"),TEXT("Hatch"),.8f},{TEXT("The lights come on"),TEXT("Lights"),1},{TEXT("(Long pause"),TEXT("Tin"),1},
        {TEXT("The news calls"),TEXT("Shot"),1},{TEXT("The upload needs"),TEXT("ShotFar"),1}};
    for (const auto& T : Table) if (Current().Body.StartsWith(T.Line)) { Sfx(T.Sound,T.Volume); break; }
}

void FPHCampaign::Drive(FTrack& T,const TCHAR* Name,float Level,float Dt)
{
    auto* A=T.Audio.Get();
    if (!A) return;
    if (Muted) Level=0;
    // Fade the old loop out before the next one starts.
    const bool Swap=T.Name!=Name;
    T.Level=FMath::FInterpConstantTo(T.Level,Swap ? 0.f : Level,Dt,Swap ? 1.6f : .7f);
    if (Swap && T.Level<=.01f)
    {
        T.Name=Name;
        A->Stop();
        if (*Name)
        {
            A->SetSound(LoadObject<USoundBase>(nullptr,*FString::Printf(TEXT("/Game/PHPack/Audio/S_%s.S_%s"),Name,Name)));
            A->Play();
        }
    }
    A->SetVolumeMultiplier(FMath::Max(T.Level*2.5f,.001f));
}

void FPHCampaign::StageTick(float Dt)
{
    if (!Stage.IsValid()) return;
    const FMood Want=Mooded();
    const float Rate=FMath::Clamp(Dt*2.2f,0.f,1.f);
    Mood.Light=FMath::Lerp(Mood.Light,Want.Light,Rate);
    Mood.Tint=FMath::Lerp(Mood.Tint,Want.Tint,Rate);
    Mood.Colour=FMath::Lerp(Mood.Colour,Want.Colour,Rate);
    Mood.Edge=FMath::Lerp(Mood.Edge,Want.Edge,Rate);
    for (auto& L : Lamps)
        if (auto* Light=L.Light.Get()) { Light->SetIntensity(L.Level*Mood.Light); Light->SetLightColor(L.Colour*Mood.Tint,false); }
    const FVector At=Pawn->GetActorLocation();
    if (auto* Light=Follow.Get())
    {
        Light->SetWorldLocation(FVector(At.X+18,At.Y+12,At.Y>2000 ? 385 : 262));
        Light->SetIntensity(.5f+.9f*Mood.Light);
        Light->SetLightColor(Mood.Tint*.6f+FLinearColor(.4f,.4f,.4f),false);
    }
    if (auto* Light=Fill.Get())
    {
        const auto* PC=Cast<APlayerController>(Pawn->GetController());
        if (PC && PC->PlayerCameraManager) Light->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation()+FVector(0,0,18));
        Light->SetIntensity(.14f+.3f*Mood.Light);
    }
    if (auto* Post=Grade.Get())
    {
        Post->Settings.AutoExposureBias=Exposure();
        Post->Settings.VignetteIntensity=Mood.Edge;
        Post->Settings.ColorSaturation=FVector4(Mood.Colour,Mood.Colour,Mood.Colour,1);
    }

    // Loops
    const int Ch=Current().Chapter;
    const bool Front=Screen==EScreen::Menu || Screen==EScreen::Chapters, Ended=Current().Type==Kind::End;
    const TCHAR* Beds[]={TEXT("Bed_Kitchen"),TEXT("Bed_Gate"),TEXT("Bed_Cabin"),TEXT("Bed_Cabin"),TEXT("Bed_Cabin"),TEXT("Bed_Cargo"),TEXT("Bed_Cabin"),TEXT("Bed_Night"),TEXT("Bed_Study")};
    const TCHAR* Room=Beds[Ch];
    if (Ch==0 && Index>=Beatline(TEXT("The kettle screams"))) Room=TEXT("Bed_Night");
    if (Ch==6 && Index>=Beatline(TEXT("After landing"))) Room=TEXT("Bed_Night");
    if (Current().Body.StartsWith(TEXT("Sen is arrested"))) Room=TEXT("Bed_Cabin");
    if (Current().Body.StartsWith(TEXT("The kitchen. Morning")) || Current().Body.StartsWith(TEXT("ANVI: See?"))) Room=TEXT("Bed_Kitchen");
    Drive(Bed,Front || Ended ? TEXT("Bed_Cabin") : Room,Front || Ended ? .22f : Paused() ? .3f : .8f,Dt);
    const bool Danger=(Ch==3 && Index>=Beatline(TEXT("BHAIRAV: Sit down"))) || Ch==4 || (Ch==6 && Index<=Beatline(TEXT("Bhairav aims at"))) ||
        (Ch==7 && Index>=Beatline(TEXT("The lights come on")));
    Drive(Score,Front || Ended ? TEXT("Score_Menu") : Danger ? TEXT("Score_Tension") : TEXT(""),Front || Ended ? .75f : Paused() ? .15f : .5f,Dt);

    // Interface sounds follow what changed, whichever device changed it.
    const int Panel=int(Screen)*8+Assist*4+Journal*2, Switches=Untimed+Large*2+Gentle*4+Muted*8;
    if (Heard)
    {
        if (Panel!=LastPanel) Sfx(Paused() ? TEXT("UiSelect") : TEXT("UiBack"));
        else if (Switches!=LastSwitches) Sfx(TEXT("UiSelect"));
        else if (Cursor!=LastCursor) Sfx(TEXT("UiMove"));
    }
    Heard=true; LastPanel=Panel; LastSwitches=Switches; LastCursor=Cursor;

    if (Paused()) return;
    if (Current().Type==Kind::Choice && !Untimed && !Echo && Remaining>0 && Remaining<=3)
    {
        const int Second=FMath::CeilToInt(Remaining);
        if (Second!=LastSecond) Sfx(TEXT("Tick"));
        LastSecond=Second;
    }
    else LastSecond=0;
    if (Current().Type==Kind::Timing)
    {
        Beating+=Dt;
        if (Beating>=(Current().Value==1 ? 1.25f : .75f)) { Beating=0; Sfx(TEXT("Heart"),.8f); }
    }
    else Beating=1;
    // Walking and crouching. The sprint already has its own footfall.
    const float Speed=Pawn->GetVelocity().Size2D();
    if (Speed>20 && Speed<APHCharacter::WalkSpeed+30 && Pawn->GetCharacterMovement()->IsMovingOnGround())
    {
        Walked+=Speed*Dt;
        if (Walked>(Pawn->bIsCrouched ? 58 : 74))
        {
            Walked=0;
            Step=(Step+FMath::RandRange(1,3))%4;
            const bool Soft=At.Y<2000 || Ch==1;
            Sfx(*FString::Printf(TEXT("Step%s%d"),Soft?TEXT("Soft"):TEXT("Hard"),Step),Pawn->bIsCrouched ? .35f : .75f);
        }
    }
    else Walked=50;
}
