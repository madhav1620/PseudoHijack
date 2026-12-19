#include "World/PHCameraArm.h"

UPHCameraArm::UPHCameraArm()
{
    TargetArmLength = 218;
    TargetOffset.Z = 52;
    SocketOffset.Y = Shoulder;
    bUsePawnControlRotation = true;
    bDoCollisionTest = true;
    ProbeChannel = ECC_Camera;
    ProbeSize = 15;
}

void UPHCameraArm::TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    SocketOffset.Y = FMath::Lerp(SocketOffset.Y,double(Shoulder),1.-FMath::Exp(-15.*Dt));
    Super::TickComponent(Dt,TickType,TickFunction);
}

FVector UPHCameraArm::BlendLocations(const FVector& Desired, const FVector& Hit, bool bBlocked, float Dt)
{
    // Retract immediately. Extend only along this frame's swept segment, even during fast turns.
    const FVector Origin = GetComponentLocation()+TargetOffset;
    const FVector Limit = (bBlocked ? Hit : Desired)-Origin;
    const double Length = Limit.Size();
    Clearance = Length < Clearance ? Length : FMath::Lerp(Clearance,Length,1.-FMath::Exp(-9.*Dt));
    if (Length-Clearance < 0.1) Clearance = Length;
    return Origin+Limit.GetClampedToMaxSize(Clearance);
}
