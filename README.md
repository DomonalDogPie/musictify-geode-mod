# Musictify (Geode Mod)

A Geometry Dash Geode mod that adds a music player with a floating button.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DominalDogPie  
**Version:** 2.1.0

## What it does
- Adds a circular **♪** button on the Geometry Dash main menu.
- Adds Spotify, YouTube Music, Apple Music, and custom colour themes.
- Supports a custom PNG/JPG background image.
- Includes theme search, custom theme creation, and optional automatic music playback in the main menu.
- Automatically blocks Musictify playback during gameplay and level testing.
- Opens a music player popup with:
  - **Play / Stop** toggle (when stopped it shows green **Play**; when playing it shows **Stop**)
  - **Up / Down** buttons to switch between imported tracks
  - **Files** button to import an audio file from your device (system file picker)
  - Playlist (1–100 tracks) with a **?** button per track to view file info
  - **!** button for rules/guidelines
  - Built-in **X** close button (top corner)
- Saves your playlist between sessions.

## Build (to get a .geode file)
This is a Geode mod source project. To build it you need the [Geode SDK](https://docs.geode-sdk.org/getting-started/) installed.

### Mobile (Android) note
I can only provide the **source code** from here (no Android/Geode build toolchain in this environment). To use it on mobile you need a compiled Android `.geode` built for **Geometry Dash 2.2091** / Geode 4.x.
Options:
- Build it with Geode's Android build setup (GitHub Actions is easiest).
- Ask someone with a Geode Android build setup to compile this zip for you.

```bash
# set GEODE_SDK to your Geode SDK path
export GEODE_SDK=/path/to/geode/sdk

cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

The built `.geode` package will be in the `build` folder (name depends on platform/toolchain). Install it by putting the `.geode` file into your Geometry Dash `geode/mods` folder, or use Geode's install button.

## Notes / limitations
- Playback uses the game's FMOD audio system. Supported formats depend on your platform (commonly MP3/OGG/WAV).
- The mod stores file paths to imported tracks. If a file is moved/deleted, playback will show "File not found".
- On mobile, the Files button uses the system file picker; you select the music file to import.
- The floating button is added to common layers (menu/gameplay UI/editor UI/pause). If a specific GD layer blocks touches, drag from the button's center.

## Project structure
- `mod.json` – mod metadata
- `CMakeLists.txt` – build config
- `src/` – C++ source
- `about.md` / `changelog.md` – Geode mod info
