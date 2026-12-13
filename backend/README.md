# Musictify AI backend

This folder contains the server-side AI proxy used by the Musictify Geode mod.

## Current connection status

- The mod client can send Rotedlodpo prompts to a configured HTTPS Worker URL.
- The Worker forwards Rotedlodpo prompts to Gemini using a private server-side secret.
- The Worker supports both `POST /` (older client compatibility) and `POST /v1/chat`.
- `GET /health` reports whether the Worker is deployed and has its required settings.
- Nyjels requests deliberately return HTTP 403 until a trusted, server-verifiable owner identity flow is implemented.

## What still requires setup

- The Worker must be deployed by an eligible adult/project administrator.
- The administrator must configure `GEMINI_API_KEY` as a Worker secret and `GEMINI_MODEL` as a Worker variable.
- The Worker URL must be entered in Geode's **AI Backend URL** setting.
- Nyjels owner verification is not implemented.
- AI replies are text only; they are not automatically converted into validated Geometry Dash objects.
- Provider quotas and availability apply. AI usage is not unlimited or guaranteed to be free.

## Adult-managed setup

1. An eligible adult should review the AI provider's age, privacy, and free-tier terms and manage the hosting account.
2. Deploy this Worker using Cloudflare's supported dashboard or Wrangler workflow.
3. Add `GEMINI_API_KEY` as a **Worker secret**. Never place it in the mod, repository, or a distributed `.geode` file.
4. Set `GEMINI_MODEL` to a model currently available to the adult-managed provider account.
5. Deploy the Worker.
6. Check `https://YOUR-WORKER-URL/health`. A configured Worker responds that it is configured.
7. In Geometry Dash, open Geode's Musictify settings and paste the Worker URL (or its `/v1/chat` URL) into **AI Backend URL**.

The C++ client sends JSON in this shape:

```json
{ "assistant": "rotedlodpo", "prompt": "Design a cosmic decoration theme" }
```

The Worker returns a plain-text answer.

## Security

- Never add API keys to `.cpp`, `.hpp`, `mod.json`, GitHub Actions build variables, or the distributed mod.
- A username typed into the mod or an activation phrase is not proof of account ownership.
- Do not enable Nyjels by comparing a client-supplied name with a username.
- Before enabling Nyjels, implement and test a trusted login/assertion mechanism and verify it on the Worker. Until then, Nyjels stays locked.
- Configure usage alerts and spending controls where available. Free-tier limits can change.
edit
