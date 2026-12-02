#include "laminar-a333-rmp-profile.h"

#include "dataref.h"
#include "product-rmp.h"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace {
    constexpr const char *kPowerSwitch = "power_switch";

    constexpr const char *kBrightness = "sim/cockpit2/electrical/instrument_brightness_ratio_manual";
    constexpr const char *kAnnunLightPos = "laminar/a333/switches/ann_light_pos";

    constexpr const char *kCom1Active = "sim/cockpit2/radios/actuators/com1_frequency_hz_833";
    constexpr const char *kCom1Standby = "sim/cockpit2/radios/actuators/com1_standby_frequency_hz_833";
    constexpr const char *kCom2Active = "sim/cockpit2/radios/actuators/com2_frequency_hz_833";
    constexpr const char *kCom2Standby = "sim/cockpit2/radios/actuators/com2_standby_frequency_hz_833";

    constexpr int kLcdRheostat = 11;
    constexpr int kIntegralRheostat = 13;

    constexpr const char *kBlank = "      ";
    constexpr const char *kDashes = "------";
    constexpr const char *kTest = "888888";

    std::string formatComFrequency(int khz) {
        if (khz <= 0) {
            return kBlank;
        }

        char buf[16];
        snprintf(buf, sizeof(buf), "%.3f", khz / 1000.0);
        return std::string(buf);
    }
} // namespace

LaminarA333RMPProfile::LaminarA333RMPProfile(ProductRMP *product) :
    RMPAircraftProfile(product) {
    switch (product->deviceVariant) {
        case RMPDeviceVariant::VARIANT_CAPTAIN:
            panelSide = "L";
            powerDataref = "laminar/A333/elec/dc_ess_bus_has_power";
            break;
        case RMPDeviceVariant::VARIANT_FIRSTOFFICER:
            panelSide = "R";
            powerDataref = "laminar/A333/elec/ac_bus2_has_power";
            break;
        case RMPDeviceVariant::VARIANT_STBY:
            panelSide = "C";
            powerDataref = "laminar/A333/elec/ac_bus1_has_power";
            break;
    }

    _displayDatarefs = {
        powerDataref,
        kAnnunLightPos,
        statusRef("lcd_to_display"),
        kCom1Active,
        kCom1Standby,
        kCom2Active,
        kCom2Standby,
    };

    auto dataref = Dataref::getInstance();

    dataref->monitorExistingDataref<std::vector<float>>(kBrightness, [this](const std::vector<float> &) {
        updateBacklight();
    },
        this);

    dataref->monitorExistingDataref<float>(powerDataref.c_str(), [this](float) {
        updateBacklight();
        updateDisplays();
    },
        this);

    const std::vector<std::pair<const char *, RMPLed>> leds = {
        {"offside_tuning_active", RMPLed::SEL},
        {"vhf_1_active", RMPLed::VHF1},
        {"vhf_2_active", RMPLed::VHF2},
        {"vhf_3_active", RMPLed::VHF3},
        {"hf_1_active", RMPLed::HF1},
        {"hf_2_active", RMPLed::AM},
        {"am_active", RMPLed::HF2},
    };

    for (const auto &[name, led] : leds) {
        RMPLed target = led;
        dataref->monitorExistingDataref<float>(annunRef(name).c_str(), [product, target](float brightness) {
            product->setLedBrightness(target, brightness > 0.001f ? 255 : 0);
        },
            this);
    }

    updateBacklight();
}

bool LaminarA333RMPProfile::IsEligible() {
    return Dataref::getInstance()->exists("laminar/A333/ckpt_temp") && Dataref::getInstance()->exists("laminar/A333/comm/rtp_L/lcd_to_display");
}

const std::vector<std::string> &LaminarA333RMPProfile::displayDatarefs() const {
    return _displayDatarefs;
}

const std::unordered_map<uint16_t, RMPButtonDef> &LaminarA333RMPProfile::buttonDefs() const {
    static std::unordered_map<RMPDeviceVariant, std::unordered_map<uint16_t, RMPButtonDef>> cache;

    if (cache.find(product->deviceVariant) == cache.end()) {
        cache[product->deviceVariant] = {
            {0, {"Flip frequencies", commandRef("freq_txfr/sel_switch")}},
            {1, {"VHF 1", commandRef("vhf_1/sel_switch")}},
            {2, {"VHF 2", commandRef("vhf_2/sel_switch")}},
            {3, {"VHF 3", commandRef("vhf_3/sel_switch")}},
            {4, {"LOAD", ""}},
            {5, {"HF1", commandRef("hf_1/sel_switch")}},
            {6, {"HF2", commandRef("hf_2/sel_switch")}},
            {7, {"AM", commandRef("am/sel_switch")}},
            {8, {"NAV", ""}},
            {9, {"VOR", ""}},
            {10, {"ILS", ""}},
            {11, {"GLS", ""}},
            {12, {"MLS", ""}},
            {13, {"ADF", ""}},
            {14, {"Knob Large L", commandRef("freq_MHz/sel_dial_dn")}},
            {15, {"Knob Large R", commandRef("freq_MHz/sel_dial_up")}},
            {16, {"Knob Small L", commandRef("freq_khz/sel_dial_dn")}},
            {17, {"Knob Small R", commandRef("freq_khz/sel_dial_up")}},
            {18, {"Knob depress", ""}},
            {19, {"Switch On", kPowerSwitch, RMPDatarefType::SET_VALUE, 1}},
            {20, {"Switch Off", kPowerSwitch, RMPDatarefType::SET_VALUE, 0}},
        };
    }

    return cache[product->deviceVariant];
}

void LaminarA333RMPProfile::buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    auto dataref = Dataref::getInstance();

    if (button->dataref == kPowerSwitch) {
        if (phase != xplm_CommandBegin) {
            return;
        }

        bool isOn = dataref->get<float>(statusRef("off_status").c_str()) < 0.5f;
        bool wantOn = button->value > 0.5;
        if (isOn != wantOn) {
            dataref->executeCommand(commandRef("off_switch").c_str());
        }
        return;
    }

    dataref->executeCommand(button->dataref.c_str(), phase);
}

void LaminarA333RMPProfile::updateDisplays() {
    if (!product) {
        return;
    }

    auto dataref = Dataref::getInstance();

    if (!isPowered()) {
        product->setDisplayText(kBlank, kBlank);
        return;
    }

    if (dataref->getCached<float>(kAnnunLightPos) > 1.5f) {
        product->setDisplayText(kTest, kTest);
        return;
    }

    int lcd = static_cast<int>(dataref->getCached<float>(statusRef("lcd_to_display").c_str()) + 0.5f);
    switch (lcd) {
        case 0:
            product->setDisplayText(formatComFrequency(dataref->getCached<int>(kCom1Active)), formatComFrequency(dataref->getCached<int>(kCom1Standby)));
            break;
        case 1:
            product->setDisplayText(formatComFrequency(dataref->getCached<int>(kCom2Active)), formatComFrequency(dataref->getCached<int>(kCom2Standby)));
            break;
        case 99:
            product->setDisplayText(kDashes, kDashes);
            break;
        default:
            product->setDisplayText(kBlank, kBlank);
            break;
    }
}

std::string LaminarA333RMPProfile::commandRef(const char *name) const {
    return "laminar/A333/rtp_" + panelSide + "/" + name;
}

std::string LaminarA333RMPProfile::statusRef(const char *name) const {
    return "laminar/A333/comm/rtp_" + panelSide + "/" + name;
}

std::string LaminarA333RMPProfile::annunRef(const char *name) const {
    return "laminar/A333/annun/comm/rtp_" + panelSide + "/" + name;
}

bool LaminarA333RMPProfile::isPowered() const {
    return Dataref::getInstance()->getCached<float>(powerDataref.c_str()) > 0.5f;
}

void LaminarA333RMPProfile::updateBacklight() {
    std::vector<float> levels = Dataref::getInstance()->getCached<std::vector<float>>(kBrightness);
    bool powered = isPowered();

    float integral = levels.size() > kIntegralRheostat ? std::clamp(levels[kIntegralRheostat], 0.0f, 1.0f) : 0.0f;
    float lcd = levels.size() > kLcdRheostat ? std::clamp(levels[kLcdRheostat], 0.0f, 1.0f) : 0.0f;

    product->setLedBrightness(RMPLed::BACKLIGHT, powered ? static_cast<uint8_t>(integral * 255) : 0);
    product->setLedBrightness(RMPLed::LCD_BRIGHTNESS, powered ? static_cast<uint8_t>(lcd * 255) : 0);
    product->setLedBrightness(RMPLed::OVERALL_LEDS_BRIGHTNESS, powered ? 255 : 0);
}
