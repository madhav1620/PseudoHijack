#if WITH_DEV_AUTOMATION_TESTS
#include "World/PHCharacter.h"
#include "World/PHLocomotion.h"
#include "Components/SkeletalMeshComponent.h"
#include "World/PHInteractable.h"
#include "World/PHAisle.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "TimerManager.h"
#include "UnrealClient.h"

static bool CheckPassengers(UWorld* World)
{
    TSet<FIntPoint> Bodies,Heads;
    TSet<FName> Parts;
    for (TActorIterator<AActor> Actor(World); Actor; ++Actor)
    {
        for (auto* C : Actor->GetComponentsByTag(UInstancedStaticMeshComponent::StaticClass(),TEXT("Passenger")))
        {
            auto* Batch=CastChecked<UInstancedStaticMeshComponent>(C);
            UStaticMesh* Mesh=Batch->GetStaticMesh();
            if (!Mesh || !Batch->GetInstanceCount() || Batch->GetCollisionEnabled()!=ECollisionEnabled::NoCollision ||
                Batch->GetNumMaterials()!=1 || !Batch->GetMaterial(0)) return false;
            Parts.Add(Mesh->GetFName());
            const bool Head=Mesh->GetName().StartsWith(TEXT("SM_Head"));
            auto& Points=Head ? Heads : Bodies;
            for (int I=0; I<Batch->GetInstanceCount(); ++I)
            {
                FTransform Pose;
                if (!Batch->GetInstanceTransform(I,Pose,true)) return false;
                const auto P=Pose.GetLocation();
                const FIntPoint Key(FMath::RoundToInt(P.X),FMath::RoundToInt(P.Y));
                if (Points.Contains(Key) || (Head ? P.Z<130 || P.Z>140 : P.Z!=0) ||
                    (Key.X==1040 && (Key.Y==130 || Key.Y==193)) || (Key.X==260 && Key.Y==-166) ||
                    FMath::Abs(P.Y-Aisle::LeftLane)<110 || FMath::Abs(P.Y-Aisle::RightLane)<110) return false;
                Points.Add(Key);
            }
        }
    }
    return Parts.Num()==10 && Bodies.Num()>=90 && Bodies.Num()<=130 && Heads.Num()==Bodies.Num() &&
        Bodies.Difference(Heads).IsEmpty();
}

// Runs only in an explicitly requested standalone development test session.
void RunPHMovementTest(UWorld* World)
{
    auto* PC = World->GetFirstPlayerController();
    auto* Pawn = CastChecked<APHCharacter>(PC->GetPawn());
    const bool Pad = FParse::Param(FCommandLine::Get(),TEXT("PHPad"));
    const FKey Sprint = Pad ? EKeys::Gamepad_LeftShoulder : EKeys::LeftShift;
    const FKey Duck = Pad ? EKeys::Gamepad_FaceButton_Right : EKeys::C;
    const FKey Cover = Pad ? EKeys::Gamepad_LeftTrigger : EKeys::Q;
    const FKey Vault = Pad ? EKeys::Gamepad_FaceButton_Bottom : EKeys::SpaceBar;
    const FKey Use = Pad ? EKeys::Gamepad_FaceButton_Left : EKeys::E;
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Pawn,
        [=,Stage=0,Time=0.f,Forward=false,Passed=true]() mutable
    {
        Time += 0.033f;
        auto Key = [PC](FKey K,bool Press)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Press?IE_Pressed:IE_Released,
                Press?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto Check = [&](const TCHAR* Name, bool Ok)
        {
            Passed &= Ok;
            UE_LOG(LogTemp,Display,TEXT("PHMove %s %s X=%.1f Z=%.1f speed=%.1f"),Name,Ok?TEXT("OK"):TEXT("FAIL"),
                Pawn->GetActorLocation().X,Pawn->GetActorLocation().Z,Pawn->GetVelocity().Size2D());
        };
        auto Walk = [&](bool On)
        {
            Forward=On;
            if (!Pad) Key(EKeys::W,On);
        };
        auto Capture = [Pad](FString Name)
        {
            if (!Pad) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name+TEXT(".png"),true,false);
        };
        const auto* Body = Pawn->GetMesh();
        auto Height = [Body](FName Joint)
        {
            return Body->GetSocketTransform(Joint,RTS_Component).GetLocation().Z;
        };
        const double Speed = Pawn->GetVelocity().Size2D();
        if (Time>=0.26f)
        {
            switch(Stage)
            {
            case 0:
                if (Time<1.5f) break;
                Check(TEXT("IdlePose"),Cast<UPHLocomotion>(Body->GetAnimInstance()) &&
                    Height(TEXT("Head"))>150 && Height(TEXT("hand_r"))<120 &&
                    FMath::Abs(Body->GetRelativeLocation().Z+90)<1);
                Capture(TEXT("Start31")); ++Stage; break;
            case 1: Walk(true); ++Stage; break;
            case 2: Capture(TEXT("Walk44")); Check(TEXT("Walk"),FMath::Abs(Speed-195)<3); Key(Duck,true); ++Stage; break;
            case 3: Check(TEXT("LowPose"),Height(TEXT("Head"))<110 && FMath::Abs(Body->GetRelativeLocation().Z+60)<1);
                Check(TEXT("Crouch"),Pawn->IsCrouched() && Speed>20 && Speed<100); Key(Duck,false); ++Stage; break;
            case 4: Key(Duck,true); ++Stage; break;
            case 5: Key(Duck,false); Key(Sprint,true); ++Stage; break;
            case 6: Capture(TEXT("Run44")); Check(TEXT("Run"),FMath::Abs(Speed-555)<3 && Height(TEXT("Head"))<154); ++Stage; break;
            case 7:
                if (!Pawn->NearCart() && Time<3) break;
                Walk(false); Key(Sprint,false); Key(Cover,true); ++Stage; break;
            case 8:
                Check(TEXT("Cover"),Pawn->InCover() && Pawn->IsCrouched() && Height(TEXT("Head"))<95);
                Capture(TEXT("Cover31")); Key(Cover,false); ++Stage; break;
            case 9: Key(Vault,true); ++Stage; break;
            case 10: Check(TEXT("Vault"),Pawn->Vaulting()); Key(Vault,false); ++Stage; break;
            case 11:
                if (Time<0.9f) break;
                Check(TEXT("Landing"),!Pawn->Vaulting() && Pawn->GetActorLocation().X>Aisle::Cart+80);
                Walk(true); Key(Sprint,true); ++Stage; break;
            case 12:
                if (Time<4)
                {
                    auto* Target = Pawn->InteractionTarget();
                    if (!Target || Target->Id!=TEXT("CrewPanel")) break;
                }
                Walk(false); Key(Sprint,false); Key(Use,true); ++Stage; break;
            case 13:
                Check(TEXT("Interact"),Pawn->PanelOn()); Key(Use,false);
                Capture(TEXT("Panel31")); ++Stage; break;
            case 14:
                // Sweep the live player capsule around the cart via the public crossovers.
                Pawn->SetActorLocationAndRotation({195,Aisle::LeftLane,93},FRotator::ZeroRotator);
                PC->SetControlRotation(FRotator(-13,60,0));
                ++Stage; break;
            case 15:
                if (Time<0.6f) break;
                Capture(TEXT("TwinAisle"));
                ++Stage; break;
            case 16:
                Pawn->SetActorLocation({195,Aisle::RightLane,93},true);
                Check(TEXT("FrontCross"),Pawn->GetActorLocation().Y>Aisle::RightLane-1);
                PC->SetControlRotation(FRotator(-13,0,0));
                ++Stage; break;
            case 17:
                if (Time<0.6f) break;
                Capture(TEXT("RightAisle"));
                ++Stage; break;
            case 18:
                Pawn->SetActorLocation({2015,Aisle::RightLane,93},true);
                Check(TEXT("BypassCart"),Pawn->GetActorLocation().X>2014 && !Pawn->NearCart());
                ++Stage; break;
            case 19:
                Pawn->SetActorLocation({2015,Aisle::LeftLane,93},true);
                Check(TEXT("RearCross"),Pawn->GetActorLocation().Y<Aisle::LeftLane+1);
                ++Stage; break;
            case 20:
                Pawn->SetActorLocation({1820,Aisle::LeftLane,93},true);
                Pawn->SetActorLocation({1820,Aisle::RightLane,93},true);
                Check(TEXT("CenterSeatsBlock"),Pawn->GetActorLocation().Y<100);
                ++Stage; break;
            case 21:
                Pawn->SetActorLocationAndRotation({195,Aisle::LeftLane,93},FRotator::ZeroRotator);
                Time=0;
                PC->SetControlRotation(FRotator(-13,90,0));
                ++Stage; break;
            case 22:
                if (Time<1.4f) break;
                Time=0;
                Check(TEXT("RightPivot"),FMath::Abs(Body->GetRelativeRotation().Yaw-90)<2);
                PC->SetControlRotation(FRotator(-13,0,0));
                ++Stage; break;
            case 23:
                if (Time<1.3f) break;
                Check(TEXT("LeftPivot"),FMath::Abs(Body->GetRelativeRotation().Yaw)<2 &&
                    FMath::Abs(Pawn->GetActorRotation().Yaw)<2);
                ++Stage; break;
            case 24:
                Check(TEXT("Passengers"),CheckPassengers(World));
                Pawn->SetActorLocationAndRotation({1450,Aisle::RightLane,93},FRotator(0,180,0));
                PC->SetControlRotation(FRotator(-15,146,0));
                ++Stage; break;
            case 25:
                if (Time<1.f) break;
                Capture(TEXT("Passengers"));
                ++Stage; break;
            case 26:
                UE_LOG(LogTemp,Display,TEXT("PHMovementTest: %s"),Passed?TEXT("PASS"):TEXT("FAIL"));
                FPlatformMisc::RequestExitWithStatus(false,Passed?0:1); ++Stage; break;
            }
            if (Stage!=0 && Stage!=7 && Stage!=11 && Stage!=12 && Stage!=15 && Stage!=17 && Stage!=22 && Stage!=23 && Stage!=25) Time=0;
        }
        if (Pad)
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::Gamepad_LeftY,
                Forward?1.f:0.f,0.033f,1,FPlatformTime::Cycles64()));
    }),0.033f,true);
}
#endif
