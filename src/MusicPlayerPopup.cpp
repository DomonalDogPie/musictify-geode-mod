#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include <Geode/ui/ScrollLayer.hpp>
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
#include <cstring>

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

static std::string addedAtString(std::int64_t timestamp) {
    if (timestamp <= 0) return "Added: unknown";
    std::time_t tt = static_cast<std::time_t>(timestamp);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &tt);
#else
    localtime_r(&tt, &tm);
#endif
    char buf[64];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", &tm)) return fmt::format("Added: {}", buf);
    return "Added: unknown";
}

static std::string toLowerStr(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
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

static int musictifyTheme() {
    return std::clamp(Mod::get()->getSavedValue<int>("player-theme", 0), 0, 2);
}

// Three distinct visual systems: Spotify-inspired green/charcoal,
// YouTube Music-inspired red/near-black, and Apple Music-inspired rose/white.
static ccColor4B playerPanelColor() {
    if (musictifyTheme() == 1) return {255, 255, 255, 255};
    if (musictifyTheme() == 2) return {18, 18, 18, 255};
    return {24, 24, 24, 255};
}
static ccColor4B playerListColor() {
    if (musictifyTheme() == 1) return {248, 248, 250, 255};
    if (musictifyTheme() == 2) return {28, 28, 28, 255};
    return {12, 12, 12, 255};
}
static ccColor4B playerRowColor(bool alternate) {
    if (musictifyTheme() == 1) return alternate ? ccColor4B{242, 242, 247, 255} : ccColor4B{250, 250, 252, 255};
    if (musictifyTheme() == 2) return alternate ? ccColor4B{34, 34, 34, 255} : ccColor4B{24, 24, 24, 255};
    return alternate ? ccColor4B{20, 20, 20, 255} : ccColor4B{30, 30, 30, 255};
}
static ccColor3B playerAccentColor() {
    if (musictifyTheme() == 1) return {250, 45, 85};
    if (musictifyTheme() == 2) return {255, 45, 65};
    return {30, 215, 96};
}
static ccColor3B playerTextColor() {
    return musictifyTheme() == 1 ? ccColor3B{28, 28, 30} : ccColor3B{245, 245, 245};
}
static ccColor3B playerMutedColor() {
    return musictifyTheme() == 1 ? ccColor3B{115, 115, 122} : ccColor3B{165, 165, 170};
}

// Shared themed backdrop for the player and its related dialogs. All decoration
// stays inside the inset panel so it never sits behind or outside the popup.
static void addThemeBackground(CCNode* target, CCSize size) {
    if (!target) return;

    constexpr float inset = 8.f;
    float panelW = std::max(1.f, size.width - inset * 2.f);
    float panelH = std::max(1.f, size.height - inset * 2.f);

    ccColor4B top;
    ccColor4B bottom;
    if (musictifyTheme() == 1) {
        top = {255, 250, 252, 255};
        bottom = {239, 231, 238, 255};
    } else if (musictifyTheme() == 2) {
        top = {48, 15, 23, 255};
        bottom = {10, 10, 13, 255};
    } else {
        top = {20, 58, 39, 255};
        bottom = {9, 17, 15, 255};
    }

    auto panel = CCLayerGradient::create(top, bottom, {0.f, -1.f});
    panel->setContentSize({panelW, panelH});
    panel->setPosition({inset, inset});
    panel->setID("musictify-theme-background");
    target->addChild(panel, -10);

    auto accentColor = playerAccentColor();
    auto upperGlow = CCLayerColor::create(
        ccColor4B{accentColor.r, accentColor.g, accentColor.b, 28},
        panelW * 0.34f, 4.f
    );
    upperGlow->setPosition({panelW * 0.63f, panelH - 10.f});
    panel->addChild(upperGlow);
    upperGlow->runAction(CCRepeatForever::create(CCSequence::create(
        CCFadeTo::create(2.4f, 10),
        CCFadeTo::create(2.4f, 32),
        nullptr
    )));

    auto lowerGlow = CCLayerColor::create(
        ccColor4B{accentColor.r, accentColor.g, accentColor.b, 15},
        panelW * 0.22f, 3.f
    );
    lowerGlow->setPosition({panelW * 0.70f, 16.f});
    panel->addChild(lowerGlow);
    lowerGlow->runAction(CCRepeatForever::create(CCSequence::create(
        CCFadeTo::create(3.f, 6),
        CCFadeTo::create(3.f, 21),
        nullptr
    )));

    auto accent = CCLayerColor::create(
        ccColor4B{accentColor.r, accentColor.g, accentColor.b, 255},
        4.f, panelH
    );
    accent->setPosition({inset, inset});
    target->addChild(accent, -9);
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
    // Keep the primary player inset and within the viewport on every aspect ratio.
    float w = std::clamp(win.width - 36.f, 280.f, 1000.f);
    float h = std::clamp(win.height - 28.f, 240.f, 660.f);
    w = std::min(w, std::max(1.f, win.width - 24.f));
    h = std::min(h, std::max(1.f, win.height - 24.f));
    return {w, h};
}

static CCSize popupSizeWithinScreen(float maxWidth, float maxHeight,
                                    float minWidth, float minHeight) {
    auto win = CCDirector::get()->getWinSize();
    float w = std::clamp(win.width - 24.f, minWidth, maxWidth);
    float h = std::clamp(win.height - 24.f, minHeight, maxHeight);
    w = std::min(w, std::max(1.f, win.width - 24.f));
    h = std::min(h, std::max(1.f, win.height - 24.f));
    return {w, h};
}

bool MusicPlayerPopup::init() {
    auto ps = popupSizeForScreen();
    if (!Popup::init(ps.width, ps.height)) return false;
    this->setTitle("Musictify");
    if (m_title) m_title->setVisible(false);
    if (m_closeBtn) m_closeBtn->setVisible(false);

    auto& mgr = MusicManager::get();
    mgr.load();

    auto cs = m_mainLayer->getContentSize();
    float pad = 8.f;
    float left = pad + 8.f;
    float right = cs.width - pad - 8.f;
    float contentW = right - left;

    // The whole visual treatment is inset within the Musictify panel.
    addThemeBackground(m_mainLayer, cs);

    // Header: exit left, Files/Search right, centered product name and version.
    auto topMenu = CCMenu::create();
    topMenu->setPosition({0, 0});
    m_mainLayer->addChild(topMenu);

    auto exitSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.72f);
    exitSpr->setScale(0.42f);
    auto exitBtn = CCMenuItemSpriteExtra::create(exitSpr, this, menu_selector(MusicPlayerPopup::onClose));
    exitBtn->setPosition({left + 18.f, cs.height - 27.f});
    topMenu->addChild(exitBtn);

    float topButtonScale = std::clamp(contentW / 760.f, 0.24f, 0.40f);
    float headerButtonGap = std::clamp(contentW * 0.27f, 54.f, 70.f);
    float filesX = right - 32.f;
    float searchX = filesX - headerButtonGap;
    float titleScale = std::clamp(contentW / 560.f, 0.40f, 0.62f);
    float titleMaxW = std::max(36.f, std::min(contentW * 0.52f, searchX - left - 22.f));

    auto title = CCLabelBMFont::create("Musictify", "goldFont.fnt");
    title->setAnchorPoint({0.5f, 0.5f});
    title->setScale(titleScale);
    title->setPosition({cs.width * 0.5f, cs.height - 25.f});
    title->setColor(playerAccentColor());
    title->limitLabelWidth(titleMaxW, titleScale, 0.1f);
    m_mainLayer->addChild(title);

    auto version = CCLabelBMFont::create("(V0.0.0)", "chatFont.fnt");
    version->setAnchorPoint({0.5f, 0.5f});
    version->setScale(0.30f);
    version->setPosition({cs.width * 0.5f, cs.height - 46.f});
    version->setColor(playerMutedColor());
    version->limitLabelWidth(titleMaxW, 0.30f, 0.1f);
    m_mainLayer->addChild(version);

    auto filesSpr = ButtonSprite::create("Files", "bigFont.fnt", "GJ_button_05.png", 0.72f);
    filesSpr->setScale(topButtonScale);
    auto filesBtn = CCMenuItemSpriteExtra::create(filesSpr, this, menu_selector(MusicPlayerPopup::onFiles));
    filesBtn->setPosition({filesX, cs.height - 27.f});
    topMenu->addChild(filesBtn);

    auto searchSpr = ButtonSprite::create("Search", "bigFont.fnt", "GJ_button_04.png", 0.72f);
    searchSpr->setScale(topButtonScale);
    auto searchBtn = CCMenuItemSpriteExtra::create(searchSpr, this, menu_selector(MusicPlayerPopup::onSearch));
    searchBtn->setPosition({searchX, cs.height - 27.f});
    topMenu->addChild(searchBtn);

    // Main transport/settings row.
    float toolbarY = cs.height - 82.f;
    m_actionsMenu = CCMenu::create();
    m_actionsMenu->setPosition({0, 0});
    m_mainLayer->addChild(m_actionsMenu);

    float toolbarGap = contentW / 5.f;
    float toolbarStart = left + toolbarGap * 0.5f;
    m_playButtonPosition = CCPoint{toolbarStart, toolbarY};
    m_playButtonScale = std::clamp(toolbarGap / 118.f, 0.30f, 0.46f);
    auto addToolbarButton = [&](char const* label, SEL_MenuHandler sel, int index, char const* bg) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.72f);
        spr->setScale(m_playButtonScale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({toolbarStart + toolbarGap * index, toolbarY});
        m_actionsMenu->addChild(btn);
        return btn;
    };
    addToolbarButton("Up", menu_selector(MusicPlayerPopup::onPrev), 0, "GJ_button_04.png");
    addToolbarButton("Down", menu_selector(MusicPlayerPopup::onNext), 1, "GJ_button_04.png");

    auto playSpr = ButtonSprite::create("Play", "bigFont.fnt", "GJ_button_01.png", 0.72f);
    playSpr->setScale(m_playButtonScale);
    m_playButtonPosition = CCPoint{toolbarStart + toolbarGap * 2.f, toolbarY};
    m_playButton = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MusicPlayerPopup::onPlay));
    m_playButton->setPosition(m_playButtonPosition);
    m_actionsMenu->addChild(m_playButton);

    addToolbarButton("!", menu_selector(MusicPlayerPopup::onGuidelines), 3, "GJ_button_04.png");
    addToolbarButton("Settings", menu_selector(MusicPlayerPopup::onSettings), 4, "GJ_button_05.png");

    // The small instruction strip sits directly below the transport controls.
    auto instructionsTitle = CCLabelBMFont::create("INSTRUCTIONS", "chatFont.fnt");
    instructionsTitle->setScale(0.29f);
    instructionsTitle->setColor(playerAccentColor());
    instructionsTitle->setAnchorPoint({0.f, 0.5f});
    instructionsTitle->setPosition({left + 8.f, toolbarY - 19.f});
    m_mainLayer->addChild(instructionsTitle);

    auto instructionsText = CCLabelBMFont::create(
        "Files: upload music   •   Search: find music   •   Tap a row: play   •   ?: info   •   X: delete",
        "chatFont.fnt"
    );
    instructionsText->setScale(0.25f);
    instructionsText->setColor(playerMutedColor());
    instructionsText->setAnchorPoint({0.f, 0.5f});
    instructionsText->setPosition({left + 8.f, toolbarY - 34.f});
    instructionsText->limitLabelWidth(contentW - 16.f, 0.25f, 0.1f);
    m_mainLayer->addChild(instructionsText);

    // Adaptive layout: preserve a dedicated now-playing footer below the library.
    float bottomH = std::clamp(cs.height * 0.16f, 64.f, 100.f);
    float listTop = toolbarY - 48.f;
    float listBottom = pad + bottomH + 12.f;
    float listH = std::max(32.f, listTop - listBottom);

    // Now playing area
    auto nowBg = CCLayerColor::create(playerPanelColor(), contentW, bottomH - 6.f);
    nowBg->setPosition({left, pad + 6.f});
    m_mainLayer->addChild(nowBg);

    m_nowLabel = CCLabelBMFont::create("No track selected", "bigFont.fnt");
    m_nowLabel->setAnchorPoint({0.f, 0.5f});
    m_nowLabel->setScale(0.34f);
    m_nowLabel->setColor(playerTextColor());
    m_nowLabel->setPosition({left + 14.f, pad + bottomH - 20.f});
    m_nowLabel->limitLabelWidth(contentW - 28.f, 0.32f, 0.1f);
    m_mainLayer->addChild(m_nowLabel);

    m_subLabel = CCLabelBMFont::create("Made by AI - local music player", "chatFont.fnt");
    m_subLabel->setAnchorPoint({0.f, 0.5f});
    m_subLabel->setScale(0.32f);
    m_subLabel->setPosition({left + 14.f, pad + bottomH - 40.f});
    m_subLabel->setColor(playerMutedColor());
    m_subLabel->limitLabelWidth(contentW - 28.f, 0.32f, 0.1f);
    m_mainLayer->addChild(m_subLabel);

    m_statusLabel = CCLabelBMFont::create("Ready", "chatFont.fnt");
    m_statusLabel->setAnchorPoint({0.f, 0.5f});
    m_statusLabel->setScale(0.30f);
    m_statusLabel->setPosition({left + 14.f, pad + 16.f});
    m_statusLabel->setColor(playerAccentColor());
    m_statusLabel->limitLabelWidth(contentW - 28.f, 0.30f, 0.1f);
    m_mainLayer->addChild(m_statusLabel);

    // Playlist area
    auto listBg = CCLayerColor::create(playerListColor(), contentW, listH);
    listBg->setPosition({left, listBottom});
    m_mainLayer->addChild(listBg);

    float listHeaderY = listBottom + listH + 8.f;
    auto listTitle = CCLabelBMFont::create("YOUR MUSIC LIBRARY", "chatFont.fnt");
    listTitle->setAnchorPoint({0.f, 0.5f});
    listTitle->setScale(std::clamp(contentW / 700.f, 0.28f, 0.36f));
    listTitle->setPosition({left + 8.f, listHeaderY});
    listTitle->setColor(playerMutedColor());
    listTitle->limitLabelWidth(contentW * 0.46f, 0.36f, 0.1f);
    m_mainLayer->addChild(listTitle);

    // The hint is omitted on very narrow panels rather than colliding with the heading.
    if (contentW >= 300.f) {
        auto hintText = contentW < 380.f
            ? "Tap track  •  ? info  •  X remove"
            : "Select to play  •  ? details  •  X remove";
        auto listHint = CCLabelBMFont::create(hintText, "chatFont.fnt");
        listHint->setAnchorPoint({1.f, 0.5f});
        listHint->setScale(std::clamp(contentW / 1050.f, 0.20f, 0.27f));
        listHint->setPosition({right - 6.f, listHeaderY});
        listHint->setColor(playerMutedColor());
        listHint->limitLabelWidth(contentW * 0.50f, 0.27f, 0.1f);
        m_mainLayer->addChild(listHint);
    }

    float scrollW = contentW - 8.f;
    float scrollH = std::max(24.f, listH - 8.f);
    m_scroll = geode::ScrollLayer::create({scrollW, scrollH});
    m_scroll->setPosition({left + 4.f, listBottom + 4.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({scrollW, scrollH});
    // CCMenu defaults to a centered anchor; this menu uses scroll-content coordinates.
    // Anchor it at the bottom-left so playlist rows stay inside the scroll viewport.
    m_listMenu->setAnchorPoint({0.f, 0.f});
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
    if (m_actionsMenu) {
        if (m_playButton) {
            m_actionsMenu->removeChild(m_playButton, true);
            m_playButton = nullptr;
        }
        bool playing = mgr.isPlaying();
        auto playSpr = ButtonSprite::create(playing ? "Stop" : "Play", "bigFont.fnt",
            playing ? "GJ_button_06.png" : "GJ_button_01.png", 0.72f);
        playSpr->setScale(m_playButtonScale);
        m_playButton = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MusicPlayerPopup::onPlay));
        m_playButton->setPosition(m_playButtonPosition);
        m_actionsMenu->addChild(m_playButton);
    }
    auto cur = mgr.currentTrack();
    auto cs = m_mainLayer->getContentSize();
    float contentW = cs.width - 32.f;

    if (cur) {
        m_nowLabel->setString(fmt::format("{}", cur->name).c_str());
        m_nowLabel->limitLabelWidth(contentW - 28.f, 0.34f, 0.1f);
        m_subLabel->setString(mgr.isPlaying() ? "Now playing" : "Paused / selected");
        m_subLabel->setColor(mgr.isPlaying() ? playerAccentColor() : ccColor3B{160, 160, 160});
    } else {
        m_nowLabel->setString("No track selected");
        m_subLabel->setString("Import with Files or Search/DL");
        m_subLabel->setColor({160, 160, 160});
    }
    m_subLabel->limitLabelWidth(contentW - 28.f, 0.34f, 0.1f);

    auto status = mgr.statusMessage();
    if (status.empty()) status = "Ready";
    m_statusLabel->setString(status.c_str());
    m_statusLabel->limitLabelWidth(contentW - 28.f, 0.32f, 0.1f);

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

    // Display newest additions first without changing the manager's internal indices.
    std::reverse(rows.begin(), rows.end());

    float rowH = 46.f;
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
        empty->setColor(playerMutedColor());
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
        auto rowBg = CCLayerColor::create(playerRowColor(r % 2 != 0), width, rowH - 1.f);
        rowBg->setPosition({0.f, y - rowH / 2.f + 0.5f});
        m_listMenu->addChild(rowBg);

        bool isCurrent = (mgr.currentIndex() == idx);

        // Number tracks 1-100 in newest-first display order (1 is newest).
        auto numberLabel = CCLabelBMFont::create(fmt::format("{}.", static_cast<int>(r) + 1).c_str(), "bigFont.fnt");
        numberLabel->setAnchorPoint({0.5f, 0.5f});
        numberLabel->setScale(0.27f);
        numberLabel->setPosition({numberColumnW * 0.5f, y});
        numberLabel->setColor(playerMutedColor());
        m_listMenu->addChild(numberLabel);

        // Reserve fixed columns for numbering and action buttons, then clamp
        // the title column to the real viewport so long names cannot hit the controls.
            // Fixed number column + text column + two non-overlapping action columns.
        // Keeping all row elements in these columns prevents the old drifting/overlap bug.
        constexpr float numberColumnW = 30.f;
        constexpr float actionColumnW = 64.f;
        float textX = numberColumnW + 7.f;
        float nameMaxW = std::max(28.f, width - textX - actionColumnW - 8.f);
        std::string name = t.name;
        auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        nameLabel->setAnchorPoint({0.f, 0.5f});
        nameLabel->setScale(0.30f);
        nameLabel->setPosition({textX, y + 7.f});
        nameLabel->limitLabelWidth(nameMaxW, 0.30f, 0.1f);
        nameLabel->setColor(isCurrent ? playerAccentColor() : playerTextColor());
        m_listMenu->addChild(nameLabel);

        auto addedLabel = CCLabelBMFont::create(addedAtString(t.addedAt).c_str(), "chatFont.fnt");
        addedLabel->setAnchorPoint({0.f, 0.5f});
        addedLabel->setScale(0.25f);
        addedLabel->setPosition({textX, y - 9.f});
        addedLabel->setColor(playerMutedColor());
        addedLabel->limitLabelWidth(nameMaxW, 0.25f, 0.1f);
        m_listMenu->addChild(addedLabel);

        auto hit = CCMenuItemSpriteExtra::create(
            CCLayerColor::create({0,0,0,0}, nameMaxW + 8.f, rowH - 2.f),
            this,
            menu_selector(MusicPlayerPopup::onPlayTrack)
        );
        hit->setPosition({textX + (nameMaxW + 8.f) * 0.5f, y});
        hit->setTag(idx);
        m_listMenu->addChild(hit);

        // info button
        auto qSpr = ButtonSprite::create("?", "bigFont.fnt", "GJ_button_04.png", 0.6f);
        qSpr->setScale(0.46f);
        auto qBtn = CCMenuItemSpriteExtra::create(qSpr, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setPosition({width - 44.f, y});
        qBtn->setTag(idx);
        m_listMenu->addChild(qBtn);

        // remove button
        auto xSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.6f);
        xSpr->setScale(0.46f);
        auto xBtn = CCMenuItemSpriteExtra::create(xSpr, this, menu_selector(MusicPlayerPopup::onRemoveTrack));
        xBtn->setPosition({width - 17.f, y});
        xBtn->setTag(idx);
        m_listMenu->addChild(xBtn);
    }

    m_scroll->moveToTop();
}

void MusicPlayerPopup::onStop(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.stop();
    mgr.setStatus("Stopped.");
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onPlay(CCObject*) {
    auto& mgr = MusicManager::get();
    if (mgr.isPlaying()) {
        mgr.stop();
    } else {
        if (mgr.currentIndex() < 0 && !mgr.tracks().empty()) mgr.selectIndex(0);
        mgr.play();
    }
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onPrev(CCObject*) {
    auto& mgr = MusicManager::get();
    // Up means the previous track; keep button semantics consistent and wrap safely.
    mgr.prev();
    refreshControls();
    refreshList(m_filter);
}

void MusicPlayerPopup::onNext(CCObject*) {
    auto& mgr = MusicManager::get();
    // Down means the next track.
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

void MusicPlayerPopup::onAudioEffects(CCObject*) {
    auto popupSize = popupSizeWithinScreen(430.f, 330.f, 280.f, 250.f);
    auto popup = SimplePopup::create(popupSize.width, popupSize.height, "Audio Effects");
    if (!popup) return;
    auto cs = popup->m_mainLayer->getContentSize();
    addThemeBackground(popup->m_mainLayer, cs);
    auto& mgr = MusicManager::get();

    auto title = CCLabelBMFont::create("AUDIO VISUALIZER & EFFECTS", "bigFont.fnt");
    title->setScale(0.48f);
    title->setColor(playerAccentColor());
    title->setPosition({cs.width / 2.f, cs.height - 42.f});
    popup->m_mainLayer->addChild(title);

    auto speedLabel = CCLabelBMFont::create("", "bigFont.fnt");
    speedLabel->setScale(0.42f);
    speedLabel->setColor(playerTextColor());
    speedLabel->setPosition({cs.width / 2.f, cs.height - 92.f});
    popup->m_mainLayer->addChild(speedLabel);

    auto volumeLabel = CCLabelBMFont::create("", "bigFont.fnt");
    volumeLabel->setScale(0.42f);
    volumeLabel->setColor(playerTextColor());
    volumeLabel->setPosition({cs.width / 2.f, cs.height - 166.f});
    popup->m_mainLayer->addChild(volumeLabel);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    popup->m_mainLayer->addChild(menu);
    auto refresh = [speedLabel, volumeLabel, &mgr]() {
        speedLabel->setString(fmt::format("Speed: {:.1f}x", mgr.playbackSpeed()).c_str());
        volumeLabel->setString(fmt::format("Volume: {}%", static_cast<int>(mgr.volume() * 100.f + 0.5f)).c_str());
    };
    auto add = [menu](char const* label, CCPoint pos, std::function<void()> cb) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", "GJ_button_01.png", 0.72f);
        spr->setScale(0.40f);
        auto item = CCMenuItemExt::createSpriteExtra(spr, [cb](auto) { cb(); });
        item->setPosition(pos);
        menu->addChild(item);
    };
    float w = cs.width;
    float speedY = cs.height - 120.f;
    float volumeY = cs.height - 194.f;
    add("0.0x", {w * 0.12f, speedY}, [&mgr, refresh]() { mgr.setPlaybackSpeed(0.f); refresh(); });
    add("0.5x", {w * 0.31f, speedY}, [&mgr, refresh]() { mgr.setPlaybackSpeed(0.5f); refresh(); });
    add("1.0x", {w * 0.50f, speedY}, [&mgr, refresh]() { mgr.setPlaybackSpeed(1.f); refresh(); });
    add("1.5x", {w * 0.69f, speedY}, [&mgr, refresh]() { mgr.setPlaybackSpeed(1.5f); refresh(); });
    add("2.0x", {w * 0.88f, speedY}, [&mgr, refresh]() { mgr.setPlaybackSpeed(2.f); refresh(); });
    add("- Vol", {w * 0.34f, volumeY}, [&mgr, refresh]() { mgr.setVolume(mgr.volume() - 0.1f); refresh(); });
    add("+ Vol", {w * 0.66f, volumeY}, [&mgr, refresh]() { mgr.setVolume(mgr.volume() + 0.1f); refresh(); });

    auto note = CCLabelBMFont::create("0.0x pauses audio. Speed changes also affect pitch. Volume adjusts in 10% steps.", "chatFont.fnt");
    note->setScale(0.30f);
    note->setColor(playerMutedColor());
    note->setWidth(cs.width - 30.f);
    note->setAlignment(kCCTextAlignmentCenter);
    note->setPosition({cs.width / 2.f, 48.f});
    popup->m_mainLayer->addChild(note);

    auto closeSpr = ButtonSprite::create("Close", "bigFont.fnt", "GJ_button_04.png", 0.72f);
    closeSpr->setScale(0.40f);
    auto close = CCMenuItemExt::createSpriteExtra(closeSpr, [popup](auto) { popup->removeFromParentAndCleanup(true); });
    close->setPosition({cs.width / 2.f, 18.f});
    menu->addChild(close);
    refresh();
    popup->show();
}

void MusicPlayerPopup::onSearch(CCObject*) {
    auto popupSize = popupSizeWithinScreen(420.f, 310.f, 280.f, 250.f);
    auto popup = SimplePopup::create(popupSize.width, popupSize.height, "Search Music");
    if (!popup) return;

    auto cs = popup->m_mainLayer->getContentSize();
    addThemeBackground(popup->m_mainLayer, cs);
    auto info = CCLabelBMFont::create(
        "Search by song name, or paste a direct audio-file URL.\n"
        "Only audio files you own or are allowed to download can be imported.\n"
        "Video/streaming-page URLs cannot be converted by Musictify.",
        "chatFont.fnt"
    );
    info->setScale(0.36f);
    info->setWidth(cs.width - 34.f);
    info->setAlignment(kCCTextAlignmentCenter);
    info->setPosition({cs.width / 2.f, cs.height - 62.f});
    popup->m_mainLayer->addChild(info);

    float inputW = std::max(170.f, cs.width - 56.f);
    auto input = geode::TextInput::create(inputW, "Song name or direct audio URL...", "chatFont.fnt");
    input->setPosition({cs.width / 2.f, cs.height - 126.f});
    input->setScale(std::min(0.76f, (cs.width - 44.f) / (inputW + 18.f)));
    popup->m_mainLayer->addChild(input);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    popup->m_mainLayer->addChild(menu);

    auto searchInput = input;
    auto searchBtnSpr = ButtonSprite::create("Search", "bigFont.fnt", "GJ_button_01.png", 0.75f);
    searchBtnSpr->setScale(0.48f);
    auto searchBtn = CCMenuItemExt::createSpriteExtra(searchBtnSpr, [searchInput](auto) {
        auto value = searchInput->getString();
        if (value.empty()) {
            FLAlertLayer::create("Musictify", "Enter a song name to search for.", "OK")->show();
            return;
        }
        std::string enc;
        enc.reserve(value.size() * 3);
        for (unsigned char c : value) {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') enc.push_back((char)c);
            else if (c == ' ') enc += "%20";
            else {
                char buf[4];
                std::snprintf(buf, sizeof(buf), "%%%02X", c);
                enc += buf;
            }
        }
        web::openLinkInBrowser("https://music.youtube.com/search?q=" + enc);
    });
    searchBtn->setPosition({cs.width * 0.28f, 72.f});
    menu->addChild(searchBtn);

    Ref<MusicPlayerPopup> self = this;
    Ref<SimplePopup> popupRef = popup;
    auto downloadBtnSpr = ButtonSprite::create("Download", "bigFont.fnt", "GJ_button_05.png", 0.75f);
    downloadBtnSpr->setScale(0.48f);
    auto downloadBtn = CCMenuItemExt::createSpriteExtra(downloadBtnSpr, [self, popupRef, searchInput](auto) {
        if (!self) return;
        auto value = searchInput->getString();
        if (value.empty()) {
            FLAlertLayer::create("Musictify", "Paste a direct audio-file URL first.", "OK")->show();
            return;
        }
        auto lower = toLowerStr(value);
        if (lower.rfind("https://", 0) != 0 && lower.rfind("http://", 0) != 0) {
            FLAlertLayer::create("Musictify", "For song names, use Search. Download needs a direct audio-file URL.", "OK")->show();
            return;
        }
        auto pathOnly = lower.substr(0, lower.find('?'));
        auto hash = pathOnly.find('#');
        if (hash != std::string::npos) pathOnly = pathOnly.substr(0, hash);
        bool audioURL = false;
        for (auto ext : {".mp3", ".ogg", ".wav", ".m4a", ".flac"}) {
            if (pathOnly.size() >= std::strlen(ext) && pathOnly.compare(pathOnly.size() - std::strlen(ext), std::strlen(ext), ext) == 0) {
                audioURL = true;
                break;
            }
        }
        if (!audioURL) {
            FLAlertLayer::create("Musictify", "That does not look like a direct audio file. Video pages and streaming links cannot be converted here. Use an authorized direct MP3, OGG, WAV, M4A, or FLAC link.", "OK")->show();
            return;
        }
        if (MusicManager::get().tracks().size() >= 100) {
            FLAlertLayer::create("Musictify", "Your playlist is full (100 tracks max). Remove a track first.", "OK")->show();
            return;
        }
        self->doDownloadFromUrl(value, "");
        popupRef->removeFromParentAndCleanup(true);
    });
    downloadBtn->setPosition({cs.width * 0.72f, 72.f});
    menu->addChild(downloadBtn);

    auto cancelBtnSpr = ButtonSprite::create("Cancel", "bigFont.fnt", "GJ_button_04.png", 0.75f);
    cancelBtnSpr->setScale(0.42f);
    auto cancelBtn = CCMenuItemExt::createSpriteExtra(cancelBtnSpr, [popupRef](auto) {
        if (popupRef) popupRef->removeFromParentAndCleanup(true);
    });
    cancelBtn->setPosition({cs.width / 2.f, 28.f});
    menu->addChild(cancelBtn);

    popup->show();
}

void MusicPlayerPopup::onSettings(CCObject*) {
    auto popupSize = popupSizeWithinScreen(620.f, 410.f, 280.f, 270.f);
    auto popup = SimplePopup::create(popupSize.width, popupSize.height, "Personalize Musictify");
    if (!popup) return;
    auto cs = popup->m_mainLayer->getContentSize();
    addThemeBackground(popup->m_mainLayer, cs);
    auto currentTheme = musictifyTheme();

    auto heading = CCLabelBMFont::create("CHOOSE YOUR MUSIC EXPERIENCE", "bigFont.fnt");
    heading->setScale(std::clamp(cs.width / 850.f, 0.30f, 0.52f));
    heading->setColor(playerAccentColor());
    heading->limitLabelWidth(cs.width - 28.f, 0.52f, 0.1f);
    heading->setPosition({cs.width / 2.f, cs.height - 42.f});
    popup->m_mainLayer->addChild(heading);

    auto description = CCLabelBMFont::create("Three complete color styles. Your selection saves automatically.", "chatFont.fnt");
    description->setScale(std::clamp(cs.width / 1150.f, 0.27f, 0.36f));
    description->setColor(playerMutedColor());
    description->limitLabelWidth(cs.width - 32.f, 0.36f, 0.1f);
    description->setPosition({cs.width / 2.f, cs.height - 66.f});
    popup->m_mainLayer->addChild(description);

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    popup->m_mainLayer->addChild(menu);

    Ref<MusicPlayerPopup> self = this;
    struct ThemePreview {
        int id;
        char const* name;
        char const* subtitle;
        ccColor4B background;
        ccColor4B surface;
        ccColor3B accent;
        ccColor3B text;
    };
    ThemePreview themes[] = {
        {0, "Spotify-like", "Deep charcoal  •  green", {24,24,24,255}, {42,42,42,255}, {30,215,96}, {245,245,245}},
        {2, "YouTube Music", "Dark  •  vivid red", {18,18,18,255}, {40,40,40,255}, {255,45,65}, {245,245,245}},
        {1, "Apple Music-like", "Bright  •  rose", {255,255,255,255}, {242,242,247,255}, {250,45,85}, {28,28,30}}
    };

    float gap = 9.f;
    bool stackedCards = cs.width < 430.f && cs.height >= 330.f;
    float cardW = stackedCards ? cs.width - 40.f : (cs.width - 44.f - gap * 2.f) / 3.f;
    float cardH = stackedCards ? 60.f : std::clamp(cs.height * 0.43f, 110.f, 152.f);
    for (int i = 0; i < 3; ++i) {
        auto const& theme = themes[i];
        float x = stackedCards ? cs.width * 0.5f : 22.f + cardW * 0.5f + i * (cardW + gap);
        float cardY = stackedCards
            ? cs.height - 112.f - i * 70.f
            : cs.height * 0.49f;

        auto card = CCLayerGradient::create(theme.background, theme.surface, {0.f, -1.f});
        card->setContentSize({cardW, cardH});
        card->setPosition({x - cardW * 0.5f, cardY - cardH * 0.5f});
        popup->m_mainLayer->addChild(card, 0);

        if (stackedCards) {
            auto accentBar = CCLayerColor::create(
                ccColor4B{theme.accent.r, theme.accent.g, theme.accent.b, 255}, 5.f, cardH - 14.f
            );
            accentBar->setPosition({8.f, 7.f});
            card->addChild(accentBar);

            auto previewTitle = CCLabelBMFont::create(theme.name, "bigFont.fnt");
            previewTitle->setAnchorPoint({0.f, 0.5f});
            previewTitle->setScale(0.34f);
            previewTitle->setColor(theme.text);
            previewTitle->setPosition({22.f, cardH * 0.68f});
            previewTitle->limitLabelWidth(cardW - 112.f, 0.34f, 0.1f);
            card->addChild(previewTitle);

            auto sub = CCLabelBMFont::create(theme.subtitle, "chatFont.fnt");
            sub->setAnchorPoint({0.f, 0.5f});
            sub->setScale(0.25f);
            sub->setColor(theme.text);
            sub->setPosition({22.f, cardH * 0.28f});
            sub->limitLabelWidth(cardW - 112.f, 0.25f, 0.1f);
            card->addChild(sub);
        } else {
            auto cover = CCLayerColor::create(
                ccColor4B{theme.accent.r, theme.accent.g, theme.accent.b, 255},
                cardW - 22.f, cardH * 0.38f
            );
            cover->setPosition({11.f, cardH * 0.51f});
            card->addChild(cover);

            auto bar = CCLayerColor::create(theme.background, cardW - 22.f, 7.f);
            bar->setPosition({11.f, cardH * 0.25f});
            card->addChild(bar);

            auto previewTitle = CCLabelBMFont::create(theme.name, "bigFont.fnt");
            previewTitle->setScale(std::clamp(cardW / 210.f, 0.24f, 0.34f));
            previewTitle->setColor(theme.text);
            previewTitle->setPosition({cardW * 0.5f, cardH * 0.14f});
            previewTitle->limitLabelWidth(cardW - 10.f, 0.34f, 0.1f);
            card->addChild(previewTitle);

            auto sub = CCLabelBMFont::create(theme.subtitle, "chatFont.fnt");
            sub->setScale(std::clamp(cardW / 320.f, 0.19f, 0.25f));
            sub->setColor(theme.text);
            sub->setPosition({cardW * 0.5f, cardH * 0.045f});
            sub->limitLabelWidth(cardW - 10.f, 0.25f, 0.1f);
            card->addChild(sub);
        }

        auto choose = ButtonSprite::create(currentTheme == theme.id ? "Selected" : "Choose", "bigFont.fnt",
            currentTheme == theme.id ? "GJ_button_01.png" : "GJ_button_05.png", 0.68f);
        choose->setScale(stackedCards ? 0.38f : std::clamp(cardW / 150.f, 0.34f, 0.50f));
        auto item = CCMenuItemExt::createSpriteExtra(choose, [self, themeID = theme.id](auto) {
            if (!self) return;
            Mod::get()->setSavedValue<int>("player-theme", themeID);
            self->onClose(nullptr);
            auto fresh = MusicPlayerPopup::create();
            if (fresh) fresh->show();
        });
        item->setPosition(stackedCards
            ? CCPoint{x + cardW * 0.5f - 43.f, cardY}
            : CCPoint{x, cardY - cardH * 0.5f - 20.f});
        menu->addChild(item);
    }

    auto uploadSpr = ButtonSprite::create("Change Floating Icon", "bigFont.fnt", "GJ_button_04.png", 0.72f);
    uploadSpr->setScale(std::clamp(cs.width / 760.f, 0.40f, 0.58f));
    auto uploadBtn = CCMenuItemExt::createSpriteExtra(uploadSpr, [self](auto) {
        if (self) self->onUploadIcon(nullptr);
    });
    uploadBtn->setPosition({cs.width * 0.70f, 19.f});
    menu->addChild(uploadBtn);

    auto effectsSpr = ButtonSprite::create("Audio FX", "bigFont.fnt", "GJ_button_01.png", 0.72f);
    effectsSpr->setScale(std::clamp(cs.width / 950.f, 0.32f, 0.44f));
    auto effectsBtn = CCMenuItemExt::createSpriteExtra(effectsSpr, [self](auto) {
        if (self) self->onAudioEffects(nullptr);
    });
    effectsBtn->setPosition({cs.width * 0.28f, 19.f});
    menu->addChild(effectsBtn);

    popup->show();
}

void MusicPlayerPopup::onUploadIcon(CCObject*) {
    file::FilePickOptions options;
    options.filters.push_back({ .description = "Image Files", .files = { "*.png", "*.jpg", "*.jpeg", "*.webp" } });
    Ref<MusicPlayerPopup> self = this;
    async::spawn(file::pick(file::PickMode::OpenFile, options), [self](file::PickResult result) {
        if (!self || !result.isOk()) return;
        auto selected = result.unwrap();
        if (!selected.has_value()) return;
        auto path = selected.value().string();
        auto test = CCSprite::create(path.c_str());
        if (!test) {
            FLAlertLayer::create("Musictify", "That image could not be loaded. Try PNG, JPG, or WEBP.", "OK")->show();
            return;
        }
        Mod::get()->setSavedValue<std::string>("floating-icon-path", path);
        FLAlertLayer::create("Musictify", "Your floating player icon has been updated.", "OK")->show();
    });
}

void MusicPlayerPopup::onDownload(CCObject*) {
    auto popupSize = popupSizeWithinScreen(380.f, 270.f, 280.f, 230.f);
    auto popup = SimplePopup::create(popupSize.width, popupSize.height, "Search / Download Music");
    if (!popup) return;

    auto cs = popup->m_mainLayer->getContentSize();
    addThemeBackground(popup->m_mainLayer, cs);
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
    // Use the same wide landscape proportions as the main Musictify player.
    float pw = std::clamp(win.width - 36.f, 280.f, 1000.f);
    float ph = std::clamp(win.height - 28.f, 240.f, 660.f);
    if (win.width < win.height) {
        pw = std::min(pw, win.width - 24.f);
        ph = std::min(ph, win.height - 24.f);
    }
    auto popup = SimplePopup::create(pw, ph, "");
    if (!popup) return;

    auto cs = popup->m_mainLayer->getContentSize();
    addThemeBackground(popup->m_mainLayer, cs);

    auto rulesTitle = CCLabelBMFont::create("RULES & GUIDELINES", "bigFont.fnt");
    rulesTitle->setScale(std::min(0.72f, (cs.width - 40.f) / std::max(1.f, rulesTitle->getContentSize().width)));
    rulesTitle->setColor(playerAccentColor());
    rulesTitle->setPosition({cs.width / 2.f, cs.height - 38.f});
    popup->m_mainLayer->addChild(rulesTitle, 2);

    auto rules = CCLabelBMFont::create(
        "MUSICTIFY RULES & GUIDELINES\n\n"
        "1. Import or download only music you own or have permission to use.\n\n"
        "2. Musictify plays audio files stored on your device. It does not host, "
        "publish, or share music.\n\n"
        "3. Keep your device volume at a comfortable, safe level.\n\n"
        "4. Supported formats include MP3, OGG, WAV, M4A, and FLAC. If a track "
        "does not play, check that the file still exists and is not damaged.\n\n"
        "5. If you move or delete an imported file, remove it from the playlist "
        "and import it again from its new location.\n\n"
        "6. Downloads require a direct audio-file URL. Streaming-page links "
        "from music services are not direct audio files.\n\n"
        "7. Follow the rules of the game, the platform, and the music's "
        "copyright holder when using custom audio.\n\n"
        "Made by DomonalDogPie\n"
        "This mod was made with AI assistance.",
        "chatFont.fnt"
    );
    rules->setAnchorPoint({0.5f, 1.f});
    float textScale = std::clamp(std::min(cs.width / 760.f, cs.height / 700.f), 0.28f, 0.42f);
    rules->setScale(textScale);
    rules->setWidth((cs.width - 56.f) / textScale);
    rules->setAlignment(kCCTextAlignmentLeft);
    rules->setColor(playerTextColor());
    rules->setPosition({cs.width / 2.f, cs.height - 82.f});
    popup->m_mainLayer->addChild(rules, 2);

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
    std::string info = fmt::format("<cg>Name:</c> {}\n<cy>Added:</c> {}\n<cy>Path:</c> {}\n", t.name, addedAtString(t.addedAt), t.path);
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
