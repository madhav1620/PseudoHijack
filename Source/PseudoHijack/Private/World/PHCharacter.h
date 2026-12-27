#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "World/PHDisguise.h"
#include "World/PHIntervention.h"
#include "World/PHRowEight.h"
#include "World/PHCampaign.h"
#include "PHCharacter.generated.h"

struct FInputActionValue;
class UInputMappingContext;
class UStaticMeshComponent;
class UPHInteractable;

enum class EPHGesture : uint8 { None, Reach, Change, Signal, Assist };

struct FPHGesture
{
    EPHGesture Kind = EPHGesture::None;
    TWeakObjectPtr<UPHInteractable> Pending;
    FVector Point = FVector::ZeroVector;
    float Age = 0, Contact = .18f;
    bool Active() const { return Kind!=EPHGesture::None; }
};

UCLASS()
class APHCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    APHCharacter();
    static constexpr float WalkSpeed=195.f, SprintSpeed=555.f;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    const FPHDisguise& Clothes() const { return Outfit; }
    FPHRowEight Mission;
    FPHCampaign Campaign;
    FPHPerception TravellerSense;
#if WITH_DEV_AUTOMATION_TESTS
    bool bSenseDebug=false;
    void ToggleSenseDebug();
#endif
    FPHIntervention& Drill() { return Intervention; }
    void StartRehearsal();
    bool NearCart() const;
    UPHInteractable* InteractionTarget() const;
    bool Inspected(FName Id) const { return Inspections.Contains(Id); }
    int32 InspectionCount() const { return Inspections.Num(); }
    const FText& LastObservation() const { return Observation; }
    bool InCover() const { return bCover; }
    bool Vaulting() const { return VaultTime >= 0.f; }
    bool PanelOn() const;
    class UPHInventory* GetInventory() const { return Inventory; }
    bool Running() const { return bRun; }
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    UFUNCTION(BlueprintCallable, Category="Camera")
    bool SetTaraView(bool bEnabled);
    UFUNCTION(BlueprintPure, Category="Camera")
    bool InTaraView() const { return bTaraView; }

private:
    friend class UPHInventory;
    FPHDisguise Outfit;
    FPHIntervention Intervention;
    TWeakObjectPtr<UStaticMeshComponent> WaterBarrier;
    bool UseStation(UPHInteractable* Station);
    void RefreshOutfit();
    int32 LastFabric = -1;
    UPROPERTY() TObjectPtr<class UPHInventory> Inventory;
    void ToggleTara();
    void OpenQuestion();
    void LeadQuestion();
    void RestartMission();
    void AccessOptions();
    void SaveSlot();
    void LoadSlot();
    void SwitchMode();
    void SwapShoulder();
    void UpdateBodyVisibility(const FVector& Eye);
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Stick(const FInputActionValue& Value);
    void Run(const FInputActionValue& Value);
    void Duck();
    void Cover();
    void Vault();
    void Interact();
    void UpdateGesture(float Dt);
    void CommitInteraction(UPHInteractable* Target);
    FPHGesture Gesture;
    void Animate(float Dt);
    bool bLoudStep=false;
    void Observe(FPHPerception& Sense,float Dt,FVector Eye,FVector Direction,bool CanSee) const;
    bool TravellerCanSee() const;
    void CreateBody();
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    friend struct FPHLocomotionProxy;
    friend struct FPHRowEight;
    void LoadWitnessAssets();
    UPROPERTY() TObjectPtr<class USkeletalMesh> SeatedTara;
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> ScratchLines;
    UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Clips;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Shirt;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Tee;
    UPROPERTY() TObjectPtr<class UMaterialInterface> Apron;
    int32 ShirtSlot = INDEX_NONE;
    float MoveAlpha = 0, RunAlpha = 0, CoverAlpha = 0, IdleTime = 0;
    float TurnTime = 0, TurnAngle = 0, TurnStart = 0, BodyOffset = 0;
    float StillTime = 0, LastYaw = 0, PivotWeight = 0;
    bool bLeftPivot = false;
    UPROPERTY() TObjectPtr<class UPHCameraArm> Boom;
    UPROPERTY() TObjectPtr<class ACameraActor> TaraCamera;
    bool bTaraView = false;
    bool bBodyHidden = false;
    TSet<FName> Inspections;
    TWeakObjectPtr<UPHInteractable> Panel;
    FText Observation;
    float ObservationTime = 0;
    bool bRun = false, bCover = false;
    float VaultTime = -1, Stride = 0, Lean = 0;
    FVector LaunchPoint, Landing;
};
