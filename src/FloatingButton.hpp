#pragma once
#include <Geode/Geode.hpp>

class FloatingMusicButton : public cocos2d::CCLayer {
protected:
    bool init() override;
    void registerWithTouchDispatcher() override;

    bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
    void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

    void applySavedPosition();
    void savePosition();
    void clampToScreen();
    bool hitTest(cocos2d::CCTouch* touch);
    void updateVisual(bool pressed);
    void tick(float dt);

    cocos2d::CCDrawNode* m_circle = nullptr;
    cocos2d::CCLabelBMFont* m_label = nullptr;
    cocos2d::CCSprite* m_customIcon = nullptr;
    std::string m_customIconPath;
    cocos2d::CCLayerColor* m_hitDebug = nullptr; // unused
    bool m_dragging = false;
    bool m_tracking = false;
    cocos2d::CCPoint m_touchStartWorld;
    cocos2d::CCPoint m_startPos;
    float m_radius = 27.f;

public:
    static FloatingMusicButton* create();
    static void ensureInParent(cocos2d::CCNode* parent, int z = 999);
};
