#pragma once
#include <Geode/ui/Popup.hpp>

class ThemeSettingsPopup : public geode::Popup {
protected:
    bool init() override;
    void chooseTheme(cocos2d::CCObject* sender);
    void createCustomTheme(cocos2d::CCObject*);
    void searchThemes(cocos2d::CCObject*);
    void chooseBackground(cocos2d::CCObject*);
    void clearBackground(cocos2d::CCObject*);
public:
    static ThemeSettingsPopup* create();
};
