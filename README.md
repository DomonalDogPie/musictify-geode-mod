# Musictify (Geode Mod)

A Geometry Dash Geode mod that adds an in-game music player, a draggable floating button, and an offline level-layout builder.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DominalDogPie  
**Current source version:** `v2.0.5`

## Features

- Circular **♪** button on the Geometry Dash main menu.
- Floating music-player access on supported game and editor layers.
- Import and play local audio files, manage a playlist, and switch tracks.
- **Offline AI Builder:** choose a theme such as space, nature, lava, or neon to generate a small block layout pattern.
- **Editor placement:** open the AI Builder from the editor's **AI Builder** button, then tap **Place Layout** to add the generated basic blocks to the level.

## AI Builder status

The current builder is a small offline, rule-based prototype. It does not connect to an online AI service or use an API key. It creates fixed theme-based patterns, not responses from a real language model. Removing the placement ceiling does not make the patterns themselves unlimited: the current patterns are still small.

In editor mode, the Place Layout action:
- Adds a small pattern made from standard block objects.
- Has no fixed 40-object placement ceiling; every object in the generated plan is attempted.
- Checks for nearby existing objects and shifts the pattern right to find a clearer patch.
- Uses the editor's object creation path with undo tracking, then refreshes editor options.

The generated blocks are basic and uncolored. Review the placement and use the editor's Undo command if you do not want the result. This feature still needs compilation and real-device testing before it can be called verified.

The planned assistants are:
- **Rotedlodpo AI:** intended for general decoration and layout-building help.
- **Nyjels AI:** intended to be restricted to the project owner's verified account.

Neither online AI access nor secure owner verification is implemented yet. A future online service must verify authorization on a trusted server; a username check performed only inside the mod would not be secure. Never put a private API key in the mod source or a distributed `.geode` file.

## Build

This is a Geode source project. Building requires a compatible Geode SDK and the matching Geometry Dash platform toolchain.

The GitHub Actions workflow is configured for Android32 and Android64 and watches `main`, `master`, and `development/ai-v3.0.0`. It can also be started manually from the repository's **Actions** tab using **Build Geode Mod**.

When a workflow run succeeds, download the generated `Musictify-geode` artifact from that run. A source-code update is not the same thing as a compiled or device-tested release.

## Current limitations

- The offline builder uses predefined patterns, not genuine AI.
- Generated layouts use standard uncolored blocks; decoration, colors, and polish remain manual.
- No real AI provider is connected.
- Nyjels AI owner-only authorization is not implemented.
- Builds and runtime behavior still need to be verified on real devices before claiming platform support.

## Project structure

- `mod.json` – mod metadata and supported game-version declarations
- `CMakeLists.txt` – CMake and Geode SDK build configuration
- `.github/workflows/build.yml` – Android CI build workflow
- `src/` – C++ source code
- `about.md` / `changelog.md` – Geode mod information and release notes
