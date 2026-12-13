# Musictify v4.0.0 — Redesign Plan

This branch is a clean redesign track based on `development/ai-v3.0.0`. The existing branch is preserved; this work does not overwrite `main` or the previous development branch.

## Product goals

- Make every screen readable and usable on small Android displays and desktop.
- Keep Geometry Dash-native controls and interaction patterns.
- Use a consistent dark interface, clear hierarchy, spacing, and a restrained green/cyan accent.
- Keep the floating music control available in supported layers, including the editor, without covering essential controls.
- Separate music playback, playlist management, AI chat, and editor-building workflows so each has a clear purpose.
- Make unavailable or unconfigured services visibly report their status instead of appearing to work.

## Planned screen structure

### Music home
- Header with Musictify identity and a compact connection/status indicator.
- Search field and clearly separated Import / Library actions.
- Scrollable playlist with readable track rows and selected-track state.
- Persistent now-playing section with previous, play/pause, and next controls.
- Empty, loading, unsupported-file, and error states.

### AI workspace
- Chat-style message history with distinct user and assistant messages.
- Composer pinned to the bottom and safe-area-aware layout.
- Provider/connection state shown clearly.
- Rotedlodpo AI: chat and decoration/layout generation only when the configured backend is reachable; offline fallback labeled as offline.
- Nyjels AI: remain unavailable until secure server-verifiable owner authentication exists. A client-supplied username is not authentication.

### Editor tools
- Draggable floating entry point with saved position and screen-edge clamping.
- Builder panel separated into prompt, preview, and apply steps.
- Preview before object placement; placement must use validated coordinates and safe object counts.
- Undo guidance and clear failure messages.

## Engineering sequence

1. Audit and stabilize lifecycle, popup ownership, async callbacks, file import, and audio cleanup.
2. Introduce shared UI helpers for panels, buttons, labels, spacing, and responsive sizing.
3. Rebuild the music player layout and verify each control.
4. Rebuild the AI chat UI and make backend/offline states explicit.
5. Rework editor builder preview and placement safeguards.
6. Test Android32 and Android64 builds through GitHub Actions; then perform in-game device testing.

## Important limitations

- A successful compile is not proof of correct in-game behavior.
- Live AI requires a deployed backend and an adult project administrator to configure provider/hosting accounts and secrets.
- Provider free tiers have quotas; no service can be promised unlimited.
- Nyjels AI must not be enabled by trusting a Geometry Dash username supplied by the client.
- This plan does not claim features are implemented until code, build, and device tests confirm them.
