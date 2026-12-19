# 008 | Movement test aisle

Use the existing Entry map, spawn instanced cabin geometry at play time and attach a temporary articulated stand-in to the character capsule. This keeps the first [control test](../features/movement.md) reproducible without an asset download. Remove the temporary spawn and fixed prop positions when introducing authored levels.

Enhanced Input maps both devices at possession. CharacterMovement owns standing, running and crouching. Cover constrains movement to the cart. A swept, timed vault checks landing clearance before leaving the ground. Resolve the standing capsule before flying to avoid expanding inside the cart. The call panel toggles a local test flag. It never writes a narrative choice.

Use one sampled walk cycle with speed and pose adjustments until the animation phase. The follow camera is temporary. Test obstruction handling and cinematic transitions separately in 3.2.
