# Disguises
**Status** · Phase 3.5 prototype

Can the player tell who still recognises Arjun and why? Start in charcoal with no apron. Compare a crouched change behind a seat with a standing change in view. Test the public aisle, a closed middle crossing, an escorted trip and a retry. Use scripted witnesses in the [test aisle](../missions/AAJ-406.md). Keep the [decision rules](../story/FLOWCHART.md) untouched.

## Play the route

1. From spawn follow the aisle to the brown bag on the left at 4C, before the baggage cart. Face it from the aisle. The gold marker opposite stands in for Joseph. These positions are temporary. The canvas evidence bag at row eight is unchanged.
2. Crouch with C or controller B. Use E or controller X on the brown bag. The charcoal shirt gives way to a cream tee. Check the status under the kit and swap shoulders with V or RB. Traveller 4D loses the clothing cue. Tara and Leela know your face.
3. Stand and use the same bag. The traveller sees the change. Switching again in private cannot undo that observation. Restart the game for a fresh witness. Either shirt leaves the normal aisle open.
4. Vault the cart with Space or controller A. Walk past row eight. Turn right at the blue bottles, beside the crew call panel. Try the orange rail before accepting the task. The public aisle and locker remain usable.
5. Face the bottles from the aisle and accept Leela's water task. The teal apron with a gold collar marks the role. The rail disappears. Walk along the blue line until the HUD confirms delivery. Walk back into the aisle. The rail closes behind you. Continuing through to the right aisle also ends permission. Use a public crossover to return. Walking away without delivering ends permission too.
6. Keep the apron and return to the gold marker opposite the brown bag. Joseph waits. Return the apron at the bottles and try Joseph again. His private approach becomes available. This tests eligibility only. It starts no conversation and commits no decision.
7. Accept again, save with F5 and restore with F9. Check that the shirt and witness memory persist, the rail closes and the apron is gone. The kit still has exactly four slots.

## Test boundaries

The test uses fixed stations for named characters, a scripted traveller and a group represented by a marked route. Crouching at the bag simulates concealment. The apparel is colour blocking on the temporary rig. Full perception, moving companions, authored dialogue and final clothing belong to later gates.

Run the [pipeline](../PIPELINE.md) and inspect Disguise.log. The [test](../../Source/PseudoHijack/Private/Tests/PHDisguiseTest.cpp) positions the pawn at stations, injects keyboard and gamepad presses and sweeps the capsule through the crossing. The movement suite separately tests walking. See the [retry decision](../adr/012-disguise.md).
