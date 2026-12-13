# Changelog

## v2.0.5
- Removed the fixed 40-object ceiling from editor layout placement.
- The editor placement routine now attempts every object present in a generated plan.
- Current offline theme patterns remain small and use basic uncolored blocks; this does not yet implement Nyjels AI or unlimited detailed decoration generation.

## v2.0.4
- Added theme-based grid patterns for the offline AI Builder.
- Added an AI Builder button directly to the Geometry Dash level editor.
- Added a Place Layout action that creates standard block objects in the editor.
- Added a nearby-object spacing check and a small object-count limit.
- Uses the editor object-creation path with undo tracking and refreshes editor options.
- Clarified that this is a rule-based prototype, not real online AI.

## v2.0.3
- Added an in-game offline AI Builder preview popup.
- Added theme-based decoration and layout suggestions for space, nature, lava, and neon styles.
- Added an AI entry point in the music-player popup.
- Clarified that online AI, automatic editor object placement, and owner-only verification are not implemented yet.

## v1.1.1
- Updated target versions for Android Geometry Dash 2.2091 (Geode 4.10.0).
- Added GitHub Actions workflow to build Android `.geode` packages.

## v1.1.0
- Added a floating draggable **♪** button that appears in the main menu, during gameplay/practice mode, and in the editor (Create mode).
- Floating button remembers its position between sessions.
- Music playback now continues in practice mode and editor/build mode (GD music is paused while Musictify is playing).
- Added pause-menu access to the floating button.

## v1.0.0
- Initial release: main-menu music player button, playlist import, play/stop, next/prev, track info, and guidelines popup.
