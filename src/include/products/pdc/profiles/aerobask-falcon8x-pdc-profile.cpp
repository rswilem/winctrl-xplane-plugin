#include "aerobask-falcon8x-pdc-profile.h"

#include "dataref.h"
#include "product-pdc.h"

#include <string>

// Aerobask Falcon 8X. Only the baro knob and STD are bound; the Falcon has no EFIS control panel
// matching the rest of the PDC. STD uses the Falcon's own per-side commands, the knob the generic
// barometer commands on both sides.

AerobaskFalcon8XPDCProfile::AerobaskFalcon8XPDCProfile(ProductPDC *product) :
    PDCAircraftProfile(product) {
    // The PDC connects at mid brightness, and the monitor below only fires on a change, so start
    // dark for a cold and dark aircraft.
    product->setLedBrightness(PDCLed::BACKLIGHT, 0);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autopilot_has_power", [product](bool hasPower) {
        product->setLedBrightness(PDCLed::BACKLIGHT, hasPower ? 200 : 0);
        product->forceStateSync();
    },
        this);
}

bool AerobaskFalcon8XPDCProfile::IsEligible() {
    return Dataref::getInstance()->exists("aerobask/otto/knob_at_man_fms");
}

const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &AerobaskFalcon8XPDCProfile::buttonDefs() const {
    static std::unordered_map<PDCDeviceVariant, std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>> cache;

    const bool isCaptain = product->isCaptainSide();
    const std::string baroUp = "sim/instruments/barometer_up";
    const std::string baroDown = "sim/instruments/barometer_down";
    const std::string baroStd = isCaptain ? "aerobask/baro/std_pilot" : "aerobask/baro/std_copilot";

    return cache.try_emplace(product->deviceVariant,
                    std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>{
                        {{18, 19}, {"Baro STD", baroStd}},
                        {{21, 22}, {"Baro knob left fast", baroDown}},
                        {{22, 23}, {"Baro knob right fast", baroUp}},
                        {{42, 37}, {"Baro knob left slow", baroDown}},
                        {{44, 39}, {"Baro knob right slow", baroUp}},
                    })
        .first->second;
}

void AerobaskFalcon8XPDCProfile::update() {
}

void AerobaskFalcon8XPDCProfile::buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    Dataref::getInstance()->executeCommand(button->dataref.c_str());
}
