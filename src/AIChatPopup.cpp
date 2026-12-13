#include "AIChatPopup.hpp"
#include "AIBuilder.hpp"

#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <fmt/format.h>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

AIChatPopup* AIChatPopup::create(LevelEditorLayer* editorLayer) {
    auto ret = new AIChatPopup();
    ret->m_editorLayer = editorLayer;
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool AIChatPopup::init() {
    auto win = CCDirector::get()->getWinSize();
    float width = std::clamp(win.width - 30.f, 290.f, 390.f);
    float height = std::clamp(win.height - 40.f, 230.f, 300.f);
    if (!Popup::init(width, height)) return false;

    if (m_title) m_title->setVisible(false);

    auto size = m_mainLayer->getContentSize();
    auto bg = CCLayerColor::create({17, 19, 27, 250}, size.width - 12.f, size.height - 12.f);
    bg->setPosition({6.f, 6.f});
    m_mainLayer->addChild(bg, -1);

    auto title = CCLabelBMFont::create("MUSICTIFY AI BUILDER", "goldFont.fnt");
    title->setScale(0.58f);
    title->setColor({90, 175, 255});
    title->setPosition({size.width / 2.f, size.height - 25.f});
    m_mainLayer->addChild(title);

    auto subtitleText = m_editorLayer
        ? "Offline layout generator - editor mode"
        : "Offline builder preview - suggestions only";
    auto subtitle = CCLabelBMFont::create(subtitleText, "chatFont.fnt");
    subtitle->setScale(0.36f);
    subtitle->setColor({165, 175, 190});
    subtitle->setPosition({size.width / 2.f, size.height - 43.f});
    m_mainLayer->addChild(subtitle);

    auto promptBg = CCLayerColor::create({38, 42, 54, 255}, size.width - 34.f, 30.f);
    promptBg->setPosition({17.f, size.height - 88.f});
    m_mainLayer->addChild(promptBg);

    m_promptInput = geode::TextInput::create(size.width - 54.f, "Describe a theme: neon, space, lava...", "chatFont.fnt");
    m_promptInput->setPosition({size.width / 2.f, size.height - 73.f});
    m_promptInput->setScale(0.78f);
    m_mainLayer->addChild(m_promptInput);

    auto resultTitle = CCLabelBMFont::create("BUILDER PLAN", "chatFont.fnt");
    resultTitle->setAnchorPoint({0.f, 0.5f});
    resultTitle->setScale(0.40f);
    resultTitle->setColor({90, 200, 145});
    resultTitle->setPosition({20.f, size.height - 111.f});
    m_mainLayer->addChild(resultTitle);

    m_resultLabel = CCLabelBMFont::create(
        "Describe a theme and tap Generate.\nIn editor mode, you can then place a small block layout.",
        "chatFont.fnt"
    );
    m_resultLabel->setAnchorPoint({0.f, 1.f});
    m_resultLabel->setScale(0.40f);
    m_resultLabel->setColor({225, 230, 240});
    m_resultLabel->setPosition({20.f, size.height - 128.f});
    m_resultLabel->limitLabelWidth(size.width - 42.f, 0.40f, 0.1f);
    m_mainLayer->addChild(m_resultLabel);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    auto generateSprite = ButtonSprite::create("Generate", "bigFont.fnt", "GJ_button_01.png", 0.8f);
    generateSprite->setScale(0.55f);
    auto generate = CCMenuItemSpriteExtra::create(generateSprite, this, menu_selector(AIChatPopup::onGenerate));
    generate->setPosition(m_editorLayer ? CCPoint(size.width / 2.f - 57.f, 25.f) : CCPoint(size.width / 2.f, 25.f));
    menu->addChild(generate);

    if (m_editorLayer) {
        auto applySprite = ButtonSprite::create("Place Layout", "bigFont.fnt", "GJ_button_05.png", 0.8f);
        applySprite->setScale(0.48f);
        auto apply = CCMenuItemSpriteExtra::create(applySprite, this, menu_selector(AIChatPopup::onApplyLayout));
        apply->setPosition({size.width / 2.f + 65.f, 25.f});
        menu->addChild(apply);
    }

    return true;
}

void AIChatPopup::onGenerate(CCObject*) {
    if (!m_promptInput || !m_resultLabel) return;

    auto plan = musictify::ai::OfflineBuilder::generate(m_promptInput->getString());
    m_hasGeneratedPlan = !plan.cells.empty();

    std::string result = fmt::format(
        "Style: {}\nPalette: {}\nLayout: {}\n\nIdeas:\n",
        plan.style, plan.palette, plan.layout
    );
    for (auto const& suggestion : plan.suggestions) {
        result += "- " + suggestion + "\n";
    }
    result += fmt::format("\n{}\nBlocks in layout: {}", plan.summary, plan.cells.size());

    m_resultLabel->setString(result.c_str());
    m_resultLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 42.f, 0.40f, 0.1f);
}

void AIChatPopup::onApplyLayout(CCObject*) {
    if (!m_editorLayer || !m_resultLabel) return;

    auto plan = musictify::ai::OfflineBuilder::generate(
        m_promptInput ? m_promptInput->getString() : std::string{}
    );
    if (plan.cells.empty() || !m_editorLayer->m_objects) {
        m_resultLabel->setString("This plan has no valid objects to place.");
        return;
    }

    // Find a clear patch near the start of the level rather than stacking
    // generated blocks on top of existing objects.
    constexpr float grid = 30.f;
    constexpr float baseY = 150.f;
    float baseX = 180.f;
    bool foundSpace = false;

    for (int attempt = 0; attempt < 12 && !foundSpace; ++attempt) {
        foundSpace = true;
        for (auto const& cell : plan.cells) {
            CCPoint candidate{
                baseX + static_cast<float>(cell.x) * grid,
                baseY + static_cast<float>(cell.y) * grid
            };

            for (unsigned int i = 0; i < m_editorLayer->m_objects->count(); ++i) {
                auto existing = typeinfo_cast<GameObject*>(m_editorLayer->m_objects->objectAtIndex(i));
                if (!existing) continue;
                auto p = existing->getPosition();
                if (std::fabs(p.x - candidate.x) < 27.f && std::fabs(p.y - candidate.y) < 27.f) {
                    foundSpace = false;
                    break;
                }
            }
            if (!foundSpace) break;
        }
        if (!foundSpace) baseX += 360.f;
    }

    if (!foundSpace) {
        m_resultLabel->setString("I couldn't find a clear area near the start. Move to an open section and try again.");
        return;
    }

    // There is no arbitrary 40-object ceiling here. The editor receives every
    // object in the generated plan; practical limits are the plan size and device memory.
    // Object ID 1 is the standard full block. Passing noUndo=false asks the
    // editor to track the operation in its undo history.
    int placed = 0;
    for (auto const& cell : plan.cells) {
        auto position = CCPoint{
            baseX + static_cast<float>(cell.x) * grid,
            baseY + static_cast<float>(cell.y) * grid
        };

        auto object = m_editorLayer->createObject(1, position, false);
        if (!object) continue;

        m_editorLayer->m_objects->addObject(object);
        ++placed;
    }

    m_editorLayer->updateOptions();

    auto message = fmt::format(
        "Placed {} basic blocks for the {} layout. The pattern is near the start of the level. "
        "Use Undo to remove the generated layout. Blocks are uncolored, so customize them in the editor.",
        placed, plan.style
    );
    m_resultLabel->setString(message.c_str());
    m_resultLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 42.f, 0.40f, 0.1f);
}
