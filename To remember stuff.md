# To remember stuff

> Documentation-only project notes. This Markdown file is not source code and is not referenced by CMake, the mod manifest, or the Cloudflare Worker. It does not run and is not loaded by the mod.

Last updated: 2026-12-13

## Project

- Repository: `DomonalDogPie/musictify-geode-mod`
- Working branch: `development/redesign-v4.0.0`
- Project: Musictify Geometry Dash Geode mod with Nyjels AI backend.
- Worker URL: `https://musictify-geode-mod.nyjelone.workers.dev`
- Health endpoint: `https://musictify-geode-mod.nyjelone.workers.dev/health`
- The user handles Cloudflare deployment. Never ask them to paste API keys, owner tokens, or other secrets into chat.

## Important working rules

1. Work on one major task at a time. Finish Task 1 before moving to the next task.
2. Fetch the latest file and its current SHA from GitHub before every edit.
3. Do not claim code was changed, deployed, built, or tested unless that action actually happened.
4. A successful GitHub Actions build is not the same as an in-game runtime test.
5. The user plans to test everything at the end; defer requests for in-game testing until the planned final test stage.
6. Do not invent Geode/Cocos API signatures or Geometry Dash object IDs. Verify support before implementing.
7. Preserve authentication protections. A username alone is not trusted proof of account identity.
8. Keep secrets out of this file, source commits, logs, and chat.

## Completed code changes

| Area | Commit | Notes |
|---|---|---|
| AI popup ambient visuals | `a58e86479867ba8b5b13b54f24a596fb54f91e45` | Added layered ambient particle effects; respects the animated-backgrounds setting. |
| Music player themes | `4082c9311d8bf36ae516256f8d79e067c97a3ffd` | Added neon, ice, and gold palettes. |
| Theme documentation | `16d7f3098740cb10d38c163c131dfca887c82f42` | Documented expanded player themes in mod metadata. |
| Worker health diagnostics | `32326037954b71cfe8e65af9dd57f88d661fc896` | Added non-secret health/configuration status fields. |
| Health endpoint documentation | `0af2628eb3bdab3da23b65cceeff3267dee7c86d` | Documented the Worker health endpoint. |
| Prevent duplicate layout requests | `3399ff2727cf6f808ec2a745c329fc8b79577436`, `0fa372421724d744fe1deb75420ae66ad030c6d0` | Added request-state handling for layout requests. |
| Prevent overlapping chat/layout requests | `008101e2b6d6a2f625001ea55dc79eff3080ce3f`, `ca3624b9382e1fcb07200b92c6e952e73cf2c9d1` | Prevents overlapping AI chat and layout requests and manages button states. |
| Worker request validation | `2faf72a8c909ab982a078e185098f954fc4b15e7` | Limits request body size and validates JSON object input. |
| Expanded editor object placement | `fde1f34154d7275663fcd8004696fc1dd1bdbe5f` | Expanded the AI layout object catalog. |
| Accurate placement result reporting | `2a5a960724e480ad63a6089d77e0ae9fb67218f5` | Reports failed object placements more accurately. |
| Server layout catalog and validation | `792a8542953b58fd6d89fb66788aa638357d0168` | Updated layout prompt, response schema, allowlist, and validation. |

Builds reported successful for the completed Geode build commits above include Actions runs:
- `49114362635`
- `49114607895`
- `49114615123`
- `49114969074`
- `49115004082`
- `49115327293`
- `49115329446`
- `49115556127`
- `49115552973`
- `49115573603`
- `49116315018`
- `49116329770`
- `49116362860`

Actions run links for the Task 1 editor-placement changes:
- https://github.com/DomonalDogPie/musictify-geode-mod/actions/runs/49116315018
- https://github.com/DomonalDogPie/musictify-geode-mod/actions/runs/49116329770
- https://github.com/DomonalDogPie/musictify-geode-mod/actions/runs/49116362860

## Task 1 — Advanced AI editor placement

Implementation is coded and the related CI builds passed. In-game verification is still deferred until final testing.

Client-side object catalog currently recorded:
- Block: 1
- Spike: 8
- Yellow pad: 35
- Yellow orb: 36
- Blue pad: 67
- Blue orb: 84
- Pink pad: 140
- Pink orb: 141
- Decorative spikes: 18, 19, 20, 21
- Decorative gears: 85, 86, 87
- Clouds: 129, 130, 131
- Pulsing star/circle/diamond: 54, 51, 53
- Brick: 116
- Metal block: 175
- Alpha trigger: 1007

Generated non-trigger objects are assigned to a reserved group for fade targeting. The client validates object types and coordinates, checks the target area, and reports placement failures.

## Task 2 — Advanced decorations and effects (current task)

Latest known commit:
- `160c7d99068dc42fa66e98b247934938f07ba60b`
- File: `backend/worker.js`
- Message: `Improve AI decoration composition and staged fade planning`

This Worker prompt update asks for:
- Layered decoration compositions rather than random scatter.
- A readable central gameplay corridor.
- Several decoration families when suitable.
- Anchor motifs, supporting repeats, and sparse transition accents.
- One to three alpha-fade trigger objects at progression points.
- Gentle fade timing and opacity planning.

Important limitation: alpha fades are the only effect currently described as automatically placed. Glow, color transitions, parallax, particles, and camera emphasis are suggestions only until real supported editor implementation is verified. Do not claim those effects are implemented.

The Worker change at commit `160c7d9...` was not yet deployed by the user, and no new build result was confirmed for that Worker-only change.

Remaining Task 2 work:
1. Inspect and verify Geode SDK/editor APIs and supported trigger objects before adding more automatic effects.
2. Implement additional effects only when their IDs and behavior are verified.
3. Improve effect timing and combinations.
4. Keep client feedback accurate about what was actually placed.
5. Document supported effects after implementation.
6. Defer in-game verification to final testing.

## Remaining major tasks

1. **Advanced decorations and effects** — in progress.
2. **Menu customization improvements** — partial; 10 themes are currently recorded: ocean, purple, sunset, forest, midnight, rose, neon, ice, gold, monochrome.
3. **Secure account authentication** — pending. The desired accounts are `DomonalDogPie` and `rotedlodpo`. Do not trust usernames alone. Keep `NYJELS_OWNER_TOKEN` protection until a trusted identity verification method is implemented.
4. **Final build and compatibility testing** — pending; includes final in-game testing after the code work is complete.

AI voice responses were explicitly removed from the task list at the user's request. Do not count AI voice as pending work.

## Worker health information

The user previously supplied a health response showing:
- `online: true`
- `providerConfigured: true`
- `apiKeyConfigured: true`
- `modelConfigured: true`
- `nyjelsOwnerAuthConfigured: true`
- `rotedlodpoModel: gemini-3.8-flash`
- `nyjelsModel: gemini-4-neon`

This was the status at the time it was checked, not a guarantee of current status or successful live Gemini requests. The health endpoint does not prove in-game integration, account ownership, or runtime compatibility.

## Next action

Continue Task 2. Inspect the current `src/AIChatPopup.cpp`, relevant Geode SDK headers/API documentation, and current Worker code before making changes. Fetch the latest GitHub versions and SHAs first. Do not move to Task 3 until Task 2 implementation is complete to the extent possible and the user agrees to proceed.


### Task 2 updates added on 2026-12-13

- Worker commit `ebe41b6c910d43009d137c4e3c203cc1f38adf05` (`backend/worker.js`): improved actionable manual effect blueprints and fixed the layout-cap fallback so the Worker reserves a slot for an alpha trigger instead of replacing a real decoration object. Layout response remains capped at 120 objects.
- Documentation commit `895eb1ff2515940f5d1363d4de5380ffce71b400` (`backend/README.md`): documents that alpha fade is the only automatically configured effect trigger; other effect blueprints are manual setup suggestions.
- Actions runs observed for these commits:
  - `49118132184` for `ebe41b6c...` — in progress at last check.
  - `49118141236` for `895eb1ff...` — in progress at last check.
- These commits do not complete Task 2. Additional automatic editor effects beyond alpha fade still require verified object IDs, SDK fields, and implementation. Do not label Task 2 complete until implementation and appropriate checks are finished.
- Latest known Worker SHA after these changes: `e4b406e28320b898a4f1f293bfcc8f9771c4164d`.
- Latest known README SHA after these changes: `121f16919590f403a1c1f9b828945b16bb03544c`.
