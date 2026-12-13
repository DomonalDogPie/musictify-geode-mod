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

    void openMusictifyAfterLoading() {
        if (auto overlay = this->getChildByID("musictify-loading")) {
            overlay->removeFromParentAndCleanup(true);
        }
        auto popup = MusicPlayerPopup::create();
        if (popup) popup->show();
    }

    void onMusictify(CCObject*) {
        // Avoid stacking multiple loading screens if the button is tapped repeatedly.
        if (this->getChildByID("musictify-loading")) return;

        auto win = CCDirector::get()->getWinSize();
        auto overlay = CCLayerColor::create({8, 10, 18, 248}, win.width, win.height);
        if (!overlay) {
            openMusictifyAfterLoading();
            return;
        }
        overlay->setPosition({0.f, 0.f});
        overlay->setID("musictify-loading");
        this->addChild(overlay, 9999);

        auto glow = CCLayerColor::create({35, 145, 235, 255}, 54.f, 3.f);
        glow->setPosition({win.width / 2.f - 27.f, win.height / 2.f + 37.f});
        overlay->addChild(glow);

        auto note = CCLabelBMFont::create("\\xE2\\x99\\xAA", "bigFont.fnt");
        note->setScale(1.55f);
        note->setColor({80, 175, 255});
        note->setPosition({win.width / 2.f, win.height / 2.f + 4.f});
        overlay->addChild(note);
        note->runAction(CCRepeatForever::create(CCSequence::create(
            CCScaleTo::create(0.38f, 1.68f),
            CCScaleTo::create(0.38f, 1.48f),
            nullptr
        )));

        auto title = CCLabelBMFont::create("MUSICTIFY", "goldFont.fnt");
        title->setScale(0.72f);
        title->setColor({235, 240, 250});
        title->setPosition({win.width / 2.f, win.height / 2.f - 28.f});
        overlay->addChild(title);

        auto subtitle = CCLabelBMFont::create("Preparing your music space...", "chatFont.fnt");
        subtitle->setScale(0.42f);
        subtitle->setColor({155, 170, 190});
        subtitle->setPosition({win.width / 2.f, win.height / 2.f - 52.f});
        overlay->addChild(subtitle);

        auto track = CCLayerColor::create({38, 46, 60, 255}, 180.f, 4.f);
        track->setPosition({win.width / 2.f - 90.f, win.height / 2.f - 72.f});
        overlay->addChild(track);

        auto fill = CCLayerColor::create({75, 175, 255, 255}, 180.f, 4.f);
        fill->setAnchorPoint({0.f, 0.5f});
        fill->setPosition({win.width / 2.f - 90.f, win.height / 2.f - 72.f});
        fill->setScaleX(0.02f);
        overlay->addChild(fill);
        fill->runAction(CCEaseSineInOut::create(CCScaleTo::create(0.78f, 1.f, 1.f)));

        // Small equalizer bars add motion without expensive particle effects.
        for (int i = 0; i < 3; ++i) {
            auto bar = CCLayerColor::create({75, 175, 255, 230}, 5.f, 12.f);
            bar->setAnchorPoint({0.5f, 0.f});
            bar->setPosition({win.width / 2.f + (i - 1) * 12.f, win.height / 2.f + 56.f});
            overlay->addChild(bar);
            bar->runAction(CCRepeatForever::create(CCSequence::create(
                CCDelayTime::create(i * 0.09f),
                CCScaleTo::create(0.18f, 1.f, 1.65f),
                CCScaleTo::create(0.18f, 1.f, 0.72f),
                nullptr
            )));
        }

        overlay->runAction(CCSequence::create(
            CCDelayTime::create(0.85f),
            CCCallFunc::create(this, callfunc_selector(MyMenuLayer::openMusictifyAfterLoading)),
            nullptr
        ));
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
