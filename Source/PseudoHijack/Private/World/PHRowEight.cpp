#include "World/PHRowEight.h"
#include "World/PHCharacter.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    const FVector RowTenAnchor(1370,-18,94), Tara(1040,57,0), Guard(1260,340,0);
    enum EFigure { Witness, Crew, Joseph, Faiz, WalkerA, WalkerB };
}

void FPHRowEight::BuildFigures(AActor* Rig)
{
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Figure=[&](FVector Point,uint32 Shirt,double Yaw)
    {
        auto* Root=NewObject<USceneComponent>(Rig);
        Root->SetupAttachment(Rig->GetRootComponent());
        Root->SetRelativeLocation(Point);
        Root->SetRelativeRotation(FRotator(0,Yaw,0));
        Root->RegisterComponent();
        Figures.Add(Root);
        auto Part=[&](FVector P,FVector Size,uint32 Color)
        {
            auto* M=NewObject<UStaticMeshComponent>(Rig);
            M->SetupAttachment(Root);
            M->SetRelativeLocation(P);
            M->SetRelativeScale3D(Size/100.);
            M->SetStaticMesh(Ball);
            M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            M->SetCanEverAffectNavigation(false);
            M->CreateDynamicMaterialInstance(0,Paint)->SetVectorParameterValue(TEXT("Color"),
                FLinearColor::FromSRGBColor(FColor(Color|0xff000000)));
            M->RegisterComponent();
        };
        Part({0,0,115},{33,46,72},Shirt);
        Part({3,0,161},{24,22,31},0xbd8058);
        Part({-2,0,169},{24,24,22},0x261e20);
        Part({14,0,160},{5,6,7},0xaf7054);
        for (int S : {-1,1})
        {
            Part({0,S*10.,51},{18,18,96},0x1a243b);
            Part({5,S*10.,7},{30,16,12},0x151927);
            Part({0,S*23.,119},{14,14,46},Shirt);
            Part({4,S*23.,89},{11,11,31},0xbd8058);
        }
    };
    SeatWitness(Rig);
    Figure({983,-85,0},0x128e91,25);
    Figure({930,45,0},0x536db1,-15);
    Figure(Guard,0xa13532,-90);
    Figure(RowTenAnchor,0x668495,180);
    Figure(RowTenAnchor,0x855882,180);
}

void FPHRowEight::Begin(APHCharacter* Player,AActor* Rig,UPHNarrativeSubsystem* Session)
{
    Pawn=Player;
    Story=Session;
    Record=Story->GetSnapshot();
    BuildFigures(Rig);
    ResetApproach();
    if (Record.Question!=EPHQuestion::Unasked)
    {
        Route=Story->ReportPath;
        Retries=Story->ReportRetries;
        Beat=EPHBeat::Report;
    }
}

void FPHRowEight::ResetApproach()
{
    Pawn->UnCrouch();
    Pawn->GetCharacterMovement()->StopMovementImmediately();
    Pawn->ConsumeMovementInputVector();
    Pawn->SetActorLocationAndRotation(RowTenAnchor,FRotator(0,180,0));
    Pawn->GetController()->SetControlRotation(FRotator(-12,180,0));
    Route=EPHPath::None;
    Exposure=Window=0;
    bGroup=bRear=bRight=false;
    Figures[WalkerA]->SetVisibility(false,true);
    Figures[WalkerB]->SetVisibility(false,true);
    Figures[Faiz]->SetRelativeRotation(FRotator(0,-90,0));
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

void FPHRowEight::Tick(float Dt)
{
    Clock+=Dt;
    TickConversation(Dt);
    if (Ring.IsValid() && Clock>=2.4f && Beat==EPHBeat::Intro) { Ring->Stop(); Ring.Reset(); }
    if (Beat==EPHBeat::Intro)
    {
        if (!bBell && Clock>=1.1f) SoundBell();
        if (Clock>=10) { Beat=EPHBeat::Approach; Clock=0; }
        return;
    }
    if (Beat==EPHBeat::Question)
    {
        if (!bUntimed && (Remaining-=Dt)<=0) Answer(EPHQuestion::Open,true);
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
    if (bGroup)
    {
        Figures[WalkerA]->SetRelativeLocation({P.X-40,50,2*FMath::Sin(Clock*7)});
        Figures[WalkerB]->SetRelativeLocation({P.X+20,-82,2*FMath::Cos(Clock*7)});
    }
    Figures[Faiz]->SetRelativeRotation(FRotator(0,Window>0 ? 15 : -90,0));
    const bool Crossing=P.X<1520 && P.X>1180 && P.Y>98 && P.Y<350;
    const bool Left=P.X<1300 && P.X>1085 && P.Y<=98;
    const bool Hidden=Window>0 || (Left && (Pawn->IsCrouched() || bGroup));
    const bool Visible=(Crossing || Left) && !Hidden &&
        !Pawn->GetWorld()->LineTraceTestByChannel(Guard+FVector(0,0,159),P+FVector(0,0,37),
            ECC_Visibility,FCollisionQueryParams(NAME_None,false,Pawn));
    Exposure=Visible ? Exposure+Dt : FMath::Max(0.f,Exposure-Dt*2);
    if (P.Y<100 && bRight && Window>0 && bRear) Route=EPHPath::Rear;
    if (P.X<1230 && P.Y<98 && Route!=EPHPath::Rear && !bRight)
    {
        if (bGroup) Route=EPHPath::Group;
        else if (Pawn->IsCrouched()) Route=EPHPath::Low;
    }
    if (Exposure>=.55f || (P.X<1120 && Route==EPHPath::None) ||
        (P.X<1190 && P.Y>100) || (P.X<1580 && P.Y<95 && bRight && Route!=EPHPath::Rear && Window<=0))
    {
        ++Retries;
        ResetApproach();
        Warning=3;
    }
}

void FPHRowEight::Use()
{
    if (Beat==EPHBeat::Testimony)
    {
        if (++Speaker>=3) { EndConversation(); Beat=EPHBeat::Report; }
        else React();
        return;
    }
    if (Beat!=EPHBeat::Approach) return;
    const FVector P=Pawn->GetActorLocation();
    if (NearTara())
    {
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        Pawn->ConsumeMovementInputVector();
        Pawn->GetController()->SetControlRotation(FRotator(-10,180,0));
        Beat=EPHBeat::Question;
        StartConversation();
        Remaining=12;
        Figures[WalkerA]->SetVisibility(false,true);
        Figures[WalkerB]->SetVisibility(false,true);
    }
    else if (bRear && P.Y>350 && P.X>1200 && P.X<1640)
        Window=12;
    else if (P.Y<90 && P.X>=1300 && P.X<1480 && !Pawn->IsCrouched() && !bRight)
    {
        bGroup=!bGroup;
        Figures[WalkerA]->SetVisibility(bGroup,true);
        Figures[WalkerB]->SetVisibility(bGroup,true);
    }
}

void FPHRowEight::Answer(EPHQuestion Choice,bool Timeout)
{
    if (Beat!=EPHBeat::Question) return;
    const auto Commit=Timeout ? Story->ExpireQuestion(Record.SceneInstance) : Story->AskTara(Record.SceneInstance,Choice);
    if (Commit!=EPHCommit::Applied) return;
    Record=Story->GetSnapshot();
    Story->ReportPath=Route;
    Story->ReportRetries=Retries;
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
    if (Beat==EPHBeat::Question) bUntimed=!bUntimed;
}

const TCHAR* FPHRowEight::RouteName() const
{
    switch (Route)
    {
    case EPHPath::Group: return TEXT("Passenger cover");
    case EPHPath::Low: return TEXT("Low approach");
    case EPHPath::Rear: return TEXT("Rear diversion");
    default: return TEXT("Choose your approach");
    }
}

FString FPHRowEight::Hint() const
{
    const FVector P=Pawn->GetActorLocation();
    if (NearTara()) return TEXT("E / X     Speak to Tara in gold");
    if (Window>0) return TEXT("Cross to the left aisle at row 10. Reach Tara at 08.");
    if (bRear && P.Y>350 && P.X>1200 && P.X<1640) return TEXT("E / X     Signal a distraction, then cross");
    if (P.Y>350) return bRear ? TEXT("Follow the right aisle towards row 10") : TEXT("Reach the rear crossover past row 14 first");
    if (P.X>1480) return TEXT("Cross behind row 14 to the right aisle");
    if (bGroup) return TEXT("Walk with the group to 08. Running breaks cover.");
    if (Pawn->IsCrouched()) return TEXT("Stay low. Approach the gold shirt at 08.");
    if (P.X>=1300 && P.Y<90 && !bRight) return TEXT("E / X     Blend with returning passengers");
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
    if (Beat==EPHBeat::Approach && Warning>0) return TEXT("FAIZ     Back to your seat. Now.      /      Retry from row 10");
    if (Asking()) return CurrentLine==1 ? TEXT("ARJUN     The man in the yellow raincoat?") :
        TEXT("ARJUN     What did you hear?");
    if (Beat==EPHBeat::Testimony) return Account(Speaker);
    return {};
}

const TCHAR* FPHRowEight::Account(int Index) const
{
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
