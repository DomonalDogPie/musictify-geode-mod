#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/Geode.hpp>

// First in-game AI interface. This version uses the offline builder only.
class AIChatPopup : public geode::Popup {
protected:
    bool init() override;
    void onGenerate(cocos2d::CCObject* sender);

    geode::TextInput* m_promptInput = nullptr;
    cocos2d::CCLabelBMFont* m_resultLabel = nullptr;

public:
    static AIChatPopup* create();
};
