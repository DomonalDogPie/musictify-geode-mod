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

    plan.summary = "Offline layout generated. Applying it places basic block objects; add colors and detail in the editor.";
    return plan;
}

} // namespace musictify::ai
