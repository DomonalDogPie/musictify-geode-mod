#pragma once

#include <string>
#include <vector>

// Offline starter for Musictify's level-building assistant.
// This creates suggestions only; it does not place editor objects.
namespace musictify::ai {

struct DecorationPlan {
    std::string style;
    std::string palette;
    std::string layout;
    std::vector<std::string> suggestions;
    std::string summary;
};

class OfflineBuilder {
public:
    static DecorationPlan generate(std::string const& prompt);
};

} // namespace musictify::ai
