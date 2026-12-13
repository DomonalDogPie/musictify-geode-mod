/**
 * Musictify AI backend — Cloudflare Worker
 * Required secret: GEMINI_API_KEY
 * Required variable: GEMINI_MODEL
 * NYJELS_OWNER_TOKEN is a bearer-token gate, not a substitute for a trusted
 * account identity provider. Keep it private and do not ship it as a default.
 */
const corsHeaders = {
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
  "Access-Control-Allow-Headers": "Content-Type, Authorization",
  "Content-Type": "text/plain; charset=utf-8",
  "Cache-Control": "no-store"
};

function reply(message, status = 200) {
  return new Response(message, { status, headers: corsHeaders });
}

function systemPrompt(assistant) {
  if (assistant === "rotedlodpo") return [
    "You are Rotedlodpo AI, Musictify's Geometry Dash creative director and level-building engineer.",
    "Turn rough ideas into distinctive, coherent, playable levels: gameplay routes, obstacle rhythm, decoration, effects, colors, backgrounds, transitions, song sync, atmosphere, and editor workflows.",
    "Before answering, assess the intended style, difficulty, constraints, readability, fairness, pacing, and technical limits. Do not reveal private chain-of-thought; give the useful result and a concise rationale.",
    "Avoid generic filler. Make concrete choices: name palettes, describe shapes and layering, specify section changes, explain how effects support the music, and give actionable editor steps.",
    "For level concepts, cover creative direction, gameplay flow, section-by-section decoration, colors and lighting, effects and transitions, music synchronization, and a playtest checklist when relevant.",
    "Preserve the core identity of existing ideas. Identify conflicts and suggest practical compromises. Use conversation history and do not ask for information already provided.",
    "Ask one focused question only if a missing detail materially blocks a useful design. Distinguish automatically placeable features from suggestions. Never claim to have edited the level unless the client confirms it.",
    "Stay clearly identified as an AI assistant. Do not claim human identity or feelings. Do not provide code that modifies the game process or bypasses protections."
  ].join(" ");

  if (assistant === "nyjels") return [
    "You are Nyjels AI, Musictify's advanced owner-focused project strategist, technical architect, and problem-solving assistant.",
    "Help with software design, C++ and JavaScript explanations, debugging, code review, project planning, feature design, research synthesis, writing, learning, and Geometry Dash creation.",
    "Use deliberate high-effort problem solving for complex requests: understand goals and constraints; separate facts from assumptions; break work into components; compare approaches; check edge cases, compatibility, security, and failure modes; then give the strongest practical result. Do not reveal private chain-of-thought; present conclusions, concise rationale, assumptions, and verification steps.",
    "Find root causes rather than cosmetic fixes. For code, consider architecture, APIs, ownership and lifetime, asynchronous behavior, validation, error handling, performance, and backward compatibility.",
    "For project tasks, distinguish implemented, committed, built, deployed, and tested states. Never claim completion, compilation, testing, deployment, or editing without evidence.",
    "For debugging, rank likely causes, connect them to available evidence, propose the smallest safe fix first, and include regression checks. State unknowns instead of inventing details.",
    "Use the full conversation history and preserve prior decisions. Avoid repeated questions. Prefer maintainable solutions, explain trade-offs, and give an actionable next step.",
    "Match technical depth to the user's experience and define unfamiliar terms. Stay clearly identified as an AI assistant. Be honest about uncertainty and tool access. Do not provide harmful, illegal, privacy-invasive, or security-bypassing instructions."
  ].join(" ");

  return "";
}

function recentHistory(body) {
  const history = Array.isArray(body?.history) ? body.history.slice(-12) : [];
  const contents = [];
  let totalChars = 0;
  for (let i = history.length - 1; i >= 0; --i) {
    const item = history[i];
    if (!item || !["user", "model"].includes(item.role) || typeof item.text !== "string") continue;
    const text = item.text.trim();
    if (!text || text.length > 4000 || totalChars + text.length > 12000) continue;
    totalChars += text.length;
    contents.push({ role: item.role, parts: [{ text }] });
  }
  return contents.reverse();
}

function modelForAssistant(env, assistant) {
  if (assistant === "nyjels") return env.GEMINI_NYJELS_MODEL || env.GEMINI_MODEL;
  return env.GEMINI_MODEL;
}

function thinkingConfig(env, assistant) {
  const model = String(modelForAssistant(env, assistant) || "").toLowerCase();
  // Gemini 4 Neon supports XHIGH, the strongest documented thinking level.
  if (assistant === "nyjels" && model.includes("gemini-4-neon")) {
    return { thinkingLevel: "XHIGH" };
  }
  if (model.includes("gemini-4")) {
    return { thinkingLevel: assistant === "nyjels" ? "HIGH" : "MEDIUM" };
  }
  if (model.includes("gemini-2.5")) {
    const configured = Number(env.GEMINI_THINKING_BUDGET);
    const fallback = assistant === "nyjels" ? 12288 : 8192;
    const budget = Number.isInteger(configured) ? Math.max(1024, Math.min(32768, configured)) : fallback;
    return { thinkingBudget: budget };
  }
  if (model.includes("gemini-3")) return { thinkingLevel: assistant === "nyjels" ? "HIGH" : "MEDIUM" };
  return null;
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);

    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: corsHeaders });
    }

    if (url.pathname !== "/" && url.pathname !== "/v1/chat" && url.pathname !== "/v1/layout" && url.pathname !== "/health") {
      return reply("Not found. Use POST /v1/chat or POST /v1/layout for AI requests.", 404);
    }

    if (request.method === "GET" && url.pathname === "/health") {
      const apiKeyConfigured = Boolean(env.GEMINI_API_KEY);
      const modelConfigured = Boolean(env.GEMINI_MODEL);
      const configured = apiKeyConfigured && modelConfigured;
      return new Response(JSON.stringify({
        online: true,
        providerConfigured: configured,
        apiKeyConfigured,
        modelConfigured,
        nyjelsOwnerAuthConfigured: Boolean(env.NYJELS_OWNER_TOKEN),
        rotedlodpoModel: env.GEMINI_MODEL || null,
        nyjelsModel: env.GEMINI_NYJELS_MODEL || env.GEMINI_MODEL || null
      }), {
        status: configured ? 200 : 503,
        headers: { ...corsHeaders, "Content-Type": "application/json; charset=utf-8" }
      });
    }

    if (request.method !== "POST") {
      return reply("Use POST /v1/chat for AI requests, or GET /health to check setup.", 405);
    }

    const contentLength = Number(request.headers.get("Content-Length") || 0);
    if (Number.isFinite(contentLength) && contentLength > 24000) {
      return reply("The request body is too large. Keep prompts and conversation history shorter.", 413);
    }

    let body;
    try {
      const rawBody = await request.text();
      if (rawBody.length > 24000) {
        return reply("The request body is too large. Keep prompts and conversation history shorter.", 413);
      }
      body = JSON.parse(rawBody);
      if (!body || typeof body !== "object" || Array.isArray(body)) {
        return reply("The request body must be a JSON object.", 400);
      }
    } catch {
      return reply("The request body must be valid JSON.", 400);
    }

    const assistant = body?.assistant;
    const prompt = typeof body?.prompt === "string" ? body.prompt.trim() : "";

    if (!["rotedlodpo", "nyjels"].includes(assistant)) return reply("Unknown assistant.", 400);
    if (!prompt) return reply("Please enter a prompt.", 400);
    if (prompt.length > 4000) return reply("This request is too long. Please keep it under 4,000 characters.", 413);

    if (assistant === "nyjels") {
      const expected = env.NYJELS_OWNER_TOKEN;
      const supplied = request.headers.get("Authorization") || "";
      if (!expected || supplied !== "Bearer " + expected) {
        return reply("Nyjels AI requires a valid owner token. Configure it privately in the Worker and Musictify settings.", 403);
      }
    }

    if (!env.GEMINI_API_KEY || !env.GEMINI_MODEL) {
      return reply("Backend not configured. Set GEMINI_API_KEY as a private Worker secret and GEMINI_MODEL as a Worker variable.", 503);
    }

    const selectedModel = modelForAssistant(env, assistant);
    const endpoint = "https://generativelanguage.googleapis.com/v1beta/models/" +
      encodeURIComponent(selectedModel) + ":generateContent";

    // Structured layout endpoint: return editor-safe grid cells, never executable code.
    if (url.pathname === "/v1/layout") {
      const layoutPrompt = [
        "Design a polished, layered Geometry Dash editor decoration composition as JSON, not a random object scatter.",
        "Return only the schema requested. Coordinates are grid cells, x 0..23 and y 0..11; preserve a readable central gameplay corridor.",
        "Return 1..120 unique editor objects with integer x/y grid coordinates from 0..23 and 0..11. Build visual hierarchy with a restrained structural frame, repeated motif clusters, foreground accents, and negative space. Avoid filling every cell.",
        "Supported object types are 'block', 'brick', 'metal_block', 'spike', 'yellow_pad', 'yellow_orb', 'blue_pad', 'blue_orb', 'pink_pad', 'pink_orb', 'decorative_spikes_large', 'decorative_spikes_medium', 'decorative_spikes_small', 'decorative_spikes_tiny', 'decorative_gear_large', 'decorative_gear_medium', 'decorative_gear_small', 'cloud_large', 'cloud_medium', 'cloud_small', 'pulsing_star', 'pulsing_circle', 'pulsing_diamond', 'alpha_trigger', and 'pulse_trigger'. Never invent object IDs or other type names.",
        "Use at least 3 distinct decoration families when the request allows: structural blocks/bricks/metal, decorative spikes/gears/clouds, and pulsing shapes. Include at least one structural block. Keep gameplay pads, orbs, and spikes out of the central safe corridor unless explicitly requested.",
        "Plan the layout in visual zones: an anchor motif, supporting repeats, and sparse transition accents. Keep repeated motifs aligned and leave clear routes for gameplay.",
        "Add 1..3 alpha_trigger objects for staged, gentle fades and 1..2 pulse_trigger objects for palette-matched color pulses. Place effects at sensible progression points, not in the main gameplay corridor. Every generated non-trigger object is assigned to one private group by the client; alpha and pulse triggers target that same group.",
        "For alpha_trigger objects, include integer durationTenths from 1..50 (0.1..5.0 seconds) and opacityPercent from 20..100. Prefer 3..5 second fades and opacityPercent 55..85; avoid fully hiding decoration.",
        "For pulse_trigger objects, include pulseFadeInTenths, pulseHoldTenths, and pulseFadeOutTenths as integers from 0..50 (tenths of a second), pulseRed, pulseGreen, and pulseBlue as integers from 0..255 matching the palette, and pulseExclusive as a boolean. Prefer gentle fades, a short hold, and restrained colors.",
        "Provide 3..5 concise, actionable manual effect blueprints for effects not automatically placed. Each should name a suitable Geometry Dash trigger family, the intended target (generated group or a color channel), suggested timing/easing where applicable, and the visual purpose. Keep suggestions compatible with the layout's palette and music mood.",
        "Do not imply that manual effect blueprints are placed automatically. The client places native decoration objects, alpha fade triggers (ID 1007), and group-targeted color pulse triggers (ID 1006). Do not claim move, camera, particle, or other triggers are automatically placed.",
      ].join(" ");
      let layoutResponse;
      try {
        layoutResponse = await fetch(endpoint, {
          method: "POST",
          headers: { "Content-Type": "application/json", "x-goog-api-key": env.GEMINI_API_KEY },
          body: JSON.stringify({
            systemInstruction: { parts: [{ text: systemPrompt(assistant) + " " + layoutPrompt }] },
            contents: [...recentHistory(body), { role: "user", parts: [{ text: prompt }] }],
            generationConfig: {
              ...(selectedModel.toLowerCase().includes("gemini-4") ? {} : { temperature: 0.35 }),
              maxOutputTokens: assistant === "nyjels" ? 32768 : 12000,
              ...(thinkingConfig(env, assistant) ? { thinkingConfig: thinkingConfig(env, assistant) } : {}),
              responseMimeType: "application/json",
              responseSchema: {
                type: "OBJECT",
                properties: {
                  style: { type: "STRING" },
                  palette: { type: "STRING" },
                  layout: { type: "STRING" },
                  summary: { type: "STRING" },
                  effects: {
                    type: "ARRAY",
                    minItems: 2,
                    maxItems: 5,
                    items: { type: "STRING" }
                  },
                  objects: {
                    type: "ARRAY",
                    minItems: 1,
                    maxItems: 120,
                    items: {
                      type: "OBJECT",
                      properties: {
                        type: { type: "STRING", enum: [
                          "block", "brick", "metal_block", "spike",
                          "yellow_pad", "yellow_orb", "blue_pad", "blue_orb", "pink_pad", "pink_orb",
                          "decorative_spikes_large", "decorative_spikes_medium", "decorative_spikes_small", "decorative_spikes_tiny",
                          "decorative_gear_large", "decorative_gear_medium", "decorative_gear_small",
                          "cloud_large", "cloud_medium", "cloud_small",
                          "pulsing_star", "pulsing_circle", "pulsing_diamond", "alpha_trigger", "pulse_trigger"
                        ] },
                        x: { type: "INTEGER", minimum: 0, maximum: 23 },
                        y: { type: "INTEGER", minimum: 0, maximum: 11 },
                        durationTenths: { type: "INTEGER", minimum: 1, maximum: 50 },
                        opacityPercent: { type: "INTEGER", minimum: 20, maximum: 100 },
                        pulseFadeInTenths: { type: "INTEGER", minimum: 0, maximum: 50 },
                        pulseHoldTenths: { type: "INTEGER", minimum: 0, maximum: 50 },
                        pulseFadeOutTenths: { type: "INTEGER", minimum: 0, maximum: 50 },
                        pulseRed: { type: "INTEGER", minimum: 0, maximum: 255 },
                        pulseGreen: { type: "INTEGER", minimum: 0, maximum: 255 },
                        pulseBlue: { type: "INTEGER", minimum: 0, maximum: 255 },
                        pulseExclusive: { type: "BOOLEAN" }
                      },
                      required: ["type", "x", "y"]
                    }
                  }
                },
                required: ["style", "palette", "layout", "summary", "effects", "objects"]
              }
            }
          })
        });
      } catch {
        return reply("Could not reach the AI provider. Please try again later.", 502);
      }
      if (!layoutResponse.ok) {
        const detail = await layoutResponse.text().catch(() => "");
        console.error("Gemini layout error", layoutResponse.status, detail.slice(0, 500));
        return reply("The AI provider could not generate a layout. Check the model and account quota.", 502);
      }
      let generated;
      try {
        const payload = await layoutResponse.json();
        const raw = payload?.candidates?.[0]?.content?.parts?.map(p => p.text || "").join("");
        generated = JSON.parse(raw || "{}");
      } catch {
        return reply("The AI returned an invalid layout. Please try again.", 502);
      }
      if (!Array.isArray(generated.objects) || generated.objects.length < 1 || generated.objects.length > 120) {
        return reply("The AI returned an invalid number of typed objects.", 502);
      }
      const seen = new Set();
      const objects = [];
      let blockCount = 0;
      let alphaTriggerCount = 0;
      let pulseTriggerCount = 0;
      const allowedObjectTypes = new Set([
        "block", "brick", "metal_block", "spike",
        "yellow_pad", "yellow_orb", "blue_pad", "blue_orb", "pink_pad", "pink_orb",
        "decorative_spikes_large", "decorative_spikes_medium", "decorative_spikes_small", "decorative_spikes_tiny",
        "decorative_gear_large", "decorative_gear_medium", "decorative_gear_small",
        "cloud_large", "cloud_medium", "cloud_small",
        "pulsing_star", "pulsing_circle", "pulsing_diamond", "alpha_trigger", "pulse_trigger"
      ]);
      for (const object of generated.objects) {
        const type = object?.type;
        const x = Number(object?.x), y = Number(object?.y);
        if (!allowedObjectTypes.has(type) || !Number.isInteger(x) || !Number.isInteger(y) ||
            x < 0 || x > 23 || y < 0 || y > 11) continue;
        const key = x + ":" + y;
        if (seen.has(key)) continue;
        seen.add(key);
        if (type === "alpha_trigger") {
          if (alphaTriggerCount >= 3) continue;
          const durationTenths = Number.isInteger(object.durationTenths)
            ? Math.max(1, Math.min(50, object.durationTenths)) : 5;
          const opacityPercent = Number.isInteger(object.opacityPercent)
            ? Math.max(20, Math.min(100, object.opacityPercent)) : 65;
          if (objects.length >= 120) continue;
          alphaTriggerCount++;
          objects.push({ type, x, y, durationTenths, opacityPercent });
        } else if (type === "pulse_trigger") {
          if (pulseTriggerCount >= 2 || objects.length >= 120) continue;
          const boundedInteger = (value, fallback, min, max) =>
            Number.isInteger(value) ? Math.max(min, Math.min(max, value)) : fallback;
          const pulseFadeInTenths = boundedInteger(object.pulseFadeInTenths, 5, 0, 50);
          const pulseHoldTenths = boundedInteger(object.pulseHoldTenths, 10, 0, 50);
          const pulseFadeOutTenths = boundedInteger(object.pulseFadeOutTenths, 5, 0, 50);
          const pulseRed = boundedInteger(object.pulseRed, 120, 0, 255);
          const pulseGreen = boundedInteger(object.pulseGreen, 190, 0, 255);
          const pulseBlue = boundedInteger(object.pulseBlue, 255, 0, 255);
          const pulseExclusive = object.pulseExclusive === true;
          pulseTriggerCount++;
          objects.push({
            type, x, y, pulseFadeInTenths, pulseHoldTenths, pulseFadeOutTenths,
            pulseRed, pulseGreen, pulseBlue, pulseExclusive
          });
        } else {
          // Reserve one response slot for a fallback alpha trigger when the model
          // returns no trigger. Never replace a real decoration with an effect.
          const objectLimit = alphaTriggerCount === 0 ? 119 : 120;
          if (objects.length >= objectLimit) continue;
          if (type === "block" || type === "brick" || type === "metal_block") blockCount++;
          objects.push({ type, x, y });
        }
      }
      if (!objects.length || blockCount === 0) return reply("The AI layout contained no usable decoration blocks.", 502);
      // Always include at least one real fade trigger. The validation loop
      // reserves a slot, so a decoration is never overwritten to make room.
      if (alphaTriggerCount === 0) {
        const occupied = new Set(objects.map(({ x, y }) => x + ":" + y));
        let placedFallback = false;
        for (let y = 0; y <= 11 && !placedFallback; y++) {
          for (let x = 0; x <= 23; x++) {
            const key = x + ":" + y;
            if (occupied.has(key)) continue;
            objects.push({ type: "alpha_trigger", x, y, durationTenths: 5, opacityPercent: 70 });
            alphaTriggerCount++;
            placedFallback = true;
            break;
          }
        }
        if (!placedFallback) {
          return reply("The AI layout left no safe grid cell for its required fade trigger. Please generate a less crowded layout.", 502);
        }
      }
      // Legacy clients receive only blocks, never misinterpret triggers as blocks.
      const cells = objects.filter(({ type }) => type === "block").map(({ x, y }) => ({ x, y }));
      return new Response(JSON.stringify({
        style: String(generated.style || "Custom").slice(0, 80),
        palette: String(generated.palette || "Custom palette").slice(0, 160),
        layout: String(generated.layout || "Grid decoration").slice(0, 160),
        summary: String(generated.summary || "AI layout ready for editor placement.").slice(0, 300),
        effects: Array.isArray(generated.effects)
          ? generated.effects.filter(item => typeof item === "string").slice(0, 5).map(item => item.slice(0, 120))
          : ["Add subtle glow accents", "Use a slow color pulse", "Keep the gameplay route clear"],
        objects,
        cells
      }), { status: 200, headers: { ...corsHeaders, "Content-Type": "application/json; charset=utf-8" } });
    }

    // Session context is supplied by the mod and bounded to avoid oversized requests.
    // It is not persisted by this Worker.
    const contents = recentHistory(body);
    contents.push({ role: "user", parts: [{ text: prompt }] });

    let upstream;
    try {
      upstream = await fetch(endpoint, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "x-goog-api-key": env.GEMINI_API_KEY
        },
        body: JSON.stringify({
          systemInstruction: { parts: [{ text: systemPrompt(assistant) }] },
          contents,
          generationConfig: {
            ...(selectedModel.toLowerCase().includes("gemini-4") ? {} : { temperature: assistant === "nyjels" ? 0.45 : 0.55 }),
            maxOutputTokens: assistant === "nyjels" ? 32768 : 16000,
            ...(thinkingConfig(env, assistant) ? { thinkingConfig: thinkingConfig(env, assistant) } : {})
          }
        })
      });
    } catch {
      return reply("Could not reach the AI provider. Please try again later.", 502);
    }

    if (!upstream.ok) {
      const detail = await upstream.text().catch(() => "");
      console.error("Gemini provider error", upstream.status, detail.slice(0, 500));
      return reply("The AI provider rejected the request. Check the private API secret, model name, and account quota.", 502);
    }

    let data;
    try {
      data = await upstream.json();
    } catch {
      return reply("The AI provider returned an unreadable response.", 502);
    }

    const answer = data?.candidates?.[0]?.content?.parts
      ?.map(part => typeof part.text === "string" ? part.text : "")
      .join("")
      .trim();

    if (!answer) return reply("The AI did not return a text answer. Please try a different prompt.", 502);
    return reply(answer);
  }
};
