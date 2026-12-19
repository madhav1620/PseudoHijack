# Aisle movement | Gate 3.1

Open `Saved/Development/Windows/PseudoHijack.exe` after [building](../PIPELINE.md). Alternatively, start Play In Editor. The empty editor viewport fills with the cabin when play begins.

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
