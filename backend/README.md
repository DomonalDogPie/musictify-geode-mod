# Musictify AI backend

This folder contains the Cloudflare Worker proxy used by the Musictify Geode mod.

## Configuration

Required Worker secret:
- `GEMINI_API_KEY`

Required Worker variable:
- `GEMINI_MODEL`

The optional Nyjels bearer-token gate uses:
- `NYJELS_OWNER_TOKEN`

Keep all secrets in the Worker secret store. Never put provider keys or owner tokens in source code, `mod.json`, or a distributed `.geode` package.

## Routes

- `GET /health` reports whether the Worker is online and the Gemini configuration is present.
- `POST /v1/chat` accepts an assistant, prompt, and optional bounded conversation history.
- `POST /` remains available for older clients.
- `OPTIONS` supports client CORS preflight.

A chat request has this shape:

```json
{
  "assistant": "rotedlodpo",
  "prompt": "Can you make the next section feel more futuristic?",
  "history": [
    { "role": "user", "text": "I am making a space level." },
    { "role": "model", "text": "A cosmic palette could work well." }
  ]
}
```

History is limited to the most recent 12 entries and 12,000 combined characters. It is supplied by the client for the current chat session; this Worker does not persist it.

## Assistants

- Rotedlodpo is the Geometry Dash level-building copilot.
- Nyjels is the broader planning and development assistant and is guarded by the configured bearer token.

The bearer-token check is a shared-secret gate, not a full identity provider. Anyone who obtains the token can use it. Do not distribute it, commit it, or assume a client-side setting makes it impossible to extract. A trusted account identity flow remains future work.

## Deployment

After changing `backend/worker.js`, deploy the updated Worker using the Cloudflare dashboard or the adult-managed Wrangler workflow. Confirm the deployment by checking `/health`, then test a Rotedlodpo follow-up question to confirm session history works. The health endpoint alone cannot prove which source revision is deployed.

An eligible adult/project administrator should review hosting/provider terms and manage provider accounts and billing. Free-tier quotas and model availability can change.
