#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <string>
#include <vector>

class AIStudioPopup : public geode::Popup {
protected:
    bool init() override;
    void onRotedlodpo(CCObject*);
    void onNyjels(CCObject*);
    void onClearChat(CCObject*);
    void addMessage(std::string const& text, bool fromUser);
    void refreshChat();

    struct ChatMessage {
        std::string text;
        bool fromUser;
    };
    std::vector<ChatMessage> m_messages;
public:
    static AIStudioPopup* create();
};
