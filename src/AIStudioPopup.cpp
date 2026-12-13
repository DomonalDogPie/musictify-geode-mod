#include "AIStudioPopup.hpp"
#include <Geode/Geode.hpp>
#include <algorithm>
#include <fmt/format.h>

using namespace geode::prelude;

namespace {
    constexpr ccColor4B CHAT_BG = {22, 23, 29, 255};
    constexpr ccColor4B USER_BUBBLE = {48, 68, 91, 255};
    constexpr ccColor4B AI_BUBBLE = {43, 46, 55, 255};
    constexpr int CHAT_PANEL_TAG = 10;
    constexpr size_t MAX_VISIBLE_MESSAGES = 4;

    void addLabel(CCNode* parent, const char* value, CCPoint position,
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

    auto modelLabel = CCLabelBMFont::create("ROT E D L O D P O  AI  ·  FREE", "chatFont.fnt");
    modelLabel->setScale(0.42f);
    modelLabel->setColor({145, 220, 180});
    modelLabel->setAnchorPoint({0.f, 0.5f});
    modelLabel->setPosition({18.f, size.height - 42.f});
    m_mainLayer->addChild(modelLabel);

    auto chatPanel = CCLayerColor::create(CHAT_BG, {size.width - 24.f, 142.f});
    chatPanel->setPosition({12.f, 76.f});
    chatPanel->setTag(CHAT_PANEL_TAG);
    m_mainLayer->addChild(chatPanel);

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

    auto ownerSprite = ButtonSprite::create("Nyjels AI · OWNER", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    ownerSprite->setScale(0.43f);
    auto ownerButton = CCMenuItemSpriteExtra::create(ownerSprite, this,
        menu_selector(AIStudioPopup::onNyjels));
    ownerButton->setPosition({size.width / 2.f + 75.f, 19.f});
    menu->addChild(ownerButton);

    auto clearSprite = ButtonSprite::create("Clear", "bigFont.fnt", "GJ_button_04.png", 0.6f);
    clearSprite->setScale(0.38f);
    auto clearButton = CCMenuItemSpriteExtra::create(clearSprite, this,
        menu_selector(AIStudioPopup::onClearChat));
    clearButton->setPosition({size.width - 43.f, size.height - 42.f});
    menu->addChild(clearButton);

    addLabel(m_mainLayer, "Local demo chat · AI service not connected",
        {14.f, 5.f}, 0.30f, {155, 158, 168}, size.width - 28.f);

    m_messages.clear();
    m_messages.push_back({
        "Hi! I'm Rotedlodpo AI. Describe your Geometry Dash level idea and I'll help plan it.",
        false
    });
    refreshChat();
    return true;
}

void AIStudioPopup::addMessage(std::string const& text, bool fromUser) {
    m_messages.push_back({text, fromUser});
    refreshChat();
}

void AIStudioPopup::refreshChat() {
    auto panel = m_mainLayer->getChildByTag(CHAT_PANEL_TAG);
    if (!panel) return;
    panel->removeAllChildrenWithCleanup(true);

    size_t start = m_messages.size() > MAX_VISIBLE_MESSAGES
        ? m_messages.size() - MAX_VISIBLE_MESSAGES : 0;
    size_t visibleCount = m_messages.size() - start;
    auto panelSize = panel->getContentSize();

    for (size_t i = 0; i < visibleCount; ++i) {
        auto const& message = m_messages[start + i];
        float bubbleWidth = panelSize.width - 28.f;
        float bubbleHeight = 29.f;
        float x = message.fromUser ? panelSize.width - bubbleWidth - 7.f : 7.f;
        float y = panelSize.height - 7.f - (static_cast<float>(i) + 1.f) * 33.f;

        auto bubble = CCLayerColor::create(
            message.fromUser ? USER_BUBBLE : AI_BUBBLE,
            {bubbleWidth, bubbleHeight}
        );
        bubble->setPosition({x, y});
        panel->addChild(bubble);

        addLabel(bubble, message.text.c_str(), {7.f, bubbleHeight - 5.f},
            0.31f, {235, 237, 242}, bubbleWidth - 14.f);
    }
}

void AIStudioPopup::onRotedlodpo(CCObject*) {
    auto input = typeinfo_cast<TextInput*>(m_mainLayer->getChildByID("ai-design-prompt"));
    auto prompt = input ? input->getString() : "";
    if (prompt.empty()) {
        FLAlertLayer::create("Musictify AI", "Write a message first, then press Send.", "OK")->show();
        return;
    }

    // Add the user's message to the conversation rather than replacing the last reply.
    addMessage(prompt, true);

    // This is deliberately an offline helper response. A real model requires a secure
    // remote service; never put private API keys inside a distributed Geode mod.
    std::string response = fmt::format(
        "Here's a starter plan for '{}': use a clear gameplay route, vary platform heights, "
        "keep hazards readable, and choose one matching decoration palette. Add background "
        "details and effects gradually so the gameplay stays clear. This is a local sample, "
        "not a response from a connected AI model yet.",
        prompt
    );
    addMessage(response, false);

    if (input) input->setString("");
}

void AIStudioPopup::onClearChat(CCObject*) {
    m_messages.clear();
    m_messages.push_back({
        "New chat started! Tell me the Geometry Dash level you want to design.",
        false
    });
    refreshChat();
}

void AIStudioPopup::onNyjels(CCObject*) {
    FLAlertLayer::create("Nyjels AI - Owner only",
        "Nyjels AI is intended for the owner, DominalDogPie. Secure account verification "
        "and a private AI backend have not been configured, so owner-only access is not "
        "securely enforced yet. The advanced AI tools are not connected.",
        "OK")->show();
}
