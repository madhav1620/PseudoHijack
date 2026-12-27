#include "../../Source/PseudoHijack/Private/Story/PHSeat14C.h"
#include <cassert>
#include <cstdio>
using namespace Seat14C;
using enum Answer;

// Enumerate authored choices and optional pickups. Multiple paths can share an ending.
void Sweep(Run R, unsigned (&Totals)[4])
{
    if (R.Next == Decision::Done)
    {
        const Answer Final = R.History[10];
        const bool Full = R.Count() >= 4 && R.SaraAlive && R.Trust >= 3 && R.Grip >= 2;
        const Ending Expected = Final != Broadcast || R.Count() < 3 ? Ending::SmallLosses :
                                Full ? Ending::WindowSeat : Ending::LastTransmission;
        assert(R.Result == Expected && R.Grip <= 5 && R.Has(Proof::Recording));
        assert(R.Has(Proof::Letter) == (R.SaraAlive && R.Trust >= 3));
        assert(!R.Has(Proof::Call) || R.ChotuHelps || R.Radio);
        assert(R.ThapaHelps == (R.History[9] == ShowPage && R.Has(Proof::Drive)));
        ++Totals[static_cast<unsigned>(Expected)];
        return;
    }
    Proof Item = Proof::Recording;
    if (R.Next == Decision::Gate) Item = Proof::Pass;
    if (R.Next == Decision::Chotu) Item = Proof::List;
    if (R.Next == Decision::Signature) Item = Proof::Call;
    if (R.Next == Decision::Meera) Item = Proof::Drive;
    Run Picked = R;
    if (Picked.Collect(Item)) Sweep(Picked, Totals);
    int Options = 0;
    for (int I = 0; I < static_cast<int>(Silence); ++I)
    {
        Run Branch = R;
        if (!Branch.Choose(static_cast<Answer>(I))) continue;
        ++Options;
        Sweep(Branch, Totals);
    }
    assert(Options >= 2 && Options <= 4);
}

int main()
{
    unsigned Totals[4]{};
    Sweep(Run{}, Totals);
    assert(Totals[1] && Totals[2] && Totals[3]);
    std::printf("Rule paths: %u / %u / %u\n", Totals[1], Totals[2], Totals[3]);
    Run R;
    assert(R.Grip == 3 && R.Trust == 0 && R.Count() == 0);
    assert(!R.Choose(Silence) && !R.Choose(Broadcast) && !R.Collect(Proof::Letter));
    assert(R.Collect(Proof::Pass) && !R.Collect(Proof::Pass));
    assert(R.Choose(Observe) && R.KnowsSeats && !R.Choose(Observe));
    assert(R.Choose(Ask) && R.Choose(BreatheSuccess) && R.Choose(DistractSuccess));
    assert(R.TrolleyKey && R.Collect(Proof::List));
    Run Threat = R;
    assert(Threat.Choose(Threaten) && !Threat.Collect(Proof::Call));
    assert(R.Choose(Talk) && R.Collect(Proof::Call));
    assert(R.Choose(Investigate) && R.Collect(Proof::Drive));
    assert(R.Choose(Accept) && R.Grip == 5 && R.HallucinationsSuppressed);
    assert(R.Choose(AssistMirza));
    Run Three = R;
    assert(Three.Choose(Fire) && Three.SaraAlive && !Three.Has(Proof::Letter));
    assert(Three.Choose(ShowPage) && Three.Choose(Broadcast) && Three.Result == Ending::LastTransmission);
    assert(R.Choose(Shield) && R.Has(Proof::Letter) && R.Count() == 6);
    assert(R.Choose(ShowPage) && R.ThapaHelps && !R.HallucinationsSuppressed);
    Run DealPath = R, ShotPath = R;
    assert(R.Choose(Broadcast) && R.Result == Ending::WindowSeat && !R.Choose(Deal));
    assert(DealPath.Choose(Deal) && DealPath.Result == Ending::SmallLosses);
    assert(ShotPath.Choose(Shoot) && ShotPath.Result == Ending::SmallLosses);
    Run Weak;
    assert(Weak.Choose(Report) && Weak.Choose(Demand) && Weak.Choose(AnswerAnvi));
    assert(Weak.Grip == 1 && Weak.Watched && Weak.Choose(Draw));
    assert(Weak.Choose(Subdue) && Weak.Collect(Proof::Call));
    assert(Weak.Choose(Blame) && Weak.Choose(Stay) && Weak.PassengerDeaths == 2);
    assert(Weak.Choose(SendNaina) && Weak.Choose(Fire) && !Weak.SaraAlive);
    assert(Weak.Choose(ShowPage) && !Weak.ThapaHelps && Weak.Count() == 2);
    assert(Weak.Choose(Broadcast) && Weak.Result == Ending::SmallLosses);
    assert(Resolve(Broadcast, 3, true, 3, 2) == Ending::LastTransmission);
    assert(Resolve(Broadcast, 4, true, 3, 2) == Ending::WindowSeat);
    assert(Resolve(Broadcast, 4, true, 3, 1) == Ending::LastTransmission);
    assert(Resolve(Broadcast, 4, true, 2, 2) == Ending::LastTransmission);
    assert(Resolve(Broadcast, 4, false, 3, 2) == Ending::LastTransmission);
    assert(Resolve(Silence, 6, true, 5, 5) == Ending::Pending);
    std::puts("PASS: Seat 14C draft rules, 3 endings, 6 evidence items and broadcast boundaries");
}
