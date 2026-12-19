# Pseudo Hijack | Unreal content conventions

Phase 2.3 • [Game design](GDD.md) · [Version control](VERSION_CONTROL.md) · [Asset register](ASSETS.md)

## Where an asset belongs

The project's Content directory is /Game in Unreal. Use the most specific shared folder below. Put reusable world interactions in Blueprints, character Blueprints in Characters and widgets in UI. The examples are proposed package names. This gate creates folders only.

| Path | Purpose | Example |
| --- | --- | --- |
| /Game/AI | Perception, routines and decision assets | ST_CabinPassenger |
| /Game/Animations | Locomotion, interaction clips and animation graphs | ABP_Arjun |
| /Game/Audio/Music | Score stems | SW_RowEight_Pulse |
| /Game/Audio/SFX | Physical effects and ambience | SW_BagBell_01 |
| /Game/Audio/VO | Imported, approved vocal takes | SW_Tara_C01_010 |
| /Game/Blueprints | Shared interactions and gameplay actors | BP_EvidenceBag |
| /Game/Characters | Character actors, meshes and rigs | BP_Arjun |
| /Game/Cinematics | Level Sequences and camera staging | LS_C01_BorrowedPen |
| /Game/Environments | Cabin geometry, fixtures and props | SM_CabinSeat |
| /Game/Input | Enhanced Input actions and contexts | IA_Interact |
| /Game/Maps | Playable levels and isolated tests | L_AAJ406_Cabin |
| /Game/Materials | Shared surfaces, instances and textures | MI_Seat_Monsoon |
| /Game/Narrative | Imported dialogue, evidence data and string tables | DA_C01_ThreeAccounts |
| /Game/UI | Menus, captions, HUD and recaps | WBP_WitnessRecap |
| /Game/VFX | Niagara systems and emitters | NS_CabinDust |

## Naming rules

Use Prefix_Subject, followed by a descriptive variant or two-digit take when necessary. Use ASCII letters and digits within each segment, PascalCase for words, and underscores between segments. Keep established codes such as AAJ406, C01 and VO. Avoid spaces, case-only differences, dates and suffixes such as Final2. Git stores revisions.

| Asset type | Prefix and example |
| --- | --- |
| Actor Blueprint | BP_EvidenceBag |
| Animation Blueprint | ABP_Arjun |
| Behavior Tree | BT_CabinSearch |
| Blackboard | BB_CabinSearch |
| StateTree | ST_CabinPassenger |
| Input Action | IA_Interact |
| Input Mapping Context | IMC_OnFoot |
| Niagara System | NS_CabinDust |
| Niagara Emitter | NE_DustMote |
| Material | M_SeatFabric |
| Material Instance | MI_Seat_Monsoon |
| Texture | T_SeatFabric_N |
| Static Mesh | SM_CabinSeat |
| Skeletal Mesh | SK_Arjun |
| Animation Sequence | A_Arjun_CrouchWalk |
| Animation Montage | AM_Arjun_ReturnBag |
| Level | L_AAJ406_Cabin |
| Level Sequence | LS_C01_BorrowedPen |
| Widget Blueprint | WBP_WitnessRecap |
| Sound Wave | SW_Tara_C01_010 |
| Sound Cue | SC_BagBell |
| Data Asset | DA_C01_ThreeAccounts |
| Data Table | DT_WitnessLines |
| String Table | STR_DialogueEN |

Texture suffixes are BC for base colour, N for normals and ORM for packed occlusion, roughness and metallic channels. Use C01 through C04 for chapter-specific work. Shared cabin assets omit the chapter so all chapters can reference the same package. A prefix reserves a name and does not require implementing that feature.

## Worked example

For Tara's first line, keep the permanent line ID PH.C01.TARA.010 in the [dialogue catalogue](adr/004-dialogue.md). Reference the Sound Wave at /Game/Audio/VO/SW_Tara_C01_010 and a subtitle key in /Game/Narrative/STR_DialogueEN. Replacing a vocal take must preserve the line ID. The bag mesh belongs in Environments and the bell sound in Audio/SFX.

## Before submitting an asset

1. Check the source, licence and disclosure status in the asset register. Keep raw source files outside Content. Preserve vendor package paths when a licensed dependency requires them.
2. Create, move and rename Unreal assets in the Content Browser. Review references and redirectors before committing a move. Keep personal experiments in Developers and remove dependencies on them from shared assets.
3. Confirm that .uasset and .umap files are tracked by Git LFS. Review staged files before pushing. Never stage generated caches or tokens.
4. Empty directories are retained by .gitkeep files. Enable Show Empty Folders in the Content Browser if needed. The temporary startup map remains /Engine/Maps/Entry until an actual project level exists.
