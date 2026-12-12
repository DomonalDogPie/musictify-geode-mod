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

        // Load saved playlist and auto-start the current track when returning to menus.
        auto& manager = MusicManager::get();
        manager.load();
        if (Mod::get()->getSavedValue<bool>("auto-play", true) && !manager.isPlaying() && !manager.tracks().empty()) manager.play();
        FloatingMusicButton::ensureInParent(this, 100);

        return true;
    }

    void onMusictify(CCObject*) {
        auto popup = MusicPlayerPopup::create();
        if (popup) popup->show();
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        // Keep the floating control hidden during active gameplay.
        return true;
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

        // Keep the icon available in the level editor, which is not active gameplay.
        FloatingMusicButton::ensureInParent(m_uiLayer ? static_cast<CCNode*>(m_uiLayer) : static_cast<CCNode*>(this), 1000);
        return true;
    }
};
