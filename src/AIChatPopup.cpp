#include "AIChatPopup.hpp"
#include "AIBuilder.hpp"

#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/EffectGameObject.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <fmt/format.h>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <set>

using namespace geode::prelude;

static void showAINotice(std::string const& message, NotificationIcon icon) {
    if (!Mod::get()->getSettingValue<bool>("ai-notifications")) return;
    Notification::create(message, icon, NOTIFICATION_DEFAULT_TIME)->show();
}

namespace {
std::string trimWhitespace(std::string value) {
    auto first = std::find_if_not(value.begin(), value.end(), [](unsigned char c) {
        return std::isspace(c) != 0;
    });
    auto last = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char c) {
        return std::isspace(c) != 0;
    }).base();
    if (first >= last) return {};
    return std::string(first, last);
}

std::string jsonEscape(std::string const& value) {
    std::string out;
    out.reserve(value.size() + 16);
    for (unsigned char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    out += fmt::format("\\u{:04x}", static_cast<unsigned int>(c));
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}
}

AIChatPopup* AIChatPopup::create(LevelEditorLayer* editorLayer) {
    auto ret = new AIChatPopup();
    ret->m_editorLayer = editorLayer;
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool AIChatPopup::init() {
    auto win = CCDirector::get()->getWinSize();
    float width = std::clamp(win.width - 30.f, 290.f, 390.f);
    float height = std::clamp(win.height - 40.f, 230.f, 300.f);
    if (!Popup::init(width, height)) return false;

    if (m_title) m_title->setVisible(false);

    auto size = m_mainLayer->getContentSize();
    auto bg = CCLayerColor::create({17, 19, 27, 250}, size.width - 12.f, size.height - 12.f);
    bg->setPosition({6.f, 6.f});
    m_mainLayer->addChild(bg, -1);

    // Lightweight ambient particles: decorative only, with no editor interaction.
    if (Mod::get()->getSettingValue<bool>("animated-backgrounds")) {
        auto addGlow = [this](CCPoint start, float radius, float delay) {
            auto glow = CCDrawNode::create();
            glow->drawDot({0.f, 0.f}, radius, ccc4FFromccc4B({105, 80, 190, 90}));
            glow->setPosition(start);
            glow->setOpacity(0);
            m_mainLayer->addChild(glow, 0);
            glow->runAction(CCRepeatForever::create(CCSequence::create(
                CCDelayTime::create(delay),
                CCFadeTo::create(1.4f, 150),
                CCFadeTo::create(1.8f, 25),
                CCMoveBy::create(3.2f, {12.f, 7.f}),
                CCMoveBy::create(3.2f, {-12.f, -7.f}),
                nullptr
            )));
        };
        addGlow({size.width * 0.18f, size.height * 0.72f}, 5.f, 0.f);
        addGlow({size.width * 0.82f, size.height * 0.48f}, 7.f, 0.7f);
        addGlow({size.width * 0.62f, size.height * 0.16f}, 4.f, 1.3f);
    }
    if (Mod::get()->getSettingValue<bool>("ui-animations")) {
        bg->setOpacity(0);
        bg->runAction(CCFadeIn::create(0.18f));
    }

    auto title = CCLabelBMFont::create("MUSICTIFY AI", "goldFont.fnt");
    title->setScale(0.58f);
    title->setColor({90, 175, 255});
    title->setPosition({size.width / 2.f, size.height - 25.f});
    m_mainLayer->addChild(title);

    // The assistant name is a real selector. Nyjels remains visibly locked
    // until the backend has a trusted owner-authentication flow.
    auto assistantMenu = CCMenu::create();
    assistantMenu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(assistantMenu);

    auto assistantSprite = ButtonSprite::create("Rotedlodpo AI  v", "bigFont.fnt", "GJ_button_05.png", 0.7f);
    assistantSprite->setScale(0.38f);
    m_assistantButton = CCMenuItemSpriteExtra::create(
        assistantSprite, this, menu_selector(AIChatPopup::onSwitchAssistant)
    );
    m_assistantButton->setPosition({size.width / 2.f, size.height - 49.f});
    assistantMenu->addChild(m_assistantButton);

    auto subtitle = CCLabelBMFont::create(
        m_editorLayer ? "Geometry Dash editor assistant" : "Geometry Dash building assistant",
        "chatFont.fnt"
    );
    subtitle->setScale(0.34f);
    subtitle->setColor({165, 175, 190});
    subtitle->setPosition({size.width / 2.f, size.height - 66.f});
    m_mainLayer->addChild(subtitle);

    auto promptBg = CCLayerColor::create({38, 42, 54, 255}, size.width - 34.f, 30.f);
    promptBg->setPosition({17.f, size.height - 105.f});
    m_mainLayer->addChild(promptBg);

    m_promptInput = geode::TextInput::create(size.width - 54.f, "Describe a theme or layout...", "chatFont.fnt");
    m_promptInput->setPosition({size.width / 2.f, size.height - 90.f});
    m_promptInput->setScale(0.78f);
    m_mainLayer->addChild(m_promptInput);

    auto resultTitle = CCLabelBMFont::create("AI RESPONSE", "chatFont.fnt");
    resultTitle->setAnchorPoint({0.f, 0.5f});
    resultTitle->setScale(0.40f);
    resultTitle->setColor({90, 200, 145});
    resultTitle->setPosition({20.f, size.height - 128.f});
    m_mainLayer->addChild(resultTitle);

    float responseHeight = std::max(42.f, size.height - 185.f);
    auto responseBg = CCLayerColor::create(
        {27, 32, 43, 255},
        size.width - 34.f,
        responseHeight
    );
    responseBg->setPosition({17.f, 50.f});
    m_mainLayer->addChild(responseBg);

    m_responseScroll = geode::ScrollLayer::create({size.width - 58.f, responseHeight - 12.f});
    m_responseScroll->setPosition({29.f, 56.f});
    m_mainLayer->addChild(m_responseScroll);

    m_resultLabel = CCLabelBMFont::create(
        "Hi! I’m ready to help with your Geometry Dash ideas. Ask a question or describe a level concept.",
        "chatFont.fnt"
    );
    m_resultLabel->setAnchorPoint({0.f, 1.f});
    m_resultLabel->setScale(0.40f);
    m_resultLabel->setColor({225, 230, 240});
    m_responseScroll->m_contentLayer->addChild(m_resultLabel);
    setResponseText("Hi! I’m ready to help with your Geometry Dash ideas. Ask a question or describe a level concept.");

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    auto settingsSprite = ButtonSprite::create("Settings", "bigFont.fnt", "GJ_button_05.png", 0.65f);
    settingsSprite->setScale(0.34f);
    auto settingsButton = CCMenuItemSpriteExtra::create(settingsSprite, this, menu_selector(AIChatPopup::onSettings));
    settingsButton->setPosition({size.width - 48.f, size.height - 25.f});
    menu->addChild(settingsButton);

    auto generateSprite = ButtonSprite::create("Generate", "bigFont.fnt", "GJ_button_01.png", 0.8f);
    generateSprite->setScale(0.55f);
    auto generate = CCMenuItemSpriteExtra::create(generateSprite, this, menu_selector(AIChatPopup::onGenerate));
    generate->setPosition(m_editorLayer ? CCPoint(size.width / 2.f - 57.f, 25.f) : CCPoint(size.width / 2.f, 25.f));
    menu->addChild(generate);
    m_generateButton = generate;

    if (m_editorLayer) {
        auto applySprite = ButtonSprite::create("Place Layout", "bigFont.fnt", "GJ_button_05.png", 0.8f);
        applySprite->setScale(0.48f);
        auto apply = CCMenuItemSpriteExtra::create(applySprite, this, menu_selector(AIChatPopup::onApplyLayout));
        apply->setPosition({size.width / 2.f + 65.f, 25.f});
        menu->addChild(apply);
    }

    return true;
}


void AIChatPopup::setResponseText(std::string const& text) {
    if (!m_resultLabel) return;
    m_resultLabel->setString(text.c_str());
    if (!m_responseScroll) return;

    auto view = m_responseScroll->getContentSize();
    m_resultLabel->setWidth(std::max(80.f, view.width - 16.f));
    float contentHeight = std::max(
        view.height,
        m_resultLabel->getContentSize().height * m_resultLabel->getScale() + 16.f
    );
    m_responseScroll->m_contentLayer->setContentSize({view.width, contentHeight});
    m_resultLabel->setPosition({8.f, contentHeight - 8.f});
    m_responseScroll->moveToTop();
}

void AIChatPopup::onSwitchAssistant(CCObject*) {
    m_nyjelsSelected = !m_nyjelsSelected;
    m_history.clear(); // Keep each assistant's conversation separate.
    auto label = m_nyjelsSelected ? "Nyjels AI  v" : "Rotedlodpo AI  v";
    auto sprite = ButtonSprite::create(label, "bigFont.fnt", "GJ_button_05.png", 0.7f);
    sprite->setScale(0.38f);
    if (m_assistantButton) m_assistantButton->setNormalImage(sprite);

    if (m_nyjelsSelected) {
        setResponseText(
            "NYJELS AI\n\nAdvanced owner assistant: planning, creative work, coding explanations, debugging, learning, and Geometry Dash help. "
            "Configure the private owner token in Musictify settings and the matching Worker secret to use it."
        );
        showAINotice("Nyjels AI selected — owner token required", NotificationIcon::Info);
    } else if (m_resultLabel) {
        setResponseText("Rotedlodpo AI selected. Enter a building request and tap Generate.");
    }
}

void AIChatPopup::onGenerate(CCObject*) {
    if (!m_promptInput || !m_resultLabel) return;

    auto ownerToken = Mod::get()->getSettingValue<std::string>("nyjels-owner-token");
    if (m_nyjelsSelected && ownerToken.empty()) {
        setResponseText(
            "Nyjels AI needs your private owner token. Add it in Geode > Musictify settings. "
            "The matching token must also be configured as the NYJELS_OWNER_TOKEN Worker secret."
        );
        showAINotice("Nyjels owner token is not configured", NotificationIcon::Warning);
        return;
    }

    auto prompt = trimWhitespace(m_promptInput->getString());

    if (prompt.empty()) {
        setResponseText("Please describe what you want to build first.");
        return;
    }
    if (prompt.size() > 4000) {
        setResponseText("That message is too long. Please keep prompts under 4,000 characters.");
        return;
    }

    auto backendURL = Mod::get()->getSettingValue<std::string>("ai-backend-url");
    if (backendURL.empty()) {
        auto plan = musictify::ai::OfflineBuilder::generate(prompt);
        std::string result = "OFFLINE PREVIEW (not connected to real AI)\n";
        result += fmt::format("Style: {}\nPalette: {}\nLayout: {}\n\n", plan.style, plan.palette, plan.layout);
        for (auto const& suggestion : plan.suggestions) result += "- " + suggestion + "\n";
        result += "\nEFFECT BLUEPRINT (manual editor setup)\n";
        for (auto const& effect : plan.effects) result += "- " + effect + "\n";
        result += fmt::format("\n{}\nBasic blocks in preview: {}", plan.summary, plan.cells.size());
        setResponseText(result.c_str());
        showAINotice("Offline building preview generated", NotificationIcon::Success);
        return;
    }

    if (backendURL.rfind("https://", 0) != 0) {
        setResponseText("For safety, the AI backend URL must begin with https://");
        return;
    }

    setResponseText("Thinking... I’m putting together a helpful answer.");
    m_resultLabel->stopAllActions();
    m_resultLabel->setOpacity(255);
    m_resultLabel->runAction(CCRepeatForever::create(CCSequence::create(
        CCFadeTo::create(0.45f, 145), CCFadeTo::create(0.45f, 255), nullptr
    )));
    if (m_generateButton) m_generateButton->setEnabled(false);
    auto assistantName = m_nyjelsSelected ? std::string("nyjels") : std::string("rotedlodpo");
    std::string requestBody = fmt::format(
        "{{\"assistant\":\"{}\",\"prompt\":\"{}\",\"history\":[",
        assistantName, jsonEscape(prompt)
    );
    for (size_t i = 0; i < m_history.size(); ++i) {
        if (i) requestBody += ",";
        requestBody += fmt::format(
            "{{\"role\":\"{}\",\"text\":\"{}\"}}",
            m_history[i].first, jsonEscape(m_history[i].second)
        );
    }
    requestBody += "]}";
    auto request = web::WebRequest();
    request.header("Content-Type", "application/json");
    request.header("Accept", "text/plain");
    if (m_nyjelsSelected) request.header("Authorization", fmt::format("Bearer {}", ownerToken));
    request.bodyString(requestBody);
    request.timeout(asp::Duration::fromSecs(45));

    m_aiRequest.spawn(
        request.post(backendURL),
        [this, prompt, assistantName](web::WebResponse response) {
            if (m_generateButton) m_generateButton->setEnabled(true);
            if (!m_resultLabel) return;
            m_resultLabel->stopAllActions();
            m_resultLabel->setOpacity(255);

            auto result = response.string().unwrapOr("The server returned an unreadable response.");
            if (!response.ok()) {
                result = fmt::format("AI connection error (HTTP {}).\n{}", response.code(), result);
                showAINotice("AI request failed", NotificationIcon::Error);
            } else {
                m_history.emplace_back("user", prompt);
                m_history.emplace_back("model", result);
                while (m_history.size() > 12) m_history.erase(m_history.begin());
                std::string transcript;
                for (auto const& entry : m_history) {
                    auto speaker = entry.first == "user" ? "YOU" :
                        (assistantName == "nyjels" ? "NYJELS AI" : "ROTEDLODPO AI");
                    transcript += fmt::format("{}:\n{}\n\n", speaker, entry.second);
                }
                result = transcript;
                showAINotice("AI response received", NotificationIcon::Success);
            }
            if (result.size() > 2800) result.resize(2800);
            setResponseText(result.c_str());
        }
    );
}

void AIChatPopup::onSettings(CCObject*) {
    auto backendURL = Mod::get()->getSettingValue<std::string>("ai-backend-url");
    std::string message;
    if (backendURL.empty()) {
        message = "AI backend: Not configured\n\nThe builder will use its offline preview. An HTTPS backend URL can be set in Geode's Musictify mod settings.";
    } else if (backendURL.rfind("https://", 0) == 0) {
        message = "AI backend: URL configured\n\nThe connection is checked when you press Generate. Your API key should stay private on the backend and must never be placed in the mod.";
    } else {
        message = "AI backend: Invalid URL\n\nFor safety, the backend address must begin with https://.";
    }
    FLAlertLayer::create("Musictify AI Settings", message.c_str(), "OK")->show();
}

void AIChatPopup::onApplyLayout(CCObject*) {
    if (!m_editorLayer || !m_resultLabel) return;
    auto prompt = trimWhitespace(m_promptInput ? m_promptInput->getString() : std::string{});
    if (prompt.empty()) {
        setResponseText("Describe the layout you want before placing it.");
        return;
    }
    if (prompt.size() > 4000) {
        setResponseText("That layout request is too long. Please keep prompts under 4,000 characters.");
        return;
    }

    auto backendURL = Mod::get()->getSettingValue<std::string>("ai-backend-url");
    if (!backendURL.empty()) {
        if (backendURL.rfind("https://", 0) != 0) {
            setResponseText("For safety, the AI backend URL must begin with https://");
            return;
        }
        auto ownerToken = Mod::get()->getSettingValue<std::string>("nyjels-owner-token");
        if (m_nyjelsSelected && ownerToken.empty()) {
            setResponseText("Nyjels AI needs its private owner token in Musictify settings.");
            return;
        }

        setResponseText("Designing an editor layout... The AI is preparing real block positions.");
        auto body = fmt::format(
            "{{\"assistant\":\"{}\",\"prompt\":\"{}\"}}",
            m_nyjelsSelected ? "nyjels" : "rotedlodpo", jsonEscape(prompt)
        );
        auto request = web::WebRequest();
        request.header("Content-Type", "application/json");
        request.header("Accept", "application/json");
        if (m_nyjelsSelected) request.header("Authorization", fmt::format("Bearer {}", ownerToken));
        request.bodyString(body);
        request.timeout(asp::Duration::fromSecs(55));
        m_aiRequest.spawn(request.post(backendURL + "/v1/layout"), [this](web::WebResponse response) {
            if (!m_resultLabel || !m_editorLayer) return;
            if (!response.ok()) {
                setResponseText(fmt::format("AI layout request failed (HTTP {}).\n{}", response.code(),
                    response.string().unwrapOr("Please try again.")));
                showAINotice("AI layout generation failed", NotificationIcon::Error);
                return;
            }

            auto parsed = matjson::parse(response.string().unwrapOr("{}"));
            if (!parsed.isOk() || !parsed.unwrap().isObject()) {
                setResponseText("The AI returned an unreadable layout. Please try again.");
                return;
            }
            auto root = parsed.unwrap();
            // Prefer the typed object schema. Keep the legacy cells fallback
            // so older Worker deployments remain compatible during rollout.
            bool hasTypedObjects = root.contains("objects") && root["objects"].isArray();
            if (!hasTypedObjects && (!root.contains("cells") || !root["cells"].isArray())) {
                setResponseText("The AI response did not contain editor objects.");
                return;
            }
            auto cellsResult = root[hasTypedObjects ? "objects" : "cells"].asArray();
            if (!cellsResult.isOk()) return;
            auto cells = cellsResult.unwrap();
            if (!m_editorLayer->m_objects) {
                setResponseText("The editor object list is unavailable. Reopen the editor and try again.");
                return;
            }
            if (cells.empty() || cells.size() > 120) {
                setResponseText("The generated layout must contain between 1 and 120 editor objects.");
                return;
            }

            constexpr float grid = 30.f;
            constexpr float baseY = 150.f;
            float baseX = 180.f;
            bool foundSpace = false;
            std::vector<CCPoint> positions;
            std::vector<int> objectIDs;
            std::vector<int> triggerDurations;
            std::vector<int> triggerOpacities;
            positions.reserve(cells.size());
            objectIDs.reserve(cells.size());
            triggerDurations.reserve(cells.size());
            triggerOpacities.reserve(cells.size());
            std::set<std::pair<int, int>> uniqueCells;
            int blockCount = 0;
            int alphaTriggerCount = 0;
            int skippedEffectCount = 0;
            bool autoEffectsEnabled = Mod::get()->getSettingValue<bool>("ai-auto-effects");
            for (auto const& cell : cells) {
                if (!cell.isObject() || !cell.contains("x") || !cell.contains("y")) {
                    setResponseText("The AI layout contained an invalid object. Nothing was placed.");
                    return;
                }
                int objectID = 1;
                int durationTenths = 5;
                int opacityPercent = 65;
                if (hasTypedObjects) {
                    if (!cell.contains("type") || !cell["type"].isString()) {
                        setResponseText("The AI layout contained an object without a valid type. Nothing was placed.");
                        return;
                    }
                    auto typeResult = cell["type"].asString();
                    if (!typeResult.isOk()) {
                        setResponseText("The AI layout contained an invalid object type. Nothing was placed.");
                        return;
                    }
                    auto type = typeResult.unwrap();
                    if (type == "block") {
                        objectID = 1;
                        ++blockCount;
                    } else if (type == "alpha_trigger") {
                        objectID = 1007;
                        ++alphaTriggerCount;
                        if (alphaTriggerCount > 3) {
                            setResponseText("The AI layout requested too many effect triggers. Nothing was placed.");
                            return;
                        }
                        if (cell.contains("durationTenths")) {
                            auto value = cell["durationTenths"].asInt();
                            if (!value.isOk() || value.unwrap() < 1 || value.unwrap() > 50) {
                                setResponseText("The AI returned an invalid fade duration. Nothing was placed.");
                                return;
                            }
                            durationTenths = value.unwrap();
                        }
                        if (cell.contains("opacityPercent")) {
                            auto value = cell["opacityPercent"].asInt();
                            if (!value.isOk() || value.unwrap() < 20 || value.unwrap() > 100) {
                                setResponseText("The AI returned an invalid fade opacity. Nothing was placed.");
                                return;
                            }
                            opacityPercent = value.unwrap();
                        }
                        // Keep AI decoration generation usable without automatic
                        // effects for creators who prefer to configure triggers manually.
                        if (!autoEffectsEnabled) objectID = 0;
                    } else {
                        setResponseText("This build supports basic blocks and validated alpha fade triggers only. Nothing was placed.");
                        return;
                    }
                } else {
                    ++blockCount;
                }
                auto xr = cell["x"].asInt();
                auto yr = cell["y"].asInt();
                if (!xr.isOk() || !yr.isOk()) {
                    setResponseText("The AI layout contained non-integer coordinates. Nothing was placed.");
                    return;
                }
                int x = xr.unwrap(), y = yr.unwrap();
                if (x < 0 || x > 23 || y < 0 || y > 11) {
                    setResponseText("The AI layout contained coordinates outside the allowed grid. Nothing was placed.");
                    return;
                }
                if (!uniqueCells.emplace(x, y).second) {
                    setResponseText("The AI layout reused a grid cell. Nothing was placed.");
                    return;
                }
                if (objectID == 0) {
                    ++skippedEffectCount;
                    continue;
                }
                positions.emplace_back(static_cast<float>(x) * grid, static_cast<float>(y) * grid);
                objectIDs.push_back(objectID);
                triggerDurations.push_back(durationTenths);
                triggerOpacities.push_back(opacityPercent);
            }
            if (positions.empty() || blockCount == 0) {
                setResponseText("The AI layout must contain at least one decoration block.");
                return;
            }

            for (int attempt = 0; attempt < 12 && !foundSpace; ++attempt) {
                foundSpace = true;
                for (auto const& offset : positions) {
                    CCPoint candidate{baseX + offset.x, baseY + offset.y};
                    for (unsigned int i = 0; i < m_editorLayer->m_objects->count(); ++i) {
                        auto existing = typeinfo_cast<GameObject*>(m_editorLayer->m_objects->objectAtIndex(i));
                        if (!existing) continue;
                        auto p = existing->getPosition();
                        if (std::fabs(p.x - candidate.x) < 27.f && std::fabs(p.y - candidate.y) < 27.f) {
                            foundSpace = false;
                            break;
                        }
                    }
                    if (!foundSpace) break;
                }
                if (!foundSpace) baseX += 780.f;
            }
            if (!foundSpace) {
                setResponseText("I couldn't find a clear area for this layout. Move to an open editor section and try again.");
                return;
            }

            // Reserve a group ID that is unused anywhere in the current level.
            // This prevents generated fade effects from affecting pre-existing objects.
            std::set<int> usedGroupIDs;
            for (unsigned int i = 0; i < m_editorLayer->m_objects->count(); ++i) {
                auto existing = typeinfo_cast<GameObject*>(m_editorLayer->m_objects->objectAtIndex(i));
                if (!existing) continue;
                for (int groupIndex = 0; groupIndex < existing->m_groupCount; ++groupIndex) {
                    usedGroupIDs.insert(existing->getGroupID(groupIndex));
                }
            }
            int decorationGroupID = 1;
            while (decorationGroupID <= 9999 && usedGroupIDs.count(decorationGroupID)) {
                ++decorationGroupID;
            }
            if (decorationGroupID > 9999) {
                setResponseText("The editor could not reserve a safe group ID for the generated effects. Nothing was placed.");
                return;
            }

            int placed = 0;
            int placedTriggers = 0;
            int failedTriggers = 0;
            for (size_t i = 0; i < positions.size(); ++i) {
                auto const& offset = positions[i];
                auto object = m_editorLayer->createObject(objectIDs[i], {baseX + offset.x, baseY + offset.y}, false);
                if (!object) {
                    if (objectIDs[i] == 1007) ++failedTriggers;
                    continue;
                }
                // Every decoration joins one dedicated group. The alpha trigger
                // targets that group, so its fade affects the generated layout only.
                if (objectIDs[i] == 1) {
                    object->addToGroup(decorationGroupID);
                    ++placed;
                } else if (objectIDs[i] == 1007) {
                    auto trigger = typeinfo_cast<EffectGameObject*>(object);
                    if (!trigger) {
                        ++failedTriggers;
                        continue;
                    }
                    trigger->m_targetGroupID = decorationGroupID;
                    trigger->m_duration = static_cast<float>(triggerDurations[i]) / 10.f;
                    trigger->m_opacity = static_cast<float>(triggerOpacities[i]) / 100.f;
                    trigger->m_isTouchTriggered = false;
                    trigger->m_isSpawnTriggered = false;
                    ++placedTriggers;
                }
            }
            m_editorLayer->updateOptions();
            if (placed == 0) {
                setResponseText("The editor could not create any decoration blocks. No layout was placed.");
                showAINotice("AI layout placement failed", NotificationIcon::Error);
                return;
            }

            auto getText = [&root](char const* key, char const* fallback) {
                if (!root.contains(key)) return std::string(fallback);
                auto value = root[key].asString();
                return value.isOk() ? value.unwrap() : std::string(fallback);
            };
            auto message = fmt::format(
                "AI layout placement finished.\nStyle: {}\nPalette: {}\n{}\n\nPlaced {} decoration blocks and {} automatic alpha fade triggers ({} trigger placement failures). Decorations share newly reserved group {}, and the fade triggers target only that group. Check the editor before continuing; use the editor's normal undo controls if you want to revert.",
                getText("style", "Custom"), getText("palette", "Custom"), getText("summary", "Layout ready."), placed, placedTriggers, failedTriggers, decorationGroupID
            );
            message += "\n\nAI EFFECT BLUEPRINT";
            if (root.contains("effects") && root["effects"].isArray()) {
                auto effectsResult = root["effects"].asArray();
                if (effectsResult.isOk()) {
                    int effectCount = 0;
                    for (auto const& effect : effectsResult.unwrap()) {
                        auto effectText = effect.asString();
                        if (!effectText.isOk() || effectCount >= 5) continue;
                        auto value = effectText.unwrap();
                        if (value.size() > 120) value.resize(120);
                        message += "\n- " + value;
                        ++effectCount;
                    }
                }
            }
            if (autoEffectsEnabled) {
                message += "\nAutomatic alpha fade triggers are placed as real editor objects. Other effect ideas remain setup suggestions.";
            } else {
                message += fmt::format("\nAutomatic effects are disabled; {} generated fade trigger(s) were skipped. You can add effects manually in the editor.", skippedEffectCount);
            }
            if (static_cast<size_t>(placed) != positions.size()) {
                message += "\nSome blocks could not be created; review the partial layout.";
            }
            setResponseText(message);
            showAINotice(fmt::format("AI placed {} blocks and {} fade triggers", placed, placedTriggers), NotificationIcon::Success);
        });
        return;
    }

    // Offline fallback remains available when no backend URL is configured.
    auto plan = musictify::ai::OfflineBuilder::generate(prompt);
    if (plan.cells.empty() || !m_editorLayer->m_objects) {
        setResponseText("This offline plan has no valid objects to place.");
        return;
    }
    constexpr float grid = 30.f;
    constexpr float baseY = 150.f;
    float baseX = 180.f;
    bool foundSpace = false;
    for (int attempt = 0; attempt < 12 && !foundSpace; ++attempt) {
        foundSpace = true;
        for (auto const& cell : plan.cells) {
            CCPoint candidate{baseX + static_cast<float>(cell.x) * grid, baseY + static_cast<float>(cell.y) * grid};
            for (unsigned int i = 0; i < m_editorLayer->m_objects->count(); ++i) {
                auto existing = typeinfo_cast<GameObject*>(m_editorLayer->m_objects->objectAtIndex(i));
                if (!existing) continue;
                auto p = existing->getPosition();
                if (std::fabs(p.x - candidate.x) < 27.f && std::fabs(p.y - candidate.y) < 27.f) {
                    foundSpace = false;
                    break;
                }
            }
            if (!foundSpace) break;
        }
        if (!foundSpace) baseX += 780.f;
    }
    if (!foundSpace) {
        setResponseText("I couldn't find a clear area. Move to an open section and try again.");
        return;
    }
    int placed = 0;
    for (auto const& cell : plan.cells) {
        auto object = m_editorLayer->createObject(1, {
            baseX + static_cast<float>(cell.x) * grid,
            baseY + static_cast<float>(cell.y) * grid
        }, false);
        if (!object) continue;
        // createObject owns editor registration and undo bookkeeping.
        ++placed;
    }
    m_editorLayer->updateOptions();
    if (placed == 0) {
        setResponseText("The editor could not create any blocks for this offline layout.");
        showAINotice("Offline layout placement failed", NotificationIcon::Error);
        return;
    }
    auto message = fmt::format("Placed {} of {} basic offline blocks for the {} layout. Check the editor before continuing; use the editor's normal undo controls if you want to revert.", placed, plan.cells.size(), plan.style);
    if (static_cast<size_t>(placed) != plan.cells.size()) {
        message += "\nSome blocks could not be created; review the partial layout.";
    }
    setResponseText(message);
    showAINotice(fmt::format("Offline layout placed: {} blocks", placed), NotificationIcon::Success);
}
