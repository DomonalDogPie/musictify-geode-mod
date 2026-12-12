# Changelog

## v0.0.0
- Rebuilt the main menu header with centered Musictify branding and version.
- Added an Instructions strip below the main controls.
- Reworked playlist row columns to fix number alignment and prevent title/action overlap.
- Ordered controls as Up, Down, Play/Stop, Guidelines, Settings.
- Set the displayed mod identity to Musictify (v0.0.0).

## v3.4.2
- Corrected Up and Down button actions to match their labels.
- Tightened playlist title-width calculations so long track names stay inside their row and do not collide with info/remove controls.
- Retained the existing responsive menu, themes, animated backgrounds, 100-track library, and timestamp ordering.

## v3.4.1
- Fixed responsive main-menu typography and kept menu text and controls inset within the Musictify panel.
- Added consistent animated gradient backdrops to the player and supporting dialogs for all three theme choices.
- Reworked theme preview cards to stack neatly on narrow phone layouts.
- Corrected Up/Down navigation to follow the visible newest-first playlist order.
- Fixed playback state handling at 0.0x and restored Geometry Dash music when an audio file cannot be opened.
- Fixed stale paused audio after changing or removing the selected track, so Play resumes the selected library item.
- Kept settings, search, audio-effects, and download dialogs within the available screen area on narrow devices.
- Aligned package, CMake, and documentation version metadata; corrected the developer spelling to match the repository owner.

## v3.4.0
- Redesigned the main player layout with a top-left exit control and top-right Files/Search actions.
- Replaced Prev/Next labels with Up/Down navigation controls.
- Made the Play control switch to a red Stop control while music is playing.
- Added visible playlist numbering from 1 (newest) through 100 (oldest), retaining each track's ? information button.
- Kept Settings, the ! information panel, the 100-track limit, timestamps, and existing library actions; moved Audio FX into Settings to preserve access.


## v2.3.2
- Fixed the playlist layout build error caused by referencing an undeclared search-position variable; the playlist now positions itself relative to the toolbar.

## v2.3.1
- Added persistent import timestamps to playlist entries and display them in the playlist and Track Info.
- Reordered the playlist display newest-first, numbered 1 (newest) through 100 (oldest).
- Enforced the 100-track maximum when loading older or oversized saved playlists, retaining the newest 100 entries.
- Migrated older playlist entries without timestamps and saved the timestamp metadata.


## v2.3.0
- Simplified the main Musictify player toolbar into the requested order: Stop, Play, Up, Down, Files, information, and Settings; the popup close X remains in the title-bar corner.
- Removed the separate lower transport row to reduce clutter while retaining the playlist and now-playing information.


## v2.2.0
- Expanded GitHub Actions builds to Windows x86-64, macOS, iOS, and both Android architectures.
- Combined successful platform packages into one workflow artifact.
- Documented Linux as a non-native/Proton-Wine compatibility path because the configured Geode build targets do not include native Linux.


## v2.1.2
- Fixed two malformed escaped newline sequences in MusicPlayerPopup.cpp that stopped Android compilation.

## v2.1.1
- Increased the floating music icon size and touch target.
- Replaced the floating button glyph with a musical note.
- Added custom PNG, JPG, JPEG, and WEBP icon upload in player settings.
- Show the floating player in menus and pause overlay, but not during active gameplay.
- Automatically start the saved playlist track when entering the main menu (enabled by default).
- Enlarged playlist info/remove buttons and improved row spacing.
- Corrected escaped newline formatting in player source.


## v2.0.4
- Added a Settings button to the music player.
- Added Spotify-like and Apple Music-like player themes.
- Theme selection is saved across game restarts and refreshes the player immediately.


## v2.0.3
- Restyled the Rules & Guidelines popup to match the main Musictify player, with the warm brown panel, green accent, centered title, and wider responsive layout.


## v2.0.2
- Fixed playlist row positioning so track content stays within the playlist viewport.
- Corrected Rules & Guidelines line breaks and popup text layout.


## v2.1.1
- Fixed playlist rows and their action buttons being offset outside the playlist area.
- Fixed Rules & Guidelines text rendering outside its popup; the text is now laid out directly inside the popup.


## v2.1.0
- Made the right-side floating player button draggable and persistent.
- Refreshed the MusicPlayerPopup layout, playlist, track information, and playback controls.
- Improved the overall in-game music player experience while preserving existing functionality.

## v1.1.1
- Updated target versions for Android Geometry Dash 2.2091 (Geode 4.10.0).
- Added GitHub Actions workflow to build Android .geode packages.

## v1.1.0
- Added a floating draggable **♪** button that appears in the main menu, during gameplay/practice mode, and in the editor (Create mode).
- Floating button remembers its position between sessions.
- Music playback now continues in practice mode and editor/build mode (GD music is paused while Musictify is playing).
- Added pause-menu access to the floating button.

## v1.0.0
- Initial release: main-menu music player button, playlist import, play/stop, next/prev, track info, and guidelines popup.
