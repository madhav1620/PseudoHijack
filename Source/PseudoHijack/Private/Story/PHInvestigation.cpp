#include "Story/PHInvestigation.h"

void FPHInvestigation::Inspect(const FPHStorySnapshot& S)
{
    if (S.Evidence.IsEmpty()) { Close(); return; }
    if (!Active()) { Cursor=0; return; }
    if (Pinned!=INDEX_NONE) { Pinned=INDEX_NONE; return; }
    if (S.Evidence.Num()<2) return;
    Pinned=Cursor;
    Step(S,1);
}

void FPHInvestigation::Step(const FPHStorySnapshot& S,int32 Direction)
{
    const int32 Count=S.Evidence.Num();
    if (!Active() || Count<2 || !Direction) return;
    do { Cursor=(Cursor+(Direction>0 ? 1 : -1)+Count)%Count; }
    while (Cursor==Pinned);
}

const TCHAR* FPHInvestigation::Source(const FPHEvidenceRecord& E)
{
    if (E.Source==TEXT("TaraBag")) return TEXT("Bag bell");
    if (E.Source==TEXT("Photographer")) return TEXT("Cuff photograph");
    if (E.Source==TEXT("JosephPacket")) return TEXT("Hall recording");
    if (E.Source==TEXT("MeeraPhone")) return TEXT("Cabin video");
    if (E.Source==TEXT("Tara")) return TEXT("Tara");
    if (E.Source==TEXT("Leela")) return TEXT("Leela");
    if (E.Source==TEXT("Joseph")) return TEXT("Joseph");
    return TEXT("Unknown source");
}

const TCHAR* FPHInvestigation::Channel(const FPHEvidenceRecord& E)
{
    if (E.Kind==TEXT("Saw")) return TEXT("SAW");
    if (E.Kind==TEXT("Heard")) return TEXT("HEARD");
    if (E.Kind==TEXT("Recognised")) return TEXT("HEARD / RECOGNISED");
    if (E.Kind==TEXT("Handled")) return TEXT("HANDLED");
    return TEXT("UNVERIFIED");
}

TArray<FString> FPHInvestigation::Reconstruct(const FPHEvidenceRecord& E)
{
    if (E.Id==TEXT("BagBell")) return {TEXT("The tray crashes in the aisle."),
        TEXT("A bell rings beside Tara's bag."),TEXT("The question about a yellow raincoat follows.")};
    if (E.Id==TEXT("Claim")) return {TEXT("Tara bends to pick up her bag."),
        TEXT("She hears someone make a claim."),TEXT("She reports hearing it. She never describes seeing entry.")};
    if (E.Id==TEXT("Fabric")) return {TEXT("Leela moves a coat back to seat 2C."),
        E.Prompt.IsNone() ? TEXT("She remembers the cuff catching on her ring.") :
            TEXT("She repeats the colour after Arjun mentions it."),
        TEXT("Her account places the garment, not its wearer.")};
    if (E.Id==TEXT("Wording")) return {TEXT("Joseph hears the question in the cabin."),
        TEXT("He recognises wording from Sagar Hall."),TEXT("His memory concerns the words, not a cockpit sighting.")};
    if (E.Id==TEXT("CuffPhoto")) return {TEXT("A photographer captures the tray crash."),
        TEXT("The image shows the torn cuff at that moment."),TEXT("The photograph cannot establish who wore the coat.")};
    if (E.Id==TEXT("CabinVideo")) return {TEXT("Meera's phone starts recording before the crash."),
        TEXT("The first subject in the frame is Arjun."),TEXT("The cabin clip survives on the recovered phone.")};
    if (E.Id==TEXT("HallAudio")) return {
        TEXT("-17 s    A survivor describes a chain in someone's hand."),
        TEXT("-12 s    The officer asks about a yellow raincoat."),
        TEXT("  -9 s    The survivor asks who he means."),
        TEXT("  -7 s    The officer points out a man carrying a survivor."),
        TEXT("  -3 s    A second voice repeats the colour."),
        TEXT("   0 s    Metal chair scrape. The public clip starts here.")};
    return {};
}

FString FPHInvestigation::Compare(const FPHStorySnapshot& S,int32 First,int32 Second)
{
    if (!S.Evidence.IsValidIndex(First) || !S.Evidence.IsValidIndex(Second) || First==Second) return {};
    const auto& A=S.Evidence[First];
    const auto& B=S.Evidence[Second];
    auto Has=[&](FName Id) { return A.Id==Id || B.Id==Id; };
    if (A.Id==B.Id || A.Source==B.Source) return {};
    if (!A.Prompt.IsNone() && A.Prompt==B.Prompt)
        return TEXT("Both heard Arjun supply the colour. Repeating it adds no independent sighting.");
    if (Has(TEXT("HallAudio")))
    {
        if (Has(TEXT("CabinVideo"))) return TEXT("Two separate recordings. Only the hall original captures the question before the scrape.");
        if (Has(TEXT("Wording"))) return TEXT("Joseph recognised the earlier question. The original places it before the public clip.");
        if (Has(TEXT("Claim"))) return TEXT("Both accounts turn on spoken words. Neither identifies who fastened the chain.");
        return TEXT("The original records a chain in a hand. It cannot establish who fastened it.");
    }
    if (Has(TEXT("CuffPhoto")) && Has(TEXT("Fabric")))
        return TEXT("The torn cuff supports Leela's account of the coat. Its wearer remains unidentified.");
    if (Has(TEXT("BagBell")) && Has(TEXT("Claim")))
        return TEXT("The bell fits Tara reaching for her bag. She heard a claim, not a cockpit sighting.");
    if (Has(TEXT("CabinVideo")))
        return TEXT("The camera was on Arjun before the crash. The footage alone cannot establish motive.");
    if (Has(TEXT("Wording")) && Has(TEXT("Claim")))
        return TEXT("Tara heard a claim. Joseph recognised a phrase. Neither witnessed a cockpit entry.");
    if (Has(TEXT("Fabric")) && Has(TEXT("Claim")))
        return TEXT("Leela handled a coat. Tara heard a claim. Neither places its wearer at the cockpit.");
    if (Has(TEXT("Fabric")) && Has(TEXT("Wording")))
        return TEXT("The coat and the familiar wording have different sources. Neither identifies a wearer.");
    return TEXT("These sources do not establish a direct link. Try another pair.");
}
