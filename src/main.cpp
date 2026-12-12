#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "MusicPlayerPopup.hpp"
#include "FloatingButton.hpp"
#include "MusicManager.hpp"

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        // Keep a menu button for discoverability, and also add floating button.
        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto label = CCLabelBMFont::create("\xE2\x99\xAA", "bigFont.fnt"); // ♪
        label->setScale(0.6f);

        auto bg = CCNode::create();
        constexpr float radius = 22.f;
        constexpr int segments = 48;
        std::vector<CCPoint> verts;
        verts.reserve(segments);
        for (int i = 0; i < segments; ++i) {
            float a = (float)i / (float)segments * 6.28318530718f;
            verts.emplace_back(cosf(a) * radius, sinf(a) * radius);
        }
        auto circleDraw = CCDrawNode::create();
        circleDraw->drawPolygon(verts.data(), static_cast<unsigned int>(verts.size()), ccc4FFromccc4B({80, 160, 255, 255}), 2.f, ccc4FFromccc4B({255, 255, 255, 200}));
        bg->setContentSize({radius * 2.f, radius * 2.f});
        circleDraw->setPosition({radius, radius});
        bg->addChild(circleDraw);

        label->setPosition({radius, radius + 1.f});
        bg->addChild(label);

        auto btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(MyMenuLayer::onMusictify));
        btn->setID("musictify-button"_spr);

        auto menu = this->getChildByID("bottom-menu");
        if (menu) {
            menu->addChild(btn);
            menu->updateLayout();
        } else {
            auto myMenu = CCMenu::create();
            myMenu->setID("musictify-menu"_spr);
            myMenu->setPosition({winSize.width - 30.f, 30.f});
            myMenu->addChild(btn);
            this->addChild(myMenu);
        }

        // Also ensure floating button exists on main menu (remembers position).
        FloatingMusicButton::ensureInParent(this, 100);

        return true;
    }

    void onMusictify(CCObject*) {
        MusicPlayerPopup::create()->show();
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        // Add floating button to UI layer so it stays on screen (not affected by camera).
        if (m_uiLayer) {
            FloatingMusicButton::ensureInParent(m_uiLayer, 1000);
        } else {
            FloatingMusicButton::ensureInParent(this, 1000);
        }

        return true;
    }

    void startPracticeMode() {
        PlayLayer::startPracticeMode();
        // If our custom music is playing, keep GD music paused.
        auto& mgr = MusicManager::get();
        if (mgr.isPlaying()) {
            auto* engine = FMODAudioEngine::sharedEngine();
            if (engine) engine->pauseAllMusic();
        }
    }

    void togglePracticeMode(bool p0) {
        PlayLayer::togglePracticeMode(p0);
        auto& mgr = MusicManager::get();
        if (mgr.isPlaying()) {
            auto* engine = FMODAudioEngine::sharedEngine();
            if (engine) engine->pauseAllMusic();
        }
    }

    void onQuit() {
        // Don't stop our music; let it keep playing across menus if user wants.
        PlayLayer::onQuit();
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // Add the floating button on pause screen too so user can control music while paused.
        FloatingMusicButton::ensureInParent(this, 1000);
    }
};

class $modify(MyLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelEditorLayer::init(level, p1)) return false;

        // Add floating button to editor UI.
        if (m_uiLayer) {
            FloatingMusicButton::ensureInParent(m_uiLayer, 1000);
        } else {
            FloatingMusicButton::ensureInParent(this, 1000);
        }
        return true;
    }

    void onPlaytest() {
        LevelEditorLayer::onPlaytest();
        auto& mgr = MusicManager::get();
        if (mgr.isPlaying()) {
            auto* engine = FMODAudioEngine::sharedEngine();
            if (engine) engine->pauseAllMusic();
        }
    }

    void onStopPlaytest() {
        LevelEditorLayer::onStopPlaytest();
        auto& mgr = MusicManager::get();
        if (mgr.isPlaying()) {
            auto* engine = FMODAudioEngine::sharedEngine();
            if (engine) engine->pauseAllMusic();
        }
    }
};
