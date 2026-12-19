#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SpringArmComponent.h"
#include "PHCameraArm.generated.h"

UCLASS()
class UPHCameraArm : public USpringArmComponent
{
    GENERATED_BODY()
public:
    UPHCameraArm();
    void SwapShoulder() { Shoulder = -Shoulder; }
    virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

protected:
    virtual FVector BlendLocations(const FVector& Desired, const FVector& Hit, bool bBlocked, float Dt) override;

private:
    float Shoulder = 54.f;
    double Clearance = 1000.;
};
