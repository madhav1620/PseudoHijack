#pragma once

// Isolated draft rules. No dependency on AAJ-406 saves, UI or story enums.
namespace Seat14C
{
constexpr double ChoiceSeconds = 7.0;
enum class Proof : unsigned { Pass, List, Call, Drive, Recording, Letter };
enum class Decision { Gate, Coffee, Hairclip, Chain, Chotu, Signature, Meera, Landing, Sara, Thapa, Sen, Done };
enum class Answer
{
    Report, Observe, Confront,
    Ask, Smile, Demand,
    AnswerAnvi, BreatheSuccess, BreatheFailure,
    Draw, StayDown, DistractSuccess, DistractFailure,
    Talk, Subdue, Threaten,
    Deny, Blame, Investigate,
    Stay, Accept,
    AssistMirza, SendNaina,
    Shield, Fire, RetrieveDrive,
    ShowPage, Fight,
    Broadcast, Shoot, Deal,
    Silence
};
enum class Ending { Pending, WindowSeat, SmallLosses, LastTransmission };

inline Ending Resolve(Answer Final, int Count, bool SaraAlive, int Trust, int Grip)
{
    if (Final == Answer::Shoot || Final == Answer::Deal) return Ending::SmallLosses;
    if (Final != Answer::Broadcast) return Ending::Pending;
    if (Count >= 4 && SaraAlive && Trust >= 3 && Grip >= 2) return Ending::WindowSeat;
    return Count < 3 ? Ending::SmallLosses : Ending::LastTransmission;
}

struct Run
{
    Decision Next = Decision::Gate;
    int Grip = 3, Trust = 0, PassengerDeaths = 0;
    bool SaraAlive = true, KnowsSeats = false, Watched = false, LostSpare = false;
    bool Napkin = false, TrolleyKey = false, RibInjury = false, HallucinationsSuppressed = false;
    bool ChotuHelps = false, Radio = false, ThapaHelps = false;
    Ending Result = Ending::Pending;
    Answer History[static_cast<int>(Decision::Done)]{};

    bool Has(Proof P) const { return (Mask & Bit(P)) != 0; }
    int Count() const
    {
        int N = 0;
        for (unsigned Bits = Mask; Bits; Bits &= Bits - 1) ++N;
        return N;
    }
    bool Collect(Proof P)
    {
        switch (P)
        {
        case Proof::Pass: if (Next > Decision::Coffee) return false; break;
        case Proof::List: if (Next != Decision::Chotu) return false; break;
        case Proof::Call: if (Next != Decision::Signature || !(Radio || ChotuHelps)) return false; break;
        case Proof::Drive: if (Next != Decision::Meera) return false; break;
        default: return false; // Recording and letter are delivered at the end of chapter six.
        }
        if (Has(P)) return false;
        Mask |= Bit(P);
        return true;
    }

    // A timed-out decision has no authored fallback yet. Leave it pending.
    bool Choose(Answer A)
    {
        using enum Answer;
        switch (Next)
        {
        case Decision::Gate:
            if (A == Report) { Watched = true; --Grip; }
            else if (A == Observe) KnowsSeats = true;
            else if (A == Confront) LostSpare = true;
            else return false;
            break;
        case Decision::Coffee:
            if (A == Ask) ++Trust;
            else if (A == Smile) Napkin = true;
            else if (A == Demand) { --Trust; Watched = true; }
            else return false;
            break;
        case Decision::Hairclip:
            if (A == AnswerAnvi) --Grip;
            else if (A == BreatheSuccess) ++Grip;
            else if (A != BreatheFailure) return false;
            break;
        case Decision::Chain:
            if (A == Draw) { ++PassengerDeaths; --Grip; }
            else if (A == DistractSuccess) TrolleyKey = true;
            else if (A == DistractFailure) RibInjury = true;
            else if (A != StayDown) return false;
            break;
        case Decision::Chotu:
            if (A == Talk) ChotuHelps = true;
            else if (A == Subdue) Radio = true;
            else if (A == Threaten) --Trust;
            else return false;
            break;
        case Decision::Signature:
            if (A == Deny) Trust += 2;
            else if (A == Blame) { Trust -= 2; --Grip; }
            else if (A == Investigate) ++Trust;
            else return false;
            break;
        case Decision::Meera:
            if (A == Stay) { ++PassengerDeaths; --Grip; }
            else if (A == Accept) { Grip += 2; HallucinationsSuppressed = true; }
            else return false;
            break;
        case Decision::Landing:
            if (A != AssistMirza && A != SendNaina) return false;
            break;
        case Decision::Sara:
            if (A == Shield) Trust += 2;
            else if (A == Fire) SaraAlive = Trust >= 2;
            else if (A == RetrieveDrive) { SaraAlive = false; Trust = 0; }
            else return false;
            Mask |= Bit(Proof::Recording);
            if (SaraAlive && Trust >= 3) Mask |= Bit(Proof::Letter);
            break;
        case Decision::Thapa:
            if (A != ShowPage && A != Fight) return false;
            ThapaHelps = A == ShowPage && Has(Proof::Drive);
            HallucinationsSuppressed = false;
            break;
        case Decision::Sen:
            Result = Resolve(A, Count(), SaraAlive, Trust, Grip);
            if (Result == Ending::Pending) return false;
            break;
        default: return false;
        }
        if (Grip > 5) Grip = 5;
        History[static_cast<int>(Next)] = A;
        Next = static_cast<Decision>(static_cast<int>(Next) + 1);
        return true;
    }
private:
    static unsigned Bit(Proof P) { return 1u << static_cast<unsigned>(P); }
    unsigned Mask = 0;
};
}
