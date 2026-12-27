#include "akd-glf650-fmc-profile.h"

#include "dataref.h"
#include "product-fmc.h"

#include <algorithm>
#include <string>
#include <type_traits>

AKDGLF650FMCProfile::AKDGLF650FMCProfile(ProductFMC *product) :
    FMCAircraftProfile(product) {
    product->setAllLedsEnabled(false);

    auto updateBrightness = [product]() {
        auto datarefManager = Dataref::getInstance();
        bool hasPower = datarefManager->getCached<bool>("sim/cockpit/electrical/avionics_on");
        float brightness = std::clamp(datarefManager->getCached<float>("AKD/Lights/cockpit_light_master_control"), 0.0f, 1.0f);

        product->setLedBrightness(FMCLed::BACKLIGHT, hasPower ? static_cast<uint8_t>(brightness * 255) : 0);
        product->setLedBrightness(FMCLed::SCREEN_BACKLIGHT, 0);
        product->setLedBrightness(FMCLed::OVERALL_LEDS_BRIGHTNESS, hasPower ? 255 : 0);
    };

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit/electrical/avionics_on", [updateBrightness](bool) {
        updateBrightness();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<float>("AKD/Lights/cockpit_light_master_control", [updateBrightness](float) {
        updateBrightness();
    },
        this);
}

bool AKDGLF650FMCProfile::IsEligible() {
    return XPLMFindCommand("AKD/MCDU/but_fpl_cmd") != nullptr;
}

const std::vector<std::string> &AKDGLF650FMCProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {};
    return datarefs;
}

const std::vector<FMCButtonDef> &AKDGLF650FMCProfile::buttonDefs() const {
    static std::unordered_map<FMCDeviceVariant, std::vector<FMCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const bool isFirstOfficer = product->deviceVariant == FMCDeviceVariant::VARIANT_FIRSTOFFICER;
    const bool isObserver = product->deviceVariant == FMCDeviceVariant::VARIANT_OBSERVER;
    const std::string mcdu = isObserver ? "AKD/MCDU3/" : (isFirstOfficer ? "AKD/MCDU2/" : "AKD/MCDU/");

    std::vector<FMCButtonDef> buttons = {
        {FMCKey::LSK1L, mcdu + "but_left_1_cmd"},
        {FMCKey::LSK2L, mcdu + "but_left_2_cmd"},
        {FMCKey::LSK3L, mcdu + "but_left_3_cmd"},
        {FMCKey::LSK4L, mcdu + "but_left_4_cmd"},
        {FMCKey::LSK5L, mcdu + "but_left_5_cmd"},
        {FMCKey::LSK6L, mcdu + "but_left_6_cmd"},
        {FMCKey::LSK1R, mcdu + "but_right_1_cmd"},
        {FMCKey::LSK2R, mcdu + "but_right_2_cmd"},
        {FMCKey::LSK3R, mcdu + "but_right_3_cmd"},
        {FMCKey::LSK4R, mcdu + "but_right_4_cmd"},
        {FMCKey::LSK5R, mcdu + "but_right_5_cmd"},
        {FMCKey::LSK6R, mcdu + "but_right_6_cmd"},

        {FMCKey::MENU, mcdu + "but_menu_cmd"},
        {std::vector<FMCKey>{FMCKey::PFP4_NAV_RAD, FMCKey::PFP7_NAV_RAD, FMCKey::PFP3_N1_LIMIT, FMCKey::MCDU_RAD_NAV}, mcdu + "but_radio_cmd"},
        {FMCKey::PAGE_PREV, mcdu + "but_prev_cmd"},
        {FMCKey::PAGE_NEXT, mcdu + "but_next_cmd"},
        {FMCKey::MCDU_PAGE_UP, mcdu + "MCDU_set_up_1_cmd"},
        {FMCKey::MCDU_PAGE_DOWN, mcdu + "MCDU_set_dn_1_cmd"},
        {FMCKey::PERIOD, mcdu + "but_point_cmd"},
        {FMCKey::CLR, mcdu + "but_clr_cmd"},
    };

    for (int i = 0; i <= 9; i++) {
        buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEY0) + i), mcdu + "but_" + std::to_string(i) + "_cmd"});
    }

    if (!isObserver) {
        const std::string brightness = mcdu + (isFirstOfficer ? "but_BRT_" : "Pilot_BRT_");

        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP_INIT_REF, FMCKey::MCDU_INIT, FMCKey::MCDU_DATA}, mcdu + "but_nav_cmd"});
        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP_ROUTE, FMCKey::PFP_LEGS, FMCKey::MCDU_FPLN}, mcdu + "but_fpl_cmd"});
        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP4_VNAV, FMCKey::PFP7_VNAV, FMCKey::PFP3_CLB, FMCKey::MCDU_PERF}, mcdu + "but_perf_cmd"});
        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP_HOLD, FMCKey::MCDU_DIR}, mcdu + "dir_cmd"});
        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP4_ATC, FMCKey::PFP4_FMC_COMM, FMCKey::PFP7_FMC_COMM, FMCKey::PFP3_DES, FMCKey::MCDU_ATC_COMM}, mcdu + "but_dlk_cmd"});
        buttons.push_back({FMCKey::PROG, mcdu + "but_prog_cmd"});
        buttons.push_back({std::vector<FMCKey>{FMCKey::PFP_DEL, FMCKey::MCDU_OVERFLY}, mcdu + "but_del_cmd"});
        buttons.push_back({FMCKey::SPACE, mcdu + "but_sp_cmd"});
        buttons.push_back({FMCKey::PLUSMINUS, mcdu + "but_plus_min_cmd"});
        buttons.push_back({FMCKey::SLASH, mcdu + "but_slash_cmd"});
        buttons.push_back({FMCKey::BRIGHTNESS_UP, brightness + "up"});
        buttons.push_back({FMCKey::BRIGHTNESS_DOWN, brightness + "dn"});

        for (char c = 'a'; c <= 'z'; c++) {
            buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEYA) + (c - 'a')), mcdu + "but_" + c + "_cmd"});
        }
    }

    return cache.emplace(product->deviceVariant, std::move(buttons)).first->second;
}

const std::unordered_map<FMCKey, const FMCButtonDef *> &AKDGLF650FMCProfile::buttonKeyMap() const {
    static std::unordered_map<FMCDeviceVariant, std::unordered_map<FMCKey, const FMCButtonDef *>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it == cache.end()) {
        std::unordered_map<FMCKey, const FMCButtonDef *> map;
        for (const auto &button : buttonDefs()) {
            std::visit([&](auto &&k) {
                using T = std::decay_t<decltype(k)>;
                if constexpr (std::is_same_v<T, FMCKey>) {
                    map[k] = &button;
                } else {
                    for (const auto &key : k) {
                        map[key] = &button;
                    }
                }
            },
                button.key);
        }
        it = cache.emplace(product->deviceVariant, std::move(map)).first;
    }

    return it->second;
}

const std::map<char, FMCTextColor> &AKDGLF650FMCProfile::colorMap() const {
    static const std::map<char, FMCTextColor> colors = {};
    return colors;
}

void AKDGLF650FMCProfile::mapCharacter(std::vector<uint8_t> *buffer, uint8_t character, bool isFontSmall) {
    buffer->push_back(' ');
}

void AKDGLF650FMCProfile::updatePage(std::vector<std::vector<char>> &page) {
    for (auto &line : page) {
        std::fill(line.begin(), line.end(), 0);
    }
}

void AKDGLF650FMCProfile::buttonPressed(const FMCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
}
