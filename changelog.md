# Changelog

## v2.2.4
- Spotify, Apple Music and YouTube Music presets now each change the player backdrop colour as well as the accent and panel styling.
- Custom image backgrounds remain supported and can be cleared to restore the selected preset backdrop.


## v2.2.3
- Added a Reset background option to clear a selected custom image and return to the theme background.


## v2.2.2
- Reorganized the player search and action rows to prevent overlapping buttons on narrow mobile screens.
- Repositioned playback controls with consistent spacing inside the now-playing panel.
- Added stable IDs to primary buttons and enlarged playlist info/remove controls for easier tapping.


## v2.2.1
- Fixed the Android build error caused by calling `setOpacity` on a base `CCNode`.
- Replaced the playlist scroll view with Alpha's UI Pack `AdvancedScrollLayer` for inertial scrolling and improved touch handling.
- Added namespaced node IDs to the main player and playlist elements.
- Updated the minimum Geode version to 6.1.0 and declared Alpha's UI Pack as a required dependency.


## v2.2.0
- Added an animated Musictify loading screen with a branded title, equalizer bars and progress animation.
- Added smooth entrance animations for the player header, buttons and playlist rows.
- Kept animations lightweight and suitable for mobile screens.


## v2.1.0
- Added Spotify-style, YouTube Music-style and Apple Music-style theme presets.
- Added custom accent-colour presets and a custom image-background picker.
- Added a theme settings popup with browser theme search and an automatic-play toggle (off by default).
- Added a Settings entry to the player.
- Removed floating player controls from gameplay, pause and editor screens.
- Stop custom playback when entering gameplay or the editor/test environment.
- Updated mod metadata and Android/Geode target documentation.

## v2.0.1
- Improved mobile UI scaling and layout fit.
- Fixed Geode 6 / Geometry Dash 2.2091 compile compatibility issues.

## v1.1.1
- Updated target versions for Android Geometry Dash 2.2091.
- Added GitHub Actions workflow to build Android packages.

## v1.1.0
- Added a floating draggable music button and saved its position between sessions.

## v1.0.0
- Initial release: main-menu music player, playlist import, playback controls, track info and guidelines popup.
