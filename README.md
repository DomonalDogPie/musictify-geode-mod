# Musictify (v2.3.3)

Musictify is a customizable music-player mod for **Geometry Dash**, built for the **Geode** mod loader. It lets you import local audio files, organize a playlist, and control playback from an in-game popup and floating music button.

## Mod information

- **Mod name:** Musictify (v2.3.3)
- **Mod ID:** `dominaldogpie.musictify`
- **Developer:** DominalDogPie
- **Current version:** `v2.3.3`
- **Geometry Dash target:** 2.2091
- **Geode SDK target:** 6.0.0

## Features

### Music player and playlist
- Import local audio files using the platform's Geode file picker.
- Play and stop tracks, and move through the playlist.
- View track information in the player.
- Keep a saved playlist between game sessions.
- Store the date/time when a track is imported.
- Display tracks newest-first: **#1 is the newest** and **#100 is the oldest**.
- Keep a maximum of **100 tracks** in the playlist; when an oversized saved playlist is loaded, the newest 100 are retained.

**Note about older playlists:** Tracks imported before timestamp support do not have their original import dates available. Musictify assigns migration timestamps when it first loads those older entries, so those displayed dates are not guaranteed to be the tracks' actual original import dates.

### Player appearance and floating button
- Choose between Spotify-like dark and Apple Music-like light themes.
- Use the musical-note floating button or select a custom image.
- Custom button images support PNG, JPG, JPEG, and WEBP.
- Drag the floating button to reposition it; its position is saved between sessions.
- The floating player is added to the main menu, pause overlay, and level editor, and is not shown during active gameplay.
- Automatically start the saved playlist track when entering the main menu (enabled by default).

### Player controls
The simplified player toolbar contains Stop, Play, Up, Down, Files, Track Info, and Settings controls. The popup's close button remains in the title bar.

## Platform builds

The CI workflow is configured for these Geode targets:

- **Windows x86-64** (`Win64`)
- **macOS** (`MacOS`; arm64 and x86-64 build configuration)
- **iOS arm64** (`iOS`)
- **Android 32-bit ARM** (`Android32`)
- **Android 64-bit ARM** (`Android64`)

### Linux compatibility

This project does not currently provide a native Linux Geometry Dash build. Linux users may be able to run the Windows build through a compatible Proton/Wine setup, but this is not a native Linux target and is not officially verified by this project.

## Building from source

This is a Geode mod source project. Install the Geode SDK and the platform toolchain/binaries required for your target. See the [Geode SDK getting-started documentation](https://docs.geode-sdk.org/getting-started/).

Set the `GEODE_SDK` environment variable to the location of your Geode SDK, then run:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

The resulting `.geode` package is written under the build directory. GitHub Actions is configured to build the listed targets and combine successful platform packages into a workflow artifact. A package is available to test only after the corresponding workflow completes successfully and publishes its artifact.

## Compatibility and file notes

- The mod metadata targets Geometry Dash 2.2091 and Geode 6.0.0.
- Supported audio formats depend on the FMOD runtime available on the target platform.
- Playlist entries refer to local audio-file paths. Moving or deleting an imported file can make its playlist entry unavailable.
- Custom button images are also referenced by a local file path; moving or deleting the image can make it unavailable.
- A successful CI build confirms compilation for that target, but in-game testing on the target device is still needed to verify runtime behavior.

## Changelog

See [changelog.md](changelog.md) for the version-by-version history.
