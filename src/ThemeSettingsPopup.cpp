#include "ThemeSettingsPopup.hpp"
#include <Geode/Geode.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <algorithm>

using namespace geode::prelude;

ThemeSettingsPopup* ThemeSettingsPopup::create() {
    auto ret = new ThemeSettingsPopup();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool ThemeSettingsPopup::init() {
    auto win = CCDirector::get()->getWinSize();
    if (!Popup::init(std::min(380.f, win.width - 24.f), std::min(300.f, win.height - 24.f))) return false;
    setTitle("Musictify Settings");
    auto cs = m_mainLayer->getContentSize();

    auto note = CCLabelBMFont::create("Choose a style or build a custom colour theme.", "chatFont.fnt");
    note->setScale(0.42f);
    note->setPosition({cs.width / 2.f, cs.height - 42.f});
    note->setColor({190, 190, 190});
    note->limitLabelWidth(cs.width - 30.f, 0.42f, 0.1f);
    m_mainLayer->addChild(note);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    m_mainLayer->addChild(menu);
    auto add = [&](char const* label, SEL_MenuHandler handler, CCPoint pos, char const* bg) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.75f);
        spr->setScale(0.46f);
        auto item = CCMenuItemSpriteExtra::create(spr, this, handler);
        item->setPosition(pos);
        item->setTag(std::string(label).find("YT") != std::string::npos ? 1 : (std::string(label).find("Apple") != std::string::npos ? 2 : 0));
        menu->addChild(item);
    };
    float mid = cs.width / 2.f;
    add("Spotify style", menu_selector(ThemeSettingsPopup::chooseTheme), {mid - 76.f, cs.height - 90.f}, "GJ_button_01.png");
    add("YT Music", menu_selector(ThemeSettingsPopup::chooseTheme), {mid + 76.f, cs.height - 90.f}, "GJ_button_04.png");
    add("Apple Music", menu_selector(ThemeSettingsPopup::chooseTheme), {mid - 76.f, cs.height - 132.f}, "GJ_button_05.png");
    add("Create custom", menu_selector(ThemeSettingsPopup::createCustomTheme), {mid + 76.f, cs.height - 132.f}, "GJ_button_06.png");
    add("Choose background", menu_selector(ThemeSettingsPopup::chooseBackground), {mid - 76.f, cs.height - 178.f}, "GJ_button_04.png");
    add("Search themes", menu_selector(ThemeSettingsPopup::searchThemes), {mid + 76.f, cs.height - 178.f}, "GJ_button_01.png");
    add("Reset background", menu_selector(ThemeSettingsPopup::clearBackground), {mid, cs.height - 218.f}, "GJ_button_06.png");

    bool autoPlay = Mod::get()->getSavedValue<bool>("automatic-music-play", false);
    auto toggle = CCMenuItemExt::createSpriteExtra(
        ButtonSprite::create(autoPlay ? "Auto play: ON" : "Auto play: OFF", "bigFont.fnt", autoPlay ? "GJ_button_01.png" : "GJ_button_06.png", 0.75f),
        [](CCMenuItemSpriteExtra* item) {
            bool enabled = !Mod::get()->getSavedValue<bool>("automatic-music-play", false);
            Mod::get()->setSavedValue("automatic-music-play", enabled);
            item->setNormalImage(ButtonSprite::create(enabled ? "Auto play: ON" : "Auto play: OFF", "bigFont.fnt", enabled ? "GJ_button_01.png" : "GJ_button_06.png", 0.75f));
        }
    );
    toggle->setScale(0.46f);
    toggle->setPosition({mid, 35.f});
    menu->addChild(toggle);
    return true;
}

void ThemeSettingsPopup::chooseTheme(CCObject* sender) {
    auto item = static_cast<CCMenuItemSpriteExtra*>(sender);
    std::string theme = item->getTag() == 1 ? "youtube" : (item->getTag() == 2 ? "apple" : "spotify");
    Mod::get()->setSavedValue("musictify-theme", theme);
    FLAlertLayer::create("Musictify", "Theme saved. Reopen the player to apply it.", "OK")->show();
}

void ThemeSettingsPopup::createCustomTheme(CCObject*) {
    static int next = 0;
    static ccColor3B const colours[] = {{30,215,96}, {255,70,100}, {70,160,255}, {180,110,255}, {255,170,50}};
    auto colour = colours[next++ % 5];
    Mod::get()->setSavedValue("musictify-theme", std::string("custom"));
    Mod::get()->setSavedValue("musictify-accent-r", static_cast<int>(colour.r));
    Mod::get()->setSavedValue("musictify-accent-g", static_cast<int>(colour.g));
    Mod::get()->setSavedValue("musictify-accent-b", static_cast<int>(colour.b));
    FLAlertLayer::create("Custom theme", "Created a custom accent theme. Press Create custom again to cycle the accent colour.", "OK")->show();
}

void ThemeSettingsPopup::searchThemes(CCObject*) {
    web::openLinkInBrowser("https://www.google.com/search?q=Geometry+Dash+Musictify+themes");
}

void ThemeSettingsPopup::chooseBackground(CCObject*) {
    file::FilePickOptions options;
    options.filters.push_back({.description = "Image files", .files = {"*.png", "*.jpg", "*.jpeg", "*.webp"}});
    async::spawn(file::pick(file::PickMode::OpenFile, options), [](file::PickResult result) {
        if (!result.isOk()) return;
        auto picked = result.unwrap();
        if (!picked.has_value()) return;
        Mod::get()->setSavedValue("musictify-background-image", picked->string());
        FLAlertLayer::create("Musictify", "Background image saved. Reopen the player to apply it.", "OK")->show();
    });
}

void ThemeSettingsPopup::clearBackground(CCObject*) {
    Mod::get()->setSavedValue("musictify-background-image", std::string(""));
    FLAlertLayer::create("Musictify", "Custom background cleared. The selected theme background will be used next time you open Musictify.", "OK")->show();
}
