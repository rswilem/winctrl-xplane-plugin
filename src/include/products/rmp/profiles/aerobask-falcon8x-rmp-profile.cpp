#include "aerobask-falcon8x-rmp-profile.h"

#include "dataref.h"
#include "product-rmp.h"

#include <cstdio>
#include <string>
#include <vector>

// Aerobask Falcon 8X. The cockpit has no RMP of its own: VHF1 and VHF2 are tuned with the
// aerobask/radios/* knob commands on the pedestal, which tune the standby frequency, and flipped
// with the stock sim/radios/com*_standy_flip. The hardware VHF1/VHF2 keys pick which radio the
// display and knobs work on; the other mode keys have no radio behind them.

namespace {
    // The 8.33 datarefs hold the frequency in kHz (e.g. 122800 -> "122.800").
    std::string formatVhfFreq(int hz833) {
        if (hz833 <= 0) {
            return "      ";
        }

        char buf[16];
        snprintf(buf, sizeof(buf), "%.3f", hz833 / 1000.0);
        return std::string(buf);
    }

    // Pseudo datarefs, resolved against the selected radio in buttonPressed.
    constexpr const char *kSelectVhf1 = "select/vhf1";
    constexpr const char *kSelectVhf2 = "select/vhf2";
    constexpr const char *kSwap = "swap";
    constexpr const char *kCoarseDn = "coarse_dn";
    constexpr const char *kCoarseUp = "coarse_up";
    constexpr const char *kFineDn = "fine_dn";
    constexpr const char *kFineUp = "fine_up";
} // namespace

AerobaskFalcon8XRMPProfile::AerobaskFalcon8XRMPProfile(ProductRMP *product) :
    RMPAircraftProfile(product) {
    // The first officer's unit starts on VHF2, the others on VHF1.
    selectedCom = product->deviceVariant == RMPDeviceVariant::VARIANT_FIRSTOFFICER ? 2 : 1;

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit/electrical/avionics_on", [this, product](bool poweredOn) {
        uint8_t brightness = poweredOn ? 200 : 0;
        product->setLedBrightness(RMPLed::BACKLIGHT, brightness);
        product->setLedBrightness(RMPLed::LCD_BRIGHTNESS, brightness);
        product->setLedBrightness(RMPLed::OVERALL_LEDS_BRIGHTNESS, poweredOn ? 255 : 0);
        product->forceStateSync();
        updateDisplays();
    },
        this);

    selectCom(selectedCom);
}

bool AerobaskFalcon8XRMPProfile::IsEligible() {
    return Dataref::getInstance()->exists("aerobask/otto/knob_at_man_fms");
}

const std::vector<std::string> &AerobaskFalcon8XRMPProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {
        "sim/cockpit/electrical/avionics_on",
        "sim/cockpit2/radios/actuators/com1_frequency_hz_833",
        "sim/cockpit2/radios/actuators/com1_standby_frequency_hz_833",
        "sim/cockpit2/radios/actuators/com2_frequency_hz_833",
        "sim/cockpit2/radios/actuators/com2_standby_frequency_hz_833",
    };
    return datarefs;
}

const std::unordered_map<uint16_t, RMPButtonDef> &AerobaskFalcon8XRMPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, RMPButtonDef> buttons = {
        {0, {"Flip frequencies", kSwap}},
        {1, {"VHF 1", kSelectVhf1}},
        {2, {"VHF 2", kSelectVhf2}},
        // VHF3, LOAD, HF, AM and the NAV keys have no radio behind them.
        {3, {"VHF 3", ""}},
        {4, {"LOAD", ""}},
        {5, {"HF1", ""}},
        {6, {"HF2", ""}},
        {7, {"AM", ""}},
        {8, {"NAV", ""}},
        {9, {"VOR", ""}},
        {10, {"ILS", ""}},
        {11, {"GLS", ""}},
        {12, {"MLS", ""}},
        {13, {"ADF", ""}},
        {14, {"Knob Large L", kCoarseDn}},
        {15, {"Knob Large R", kCoarseUp}},
        {16, {"Knob Small L", kFineDn}},
        {17, {"Knob Small R", kFineUp}},
        {18, {"Knob depress", ""}},
        {19, {"Switch On", ""}},
        {20, {"Switch Off", ""}},
    };
    return buttons;
}

void AerobaskFalcon8XRMPProfile::selectCom(int com) {
    selectedCom = com;
    product->setLedBrightness(RMPLed::VHF1, com == 1 ? 255 : 0);
    product->setLedBrightness(RMPLed::VHF2, com == 2 ? 255 : 0);
    updateDisplays();
}

void AerobaskFalcon8XRMPProfile::buttonPressed(const RMPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    const std::string &action = button->dataref;
    if (action == kSelectVhf1 || action == kSelectVhf2) {
        selectCom(action == kSelectVhf1 ? 1 : 2);
        return;
    }

    std::string com = "com" + std::to_string(selectedCom);
    std::string cmd;
    if (action == kSwap) {
        cmd = "sim/radios/" + com + "_standy_flip";
    } else if (action == kCoarseDn) {
        cmd = "aerobask/radios/" + com + "_coarse_dn";
    } else if (action == kCoarseUp) {
        cmd = "aerobask/radios/" + com + "_coarse_up";
    } else if (action == kFineDn) {
        cmd = "aerobask/radios/" + com + "_fine_dn";
    } else if (action == kFineUp) {
        cmd = "aerobask/radios/" + com + "_fine_up";
    } else {
        return;
    }

    Dataref::getInstance()->executeCommand(cmd.c_str());
}

void AerobaskFalcon8XRMPProfile::updateDisplays() {
    if (!product) {
        return;
    }

    auto dm = Dataref::getInstance();
    if (!dm->getCached<bool>("sim/cockpit/electrical/avionics_on")) {
        product->setDisplayText("      ", "      ");
        return;
    }

    std::string base = "sim/cockpit2/radios/actuators/com" + std::to_string(selectedCom);
    std::string active = formatVhfFreq(dm->getCached<int>((base + "_frequency_hz_833").c_str()));
    std::string stby = formatVhfFreq(dm->getCached<int>((base + "_standby_frequency_hz_833").c_str()));

    product->setDisplayText(active, stby);
}
