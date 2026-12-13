#include "AIBuilder.hpp"

#include <algorithm>
#include <cctype>
#include <initializer_list>

namespace musictify::ai {
namespace {

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool has(std::string const& text, char const* word) {
    return text.find(word) != std::string::npos;
}

void parsePattern(DecorationPlan& plan, std::initializer_list<char const*> rows) {
    int y = 0;
    for (auto row : rows) {
        for (int x = 0; row[x] != '\0'; ++x) {
            if (row[x] == '#') plan.cells.push_back({x, y});
        }
        ++y;
    }
}

} // namespace

DecorationPlan OfflineBuilder::generate(std::string const& prompt) {
    auto request = lower(prompt);
    DecorationPlan plan;

    if (request.empty()) {
        plan.style = "Starter";
        plan.palette = "Blue, cyan, and white";
        plan.layout = "A compact platform with two raised side details";
        plan.summary = "Offline plan ready. In the editor, choose Place Layout to add a small block pattern.";
        plan.suggestions = {
            "Choose one main theme and keep it consistent.",
            "Use a bright accent color against a darker background.",
            "Keep the gameplay path visually clear."
        };
        parsePattern(plan, {
            "#########",
            "#.......#",
            "#.......#",
            "##.....##",
            ".........",
            "###...###"
        });
        return plan;
    }

    if (has(request, "space") || has(request, "galaxy") || has(request, "cosmic")) {
        plan.style = "Cosmic";
        plan.palette = "Deep blue, violet, cyan, and white";
        plan.layout = "A floating frame with a central opening";
        plan.suggestions = {
            "Use a dark background with small star-like details.",
            "Keep the center open to protect the gameplay route.",
            "Use the outer frame as a visual focal point."
        };
        parsePattern(plan, {
            "..#####..",
            ".#.....#.",
            "#.......#",
            "#.......#",
            ".#.....#.",
            "..#####.."
        });
    } else if (has(request, "nature") || has(request, "forest") || has(request, "plant")) {
        plan.style = "Nature";
        plan.palette = "Forest green, lime, warm yellow, and brown";
        plan.layout = "A layered arch with a clear center";
        plan.suggestions = {
            "Use layered shapes to suggest leaves and branches.",
            "Keep the middle open for the player path.",
            "Vary decoration in later sections for a natural feel."
        };
        parsePattern(plan, {
            "...###...",
            "..#...#..",
            ".#.....#.",
            "#.......#",
            "#.......#",
            "##.....##"
        });
    } else if (has(request, "fire") || has(request, "lava") || has(request, "volcano")) {
        plan.style = "Lava";
        plan.palette = "Charcoal, red, orange, and yellow";
        plan.layout = "A stepped silhouette with a low base";
        plan.suggestions = {
            "Keep the background dark for strong contrast.",
            "Use stepped shapes to create an energetic silhouette.",
            "Avoid filling the central gameplay lane."
        };
        parsePattern(plan, {
            "#.......#",
            "##.....##",
            ".##...##.",
            "..##.##..",
            "...###...",
            "#########"
        });
    } else if (has(request, "neon") || has(request, "cyber") || has(request, "tech")) {
        plan.style = "Neon";
        plan.palette = "Black, electric blue, cyan, and magenta";
        plan.layout = "A clean geometric frame with corner accents";
        plan.suggestions = {
            "Use clean geometric frames and repeated motifs.",
            "Keep the central area open and readable.",
            "Reserve accent colors for a few focal details."
        };
        parsePattern(plan, {
            "#########",
            "#.......#",
            "#..#.#..#",
            "#.......#",
            "#..#.#..#",
            "#########"
        });
    } else if (has(request, "underwater") || has(request, "ocean") || has(request, "sea")) {
        plan.style = "Underwater";
        plan.palette = "Deep teal, ocean blue, aqua, and pearl white";
        plan.layout = "A coral-like arch framing an open center";
        plan.suggestions = {
            "Use curved-looking stepped silhouettes to suggest coral and reefs.",
            "Layer teal and blue shades to create depth.",
            "Keep the center lane open and use bubbles as sparse accents."
        };
        parsePattern(plan, {
            "..##...##",
            ".#..#.#..",
            "#.......#",
            ".#.....#.",
            "..#...#..",
            "###...###"
        });
    } else if (has(request, "castle") || has(request, "medieval") || has(request, "fortress")) {
        plan.style = "Castle";
        plan.palette = "Stone gray, midnight blue, gold, and muted red";
        plan.layout = "A symmetrical battlement with two towers";
        plan.suggestions = {
            "Build a strong silhouette with towers and stepped battlements.",
            "Use gold sparingly for windows or important details.",
            "Vary tower heights between sections to avoid repetition."
        };
        parsePattern(plan, {
            "#..###..#",
            "#..#.#..#",
            "#########",
            "##.....##",
            "##.....##",
            "#########"
        });
    } else if (has(request, "machine") || has(request, "mechanical") || has(request, "factory")) {
        plan.style = "Mechanical";
        plan.palette = "Gunmetal gray, steel blue, orange, and white";
        plan.layout = "A layered industrial frame with central supports";
        plan.suggestions = {
            "Repeat rectangular forms to create an engineered look.",
            "Use orange as a warning accent rather than a full fill.",
            "Keep moving hazards visually distinct from decoration."
        };
        parsePattern(plan, {
            "#########",
            "#..#.#..#",
            "#..#.#..#",
            "#########",
            "..#...#..",
            "#########"
        });
    } else if (has(request, "haunted") || has(request, "horror") || has(request, "spooky")) {
        plan.style = "Haunted";
        plan.palette = "Charcoal, muted violet, ghostly cyan, and pale gray";
        plan.layout = "An uneven broken arch with a clear central passage";
        plan.suggestions = {
            "Use asymmetry and broken silhouettes to create an eerie mood.",
            "Reserve pale accents for focal points.",
            "Keep gameplay hazards readable against the dark background."
        };
        parsePattern(plan, {
            "#.......#",
            "##.....#.",
            ".#.....##",
            "..#...#..",
            "...#.#...",
            "##.....##"
        });
    } else {
        plan.style = "Custom";
        plan.palette = "Choose one dark base and two accent colors";
        plan.layout = "A simple platform with two raised supports";
        plan.suggestions = {
            "Pick one clear visual theme before adding details.",
            "Use a repeated shape or motif to connect the section.",
            "Keep the gameplay path visually clear and uncluttered."
        };
        parsePattern(plan, {
            ".........",
            "#.......#",
            "#.......#",
            "#.......#",
            "#########",
            "........."
        });
    }

    // These are actionable editor effect recipes, not automatically placed triggers.
    if (plan.style == "Cosmic") {
        plan.effects = {
            "Glow accents: highlight the frame corners with cyan and violet.",
            "Color pulse: alternate deep blue and violet over 2-3 seconds.",
            "Parallax: place sparse star decorations on a slower background layer.",
            "Atmosphere: use a restrained bloom/glow look around focal objects."
        };
    } else if (plan.style == "Neon" || plan.style == "Mechanical") {
        plan.effects = {
            "Neon pulse: gently pulse cyan highlights rather than the whole screen.",
            "Color transition: shift between electric blue and magenta at section changes.",
            "Rhythm accents: synchronize short flashes to strong beats.",
            "Depth: use darker, slower-moving background decoration."
        };
    } else if (plan.style == "Lava") {
        plan.effects = {
            "Heat shimmer: use subtle orange-red movement in background decoration.",
            "Warning pulse: pulse small lava accents on strong beats.",
            "Color transition: move from deep red to orange near section peaks."
        };
    } else if (plan.style == "Underwater" || plan.style == "Nature") {
        plan.effects = {
            "Ambient particles: scatter a few bubbles or drifting motes away from the gameplay path.",
            "Soft pulse: slowly brighten aqua or leaf accents.",
            "Parallax: move distant background layers more slowly than foreground decoration."
        };
    } else if (plan.style == "Haunted") {
        plan.effects = {
            "Atmosphere: use a low-intensity violet haze behind the decoration.",
            "Flicker: add occasional, brief pale-cyan light changes.",
            "Depth: separate silhouettes into slow and static background layers."
        };
    } else {
        plan.effects = {
            "Glow accents: highlight a few important decoration pieces.",
            "Color pulse: use a slow accent-color pulse at section transitions.",
            "Parallax: keep background movement subtle so gameplay stays readable."
        };
    }
    plan.summary = "Offline layout generated. Applying it places basic block objects. The effect ideas below are editor setup recipes, not automatically placed triggers.";
    return plan;
}

} // namespace musictify::ai
