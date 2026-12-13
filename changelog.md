# Changelog

## Unreleased
- Add an AI Automatic Effects setting so creators can disable generated alpha triggers while keeping AI decoration placement enabled.
- Add automatic AI placement of native alpha fade triggers targeting a newly reserved, level-unique decoration group; validate fade duration and opacity, and keep legacy clients block-only.
- Add automatic AI placement of native alpha fade triggers targeting the generated decoration group, with bounded duration and opacity settings.
- Extend the Worker layout schema with validated block and alpha-trigger objects while keeping legacy clients block-only.
- Add optional low-intensity ambient animated accents to the Musictify music workspace, controlled by the existing Animated AI Backgrounds setting.
- Fix escaped line breaks in AI editor-placement reports and reject oversized layout prompts before sending them.
- Preserve the newest AI conversation messages when trimming history to the Worker’s 12,000-character context budget.
- Expand the offline layout generator with underwater, castle, mechanical, and haunted themes.
- Trim whitespace from AI prompts and reject prompts over 4,000 characters before making a network request.
- Fix visible `\\n` text in offline preview suggestions and AI settings messages.

## v2.0.8
- Keep the blue music shortcut on the main menu only; leave the purple AI shortcut in the level editor.
- Add distinct conversational personalities for Rotedlodpo and Nyjels.
- Add per-session AI conversation context, bounded to 12 recent messages.
- Improve AI response status and chat transcript presentation.
- Document owner-token limitations and deployment/testing requirements.


## v2.0.6
- Added an optional asynchronous HTTPS chat connection for Rotedlodpo AI.
- Added a Geode setting for the AI backend URL; blank keeps the offline preview active.
- Added a Cloudflare Worker backend that proxies Gemini using a server-side secret.
- Added request validation and fail-closed handling for Nyjels until secure owner verification exists.
- Online AI currently returns chat text only; it does not yet generate or place editor objects.
- Build and device testing are still required.

## v2.0.5
- Removed the fixed 40-object ceiling from editor layout placement.
- The editor placement routine now attempts every object present in a generated plan.
- Current offline theme patterns remain small and use basic uncolored blocks; this does not yet implement Nyjels AI or unlimited detailed decoration generation.

## v2.0.4
- Added theme-based grid patterns for the offline AI Builder.
- Added an AI Builder button directly to the Geometry Dash level editor.
- Added a Place Layout action that creates standard block objects in the editor.
- Added a nearby-object spacing check.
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
