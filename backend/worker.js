/**
 * Musictify AI backend — Cloudflare Worker
 *
 * Required Worker secrets:
 *   GEMINI_API_KEY  (set with: npx wrangler secret put GEMINI_API_KEY)
 *
 * Required Worker variables:
 *   GEMINI_MODEL    (choose a currently available Gemini model in your account)
 *
 * Nyjels is intentionally fail-closed until a real, server-verifiable
 * Geometry Dash account identity flow is implemented. Do NOT replace this
 * with a username sent by the mod or a secret embedded in the .geode file.
 */
const corsHeaders = {
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "POST, OPTIONS",
  "Access-Control-Allow-Headers": "Content-Type",
  "Content-Type": "text/plain; charset=utf-8",
  "Cache-Control": "no-store",
};

function reply(message, status = 200) {
  return new Response(message, { status, headers: corsHeaders });
}

function systemPrompt(assistant) {
  if (assistant === "rotedlodpo") {
    return [
      "You are Rotedlodpo AI, the free Geometry Dash building assistant inside the Musictify Geode mod.",
      "Help with Geometry Dash level layouts, decoration concepts, color palettes, visual themes, and editor workflows.",
      "Give practical, clear, creative advice. Never claim you have placed objects in the game.",
      "Do not output executable code or instructions to modify the game process.",
      "If asked to generate a layout, describe its structure in an organized, editor-friendly way.",
    ].join(" ");
  }
  return "";
}

export default {
  async fetch(request, env) {
    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: corsHeaders });
    }
    if (request.method !== "POST") return reply("Use POST for AI requests.", 405);

    let body;
    try {
      body = await request.json();
    } catch {
      return reply("The request body must be valid JSON.", 400);
    }

    const assistant = body?.assistant;
    const prompt = typeof body?.prompt === "string" ? body.prompt.trim() : "";

    if (!["rotedlodpo", "nyjels"].includes(assistant)) {
      return reply("Unknown assistant.", 400);
    }
    if (!prompt) return reply("Please enter a prompt.", 400);
    if (prompt.length > 4000) {
      return reply("This request is too long. Please keep it under 4,000 characters.", 413);
    }

    // Security boundary: never grant Nyjels based on a client-supplied username.
    // A verified account assertion and server-side verifier must be added first.
    if (assistant === "nyjels") {
      return reply(
        "Nyjels AI is not enabled yet: secure owner verification has not been implemented.",
        403
      );
    }

    if (!env.GEMINI_API_KEY || !env.GEMINI_MODEL) {
      return reply("The backend is not configured yet. Ask the project administrator to finish setup.", 503);
    }

    const endpoint =
      "https://generativelanguage.googleapis.com/v1beta/models/" +
      encodeURIComponent(env.GEMINI_MODEL) +
      ":generateContent";

    let upstream;
    try {
      upstream = await fetch(endpoint, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "x-goog-api-key": env.GEMINI_API_KEY,
        },
        body: JSON.stringify({
          systemInstruction: {
            parts: [{ text: systemPrompt(assistant) }],
          },
          contents: [{ role: "user", parts: [{ text: prompt }] }],
          generationConfig: {
            temperature: 0.7,
            maxOutputTokens: 1200,
          },
        }),
      });
    } catch {
      return reply("Could not reach the AI provider. Please try again later.", 502);
    }

    if (!upstream.ok) {
      // Do not forward provider response bodies: they may contain account or configuration details.
      return reply("The AI provider rejected the request. Check backend configuration and free-tier quota.", 502);
    }

    let data;
    try {
      data = await upstream.json();
    } catch {
      return reply("The AI provider returned an unreadable response.", 502);
    }

    const text = data?.candidates?.[0]?.content?.parts
      ?.map((part) => (typeof part.text === "string" ? part.text : ""))
      .join("")
      .trim();

    if (!text) return reply("The AI did not return a text answer. Please try a different prompt.", 502);
    return reply(text);
  },
};
