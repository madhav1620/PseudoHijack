#pragma once
class UWorld;
namespace PHProfile
{
    void Begin(UWorld* World);
    bool Wait(UWorld* World,int Step);
    void StartLoad();
    void Restored(UWorld* World);
}
