#include "backlight-override.h"

#include "appstate.h"

#include <cstdio>
#include <utility>
#include <vector>

namespace {
    const std::vector<std::pair<std::string, int>> &BacklightOptions() {
        static const std::vector<std::pair<std::string, int>> options = {
            {"follow", -1},
            {"0", 0},
            {"25", 25},
            {"50", 50},
            {"75", 75},
            {"100", 100},
        };
        return options;
    }

    int LevelForPercent(int percent) {
        return percent < 0 ? -1 : (percent * 255 + 50) / 100;
    }
}

BacklightOverride::BacklightOverride(uint16_t productId) {
    char key[32];
    snprintf(key, sizeof(key), "Backlight%04X", productId);
    preferenceKey = key;

    std::string stored = AppState::getInstance()->readPreference(preferenceKey, "follow");
    for (const auto &[value, percent] : BacklightOptions()) {
        if (value == stored) {
            level = LevelForPercent(percent);
        }
    }
}

uint8_t BacklightOverride::resolve(int channel, uint8_t requested) {
    requestedLevels[channel] = requested;
    return level >= 0 ? static_cast<uint8_t>(level) : requested;
}

uint8_t BacklightOverride::requested(int channel) const {
    auto it = requestedLevels.find(channel);
    return it != requestedLevels.end() ? it->second : 0;
}

void BacklightOverride::release() {
    level = -1;
}

MenuItem BacklightOverride::menuItem(const std::function<void()> &reapply) {
    std::string current = AppState::getInstance()->readPreference(preferenceKey, "follow");

    std::vector<MenuItem> items;
    for (const auto &[value, percent] : BacklightOptions()) {
        std::string name = percent < 0 ? "Follow aircraft" : std::to_string(percent) + "%";
        std::string optionValue = value;
        int optionPercent = percent;
        items.push_back({.name = name, .checked = current == value, .content = [this, optionValue, optionPercent, reapply](int itemId) {
                             AppState::getInstance()->writePreference(preferenceKey, optionValue);
                             level = LevelForPercent(optionPercent);
                             PluginsMenu::getInstance()->uncheckSubmenuSiblings(itemId);
                             PluginsMenu::getInstance()->setItemChecked(itemId, true);
                             reapply();
                         }});
    }

    return {.name = "Backlight", .content = items};
}
