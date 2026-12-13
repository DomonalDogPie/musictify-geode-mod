#include "MusicPlayerPopup.hpp"
#include "MusicManager.hpp"
#include <include/API.hpp>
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
#include <memory>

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

static void animateEntrance(CCMenuItemSpriteExtra* node, float delay = 0.f) {
    if (!node) return;
    node->setScale(0.88f);
    node->setOpacity(0);
    node->runAction(CCSequence::create(
        CCDelayTime::create(delay),
        CCSpawn::create(
            CCScaleTo::create(0.20f, 1.f),
            CCFadeTo::create(0.20f, 255),
            nullptr
        ),
        nullptr
    ));
}


static void saveThemeColors(int r, int g, int b, int ar, int ag, int ab) {
    auto mod = Mod::get();
    mod->setSavedValue("theme-bg-r", r);
    mod->setSavedValue("theme-bg-g", g);
    mod->setSavedValue("theme-bg-b", b);
    mod->setSavedValue("theme-accent-r", ar);
    mod->setSavedValue("theme-accent-g", ag);
    mod->setSavedValue("theme-accent-b", ab);
}

static int themeInt(matjson::Value const& value, char const* key, int fallback) {
    if (!value.contains(key)) return fallback;
    auto parsed = value[key].asInt();
    return parsed.isOk() ? parsed.unwrap() : fallback;
}

static std::string themeString(matjson::Value const& value, char const* key, std::string fallback = "") {
    if (!value.contains(key)) return fallback;
    auto parsed = value[key].asString();
    return parsed.isOk() ? parsed.unwrap() : fallback;
}

static bool saveNamedTheme(std::string const& name) {
    auto path = Mod::get()->getSaveDir() / "themes.json";
    matjson::Value root = matjson::makeObject({});
    std::error_code ec;
    if (std::filesystem::exists(std::filesystem::path(path.string()), ec) && !ec) {
        auto contents = file::readString(path.string());
        if (contents) {
            auto parsed = matjson::parse(contents.unwrap());
            if (parsed.isOk()) {
                auto parsedRoot = parsed.unwrap();
                if (parsedRoot.isObject()) root = parsedRoot;
            }
        }
    }

    matjson::Value themes = matjson::Value::array();
    if (root.contains("themes") && root["themes"].isArray()) {
        auto existing = root["themes"].asArray();
        if (existing.isOk()) themes = existing.unwrap();
    }

    auto theme = matjson::makeObject({});
    theme["name"] = name;
    theme["bg-r"] = Mod::get()->getSavedValue<int>("theme-bg-r", 18);
    theme["bg-g"] = Mod::get()->getSavedValue<int>("theme-bg-g", 18);
    theme["bg-b"] = Mod::get()->getSavedValue<int>("theme-bg-b", 18);
    theme["accent-r"] = Mod::get()->getSavedValue<int>("theme-accent-r", 30);
    theme["accent-g"] = Mod::get()->getSavedValue<int>("theme-accent-g", 215);
    theme["accent-b"] = Mod::get()->getSavedValue<int>("theme-accent-b", 96);
    theme["image"] = Mod::get()->getSavedValue<std::string>("theme-image-path", "");

    // Saving with an existing name updates that theme instead of creating duplicates.
    bool replaced = false;
    for (auto& savedTheme : themes) {
        if (themeString(savedTheme, "name") == name) {
            savedTheme = theme;
            replaced = true;
            break;
        }
    }
    if (!replaced) themes.push(theme);
    root["themes"] = themes;
    return file::writeString(path.string(), root.dump()).isOk();
}

static bool deleteNamedTheme(size_t index) {
    auto path = Mod::get()->getSaveDir() / "themes.json";
    auto contents = file::readString(path.string());
    if (!contents) return false;
    auto parsed = matjson::parse(contents.unwrap());
    if (!parsed.isOk()) return false;
    auto root = parsed.unwrap();
    if (!root.contains("themes") || !root["themes"].isArray()) return false;
    auto arrayResult = root["themes"].asArray();
    if (!arrayResult.isOk()) return false;
    auto existing = arrayResult.unwrap();
    if (index >= existing.size()) return false;

    auto updated = matjson::Value::array();
    for (size_t i = 0; i < existing.size(); ++i) {
        if (i != index) updated.push(existing[i]);
    }
    root["themes"] = updated;
    return file::writeString(path.string(), root.dump()).isOk();
}

static void applyNamedTheme(matjson::Value const& theme) {
    auto mod = Mod::get();
    mod->setSavedValue("theme-bg-r", themeInt(theme, "bg-r", 18));
    mod->setSavedValue("theme-bg-g", themeInt(theme, "bg-g", 18));
    mod->setSavedValue("theme-bg-b", themeInt(theme, "bg-b", 18));
    mod->setSavedValue("theme-accent-r", themeInt(theme, "accent-r", 30));
    mod->setSavedValue("theme-accent-g", themeInt(theme, "accent-g", 215));
    mod->setSavedValue("theme-accent-b", themeInt(theme, "accent-b", 96));
    mod->setSavedValue("theme-image-path", themeString(theme, "image"));
    mod->setSavedValue("theme-custom-name", themeString(theme, "name", "Custom theme"));
}

static bool validThemeLibrary(matjson::Value const& root) {
    if (!root.isObject() || !root.contains("themes") || !root["themes"].isArray()) return false;
    auto array = root["themes"].asArray();
    if (!array.isOk()) return false;
    for (auto const& theme : array.unwrap()) {
        if (!theme.isObject() || themeString(theme, "name").empty()) return false;
        for (auto key : {"bg-r", "bg-g", "bg-b", "accent-r", "accent-g", "accent-b"}) {
            if (theme.contains(key)) {
                auto value = theme[key].asInt();
                if (!value.isOk() || value.unwrap() < 0 || value.unwrap() > 255) return false;
            }
        }
    }
    return true;
}

static bool exportThemeLibrary(std::string& exportedPath) {
    auto source = Mod::get()->getSaveDir() / "themes.json";
    auto contents = file::readString(source.string());
    if (!contents) return false;
    auto parsed = matjson::parse(contents.unwrap());
    if (!parsed.isOk() || !validThemeLibrary(parsed.unwrap())) return false;
    auto destination = Mod::get()->getSaveDir() / "themes-export.json";
    if (!file::writeString(destination.string(), parsed.unwrap().dump()).isOk()) return false;
    exportedPath = destination.string();
    return true;
}

class MusictifySavedThemesPopup : public geode::Popup {
protected:
    bool init() {
        auto win = CCDirector::get()->getWinSize();
        float w = std::max(1.f, std::min(330.f, win.width - 20.f));
        float h = std::max(1.f, std::min(300.f, win.height - 20.f));
        if (!Popup::init(w, h)) return false;
        setTitle("Saved Themes");
        auto cs = m_mainLayer->getContentSize();
        auto path = Mod::get()->getSaveDir() / "themes.json";
        auto contents = file::readString(path.string());
        if (!contents) {
            auto empty = CCLabelBMFont::create("No saved themes yet. Create one first.", "chatFont.fnt");
            empty->setScale(0.42f);
            empty->setPosition({cs.width / 2.f, cs.height / 2.f});
            m_mainLayer->addChild(empty);
            return true;
        }
        auto parsed = matjson::parse(contents.unwrap());
        if (!parsed.isOk()) {
            auto empty = CCLabelBMFont::create("The saved theme library is empty or invalid.", "chatFont.fnt");
            empty->setScale(0.40f);
            empty->setPosition({cs.width / 2.f, cs.height / 2.f});
            m_mainLayer->addChild(empty);
            return true;
        }
        auto root = parsed.unwrap();
        if (!root.contains("themes") || !root["themes"].isArray()) {
            auto empty = CCLabelBMFont::create("The saved theme library is empty or invalid.", "chatFont.fnt");
            empty->setScale(0.40f);
            empty->setPosition({cs.width / 2.f, cs.height / 2.f});
            m_mainLayer->addChild(empty);
            return true;
        }
        auto arrayResult = root["themes"].asArray();
        if (!arrayResult.isOk()) {
            auto empty = CCLabelBMFont::create("No saved themes yet. Create one first.", "chatFont.fnt");
            empty->setScale(0.42f);
            empty->setPosition({cs.width / 2.f, cs.height / 2.f});
            m_mainLayer->addChild(empty);
            return true;
        }
        auto themes = arrayResult.unwrap();
        if (themes.empty()) {
            auto empty = CCLabelBMFont::create("No saved themes yet. Create one first.", "chatFont.fnt");
            empty->setScale(0.42f);
            empty->setPosition({cs.width / 2.f, cs.height / 2.f});
            m_mainLayer->addChild(empty);
            return true;
        }
        float viewW = cs.width - 20.f;
        float viewH = cs.height - 28.f;
        auto scroll = alpha::ui::AdvancedScrollLayer::create({viewW, viewH});
        scroll->setDraggingEnabled(true);
        scroll->setVerticalScrollWheel(true);
        scroll->setOvershoot(12.f);
        scroll->setFriction(0.90f);
        scroll->setPosition({10.f, 10.f});
        m_mainLayer->addChild(scroll);
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        float rowH = 34.f;
        float totalH = std::max(viewH, rowH * static_cast<float>(themes.size()));
        menu->setContentSize({viewW, totalH});
        scroll->setInnerContentSize({viewW, totalH});
        scroll->getContentLayer()->addChild(menu);
        for (size_t i = 0; i < themes.size(); ++i) {
            auto theme = themes[i];
            auto name = themeString(theme, "name", fmt::format("Theme {}", i + 1));
            auto sprite = ButtonSprite::create(name.c_str(), "bigFont.fnt", "GJ_button_04.png", 0.7f);
            sprite->setScale(0.40f);
            auto item = CCMenuItemExt::createSpriteExtra(sprite, [theme](auto) {
                applyNamedTheme(theme);
                FLAlertLayer::create("Musictify", "Theme loaded. Reopen Musictify to apply it.", "OK")->show();
            });
            item->setPosition({viewW * 0.39f, totalH - rowH * (static_cast<float>(i) + 0.5f)});
            item->setID(fmt::format("musictify-saved-theme-{}", i));
            menu->addChild(item);

            auto deleteSprite = ButtonSprite::create("Delete", "bigFont.fnt", "GJ_button_06.png", 0.7f);
            deleteSprite->setScale(0.34f);
            Ref<MusictifySavedThemesPopup> self = this;
            auto deleteItem = CCMenuItemExt::createSpriteExtra(deleteSprite, [i, name, self](auto) {
                if (!deleteNamedTheme(i)) {
                    FLAlertLayer::create("Musictify", "Could not delete that saved theme.", "OK")->show();
                    return;
                }
                // Rebuild the list immediately so row indices stay in sync with themes.json.
                self->removeFromParentAndCleanup(true);
                auto refreshed = MusictifySavedThemesPopup::create();
                if (refreshed) refreshed->show();
                FLAlertLayer::create("Musictify", fmt::format("Deleted theme: {}", name).c_str(), "OK")->show();
            });
            deleteItem->setPosition({viewW * 0.83f, totalH - rowH * (static_cast<float>(i) + 0.5f)});
            deleteItem->setID(fmt::format("musictify-delete-theme-{}", i));
            menu->addChild(deleteItem);
        }
        scroll->setScrollY(0.f);
        return true;
    }
public:
    static MusictifySavedThemesPopup* create() {
        auto ret = new MusictifySavedThemesPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};


struct MusictifyThemeDraft {
    int bgR = 18, bgG = 18, bgB = 18;
    int accentR = 30, accentG = 215, accentB = 96;
};

class MusictifyThemePopup : public geode::Popup {
protected:
    bool init() {
        auto win = CCDirector::get()->getWinSize();
        float popupW = std::max(1.f, std::min(330.f, win.width - 20.f));
        float popupH = std::max(1.f, std::min(280.f, win.height - 20.f));
        if (!Popup::init(popupW, popupH)) return false;
        this->setTitle("Appearance & Themes");
        auto cs = m_mainLayer->getContentSize();
        auto bg = CCLayerColor::create({24, 24, 24, 255}, cs.width - 16.f, cs.height - 16.f);
        bg->setPosition({8.f, 8.f});
        m_mainLayer->addChild(bg, -1);

        auto heading = CCLabelBMFont::create("CHOOSE A STYLE", "chatFont.fnt");
        heading->setScale(0.48f);
        heading->setColor({180, 180, 180});
        heading->setPosition({cs.width / 2.f, cs.height - 42.f});
        m_mainLayer->addChild(heading);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);

        // Small in-popup preview: edits can be checked before they are saved.
        auto previewTitle = CCLabelBMFont::create("LIVE THEME PREVIEW", "chatFont.fnt");
        previewTitle->setScale(0.34f);
        previewTitle->setColor({185, 185, 185});
        previewTitle->setPosition({cs.width / 2.f, cs.height - 184.f});
        m_mainLayer->addChild(previewTitle);

        auto previewSwatch = CCLayerColor::create({18, 18, 18, 255}, 112.f, 24.f);
        previewSwatch->setPosition({cs.width / 2.f - 56.f, cs.height - 211.f});
        m_mainLayer->addChild(previewSwatch, 1);

        auto previewCaption = CCLabelBMFont::create("Musictify  |  PLAY  •  TRACK NAME", "chatFont.fnt");
        previewCaption->setScale(0.30f);
        previewCaption->setColor({30, 215, 96});
        previewCaption->setPosition({cs.width / 2.f, cs.height - 199.f});
        m_mainLayer->addChild(previewCaption, 2);

        auto draft = std::make_shared<MusictifyThemeDraft>();
        draft->bgR = Mod::get()->getSavedValue<int>("theme-bg-r", 18);
        draft->bgG = Mod::get()->getSavedValue<int>("theme-bg-g", 18);
        draft->bgB = Mod::get()->getSavedValue<int>("theme-bg-b", 18);
        draft->accentR = Mod::get()->getSavedValue<int>("theme-accent-r", 30);
        draft->accentG = Mod::get()->getSavedValue<int>("theme-accent-g", 215);
        draft->accentB = Mod::get()->getSavedValue<int>("theme-accent-b", 96);

        auto updatePreview = [previewSwatch, previewCaption](int r, int g, int b, int ar, int ag, int ab) {
            previewSwatch->setColor({static_cast<GLubyte>(r), static_cast<GLubyte>(g), static_cast<GLubyte>(b)});
            previewCaption->setColor({static_cast<GLubyte>(ar), static_cast<GLubyte>(ag), static_cast<GLubyte>(ab)});
        };
        updatePreview(draft->bgR, draft->bgG, draft->bgB,
            draft->accentR, draft->accentG, draft->accentB);

        auto addPreset = [&](char const* label, float x, int r, int g, int b, int ar, int ag, int ab, char const* button) {
            auto spr = ButtonSprite::create(label, "bigFont.fnt", button, 0.7f);
            spr->setScale(0.48f);
            auto item = CCMenuItemExt::createSpriteExtra(spr, [draft, updatePreview, r, g, b, ar, ag, ab](auto) {
                draft->bgR = r; draft->bgG = g; draft->bgB = b;
                draft->accentR = ar; draft->accentG = ag; draft->accentB = ab;
                updatePreview(r, g, b, ar, ag, ab);
            });
            item->setPosition({x, cs.height - 56.f});
            menu->addChild(item);
        };
        addPreset("Spotify", cs.width / 2.f - 78.f, 18, 18, 18, 30, 215, 96, "GJ_button_01.png");
        addPreset("Apple", cs.width / 2.f, 24, 24, 30, 255, 75, 75, "GJ_button_04.png");
        addPreset("YT Music", cs.width / 2.f + 78.f, 24, 24, 24, 255, 55, 55, "GJ_button_05.png");

        auto themeNameLabel = CCLabelBMFont::create("Name your custom theme:", "chatFont.fnt");
        themeNameLabel->setScale(0.36f);
        themeNameLabel->setColor({190, 190, 190});
        themeNameLabel->setPosition({cs.width / 2.f, cs.height - 91.f});
        m_mainLayer->addChild(themeNameLabel);

        auto themeNameInput = geode::TextInput::create(150.f, "My theme", "chatFont.fnt");
        themeNameInput->setPosition({cs.width / 2.f, cs.height - 111.f});
        themeNameInput->setScale(0.72f);
        m_mainLayer->addChild(themeNameInput);

        auto customLabel = CCLabelBMFont::create("Custom background colour (HEX, e.g. 20242A):", "chatFont.fnt");
        customLabel->setScale(0.38f);
        customLabel->setColor({190, 190, 190});
        customLabel->setPosition({cs.width / 2.f, cs.height - 137.f});
        m_mainLayer->addChild(customLabel);

        auto input = geode::TextInput::create(150.f, "20242A", "chatFont.fnt");
        input->setPosition({cs.width / 2.f - 38.f, cs.height - 163.f});
        input->setScale(0.8f);
        m_mainLayer->addChild(input);

        auto previewSpr = ButtonSprite::create("Preview", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        previewSpr->setScale(0.38f);
        auto previewBtn = CCMenuItemExt::createSpriteExtra(previewSpr, [input, draft, updatePreview](auto) {
            unsigned int rgb = 0;
            auto value = input->getString();
            if (value.size() != 6 || !std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isxdigit(c) != 0; }) || std::sscanf(value.c_str(), "%6x", &rgb) != 1) {
                FLAlertLayer::create("Musictify", "Enter exactly six hexadecimal characters, such as 20242A.", "OK")->show();
                return;
            }
            draft->bgR = (rgb >> 16) & 255;
            draft->bgG = (rgb >> 8) & 255;
            draft->bgB = rgb & 255;
            updatePreview(draft->bgR, draft->bgG, draft->bgB,
                draft->accentR, draft->accentG, draft->accentB);
        });
        previewBtn->setPosition({cs.width / 2.f - 88.f, cs.height - 163.f});
        menu->addChild(previewBtn);

        auto applySpr = ButtonSprite::create("Apply", "bigFont.fnt", "GJ_button_01.png", 0.7f);
        applySpr->setScale(0.38f);
        auto apply = CCMenuItemExt::createSpriteExtra(applySpr, [input, draft, updatePreview](auto) {
            unsigned int rgb = 0;
            auto value = input->getString();
            if (value.size() != 6 || !std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isxdigit(c) != 0; }) || std::sscanf(value.c_str(), "%6x", &rgb) != 1) {
                FLAlertLayer::create("Musictify", "Enter exactly six hexadecimal characters, such as 20242A.", "OK")->show();
                return;
            }
            draft->bgR = (rgb >> 16) & 255;
            draft->bgG = (rgb >> 8) & 255;
            draft->bgB = rgb & 255;
            draft->accentR = 30; draft->accentG = 215; draft->accentB = 96;
            saveThemeColors(draft->bgR, draft->bgG, draft->bgB,
                draft->accentR, draft->accentG, draft->accentB);
            updatePreview(draft->bgR, draft->bgG, draft->bgB,
                draft->accentR, draft->accentG, draft->accentB);
            FLAlertLayer::create("Musictify", "Custom background saved and preview updated.", "OK")->show();
        });
        apply->setPosition({cs.width / 2.f + 88.f, cs.height - 163.f});
        menu->addChild(apply);

        auto imageMenu = CCMenu::create();
        imageMenu->setPosition({0, 0});
        m_mainLayer->addChild(imageMenu);

        // Image preview thumbnail. It uses the same local image path as the player
        // background, so the user can check the selected picture before saving.
        auto imagePreviewFrame = CCLayerColor::create({12, 12, 12, 255}, 52.f, 38.f);
        imagePreviewFrame->setPosition({cs.width / 2.f - 94.f, 20.f});
        imagePreviewFrame->setID("musictify-theme-image-preview-frame");
        m_mainLayer->addChild(imagePreviewFrame, 2);

        auto savedImagePath = Mod::get()->getSavedValue<std::string>("theme-image-path", "");
        std::error_code savedImageError;
        bool savedImageExists = !savedImagePath.empty() &&
            std::filesystem::exists(savedImagePath, savedImageError) && !savedImageError;
        if (savedImageExists) {
            auto thumbnail = CCSprite::create(savedImagePath.c_str());
            if (thumbnail) {
                auto size = thumbnail->getContentSize();
                if (size.width > 0.f && size.height > 0.f) {
                    thumbnail->setScale(std::min(48.f / size.width, 34.f / size.height));
                    thumbnail->setPosition({26.f, 19.f});
                    thumbnail->setID("musictify-theme-image-preview");
                    imagePreviewFrame->addChild(thumbnail);
                }
            }
        }

        auto imagePreviewLabel = CCLabelBMFont::create(
            savedImageExists ? "Selected image" : "No image",
            "chatFont.fnt"
        );
        imagePreviewLabel->setScale(0.27f);
        imagePreviewLabel->setColor({185, 185, 185});
        imagePreviewLabel->setPosition({cs.width / 2.f - 28.f, 10.f});
        imagePreviewLabel->setID("musictify-theme-image-preview-label");
        m_mainLayer->addChild(imagePreviewLabel, 3);

        auto imageSpr = ButtonSprite::create("Choose Image", "bigFont.fnt", "GJ_button_05.png", 0.7f);
        imageSpr->setScale(0.38f);
        auto imageBtn = CCMenuItemExt::createSpriteExtra(imageSpr, [this](auto) {
            file::FilePickOptions options;
            options.filters.push_back({
                .description = "Image Files",
                .files = { "*.png", "*.jpg", "*.jpeg" }
            });
            Ref<MusictifyThemePopup> self = this;
            async::spawn(file::pick(file::PickMode::OpenFile, options), [self](file::PickResult result) {
                if (!self || !result.isOk()) return;
                auto picked = result.unwrap();
                if (!picked.has_value()) return;
                auto source = std::filesystem::path(picked.value().string());
                auto ext = toLowerStr(source.extension().string());
                if (ext != ".png" && ext != ".jpg" && ext != ".jpeg") {
                    FLAlertLayer::create("Musictify", "Choose a PNG or JPG image.", "OK")->show();
                    return;
                }
                auto folder = Mod::get()->getSaveDir() / "theme-backgrounds";
                std::error_code ec;
                auto nativeFolder = std::filesystem::path(folder.string());
                std::filesystem::create_directories(nativeFolder, ec);
                auto destination = folder / ("custom-background" + ext);
                auto nativeDestination = std::filesystem::path(destination.string());
                std::filesystem::copy_file(source, nativeDestination, std::filesystem::copy_options::overwrite_existing, ec);
                if (ec) {
                    FLAlertLayer::create("Musictify", "Could not copy that image into Musictify's save folder.", "OK")->show();
                    return;
                }
                Mod::get()->setSavedValue("theme-image-path", destination.string());

                // Refresh the thumbnail immediately after a successful selection.
                if (auto frame = self->m_mainLayer->getChildByID("musictify-theme-image-preview-frame")) {
                    frame->removeChildByID("musictify-theme-image-preview");
                    auto thumbnail = CCSprite::create(destination.string().c_str());
                    if (thumbnail) {
                        auto size = thumbnail->getContentSize();
                        if (size.width > 0.f && size.height > 0.f) {
                            thumbnail->setScale(std::min(48.f / size.width, 34.f / size.height));
                            thumbnail->setPosition({26.f, 19.f});
                            thumbnail->setID("musictify-theme-image-preview");
                            frame->addChild(thumbnail);
                        }
                    }
                }
                if (auto label = typeinfo_cast<CCLabelBMFont*>(self->m_mainLayer->getChildByID("musictify-theme-image-preview-label"))) {
                    label->setString("Selected image");
                }
                FLAlertLayer::create("Musictify", "Background image selected. Check the preview, then save your theme.", "OK")->show();
            });
        });
        imageBtn->setPosition({cs.width / 2.f + 58.f, 38.f});
        imageMenu->addChild(imageBtn);

        // A clearly visible theme-search action, separate from the music search.
        auto themeSearchSpr = ButtonSprite::create("Search Themes", "bigFont.fnt", "GJ_button_01.png", 0.7f);
        themeSearchSpr->setScale(0.34f);
        auto themeSearchBtn = CCMenuItemExt::createSpriteExtra(themeSearchSpr, [](auto) {
            web::openLinkInBrowser("https://www.google.com/search?q=Geometry+Dash+Geode+UI+themes");
        });
        themeSearchBtn->setPosition({cs.width / 2.f - 76.f, 66.f});
        imageMenu->addChild(themeSearchBtn);

        auto savedThemesSpr = ButtonSprite::create("Saved Themes", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        savedThemesSpr->setScale(0.31f);
        auto savedThemesBtn = CCMenuItemExt::createSpriteExtra(savedThemesSpr, [](auto) {
            auto popup = MusictifySavedThemesPopup::create();
            if (popup) popup->show();
        });
        savedThemesBtn->setPosition({cs.width / 2.f, 66.f});
        imageMenu->addChild(savedThemesBtn);

        // Import/export controls use a portable JSON theme-library format.
        auto importSpr = ButtonSprite::create("Import JSON", "bigFont.fnt", "GJ_button_04.png", 0.7f);
        importSpr->setScale(0.32f);
        auto importBtn = CCMenuItemExt::createSpriteExtra(importSpr, [this](auto) {
            file::FilePickOptions options;
            options.filters.push_back({
                .description = "Musictify Theme Library",
                .files = { "*.json" }
            });
            Ref<MusictifyThemePopup> self = this;
            async::spawn(file::pick(file::PickMode::OpenFile, options), [self](file::PickResult result) {
                if (!self || !result.isOk()) return;
                auto picked = result.unwrap();
                if (!picked.has_value()) return;
                auto contents = file::readString(picked.value().string());
                if (!contents) {
                    FLAlertLayer::create("Musictify", "Could not read that JSON file.", "OK")->show();
                    return;
                }
                auto parsed = matjson::parse(contents.unwrap());
                if (!parsed.isOk() || !validThemeLibrary(parsed.unwrap())) {
                    FLAlertLayer::create("Musictify", "Invalid theme library. Choose a Musictify themes JSON export.", "OK")->show();
                    return;
                }
                auto destination = Mod::get()->getSaveDir() / "themes.json";
                auto existing = file::readString(destination.string());
                if (existing) {
                    auto backup = Mod::get()->getSaveDir() / "themes-backup.json";
                    file::writeString(backup.string(), existing.unwrap());
                }
                if (!file::writeString(destination.string(), parsed.unwrap().dump()).isOk()) {
                    FLAlertLayer::create("Musictify", "Could not import the theme library.", "OK")->show();
                    return;
                }
                FLAlertLayer::create("Musictify", "Theme library imported. Open Saved Themes to load one.", "OK")->show();
            });
        });
        importBtn->setPosition({cs.width / 2.f - 54.f, cs.height - 68.f});
        imageMenu->addChild(importBtn);

        auto exportSpr = ButtonSprite::create("Export JSON", "bigFont.fnt", "GJ_button_05.png", 0.7f);
        exportSpr->setScale(0.32f);
        auto exportBtn = CCMenuItemExt::createSpriteExtra(exportSpr, [](auto) {
            std::string path;
            if (!exportThemeLibrary(path)) {
                FLAlertLayer::create("Musictify", "No valid saved theme library to export. Save a theme first.", "OK")->show();
                return;
            }
            FLAlertLayer::create("Musictify", fmt::format("Theme library exported to:\\n{}", path).c_str(), "OK")->show();
        });
        exportBtn->setPosition({cs.width / 2.f + 54.f, cs.height - 68.f});
        imageMenu->addChild(exportBtn);

        auto saveHint = CCLabelBMFont::create("Tip: save again with the same name to update a theme.", "chatFont.fnt");
        saveHint->setScale(0.27f);
        saveHint->setColor({145, 145, 145});
        saveHint->setPosition({cs.width / 2.f, 88.f});
        m_mainLayer->addChild(saveHint);

        auto saveThemeSpr = ButtonSprite::create("Save Theme", "bigFont.fnt", "GJ_button_05.png", 0.7f);
        saveThemeSpr->setScale(0.31f);
        auto saveThemeBtn = CCMenuItemExt::createSpriteExtra(saveThemeSpr, [themeNameInput, draft, updatePreview](auto) {
            auto name = themeNameInput->getString();
            auto first = name.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) name.clear();
            else name = name.substr(first, name.find_last_not_of(" \t\r\n") - first + 1);
            if (name.empty()) {
                FLAlertLayer::create("Musictify", "Enter a name for your custom theme first.", "OK")->show();
                return;
            }
            // Save exactly what is shown in the live preview, including a selected preset.
            saveThemeColors(draft->bgR, draft->bgG, draft->bgB,
                draft->accentR, draft->accentG, draft->accentB);
            updatePreview(draft->bgR, draft->bgG, draft->bgB,
                draft->accentR, draft->accentG, draft->accentB);
            Mod::get()->setSavedValue("theme-custom-name", name);
            if (!saveNamedTheme(name)) {
                FLAlertLayer::create("Musictify", "Could not save the theme library file.", "OK")->show();
                return;
            }
            FLAlertLayer::create("Musictify", fmt::format("Saved or updated theme: {}", name).c_str(), "OK")->show();
        });
        saveThemeBtn->setPosition({cs.width / 2.f + 84.f, 66.f});
        imageMenu->addChild(saveThemeBtn);

        auto note = CCLabelBMFont::create("Colors and image are saved for the next opening.", "chatFont.fnt");
        note->setScale(0.30f);
        note->setColor({145, 145, 145});
        note->setPosition({cs.width / 2.f, 16.f});
        m_mainLayer->addChild(note);
        return true;
    }
public:
    static MusictifyThemePopup* create() {
        auto ret = new MusictifyThemePopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};


class MusictifySettingsPopup : public geode::Popup {
protected:
    bool init() {
        auto win = CCDirector::get()->getWinSize();
        float w = std::max(1.f, std::min(320.f, win.width - 20.f));
        float h = std::max(1.f, std::min(190.f, win.height - 20.f));
        if (!Popup::init(w, h)) return false;
        this->setTitle("Musictify Settings");
        auto cs = m_mainLayer->getContentSize();

        auto label = CCLabelBMFont::create("Automatic music on the main menu", "chatFont.fnt");
        label->setScale(0.42f);
        label->setPosition({cs.width / 2.f, cs.height - 62.f});
        label->setColor({220, 220, 220});
        label->setWidth(cs.width - 30.f);
        label->setAlignment(kCCTextAlignmentCenter);
        m_mainLayer->addChild(label);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);
        bool enabled = Mod::get()->getSavedValue<bool>("auto-play", false);
        auto sprite = ButtonSprite::create(enabled ? "ON" : "OFF", "bigFont.fnt",
            enabled ? "GJ_button_01.png" : "GJ_button_06.png", 0.7f);
        sprite->setScale(0.52f);
        auto toggle = CCMenuItemExt::createSpriteExtra(sprite, [](auto item) {
            bool next = !Mod::get()->getSavedValue<bool>("auto-play", false);
            Mod::get()->setSavedValue("auto-play", next);
            auto nextSprite = ButtonSprite::create(next ? "ON" : "OFF", "bigFont.fnt",
                next ? "GJ_button_01.png" : "GJ_button_06.png", 0.7f);
            nextSprite->setScale(0.52f);
            item->setNormalImage(nextSprite);
        });
        toggle->setPosition({cs.width / 2.f, cs.height - 105.f});
        menu->addChild(toggle);

        auto note = CCLabelBMFont::create("Only plays from the main menu. Gameplay and level testing always stop Musictify.", "chatFont.fnt");
        note->setScale(0.32f);
        note->setColor({150, 150, 150});
        note->setWidth(cs.width - 28.f);
        note->setAlignment(kCCTextAlignmentCenter);
        note->setPosition({cs.width / 2.f, 28.f});
        m_mainLayer->addChild(note);
        return true;
    }
public:
    static MusictifySettingsPopup* create() {
        auto ret = new MusictifySettingsPopup();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class MusictifyInfoPopup : public geode::Popup {
protected:
    bool init(std::string const& title, std::string const& body) {
        auto win = CCDirector::get()->getWinSize();
        float w = std::max(1.f, std::min(340.f, win.width - 20.f));
        float h = std::max(1.f, std::min(260.f, win.height - 20.f));
        if (!Popup::init(w, h)) return false;
        this->setTitle(title);
        auto cs = m_mainLayer->getContentSize();
        auto label = CCLabelBMFont::create(body.c_str(), "chatFont.fnt");
        label->setScale(0.40f);
        label->setWidth(cs.width - 34.f);
        label->setAlignment(kCCTextAlignmentLeft);
        label->setAnchorPoint({0.5f, 0.5f});
        label->setPosition({cs.width / 2.f, cs.height / 2.f - 4.f});
        label->setColor({220, 220, 220});
        m_mainLayer->addChild(label);
        return true;
    }
public:
    static MusictifyInfoPopup* create(std::string const& title, std::string const& body) {
        auto ret = new MusictifyInfoPopup();
        if (ret && ret->init(title, body)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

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
    float w = std::max(1.f, std::min(win.width - 24.f, 440.f));
    float h = std::max(1.f, std::min(win.height - 24.f, 320.f));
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

    // Dark Spotify/YT Music-like background
    auto bgR = Mod::get()->getSavedValue<int>("theme-bg-r", 18);
    auto bgG = Mod::get()->getSavedValue<int>("theme-bg-g", 18);
    auto bgB = Mod::get()->getSavedValue<int>("theme-bg-b", 18);
    auto accentR = Mod::get()->getSavedValue<int>("theme-accent-r", 30);
    auto accentG = Mod::get()->getSavedValue<int>("theme-accent-g", 215);
    auto accentB = Mod::get()->getSavedValue<int>("theme-accent-b", 96);
    auto imagePath = Mod::get()->getSavedValue<std::string>("theme-image-path", "");
    std::error_code imagePathError;
    bool hasImage = !imagePath.empty() && std::filesystem::exists(imagePath, imagePathError) && !imagePathError;
    if (hasImage) {
        auto image = CCSprite::create(imagePath.c_str());
        if (image) {
            image->setID("musictify-image-background");
            image->setPosition({cs.width / 2.f, cs.height / 2.f});
            auto imageSize = image->getContentSize();
            if (imageSize.width > 0.f && imageSize.height > 0.f) {
                image->setScaleX(cs.width / imageSize.width);
                image->setScaleY(cs.height / imageSize.height);
            }
            image->setOpacity(115);
            m_mainLayer->addChild(image, -2);
        }
    }
    GLubyte panelAlpha = hasImage ? 175 : 245;
    auto panel = CCLayerColor::create({(GLubyte)bgR, (GLubyte)bgG, (GLubyte)bgB, panelAlpha}, cs.width - pad * 2.f, cs.height - pad * 2.f);
    panel->setPosition({pad, pad});
    panel->setID("musictify-bg");
    m_mainLayer->addChild(panel, -1);
    panel->setOpacity(0);
    panel->runAction(CCFadeTo::create(0.18f, panelAlpha));

    auto accent = CCLayerColor::create({(GLubyte)accentR, (GLubyte)accentG, (GLubyte)accentB, 255}, 5.f, cs.height - pad * 2.f);
    accent->setPosition({pad, pad});
    m_mainLayer->addChild(accent, 0);
    accent->setOpacity(0);
    accent->runAction(CCFadeTo::create(0.18f, 255));

    // Header
    auto title = CCLabelBMFont::create("Musictify", "goldFont.fnt");
    title->setAnchorPoint({0.f, 0.5f});
    title->setScale(0.68f);
    title->setPosition({left + 8.f, cs.height - 24.f});
    title->setColor({(GLubyte)accentR, (GLubyte)accentG, (GLubyte)accentB});
    m_mainLayer->addChild(title);

    for (int i = 0; i < 4; ++i) {
        auto bar = CCLayerColor::create({(GLubyte)accentR, (GLubyte)accentG, (GLubyte)accentB, 230}, 3.f, 7.f + (i % 2) * 4.f);
        bar->setAnchorPoint({0.5f, 0.f});
        bar->setPosition({left + 132.f + i * 5.f, cs.height - 37.f});
        bar->setID(fmt::format("musictify-equalizer-{}", i));
        auto up = CCScaleTo::create(0.20f + i * 0.04f, 1.f, 1.8f);
        auto down = CCScaleTo::create(0.20f + i * 0.04f, 1.f, 0.65f);
        bar->runAction(CCRepeatForever::create(CCSequence::create(up, down, nullptr)));
        m_mainLayer->addChild(bar);
    }

    auto by = CCLabelBMFont::create("by DominalDogPie | Made by AI", "chatFont.fnt");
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
    float searchY = cs.height - 64.f;
    float searchW = std::max(120.f, contentW * 0.48f);
    auto searchBg = CCLayerColor::create({40, 40, 40, 255}, searchW, 22.f);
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

    float entranceDelay = 0.f;
    auto mkSmallBtn = [&](char const* label, SEL_MenuHandler sel, float x, float y, char const* bg = "GJ_button_04.png", float scale = 0.40f) {
        auto spr = ButtonSprite::create(label, "bigFont.fnt", bg, 0.7f);
        spr->setScale(scale);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, sel);
        btn->setPosition({x, y});
        actionsMenu->addChild(btn);
        animateEntrance(btn, entranceDelay);
        entranceDelay += 0.045f;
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
    mkSmallBtn("Search", menu_selector(MusicPlayerPopup::onDownload), dlX, searchY, "GJ_button_01.png", cs.width < 360.f ? 0.32f : 0.38f);

    // Settings button; theme customization remains under the playlist + button.
    mkSmallBtn("SET", menu_selector(MusicPlayerPopup::onSettings), right - 50.f, cs.height - 24.f,
        "GJ_button_05.png", cs.width < 360.f ? 0.28f : 0.32f);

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
    float bottomH = 62.f;
    float listTop = searchY - 18.f;
    float listBottom = pad + bottomH + 8.f;
    float listH = std::max(80.f, listTop - listBottom);

    // Now playing area
    auto nowBg = CCLayerColor::create({28, 28, 28, 255}, contentW, bottomH - 6.f);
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
    m_subLabel->setColor({160, 160, 160});
    m_subLabel->limitLabelWidth(contentW - 150.f, 0.34f, 0.1f);
    m_mainLayer->addChild(m_subLabel);

    m_statusLabel = CCLabelBMFont::create("Ready", "chatFont.fnt");
    m_statusLabel->setAnchorPoint({0.f, 0.5f});
    m_statusLabel->setScale(0.32f);
    m_statusLabel->setPosition({left + 10.f, pad + 14.f});
    m_statusLabel->setColor({(GLubyte)accentR, (GLubyte)accentG, (GLubyte)accentB});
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
    listHint->setPosition({right - 34.f, listBottom + listH + 8.f});
    listHint->setColor({110, 110, 110});
    listHint->limitLabelWidth(contentW * 0.36f, 0.28f, 0.1f);
    m_mainLayer->addChild(listHint);

    auto appearanceSpr = ButtonSprite::create("+", "bigFont.fnt", "GJ_button_01.png", 0.7f);
    appearanceSpr->setScale(0.34f);
    auto appearanceBtn = CCMenuItemSpriteExtra::create(appearanceSpr, this, menu_selector(MusicPlayerPopup::onAppearance));
    appearanceBtn->setPosition({right - 12.f, listBottom + listH + 8.f});
    auto appearanceMenu = CCMenu::createWithItem(appearanceBtn);
    appearanceMenu->setPosition({0, 0});
    m_mainLayer->addChild(appearanceMenu);

    float scrollW = contentW - 8.f;
    float scrollH = std::max(60.f, listH - 8.f);
    m_scroll = alpha::ui::AdvancedScrollLayer::create({scrollW, scrollH});
    m_scroll->setDraggingEnabled(true);
    m_scroll->setVerticalScrollWheel(true);
    m_scroll->setOvershoot(18.f);
    m_scroll->setFriction(0.90f);
    m_scroll->setID("musictify-playlist-scroll");
    m_scroll->setPosition({left + 4.f, listBottom + 4.f});
    m_mainLayer->addChild(m_scroll);

    m_listMenu = CCMenu::create();
    m_listMenu->setID("musictify-playlist-content");
    m_listMenu->setPosition({0, 0});
    m_listMenu->setContentSize({scrollW, scrollH});
    m_scroll->getContentLayer()->addChild(m_listMenu);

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
        m_subLabel->setColor(mgr.isPlaying() ? ccColor3B{30, 215, 96} : ccColor3B{160, 160, 160});
    } else {
        m_nowLabel->setString("No track selected");
        m_subLabel->setString("Import with Files or Search");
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
    m_scroll->setInnerContentSize({width, totalH});

    if (rows.empty()) {
        auto msg = tracks.empty() ? "No tracks yet. Tap Files or Search." : "No matches for your search.";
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
        float y = totalH - rowH * (r + 0.5f);

        // row background
        auto rowBg = CCLayerColor::create(r % 2 == 0 ? ccColor4B{26, 26, 26, 255} : ccColor4B{20, 20, 20, 255}, width, rowH - 1.f);
        rowBg->setPosition({0.f, y - rowH / 2.f + 0.5f});
        rowBg->setID(fmt::format("musictify-row-bg-{}", idx));
        rowBg->setOpacity(225);
        m_listMenu->addChild(rowBg);

        bool isCurrent = (mgr.currentIndex() == idx);

        auto num = CCLabelBMFont::create(fmt::format("{:02}", idx + 1).c_str(), "chatFont.fnt");
        num->setAnchorPoint({0.5f, 0.5f});
        num->setScale(0.32f);
        num->setPosition({16.f, y});
        num->setID(fmt::format("musictify-row-number-{}", idx));
        num->setColor(isCurrent ? ccColor3B{30, 215, 96} : ccColor3B{120, 120, 120});
        m_listMenu->addChild(num);

        float infoX = width - 40.f;
        float removeX = width - 16.f;
        float nameLeft = 34.f;
        float nameRight = infoX - 18.f;
        float nameMaxW = std::max(48.f, nameRight - nameLeft);
        float nameCenter = (nameLeft + nameRight) / 2.f;
        std::string name = t.name;
        auto nameLabel = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        nameLabel->setAnchorPoint({0.5f, 0.5f});
        nameLabel->setScale(0.28f);
        nameLabel->setPosition({nameCenter, y});
        nameLabel->setID(fmt::format("musictify-row-name-{}", idx));
        nameLabel->limitLabelWidth(nameMaxW, 0.28f, 0.1f);
        if (isCurrent) nameLabel->setColor({30, 215, 96});
        m_listMenu->addChild(nameLabel);

        // clickable area to play
        auto hit = CCMenuItemSpriteExtra::create(
            CCLayerColor::create({0,0,0,0}, nameMaxW, rowH - 2.f),
            this,
            menu_selector(MusicPlayerPopup::onPlayTrack)
        );
        hit->setPosition({nameCenter, y});
        hit->setID(fmt::format("musictify-row-play-{}", idx));
        hit->setTag(idx);
        m_listMenu->addChild(hit);

        // info button
        auto qSpr = ButtonSprite::create("?", "bigFont.fnt", "GJ_button_04.png", 0.6f);
        qSpr->setScale(0.34f);
        auto qBtn = CCMenuItemSpriteExtra::create(qSpr, this, menu_selector(MusicPlayerPopup::onTrackInfo));
        qBtn->setPosition({infoX, y});
        qBtn->setID(fmt::format("musictify-row-info-{}", idx));
        qBtn->setTag(idx);
        m_listMenu->addChild(qBtn);

        // remove button
        auto xSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_06.png", 0.6f);
        xSpr->setScale(0.34f);
        auto xBtn = CCMenuItemSpriteExtra::create(xSpr, this, menu_selector(MusicPlayerPopup::onRemoveTrack));
        xBtn->setPosition({removeX, y});
        xBtn->setID(fmt::format("musictify-row-remove-{}", idx));
        xBtn->setTag(idx);
        m_listMenu->addChild(xBtn);
    }

    m_scroll->setScrollY(0.f);
}

void MusicPlayerPopup::onAppearance(CCObject*) {
    auto popup = MusictifyThemePopup::create();
    if (popup) popup->show();
}

void MusicPlayerPopup::onSettings(CCObject*) {
    auto popup = MusictifySettingsPopup::create();
    if (popup) popup->show();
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
    // Keep this popup inside even very small phone viewports. std::clamp
    // is invalid when the viewport is smaller than its lower bound.
    float pw = std::max(1.f, std::min(380.f, win.width - 30.f));
    float ph = std::max(1.f, std::min(270.f, win.height - 30.f));
    auto popup = SimplePopup::create(pw, ph, "Search Music");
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
    std::string rules =
        "MUSICTIFY RULES & GUIDELINES\n\n"
        "1. Import or download only audio you own or have permission to use.\n\n"
        "2. Musictify plays audio files from your device. It does not host music.\n\n"
        "3. Keep playback volume at a comfortable level.\n\n"
        "4. Supported formats depend on your device and may include MP3, OGG, WAV, M4A and FLAC.\n\n"
        "5. If a file is moved or deleted, remove it from the playlist and import it again.";
    auto popup = MusictifyInfoPopup::create("Rules & Guidelines", rules);
    if (popup) popup->show();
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

    auto popup = MusictifyInfoPopup::create("Track Info", info);
    if (popup) popup->show();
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
    if (ec) {
        MusicManager::get().setStatus("Could not create the downloads folder.");
        refreshControls();
        return;
    }
    auto dest = destDirFs / filename;
    ec.clear();
    if (std::filesystem::exists(dest, ec) && !ec) {
        auto stem = dest.stem().string();
        auto ext = dest.extension().string();
        for (int i = 1; i < 1000; ++i) {
            auto cand = destDirFs / (stem + "_" + std::to_string(i) + ext);
            std::error_code candidateError;
            if (!std::filesystem::exists(cand, candidateError) && !candidateError) { dest = cand; break; }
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
