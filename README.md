# Musictify (Geode Mod)

A Geometry Dash Geode mod that adds an in-game music player and a draggable floating button.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DominalDogPie  
**Current source version:** `v2.0.3`

## Features

- Circular **♪** button on the Geometry Dash main menu.
- Floating music-player access on supported game and editor layers.
- Import and play local audio files, manage a playlist, and switch tracks.
- **Offline AI Builder preview:** enter a theme such as space, nature, lava, or neon to receive a style, color palette, layout idea, and decoration suggestions.

## AI Builder status

The current builder is a small offline, rule-based prototype. It does not connect to an online AI service, does not use an API key, and does not automatically create or place Geometry Dash objects. Its output is a set of suggestions for the player to use while building.

The planned assistants are:
- **Rotedlodpo AI:** intended for general decoration and layout-building help.
- **Nyjels AI:** intended to be restricted to the project owner's verified account.

Neither online AI access nor secure owner verification is implemented yet. A future online service must verify authorization on a trusted server; a username check performed only inside the mod would not be secure. Never put a private API key in the mod source or a distributed `.geode` file.

## Build

This is a Geode source project. Building requires a compatible Geode SDK and the matching Geometry Dash platform toolchain.

The repository includes a GitHub Actions workflow for Android32 and Android64 builds. Pushes to `main`, `master`, and `development/ai-v3.0.0` are configured to trigger it. You can also start it manually from the repository's **Actions** tab using **Build Geode Mod**.

When a workflow run succeeds, download the generated `Musictify-geode` artifact from that run. A source-code update is not the same thing as a compiled or device-tested release.

## Current limitations

- The offline AI Builder produces suggestions only; it does not place objects in the level editor.
- No real AI provider is connected.
- Nyjels AI owner-only authorization is not implemented.
- Builds and runtime behavior still need to be verified on real devices before claiming platform support.

## Project structure

- `mod.json` – mod metadata and supported game-version declarations
- `CMakeLists.txt` – CMake and Geode SDK build configuration
- `.github/workflows/build.yml` – Android CI build workflow
- `src/` – C++ source code
- `about.md` / `changelog.md` – Geode mod information and release notes
