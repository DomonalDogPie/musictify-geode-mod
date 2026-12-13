#include "AIStudioPopup.hpp"
#include <Geode/Geode.hpp>
#include <fmt/format.h>

using namespace geode::prelude;

AIStudioPopup* AIStudioPopup::create() {
    auto ret = new AIStudioPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool AIStudioPopup::init() {
    if (!Popup::init(360.f, 250.f)) return false;
    this->setTitle("Musictify AI Design Studio");
    auto size = m_mainLayer->getContentSize();

    auto intro = CCLabelBMFont::create("Describe your Geometry Dash level idea", "chatFont.fnt");
    intro->setScale(0.48f);
    intro->setPosition({size.width / 2.f, size.height - 42.f});
    m_mainLayer->addChild(intro);

    auto input = TextInput::create(size.width - 44.f, "e.g. purple neon demon level...", "chatFont.fnt");
    input->setID("ai-design-prompt");
    input->setPosition({size.width / 2.f, size.height - 78.f});
    m_mainLayer->addChild(input);

    auto freeTitle = CCLabelBMFont::create("Rotedlodpo AI  |  FREE", "bigFont.fnt");
    freeTitle->setScale(0.48f);
    freeTitle->setColor({130, 235, 170});
    freeTitle->setPosition({size.width / 2.f, size.height - 120.f});
    m_mainLayer->addChild(freeTitle);

    auto freeInfo = CCLabelBMFont::create("Layouts, decorations, blocks and themes", "chatFont.fnt");
    freeInfo->setScale(0.42f);
    freeInfo->setPosition({size.width / 2.f, size.height - 140.f});
    m_mainLayer->addChild(freeInfo);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    m_mainLayer->addChild(menu);
    auto freeSpr = ButtonSprite::create("Create design brief", "bigFont.fnt", "GJ_button_01.png", 0.75f);
    freeSpr->setScale(0.58f);
    auto freeBtn = CCMenuItemSpriteExtra::create(freeSpr, this, menu_selector(AIStudioPopup::onRotedlodpo));
    freeBtn->setPosition({size.width / 2.f, size.height - 174.f});
    menu->addChild(freeBtn);

    auto ownerTitle = CCLabelBMFont::create("Nyjels AI  |  OWNER ONLY", "bigFont.fnt");
    ownerTitle->setScale(0.45f);
    ownerTitle->setColor({190, 145, 255});
    ownerTitle->setPosition({size.width / 2.f, 48.f});
    m_mainLayer->addChild(ownerTitle);

    auto ownerInfo = CCLabelBMFont::create("Full designs, camera effects, particles and more", "chatFont.fnt");
    ownerInfo->setScale(0.36f);
    ownerInfo->setPosition({size.width / 2.f, 30.f});
    m_mainLayer->addChild(ownerInfo);

    auto ownerSpr = ButtonSprite::create("Nyjels AI (locked)", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    ownerSpr->setScale(0.48f);
    auto ownerBtn = CCMenuItemSpriteExtra::create(ownerSpr, this, menu_selector(AIStudioPopup::onNyjels));
    ownerBtn->setPosition({size.width / 2.f, 10.f});
    menu->addChild(ownerBtn);
    return true;
}

void AIStudioPopup::onRotedlodpo(CCObject*) {
    auto input = typeinfo_cast<TextInput*>(m_mainLayer->getChildByID("ai-design-prompt"));
    auto prompt = input ? input->getString() : "";
    if (prompt.empty()) {
        FLAlertLayer::create("Rotedlodpo AI", "Type a level idea first.", "OK")->show();
        return;
    }
    auto report = fmt::format(
        "DESIGN BRIEF (prototype)\n\nIdea: {}\n\nLayout: create a clear gameplay route with varied platform heights and safe transitions.\nDecorations: use matching block details, spikes, gears, portals and background structures.\nTheme: choose a consistent palette and glow style.\n\nThis prototype organizes your idea; it does not call an AI service or place objects in the editor yet.",
        prompt
    );
    FLAlertLayer::create("Rotedlodpo AI", report.c_str(), "OK")->show();
}

void AIStudioPopup::onNyjels(CCObject*) {
    FLAlertLayer::create("Nyjels AI - Owner locked",
        "Owner: DominalDogPie\n\nNyjels AI is reserved for the owner. The numeric Geometry Dash account ID and secure owner verification still need to be configured. Advanced AI generation is not connected yet.",
        "OK")->show();
}
