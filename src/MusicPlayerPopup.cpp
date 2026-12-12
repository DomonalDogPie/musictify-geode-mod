#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/string.hpp>
#include <fmt/format.h>
#include <filesystem>
#include <ctime>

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
    // Best-effort conversion to system_clock for display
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

MusicPlayerPopup* MusicPlayerPopup::create() {
    auto ret = new MusicPlayerPopup();
    if (ret && ret->initAnchored(420.f, 290.f)) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool MusicPlayerPopup::setup() {
    this->setTitle("Musictify");

    auto& mgr = MusicManager::get();
    mgr.load();

    auto contentSize = m_mainLayer->getContentSize();

    m_nowLabel = CCLabelBMFont::create("", "goldFont.fnt");
    m_nowLabel->setScale(0.45f);
    m_nowLabel->setAnchorPoint({0.5f, 0.5f});
    m_nowLabel->setPosition({contentSize.width / 2.f, contentSize.height - 45.f});
    m_mainLayer->addChild(m_nowLabel);

    m_statusLabel = CCLabelBMFont::create("", "chatFont.fnt");
    m_statusLabel->setScale(0.6f);
    m_statusLabel->setAnchorPoint({0.5f, 0.5f});
    m_statusLabel->setPosition({contentSize.width / 2.f, contentSize.height - 62.f});
    m_statusLabel->setColor({180, 220, 255});
    m_mainLayer->addChild(m_statusLabel);

    // Controls menu
    auto controls = CCMenu::create();
    controls->setPosition({contentSize.width / 2.f, contentSize.height - 95.f});
    m_mainLayer->addChild(controls);

    auto mkBtn = [&](char const* text, char const* bg, float scale, SEL_MenuHandler sel) {
        auto spr = ButtonSprite::create(text, "bigFont.fnt", bg, 0.8f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        return btn;
    };

    auto prevBtn = mkBtn("Up", "GJ_button_04.png", 0.6f, menu_selector(MusicPlayerPopup::onPrev));
    auto nextBtn = mkBtn("Down", "GJ_button_04.png", 0.6f, menu_selector(MusicPlayerPopup::onNext));
    auto filesBtn = mkBtn("Files", "GJ_button_05.png", 0.6f, menu_selector(MusicPlayerPopup::onFiles));

    // Play/Stop toggle button (green when shows Play)
    m_playStopLabel = CCLabelBMFont::create("Play", "bigFont.fnt");
    m_playStopLabel->setScale(0.55f);
    m_playStopBg = CCSprite::createWithSpriteFrameName("GJ_button_01.png");
    if (!m_playStopBg) m_playStopBg = CCSprite::createWithSpriteFrameName("GJ_button_04.png");
    auto playStopContent = CCNode::create();
    auto bgSize = m_playStopBg->getContentSize();
    playStopContent->setContentSize(bgSize);
    m_playStopBg->setPosition(bgSize / 2);
    m_playStopLabel->setPosition({bgSize.width / 2, bgSize.height / 2 + 2.f});
    playStopContent->addChild(m_playStopBg);
    playStopContent->addChild(m_playStopLabel);
    m_playStopBtn = CCMenuItemSpriteExtra::create(playStopContent, this, menu_selector(MusicPlayerPopup::onPlayStop));
    m_playStopBtn->setID("musictify-playstop"_spr);

    controls->addChild(prevBtn);
    controls->addChild(m_playStopBtn);
    controls->addChild(nextBtn);
    controls->addChild(filesBtn);
    controls->setLayout(RowLayout::create()->setGap(8.f)->setAxisAlignment(AxisAlignment::Center));

    // Guidelines "!" button near top-right (close X is built into popup)
    auto infoSpr = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
    if (infoSpr) {
        infoSpr->setScale(0.7f);
        auto infoBtn = CCMenuItemSpriteExtra::create(infoSpr, this, menu_selector(MusicPlayerPopup::onGuidelines));
        auto infoMenu = CCMenu::create();
        infoMenu->setPosition({contentSize.width - 28.f, contentSize.height - 28.f});
        infoMenu->addChild(infoBtn);
        m_mainLayer->addChild(infoMenu);
        // Add a small "!" label overlay to make intent clear
        auto ex = CCLabelBMFont::create("!", "bigFont.fnt");
        ex->setScale(0.4f);
        ex->setPosition({infoSpr->getContentSize().width / 2.f, infoSpr->getContentSize().height / 2.f + 1.f});
        infoSpr->addChild(ex);
    }

    // Playlist panel
    auto listBg = CCLayerColor::create({0, 0, 0, 90}, contentSize.width - 40.f, 150.f);
    listBg->setPosition({20.f, 25.f});
    m_mainLayer->addChild(listBg);

    auto listTitle = CCLabelBMFont::create("Playlist (1-100)", "goldFont.fnt");
    listTitle->setScale(0.35f);
    listTitle->setAnchorPoint({0.f, 0.5f});
    listTitle->setPosition({24.f, 185.f});
    m_mainLayer->addChild(listTitle);

    m_scroll = ScrollLayer::create({contentSize.width - 50.f, 140.f});
    m_scroll->setPosition({25.f, 30.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({contentSize.width - 50.f, 140.f});
    m_scroll->m_contentLayer->addChild(m_listMenu);

    refreshList();
    refreshControls();
    return true;
}

void MusicPlayerPopup::refreshControls() {
    auto& mgr = MusicManager::get();
    auto cur = mgr.currentTrack();

    if (cur) {
        m_nowLabel->setString(fmt::format("Now: {}", cur->name).c_str());
    } else {
        m_nowLabel->setString("No track selected");
    }

    auto status = mgr.statusMessage();
    if (status.empty()) status = "Import a track with Files.";
    m_statusLabel->setString(status.c_str());

    // Toggle play/stop appearance
    bool playing = mgr.isPlaying();
    if (m_playStopLabel) {
        m_playStopLabel->setString(playing ? "Stop" : "Play");
    }
    if (m_playStopBg) {
        // Green when showing Play (stopped), red-ish when showing Stop (playing)
        if (playing) {
            m_playStopBg->setColor({255, 120, 120});
        } else {
            m_playStopBg->setColor({120, 255, 120});
        }
    }
}

void MusicPlayerPopup::refreshList() {
    if (!m_scroll || !m_listMenu) return;
    m_listMenu->removeAllChildren();

    auto& mgr = MusicManager::get();
    auto const& tracks = mgr.tracks();
    float rowH = 24.f;
    float width = m_scroll->getContentSize().width;
    float totalH = std::max(m_scroll->getContentSize().height, rowH * std::max<size_t>(tracks.size(), 1));

    m_listMenu->setContentSize({width, totalH});
    m_scroll->m_contentLayer->setContentSize({width, totalH});

    if (tracks.empty()) {
        auto empty = CCLabelBMFont::create("No tracks yet. Click Files to import.", "chatFont.fnt");
        empty->setScale(0.55f);
        empty->setAnchorPoint({0.5f, 0.5f});
        empty->setPosition({width / 2.f, totalH / 2.f});
        m_listMenu->addChild(empty);
        m_scroll->moveToTop();
        return;
    }

    for (size_t i = 0; i < tracks.size(); ++i) {
        float y = totalH - rowH * (i + 0.5f);

        // Row background highlight for current
        if (static_cast<int>(i) == mgr.currentIndex()) {
            auto hl = CCLayerColor::create({80, 160, 255, 60}, width - 6.f, rowH - 2.f);
            hl->setPosition({3.f, y - rowH / 2.f + 1.f});
            m_listMenu->addChild(hl);
        }

        // Number + name (click to play/select)
        auto nameStr = fmt::format("{}. {}", i + 1, tracks[i].name);
        if (nameStr.size() > 42) nameStr = nameStr.substr(0, 39) + "...";
        auto nameLabel = CCLabelBMFont::create(nameStr.c_str(), "chatFont.fnt");
        nameLabel->setScale(0.55f);
        nameLabel->setAnchorPoint({0.f, 0.5f});

        auto nameBtn = CCMenuItemSpriteExtra::create(nameLabel, this, menu_selector(MusicPlayerPopup::onPlayTrack));
        nameBtn->setTag(static_cast<int>(i));
        nameBtn->setPosition({8.f + nameLabel->getScaledContentSize().width / 2.f, y});
        m_listMenu->addChild(nameBtn);

        // Info "?" button
        auto qLabel = CCLabelBMFont::create("?", "bigFont.fnt");
        qLabel->setScale(0.45f);
        auto qBg = CCSprite::createWithSpriteFrameName("GJ_button_04.png");
        if (qBg) qBg->setScale(0.35f);
        CCNode* qNode = nullptr;
        if (qBg) {
            auto n = CCNode::create();
            auto sz = qBg->getScaledContentSize();
            n->setContentSize(sz);
            qBg->setPosition(sz / 2);
            qLabel->setPosition({sz.width / 2, sz.height / 2 + 1.f});
            n->addChild(qBg);
            n->addChild(qLabel);
            qNode = n;
        } else {
            qNode = qLabel;
        }
        auto qBtn = CCMenuItemSpriteExtra::create(qNode, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setTag(static_cast<int>(i));
        qBtn->setPosition({width - 18.f, y});
        m_listMenu->addChild(qBtn);
    }

    m_scroll->moveToTop();
}

void MusicPlayerPopup::onPlayStop(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.togglePlayStop();
    refreshControls();
    refreshList();
}

void MusicPlayerPopup::onPrev(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.prev();
    refreshControls();
    refreshList();
}

void MusicPlayerPopup::onNext(CCObject*) {
    auto& mgr = MusicManager::get();
    mgr.next();
    refreshControls();
    refreshList();
}

void MusicPlayerPopup::onFiles(CCObject*) {
    // Open system file picker for audio files.
    file::FilePickOptions options;
    file::FilePickOptions::Filter filter;
    filter.description = "Audio Files";
    filter.files = { "*.mp3", "*.ogg", "*.wav", "*.flac", "*.m4a", "*.mp4" };
    options.filters.push_back(filter);

    auto task = file::pick(file::PickMode::OpenFile, options);

    Ref<MusicPlayerPopup> self = this;
    task.listen([self](Result<std::optional<std::filesystem::path>>* result) {
        if (!self || !result) return;
        if (result->isOk()) {
            auto opt = result->unwrap();
            if (!opt.has_value()) return; // cancelled
            auto path = opt.value();
            auto& mgr = MusicManager::get();
            bool added = mgr.addTrack(path);
            if (added) {
                int last = static_cast<int>(mgr.tracks().size()) - 1;
                mgr.selectIndex(last);
            }
            mgr.save();
            self->refreshList();
            self->refreshControls();
        } else {
            auto err = result->unwrapErr();
            if (!err.empty() && err != "Cancelled" && err != "cancelled") {
                FLAlertLayer::create("Musictify", fmt::format("Could not open file:\n{}", err).c_str(), "OK")->show();
            }
        }
    });
}

void MusicPlayerPopup::onGuidelines(CCObject*) {
    std::string rules =
        "<cg>Musictify Rules & Guidelines</c>\n\n"
        "<cy>1.</c> Only import music/audio files you own or have permission to use.\n"
        "<cy>2.</c> This mod plays files from your device; it does not download or share music.\n"
        "<cy>3.</c> Keep volume at a safe level.\n"
        "<cy>4.</c> If a track won't play, make sure the file still exists and is a supported format (.mp3/.ogg/.wav/.flac/.m4a depending on platform).\n"
        "<cy>5.</c> Respect community and platform rules when using custom audio.\n\n"
        "<cl>Made by DominalDogPie</c>";
    FLAlertLayer::create("Rules & Guidelines", rules, "OK")->show();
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

    // Use a popup-like alert. FLAlertLayer is fine for info.
    FLAlertLayer::create("Track Info", info, "OK")->show();
}

void MusicPlayerPopup::onPlayTrack(CCObject* sender) {
    auto idx = static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
    auto& mgr = MusicManager::get();
    mgr.playIndex(idx);
    refreshControls();
    refreshList();
}

void MusicPlayerPopup::onClose(CCObject* sender) {
    // Do not stop music when closing the popup; let it keep playing.
    // Just close.
    Popup::onClose(sender);
}
