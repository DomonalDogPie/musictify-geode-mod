# Musictify AI backend

This folder contains the Cloudflare Worker proxy used by the Musictify Geode mod.

## Configuration

Required Worker secret:
- `GEMINI_API_KEY`

Required Worker variable:
- `GEMINI_MODEL` (Rotedlodpo model)
- `GEMINI_NYJELS_MODEL` (Nyjels model; use `gemini-4-neon` for XHIGH reasoning)

Optional model reasoning controls:
- `GEMINI_THINKING_BUDGET` (Gemini 2.5 only; defaults to 8192 for Rotedlodpo and 12288 for Nyjels).

The optional Nyjels bearer-token gate uses:
- `NYJELS_OWNER_TOKEN`

Keep all secrets in the Worker secret store. Never put provider keys or owner tokens in source code, `mod.json`, or a distributed `.geode` package.

## Routes

- `GET /health` reports whether the Worker is online and the Gemini configuration is present. It returns JSON with `online`, `providerConfigured`, `apiKeyConfigured`, `modelConfigured`, `nyjelsOwnerAuthConfigured`, `rotedlodpoModel`, and `nyjelsModel`. The endpoint never returns secret values.

### Health check

Open your deployed Worker URL with `/health` appended, for example:

```text
https://YOUR-WORKER-NAME.YOUR-SUBDOMAIN.workers.dev/health
```

A correctly configured Worker returns HTTP 200 and JSON similar to:

```json
{
  "online": true,
  "providerConfigured": true,
  "apiKeyConfigured": true,
  "modelConfigured": true,
  "nyjelsOwnerAuthConfigured": true,
  "rotedlodpoModel": "your-configured-model",
  "nyjelsModel": "your-configured-nyjels-model"
}
```

The model strings above are examples, not values to copy. `nyjelsOwnerAuthConfigured` is only `true` when the optional `NYJELS_OWNER_TOKEN` secret exists. A false value does not stop Rotedlodpo chat, but Nyjels requests will be rejected. If `providerConfigured` is false or the endpoint returns HTTP 503, check that `GEMINI_API_KEY` is saved as a Worker secret and `GEMINI_MODEL` is set as a Worker variable, then redeploy. Do not paste API keys or owner tokens into chat or screenshots.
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

- Rotedlodpo is the Geometry Dash level-building copilot. It uses a design-review workflow and model thinking budget to produce more coherent gameplay, decoration, effect, and synchronization plans.
- Nyjels is the broader planning and development assistant. It uses the separate `GEMINI_NYJELS_MODEL` setting and, with `gemini-4-neon`, the documented `XHIGH` thinking level for maximum reasoning effort. It also uses deeper technical checks and root-cause debugging guidance, and is guarded by the configured bearer token.

The bearer-token check is a shared-secret gate, not a full identity provider. Anyone who obtains the token can use it. Do not distribute it, commit it, or assume a client-side setting makes it impossible to extract. A trusted account identity flow remains future work.

## Deployment

After changing `backend/worker.js`, deploy the updated Worker using the Cloudflare dashboard or the adult-managed Wrangler workflow. Confirm the deployment by checking `/health`, then test a Rotedlodpo follow-up question to confirm session history works. The health endpoint alone cannot prove which source revision is deployed. After deploying these changes, test multi-turn chat and a layout follow-up with both assistants. The Worker selects a model per assistant. The Wrangler defaults are Gemini 3.8 Flash for Rotedlodpo and Gemini 4 Neon with XHIGH thinking for Nyjels. Gemini 4 model access may depend on project eligibility, region, quota, and billing. If the API key cannot access Gemini 4 Neon, Nyjels requests will fail until an eligible model is configured. Update the deployed Cloudflare `GEMINI_NYJELS_MODEL` variable and redeploy the Worker.

An eligible adult/project administrator should review hosting/provider terms and manage provider accounts and billing. Free-tier quotas and model availability can change.


## AI-generated decoration and effect behavior

The `/v1/layout` endpoint returns a validated editor layout containing native decoration objects, one to three alpha-fade triggers, and up to two group-targeted pulse triggers. The client assigns generated decoration objects to a newly reserved group and configures both trigger types to target only that group.

- Alpha trigger (object ID `1007`): configures a fade duration and target opacity for the generated decoration group.
- Pulse trigger (object ID `1006`): configures a color pulse for the generated decoration group, including RGB color, fade-in, hold, fade-out, and exclusive-pulse behavior.

The Worker reserves a response slot for a fallback alpha trigger when the model omits one. It never replaces a generated decoration object to make room for that trigger. Layouts are bounded to 120 objects and use unique grid cells within the supported 24-by-12 layout. Trigger counts and all timing, opacity, and color values are bounded by the Worker and validated again by the client.

The `effects` array contains manual effect blueprints for additional effects that the mod does not automatically place. These are suggestions for a creator to configure in the Geometry Dash editor; they are not automatically placed triggers. Move, camera, particle, and other unsupported trigger families remain manual suggestions only.
