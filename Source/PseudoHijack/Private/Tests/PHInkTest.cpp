#if WITH_DEV_AUTOMATION_TESTS
#include "Dialogue/PHTaraDialogue.h"
#include "Session/PHNarrativeSubsystem.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

namespace
{
    bool CheckTara(UPHNarrativeSubsystem* Session, EPHQuestion Choice, bool Timeout)
    {
        Session->ReplayPrototype();
        Session->EnterCabin();
        const auto Before = Session->GetSnapshot();
        const auto Prompt = FPHTaraDialogue::Read(Before);
        if (Prompt.Options.Num()!=2 || !Prompt.Caption.IsEmpty()) return false;

        const auto Commit = Timeout ? Session->ExpireQuestion(Before.SceneInstance) :
            Session->AskTara(Before.SceneInstance, Choice);
        if (Commit!=EPHCommit::Applied) return false;
        auto Saved = Session->GetSnapshot();
        const auto Reply = FPHTaraDialogue::Read(Saved);
        UE_LOG(LogTemp, Display, TEXT("PHInkTest: timeout=%d option=%s line=%s %s"),
            Timeout, *Saved.Option(TEXT("A")).ToString(), *Reply.LineId, *Reply.Caption);
        const bool Lead = Choice==EPHQuestion::Lead;
        if (Saved.Question!=Choice || Saved.bTimedOut!=Timeout || !Reply.Options.IsEmpty() ||
            Reply.LineId!=(Lead ? TEXT("PH.C01.TARA.020") : TEXT("PH.C01.TARA.010")) ||
            Reply.Caption!=(Lead ? TEXT("TARA     Yellow? Yes, I heard someone say that. I was picking up my bag.") :
                TEXT("TARA     I heard someone say it. I was picking up my bag."))) return false;
        if (Session->AskTara(Before.SceneInstance, Lead ? EPHQuestion::Open : EPHQuestion::Lead)
            !=EPHCommit::Conflict || Session->GetSnapshot().Revision!=Saved.Revision) return false;

        // Exercise serialization without touching a player's save slots.
        TArray<uint8> Bytes;
        FMemoryWriter Writer(Bytes);
        FObjectAndNameAsStringProxyArchive Out(Writer, false);
        FPHStorySnapshot::StaticStruct()->SerializeItem(Out, &Saved, nullptr);
        FPHStorySnapshot Loaded;
        FMemoryReader Reader(Bytes);
        FObjectAndNameAsStringProxyArchive In(Reader, false);
        FPHStorySnapshot::StaticStruct()->SerializeItem(In, &Loaded, nullptr);
        FPHStory Restored;
        if (Out.IsError() || In.IsError() || !Restored.Restore(Loaded)) return false;
        const auto Reentry = FPHTaraDialogue::Read(Restored.Read());
        return Restored.Read().SceneInstance!=Before.SceneInstance && Restored.Read().bTimedOut==Timeout &&
            Restored.Read().Revision==Saved.Revision && Reentry.Options.IsEmpty() &&
            Reentry.LineId==Reply.LineId && Reentry.Caption==Reply.Caption;
    }
}

void RunPHInkTest(UPHNarrativeSubsystem* Session)
{
    bool Passed = CheckTara(Session, EPHQuestion::Open, false);
    Passed &= CheckTara(Session, EPHQuestion::Lead, false);
    Passed &= CheckTara(Session, EPHQuestion::Open, true);
    UE_LOG(LogTemp, Display, TEXT("PHInkTest: %s"), Passed ? TEXT("PASS") : TEXT("FAIL"));
    FPlatformMisc::RequestExitWithStatus(false, Passed ? 0 : 1);
}
#endif
