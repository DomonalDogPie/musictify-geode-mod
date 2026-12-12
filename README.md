# Musictify (v3.4.2)

Musictify is a customizable music-player mod for **Geometry Dash**, built for the **Geode** mod loader. It lets you import local audio files, organize a playlist, and control playback from an in-game popup and floating music button.

## Mod information

- **Mod name:** Musictify (v3.4.2)
- **Mod ID:** `dominaldogpie.musictify`
- **Developer:** DominalDogPie
- **Current version:** `v3.4.2`
- **Geometry Dash target:** 2.2091
- **Geode SDK target:** 6.0.0

## Main menu and player

- Top-left **X** closes the player.
- Top-right **Files** imports local audio files; **Search** opens the music search/import panel.
- The playlist displays numbered tracks **1–100**, newest first (1 is newest; 100 is oldest), with text constrained to its row and action-button columns. Up selects the previous track; Down selects the next track.
- Each track has a **?** button for its file information.
- The transport row contains **Play/Stop**, **Up**, and **Down**. Play is green; while audio is playing it changes to a red Stop button.
- **Settings** opens player appearance and floating-icon settings; Audio FX remains available inside Settings.
- **!** opens the player rules and information panel.
- Track rows retain import timestamps and the existing track details/removal actions.

## Music library

- Import local audio files using the platform's Geode file picker.
- Play and stop tracks, and move through the playlist.
- Keep a saved playlist between game sessions.
- Store the date/time when a track is imported.
- Keep a maximum of **100 tracks**; when an oversized saved playlist is loaded, the newest 100 are retained.

Older playlist entries without timestamp metadata receive migration timestamps when first loaded; these dates are not guaranteed to be the original import dates.

## Player appearance and floating button

- Choose between Spotify-like dark/green, YouTube Music-like dark/red, and Apple Music-like light/rose themes, each with an inset animated gradient background.
- Use the musical-note floating button or select a custom image (PNG, JPG, JPEG, WEBP).
- Drag the floating button to reposition it; its position is saved between sessions.
- The floating player is added to the main menu, pause overlay, and level editor, and is not shown during active gameplay.
- Automatically start the saved playlist track when entering the main menu (enabled by default).

## Audio controls

- Playback speed from 0.0x to 2.0x.
- Volume adjustment and audio effects controls.
- Search by song name in the browser, or import a direct authorized audio-file URL. Video/streaming-page URLs cannot be converted by Musictify.

## Platform builds

Configured Geode targets: Windows x86-64, macOS, iOS arm64, Android 32-bit ARM, and Android 64-bit ARM. Native Linux is not currently configured.

## Building from source

Install the Geode SDK and the platform toolchain for your target. Set `GEODE_SDK` to the SDK location, then run:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

A downloadable `.geode` package is available only after GitHub Actions completes successfully and publishes its build artifact. A successful CI build confirms compilation, not in-game testing on every device.

See [changelog.md](changelog.md) for version history.
