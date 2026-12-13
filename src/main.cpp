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
        auto winSize = CCDirector::get()->getWinSize();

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
        auto popup = MusicPlayerPopup::create();
        if (popup) popup->show();
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        // Never allow custom music to continue into gameplay or level testing.
        MusicManager::get().stop();

        return true;
    }
};

class $modify(MyPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        // Keep the player unavailable in gameplay, including the pause screen.
    }
};

class $modify(MyLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelEditorLayer::init(level, p1)) return false;

        // Level editor / test mode must not start or continue custom music.
        MusicManager::get().stop();
        return true;
    }
};
