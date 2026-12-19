# Pseudo Hijack | Version control

The private [GitHub repository](https://github.com/madhav1620/PseudoHijack) is the origin for this Windows project. Confirmed private and empty before the initial push. Keep the local checkout in D:\GAYME. Never commit credentials, generated editor output or local Codex configuration.

## Working agreement

Keep main buildable. Use short branches such as feature/aisle-camera and fix/tara-eyeline for implementation. Start from current main, make one coherent change and review the diff and relevant test results before merging. Keep phase approvals in [STATE.md](STATE.md). This is a workflow convention. No server-side branch protection was configured.

Coordinate before editing a shared map or binary asset. One editor at a time per package. Close Unreal before switching branches. If a binary conflicts, retain both versions separately and reconcile the intended edits in Unreal. Avoid force pushes to main.

## Asset handling

Git LFS tracks .uasset and .umap files at all depths. Keep source, configuration and design notes in ordinary Git. The concept images and audio already in history remain ordinary Git objects. Check asset redistribution rights and storage use before adding source packs. Private visibility does not establish redistribution rights.

On a fresh machine install Git LFS before cloning. From the checkout run the following checks.

```powershell
git lfs install --local
git lfs pull
git lfs fsck
git status --short --branch
```

Do not open a project with unresolved LFS pointers in Unreal. Root build outputs, local caches and editor settings are excluded. Keep plugin descriptors, source and required precompiled plugin files under explicit review.

## Phase 2.2 verification

Git LFS 3.7.1 and its local hooks were installed. Synthetic binary payloads under both Unreal extensions produced LFS pointers with matching SHA-256 identifiers and restored byte-for-byte. The probes were never staged. Eight generated or local paths were ignored and six project paths remained eligible. The project loads the engine's Entry map, so it contains no native project assets yet. Verify a real LFS upload and clean download with the first saved project package.
