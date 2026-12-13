#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <string>
#include <utility>
#include <vector>

class LevelEditorLayer;

class AIChatPopup : public geode::Popup {
protected:
    bool init() override;
    void onGenerate(cocos2d::CCObject* sender);
    void onApplyLayout(cocos2d::CCObject* sender);
    void onSettings(cocos2d::CCObject* sender);
    void onSwitchAssistant(cocos2d::CCObject* sender);
    void setResponseText(std::string const& text);

    geode::TextInput* m_promptInput = nullptr;
    cocos2d::CCLabelBMFont* m_resultLabel = nullptr;
    geode::ScrollLayer* m_responseScroll = nullptr;
    CCMenuItemSpriteExtra* m_generateButton = nullptr;
    CCMenuItemSpriteExtra* m_assistantButton = nullptr;
    CCMenuItemSpriteExtra* m_applyButton = nullptr;
    bool m_layoutRequestInProgress = false;
    bool m_chatRequestInProgress = false;
    LevelEditorLayer* m_editorLayer = nullptr;
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_aiRequest;
    bool m_nyjelsSelected = false;
    std::vector<std::pair<std::string, std::string>> m_history;

public:
    static AIChatPopup* create(LevelEditorLayer* editorLayer = nullptr);
};
