# Rescue drill | Gate 3.6
**Status** · Prototype for review

Can the player tell when it is safe to intervene and who takes care of the passenger? This isolated rehearsal uses the supported R4 finish in the [mission](../missions/AAJ-406.md). It assumes Leela is free. It cannot set B or F or change the [outcome](../story/FLOWCHART.md).

## Play the drill

1. From spawn, walk to the first teal crossover. Turn right, cross the cabin and turn left along the [right aisle](movement.md). At the far end, look for three figures on a low platform. Leela wears teal, the passenger wears gold and Faiz wears red.
2. Stand close and face Faiz. Press E or controller X on **Check aisle**. An unsafe approach gives a warning and leaves everyone in place.
3. Face Leela and press **Signal Leela**. Her raised arm and the objective confirm the aisle is clear. Walk back several rows to cancel readiness or stay and continue. There is no countdown.
4. Face Faiz and press **Intervene** once. The passenger moves towards Leela. Faiz kneels with his hands restrained. Extra presses do nothing during this 2.4-second staged motion.
5. Turn back to Leela. Take as long as needed, then press **Confirm handoff**. Check the passenger-safe and Faiz-alive confirmation. Press **Replay drill** at Leela to start over.
6. Save with F5, begin another intervention and restore with F9. A successful retry clears the rehearsal and returns to the saved aisle anchor. Check that the kit and story remain intact.

## Scope and verification

These are articulated placeholders on a separate platform. Leela signals the all-clear in place of an animated crowd. Arjun uses the existing reach gesture. Character contact, facial performance, final audio and chapter outcomes are deferred. There is no free combat or timed survival input. See [the drill design](../adr/013-intervention.md).

The [packaged test](../../Source/PseudoHijack/Private/Tests/PHInterventionTest.cpp) places the pawn near each figure and injects keyboard and controller presses. Check the [pipeline](../PIPELINE.md), screenshots and the manual route above separately. Automated success does not establish physical controller feel.

## Temporary voice cues

| Speaker | Hinglish recording guide | English prototype subtitle |
| --- | --- | --- |
| Leela | Raasta khaali hai. Passenger ko main sambhaal loongi. | The aisle is clear. I'll take the passenger. |
| Arjun | Chhod do. Faiz, mere saath raho. | Let go. Stay with me, Faiz. |
| Leela | Passenger safe hai. Faiz zinda hai, uske haath bandh diye hain. | The passenger is safe. Faiz is alive and restrained. |
