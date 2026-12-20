# Twin-aisle cabin | Movement prototype

Open `Saved/Development/Windows/PseudoHijack.exe` after [building](../PIPELINE.md). Alternatively, start Play In Editor. The empty editor viewport fills with the cabin when play begins.

## Explore the larger cabin

You start in the left aisle. Walk about two metres to the first teal band. When the HUD says **CROSSOVER OPEN**, turn right and walk between the seat banks. Turn left in the second aisle to pass the cart without vaulting. After passing the service area, turn left at the next public band and cross back. Both ends of the cabin also have room to turn and switch aisles.

The blue line by the water bottles marks a separate, guarded shortcut. [Leela's task](disguises.md) opens it. Walk through to the right aisle to finish the escort or turn back after delivery. The apron still needs to be returned. If the rail closes behind you, use a public band to get back to Leela.

The generated shell is 34 m long and 11 m wide with a ceiling near 4 m. Three, four and three seats form the banks. Both aisles are about 2.3 m wide. These exaggerated dimensions give the third-person camera room. The prototype preserves the original left-aisle coordinates for the cart, spawn, inspections on the centre bank and call panel. Left-side props moved 36 cm towards the windows with their seats.

## Original cart route

Walk down the aisle and try running and crouching. Stop near the cart, enter cover and slide sideways. Vault over it. Approach the gold panel from the aisle and call the crew. Look for **Crew notified**. Press interact again to reset the call. Turn around and vault back. Use Esc in the editor or Alt+F4 in the package.

| Action | Keyboard and mouse | Xbox-style controller |
| --- | --- | --- |
| Move | WASD | Left stick |
| Look | Mouse | Right stick |
| Run | Hold Shift | Hold LB |
| Toggle crouch | C | B |
| Enter or leave cart cover | Q | LT |
| Vault cart | Space | A |
| Operate call panel | E | X |

Walk, run and crouch target 158, 360 and 86 cm/s. The vault takes 0.85 seconds. This is a movement exercise. The cart and panel are specific to this aisle. The crew response is a HUD confirmation. Passengers, AI, dialogue, saves, final animation and the mission are outside this test.

The automated route uses simulated player-controller input at 30 Hz. It checks forward speed, crouch, run, cover, vault, landing past the cart and panel state. Manual checks remain for physical devices, lateral movement, camera feel and higher frame rates.

After the input checks, the test positions the pawn at the first crossover and sweeps its capsule through the two public bands and along the right aisle. A final sweep into the centre bank checks that seats still block passage. These checks use the physical capsule without steering a controller through the turns.
