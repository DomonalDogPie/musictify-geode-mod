#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/Geode.hpp>

class MusicPlayerPopup : public geode::Popup<> {
protected:
    bool setup() override;
    void onClose(cocos2d::CCObject*) override;

    void refreshList();
    void refreshControls();

    void onPlayStop(cocos2d::CCObject*);
    void onPrev(cocos2d::CCObject*);
    void onNext(cocos2d::CCObject*);
    void onFiles(cocos2d::CCObject*);
    void onGuidelines(cocos2d::CCObject*);
    void onTrackInfo(cocos2d::CCObject* sender);
    void onPlayTrack(cocos2d::CCObject* sender);

    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    cocos2d::CCLabelBMFont* m_nowLabel = nullptr;
    cocos2d::CCMenu* m_listMenu = nullptr;
    geode::ScrollLayer* m_scroll = nullptr;
    CCMenuItemSpriteExtra* m_playStopBtn = nullptr;
    cocos2d::CCLabelBMFont* m_playStopLabel = nullptr;
    cocos2d::CCSprite* m_playStopBg = nullptr;

public:
    static MusicPlayerPopup* create();
};
