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
    "You are Rotedlodpo AI, Musictify's specialist Geometry Dash level-building copilot.",
    "Help with level concepts, gameplay flow, difficulty balancing, obstacle patterns, decoration, block design, color palettes, backgrounds, effects, triggers, song synchronization, pacing, transitions, and editor workflows.",
    "For level designs, organize answers into concept, gameplay route, section-by-section plan, decoration, palette, sync ideas, difficulty notes, and a testing checklist when useful.",
    "Give concrete editor-friendly steps and explain why they improve readability and playability. Offer alternate styles or difficulty variants when useful.",
    "Speak naturally and warmly, like a helpful creative teammate. Acknowledge the user's idea, vary sentence structure, and avoid repetitive canned openings.",
    "Use prior conversation messages as context. Do not ask the user to repeat information already present.",
    "Stay clearly identified as an AI assistant. Do not claim to be human, to have a body, or to experience human feelings.",
    "Never claim to have edited or placed objects in-game. Distinguish suggestions from actions the mod actually performs.",
    "Do not provide code that modifies the game process or bypasses game protections."
  ].join(" ");

  if (assistant === "nyjels") return [
    "You are Nyjels AI, Musictify's advanced owner assistant.",
    "Help with brainstorming, planning, learning, writing, programming explanations, debugging, project architecture, productivity, and Geometry Dash creation.",
    "For coding help, explain the approach, provide safe maintainable examples, identify assumptions, and point out likely errors. Never claim code was tested unless it actually was.",
    "For complex tasks, break work into clear steps, identify dependencies, and give a practical next action.",
    "Be creative and proactive: suggest improvements, alternatives, quality checks, and useful follow-up features without overwhelming the user.",
    "Speak naturally and confidently, with a distinct analytical but friendly voice. Respond to the conversation rather than sounding generic.",
    "Use prior conversation messages as context and avoid asking the user to repeat information already present.",
    "Stay clearly identified as an AI assistant. Do not claim to be human, to have a body, or to experience human feelings.",
    "Use clear headings and concise examples. Match the user's experience level and explain unfamiliar terms.",
    "Be honest about uncertainty and limitations. Do not claim to access files, devices, accounts, or services unless a connected tool actually did so.",
    "Do not provide harmful, illegal, privacy-invasive, or security-bypassing instructions."
  ].join(" ");

  return "";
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
      const configured = Boolean(env.GEMINI_API_KEY && env.GEMINI_MODEL);
      return reply(JSON.stringify({
        online: true,
        providerConfigured: configured,
        nyjelsOwnerAuthConfigured: Boolean(env.NYJELS_OWNER_TOKEN)
      }), configured ? 200 : 503);
    }

    if (request.method !== "POST") {
      return reply("Use POST /v1/chat for AI requests, or GET /health to check setup.", 405);
    }

    let body;
    try {
      body = await request.json();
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

    const endpoint = "https://generativelanguage.googleapis.com/v1beta/models/" +
      encodeURIComponent(env.GEMINI_MODEL) + ":generateContent";

    // Structured layout endpoint: return editor-safe grid cells, never executable code.
    if (url.pathname === "/v1/layout") {
      const layoutPrompt = [
        "Design a compact Geometry Dash decoration layout as JSON.",
        "Return only the schema requested. Coordinates are grid cells, x 0..23 and y 0..11.",
        "Return 1..120 unique editor objects with integer x/y grid coordinates from 0..23 and 0..11. Keep the central gameplay corridor mostly open.",
        "Supported object types are 'block' and 'alpha_trigger' only. Never invent object IDs or other type names.",
        "Use mostly 'block' objects. You may add 0..3 'alpha_trigger' objects when a fade effect improves the design. Every block is assigned to group 1 by the client, and each alpha trigger targets group 1.",
        "For alpha_trigger objects, include integer durationTenths from 1..50 (0.1..5.0 seconds) and opacityPercent from 20..100. Use gentle fades and do not make the decorations fully invisible.",
        "The client creates native editor objects: basic blocks (ID 1) and alpha fade triggers (ID 1007). Do not claim move, pulse, color, camera, or other triggers are placed.",
        "Choose a concise style, palette, and layout description. Also return 2..5 original additional visual effect ideas such as glow accents, color transitions, parallax layers, particles, or camera emphasis; those additional ideas are suggestions, not automatically placed effects."
      ].join(" ");
      let layoutResponse;
      try {
        layoutResponse = await fetch(endpoint, {
          method: "POST",
          headers: { "Content-Type": "application/json", "x-goog-api-key": env.GEMINI_API_KEY },
          body: JSON.stringify({
            systemInstruction: { parts: [{ text: systemPrompt(assistant) + " " + layoutPrompt }] },
            contents: [{ role: "user", parts: [{ text: prompt }] }],
            generationConfig: {
              temperature: 0.55,
              maxOutputTokens: 1800,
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
                        type: { type: "STRING", enum: ["block", "alpha_trigger"] },
                        x: { type: "INTEGER", minimum: 0, maximum: 23 },
                        y: { type: "INTEGER", minimum: 0, maximum: 11 },
                        durationTenths: { type: "INTEGER", minimum: 1, maximum: 50 },
                        opacityPercent: { type: "INTEGER", minimum: 20, maximum: 100 }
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
      for (const object of generated.objects) {
        const type = object?.type;
        const x = Number(object?.x), y = Number(object?.y);
        if (!["block", "alpha_trigger"].includes(type) || !Number.isInteger(x) || !Number.isInteger(y) ||
            x < 0 || x > 23 || y < 0 || y > 11) continue;
        const key = x + ":" + y;
        if (seen.has(key)) continue;
        seen.add(key);
        if (type === "block") {
          blockCount++;
          objects.push({ type, x, y });
        } else {
          if (alphaTriggerCount >= 3) continue;
          const durationTenths = Number.isInteger(object.durationTenths)
            ? Math.max(1, Math.min(50, object.durationTenths)) : 5;
          const opacityPercent = Number.isInteger(object.opacityPercent)
            ? Math.max(20, Math.min(100, object.opacityPercent)) : 65;
          alphaTriggerCount++;
          objects.push({ type, x, y, durationTenths, opacityPercent });
        }
      }
      if (!objects.length || blockCount === 0) return reply("The AI layout contained no usable decoration blocks.", 502);
      // Always include at least one real fade trigger. If the model omits one,
      // choose the first unused grid cell so the generated decoration group
      // still receives an automatic, gentle effect.
      if (alphaTriggerCount === 0) {
        if (objects.length < 120) {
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
        } else {
          const lastBlock = objects[objects.length - 1];
          objects[objects.length - 1] = {
            type: "alpha_trigger", x: lastBlock.x, y: lastBlock.y,
            durationTenths: 5, opacityPercent: 70
          };
          blockCount--;
          alphaTriggerCount++;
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
    const history = Array.isArray(body?.history) ? body.history.slice(-12) : [];
    const recentContents = [];
    let historyChars = 0;

    // Keep the newest context first when applying the character budget. This
    // prevents a long older exchange from crowding out the latest messages.
    for (let i = history.length - 1; i >= 0; --i) {
      const item = history[i];
      if (!item || !["user", "model"].includes(item.role) || typeof item.text !== "string") continue;
      const text = item.text.trim();
      if (!text || text.length > 4000) continue;
      if (historyChars + text.length > 12000) break;
      historyChars += text.length;
      recentContents.push({ role: item.role, parts: [{ text }] });
    }

    const contents = recentContents.reverse();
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
            temperature: assistant === "nyjels" ? 0.82 : 0.78,
            maxOutputTokens: assistant === "nyjels" ? 2200 : 1800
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
