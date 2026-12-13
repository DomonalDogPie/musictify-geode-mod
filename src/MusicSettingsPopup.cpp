#include "MusicSettingsPopup.hpp"
#include <Geode/ui/TextInput.hpp>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fmt/format.h>
#include <Geode/utils/file.hpp>
#include <Geode/utils/async.hpp>
#include <filesystem>

using namespace geode::prelude;

static ccColor4B parseHex(std::string value, ccColor4B fallback) {
    if (!value.empty() && value[0] == '#') value.erase(value.begin());
    if (value.size() != 6) return fallback;
    for (char c : value) if (!std::isxdigit(static_cast<unsigned char>(c))) return fallback;
    auto part = [&](size_t at) { return static_cast<GLubyte>(std::strtoul(value.substr(at, 2).c_str(), nullptr, 16)); };
    return {part(0), part(2), part(4), 255};
}
static std::string lowerTheme(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
static std::string selectedTheme() {
    return Mod::get()->getSavedValue<std::string>("theme", "spotify");
}
static bool autoPlayEnabled() {
    return Mod::get()->getSavedValue<bool>("automatic-music-play", false);
}
ccColor4B MusicSettingsPopup::backgroundColor() {
    auto t = selectedTheme();
    if (t == "apple") return {24, 24, 28, 255};
    if (t == "youtube") return {22, 22, 22, 255};
    if (t == "custom") { auto c = parseHex(Mod::get()->getSavedValue<std::string>("custom-theme-color", "4A90E2"), {74,144,226,255}); return {static_cast<GLubyte>(c.r / 5), static_cast<GLubyte>(c.g / 5), static_cast<GLubyte>(c.b / 5), 255};}
    return {18, 18, 18, 255};
}
ccColor4B MusicSettingsPopup::accentColor() {
    auto t = selectedTheme();
    if (t == "apple") return {250, 70, 85, 255};
    if (t == "youtube") return {255, 40, 40, 255};
    if (t == "custom") return parseHex(Mod::get()->getSavedValue<std::string>("custom-theme-color", "4A90E2"), {74,144,226,255});
    return {30, 215, 96, 255};
}
ccColor4B MusicSettingsPopup::panelColor() {
    auto bg = backgroundColor();
    return {static_cast<GLubyte>(std::min(255, bg.r + 12)), static_cast<GLubyte>(std::min(255, bg.g + 12)), static_cast<GLubyte>(std::min(255, bg.b + 12)), 255};
}
MusicSettingsPopup* MusicSettingsPopup::create() {
    auto ret = new MusicSettingsPopup();
    if (ret && ret->init()) { ret->autorelease(); return ret; }
    CC_SAFE_DELETE(ret);
    return nullptr;
}
void MusicSettingsPopup::open() {
    auto popup = create();
    if (popup) popup->show();
}
bool MusicSettingsPopup::init() {
    auto win = CCDirector::get()->getWinSize();
    float w = std::clamp(win.width - 28.f, 290.f, 390.f);
    float h = std::clamp(win.height - 20.f, 300.f, 360.f);
    if (!Popup::init(w, h)) return false;
    this->setTitle("Musictify Settings");
    auto cs = m_mainLayer->getContentSize();
    auto bg = CCLayerColor::create(backgroundColor(), cs.width - 12.f, cs.height - 12.f);
    bg->setPosition({6.f, 6.f});
    m_mainLayer->addChild(bg, -1);

    auto label = [&](char const* text, float y, float scale = 0.42f) {
        auto l = CCLabelBMFont::create(text, "bigFont.fnt");
        l->setScale(scale);
        l->setPosition({cs.width / 2.f, y});
        m_mainLayer->addChild(l);
        return l;
    };
    label("Choose a theme", cs.height - 30.f);
    auto menu = CCMenu::create();
    menu->setPosition({0,0});
    m_mainLayer->addChild(menu);
    auto themeBtn = [&](char const* text, char const* key, float x) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", "GJ_button_04.png", 0.7f);
        spr->setScale(0.43f);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [key](auto) {
            Mod::get()->setSavedValue("theme", std::string(key));
            FLAlertLayer::create("Musictify", "Theme applied. Close and reopen Musictify to refresh the player colours.", "OK")->show();
        });
        btn->setPosition({x, cs.height - 64.f});
        menu->addChild(btn);
    };
    themeBtn("Spotify", "spotify", cs.width * 0.22f);
    themeBtn("YouTube", "youtube", cs.width * 0.50f);
    themeBtn("Apple", "apple", cs.width * 0.78f);

    label("Search themes or create a custom colour", cs.height - 96.f, 0.34f);
    m_searchInput = TextInput::create(cs.width - 46.f, "Search themes...", "chatFont.fnt");
    if (!m_searchInput) return false;
    m_searchInput->setPosition({cs.width/2.f, cs.height - 122.f});
    m_mainLayer->addChild(m_searchInput);

    m_nameInput = TextInput::create(cs.width - 46.f, "Custom theme name", "chatFont.fnt");
    if (!m_nameInput) return false;
    m_nameInput->setPosition({cs.width/2.f, cs.height - 154.f});
    m_mainLayer->addChild(m_nameInput);
    m_colorInput = TextInput::create(cs.width - 46.f, "Hex colour, e.g. #4A90E2", "chatFont.fnt");
    if (!m_colorInput) return false;
    m_colorInput->setPosition({cs.width/2.f, cs.height - 186.f});
    m_mainLayer->addChild(m_colorInput);

    auto searchSpr = ButtonSprite::create("Search", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    searchSpr->setScale(0.38f);
    auto searchBtn = CCMenuItemExt::createSpriteExtra(searchSpr, [this](auto) { onSearchTheme(nullptr); });
    searchBtn->setPosition({cs.width/2.f - 62.f, 34.f});
    menu->addChild(searchBtn);
    auto createSpr = ButtonSprite::create("Create", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    createSpr->setScale(0.38f);
    auto createBtn = CCMenuItemExt::createSpriteExtra(createSpr, [this](auto) { onApplyCustom(nullptr); });
    createBtn->setPosition({cs.width/2.f + 62.f, 34.f});
    menu->addChild(createBtn);


    auto bgSpr = ButtonSprite::create("Choose Background Image", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    bgSpr->setScale(0.35f);
    auto bgBtn = CCMenuItemExt::createSpriteExtra(bgSpr, [this](auto) { onChooseBackground(nullptr); });
    bgBtn->setPosition({cs.width/2.f, 68.f});
    menu->addChild(bgBtn);

    auto autoSpr = ButtonSprite::create(autoPlayEnabled() ? "Automatic music play: ON" : "Automatic music play: OFF", "bigFont.fnt", "GJ_button_04.png", 0.7f);
    autoSpr->setScale(0.35f);
    m_autoBtn = CCMenuItemExt::createSpriteExtra(autoSpr, [this](auto) { onToggleAutoPlay(nullptr); });
    m_autoBtn->setPosition({cs.width/2.f, 8.f});
    menu->addChild(m_autoBtn);
    m_autoLabel->setVisible(false);
    return true;
}
void MusicSettingsPopup::setTheme(std::string const& theme) {
    Mod::get()->setSavedValue("theme", theme);
}
void MusicSettingsPopup::onToggleAutoPlay(CCObject*) {
    bool next = !autoPlayEnabled();
    Mod::get()->setSavedValue("automatic-music-play", next);
    if (m_autoBtn) {
        auto spr = ButtonSprite::create(next ? "Automatic music play: ON" : "Automatic music play: OFF", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        spr->setScale(0.35f);
        m_autoBtn->setNormalImage(spr);
    }
    FLAlertLayer::create("Musictify", next ? "Automatic music play is ON. It will only start in the main menu, never during gameplay or level testing." : "Automatic music play is OFF.", "OK")->show();
}
void MusicSettingsPopup::onApplyCustom(CCObject*) {
    auto name = m_nameInput ? m_nameInput->getString() : "";
    auto color = m_colorInput ? m_colorInput->getString() : "";
    auto parsed = parseHex(color, {0,0,0,0});
    if (parsed.a == 0) {
        FLAlertLayer::create("Musictify", "Enter a valid six-digit hex colour, such as #4A90E2.", "OK")->show();
        return;
    }
    if (name.empty()) name = "Custom";
    Mod::get()->setSavedValue("custom-theme-name", name);
    Mod::get()->setSavedValue("custom-theme-color", color[0] == '#' ? color.substr(1) : color);
    setTheme("custom");
    FLAlertLayer::create("Musictify", fmt::format("Created and applied theme: {}", name).c_str(), "OK")->show();
}
void MusicSettingsPopup::onSearchTheme(CCObject*) {
    auto q = m_searchInput ? lowerTheme(m_searchInput->getString()) : "";
    std::string result = "Available themes: Spotify, YouTube Music, Apple Music, Custom.";
    if (!q.empty()) {
        std::string all = "spotify youtube apple custom";
        result = all.find(q) != std::string::npos ? "Matching themes are available above or in Custom." : "No matching built-in theme. Create a custom colour theme below.";
    }
    FLAlertLayer::create("Theme Search", result.c_str(), "OK")->show();
}

void MusicSettingsPopup::onChooseBackground(CCObject*) {
    file::FilePickOptions options;
    options.filters.push_back({
        .description = "Image Files",
        .files = { "*.png", "*.jpg", "*.jpeg" }
    });
    Ref<MusicSettingsPopup> self = this;
    async::spawn(file::pick(file::PickMode::OpenFile, options), [self](file::PickResult result) {
        if (!self || !result.isOk()) return;
        auto picked = result.unwrap();
        if (!picked.has_value()) return;
        auto source = std::filesystem::path(picked.value().string());
        auto ext = source.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext != ".png" && ext != ".jpg" && ext != ".jpeg") {
            FLAlertLayer::create("Musictify", "Please choose a PNG or JPG image.", "OK")->show();
            return;
        }
        auto dest = std::filesystem::path(Mod::get()->getSaveDir().string()) / ("custom-background" + ext);
        std::error_code ec;
        std::filesystem::create_directories(dest.parent_path(), ec);
        if (!ec) std::filesystem::copy_file(source, dest, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec) {
            FLAlertLayer::create("Musictify", "Could not copy the selected background image.", "OK")->show();
            return;
        }
        Mod::get()->setSavedValue("custom-background-path", dest.string());
        FLAlertLayer::create("Musictify", "Custom background saved. Reopen Musictify to see it.", "OK")->show();
    });
}
