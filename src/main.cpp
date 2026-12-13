#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include "MusicPlayerPopup.hpp"
#include "AIChatPopup.hpp"
#include "FloatingButton.hpp"

#include <vector>
#include <cmath>

using namespace geode::prelude;

// Keep the blue music shortcut on the main menu only. The draggable button is
// deliberately not attached to gameplay or the editor, avoiding overlap with
// Geometry Dash controls and the separate purple editor AI shortcut.
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        FloatingMusicButton::ensureInParent(this, 100);
        return true;
    }
};

class $modify(MyLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelEditorLayer::init(level, p1)) return false;

        if (!this->getChildByID("musictify-ai-editor-menu"_spr)) {
            auto win = CCDirector::get()->getWinSize();
            auto menu = CCMenu::create();
            menu->setID("musictify-ai-editor-menu"_spr);
            menu->setPosition({0.f, 0.f});

            constexpr float radius = 24.f;
            constexpr int segments = 48;
            std::vector<CCPoint> verts;
            verts.reserve(segments);
            for (int i = 0; i < segments; ++i) {
                float a = (float)i / (float)segments * 6.28318530718f;
                verts.emplace_back(cosf(a) * radius + radius, sinf(a) * radius + radius);
            }

            auto icon = CCNode::create();
            icon->setContentSize({radius * 2.f, radius * 2.f});
            auto circle = CCDrawNode::create();
            circle->drawPolygon(
                verts.data(),
                static_cast<unsigned int>(verts.size()),
                ccc4FFromccc4B({145, 75, 220, 245}),
                2.f,
                ccc4FFromccc4B({225, 195, 255, 255})
            );
            icon->addChild(circle);

            auto aiLabel = CCLabelBMFont::create("AI", "bigFont.fnt");
            aiLabel->setScale(0.55f);
            aiLabel->setPosition({radius, radius});
            icon->addChild(aiLabel);

            auto button = CCMenuItemSpriteExtra::create(
                icon, this, menu_selector(MyLevelEditorLayer::onOpenAIBuilder)
            );
            button->setID("musictify-ai-editor-button"_spr);
            button->setPosition({win.width - 42.f, win.height - 105.f});
            menu->addChild(button);
            this->addChild(menu, 10000);
        }
        return true;
    }

    void onOpenAIBuilder(CCObject*) {
        auto popup = AIChatPopup::create(this);
        if (popup) popup->show();
    }
};
