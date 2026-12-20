# 012 | Recognition and the volunteer crossing

Implemented for Gate 3.5, pending review.

The [disguise exercise](../features/disguises.md) separates the current shirt, a scripted observer's memory, borrowed apron and water assignment. Tara and Leela already know Arjun. The traveller starts with a description and remembers a visible change until the pawn is replaced.

Only an active assignment opens the temporary middle crossing. Entering the far side advances the task to delivered. Returning to the aisle or leaving the approach ends it. Keep the apron until it is returned, even after losing permission. The rail closes only clear of the player. No staff or cockpit permissions exist here.

On a successful [aisle retry](011-kit.md), keep the live shirt and witness memory, cancel the task and automatically return the apron. This prevents replaying a permission at another anchor or erasing a witnessed change. An unsuccessful retry changes nothing. No new saved fields or changes to version 1. Revisit persistent wardrobe and witness state when implementing chapter saves.
