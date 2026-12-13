#pragma once
#include <Geode/Geode.hpp>

class AIStudioFloatingButton : public cocos2d::CCLayer {
protected:
    bool init() override;
    void registerWithTouchDispatcher() override;
    bool ccTouchBegan(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchMoved(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchEnded(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void ccTouchCancelled(cocos2d::CCTouch*, cocos2d::CCEvent*) override;
    void clampToScreen();
    bool hitTest(cocos2d::CCTouch*);
    bool m_tracking = false;
    bool m_dragging = false;
    cocos2d::CCPoint m_touchStart;
    cocos2d::CCPoint m_startPos;
    float m_size = 46.f;
public:
    static AIStudioFloatingButton* create();
    static void ensureInParent(cocos2d::CCNode*, int z = 1100);
};
