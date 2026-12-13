#include "AIStudioPopup.hpp"
#include <Geode/Geode.hpp>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    constexpr ccColor4B CHAT_BG = {22, 23, 29, 255};
    constexpr ccColor4B USER_BUBBLE = {48, 68, 91, 255};
    constexpr ccColor4B AI_BUBBLE = {43, 46, 55, 255};

    void addChatText(CCNode* parent, const char* value, CCPoint position,
                     float scale, ccColor3B color, float maxWidth = 0.f) {
        auto label = CCLabelBMFont::create(value, "chatFont.fnt");
        if (!label) return;
        label->setAnchorPoint({0.f, 1.f});
        label->setPosition(position);
        label->setScale(scale);
        label->setColor(color);
        if (maxWidth > 0.f) label->setWidth(maxWidth / scale);
        parent->addChild(label);
    }

    void addBubble(CCNode* parent, CCPoint position, CCSize bubbleSize,
                   ccColor4B color, const char* text, ccColor3B textColor) {
        auto bubble = CCLayerColor::create(color, bubbleSize);
        bubble->setAnchorPoint({0.f, 1.f});
        bubble->setPosition(position);
        parent->addChild(bubble);
        addChatText(bubble, text, {10.f, bubbleSize.height - 8.f}, 0.39f, textColor,
                    bubbleSize.width - 20.f);
    }
}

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
    if (!Popup::init(360.f, 270.f)) return false;
    this->setTitle("Musictify AI");
    auto size = m_mainLayer->getContentSize();

    // ChatGPT-style conversation area.
    auto chatPanel = CCLayerColor::create(CHAT_BG, {size.width - 24.f, 142.f});
    chatPanel->setPosition({12.f, 76.f});
    m_mainLayer->addChild(chatPanel, 0, 10);

    auto modelLabel = CCLabelBMFont::create("ROT E D L O D P O  AI  ·  FREE", "chatFont.fnt");
    modelLabel->setScale(0.42f);
    modelLabel->setColor({145, 220, 180});
    modelLabel->setAnchorPoint({0.f, 0.5f});
    modelLabel->setPosition({20.f, size.height - 42.f});
    m_mainLayer->addChild(modelLabel);

    addBubble(chatPanel, {8.f, 134.f}, {chatPanel->getContentSize().width - 16.f, 58.f},
        AI_BUBBLE,
        "Hi! I'm Rotedlodpo AI. Tell me what kind of Geometry Dash level you want to create.",
        {235, 237, 242});

    addChatText(chatPanel, "I can help plan layouts, decorations and themes.", {16.f, 62.f},
        0.37f, {185, 190, 202}, chatPanel->getContentSize().width - 32.f);

    auto input = TextInput::create(size.width - 112.f, "Message Musictify AI...", "chatFont.fnt");
    input->setID("ai-design-prompt");
    input->setPosition({size.width / 2.f - 43.f, 49.f});
    m_mainLayer->addChild(input);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    auto sendSprite = ButtonSprite::create("Send", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    sendSprite->setScale(0.55f);
    auto sendButton = CCMenuItemSpriteExtra::create(sendSprite, this,
        menu_selector(AIStudioPopup::onRotedlodpo));
    sendButton->setPosition({size.width - 48.f, 49.f});
    menu->addChild(sendButton);

    auto freeSprite = ButtonSprite::create("Rotedlodpo AI", "bigFont.fnt", "GJ_button_02.png", 0.7f);
    freeSprite->setScale(0.43f);
    auto freeButton = CCMenuItemSpriteExtra::create(freeSprite, this,
        menu_selector(AIStudioPopup::onRotedlodpo));
    freeButton->setPosition({size.width / 2.f - 70.f, 19.f});
    menu->addChild(freeButton);

    auto ownerSprite = ButtonSprite::create("Nyjels AI  ·  OWNER", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    ownerSprite->setScale(0.43f);
    auto ownerButton = CCMenuItemSpriteExtra::create(ownerSprite, this,
        menu_selector(AIStudioPopup::onNyjels));
    ownerButton->setPosition({size.width / 2.f + 75.f, 19.f});
    menu->addChild(ownerButton);

    addChatText(m_mainLayer, "Chats are prototypes; AI service is not connected yet.",
        {14.f, 5.f}, 0.30f, {155, 158, 168}, size.width - 28.f);
    return true;
}

void AIStudioPopup::onRotedlodpo(CCObject*) {
    auto input = typeinfo_cast<TextInput*>(m_mainLayer->getChildByID("ai-design-prompt"));
    auto prompt = input ? input->getString() : "";
    if (prompt.empty()) {
        FLAlertLayer::create("Musictify AI", "Type a level idea first, then press Send.", "OK")->show();
        return;
    }

    auto panel = m_mainLayer->getChildByTag(10);
    if (!panel) return;

    // Replace the previous reply with the newest conversation response.
    if (auto oldReply = panel->getChildByID("ai-latest-reply")) {
        oldReply->removeFromParentAndCleanup(true);
    }

    auto reply = CCLayerColor::create(AI_BUBBLE, {panel->getContentSize().width - 16.f, 57.f});
    reply->setPosition({8.f, 8.f});
    reply->setID("ai-latest-reply");
    panel->addChild(reply);

    auto safePrompt = prompt;
    auto response = fmt::format(
        "Design plan for: {}\nLayout: build a readable route with varied platform heights and safe transitions.\nDecor: match block details, hazards and background shapes to one theme.\nNote: this is a sample plan, not real AI generation or editor object placement yet.",
        safePrompt
    );
    addChatText(reply, response.c_str(), {9.f, 49.f}, 0.31f, {235, 237, 242},
        reply->getContentSize().width - 18.f);
    if (input) input->setString("");
}

void AIStudioPopup::onNyjels(CCObject*) {
    FLAlertLayer::create("Nyjels AI - Owner only",
        "Nyjels AI is reserved for the owner (DominalDogPie). Secure Geometry Dash account verification and the real AI service still need to be connected.",
        "OK")->show();
}
