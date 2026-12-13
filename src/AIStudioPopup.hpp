#pragma once
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

class AIStudioPopup : public geode::Popup {
protected:
    bool init() override;
    void onRotedlodpo(CCObject*);
    void onNyjels(CCObject*);
public:
    static AIStudioPopup* create();
};
