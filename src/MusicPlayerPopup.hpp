#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/Geode.hpp>

class MusicPlayerPopup : public geode::Popup {
protected:
    bool init() override;
    void onClose(cocos2d::CCObject* sender) override;

    void refreshList(std::string const& filter = "");
    void refreshControls();
    void refreshNowPlaying();
    void applyTheme();
    void onTheme(cocos2d::CCObject*);
    void onLeaderboard(cocos2d::CCObject*);\n    void onAIStudio(cocos2d::CCObject*);

    void onPlayStop(cocos2d::CCObject*);
    void onPrev(cocos2d::CCObject*);
    void onNext(cocos2d::CCObject*);
    void onFiles(cocos2d::CCObject*);
    void onGuidelines(cocos2d::CCObject*);
    void onTrackInfo(cocos2d::CCObject* sender);
    void onPlayTrack(cocos2d::CCObject* sender);
    void onRemoveTrack(cocos2d::CCObject* sender);
    void onSearch(cocos2d::CCObject*);
    void onDownload(cocos2d::CCObject*);

    cocos2d::CCLayerColor* m_panel = nullptr;
    cocos2d::CCLayerColor* m_accent = nullptr;
    cocos2d::CCLayerColor* m_nowBg = nullptr;
    cocos2d::CCLayerColor* m_listBg = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_nowLabel = nullptr;
    cocos2d::CCLabelBMFont* m_subLabel = nullptr;
    cocos2d::CCMenu* m_listMenu = nullptr;
    geode::ScrollLayer* m_scroll = nullptr;
    CCMenuItemSpriteExtra* m_playStopBtn = nullptr;
    geode::TextInput* m_searchInput = nullptr;
    std::string m_filter;

public:
    static MusicPlayerPopup* create();
    void doDownloadFromUrl(std::string const& url, std::string const& nameHint);
};
