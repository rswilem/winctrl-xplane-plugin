#include "assp-a300-fmc-profile.h"

#include "dataref.h"
#include "product-fmc.h"

#include <algorithm>
#include <string>
#include <type_traits>

ASSPA300FMCProfile::ASSPA300FMCProfile(ProductFMC *product) :
    FMCAircraftProfile(product) {
    product->setAllLedsEnabled(false);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit/electrical/avionics_on", [product](bool hasPower) {
        product->setLedBrightness(FMCLed::BACKLIGHT, hasPower ? 200 : 0);
        product->setLedBrightness(FMCLed::SCREEN_BACKLIGHT, 0);
        product->setLedBrightness(FMCLed::OVERALL_LEDS_BRIGHTNESS, hasPower ? 255 : 0);
    },
        this);
}

bool ASSPA300FMCProfile::IsEligible() {
    return XPLMFindCommand("poshah/A300/hotas/06_fmc/c/ir") != nullptr;
}

const std::vector<std::string> &ASSPA300FMCProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {};
    return datarefs;
}

const std::vector<FMCButtonDef> &ASSPA300FMCProfile::buttonDefs() const {
    static std::unordered_map<FMCDeviceVariant, std::vector<FMCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const std::string fmc = product->deviceVariant == FMCDeviceVariant::VARIANT_FIRSTOFFICER ? "poshah/A300/hotas/06_fmc/f/" : "poshah/A300/hotas/06_fmc/c/";

    std::vector<FMCButtonDef> buttons = {
        {FMCKey::LSK1L, fmc + "l1"},
        {FMCKey::LSK2L, fmc + "l2"},
        {FMCKey::LSK3L, fmc + "l3"},
        {FMCKey::LSK4L, fmc + "l4"},
        {FMCKey::LSK5L, fmc + "l5"},
        {FMCKey::LSK6L, fmc + "l6"},
        {FMCKey::LSK1R, fmc + "r1"},
        {FMCKey::LSK2R, fmc + "r2"},
        {FMCKey::LSK3R, fmc + "r3"},
        {FMCKey::LSK4R, fmc + "r4"},
        {FMCKey::LSK5R, fmc + "r5"},
        {FMCKey::LSK6R, fmc + "r6"},

        {std::vector<FMCKey>{FMCKey::PFP_INIT_REF, FMCKey::MCDU_INIT}, fmc + "ir"},
        {std::vector<FMCKey>{FMCKey::PFP_ROUTE, FMCKey::MCDU_SEC_FPLN}, fmc + "rt"},
        {std::vector<FMCKey>{FMCKey::PFP_LEGS, FMCKey::MCDU_FPLN, FMCKey::MCDU_DIR}, fmc + "lg"},
        {std::vector<FMCKey>{FMCKey::PFP_DEP_ARR, FMCKey::MCDU_AIRPORT}, fmc + "da"},
        {std::vector<FMCKey>{FMCKey::PFP4_VNAV, FMCKey::PFP7_VNAV, FMCKey::PFP3_CLB, FMCKey::PFP3_CRZ, FMCKey::MCDU_PERF}, fmc + "vn"},
        {std::vector<FMCKey>{FMCKey::PFP_HOLD, FMCKey::MCDU_DATA}, fmc + "hd"},
        {FMCKey::MENU, fmc + "mn"},
        {std::vector<FMCKey>{FMCKey::PFP4_ATC, FMCKey::PFP7_FMC_COMM, FMCKey::PFP3_DES, FMCKey::MCDU_ATC_COMM}, fmc + "at"},
        {std::vector<FMCKey>{FMCKey::PFP_FIX, FMCKey::MCDU_EMPTY_BOTTOM_LEFT}, fmc + "fx"},
        {std::vector<FMCKey>{FMCKey::PFP4_NAV_RAD, FMCKey::PFP7_NAV_RAD, FMCKey::PFP3_N1_LIMIT, FMCKey::MCDU_RAD_NAV}, fmc + "nr"},
        {FMCKey::PROG, fmc + "pr"},
        {std::vector<FMCKey>{FMCKey::PFP_EXEC, FMCKey::MCDU_EMPTY_TOP_RIGHT}, fmc + "ex"},
        {FMCKey::PAGE_PREV, fmc + "pv"},
        {FMCKey::PAGE_NEXT, fmc + "nx"},

        {FMCKey::CLR, fmc + "cl"},
        {std::vector<FMCKey>{FMCKey::PFP_DEL, FMCKey::MCDU_OVERFLY}, fmc + "dl"},
        {FMCKey::SPACE, fmc + "sp"},
        {FMCKey::PLUSMINUS, fmc + "pm"},
        {FMCKey::PERIOD, fmc + "dt"},
        {FMCKey::SLASH, fmc + "sl"},
        {FMCKey::BRIGHTNESS_UP, fmc + "bt"},
        {FMCKey::BRIGHTNESS_DOWN, fmc + "dm"},
    };

    for (int i = 0; i <= 9; i++) {
        buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEY0) + i), fmc + "n" + std::to_string(i)});
    }
    for (char c = 'a'; c <= 'z'; c++) {
        buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEYA) + (c - 'a')), fmc + c});
    }

    return cache.emplace(product->deviceVariant, std::move(buttons)).first->second;
}

const std::unordered_map<FMCKey, const FMCButtonDef *> &ASSPA300FMCProfile::buttonKeyMap() const {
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

const std::map<char, FMCTextColor> &ASSPA300FMCProfile::colorMap() const {
    static const std::map<char, FMCTextColor> colors = {};
    return colors;
}

void ASSPA300FMCProfile::mapCharacter(std::vector<uint8_t> *buffer, uint8_t character, bool isFontSmall) {
    buffer->push_back(' ');
}

void ASSPA300FMCProfile::updatePage(std::vector<std::vector<char>> &page) {
    for (auto &line : page) {
        std::fill(line.begin(), line.end(), 0);
    }
}

void ASSPA300FMCProfile::buttonPressed(const FMCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
}
