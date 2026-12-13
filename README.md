# Musictify (Geode Mod)

Musictify is a Geometry Dash Geode mod with a local music library/player, an editor AI shortcut, and Gemini-powered AI chat and AI-generated editor layouts through the Cloudflare Worker.

**Mod ID:** `dominaldogpie.musictify`  
**Source version:** `v2.0.8`  
**Development branch:** `development/redesign-v4.0.0`

## Current implementation

- Main-menu-only draggable music shortcut; it does not add the blue music button to the editor.
- Separate purple AI shortcut in the level editor.
- Local audio playlist with import, search, track selection, play/pause, previous/next, track information, removal, and a 100-track limit.
- Four built-in music themes and separate music/AI notification settings.
- Gemini-powered AI layout generation through the Cloudflare Worker, returning validated editor object coordinates and supported alpha-fade triggers.
- HTTPS chat and structured layout generation through the Cloudflare Worker using Gemini. The backend URL is required; there is no offline AI fallback.
- Distinct Rotedlodpo and Nyjels system personalities.
- Per-popup conversation context: up to 12 recent user/model messages are sent with each request. The Worker does not persist chat history.

## AI and security notes

Rotedlodpo is the general Geometry Dash building assistant. The Worker accepts a bounded `history` array to make follow-up messages more context-aware.

Nyjels currently uses a private bearer-token gate configured in the Worker and local Geode settings. This is not equivalent to a full trusted account identity provider: a token entered on a device can be exposed if that device or its local configuration is compromised. Do not distribute a token or embed it in source code. A stronger owner identity flow is still a separate security task.

The Worker source has been updated in this branch, but it must be deployed to Cloudflare separately before the new conversation-context behavior is live. A successful `/health` response confirms the deployed Worker is configured; it does not prove the newest source is deployed.

## Build and verification

GitHub Actions is configured to build Android32 and Android64. A source commit is not a compiled or device-tested release. Check the Actions run for this commit and install the generated artifact to test it in Geometry Dash.

Official Geode build guidance: https://github.com/geode-sdk/docs/blob/main/getting-started/create-mod.md

## Remaining limitations

- The AI layout endpoint returns structured data that the client validates before placing supported editor objects; arbitrary chat text is never executed as game data.
- AI layout placement currently supports validated basic blocks and alpha fade triggers; other effects are returned as setup suggestions.
- Voice output and a fully animated typing indicator are not implemented.
- Nyjels does not have a trusted third-party account identity system.
- Cloudflare deployment, Android builds, and real-device in-game tests must be confirmed after these source changes.
