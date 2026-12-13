# Musictify (Geode Mod)

A Geometry Dash Geode music player with a draggable main-menu button, local playlists, theme settings and optional automatic playback.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DomonalDogPie  
**Version:** v2.2.1  
**Targets:** Geometry Dash 2.2091 / Geode 6.1.0

## Features
- Main-menu floating music-player button; no player control is shown during gameplay, pause screens or level editing.
- Import local audio files and keep a saved playlist (up to 100 tracks).
- Search/filter the playlist, use Alpha's UI Pack advanced inertial scrolling, view file information and remove tracks.
- Assign namespaced Geode node IDs to Musictify UI elements for easier inspection and compatibility.
- Play, stop, previous and next controls.
- Spotify-style, YouTube Music-style and Apple Music-style colour presets.
- Custom accent-colour presets and a file picker for a custom image background.
- Search for community theme ideas in the browser.
- Optional automatic playback when opening Musictify from the main menu (off by default).
- Direct audio-file URL import; streaming services are not extracted or bypassed.
- Animated Musictify loading screen with an equalizer-style motion and progress bar.
- Smooth entrance animations for the player title, buttons and playlist rows.

## Dependencies
- Alpha's UI Pack `>=v1.5.0-beta.5` is required for the advanced playlist scroll layer.
- Musictify's own UI elements use namespaced node IDs. The separate Node IDs mod is not required because Musictify does not hook vanilla game layers.

## Android 64-bit build
The GitHub Actions workflow builds Android32 and Android64 variants and combines the resulting Geode packages. A successful workflow run publishes a Musictify-geode artifact.

For local builds, use the Geode SDK matching this repository's Geode 6.1.0 target and configure the Android64 toolchain. Do not use an older Geode SDK simply because an older README mentioned Geode 4.x.

## Notes
- Audio format support depends on the platform's FMOD build; common formats include MP3, OGG and WAV.
- Playlist entries store file paths. If a file is moved or deleted, it must be imported again.
- Only import audio you own or have permission to use.
- Theme background images are loaded from the selected device file path; if the original file is moved, select it again.
