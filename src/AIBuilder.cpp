#include "AIBuilder.hpp"

#include <algorithm>
#include <cctype>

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

} // namespace

DecorationPlan OfflineBuilder::generate(std::string const& prompt) {
    auto request = lower(prompt);
    DecorationPlan plan;

    if (request.empty()) {
        plan.style = "Starter";
        plan.palette = "Blue, cyan, and white";
        plan.layout = "Balanced horizontal layout";
        plan.summary = "Try describing a theme, such as neon, nature, space, or fire.";
        plan.suggestions = {
            "Choose one main theme and keep it consistent.",
            "Use a bright accent color against a darker background.",
            "Repeat small details to make the design feel connected."
        };
        return plan;
    }

    if (has(request, "space") || has(request, "galaxy") || has(request, "cosmic")) {
        plan.style = "Cosmic";
        plan.palette = "Deep blue, violet, cyan, and white";
        plan.suggestions = {
            "Use a dark background with small star-like details.",
            "Place larger planet or ring motifs as focal points.",
            "Add thin cyan highlights around important shapes."
        };
    } else if (has(request, "nature") || has(request, "forest") || has(request, "plant")) {
        plan.style = "Nature";
        plan.palette = "Forest green, lime, warm yellow, and brown";
        plan.suggestions = {
            "Build the main shapes from layered leaf-like patterns.",
            "Use brighter green details to guide the player's eye.",
            "Vary decoration size so the scene does not look repetitive."
        };
    } else if (has(request, "fire") || has(request, "lava") || has(request, "volcano")) {
        plan.style = "Lava";
        plan.palette = "Charcoal, red, orange, and yellow";
        plan.suggestions = {
            "Keep the background dark for strong contrast.",
            "Use orange and yellow as small highlights.",
            "Repeat angular patterns to suggest heat and motion."
        };
    } else if (has(request, "neon") || has(request, "cyber") || has(request, "tech")) {
        plan.style = "Neon";
        plan.palette = "Black, electric blue, cyan, and magenta";
        plan.suggestions = {
            "Use clean geometric frames and glowing-looking accents.",
            "Repeat a small set of shapes for a consistent tech style.",
            "Reserve magenta for a few important focal details."
        };
    } else {
        plan.style = "Custom";
        plan.palette = "Choose one dark base and two accent colors";
        plan.suggestions = {
            "Pick one clear visual theme before adding details.",
            "Use a repeated shape or motif to connect the section.",
            "Keep the gameplay path visually clear and uncluttered."
        };
    }

    plan.layout = "A simple three-part section: opening, focal point, and exit";
    plan.summary = "Offline suggestion generated from your description. Review it and adjust it in the editor.";
    return plan;
}

} // namespace musictify::ai
