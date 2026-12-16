#include "aerobask-falcon8x-fmc-profile.h"

#include "dataref.h"
#include "product-fmc.h"

#include <algorithm>
#include <string>

// Aerobask Falcon 8X. The EASy cockpit has no MCDU: the hardware acts as the multifunction
// keyboard (MKB), left for the captain and observer, right for the first officer. The keyboard
// drives the cockpit displays, so the hardware screen stays black.

AerobaskFalcon8XFMCProfile::AerobaskFalcon8XFMCProfile(ProductFMC *product) :
    FMCAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit/electrical/avionics_on", [product](bool hasPower) {
        product->setLedBrightness(FMCLed::BACKLIGHT, hasPower ? 200 : 0);
        product->setLedBrightness(FMCLed::SCREEN_BACKLIGHT, 0);
        product->setLedBrightness(FMCLed::OVERALL_LEDS_BRIGHTNESS, hasPower ? 255 : 0);
    },
        this);
}

bool AerobaskFalcon8XFMCProfile::IsEligible() {
    return Dataref::getInstance()->exists("aerobask/otto/knob_at_man_fms");
}

const std::vector<std::string> &AerobaskFalcon8XFMCProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {};
    return datarefs;
}

const std::vector<FMCButtonDef> &AerobaskFalcon8XFMCProfile::buttonDefs() const {
    static std::unordered_map<FMCDeviceVariant, std::vector<FMCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const std::string mkb = product->deviceVariant == FMCDeviceVariant::VARIANT_FIRSTOFFICER ? "aerobask/mkb/right/" : "aerobask/mkb/left/";

    std::vector<FMCButtonDef> buttons = {
        // Function keys: the MKB "direct to" keys and the keyboard's own edit keys.
        {FMCKey::MCDU_DIR, mkb + "goto_dirto"},
        {FMCKey::PROG, mkb + "goto_show"},
        {FMCKey::MCDU_PERF, mkb + "goto_crs"},
        {FMCKey::MCDU_INIT, mkb + "goto_chklst"},
        {FMCKey::MCDU_DATA, mkb + "goto_trfc"},
        {FMCKey::MCDU_EMPTY_TOP_RIGHT, mkb + "key_enter"},
        {FMCKey::MCDU_FPLN, mkb + "key_swap"},
        {FMCKey::MCDU_RAD_NAV, mkb + "goto_nav"},
        {FMCKey::MCDU_FUEL_PRED, mkb + "ID"},
        {FMCKey::MCDU_ATC_COMM, mkb + "goto_atc"},
        {FMCKey::MENU, mkb + "goto_vhf"},
        {FMCKey::MCDU_AIRPORT, mkb + "goto_xpdr"},
        {FMCKey::MCDU_EMPTY_BOTTOM_LEFT, mkb + "key_shift"},
        {FMCKey::PAGE_PREV, mkb + "key_left"},
        {FMCKey::PAGE_NEXT, mkb + "key_right"},
        {FMCKey::MCDU_PAGE_UP, mkb + "wx_alt_up"},
        {FMCKey::MCDU_PAGE_DOWN, mkb + "wx_alt_dn"},

        {FMCKey::SLASH, mkb + "key_slash"},
        {FMCKey::PERIOD, mkb + "key_period"},
        {FMCKey::PLUSMINUS, mkb + "key_minus"},
        {FMCKey::SPACE, mkb + "key_space"},
        {FMCKey::CLR, mkb + "key_clr_del"},
    };

    for (int i = 0; i <= 9; i++) {
        buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEY0) + i), mkb + "key_" + std::to_string(i)});
    }
    for (char c = 'A'; c <= 'Z'; c++) {
        buttons.push_back({static_cast<FMCKey>(static_cast<int>(FMCKey::KEYA) + (c - 'A')), mkb + "key_" + c});
    }

    return cache.emplace(product->deviceVariant, std::move(buttons)).first->second;
}

const std::unordered_map<FMCKey, const FMCButtonDef *> &AerobaskFalcon8XFMCProfile::buttonKeyMap() const {
    static std::unordered_map<FMCDeviceVariant, std::unordered_map<FMCKey, const FMCButtonDef *>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it == cache.end()) {
        std::unordered_map<FMCKey, const FMCButtonDef *> map;
        for (const auto &button : buttonDefs()) {
            map[std::get<FMCKey>(button.key)] = &button;
        }
        it = cache.emplace(product->deviceVariant, std::move(map)).first;
    }

    return it->second;
}

const std::map<char, FMCTextColor> &AerobaskFalcon8XFMCProfile::colorMap() const {
    static const std::map<char, FMCTextColor> colors = {};
    return colors;
}

void AerobaskFalcon8XFMCProfile::mapCharacter(std::vector<uint8_t> *buffer, uint8_t character, bool isFontSmall) {
    buffer->push_back(' ');
}

void AerobaskFalcon8XFMCProfile::updatePage(std::vector<std::vector<char>> &page) {
    for (auto &line : page) {
        std::fill(line.begin(), line.end(), 0);
    }
}

void AerobaskFalcon8XFMCProfile::buttonPressed(const FMCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    Dataref::getInstance()->executeCommand(button->dataref.c_str());
}
