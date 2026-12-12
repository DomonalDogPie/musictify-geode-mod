#include "FloatingButton.hpp"
#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include <vector>
#include <cmath>
#include <algorithm>
#include <string>

using namespace geode::prelude;

static constexpr char const* kPosX = "floating-btn-x";
static constexpr char const* kPosY = "floating-btn-y";
static constexpr char const* kPosSet = "floating-btn-pos-set";

FloatingMusicButton* FloatingMusicButton::create() {
    auto ret = new FloatingMusicButton();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool FloatingMusicButton::init() {
    if (!CCLayer::init()) return false;

    this->setContentSize({m_radius * 2.f, m_radius * 2.f});
    this->setAnchorPoint({0.5f, 0.5f});
    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    // High priority so we can catch taps on the button; we only claim when hit.
    this->setTouchPriority(-500);

    m_circle = CCDrawNode::create();
    this->addChild(m_circle);
    updateVisual(false);

    m_label = CCLabelBMFont::create("\xE2\x99\xAA", "bigFont.fnt"); // ♪
    m_label->setScale(0.78f);
    m_label->setOpacity(215);
    m_label->setPosition({m_radius, m_radius + 1.f});
    this->addChild(m_label);
    m_customIconPath = Mod::get()->getSavedValue<std::string>("floating-icon-path", "");
    if (!m_customIconPath.empty()) {
        m_customIcon = CCSprite::create(m_customIconPath.c_str());
        if (m_customIcon) { m_customIcon->setPosition({m_radius, m_radius}); m_customIcon->setScale(std::min(1.f, 34.f / std::max(1.f, m_customIcon->getContentSize().width))); m_customIcon->setOpacity(175); this->addChild(m_customIcon, 2); m_label->setVisible(false); }
    }

    applySavedPosition();
    this->schedule(schedule_selector(FloatingMusicButton::tick), 0.1f);

    return true;
}

void FloatingMusicButton::registerWithTouchDispatcher() {
    // Register as targeted delegate. Priority matters for editor/gameplay.
    CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -500, true);
}

void FloatingMusicButton::applySavedPosition() {
    auto winSize = CCDirector::get()->getWinSize();
    bool has = Mod::get()->getSavedValue<bool>(kPosSet);
    if (has) {
        float x = Mod::get()->getSavedValue<float>(kPosX);
        float y = Mod::get()->getSavedValue<float>(kPosY);
        this->setPosition({x, y});
        clampToScreen();
    } else {
        // Default: bottom-right-ish, above menus
        this->setPosition({winSize.width - 30.f, 90.f});
        clampToScreen();
    }
}

void FloatingMusicButton::clampToScreen() {
    auto winSize = CCDirector::get()->getWinSize();
    float x = this->getPositionX();
    float y = this->getPositionY();
    float pad = m_radius + 4.f;
    if (x < pad) x = pad;
    if (y < pad) y = pad;
    if (x > winSize.width - pad) x = winSize.width - pad;
    if (y > winSize.height - pad) y = winSize.height - pad;
    this->setPosition({x, y});
}

void FloatingMusicButton::savePosition() {
    Mod::get()->setSavedValue(kPosSet, true);
    Mod::get()->setSavedValue(kPosX, this->getPositionX());
    Mod::get()->setSavedValue(kPosY, this->getPositionY());
}

void FloatingMusicButton::updateVisual(bool pressed) {
    if (!m_circle) return;
    m_circle->clear();

    constexpr int segments = 48;
    std::vector<CCPoint> verts;
    verts.reserve(segments);
    for (int i = 0; i < segments; ++i) {
        float a = (float)i / (float)segments * 6.28318530718f;
        verts.emplace_back(cosf(a) * m_radius + m_radius, sinf(a) * m_radius + m_radius);
    }

    // Blue when normal, brighter when pressed. Slight green tint when music is playing.
    auto& mgr = MusicManager::get();
    bool playing = mgr.isPlaying();
    ccColor4F fill;
    if (playing) {
        fill = pressed ? ccc4FFromccc4B({70, 200, 120, 150}) : ccc4FFromccc4B({60, 170, 100, 135});
    } else {
        fill = pressed ? ccc4FFromccc4B({100, 180, 255, 165}) : ccc4FFromccc4B({70, 140, 230, 145});
    }
    auto border = ccc4FFromccc4B({255, 255, 255, 175});
    m_circle->drawPolygon(verts.data(), static_cast<unsigned int>(verts.size()), fill, 2.f, border);
}

bool FloatingMusicButton::hitTest(CCTouch* touch) {
    auto loc = touch->getLocation();
    auto worldCenter = this->convertToWorldSpace({m_radius, m_radius});
    float dx = loc.x - worldCenter.x;
    float dy = loc.y - worldCenter.y;
    return (dx * dx + dy * dy) <= (m_radius * m_radius);
}

bool FloatingMusicButton::ccTouchBegan(CCTouch* touch, CCEvent*) {
    if (!this->isVisible()) return false;
    if (!hitTest(touch)) return false;

    m_tracking = true;
    m_dragging = false;
    m_touchStartWorld = touch->getLocation();
    m_startPos = this->getPosition();
    updateVisual(true);
    return true; // claim touch so we can drag/click
}

void FloatingMusicButton::ccTouchMoved(CCTouch* touch, CCEvent*) {
    if (!m_tracking) return;
    auto loc = touch->getLocation();
    float dx = loc.x - m_touchStartWorld.x;
    float dy = loc.y - m_touchStartWorld.y;
    float distSq = dx * dx + dy * dy;
    if (distSq > 36.f) { // 6px threshold
        m_dragging = true;
    }
    if (m_dragging) {
        this->setPosition({m_startPos.x + dx, m_startPos.y + dy});
        clampToScreen();
    }
}

void FloatingMusicButton::ccTouchEnded(CCTouch* touch, CCEvent*) {
    if (!m_tracking) return;
    m_tracking = false;
    updateVisual(false);

    if (m_dragging) {
        savePosition();
        m_dragging = false;
        return;
    }

    // Tap: open popup
    auto popup = MusicPlayerPopup::create();
    if (popup) popup->show();
}

void FloatingMusicButton::ccTouchCancelled(CCTouch*, CCEvent*) {
    if (m_tracking && m_dragging) {
        savePosition();
    }
    m_tracking = false;
    m_dragging = false;
    updateVisual(false);
}

void FloatingMusicButton::tick(float) {
    auto selectedIcon = Mod::get()->getSavedValue<std::string>("floating-icon-path", "");
    if (selectedIcon != m_customIconPath) {
        m_customIconPath = selectedIcon;
        if (m_customIcon) { m_customIcon->removeFromParent(); m_customIcon = nullptr; }
        m_label->setVisible(true);
        if (!m_customIconPath.empty()) {
            m_customIcon = CCSprite::create(m_customIconPath.c_str());
            if (m_customIcon) { m_customIcon->setPosition({m_radius, m_radius}); m_customIcon->setScale(std::min(1.f, 34.f / std::max(1.f, m_customIcon->getContentSize().width))); m_customIcon->setOpacity(175); this->addChild(m_customIcon, 2); m_label->setVisible(false); }
        }
    }
    // Keep visual in sync (playing state color)
    updateVisual(m_tracking);

    // Keep on-screen across different device sizes/aspect ratios
    clampToScreen();

    // If our music is playing, keep GD music paused (GD may try to resume it in practice/editor).
    auto& mgr = MusicManager::get();
    mgr.enforcePlaying();
}

void FloatingMusicButton::ensureInParent(CCNode* parent, int z) {
    if (!parent) return;
    auto id = "musictify-floating-btn"_spr;
    if (parent->getChildByID(id)) return;

    auto btn = FloatingMusicButton::create();
    if (!btn) return;
    btn->setID(id);
    parent->addChild(btn, z);
}
