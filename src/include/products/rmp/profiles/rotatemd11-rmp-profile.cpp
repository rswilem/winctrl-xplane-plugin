#include "rotatemd11-rmp-profile.h"

#include "dataref.h"
#include "product-rmp.h"

#include <algorithm>
#include <cstdio>

// The MD-11 radio control panels on an RMP: the captain's RMP works the left panel, the first
// officer's the right one and the standby RMP the centre one. VHF1-3, HF1 and HF2 select the
// panel's radio, the knobs tune its standby frequency and the swap button swaps the two, all
// through the panel's own commands.

namespace {
    constexpr const char *kPowered = "Rotate/aircraft/systems/elec_dc_batt_bus_pwrd";
    constexpr const char *kPanelLighting = "Rotate/aircraft/systems/radio_back_light_rat";

    constexpr const char *kBlank = "      ";

    // Each radio has two frequencies in kHz; the active side, 0 or 1, says which of them is in use
    std::string radioDataref(const std::string &radio, const char *suffix) {
        return "Rotate/aircraft/systems/radio_" + radio + suffix;
    }

    // VHF and HF frequencies alike, in MHz
    std::string formatFrequency(int khz) {
        if (khz <= 0) {
            return kBlank;
        }

        char buf[16];
        snprintf(buf, sizeof(buf), "%.3f", khz / 1000.0);
        return std::string(buf);
    }

    int panelNumber(RMPDeviceVariant variant) {
        switch (variant) {
            case RMPDeviceVariant::VARIANT_FIRSTOFFICER:
                return 2;
            case RMPDeviceVariant::VARIANT_STBY:
                return 3;
            case RMPDeviceVariant::VARIANT_CAPTAIN:
                return 1;
        }
        return 1;
    }
} // namespace

RotateMD11RMPProfile::RotateMD11RMPProfile(ProductRMP *product) :
    RMPAircraftProfile(product),
    panel("radio_" + std::to_string(panelNumber(product->deviceVariant)) + "_") {
    const std::string commands = "Rotate/aircraft/controls_c/" + panel;
    buttons = {
        {0, {"Flip frequencies", commands + "swap"}},
        {1, {"VHF 1", commands + "vhf_1"}},
        {2, {"VHF 2", commands + "vhf_2"}},
        {3, {"VHF 3", commands + "vhf_3"}},
        {5, {"HF1", commands + "hf_1"}},
        {6, {"HF2", commands + "hf_2"}},
        // The large knob tunes the MHz, the small one the kHz
        {14, {"Knob Large L", commands + "freq_units_dn"}},
        {15, {"Knob Large R", commands + "freq_units_up"}},
        {16, {"Knob Small L", commands + "freq_decimals_dn"}},
        {17, {"Knob Small R", commands + "freq_decimals_up"}},
        // The panels have no NAV or ADF radios, nor a power switch of their own
    };

    datarefs = {kPowered};
    for (const char *radio : kRadios) {
        datarefs.push_back("Rotate/aircraft/controls/" + panel + radio + "_sel_lt");
        datarefs.push_back(radioDataref(radio, "_active_side"));
        datarefs.push_back(radioDataref(radio, "_freq_sel1_khz"));
        datarefs.push_back(radioDataref(radio, "_freq_sel2_khz"));
    }

    product->setLedBrightness(RMPLed::OVERALL_LEDS_BRIGHTNESS, 255);

    Dataref::getInstance()->monitorExistingDataref<float>(kPanelLighting, [this](float) {
        updateBacklight();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>(kPowered, [this](bool) {
        updateBacklight();
    },
        this);

    // The monitors only report changes, so a dark panel would otherwise keep the product's defaults
    updateBacklight();
    updateLeds();
}

bool RotateMD11RMPProfile::IsEligible() {
    return Dataref::getInstance()->exists("Rotate/aircraft/systems/gcp_alt_presel_ft");
}

const std::vector<std::string> &RotateMD11RMPProfile::displayDatarefs() const {
    return datarefs;
}

const std::unordered_map<uint16_t, RMPButtonDef> &RotateMD11RMPProfile::buttonDefs() const {
    return buttons;
}

void RotateMD11RMPProfile::buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    // Held for as long as the hardware button, so the cockpit's moves with it
    Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
}

std::string RotateMD11RMPProfile::selectedRadio() const {
    for (const char *radio : kRadios) {
        std::string lamp = "Rotate/aircraft/controls/" + panel + radio + "_sel_lt";
        if (Dataref::getInstance()->getCached<int>(lamp.c_str()) != 0) {
            return radio;
        }
    }
    return "";
}

void RotateMD11RMPProfile::updateDisplays() {
    // The select lamps are display datarefs too, so the LEDs follow them here
    updateLeds();

    auto dataref = Dataref::getInstance();
    std::string radio = selectedRadio();
    if (!dataref->getCached<bool>(kPowered) || radio.empty()) {
        product->setDisplayText(kBlank, kBlank);
        return;
    }

    int first = dataref->getCached<int>(radioDataref(radio, "_freq_sel1_khz").c_str());
    int second = dataref->getCached<int>(radioDataref(radio, "_freq_sel2_khz").c_str());
    bool secondActive = dataref->getCached<int>(radioDataref(radio, "_active_side").c_str()) == 1;
    product->setDisplayText(formatFrequency(secondActive ? second : first), formatFrequency(secondActive ? first : second));
}

void RotateMD11RMPProfile::updateBacklight() {
    auto dataref = Dataref::getInstance();
    bool powered = dataref->getCached<bool>(kPowered);
    float level = std::clamp(dataref->getCached<float>(kPanelLighting), 0.0f, 1.0f);
    product->setLedBrightness(RMPLed::BACKLIGHT, powered ? static_cast<uint8_t>(level * 255) : 0);
    product->setLedBrightness(RMPLed::LCD_BRIGHTNESS, powered ? 255 : 0);
}

void RotateMD11RMPProfile::updateLeds() {
    bool powered = Dataref::getInstance()->getCached<bool>(kPowered);
    std::string radio = selectedRadio();
    product->setLedBrightness(RMPLed::VHF1, powered && radio == "vhf1" ? 255 : 0);
    product->setLedBrightness(RMPLed::VHF2, powered && radio == "vhf2" ? 255 : 0);
    product->setLedBrightness(RMPLed::VHF3, powered && radio == "vhf3" ? 255 : 0);
    product->setLedBrightness(RMPLed::HF1, powered && radio == "hf1" ? 255 : 0);
    product->setLedBrightness(RMPLed::HF2, powered && radio == "hf2" ? 255 : 0);
}
