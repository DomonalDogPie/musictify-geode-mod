#pragma once

#include <string>
#include <vector>

namespace musictify::ai {

struct GridCell {
    int x = 0;
    int y = 0;
};

struct DecorationPlan {
    std::string style;
    std::string palette;
    std::string layout;
    std::vector<std::string> suggestions;
    std::vector<std::string> effects;
    std::vector<GridCell> cells;
    std::string summary;
};

class OfflineBuilder {
public:
    static DecorationPlan generate(std::string const& prompt);
};

} // namespace musictify::ai
