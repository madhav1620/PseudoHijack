# 010 | Reachable interaction targets

Use one Blueprint-spawnable `UPHInteractable` sphere on each accessible surface. Give each target a unique Id, kind, prompt, reach and optional repeat prompt and observation. Set bSingleUse for a one-time action or bAvailable to disable it. Bind OnInteracted to handle the action in the owning actor. Doors and switches toggle their state. The other kinds expose an activation event. Dedicated pickup, disguise, distraction and accident effects remain with their planned gameplay phases.

Search nearby dynamic objects within 170 cm of the marshal's upper body. Filter by reach, camera direction, screen bounds and visibility from both the marshal and camera. The shortest and most central candidates score highest. Place the anchor outside its own blocking geometry. The sphere itself ignores collision responses. Seat backs, headrests and armrests block visibility. Both the prompt and the button handler use the same selection function. Resolve again on input so the last rendered frame cannot authorize a blocked action.

The [test aisle](../features/interaction.md) keeps unique inspection IDs on the current pawn. These observations are temporary and never submit story decisions. Examining the bag does not establish that its bell rang.
