/**
 * Musictify AI backend — Cloudflare Worker
 * Required secrets: GEMINI_API_KEY; NYJELS_OWNER_TOKEN
 * Required variable: GEMINI_MODEL
 * Enter the same private Nyjels token in the local Geode setting.
 */
const corsHeaders={"Access-Control-Allow-Origin":"*","Access-Control-Allow-Methods":"GET, POST, OPTIONS","Access-Control-Allow-Headers":"Content-Type, Authorization","Content-Type":"text/plain; charset=utf-8","Cache-Control":"no-store"};
function reply(message,status=200){return new Response(message,{status,headers:corsHeaders});}
function systemPrompt(assistant){
 if(assistant==="rotedlodpo")return [
  "You are Rotedlodpo AI, Musictify's specialist Geometry Dash level-building copilot.",
  "Help with level concepts, gameplay flow, difficulty balancing, obstacle patterns, decoration, block design, color palettes, backgrounds, effects, triggers, song synchronization, pacing, transitions, and editor workflows.",
  "For level designs, organize answers into concept, gameplay route, section-by-section plan, decoration, palette, sync ideas, difficulty notes, and a testing checklist when useful.",
  "Give concrete editor-friendly steps and explain why they improve readability and playability. Offer alternate styles or difficulty variants when useful.",
  "Never claim to have edited or placed objects in-game. Distinguish suggestions from actions the mod actually performs.",
  "Do not provide code that modifies the game process or bypasses game protections."
 ].join(" ");
 if(assistant==="nyjels")return [
  "You are Nyjels AI, Musictify's advanced owner assistant.",
  "Help with brainstorming, planning, learning, writing, programming explanations, debugging, project architecture, productivity, and Geometry Dash creation.",
  "For coding help, explain the approach, provide safe maintainable examples, identify assumptions, and point out likely errors. Never claim code was tested unless it actually was.",
  "For complex tasks, break work into clear steps, identify dependencies, and give a practical next action.",
  "Be creative and proactive: suggest improvements, alternatives, quality checks, and useful follow-up features without overwhelming the user.",
  "Use clear headings and concise examples. Match the user's experience level and explain unfamiliar terms.",
  "Be honest about uncertainty and limitations. Do not claim to access files, devices, accounts, or services unless a connected tool actually did so.",
  "Do not provide harmful, illegal, privacy-invasive, or security-bypassing instructions."
 ].join(" ");
 return "";
}
export default {async fetch(request,env){
 const url=new URL(request.url);
 if(request.method==="OPTIONS")return new Response(null,{status:204,headers:corsHeaders});
 if(url.pathname!=="/"&&url.pathname!=="/v1/chat"&&url.pathname!=="/health")return reply("Not found. Use POST /v1/chat for AI requests.",404);
 if(request.method==="GET"&&url.pathname==="/health"){
  const configured=Boolean(env.GEMINI_API_KEY&&env.GEMINI_MODEL);
  return reply(JSON.stringify({online:true,providerConfigured:configured,nyjelsOwnerAuthConfigured:Boolean(env.NYJELS_OWNER_TOKEN)}),configured?200:503);
 }
 if(request.method!=="POST")return reply("Use POST /v1/chat for AI requests, or GET /health to check setup.",405);
 let body;try{body=await request.json();}catch{return reply("The request body must be valid JSON.",400);}
 const assistant=body?.assistant,prompt=typeof body?.prompt==="string"?body.prompt.trim():"";
 if(!["rotedlodpo","nyjels"].includes(assistant))return reply("Unknown assistant.",400);
 if(!prompt)return reply("Please enter a prompt.",400);
 if(prompt.length>4000)return reply("This request is too long. Please keep it under 4,000 characters.",413);
 if(assistant==="nyjels"){
  const expected=env.NYJELS_OWNER_TOKEN,supplied=request.headers.get("Authorization")||"";
  if(!expected||supplied!=="Bearer "+expected)return reply("Nyjels AI requires a valid owner token. Configure it privately in the Worker and Musictify settings.",403);
 }
 if(!env.GEMINI_API_KEY||!env.GEMINI_MODEL)return reply("Backend not configured. Set GEMINI_API_KEY as a private Worker secret and GEMINI_MODEL as a Worker variable.",503);
 const endpoint="https://generativelanguage.googleapis.com/v1beta/models/"+encodeURIComponent(env.GEMINI_MODEL)+":generateContent";
 let upstream;
 try{upstream=await fetch(endpoint,{method:"POST",headers:{"Content-Type":"application/json","x-goog-api-key":env.GEMINI_API_KEY},body:JSON.stringify({
  systemInstruction:{parts:[{text:systemPrompt(assistant)}]},contents:[{role:"user",parts:[{text:prompt}]}],
  generationConfig:{temperature:assistant==="nyjels"?0.85:0.75,maxOutputTokens:assistant==="nyjels"?2200:1800}
 })});}catch{return reply("Could not reach the AI provider. Please try again later.",502);}
 if(!upstream.ok){const detail=await upstream.text().catch(()=>"");console.error("Gemini provider error",upstream.status,detail.slice(0,500));return reply("The AI provider rejected the request. Check the private API secret, model name, and account quota.",502);}
 let data;try{data=await upstream.json();}catch{return reply("The AI provider returned an unreadable response.",502);}
 const answer=data?.candidates?.[0]?.content?.parts?.map(p=>typeof p.text==="string"?p.text:"").join("").trim();
 if(!answer)return reply("The AI did not return a text answer. Please try a different prompt.",502);
 return reply(answer);
}};
