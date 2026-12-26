#if WITH_DEV_AUTOMATION_TESTS
#include "PHProfile.h"
#include "DynamicRHI.h"
#include "RenderTimer.h"
#include "EngineUtils.h"
#include "Engine/PointLight.h"
#include "Components/LightComponent.h"
#include "Engine/GameViewportClient.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace
{
    struct FSample { double Frame,Game,Render,GPU; int Step; };
    TArray<FSample> ProfileFrames;
    double CaptureStart=0,PreviousSample=0,RestoreStart=0;
    int ProfileStage=0;
    bool ProfileComplete=false;
}

void PHProfile::Begin(UWorld* World)
{
    FCoreDelegates::OnEndFrame.AddWeakLambda(World,[World]()
    {
        if (ProfileComplete) return;
        const double Now=FPlatformTime::Seconds();
        if (!CaptureStart)
        {
            const auto Size=World->GetGameViewport()->Viewport->GetSizeXY();
            UE_LOG(LogTemp,Display,TEXT("PHControl ticks=%lld size=%dx%d"),FDateTime::UtcNow().GetTicks(),Size.X,Size.Y);
            ProfileFrames.Reserve(50000);
            CaptureStart=PreviousSample=Now;
            return;
        }
        ProfileFrames.Add({(Now-PreviousSample)*1000,FPlatformTime::ToMilliseconds(GGameThreadTime),
            FPlatformTime::ToMilliseconds(GRenderThreadTime),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()),ProfileStage});
        PreviousSample=Now;
        if (Now-CaptureStart>=120)
        {
            ProfileComplete=true;
            FString Csv=TEXT("frame,game,render,gpu,step\n");
            for (const auto& S : ProfileFrames)
                Csv+=FString::Printf(TEXT("%.6f,%.4f,%.4f,%.4f,%d\n"),S.Frame,S.Game,S.Render,S.GPU,S.Step);
            if (!FFileHelper::SaveStringToFile(Csv,*(FPaths::ProjectSavedDir()/TEXT("Frames.csv"))))
                FPlatformMisc::RequestExitWithStatus(false,1);
        }
    });
}

bool PHProfile::Wait(UWorld* World,int Step)
{
    ProfileStage=Step;
    const double T=PreviousSample-CaptureStart;
    if (Step==1)
    {
        // Benchmark-only pulse on existing aisle lights during the crash.
        for (TActorIterator<APointLight> It(World); It; ++It)
            It->GetLightComponent()->SetIntensity(7200.f-4000.f*FMath::Clamp(1.-FMath::Abs(T-47.)/2.,0.,1.));
    }
    switch (Step)
    {
    case 32: return T<10;
    case 36: return T<30;
    case 39: return T<44;
    case 3: return T<68;
    case 10: return T<76;
    case 11: return T<82;
    case 12: return T<95;
    case 13: return T<106;
    case 14: return T<117;
    case 15: return !ProfileComplete;
    default: return false;
    }
}

void PHProfile::StartLoad() { RestoreStart=FPlatformTime::Seconds(); }

void PHProfile::Restored(UWorld* World)
{
    FCoreDelegates::OnEndFrame.AddWeakLambda(World,[]()
    {
        if (!RestoreStart) return;
        UE_LOG(LogTemp,Display,TEXT("PHRestore seconds=%.6f"),FPlatformTime::Seconds()-RestoreStart);
        RestoreStart=0;
        FPlatformMisc::RequestExitWithStatus(false,0);
    });
}
#endif
