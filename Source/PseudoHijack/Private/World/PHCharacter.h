#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PHCharacter.generated.h"

struct FInputActionValue;
class UInputMappingContext;
class UStaticMeshComponent;

UCLASS()
class APHCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    APHCharacter();
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    bool NearCart() const;
    bool NearPanel() const;
    bool InCover() const { return bCover; }
    bool Vaulting() const { return VaultTime >= 0.f; }
    bool PanelOn() const { return bPanel; }
    bool Running() const { return bRun; }

private:
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Stick(const FInputActionValue& Value);
    void Run(const FInputActionValue& Value);
    void Duck();
    void Cover();
    void Vault();
    void Interact();
    void Animate(float Dt);
    void CreateBody();
    UPROPERTY() TObjectPtr<UInputMappingContext> Controls;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
    UPROPERTY() TObjectPtr<class USpringArmComponent> Boom;
    bool bRun = false, bCover = false, bPanel = false;
    float VaultTime = -1, Stride = 0, Lean = 0, Reach = 0;
    FVector LaunchPoint, Landing;
};
