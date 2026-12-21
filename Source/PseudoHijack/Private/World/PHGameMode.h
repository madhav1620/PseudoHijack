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
    class USkeletalMeshComponent* AddRole(AActor* Rig,FName Name,FVector Point,double Yaw,bool Walking=false);

    void SetGuardGait(USkeletalMeshComponent* Guard,float Speed,bool ChangeClip) const;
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
        bool Moving=false;
    };
    TArray<FGlance> Heads;
    FTimerHandle GlanceTimer;
    void LoadPassengers();
    void FillSeats(AActor* Rig,const TArray<FVector>& Seats);
    void Glance();
};
