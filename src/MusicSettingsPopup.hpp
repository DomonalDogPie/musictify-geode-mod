#pragma once
#include <Geode/ui/Popup.hpp>\n#include <Geode/ui/TextInput.hpp>
#include <Geode/Geode.hpp>

class MusicSettingsPopup : public geode::Popup {
protected:
    bool init() override;
    void setTheme(std::string const& theme);
    void onToggleAutoPlay(cocos2d::CCObject*);
    void onApplyCustom(cocos2d::CCObject*);
    void onSearchTheme(cocos2d::CCObject*);\n    void onChooseBackground(cocos2d::CCObject*);
    cocos2d::CCLabelBMFont* m_autoLabel = nullptr;
    geode::TextInput* m_nameInput = nullptr;
    geode::TextInput* m_colorInput = nullptr;
    geode::TextInput* m_searchInput = nullptr;
public:
    static MusicSettingsPopup* create();
    static void open();
    static cocos2d::ccColor4B backgroundColor();
    static cocos2d::ccColor4B accentColor();
    static cocos2d::ccColor4B panelColor();
};
