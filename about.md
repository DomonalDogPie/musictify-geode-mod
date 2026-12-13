# Musictify

Musictify is an in-game music player for Geometry Dash (Geode), with a draggable floating button and an offline level-layout builder.

**Made with help from DominalDogPie.**

## Features
- Floating draggable **♪** button on supported game and editor layers
- Dark music-player interface
- Import local audio files from your device
- Playlist and playback controls
- Offline theme-based AI Builder preview
- Editor AI Builder button with a **Place Layout** action for basic block patterns

## AI Builder
The current builder is offline and rule-based. It creates predefined patterns for cosmic, nature, lava, neon, and custom themes. In the editor, it places standard block objects and checks for nearby objects first. Use the editor's Undo command to remove the generated pattern.

The builder does not connect to an AI provider and does not yet create detailed decorations, colors, or custom object combinations.

Rotedlodpo AI is planned as the general building assistant. Nyjels AI is planned as an owner-only assistant, but secure server-side verification is not implemented yet.

## v2.0.4
- Added theme-based block patterns.
- Added a level-editor AI Builder button.
- Added basic block placement with editor undo tracking.

## v2.0.3
- Added the offline AI Builder preview popup.
- Added theme suggestions for cosmic, nature, lava, neon, and custom designs.
- Added an AI button in the music-player popup.

## Notes
- Only import music you have the rights to use.
- Supported audio formats depend on the platform and FMOD (commonly MP3, OGG, and WAV).
- Builds and device compatibility must be tested before release.
