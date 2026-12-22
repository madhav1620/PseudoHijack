#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PHGameMode.generated.h"

class UInstancedStaticMeshComponent;

UCLASS()
class APHGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    APHGameMode();
    virtual void StartPlay() override;
    UPROPERTY() TObjectPtr<class UStaticMesh> CabinSeat;
    UPROPERTY() TObjectPtr<class UStaticMesh> CabinArm;
    UPROPERTY() TObjectPtr<class UStaticMesh> CabinBay;
    class USkeletalMeshComponent* AddRole(AActor* Rig,FName Name,FVector Point,double Yaw,bool Walking=false);

    void SetGait(USkeletalMeshComponent* Mesh,float Speed,bool ChangeClip,bool Female=false) const;
    void StartlePassengers(const AActor* Player,FVector Source);
    void ResetPassengers();
    int32 AlarmedSeats() const;
private:
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Modules;
    UPROPERTY() TMap<FName,TObjectPtr<class USkeletalMesh>> Roles;
    UPROPERTY() TMap<FName,TObjectPtr<class UAnimSequence>> Motions;
    struct FGlance
    {
        TWeakObjectPtr<UInstancedStaticMeshComponent> Batch;
        int32 Index;
        FTransform Rest;
        float Offset;
        TWeakObjectPtr<UInstancedStaticMeshComponent> Body;
        int32 BodyIndex;
        int32 Routine;
        float Alarm=0, Flinch=0, Attention=0, WatchYaw=0, Focus=0;
        bool Moving=false;
    };
    TArray<FGlance> Heads;
    FTimerHandle GlanceTimer;
    void LoadPassengers();
    void FillSeats(AActor* Rig,const TArray<FVector>& Seats);
    void Glance();
};
