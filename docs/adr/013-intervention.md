# 013 | Rehearsing the supported intervention

Implemented for Gate 3.6, awaiting review.

The [drill](../features/melee.md) uses the existing proximity, camera and visibility checks. Two anchors belong to one pawn-local sequence. Leela can signal readiness, Faiz can be restrained only after her signal, and Leela alone confirms the handoff. A fresh interaction at Leela can replay the exercise after confirmation. State guards and target availability reject repeated or out-of-order input.

Leaving the rehearsal area before intervening clears the signal. After intervention starts the short staged motion resolves without further input. A successful checkpoint restore resets all rehearsal poses and permissions. No extra data enters the inventory snapshot. The actor components belong to the generated cabin and the rehearsal holds weak references.

This is a teaching fixture for the supported R4 route. In the campaign the story record must resolve Leela's availability and the consequences of F according to the [decision map](../story/FLOWCHART.md). Never substitute a rehearsal warning or a reflex check for that decision. Keep the [scope exclusions](../CUTLIST.md).
