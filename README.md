# Musictify (Geode Mod)

A Geometry Dash Geode mod that adds a customizable music player with a floating button.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DominalDogPie  
**Version:** 2.2.0

## Platform builds

The CI workflow builds these Geode targets:
- Windows x86-64 (`Win64`)
- macOS (`MacOS`; universal arm64/x86_64 build configuration)
- iOS arm64 (`iOS`)
- Android 32-bit ARM (`Android32`)
- Android 64-bit ARM64 (`Android64`)

**Linux note:** The Geode build action and SDK targets used by this project do not provide a native Linux Geometry Dash target. Linux users may be able to run the Windows build through a compatible Proton/Wine setup, but this is not a native Linux build and is not officially verified by this project.

## What it does

- Adds a circular **♪** floating music button.
- Opens a music player popup with play/pause, previous/next, playlist search, and track information.
- Imports local audio files through the platform's Geode file picker.
- Supports Spotify-like and Apple Music-like themes.
- Allows a custom floating-button image.
- Saves the playlist and floating-button position between sessions.
- Shows the floating button in menus, editor, and pause overlay; hides it during active gameplay.

## Build

This is a Geode mod source project. Install the Geode SDK and the platform binaries for the target you want to build. See the [Geode SDK documentation](https://docs.geode-sdk.org/getting-started/).

The GitHub Actions workflow builds all listed targets and combines the resulting packages into one downloadable workflow artifact when every build succeeds.

For a local build, configure `GEODE_SDK` to your Geode SDK path:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

The resulting `.geode` package is written under the build directory.

## Compatibility notes

- The mod targets Geometry Dash 2.2091 and the Geode version declared in `mod.json`.
- Audio format support depends on the platform's FMOD runtime.
- Playlist entries currently store local file paths. Moving or deleting an imported file can make that entry unavailable.
- The custom icon feature stores a local image path; availability can depend on whether that path remains accessible on the device.
- Each platform build must pass CI before it can be considered verified. A successful compile does not replace testing in Geometry Dash on that platform.
