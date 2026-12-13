#include "AIChatPopup.hpp"
#include "AIBuilder.hpp"

#include <Geode/ui/GeodeUI.hpp>
#include <fmt/format.h>
#include <algorithm>

using namespace geode::prelude;

AIChatPopup* AIChatPopup::create() {
    auto ret = new AIChatPopup();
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

    auto title = CCLabelBMFont::create("MUSICTIFY AI", "goldFont.fnt");
    title->setScale(0.62f);
    title->setColor({90, 175, 255});
    title->setPosition({size.width / 2.f, size.height - 25.f});
    m_mainLayer->addChild(title);

    auto subtitle = CCLabelBMFont::create("Offline builder preview", "chatFont.fnt");
    subtitle->setScale(0.38f);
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

    auto resultTitle = CCLabelBMFont::create("BUILDER SUGGESTION", "chatFont.fnt");
    resultTitle->setAnchorPoint({0.f, 0.5f});
    resultTitle->setScale(0.40f);
    resultTitle->setColor({90, 200, 145});
    resultTitle->setPosition({20.f, size.height - 111.f});
    m_mainLayer->addChild(resultTitle);

    m_resultLabel = CCLabelBMFont::create("Tell the assistant what kind of level you want, then tap Generate.", "chatFont.fnt");
    m_resultLabel->setAnchorPoint({0.f, 1.f});
    m_resultLabel->setScale(0.42f);
    m_resultLabel->setColor({225, 230, 240});
    m_resultLabel->setPosition({20.f, size.height - 128.f});
    m_resultLabel->limitLabelWidth(size.width - 42.f, 0.42f, 0.1f);
    m_mainLayer->addChild(m_resultLabel);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    auto sprite = ButtonSprite::create("Generate", "bigFont.fnt", "GJ_button_01.png", 0.8f);
    sprite->setScale(0.58f);
    auto generate = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(AIChatPopup::onGenerate));
    generate->setPosition({size.width / 2.f, 25.f});
    menu->addChild(generate);

    return true;
}

void AIChatPopup::onGenerate(CCObject*) {
    if (!m_promptInput || !m_resultLabel) return;

    auto plan = musictify::ai::OfflineBuilder::generate(m_promptInput->getString());
    std::string result = fmt::format(
        "Style: {}\nPalette: {}\nLayout: {}\n\nIdeas:\n",
        plan.style, plan.palette, plan.layout
    );
    for (auto const& suggestion : plan.suggestions) {
        result += "- " + suggestion + "\n";
    }
    result += "\n" + plan.summary;

    m_resultLabel->setString(result.c_str());
    m_resultLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 42.f, 0.42f, 0.1f);
}
