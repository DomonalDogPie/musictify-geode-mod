# Musictify (Geode Mod)

A Geometry Dash Geode mod with an in-game music player, draggable floating button, offline layout preview, and an optional server-backed Rotedlodpo AI chat.

**Mod ID:** `dominaldogpie.musictify`  
**Developer:** DominalDogPie  
**Current source version:** `v2.0.6`  
**Development branch:** `development/ai-v3.0.0`

## Features

- Circular **♪** button on the Geometry Dash main menu.
- Floating music-player access on supported game and editor layers.
- Import and play local audio files, manage a playlist, and switch tracks.
- Offline theme-based builder preview.
- Editor placement of the offline builder's basic block patterns.
- Optional asynchronous HTTPS connection from Rotedlodpo AI to a project-controlled backend.

## AI status

### Rotedlodpo AI
The v2.0.6 client can send a prompt to the configured HTTPS backend and display its text response. If **AI Backend URL** is blank, the existing offline rule-based preview is used instead.

The backend code is in `backend/`. It is a Cloudflare Worker proxy for Gemini and keeps the provider key server-side. The Worker has not been deployed and no provider key has been configured, so live AI will not work until an adult project administrator completes the setup described in `backend/README.md`.

The first live connection is chat-only. AI-generated text is not yet converted into Geometry Dash objects. The Place Layout button still uses the offline pattern generator.

### Nyjels AI
Nyjels is not enabled. The Worker rejects Nyjels requests until a genuine server-verifiable account identity flow is implemented. A username sent by the client is not proof of ownership. Never embed an owner token or provider API key in the mod.

## Security and usage

- Never commit API keys or other secrets.
- Use HTTPS only.
- Free-tier provider quotas can change and are not unlimited.
- Do not promise unlimited requests or object creation; game memory, provider quotas, and device limits still apply.
- Since the project owner is under 18, an eligible parent/guardian must review and handle any provider/hosting accounts and terms.

## Build and test

The Geode SDK and matching platform toolchain are required. The GitHub Actions workflow builds Android32 and Android64. A source commit is not a compiled or device-tested release. Check the Actions tab for the v2.0.6 commit before installing an artifact.

## Current limitations

- Online AI is not live until the Worker is deployed and configured.
- Online chat does not yet create or place AI-generated objects.
- Nyjels owner verification is not implemented.
- Offline layout patterns remain small and use basic uncolored blocks.
- Compilation and in-game testing are still required.
