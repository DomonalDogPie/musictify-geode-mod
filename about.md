# Musictify

Musictify adds a small music player to the Geometry Dash main menu.

## Features
- Circular **♪** button on the main menu to open the player
- Import audio files from your device (via the system file picker)
- Play / Stop toggle (button turns green and shows **Play** when stopped)
- Up / Down buttons to switch between imported tracks
- Playlist list (up to 100 tracks) with numbered entries
- **?** button next to each track to view file information
- **!** button for rules/guidelines
- Playlist is saved between sessions

## Notes
- Imported files are referenced by path. If a file is moved or deleted, the mod will show an error when trying to play it.
- Audio playback uses GD/FMOD. Supported formats depend on your platform/FMOD build (commonly .mp3, .ogg, .wav).
