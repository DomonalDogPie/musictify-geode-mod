#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include "ThemeSettingsPopup.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <alphalaneous.alphas-ui-pack/include/API.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/string.hpp>
#include <fmt/format.h>
#include <filesystem>
#include <ctime>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <cstdio>

using namespace geode::prelude;

static std::string fileSizeString(std::uintmax_t bytes) {
    if (bytes < 1024) return fmt::format("{} B", bytes);
    double kb = bytes / 1024.0;
    if (kb < 1024.0) return fmt::format("{:.1f} KB", kb);
    double mb = kb / 1024.0;
    if (mb < 1024.0) return fmt::format("{:.2f} MB", mb);
    double gb = mb / 1024.0;
    return fmt::format("{:.2f} GB", gb);
}

static std::string timeString(std::filesystem::file_time_type ft) {
    using namespace std::chrono;
    auto sctp = time_point_cast<system_clock::duration>(ft - std::filesystem::file_time_type::clock::now() + system_clock::now());
    std::time_t tt = system_clock::to_time_t(sctp);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    char buf[64];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm)) return buf;
    return "(unknown)";
}

static std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

static void animateButtonEntrance(CCNode* node, float delay = 0.f) {
    if (!node) return;
    node->setScale(0.86f);
    node->runAction(CCSequence::create(
        CCDelayTime::create(delay),
        CCScaleTo::create(0.22f, 1.f),
        nullptr
    ));
}

static void animateSoftEntrance(CCNode* node, float delay = 0.f) {
    if (!node) return;
    node->setScale(0.96f);
    node->runAction(CCSequence::create(
        CCDelayTime::create(delay),
        CCScaleTo::create(0.20f, 1.f),
        nullptr
    ));
}

MusicPlayerPopup* MusicPlayerPopup::create() {
    auto ret = new MusicPlayerPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

static CCSize popupSizeForScreen() {
    auto win = CCDirector::get()->getWinSize();
    float w = std::clamp(win.width - 24.f, 300.f, 440.f);
    float h = std::clamp(win.height - 24.f, 260.f, 320.f);
    // on very wide screens keep it reasonable
    if (win.width > 560.f) w = std::min(w, 460.f);
    return {w, h};
}

bool MusicPlayerPopup::init() {
    auto ps = popupSizeForScreen();
    if (!Popup::init(ps.width, ps.height)) return false;
    this->setTitle("Musictify");
    if (m_title) m_title->setVisible(false);

    auto& mgr = MusicManager::get();
    mgr.load();

    auto cs = m_mainLayer->getContentSize();
    float pad = 8.f;
    float left = pad + 8.f;
    float right = cs.width - pad - 8.f;
    float contentW = right - left;

    // Select a visual identity from the saved theme preferences.
    auto theme = Mod::get()->getSavedValue<std::string>("musictify-theme", "spotify");
    ccColor3B accentColor{30, 215, 96};
    ccColor4B panelColor{18, 18, 18, 220};
    ccColor4B backdropColor{8, 20, 14, 255};
    if (theme == "youtube") {
        accentColor = {255, 55, 55};
        panelColor = {30, 13, 13, 220};
        backdropColor = {34, 8, 8, 255};
    } else if (theme == "apple") {
        accentColor = {255, 85, 125};
        panelColor = {27, 16, 29, 220};
        backdropColor = {30, 12, 32, 255};
    } else if (theme == "custom") {
        accentColor = {
            static_cast<GLubyte>(Mod::get()->getSavedValue<int>("musictify-accent-r", 30)),
            static_cast<GLubyte>(Mod::get()->getSavedValue<int>("musictify-accent-g", 215)),
            static_cast<GLubyte>(Mod::get()->getSavedValue<int>("musictify-accent-b", 96))
        };
        backdropColor = {
            static_cast<GLubyte>(accentColor.r * 0.16f),
            static_cast<GLubyte>(accentColor.g * 0.16f),
            static_cast<GLubyte>(accentColor.b * 0.16f),
            255
        };
        panelColor = {12, 12, 12, 218};
    }

    // Each preset changes the actual player backdrop as well as its accent.
    auto backdrop = CCLayerColor::create(backdropColor, cs.width, cs.height);
    backdrop->setPosition({0.f, 0.f});
    backdrop->setID("dominaldogpie.musictify.theme-backdrop");
    m_mainLayer->addChild(backdrop, -3);

    // A subtle lower colour wash makes the three presets visually distinct.
    ccColor4B washColor{accentColor.r, accentColor.g, accentColor.b, 34};
    auto wash = CCLayerColor::create(washColor, cs.width, cs.height * 0.34f);
    wash->setPosition({0.f, 0.f});
    wash->setID("dominaldogpie.musictify.theme-background-wash");
    m_mainLayer->addChild(wash, -2);

    // Optional user-selected image overrides the preset backdrop while retaining its theme accents.
    auto imagePath = Mod::get()->getSavedValue<std::string>("musictify-background-image", "");
    if (!imagePath.empty() && std::filesystem::exists(imagePath)) {
        auto image = CCSprite::create(imagePath.c_str());
        if (image) {
            image->setAnchorPoint({0.5f, 0.5f});
            image->setPosition({cs.width / 2.f, cs.height / 2.f});
            image->setScaleX(cs.width / std::max(1.f, image->getContentSize().width));
            image->setScaleY(cs.height / std::max(1.f, image->getContentSize().height));
            image->setOpacity(115);
            m_mainLayer->addChild(image, -1);
        }
    }

    // Dark, readable panel tinted for the selected theme.
    auto panel = CCLayerColor::create(panelColor, cs.width - pad * 2.f, cs.height - pad * 2.f);
    panel->setPosition({pad, pad});
    panel->setID("dominaldogpie.musictify.background-panel");
    m_mainLayer->addChild(panel, -1);

    auto accent = CCLayerColor::create({accentColor.r, accentColor.g, accentColor.b, 255}, 5.f, cs.height - pad * 2.f);
    accent->setPosition({pad, pad});
    accent->setID("dominaldogpie.musictify.accent-strip");
    m_mainLayer->addChild(accent, 0);

    // Header
    auto title = CCLabelBMFont::create("Musictify", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->setScale(0.68f);
    title->setPosition({left + 8.f, cs.height - 24.f});
    title->setColor(accentColor);
    title->setScale(0.52f);
    title->setOpacity(0);
    title->setID("dominaldogpie.musictify.title");
    m_mainLayer->addChild(title);
    title->runAction(CCSpawn::create(
        CCFadeIn::create(0.30f),
        CCScaleTo::create(0.30f, 0.68f),
        nullptr
    ));

    auto by = CCLabelBMFont::create("by DominalDogPie | Made by AI", "chatFont.fnt");
    by->setAnchorPoint({0.f, 0.5f});
    by->setScale(0.38f);
    by->setPosition({left + 8.f, cs.height - 40.f});
    by->setColor({185, 185, 185});
    by->limitLabelWidth(contentW - 70.f, 0.38f, 0.1f);
    by->setID("dominaldogpie.musictify.credit-label");
    m_mainLayer->addChild(by);
    animateSoftEntrance(by, 0.08f);

    auto gdver = CCLabelBMFont::create("GD 2.2091", "chatFont.fnt");
    gdver->setAnchorPoint({1.f, 0.5f});
    gdver->setScale(0.34f);
    gdver->setPosition({right - 10.f, cs.height - 24.f});
    gdver->setColor({120, 120, 120});
    gdver->setID("dominaldogpie.musictify.game-version");
    m_mainLayer->addChild(gdver);

    // Search occupies its own full-width row so its touch area never overlaps
    // the file/search actions on narrow Android screens.
    float searchY = cs.height - 64.f;
    float searchW = contentW - 12.f;
    auto searchBg = CCLayerColor::create({40, 40, 40, 255}, searchW, 24.f);
    searchBg->setPosition({left + 6.f, searchY - 12.f});
    searchBg->setID("dominaldogpie.musictify.search-background");
    m_mainLayer->addChild(searchBg);

    m_searchInput = geode::TextInput::create(searchW - 18.f, "Search playlist...", "chatFont.fnt");
    m_searchInput->setPosition({left + 6.f + searchW / 2.f, searchY});
    m_searchInput->setScale(0.78f);
    m_searchInput->setCallback([this](std::string const& text) {
        m_filter = text;
        refreshList(m_filter);
    });
    m_searchInput->setID("dominaldogpie.musictify.playlist-search");
    m_mainLayer->addChild(m_searchInput);

    auto actionsMenu = CCMenu::create();
    actionsMenu->setPosition({0, 0});
    m_mainLayer->addChild(actionsMenu);

    auto mkSmallBtn = [&](char const* label, SEL_MenuHandler sel, float x, float y, char const* bg = "GJ_button_04.png", float scale = 0.40f) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.7f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, y});
        btn->setID(label == std::string("Files") ? "dominaldogpie.musictify.button-files" : "dominaldogpie.musictify.button-search-download");
        actionsMenu->addChild(btn);
        animateButtonEntrance(btn, 0.10f);
        return btn;
    };

    // A dedicated action row below search: Files on the left, web search on
    // the right. Both have generous separation and stay inside the panel.
    float actionY = searchY - 30.f;
    float actionLeft = left + contentW * 0.27f;
    float actionRight = right - contentW * 0.27f;
    float actionScale = cs.width < 360.f ? 0.38f : 0.44f;
    mkSmallBtn("Files", menu_selector(MusicPlayerPopup::onFiles), actionLeft, actionY, "GJ_button_05.png", actionScale);
    mkSmallBtn("Search / DL", menu_selector(MusicPlayerPopup::onDownload), actionRight, actionY, "GJ_button_01.png", actionScale);

    // Settings entry point
    auto settingsSpr = ButtonSprite::create("SET", "bigFont.fnt", "GJ_button_04.png", 0.7f);
    settingsSpr->setScale(0.34f);
    auto settingsBtn = CCMenuItemSpriteExtra::create(settingsSpr, this, menu_selector(MusicPlayerPopup::onSettings));
    settingsBtn->setPosition({right - 48.f, cs.height - 24.f});
    settingsBtn->setID("dominaldogpie.musictify.button-settings");
    actionsMenu->addChild(settingsBtn);
    animateButtonEntrance(settingsBtn, 0.14f);

    // Guidelines "!" icon
    auto infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (infoSpr) {
        infoSpr->setScale(0.58f);
        auto infoBtn = CCMenuItemSpriteExtra::create(infoSpr, this, menu_selector(MusicPlayerPopup::onGuidelines));
        infoBtn->setPosition({right - 18.f, cs.height - 24.f});
        infoBtn->setID("dominaldogpie.musictify.button-guidelines");
        actionsMenu->addChild(infoBtn);
        animateButtonEntrance(infoBtn, 0.18f);
        auto ex = CCLabelBMFont::create("!", "bigFont.fnt");
        ex->setScale(0.35f);
        ex->setPosition({infoSpr->getContentSize().width / 2.f, infoSpr->getContentSize().height / 2.f + 1.f});
        infoSpr->addChild(ex);
    }

    // Layout zones
    float bottomH = 62.f;
    float listTop = actionY - 18.f;
    float listBottom = pad + bottomH + 8.f;
    float listH = std::max(80.f, listTop - listBottom);

    // Now playing area
    auto nowBg = CCLayerColor::create({28, 28, 28, 255}, contentW, bottomH - 6.f);
    nowBg->setPosition({left, pad + 6.f});
    nowBg->setID("dominaldogpie.musictify.now-playing-background");
    m_mainLayer->addChild(nowBg);

    m_nowLabel = CCLabelBMFont::create("No track selected", "bigFont.fnt");
    m_nowLabel->setAnchorPoint({0.f, 0.5f});
    m_nowLabel->setScale(0.34f);
    m_nowLabel->setPosition({left + 10.f, pad + 40.f});
    m_nowLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
    m_nowLabel->setID("dominaldogpie.musictify.now-playing-title");
    m_mainLayer->addChild(m_nowLabel);

    m_subLabel = CCLabelBMFont::create("Made by AI - local music player", "chatFont.fnt");
    m_subLabel->setAnchorPoint({0.f, 0.5f});
    m_subLabel->setScale(0.34f);
    m_subLabel->setPosition({left + 10.f, pad + 27.f});
    m_subLabel->setColor({160, 160, 160});
    m_subLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
    m_subLabel->setID("dominaldogpie.musictify.now-playing-subtitle");
    m_mainLayer->addChild(m_subLabel);

    m_statusLabel = CCLabelBMFont::create("Ready", "chatFont.fnt");
    m_statusLabel->setAnchorPoint({0.f, 0.5f});
    m_statusLabel->setScale(0.32f);
    m_statusLabel->setPosition({left + 10.f, pad + 14.f});
    m_statusLabel->setColor({30, 215, 96});
    m_statusLabel->limitLabelWidth(contentW - 150.f, 0.32f, 0.1f);
    m_statusLabel->setID("dominaldogpie.musictify.status");
    m_mainLayer->addChild(m_statusLabel);

    // Controls
    auto controls = CCMenu::create();
    controls->setPosition({0, 0});
    m_mainLayer->addChild(controls);

    auto mkCtrl = [&](char const* text, SEL_MenuHandler sel, float x, float scale = 0.38f, char const* bg = "GJ_button_04.png") {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", bg, 0.7f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, pad + 32.f});
        btn->setID(text == std::string("Prev") ? "dominaldogpie.musictify.button-previous" : "dominaldogpie.musictify.button-next");
        controls->addChild(btn);
        animateButtonEntrance(btn, 0.16f);
        return btn;
    };

    // Keep the transport controls grouped at the right of the now-playing
    // strip, with evenly spaced centers and a safe inset from the popup edge.
    float ctrlRight = right - 24.f;
    float ctrlGap = cs.width < 360.f ? 38.f : 44.f;
    float playX = ctrlRight - ctrlGap;
    float prevX = playX - ctrlGap;
    float nextX = ctrlRight + 2.f;
    mkCtrl("Prev", menu_selector(MusicPlayerPopup::onPrev), prevX, cs.width < 360.f ? 0.30f : 0.34f, "GJ_button_04.png");

    auto playSpr = ButtonSprite::create("Play", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    playSpr->setScale(cs.width < 360.f ? 0.40f : 0.46f);
    m_playStopBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MusicPlayerPopup::onPlayStop));
    m_playStopBtn->setPosition({playX, pad + 32.f});
    m_playStopBtn->setID("dominaldogpie.musictify.button-play-stop");
    controls->addChild(m_playStopBtn);
    animateButtonEntrance(m_playStopBtn, 0.20f);

    mkCtrl("Next", menu_selector(MusicPlayerPopup::onNext), nextX, cs.width < 360.f ? 0.32f : 0.36f, "GJ_button_04.png");

    // Playlist area
    auto listBg = CCLayerColor::create({12, 12, 12, 255}, contentW, listH);
    listBg->setPosition({left, listBottom});
    m_mainLayer->addChild(listBg);

    auto listTitle = CCLabelBMFont::create("YOUR PLAYLIST", "chatFont.fnt");
    listTitle->setAnchorPoint({0.f, 0.5f});
    listTitle->setScale(0.38f);
    listTitle->setPosition({left + 8.f, listBottom + listH + 8.f});
    listTitle->setColor({150, 150, 150});
    m_mainLayer->addChild(listTitle);

    auto listHint = CCLabelBMFont::create("Tap play | ? info | X remove", "chatFont.fnt");
    listHint->setAnchorPoint({1.f, 0.5f});
    listHint->setScale(0.28f);
    listHint->setPosition({right - 6.f, listBottom + listH + 8.f});
    listHint->setColor({110, 110, 110});
    listHint->limitLabelWidth(contentW * 0.55f, 0.28f, 0.1f);
    m_mainLayer->addChild(listHint);

    float scrollW = contentW - 8.f;
    float scrollH = std::max(60.f, listH - 8.f);
    m_scroll = alpha::ui::AdvancedScrollLayer::create({scrollW, scrollH});
    m_scroll->setID("dominaldogpie.musictify.playlist-scroll");
    m_scroll->setDraggingEnabled(true);
    m_scroll->setVerticalScrollWheel(true);
    m_scroll->setOvershoot(18.f);
    m_scroll->setFriction(0.90f);
    m_scroll->setPosition({left + 4.f, listBottom + 4.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setID("dominaldogpie.musictify.playlist-content");
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({scrollW, scrollH});
    m_scroll->getContentLayer()->addChild(m_listMenu);

    refreshList();
    refreshControls();
    if (Mod::get()->getSavedValue<bool>("automatic-music-play", false) && !mgr.isPlaying()) {
        mgr.play();
        refreshControls();
    }
    return true;
}

void MusicPlayerPopup::refreshControls() {
    refreshNowPlaying();
}

void MusicPlayerPopup::refreshNowPlaying() {
    auto& mgr = MusicManager::get();
    auto cur = mgr.currentTrack();
    auto cs = m_mainLayer->getContentSize();
    float contentW = cs.width - 32.f;

    if (cur) {
        m_nowLabel->setString(fmt::format("{}", cur->name).c_str());
        m_nowLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
        m_subLabel->setString(mgr.isPlaying() ? "Now playing" : "Paused / selected");
        m_subLabel->setColor(mgr.isPlaying() ? ccColor3B{30, 215, 96} : ccColor3B{160, 160, 160});
    } else {
        m_nowLabel->setString("No track selected");
        m_subLabel->setString("Import with Files or Search/DL");
        m_subLabel->setColor({160, 160, 160});
    }
    m_subLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);

    auto status = mgr.statusMessage();
    if (status.empty()) status = "Ready";
    m_statusLabel->setString(status.c_str());
    m_statusLabel->limitLabelWidth(contentW - 150.f, 0.32f, 0.1f);

    if (m_playStopBtn) {
        bool playing = mgr.isPlaying();
        auto spr = ButtonSprite::create(playing ? "Stop" : "Play", "bigFont.fnt", playing ? "GJ_button_06.png" : "GJ_button_01.png", 0.7f);
        spr->setScale(cs.width < 360.f ? 0.40f : 0.46f);
        m_playStopBtn->setNormalImage(spr);
    }
}

void MusicPlayerPopup::refreshList(std::string const& filter) {
    if (!m_scroll || !m_listMenu) return;
    m_listMenu->removeAllChildren();

    auto& mgr = MusicManager::get();
    auto const& tracks = mgr.tracks();
    std::string f = toLowerStr(filter);

    struct Row { int index; TrackInfo track; };
    std::vector<Row> rows;
    for (int i = 0; i < (int)tracks.size(); ++i) {
        if (!f.empty()) {
            auto name = toLowerStr(tracks[i].name);
            if (name.find(f) == std::string::npos) continue;
        }
        rows.push_back({i, tracks[i]});
    }

    float rowH = 24.f;
    float width = m_scroll->getContentSize().width;
    float viewH = m_scroll->getContentSize().height;
    float totalH = std::max(viewH, rowH * std::max<size_t>(rows.size(), 1));

    m_listMenu->setContentSize({width, totalH});
    m_scroll->setInnerContentSize({width, totalH});

    if (rows.empty()) {
        auto msg = tracks.empty() ? "No tracks yet. Tap Files or Search/DL." : "No matches for your search.";
        auto empty = CCLabelBMFont::create(msg, "chatFont.fnt");
        empty->setScale(0.44f);
        empty->setAnchorPoint({0.5f, 0.5f});
        empty->setPosition({width / 2.f, totalH / 2.f});
        empty->setColor({150, 150, 150});
        empty->limitLabelWidth(width - 20.f, 0.44f, 0.1f);
        m_listMenu->addChild(empty);
        m_scroll->setScrollY(0.f);
        return;
    }

    for (size_t r = 0; r < rows.size(); ++r) {
        int idx = rows[r].index;
        auto const& t = rows[r].track;
        // Alpha's UI Pack uses a top-left scroll-content origin.
        float y = rowH * (r + 0.5f);

        // row background
        auto rowBg = CCLayerColor::create(r % 2 == 0 ? ccColor4B{26, 26, 26, 255} : ccColor4B{20, 20, 20, 255}, width, rowH - 1.f);
        rowBg->setPosition({0.f, y - rowH / 2.f + 0.5f});
        rowBg->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-background", idx));
        m_listMenu->addChild(rowBg);
        animateSoftEntrance(rowBg, std::min(0.12f, static_cast<float>(r) * 0.006f));

        bool isCurrent = (mgr.currentIndex() == idx);

        auto num = CCLabelBMFont::create(fmt::format("{:02}", idx + 1).c_str(), "chatFont.fnt");
        num->setAnchorPoint({0.f, 0.5f});
        // Keep the number inside the visible viewport with a dedicated left gutter.
        num->setScale(0.36f);
        num->setPosition({12.f, y});
        num->setColor(isCurrent ? ccColor3B{30, 215, 96} : ccColor3B{120, 120, 120});
        num->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-number", idx));
        m_listMenu->addChild(num);
        animateSoftEntrance(num, std::min(0.12f, static_cast<float>(r) * 0.006f));

        constexpr float nameLeft = 42.f;
        float rightReserved = 72.f; // dedicated space for larger ? and X touch targets
        float nameMaxW = std::max(48.f, width - nameLeft - rightReserved);
        std::string name = t.name;
        auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        nameLabel->setAnchorPoint({0.f, 0.5f});
        nameLabel->setScale(0.28f);
        nameLabel->setPosition({nameLeft, y});
        nameLabel->limitLabelWidth(nameMaxW, 0.28f, 0.1f);
        if (isCurrent) nameLabel->setColor({30, 215, 96});
        nameLabel->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-name", idx));
        m_listMenu->addChild(nameLabel);
        animateSoftEntrance(nameLabel, std::min(0.12f, static_cast<float>(r) * 0.006f));

        // Keep the play hit target to the right of the number column.
        auto hit = CCMenuItemSpriteExtra::create(
            CCLayerColor::create({0,0,0,0}, nameMaxW, rowH - 2.f),
            this,
            menu_selector(MusicPlayerPopup::onPlayTrack)
        );
        hit->setPosition({nameLeft + nameMaxW / 2.f, y});
        hit->setTag(idx);
        hit->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-play-hitbox", idx));
        m_listMenu->addChild(hit);

        // info button
        auto qSpr = ButtonSprite::create("?", "bigFont.fnt", "GJ_button_04.png", 0.6f);
        qSpr->setScale(0.42f);
        auto qBtn = CCMenuItemSpriteExtra::create(qSpr, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setPosition({width - 50.f, y});
        qBtn->setTag(idx);
        qBtn->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-info", idx));
        m_listMenu->addChild(qBtn);

        // remove button
        auto xSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.6f);
        xSpr->setScale(0.42f);
        auto xBtn = CCMenuItemSpriteExtra::create(xSpr, this, menu_selector(MusicPlayerPopup::onRemoveTrack));
        xBtn->setPosition({width - 18.f, y});
        xBtn->setTag(idx);
        xBtn->setID(fmt::format("dominaldogpie.musictify.playlist-row-{}-remove", idx));
        m_listMenu->addChild(xBtn);
    }

    m_scroll->setScrollY(0.f);
}

void MusicPlayerPopup::onPlayStop(CCObject*) {
    auto& mgr = MusicManager::get();
    if (mgr.isPlaying()) {
        mgr.stop();
        mgr.setStatus("Stopped.");
    } else {
        if (mgr.currentIndex() < 0 && !mgr.tracks().empty()) mgr.selectIndex(0);
        if (!mgr.play()) {
            // message already set
        }
    }
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onPrev(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.prev();
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onNext(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.next();
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onFiles(CCObject*) {
    auto& mgr = MusicManager::get();
    if (mgr.tracks().size() >= 100) {
        FLAlertLayer::create("Musictify", "Your playlist is full (100 tracks max). Remove a track before adding a new one.", "OK")->show();
        return;
    }

    file::FilePickOptions options;
    options.filters.push_back({
        .description = "Audio Files",
        .files = { "*.mp3", "*.ogg", "*.wav", "*.m4a", "*.flac" }
    });

    Ref<MusicPlayerPopup> self = this;
    async::spawn(file::pick(file::PickMode::OpenFile, options), [self](file::PickResult result) {
        if (!self) return;
        if (result.isOk()) {
            auto opt = result.unwrap();
            if (!opt.has_value()) return;
            auto path = std::filesystem::path(opt.value().string());
            auto& mgr = MusicManager::get();
            bool added = mgr.addTrack(path);
            if (added) {
                int last = static_cast<int>(mgr.tracks().size()) - 1;
                mgr.selectIndex(last);
            }
            mgr.save();
            self->refreshList(self->m_filter);
            self->refreshControls();
        } else {
            auto err = result.unwrapErr();
            auto errStr = fmt::format("{}", err);
            if (!errStr.empty() && errStr != "Cancelled" && errStr != "cancelled") {
                FLAlertLayer::create("Musictify", fmt::format("Could not open file:\n{}", errStr).c_str(), "OK")->show();
            }
        }
    });
}

void MusicPlayerPopup::onSettings(CCObject*) {
    auto popup = ThemeSettingsPopup::create();
    if (popup) popup->show();
}

void MusicPlayerPopup::onSearch(CCObject*) {
    onDownload(nullptr);
}

class SimplePopup : public geode::Popup {
protected:
    bool init(float w, float h, std::string const& title) {
        if (!Popup::init(w, h)) return false;
        this->setTitle(title);
        return true;
    }
public:
    static SimplePopup* create(float w, float h, std::string const& title) {
        auto ret = new SimplePopup();
        if (ret && ret->init(w, h, title)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
};

void MusicPlayerPopup::onDownload(CCObject*) {
    auto win = CCDirector::get()->getWinSize();
    float pw = std::clamp(win.width - 30.f, 280.f, 380.f);
    float ph = std::clamp(win.height - 30.f, 230.f, 270.f);
    auto popup = SimplePopup::create(pw, ph, "Search / Download Music");
    if (!popup) return;

    auto cs = popup->m_mainLayer->getContentSize();
    auto info = CCLabelBMFont::create(
        "Search opens your browser (YouTube Music / web search).\n"
        "To add a song here: download it on your device, then tap Files.\n"
        "Or paste a DIRECT audio URL (.mp3/.ogg/.wav) below.",
        "chatFont.fnt"
    );
    info->setScale(0.38f);
    info->setWidth(cs.width - 36.f);
    info->setAlignment(kCCTextAlignmentCenter);
    info->setPosition({cs.width / 2.f, cs.height - 68.f});
    popup->m_mainLayer->addChild(info);

    float inputW = std::max(160.f, cs.width - 60.f);
    auto queryInput = geode::TextInput::create(inputW, "Song name (for browser search)...", "chatFont.fnt");
    queryInput->setPosition({cs.width / 2.f, cs.height - 118.f});
    queryInput->setScale(std::min(0.78f, (cs.width - 50.f) / (inputW + 20.f)));
    popup->m_mainLayer->addChild(queryInput);

    auto urlInput = geode::TextInput::create(inputW, "Direct audio URL (https://...mp3)", "chatFont.fnt");
    urlInput->setPosition({cs.width / 2.f, cs.height - 150.f});
    urlInput->setScale(std::min(0.74f, (cs.width - 50.f) / (inputW + 20.f)));
    popup->m_mainLayer->addChild(urlInput);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    popup->m_mainLayer->addChild(menu);

    auto makeBtn = [&](char const* text, std::function<void()> cb, CCPoint pos, char const* bg, float scale = 0.45f) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", bg, 0.75f);
        spr->setScale(scale);
        auto btn = CCMenuItemExt::createSpriteExtra(spr, [cb](auto) { cb(); });
        btn->setPosition(pos);
        menu->addChild(btn);
        return btn;
    };

    auto doSearch = [queryInput]() {
        auto q = queryInput->getString();
        if (q.empty()) {
            web::openLinkInBrowser("https://music.youtube.com/");
            return;
        }
        std::string enc;
        enc.reserve(q.size() * 3);
        for (unsigned char c : q) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') enc.push_back((char)c);
            else if (c == ' ') enc += "%20";
            else {
                char buf[4];
                std::snprintf(buf, sizeof(buf), "%%%02X", c);
                enc += buf;
            }
        }
        web::openLinkInBrowser("https://music.youtube.com/search?q=" + enc);
    };

    float btnY = 42.f;
    float gap = cs.width < 340.f ? 72.f : 90.f;
    makeBtn("Search Web", doSearch, {cs.width / 2.f - gap, btnY}, "GJ_button_01.png", cs.width < 340.f ? 0.36f : 0.42f);
    makeBtn("Open YT Music", []() { web::openLinkInBrowser("https://music.youtube.com/"); }, {cs.width / 2.f + gap, btnY}, "GJ_button_04.png", cs.width < 340.f ? 0.30f : 0.36f);

    Ref<MusicPlayerPopup> self = this;
    auto urlInputRef = urlInput;
    auto queryInputRef = queryInput;
    makeBtn("Download URL", [self, urlInputRef, queryInputRef]() {
        if (!self) return;
        auto url = urlInputRef->getString();
        if (url.empty()) {
            FLAlertLayer::create("Musictify", "Paste a direct audio file URL first (must end with .mp3/.ogg/.wav etc).", "OK")->show();
            return;
        }
        self->doDownloadFromUrl(url, queryInputRef->getString());
    }, {cs.width / 2.f, 76.f}, "GJ_button_05.png", cs.width < 340.f ? 0.42f : 0.48f);

    auto note = CCLabelBMFont::create("Tip: direct links only. Spotify/YouTube streams are not downloadable here.", "chatFont.fnt");
    note->setScale(0.28f);
    note->setColor({170,170,170});
    note->setWidth(cs.width - 40.f);
    note->setAlignment(kCCTextAlignmentCenter);
    note->setPosition({cs.width / 2.f, 18.f});
    popup->m_mainLayer->addChild(note);

    popup->show();
}

void MusicPlayerPopup::onGuidelines(CCObject*) {
    auto win = CCDirector::get()->getWinSize();
    float popupW = std::clamp(win.width - 24.f, 260.f, 390.f);
    float popupH = std::clamp(win.height - 24.f, 180.f, 290.f);
    auto popup = SimplePopup::create(popupW, popupH, "Rules & Guidelines");
    if (!popup) return;

    auto cs = popup->m_mainLayer->getContentSize();
    float innerW = std::max(180.f, cs.width - 32.f);
    float scrollH = std::max(76.f, cs.height - 54.f);

    std::string rules =
        "1. Import music you own or have permission to use.\\n\\n"
        "2. Musictify plays files stored on your device; it does not host or share music.\\n\\n"
        "3. Keep your volume at a comfortable, safe level.\\n\\n"
        "4. If a track will not play, check that the file still exists and uses a supported format: MP3, OGG, WAV, M4A or FLAC.\\n\\n"
        "5. Follow community and platform rules when using custom audio.\\n\\n"
        "Made by DominalDogPie | This mod was made with AI assistance.";

    auto scroll = geode::ScrollLayer::create({innerW, scrollH});
    scroll->setPosition({(cs.width - innerW) / 2.f, 38.f});
    popup->m_mainLayer->addChild(scroll);

    auto label = CCLabelBMFont::create(rules.c_str(), "chatFont.fnt");
    label->setAnchorPoint({0.f, 1.f});
    label->setAlignment(kCCTextAlignmentLeft);
    label->setWidth(innerW - 20.f);
    label->setScale(0.42f);
    label->setColor({225, 225, 225});

    float textH = label->getContentSize().height * label->getScale() + 20.f;
    float contentH = std::max(scrollH, textH);
    scroll->m_contentLayer->setContentSize({innerW, contentH});
    label->setPosition({10.f, contentH - 10.f});
    scroll->m_contentLayer->addChild(label);
    scroll->moveToTop();

    auto hint = CCLabelBMFont::create("Scroll to read all guidelines", "chatFont.fnt");
    hint->setScale(0.30f);
    hint->setColor({150, 150, 150});
    hint->setPosition({cs.width / 2.f, 22.f});
    popup->m_mainLayer->addChild(hint);

    popup->show();
}
void MusicPlayerPopup::onTrackInfo(CCObject* sender) {
    auto idx = static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
    auto& mgr = MusicManager::get();
    auto const& tracks = mgr.tracks();
    if (idx < 0 || idx >= static_cast<int>(tracks.size())) return;
    auto const& t = tracks[idx];

    std::error_code ec;
    bool exists = std::filesystem::exists(t.path, ec);
    std::string info = fmt::format("<cg>Name:</c> {}\n<cy>Path:</c> {}\n", t.name, t.path);
    if (exists) {
        auto sz = std::filesystem::file_size(t.path, ec);
        if (!ec) info += fmt::format("<cl>Size:</c> {}\n", fileSizeString(sz));
        auto ft = std::filesystem::last_write_time(t.path, ec);
        if (!ec) info += fmt::format("<cp>Modified:</c> {}\n", timeString(ft));
        info += "<cj>Status:</c> File found";
    } else {
        info += "<cr>Status:</c> File not found (it may have been moved or deleted).";
    }

    FLAlertLayer::create("Track Info", info.c_str(), "OK")->show();
}

void MusicPlayerPopup::onPlayTrack(CCObject* sender) {
    auto idx = static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
    auto& mgr = MusicManager::get();
    mgr.playIndex(idx);
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onRemoveTrack(CCObject* sender) {
    auto idx = static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
    auto& mgr = MusicManager::get();
    mgr.removeTrack(idx);
    mgr.setStatus("Track removed.");
    refreshList(m_filter);
    refreshControls();
}

void MusicPlayerPopup::doDownloadFromUrl(std::string const& url, std::string const& nameHint) {
    if (url.empty()) return;
    auto& mgr = MusicManager::get();
    mgr.setStatus("Downloading...");
    refreshControls();

    std::string filename = nameHint;
    if (filename.empty()) {
        auto pos = url.find_last_of('/');
        if (pos != std::string::npos && pos + 1 < url.size()) filename = url.substr(pos + 1);
        auto q = filename.find('?');
        if (q != std::string::npos) filename = filename.substr(0, q);
    }
    if (filename.empty()) filename = "downloaded_track.mp3";
    for (auto& c : filename) {
        if (!(std::isalnum((unsigned char)c) || c=='.' || c=='-' || c=='_' || c==' ')) c = '_';
    }
    auto lower = filename;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c){ return (char)std::tolower(c); });
    if (!(lower.size() > 4 && (lower.rfind(".mp3") == lower.size()-4 || lower.rfind(".ogg") == lower.size()-4 || lower.rfind(".wav") == lower.size()-4 || lower.rfind(".m4a") == lower.size()-4 || lower.rfind(".flac") == lower.size()-5))) {
        filename += ".mp3";
    }

    auto destDir = Mod::get()->getSaveDir() / "downloads";
    std::error_code ec;
    auto destDirFs = std::filesystem::path(destDir.string());
    std::filesystem::create_directories(destDirFs, ec);
    auto dest = destDirFs / filename;
    if (std::filesystem::exists(dest)) {
        auto stem = dest.stem().string();
        auto ext = dest.extension().string();
        for (int i = 1; i < 1000; ++i) {
            auto cand = destDirFs / (stem + "_" + std::to_string(i) + ext);
            if (!std::filesystem::exists(cand)) { dest = cand; break; }
        }
    }

    Ref<MusicPlayerPopup> self = this;
    auto destCopy = dest;

    auto req = web::WebRequest();
    // Geode v6 async style
    async::spawn(req.get(url), [self, destCopy](web::WebResponse res) {
        if (!self) return;
        auto& mgr = MusicManager::get();
        if (!res.ok()) {
            mgr.setStatus("Download failed. Check URL/connection.");
            self->refreshControls();
            FLAlertLayer::create("Musictify", "Download failed.\nMake sure the URL is a direct audio file link and you have internet access.", "OK")->show();
            return;
        }
        auto data = res.data();
        if (data.empty()) {
            mgr.setStatus("Download failed (empty file).");
            self->refreshControls();
            return;
        }
        std::error_code ec2;
        std::filesystem::create_directories(destCopy.parent_path(), ec2);
        std::ofstream out(destCopy, std::ios::binary);
        if (!out) {
            mgr.setStatus("Could not save downloaded file.");
            self->refreshControls();
            return;
        }
        out.write(reinterpret_cast<char const*>(data.data()), static_cast<std::streamsize>(data.size()));
        out.close();

        bool added = mgr.addTrack(destCopy);
        if (added) {
            int last = static_cast<int>(mgr.tracks().size()) - 1;
            mgr.selectIndex(last);
            mgr.setStatus("Downloaded: " + destCopy.filename().string());
        } else {
            mgr.setStatus("Downloaded but could not add to playlist.");
        }
        mgr.save();
        self->refreshList(self->m_filter);
        self->refreshControls();
    });
}

void MusicPlayerPopup::onClose(CCObject* sender) {
    Popup::onClose(sender);
}
