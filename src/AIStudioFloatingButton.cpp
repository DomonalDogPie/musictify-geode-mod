#include "AIStudioFloatingButton.hpp"
#include "AIStudioPopup.hpp"
#include <algorithm>

using namespace geode::prelude;

AIStudioFloatingButton* AIStudioFloatingButton::create() {
    auto ret = new AIStudioFloatingButton();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool AIStudioFloatingButton::init() {
    if (!CCLayer::init()) return false;
    setContentSize({m_size, m_size});
    setAnchorPoint({0.5f, 0.5f});
    setTouchEnabled(true);
    setTouchMode(kCCTouchesOneByOne);
    setTouchPriority(-510);
    auto bg = CCLayerColor::create({105, 45, 190, 235}, m_size, m_size);
    bg->setPosition({0, 0});
    addChild(bg);
    auto label = CCLabelBMFont::create("AI", "bigFont.fnt");
    label->setScale(0.55f);
    label->setPosition({m_size / 2.f, m_size / 2.f});
    addChild(label);
    float x = Mod::get()->getSavedValue<float>("ai-studio-btn-x", CCDirector::get()->getWinSize().width - 32.f);
    float y = Mod::get()->getSavedValue<float>("ai-studio-btn-y", 115.f);
    setPosition({x, y});
    clampToScreen();
    return true;
}

void AIStudioFloatingButton::registerWithTouchDispatcher() {
    CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -510, true);
}
bool AIStudioFloatingButton::hitTest(CCTouch* t) {
    auto p = convertToNodeSpace(t->getLocation());
    float half = m_size / 2.f;\n    return p.x >= -half && p.y >= -half && p.x <= half && p.y <= half;
}
void AIStudioFloatingButton::clampToScreen() {
    auto s = CCDirector::get()->getWinSize();
    setPosition({std::clamp(getPositionX(), m_size / 2.f, s.width - m_size / 2.f),
                 std::clamp(getPositionY(), m_size / 2.f, s.height - m_size / 2.f)});
}
bool AIStudioFloatingButton::ccTouchBegan(CCTouch* t, CCEvent*) {
    if (!isVisible() || !hitTest(t)) return false;
    m_tracking = true; m_dragging = false;
    m_touchStart = t->getLocation(); m_startPos = getPosition();
    return true;
}
void AIStudioFloatingButton::ccTouchMoved(CCTouch* t, CCEvent*) {
    if (!m_tracking) return;
    auto p = t->getLocation();
    float dx = p.x - m_touchStart.x, dy = p.y - m_touchStart.y;
    if (dx * dx + dy * dy > 36.f) m_dragging = true;
    if (m_dragging) { setPosition({m_startPos.x + dx, m_startPos.y + dy}); clampToScreen(); }
}
void AIStudioFloatingButton::ccTouchEnded(CCTouch*, CCEvent*) {
    if (!m_tracking) return;
    m_tracking = false;
    if (m_dragging) {
        Mod::get()->setSavedValue("ai-studio-btn-x", getPositionX());
        Mod::get()->setSavedValue("ai-studio-btn-y", getPositionY());
        m_dragging = false;
        return;
    }
    auto popup = AIStudioPopup::create();
    if (popup) popup->show();
}
void AIStudioFloatingButton::ccTouchCancelled(CCTouch*, CCEvent*) {
    m_tracking = false; m_dragging = false;
}
void AIStudioFloatingButton::ensureInParent(CCNode* parent, int z) {
    if (!parent || parent->getChildByID("musictify-ai-studio-floating-btn"_spr)) return;
    auto btn = create();
    if (!btn) return;
    btn->setID("musictify-ai-studio-floating-btn"_spr);
    parent->addChild(btn, z);
}
