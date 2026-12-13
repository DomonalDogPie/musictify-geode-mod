#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include "AIChatPopup.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/Notification.hpp>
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

static void showMusictifyNotice(std::string const& message, NotificationIcon icon = NotificationIcon::Info) {
    if (!Mod::get()->getSettingValue<bool>("music-notifications")) return;
    Notification::create(message, icon, NOTIFICATION_DEFAULT_TIME)->show();
}

static ccColor4B musicThemeColor(std::string const& slot) {
    auto theme = Mod::get()->getSettingValue<std::string>("music-theme");
    if (theme == "purple") {
        if (slot == "panel") return {24, 18, 38, 248};
        if (slot == "accent") return {174, 112, 255, 255};
        if (slot == "search") return {47, 36, 66, 255};
        if (slot == "now") return {48, 35, 67, 255};
        if (slot == "list") return {29, 22, 44, 255};
        if (slot == "row-a") return {49, 38, 69, 255};
        if (slot == "row-b") return {39, 30, 57, 255};
    } else if (theme == "sunset") {
        if (slot == "panel") return {37, 22, 25, 248};
        if (slot == "accent") return {255, 137, 91, 255};
        if (slot == "search") return {67, 39, 39, 255};
        if (slot == "now") return {68, 39, 39, 255};
        if (slot == "list") return {43, 26, 30, 255};
        if (slot == "row-a") return {72, 43, 43, 255};
        if (slot == "row-b") return {57, 34, 36, 255};
    } else if (theme == "forest") {
        if (slot == "panel") return {17, 31, 27, 248};
        if (slot == "accent") return {91, 203, 145, 255};
        if (slot == "search") return {31, 54, 45, 255};
        if (slot == "now") return {32, 57, 46, 255};
        if (slot == "list") return {20, 39, 32, 255};
        if (slot == "row-a") return {35, 61, 49, 255};
        if (slot == "row-b") return {27, 49, 40, 255};
    }
    if (theme == "midnight") {
        if (slot == "panel") return {12, 15, 28, 250};
        if (slot == "accent") return {112, 145, 255, 255};
        if (slot == "search") return {25, 31, 52, 255};
        if (slot == "now") return {25, 32, 54, 255};
        if (slot == "list") return {16, 22, 39, 255};
        if (slot == "row-a") return {29, 37, 61, 255};
        if (slot == "row-b") return {22, 29, 49, 255};
    } else if (theme == "rose") {
        if (slot == "panel") return {36, 20, 31, 248};
        if (slot == "accent") return {255, 125, 174, 255};
        if (slot == "search") return {61, 34, 50, 255};
        if (slot == "now") return {63, 35, 52, 255};
        if (slot == "list") return {42, 24, 36, 255};
        if (slot == "row-a") return {69, 39, 57, 255};
        if (slot == "row-b") return {53, 30, 45, 255};
    } else if (theme == "neon") {
        if (slot == "panel") return {14, 18, 34, 250};
        if (slot == "accent") return {70, 245, 220, 255};
        if (slot == "search") return {24, 39, 58, 255};
        if (slot == "now") return {24, 47, 57, 255};
        if (slot == "list") return {17, 29, 45, 255};
        if (slot == "row-a") return {29, 49, 65, 255};
        if (slot == "row-b") return {22, 39, 55, 255};
    } else if (theme == "ice") {
        if (slot == "panel") return {18, 28, 42, 250};
        if (slot == "accent") return {145, 215, 255, 255};
        if (slot == "search") return {34, 53, 72, 255};
        if (slot == "now") return {34, 56, 78, 255};
        if (slot == "list") return {23, 39, 56, 255};
        if (slot == "row-a") return {39, 61, 81, 255};
        if (slot == "row-b") return {30, 49, 68, 255};
    } else if (theme == "gold") {
        if (slot == "panel") return {35, 28, 17, 250};
        if (slot == "accent") return {255, 204, 92, 255};
        if (slot == "search") return {59, 47, 29, 255};
        if (slot == "now") return {66, 51, 27, 255};
        if (slot == "list") return {42, 34, 22, 255};
        if (slot == "row-a") return {67, 53, 31, 255};
        if (slot == "row-b") return {53, 42, 26, 255};
    } else if (theme == "mono") {
        if (slot == "panel") return {20, 20, 22, 250};
        if (slot == "accent") return {205, 210, 220, 255};
        if (slot == "search") return {43, 43, 47, 255};
        if (slot == "now") return {42, 42, 46, 255};
        if (slot == "list") return {27, 27, 30, 255};
        if (slot == "row-a") return {49, 49, 54, 255};
        if (slot == "row-b") return {38, 38, 42, 255};
    }
    if (slot == "panel") return {15, 20, 29, 248};
    if (slot == "accent") return {48, 190, 218, 255};
    if (slot == "search") return {29, 39, 52, 255};
    if (slot == "now") return {28, 39, 52, 255};
    if (slot == "list") return {18, 26, 37, 255};
    if (slot == "row-a") return {31, 43, 57, 255};
    return {25, 36, 49, 255};
}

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
    float h = std::clamp(win.height - 24.f, 280.f, 350.f);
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

    // Musictify's dark, cool-toned music workspace.
    auto panel = CCLayerColor::create(musicThemeColor("panel"), cs.width - pad * 2.f, cs.height - pad * 2.f);
    panel->setPosition({pad, pad});
    panel->setID("musictify-bg");
    m_mainLayer->addChild(panel, -1);

    // Optional ambient accents keep the music workspace visually alive
    // without covering controls or affecting playback/editor performance.
    if (Mod::get()->getSettingValue<bool>("animated-backgrounds")) {
        auto addAmbientGlow = [this](CCPoint position, float radius, float delay, ccColor4B color) {
            auto glow = CCDrawNode::create();
            glow->drawDot({0.f, 0.f}, radius, ccc4FFromccc4B(color));
            glow->setPosition(position);
            glow->setOpacity(0);
            m_mainLayer->addChild(glow, 0);
            glow->runAction(CCRepeatForever::create(CCSequence::create(
                CCDelayTime::create(delay),
                CCFadeTo::create(1.2f, 95),
                CCFadeTo::create(1.6f, 18),
                CCMoveBy::create(2.8f, {9.f, 6.f}),
                CCMoveBy::create(2.8f, {-9.f, -6.f}),
                nullptr
            )));
        };
        addAmbientGlow({cs.width * 0.14f, cs.height * 0.78f}, 7.f, 0.f, {65, 175, 210, 75});
        addAmbientGlow({cs.width * 0.84f, cs.height * 0.56f}, 5.f, 0.55f, {115, 130, 230, 65});
        addAmbientGlow({cs.width * 0.56f, cs.height * 0.18f}, 6.f, 1.1f, {70, 195, 165, 60});
    }
    if (Mod::get()->getSettingValue<bool>("ui-animations")) {
        panel->setOpacity(0);
        panel->runAction(CCFadeIn::create(0.18f));
    }

    auto accent = CCLayerColor::create(musicThemeColor("accent"), 4.f, cs.height - pad * 2.f);
    accent->setPosition({pad, pad});
    m_mainLayer->addChild(accent, 0);

    // Header
    auto title = CCLabelBMFont::create("Musictify", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->setScale(0.68f);
    title->setPosition({left + 8.f, cs.height - 24.f});
    title->setColor({235, 245, 250});
    m_mainLayer->addChild(title);

    auto by = CCLabelBMFont::create("YOUR MUSIC • YOUR GEOMETRY DASH", "chatFont.fnt");
    by->setAnchorPoint({0.f, 0.5f});
    by->setScale(0.38f);
    by->setPosition({left + 8.f, cs.height - 40.f});
    by->setColor({185, 185, 185});
    by->limitLabelWidth(contentW - 70.f, 0.38f, 0.1f);
    m_mainLayer->addChild(by);

    auto gdver = CCLabelBMFont::create("GD 2.2091", "chatFont.fnt");
    gdver->setAnchorPoint({1.f, 0.5f});
    gdver->setScale(0.34f);
    gdver->setPosition({right - 10.f, cs.height - 24.f});
    gdver->setColor({120, 120, 120});
    m_mainLayer->addChild(gdver);

    // Search row
    float searchY = cs.height - 70.f;
    float searchW = std::max(120.f, contentW * 0.48f);
    auto searchBg = CCLayerColor::create(musicThemeColor("search"), searchW, 24.f);
    searchBg->setPosition({left + 6.f, searchY - 11.f});
    m_mainLayer->addChild(searchBg);

    m_searchInput = geode::TextInput::create(searchW - 16.f, "Search playlist...", "chatFont.fnt");
    m_searchInput->setPosition({left + 6.f + searchW / 2.f, searchY});
    m_searchInput->setScale(0.78f);
    m_searchInput->setCallback([this](std::string const& text) {
        m_filter = text;
        refreshList(m_filter);
    });
    m_mainLayer->addChild(m_searchInput);

    auto actionsMenu = CCMenu::create();
    actionsMenu->setPosition({0, 0});
    m_mainLayer->addChild(actionsMenu);

    auto mkSmallBtn = [&](char const* label, SEL_MenuHandler sel, float x, float y, char const* bg = "GJ_button_04.png", float scale = 0.40f) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.7f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, y});
        actionsMenu->addChild(btn);
        return btn;
    };

    float btnX = left + 6.f + searchW + 10.f;
    float rightBtnEdge = right - 28.f;
    float filesX = btnX + 28.f;
    float dlX = std::min(rightBtnEdge - 8.f, filesX + 72.f);
    // if narrow, stack a bit tighter
    if (cs.width < 360.f) {
        filesX = btnX + 22.f;
        dlX = std::min(rightBtnEdge - 2.f, filesX + 60.f);
    }
    mkSmallBtn("Files", menu_selector(MusicPlayerPopup::onFiles), filesX, searchY, "GJ_button_05.png", cs.width < 360.f ? 0.34f : 0.40f);
    mkSmallBtn("Search/DL", menu_selector(MusicPlayerPopup::onDownload), dlX, searchY, "GJ_button_01.png", cs.width < 360.f ? 0.32f : 0.38f);

    // Theme selector: cycling also persists the selected preset in Geode settings.
    auto themeSprite = ButtonSprite::create("Theme", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    themeSprite->setScale(0.31f);
    auto themeButton = CCMenuItemSpriteExtra::create(themeSprite, this, menu_selector(MusicPlayerPopup::onTheme));
    themeButton->setPosition({left + 105.f, cs.height - 24.f});
    actionsMenu->addChild(themeButton);

    // AI builder shortcut in the header.
    auto aiSprite = ButtonSprite::create("AI", "bigFont.fnt", "GJ_button_02.png", 0.7f);
    aiSprite->setScale(0.38f);
    auto aiButton = CCMenuItemSpriteExtra::create(aiSprite, this, menu_selector(MusicPlayerPopup::onOpenAI));
    aiButton->setPosition({right - 57.f, cs.height - 24.f});
    actionsMenu->addChild(aiButton);

    // Guidelines "!" icon
    auto infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (infoSpr) {
        infoSpr->setScale(0.58f);
        auto infoBtn = CCMenuItemSpriteExtra::create(infoSpr, this, menu_selector(MusicPlayerPopup::onGuidelines));
        infoBtn->setPosition({right - 18.f, cs.height - 24.f});
        actionsMenu->addChild(infoBtn);
        auto ex = CCLabelBMFont::create("!", "bigFont.fnt");
        ex->setScale(0.35f);
        ex->setPosition({infoSpr->getContentSize().width / 2.f, infoSpr->getContentSize().height / 2.f + 1.f});
        infoSpr->addChild(ex);
    }

    // Layout zones
    float bottomH = 66.f;
    float listTop = searchY - 18.f;
    float listBottom = pad + bottomH + 8.f;
    float listH = std::max(80.f, listTop - listBottom);

    // Now playing area
    auto nowBg = CCLayerColor::create(musicThemeColor("now"), contentW, bottomH - 6.f);
    nowBg->setPosition({left, pad + 6.f});
    m_mainLayer->addChild(nowBg);

    m_nowLabel = CCLabelBMFont::create("No track selected", "bigFont.fnt");
    m_nowLabel->setAnchorPoint({0.f, 0.5f});
    m_nowLabel->setScale(0.34f);
    m_nowLabel->setPosition({left + 10.f, pad + 40.f});
    m_nowLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
    m_mainLayer->addChild(m_nowLabel);

    m_subLabel = CCLabelBMFont::create("Made by AI - local music player", "chatFont.fnt");
    m_subLabel->setAnchorPoint({0.f, 0.5f});
    m_subLabel->setScale(0.34f);
    m_subLabel->setPosition({left + 10.f, pad + 27.f});
    m_subLabel->setColor({160, 177, 190});
    m_subLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
    m_mainLayer->addChild(m_subLabel);

    m_statusLabel = CCLabelBMFont::create("Ready", "chatFont.fnt");
    m_statusLabel->setAnchorPoint({0.f, 0.5f});
    m_statusLabel->setScale(0.32f);
    m_statusLabel->setPosition({left + 10.f, pad + 14.f});
    m_statusLabel->setColor({70, 205, 225});
    m_statusLabel->limitLabelWidth(contentW - 150.f, 0.32f, 0.1f);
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
        controls->addChild(btn);
        return btn;
    };

    float ctrlRight = right - 14.f;
    float playX = ctrlRight - 44.f;
    float prevX = playX - 46.f;
    float nextX = ctrlRight - 6.f;
    if (cs.width < 360.f) {
        playX = ctrlRight - 38.f;
        prevX = playX - 40.f;
        nextX = ctrlRight - 4.f;
    }
    mkCtrl("Prev", menu_selector(MusicPlayerPopup::onPrev), prevX, cs.width < 360.f ? 0.32f : 0.36f, "GJ_button_04.png");

    auto playSpr = ButtonSprite::create("Play", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    playSpr->setScale(cs.width < 360.f ? 0.44f : 0.50f);
    m_playStopBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MusicPlayerPopup::onPlayStop));
    m_playStopBtn->setPosition({playX, pad + 32.f});
    controls->addChild(m_playStopBtn);

    mkCtrl("Next", menu_selector(MusicPlayerPopup::onNext), nextX, cs.width < 360.f ? 0.32f : 0.36f, "GJ_button_04.png");

    // Playlist area
    auto listBg = CCLayerColor::create(musicThemeColor("list"), contentW, listH);
    listBg->setPosition({left, listBottom});
    m_mainLayer->addChild(listBg);

    auto listTitle = CCLabelBMFont::create("YOUR LIBRARY", "chatFont.fnt");
    listTitle->setAnchorPoint({0.f, 0.5f});
    listTitle->setScale(0.38f);
    listTitle->setPosition({left + 8.f, listBottom + listH + 8.f});
    listTitle->setColor({150, 150, 150});
    m_mainLayer->addChild(listTitle);

    auto listHint = CCLabelBMFont::create("PLAY  •  INFO  •  REMOVE", "chatFont.fnt");
    listHint->setAnchorPoint({1.f, 0.5f});
    listHint->setScale(0.28f);
    listHint->setPosition({right - 6.f, listBottom + listH + 8.f});
    listHint->setColor({110, 110, 110});
    listHint->limitLabelWidth(contentW * 0.55f, 0.28f, 0.1f);
    m_mainLayer->addChild(listHint);

    float scrollW = contentW - 8.f;
    float scrollH = std::max(60.f, listH - 8.f);
    m_scroll = geode::ScrollLayer::create({scrollW, scrollH});
    m_scroll->setPosition({left + 4.f, listBottom + 4.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({scrollW, scrollH});
    m_scroll->m_contentLayer->addChild(m_listMenu);

    refreshList();
    refreshControls();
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
        m_subLabel->setColor(mgr.isPlaying() ? ccColor3B{70, 205, 225} : ccColor3B{160, 160, 160});
    } else {
        m_nowLabel->setString("No track selected");
        m_subLabel->setString("Import with Files or Search/DL");
        m_subLabel->setColor({160, 177, 190});
    }
    m_subLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);

    auto status = mgr.statusMessage();
    if (status.empty()) status = "Ready";
    m_statusLabel->setString(status.c_str());
    m_statusLabel->limitLabelWidth(contentW - 150.f, 0.32f, 0.1f);

    if (m_playStopBtn) {
        bool playing = mgr.isPlaying();
        auto spr = ButtonSprite::create(playing ? "Stop" : "Play", "bigFont.fnt", playing ? "GJ_button_06.png" : "GJ_button_01.png", 0.7f);
        spr->setScale(cs.width < 360.f ? 0.44f : 0.50f);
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

    float rowH = 28.f;
    float width = m_scroll->getContentSize().width;
    float viewH = m_scroll->getContentSize().height;
    float totalH = std::max(viewH, rowH * std::max<size_t>(rows.size(), 1));

    m_listMenu->setContentSize({width, totalH});
    m_scroll->m_contentLayer->setContentSize({width, totalH});

    if (rows.empty()) {
        auto msg = tracks.empty() ? "No tracks yet. Tap Files or Search/DL." : "No matches for your search.";
        auto empty = CCLabelBMFont::create(msg, "chatFont.fnt");
        empty->setScale(0.44f);
        empty->setAnchorPoint({0.5f, 0.5f});
        empty->setPosition({width / 2.f, totalH / 2.f});
        empty->setColor({150, 150, 150});
        empty->limitLabelWidth(width - 20.f, 0.44f, 0.1f);
        m_listMenu->addChild(empty);
        m_scroll->moveToTop();
        return;
    }

    for (size_t r = 0; r < rows.size(); ++r) {
        int idx = rows[r].index;
        auto const& t = rows[r].track;
        float y = totalH - rowH * (r + 0.5f);

        // row background
        auto rowBg = CCLayerColor::create(r % 2 == 0 ? musicThemeColor("row-a") : musicThemeColor("row-b"), width, rowH - 1.f);
        rowBg->setPosition({0.f, y - rowH / 2.f + 0.5f});
        m_listMenu->addChild(rowBg);

        bool isCurrent = (mgr.currentIndex() == idx);

        auto num = CCLabelBMFont::create(fmt::format("{:02}", idx + 1).c_str(), "chatFont.fnt");
        num->setAnchorPoint({0.f, 0.5f});
        num->setScale(0.32f);
        num->setPosition({4.f, y});
        num->setColor(isCurrent ? ccColor3B{70, 205, 225} : ccColor3B{120, 120, 120});
        m_listMenu->addChild(num);

        float rightReserved = 62.f; // space for ? and X
        float nameMaxW = std::max(60.f, width - 34.f - rightReserved);
        std::string name = t.name;
        // manual trim guard for very small widths
        auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        nameLabel->setAnchorPoint({0.f, 0.5f});
        nameLabel->setScale(0.28f);
        nameLabel->setPosition({30.f, y});
        nameLabel->limitLabelWidth(nameMaxW, 0.28f, 0.1f);
        if (isCurrent) nameLabel->setColor({30, 215, 96});
        m_listMenu->addChild(nameLabel);

        // clickable area to play
        auto hit = CCMenuItemSpriteExtra::create(
            CCLayerColor::create({0,0,0,0}, nameMaxW + 28.f, rowH - 2.f),
            this,
            menu_selector(MusicPlayerPopup::onPlayTrack)
        );
        hit->setPosition({(nameMaxW + 28.f) / 2.f + 2.f, y});
        hit->setTag(idx);
        m_listMenu->addChild(hit);

        // info button
        auto qSpr = ButtonSprite::create("?", "bigFont.fnt", "GJ_button_04.png", 0.6f);
        qSpr->setScale(0.34f);
        auto qBtn = CCMenuItemSpriteExtra::create(qSpr, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setPosition({width - 40.f, y});
        qBtn->setTag(idx);
        m_listMenu->addChild(qBtn);

        // remove button
        auto xSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.6f);
        xSpr->setScale(0.34f);
        auto xBtn = CCMenuItemSpriteExtra::create(xSpr, this, menu_selector(MusicPlayerPopup::onRemoveTrack));
        xBtn->setPosition({width - 16.f, y});
        xBtn->setTag(idx);
        m_listMenu->addChild(xBtn);
    }

    m_scroll->moveToTop();
}

void MusicPlayerPopup::onPlayStop(CCObject*) {
    auto& mgr = MusicManager::get();
    if (mgr.isPlaying()) {
        mgr.stop();
        mgr.setStatus("Stopped.");
        showMusictifyNotice("Playback stopped", NotificationIcon::Info);
    } else {
        if (mgr.currentIndex() < 0 && !mgr.tracks().empty()) mgr.selectIndex(0);
        if (!mgr.play()) {
            showMusictifyNotice(mgr.statusMessage().empty() ? "Could not start playback" : mgr.statusMessage(), NotificationIcon::Warning);
        } else {
            showMusictifyNotice("Now playing", NotificationIcon::Success);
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
                showMusictifyNotice("Track added to your library", NotificationIcon::Success);
            } else {
                showMusictifyNotice("Could not add that audio file", NotificationIcon::Warning);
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

void MusicPlayerPopup::onTheme(CCObject*) {
    // Keep the cycle aligned with every palette supported by musicThemeColor().
    static std::vector<std::string> const themes = {
        "ocean", "purple", "sunset", "forest", "midnight",
        "rose", "neon", "ice", "gold", "mono"
    };
    auto current = Mod::get()->getSettingValue<std::string>("music-theme");
    auto it = std::find(themes.begin(), themes.end(), current);
    auto next = (it == themes.end() || ++it == themes.end()) ? themes.front() : *it;
    Mod::get()->setSettingValue<std::string>("music-theme", next);

    auto displayName = next == "mono" ? "monochrome" : next;
    FLAlertLayer::create(
        "Musictify Theme",
        fmt::format("Theme set to <cy>{}</c>. Reopen Musictify to apply it everywhere.", displayName).c_str(),
        "OK"
    )->show();
}

void MusicPlayerPopup::onOpenAI(CCObject*) {
    auto popup = AIChatPopup::create();
    if (popup) popup->show();
}

void MusicPlayerPopup::onGuidelines(CCObject*) {
    std::string rules =
        "<cg>Musictify Rules & Guidelines</c>\n\n"
        "<cy>1.</c> Only import/download music you own or have permission to use.\n"
        "<cy>2.</c> This mod plays files from your device; it does not host or share music.\n"
        "<cy>3.</c> Keep volume at a safe level.\n"
        "<cy>4.</c> If a track won't play, make sure the file still exists and is a supported format (.mp3/.ogg/.wav/.m4a).\n"
        "<cy>5.</c> Respect community and platform rules when using custom audio.\n\n"
        "<cl>Made by DominalDogPie</c>\n<co>This mod was made by AI.</c>";
    FLAlertLayer::create("Rules & Guidelines", rules.c_str(), "OK")->show();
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
    showMusictifyNotice("Track removed", NotificationIcon::Info);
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
            showMusictifyNotice("Music download failed", NotificationIcon::Error);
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
            showMusictifyNotice("Download complete - track added", NotificationIcon::Success);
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
