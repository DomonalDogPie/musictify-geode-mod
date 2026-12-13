#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include "MusicPlayerPopup.hpp"
#include "AIChatPopup.hpp"
#include "FloatingButton.hpp"
#include "MusicManager.hpp"

#include <vector>
#include <cmath>

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        auto winSize = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create("\\xE2\\x99\\xaa", "bigFont.fnt");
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

        FloatingMusicButton::ensureInParent(this, 100);
        return true;
    }

    void onMusictify(CCObject*) {
        auto popup = MusicPlayerPopup::create();
        if (popup) popup->show();
    }
};

class $modify(MyLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool p1) {
        if (!LevelEditorLayer::init(level, p1)) return false;

        // Attach editor controls directly to LevelEditorLayer. Some GD versions
        // create or resize m_uiLayer later, which made child buttons disappear.
        FloatingMusicButton::ensureInParent(this, 9998);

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
