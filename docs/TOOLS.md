# Pseudo Hijack | Codex setup
19 December 2026 · Local Windows installation. Skills are available to the user account. MCP settings apply to the trusted D:\GAYME workspace only. Restart Codex if discovery does not refresh on the next turn.

## Installed skills
- [Game development skills](https://github.com/gamedev-skills/awesome-gamedev-agent-skills/tree/47ad654288b1dfa9056d8109af64e0e337e9e4d9) — router, game-docs, unreal-cpp-gameplay, unreal-packaging, prototype-fast, unreal-enhanced-input, input-systems, camera-systems, unreal-blueprints, physics-tuning, level-design, create-game-assets, game-feel, game-ai, ai-behavior-trees-utility-ai, unreal-behavior-trees, dialogue-systems, save-systems, rpg, performance-optimization, shader-programming, audio-design, game-ui-ux, unreal-niagara, steam-publish.
- [ECC](https://github.com/affaan-m/everything-claude-code/tree/5c9d7b2f71b99dfc99c86f7a1cca25ac32156ff9) — accessibility, architecture-decision-records, blender-motion-state-inspection, blueprint, content-engine, cpp-coding-standards, cpp-testing, deployment-patterns, fal-ai-media, git-workflow, growth-log, i18n-sync, intent-driven-development, marketing-campaign, product-lens, seo, verification-loop, video-editing.
- [OpenAI skills](https://github.com/openai/skills/tree/main/skills/.curated/figma) — figma. Imagegen already present.

44 SKILL.md headers parsed. Staged files matched installed hashes. Skill presence does not verify every external service used by examples.

## Tools
Local .codex/config.toml is excluded from Git. Packages, isolated Python environments and local data live in ~/.codex/pseudo-hijack-tools. Keep this folder when moving the project or update paths. Use codex mcp list from the project to verify registration.

| MCP server | Check |
| --- | --- |
| memory | 9 tools, approved decisions written and read back |
| sequential-thinking | 1 tool listed |
| filesystem | 18 tools listed, root D:\GAYME |
| git | 15 tools listed, separate Python environment for MCP 2 |
| sqlite | 6 tools listed, dedicated project database |
| context7 | 2 tools listed, online Unreal documentation coverage untested |
| blender | 13 tools listed, add-on protocol 22 matches, live scene untested |

Node dependency lockfile is in the tools folder. Use python/Scripts/python.exe there for Pillow and the game-docs checker. OSV Scanner 2.8.0 and Snyk CLI 1.1310.0 are installed there as checksum-verified standalone tools. No dependency scan or Snyk sign-in performed. GitHub CLI already signed in. Git LFS, FFmpeg, Node and uv were present.

## Remaining setup
- Connect GitHub and Figma in Codex and authorize only the needed resources. Run snyk.exe auth from the tools folder before a Snyk scan.
- For Blender, open the 3D Viewport sidebar with N, locate the Blender MCP panel and use its connection control. Verify with a read-only scene check before editing.
- Unreal Editor, its bridge, the C++ build toolchain and MetaHuman support remain unverified or absent. Follow the approved phase order. At foundation setup use Epic Games Launcher → Unreal Engine → Library → + → 5.8.x → Options to review space before installing. Choose a compatible bridge after the editor version is confirmed.
- Voice artists are planned. No AI voice, music, video generation service or paid API account was provisioned. The fal-ai-media skill alone grants no API access.
