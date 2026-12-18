# 001 · One story record per playthrough

Status — Proposed for Gate 1.5

**Context.** A retry after helping Leela must preserve her availability. Replaying a chapter intentionally lets the player choose again.

**Decision.** Keep an ordered record of choices and evidence sources. Store timeouts and route selections for recaps. Derive support, survival and ending from the decision map. A checkpoint restores transient positions and props consistent with the latest commitment. A chapter fork inherits only the history before its entry.

**Alternative.** Storing decisions separately in each scene risks showing Leela available after the photo route or restoring a crushed phone.

**Consequence.** Commit each ID once. Repeated animation callbacks must be harmless. Test restoring after B, after D and between F and G. Engine classes and storage format remain open for 1.8.
