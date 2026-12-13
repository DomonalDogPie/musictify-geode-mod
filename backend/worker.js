/**
 * Musictify AI backend — Cloudflare Worker
 *
 * Required Worker secrets:
 *   GEMINI_API_KEY
 * Required Worker variables:
 *   GEMINI_MODEL
 *
 * Nyjels stays fail-closed until a trusted, server-verifiable owner
 * identity flow exists. A client-supplied username or phrase is not proof.
 */
const corsHeaders = {
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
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
      "You are Rotedlodpo AI, the Geometry Dash building assistant inside the Musictify Geode mod.",
      "Help with Geometry Dash level layouts, decoration concepts, color palettes, visual themes, and editor workflows.",
      "Give practical, clear, creative advice. Never claim you have placed objects in the game.",
      "Do not output executable code or instructions to modify the game process.",
      "When asked to design a layout, describe its structure in an organized, editor-friendly way.",
    ].join(" ");
  }
  return "";
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);

    if (request.method === "OPTIONS") {
      return new Response(null, { status: 204, headers: corsHeaders });
    }

    // Support both the Worker root URL used by older mod builds and the
    // documented /v1/chat route used by newer configurations.
    if (url.pathname !== "/" && url.pathname !== "/v1/chat" && url.pathname !== "/health") {
      return reply("Not found. Use POST /v1/chat for AI requests.", 404);
    }

    if (request.method === "GET" && url.pathname === "/health") {
      const configured = Boolean(env.GEMINI_API_KEY && env.GEMINI_MODEL);
      return reply(configured ? "Musictify AI backend is configured." : "Musictify AI backend is online but not configured.", configured ? 200 : 503);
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

    if (!["rotedlodpo", "nyjels"].includes(assistant)) {
      return reply("Unknown assistant.", 400);
    }
    if (!prompt) return reply("Please enter a prompt.", 400);
    if (prompt.length > 4000) {
      return reply("This request is too long. Please keep it under 4,000 characters.", 413);
    }

    // Security boundary: never grant Nyjels based on a client-supplied name
    // or activation phrase. Add a real server-side identity verifier first.
    if (assistant === "nyjels") {
      return reply(
        "Nyjels AI is not enabled yet: secure owner verification has not been implemented.",
        403
      );
    }

    if (!env.GEMINI_API_KEY || !env.GEMINI_MODEL) {
      return reply("The backend is online but not configured. A project administrator must configure its private AI secret and model.", 503);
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
      return reply("The AI provider rejected the request. Check the backend model setting and account quota.", 502);
    }

    let data;
    try {
      data = await upstream.json();
    } catch {
      return reply("The AI provider returned an unreadable response.", 502);
    }

    const answer = data?.candidates?.[0]?.content?.parts
      ?.map((part) => (typeof part.text === "string" ? part.text : ""))
      .join("")
      .trim();

    if (!answer) return reply("The AI did not return a text answer. Please try a different prompt.", 502);
    return reply(answer);
  },
};
