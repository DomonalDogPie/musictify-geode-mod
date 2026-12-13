#pragma once

#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/Geode.hpp>

class LevelEditorLayer;

class AIChatPopup : public geode::Popup {
protected:
    bool init() override;
    void onGenerate(cocos2d::CCObject* sender);
    void onApplyLayout(cocos2d::CCObject* sender);

    geode::TextInput* m_promptInput = nullptr;
    cocos2d::CCLabelBMFont* m_resultLabel = nullptr;
    LevelEditorLayer* m_editorLayer = nullptr;
    bool m_hasGeneratedPlan = false;

public:
    static AIChatPopup* create(LevelEditorLayer* editorLayer = nullptr);
};
