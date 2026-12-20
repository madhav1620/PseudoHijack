#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "PHLocomotion.generated.h"

UCLASS(Transient)
class UPHLocomotion final : public UAnimInstance
{
    GENERATED_BODY()
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
