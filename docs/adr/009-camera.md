# 009 | Shoulder orbit and row-eight cutaway

Use a spring arm with a 15 cm camera probe, 218 cm reach and 54 cm lateral offset. Swap sides with exponential interpolation. Each update takes the full inward collision correction and damps the outward return along the current swept segment. A camera-only response on decorative instances protects the view without adding walk blockers.

Use a hard cut to a fixed seat-height camera. Interpolating between the shoulder and row eight would pass through the cart and passengers. The player retains possession. Stop movement and block gameplay actions during the cutaway. Preserve the existing shoulder and control rotation. Reject switches mid-vault.

The prototype's seat and framing are provisional. Blueprint scripts can call `SetTaraView(bool)` on the marshal and check the return value. No branching state changes. Replace the fixed marker with an authored eyeline when Tara is staged.
