# Musictify AI backend

This folder contains the first secure server-side AI proxy for Musictify.

## What is implemented

- Cloudflare Worker endpoint accepts `POST /v1/chat` (the Worker itself handles the root path; route it as desired).
- Rotedlodpo requests are forwarded to Gemini using a server-side secret.
- The API key is never included in the Geometry Dash mod.
- Request validation and a prompt-length ceiling are enforced.
- Nyjels requests are denied by default until a genuine server-verifiable Geometry Dash account identity flow exists.

## What is NOT implemented yet

- The Worker is not deployed.
- No Gemini key or account is configured.
- Nyjels owner verification is not implemented.
- The client-side mod request is a first chat connection only; it does not yet convert AI replies into validated Geometry Dash objects.
- Provider quotas and availability still apply. There is no promise of unlimited AI usage.

## Setup (parent/guardian or project administrator)

1. Review the provider's age, privacy, and free-tier terms. The project owner is under 18, so an eligible adult must handle any account or hosting setup.
2. Install Node.js and Wrangler on a computer, then sign in to Cloudflare using the adult-managed account.
3. From this folder, deploy the Worker with Wrangler.
4. Set the Gemini API key as a Worker secret, never in source control:
   `npx wrangler secret put GEMINI_API_KEY`
5. Set `GEMINI_MODEL` in `wrangler.toml` to a model currently available to the account.
6. Deploy with `npx wrangler deploy`. Copy the resulting Worker URL.
7. In Geometry Dash, open Geode's Musictify settings and paste the Worker URL into **AI Backend URL**.

The C++ client posts JSON in this shape:

```json
{ "assistant": "rotedlodpo", "prompt": "Design a cosmic decoration theme" }
```

The Worker returns a plain-text answer.

## Security notes

- Do not add API keys to `.cpp`, `.hpp`, `mod.json`, GitHub Actions variables exposed to builds, or a distributed `.geode` file.
- A username typed or supplied by the client is not proof of account ownership.
- Do not enable Nyjels by simply comparing a client-supplied name with `DomonalDogPie`.
- Before enabling Nyjels, implement a trusted login/assertion mechanism and verify it on the Worker. Until then, the Worker deliberately returns HTTP 403.
- Configure provider spending/usage alerts where available. Free-tier limits can change and are not unlimited.
