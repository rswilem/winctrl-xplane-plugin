#include "dwsim-atr72-pdc-profile.h"

#include "dataref.h"
#include "product-pdc.h"

#include <algorithm>
#include <cmath>
#include <XPLMProcessing.h>

namespace {
    constexpr float kRepeatDelay = 0.5f;
    constexpr float kSlowRepeatInterval = 0.15f;
    constexpr float kFastRepeatInterval = 0.03f;
    constexpr float kFastReleaseWindow = 0.3f;
}

DWSimATR72PDCProfile::DWSimATR72PDCProfile(ProductPDC *product) :
    PDCAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<float>("DWSim/ATR_Series/lit/cockpit/mipPed/brightness", [product](float brightness) {
        float level = std::isfinite(brightness) ? std::clamp(brightness, 0.0f, 1.0f) : 0.0f;
        product->setLedBrightness(PDCLed::BACKLIGHT, static_cast<uint8_t>(std::lround(level * 255.0f)));
        product->forceStateSync();
    },
        this);
}

bool DWSimATR72PDCProfile::IsEligible() {
    return Dataref::getInstance()->exists("DWSim/ATR_Series/afcs/alt_sel_ft");
}

const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &DWSimATR72PDCProfile::buttonDefs() const {
    static std::unordered_map<PDCDeviceVariant, std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const bool captain = product->isCaptainSide();
    const std::string baroDown = captain ? "sim/instruments/barometer_down" : "sim/instruments/barometer_copilot_down";
    const std::string baroUp = captain ? "sim/instruments/barometer_up" : "sim/instruments/barometer_copilot_up";
    const std::string baroStd = captain ? "sim/instruments/barometer_std" : "sim/instruments/barometer_copilot_std";

    return cache.try_emplace(product->deviceVariant,
                    std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>{
                        {{18, 19}, {"Baro STD", baroStd}},
                        {{21, 22}, {"Baro knob left fast", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -10.0}},
                        {{22, 23}, {"Baro knob right fast", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 10.0}},
                        {{42, 37}, {"Baro knob left slow", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -1.0}},
                        {{43, 38}, {"Baro knob center", ""}},
                        {{44, 39}, {"Baro knob right slow", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 1.0}},
                    })
        .first->second;
}

void DWSimATR72PDCProfile::update() {
    const PDCButtonDef *held = baroFast ? baroFast : baroSlow;
    float now = XPLMGetElapsedTime();
    if (!held || now < baroLastCommandTime) {
        return;
    }

    baroLastCommandTime = now + (baroFast ? kFastRepeatInterval : kSlowRepeatInterval);
    Dataref::getInstance()->executeCommand(held->dataref.c_str());
}

void DWSimATR72PDCProfile::buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PDCDatarefType::ADD_BARO_REPEATING) {
        baroPressed(button, phase);
    } else if (phase == xplm_CommandBegin) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str());
    }
}

void DWSimATR72PDCProfile::baroPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    bool isFast = std::abs(button->value) > 1.0;
    float now = XPLMGetElapsedTime();

    if (phase == xplm_CommandBegin) {
        baroLastCommandTime = now + kRepeatDelay;

        if (isFast) {
            baroFast = button;
            Dataref::getInstance()->executeCommand(button->dataref.c_str());
        } else {
            baroSlow = button;
            if (now - baroFastReleaseTime >= kFastReleaseWindow) {
                Dataref::getInstance()->executeCommand(button->dataref.c_str());
            }
        }
        return;
    }

    if (isFast) {
        baroFast = nullptr;
        baroFastReleaseTime = now;
        baroLastCommandTime = now + kRepeatDelay;
    } else {
        baroSlow = nullptr;
    }
}
