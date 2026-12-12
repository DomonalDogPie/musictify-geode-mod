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

MusicPlayerPopup* MusicPlayerPopup::create() {
    auto ret = new MusicPlayerPopup();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MusicPlayerPopup::init() {
    if (!Popup::init(440.f, 300.f)) return false;
    this->setTitle("Musictify");
    if (m_title) m_title->setVisible(false);

    auto& mgr = MusicManager::get();
    mgr.load();

    auto cs = m_mainLayer->getContentSize();

    // Dark Spotify/YT Music-like background
    auto panel = CCLayerColor::create({18, 18, 18, 245}, cs.width - 16.f, cs.height - 16.f);
    panel->setPosition({8.f, 8.f});
    m_mainLayer->addChild(panel, -1);

    auto accent = CCLayerColor::create({30, 215, 96, 255}, 6.f, cs.height - 16.f);
    accent->setPosition({8.f, 8.f});
    m_mainLayer->addChild(accent, 0);

    // Header
    auto title = CCLabelBMFont::create("Musictify", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->setScale(0.72f);
    title->setPosition({28.f, cs.height - 28.f});
    title->setColor({30, 215, 96});
    m_mainLayer->addChild(title);

    auto by = CCLabelBMFont::create("by DominalDogPie  |  Made by AI", "chatFont.fnt");
    by->setAnchorPoint({0.f, 0.5f});
    by->setScale(0.42f);
    by->setPosition({28.f, cs.height - 45.f});
    by->setColor({185, 185, 185});
    m_mainLayer->addChild(by);

    auto gdver = CCLabelBMFont::create("GD 2.2091", "chatFont.fnt");
    gdver->setAnchorPoint({1.f, 0.5f});
    gdver->setScale(0.38f);
    gdver->setPosition({cs.width - 24.f, cs.height - 28.f});
    gdver->setColor({120, 120, 120});
    m_mainLayer->addChild(gdver);

    // Search row
    auto searchBg = CCLayerColor::create({40, 40, 40, 255}, 220.f, 24.f);
    searchBg->setPosition({28.f, cs.height - 76.f});
    m_mainLayer->addChild(searchBg);

    m_searchInput = geode::TextInput::create(200.f, "Search playlist...", "chatFont.fnt");
    m_searchInput->setPosition({138.f, cs.height - 64.f});
    m_searchInput->setScale(0.82f);
    m_searchInput->setCallback([this](std::string const& text) {
        m_filter = text;
        refreshList(m_filter);
    });
    m_mainLayer->addChild(m_searchInput);

    auto actionsMenu = CCMenu::create();
    actionsMenu->setPosition({0, 0});
    m_mainLayer->addChild(actionsMenu);

    auto mkSmallBtn = [&](char const* label, SEL_MenuHandler sel, float x, float y, char const* bg = "GJ_button_04.png") {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.7f);
        spr->setScale(0.42f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, y});
        actionsMenu->addChild(btn);
        return btn;
    };

    mkSmallBtn("Files", menu_selector(MusicPlayerPopup::onFiles), 305.f, cs.height - 64.f, "GJ_button_05.png");
    mkSmallBtn("Search/DL", menu_selector(MusicPlayerPopup::onDownload), 388.f, cs.height - 64.f, "GJ_button_01.png");

    // Guidelines "!" icon
    auto infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (infoSpr) {
        infoSpr->setScale(0.62f);
        auto infoBtn = CCMenuItemSpriteExtra::create(infoSpr, this, menu_selector(MusicPlayerPopup::onGuidelines));
        infoBtn->setPosition({cs.width - 54.f, cs.height - 28.f});
        actionsMenu->addChild(infoBtn);
        auto ex = CCLabelBMFont::create("!", "bigFont.fnt");
        ex->setScale(0.35f);
        ex->setPosition({infoSpr->getContentSize().width / 2.f, infoSpr->getContentSize().height / 2.f + 1.f});
        infoSpr->addChild(ex);
    }

    // Now playing area
    auto nowBg = CCLayerColor::create({28, 28, 28, 255}, cs.width - 36.f, 58.f);
    nowBg->setPosition({22.f, 18.f});
    m_mainLayer->addChild(nowBg);

    m_nowLabel = CCLabelBMFont::create("No track selected", "bigFont.fnt");
    m_nowLabel->setAnchorPoint({0.f, 0.5f});
    m_nowLabel->setScale(0.36f);
    m_nowLabel->setPosition({34.f, 58.f});
    m_nowLabel->limitLabelWidth(cs.width - 200.f, 0.36f, 0.1f);
    m_mainLayer->addChild(m_nowLabel);

    m_subLabel = CCLabelBMFont::create("Made by AI  -  local music player", "chatFont.fnt");
    m_subLabel->setAnchorPoint({0.f, 0.5f});
    m_subLabel->setScale(0.38f);
    m_subLabel->setPosition({34.f, 44.f});
    m_subLabel->setColor({160, 160, 160});
    m_mainLayer->addChild(m_subLabel);

    m_statusLabel = CCLabelBMFont::create("Ready", "chatFont.fnt");
    m_statusLabel->setAnchorPoint({0.f, 0.5f});
    m_statusLabel->setScale(0.36f);
    m_statusLabel->setPosition({34.f, 30.f});
    m_statusLabel->setColor({30, 215, 96});
    m_statusLabel->limitLabelWidth(cs.width - 200.f, 0.36f, 0.1f);
    m_mainLayer->addChild(m_statusLabel);

    // Controls
    auto controls = CCMenu::create();
    controls->setPosition({0, 0});
    m_mainLayer->addChild(controls);

    auto mkCtrl = [&](char const* text, SEL_MenuHandler sel, float x, float scale = 0.40f, char const* bg = "GJ_button_04.png") {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", bg, 0.7f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, 46.f});
        controls->addChild(btn);
        return btn;
    };

    mkCtrl("Prev", menu_selector(MusicPlayerPopup::onPrev), cs.width - 152.f, 0.38f, "GJ_button_04.png");

    auto playSpr = ButtonSprite::create("Play", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    playSpr->setScale(0.52f);
    m_playStopBtn = CCMenuItemSpriteExtra::create(playSpr, this, menu_selector(MusicPlayerPopup::onPlayStop));
    m_playStopBtn->setPosition({cs.width - 95.f, 46.f});
    controls->addChild(m_playStopBtn);

    mkCtrl("Next", menu_selector(MusicPlayerPopup::onNext), cs.width - 40.f, 0.38f, "GJ_button_04.png");

    // Playlist area
    auto listBg = CCLayerColor::create({12, 12, 12, 255}, cs.width - 44.f, 140.f);
    listBg->setPosition({22.f, 84.f});
    m_mainLayer->addChild(listBg);

    auto listTitle = CCLabelBMFont::create("YOUR PLAYLIST", "chatFont.fnt");
    listTitle->setAnchorPoint({0.f, 0.5f});
    listTitle->setScale(0.42f);
    listTitle->setPosition({30.f, 232.f});
    listTitle->setColor({150, 150, 150});
    m_mainLayer->addChild(listTitle);

    auto listHint = CCLabelBMFont::create("Tap to play  |  ? info  |  X remove", "chatFont.fnt");
    listHint->setAnchorPoint({1.f, 0.5f});
    listHint->setScale(0.30f);
    listHint->setPosition({cs.width - 28.f, 232.f});
    listHint->setColor({110, 110, 110});
    m_mainLayer->addChild(listHint);

    m_scroll = geode::ScrollLayer::create({cs.width - 52.f, 130.f});
    m_scroll->setPosition({26.f, 88.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({cs.width - 52.f, 130.f});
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

    if (cur) {
        m_nowLabel->setString(fmt::format("{}", cur->name).c_str());
        m_nowLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 200.f, 0.36f, 0.1f);
        m_subLabel->setString(mgr.isPlaying() ? "Now playing" : "Paused / selected");
        m_subLabel->setColor(mgr.isPlaying() ? ccColor3B{30, 215, 96} : ccColor3B{160, 160, 160});
    } else {
        m_nowLabel->setString("No track selected");
        m_subLabel->setString("Import with Files or Search/DL");
        m_subLabel->setColor({160, 160, 160});
    }

    auto status = mgr.statusMessage();
    if (status.empty()) status = "Ready";
    m_statusLabel->setString(status.c_str());
    m_statusLabel->limitLabelWidth(m_mainLayer->getContentSize().width - 200.f, 0.36f, 0.1f);

    if (m_playStopBtn) {
        bool playing = mgr.isPlaying();
        auto spr = ButtonSprite::create(playing ? "Stop" : "Play", "bigFont.fnt", playing ? "GJ_button_06.png" : "GJ_button_01.png", 0.7f);
        spr->setScale(0.52f);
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
    float totalH = std::max(m_scroll->getContentSize().height, rowH * std::max<size_t>(rows.size(), 1));

    m_listMenu->setContentSize({width, totalH});
    m_scroll->m_contentLayer->setContentSize({width, totalH});

    if (rows.empty()) {
        auto msg = tracks.empty() ? "No tracks yet. Tap Files or Search/DL." : "No matches for your search.";
        auto empty = CCLabelBMFont::create(msg, "chatFont.fnt");
        empty->setScale(0.48f);
        empty->setAnchorPoint({0.5f, 0.5f});
        empty->setPosition({width / 2.f, totalH / 2.f});
        empty->setColor({150, 150, 150});
        m_listMenu->addChild(empty);
        m_scroll->moveToTop();
        return;
    }

    for (size_t r = 0; r < rows.size(); ++r) {
        int i = rows[r].index;
        float y = totalH - rowH * (r + 0.5f);

        if (i == mgr.currentIndex()) {
            auto hl = CCLayerColor::create({30, 215, 96, 45}, width - 6.f, rowH - 2.f);
            hl->setPosition({3.f, y - rowH / 2.f + 1.f});
            m_listMenu->addChild(hl);
        }

        auto nameStr = fmt::format("{:>2}. {}", i + 1, rows[r].track.name);
        if (nameStr.size() > 46) nameStr = nameStr.substr(0, 43) + "...";
        auto nameLabel = CCLabelBMFont::create(nameStr.c_str(), "chatFont.fnt");
        nameLabel->setScale(0.50f);
        nameLabel->setAnchorPoint({0.f, 0.5f});
        if (i == mgr.currentIndex()) nameLabel->setColor({30, 215, 96});

        auto nameBtn = CCMenuItemSpriteExtra::create(nameLabel, this, menu_selector(MusicPlayerPopup::onPlayTrack));
        nameBtn->setTag(i);
        nameBtn->setPosition({8.f + nameLabel->getScaledContentSize().width / 2.f, y});
        m_listMenu->addChild(nameBtn);

        // Info
        auto qLabel = CCLabelBMFont::create("?", "bigFont.fnt");
        qLabel->setScale(0.36f);
        auto qBg = CCSprite::createWithSpriteFrameName("GJ_button_04.png");
        CCNode* qNode = qLabel;
        if (qBg) {
            qBg->setScale(0.28f);
            auto n = CCNode::create();
            auto sz = qBg->getScaledContentSize();
            n->setContentSize(sz);
            qBg->setPosition(sz / 2);
            qLabel->setPosition({sz.width / 2, sz.height / 2 + 1.f});
            n->addChild(qBg);
            n->addChild(qLabel);
            qNode = n;
        }
        auto qBtn = CCMenuItemSpriteExtra::create(qNode, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setTag(i);
        qBtn->setPosition({width - 42.f, y});
        m_listMenu->addChild(qBtn);

        // Remove
        auto xLabel = CCLabelBMFont::create("X", "bigFont.fnt");
        xLabel->setScale(0.30f);
        xLabel->setColor({255, 100, 100});
        auto xBtn = CCMenuItemSpriteExtra::create(xLabel, this, menu_selector(MusicPlayerPopup::onRemoveTrack));
        xBtn->setTag(i);
        xBtn->setPosition({width - 16.f, y});
        m_listMenu->addChild(xBtn);
    }

    m_scroll->moveToTop();
}

void MusicPlayerPopup::onPlayStop(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.togglePlayStop();
    refreshList(m_filter);
    refreshControls();
}

void MusicPlayerPopup::onPrev(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.prev();
    refreshList(m_filter);
    refreshControls();
}

void MusicPlayerPopup::onNext(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.next();
    refreshList(m_filter);
    refreshControls();
}

void MusicPlayerPopup::onFiles(CCObject*) {
    file::FilePickOptions options;
    file::FilePickOptions::Filter filter;
    filter.description = "Audio Files";
    filter.files = { "*.mp3", "*.ogg", "*.wav", "*.flac", "*.m4a", "*.mp4" };
    options.filters.push_back(filter);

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

class DownloadPrompt : public geode::Popup {
protected:
    MusicPlayerPopup* m_parent = nullptr;
    geode::TextInput* m_urlInput = nullptr;
    geode::TextInput* m_nameInput = nullptr;

    bool init(MusicPlayerPopup* parent) {
        m_parent = parent;
        if (!Popup::init(390.f, 200.f)) return false;
        this->setTitle("Search / Download");
        auto cs = m_mainLayer->getContentSize();

        auto info = CCLabelBMFont::create("Search music online (opens browser):", "chatFont.fnt");
        info->setScale(0.45f);
        info->setPosition({cs.width/2, cs.height - 48.f});
        m_mainLayer->addChild(info);

        m_nameInput = geode::TextInput::create(cs.width - 70.f, "Song name...", "chatFont.fnt");
        m_nameInput->setPosition({cs.width/2, cs.height - 72.f});
        m_mainLayer->addChild(m_nameInput);

        auto urlLbl = CCLabelBMFont::create("Or paste direct audio URL to download into mod:", "chatFont.fnt");
        urlLbl->setScale(0.40f);
        urlLbl->setPosition({cs.width/2, cs.height - 100.f});
        m_mainLayer->addChild(urlLbl);

        m_urlInput = geode::TextInput::create(cs.width - 70.f, "https://.../song.mp3", "chatFont.fnt");
        m_urlInput->setPosition({cs.width/2, cs.height - 124.f});
        m_mainLayer->addChild(m_urlInput);

        auto menu = CCMenu::create();
        menu->setPosition({0,0});
        m_mainLayer->addChild(menu);

        auto searchSpr = ButtonSprite::create("Search", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        searchSpr->setScale(0.55f);
        auto searchBtn = CCMenuItemSpriteExtra::create(searchSpr, this, menu_selector(DownloadPrompt::onSearchOnline));
        searchBtn->setPosition({cs.width/2 - 80.f, 40.f});
        menu->addChild(searchBtn);

        auto dlSpr = ButtonSprite::create("Download URL", "bigFont.fnt", "GJ_button_01.png", 0.7f);
        dlSpr->setScale(0.50f);
        auto dlBtn = CCMenuItemSpriteExtra::create(dlSpr, this, menu_selector(DownloadPrompt::onDownloadUrl));
        dlBtn->setPosition({cs.width/2 + 55.f, 40.f});
        menu->addChild(dlBtn);

        auto hint = CCLabelBMFont::create("Search opens browser. Downloaded files go to Musictify folder.\nOnly use music you have rights to.", "chatFont.fnt");
        hint->setScale(0.30f);
        hint->setAlignment(kCCTextAlignmentCenter);
        hint->setPosition({cs.width/2, 16.f});
        hint->setColor({170,170,170});
        m_mainLayer->addChild(hint);
        return true;
    }

    void onDownloadUrl(CCObject*) {
        if (!m_parent || !m_urlInput) return;
        auto url = m_urlInput->getString();
        auto name = m_nameInput ? m_nameInput->getString() : std::string();
        if (url.empty() || url.find("http") != 0) {
            FLAlertLayer::create("Musictify", "Please enter a valid direct audio URL (starting with http/https).", "OK")->show();
            return;
        }
        // if name looks like a URL, don't use as name
        if (name.find("http") == 0) name.clear();
        m_parent->doDownloadFromUrl(url, name);
        this->onClose(nullptr);
    }

    void onSearchOnline(CCObject*) {
        std::string q;
        if (m_nameInput) q = m_nameInput->getString();
        if (q.empty() && m_urlInput) {
            auto v = m_urlInput->getString();
            if (v.find("http") != 0) q = v;
        }
        if (q.empty()) q = "geometry dash music";
        std::string enc;
        for (unsigned char c : q) {
            if (c == ' ') enc += '+';
            else if (std::isalnum(c) || c=='-'||c=='_'||c=='.') enc += (char)c;
            else {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "%%%02X", c);
                enc += buf;
            }
        }
        geode::utils::web::openLinkInBrowser("https://www.google.com/search?q=" + enc + "+mp3");
    }

public:
    static DownloadPrompt* create(MusicPlayerPopup* parent) {
        auto ret = new DownloadPrompt();
        if (ret && ret->init(parent)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

void MusicPlayerPopup::onDownload(CCObject*) {
    auto p = DownloadPrompt::create(this);
    if (p) p->show();
}

void MusicPlayerPopup::onSearch(CCObject*) {
    // live search
}

void MusicPlayerPopup::onGuidelines(CCObject*) {
    std::string rules =
        "<cg>Musictify Rules & Guidelines</c>\n\n"
        "<cy>1.</c> Only import/download music you own or have permission to use.\n"
        "<cy>2.</c> This mod plays files from your device; it does not host or share music.\n"
        "<cy>3.</c> Keep volume at a safe level.\n"
        "<cy>4.</c> If a track won't play, make sure the file still exists and is a supported format (.mp3/.ogg/.wav/.m4a depending on platform).\n"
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
