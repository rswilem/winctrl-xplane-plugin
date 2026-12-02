#include "rotatemd80-pdc-profile.h"

#include "dataref.h"
#include "product-pdc.h"

#include <algorithm>
#include <cmath>
#include <XPLMProcessing.h>

namespace {
    constexpr const char *kBattery = "Rotate/md80/electrical/battery_on";
    constexpr const char *kRange = "Rotate/md80/instruments/nav_display_range";
    constexpr int kMaxRange = 5;
    constexpr float kRepeatDelay = 0.5f;
    constexpr float kSlowRepeatInterval = 0.15f;
    constexpr float kFastRepeatInterval = 0.03f;
    constexpr float kFastReleaseWindow = 0.3f;
}

RotateMD80PDCProfile::RotateMD80PDCProfile(ProductPDC *product) :
    PDCAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<bool>(kBattery, [product](bool batteryOn) {
        product->setLedBrightness(PDCLed::BACKLIGHT, batteryOn ? 255 : 0);
        product->forceStateSync();
    },
        this);
}

bool RotateMD80PDCProfile::IsEligible() {
    return Dataref::getInstance()->exists("Rotate/md80/autopilot/alt_sel_ft");
}

const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &RotateMD80PDCProfile::buttonDefs() const {
    static std::unordered_map<PDCDeviceVariant, std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const bool captain = product->isCaptainSide();
    const std::string baroDown = captain ? "sim/instruments/barometer_down" : "sim/instruments/barometer_copilot_down";
    const std::string baroUp = captain ? "sim/instruments/barometer_up" : "sim/instruments/barometer_copilot_up";

    return cache.try_emplace(product->deviceVariant,
                    std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>{
                        {{-1, 20}, {"3M Range Minus", kRange, PDCDatarefType::ADD_RANGE_REPEATING, -1.0}},
                        {{-1, 21}, {"3M Range Plus", kRange, PDCDatarefType::ADD_RANGE_REPEATING, 1.0}},
                        {{21, 22}, {"Baro knob left fast", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -10.0}},
                        {{22, 23}, {"Baro knob right fast", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 10.0}},
                        {{31, -1}, {"3N Map range 5", kRange, PDCDatarefType::SET_VALUE, 0.0}},
                        {{32, -1}, {"3N Map range 10", kRange, PDCDatarefType::SET_VALUE, 0.0}},
                        {{33, -1}, {"3N Map range 20", kRange, PDCDatarefType::SET_VALUE, 1.0}},
                        {{34, -1}, {"3N Map range 40", kRange, PDCDatarefType::SET_VALUE, 2.0}},
                        {{35, -1}, {"3N Map range 80", kRange, PDCDatarefType::SET_VALUE, 3.0}},
                        {{36, -1}, {"3N Map range 160", kRange, PDCDatarefType::SET_VALUE, 4.0}},
                        {{37, -1}, {"3N Map range 320", kRange, PDCDatarefType::SET_VALUE, 5.0}},
                        {{38, -1}, {"3N Map range 640", kRange, PDCDatarefType::SET_VALUE, 5.0}},
                        {{42, 37}, {"Baro knob left slow", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -1.0}},
                        {{43, 38}, {"Baro knob center", ""}},
                        {{44, 39}, {"Baro knob right slow", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 1.0}},
                    })
        .first->second;
}

void RotateMD80PDCProfile::update() {
    const PDCButtonDef *held = baroFast ? baroFast : baroSlow;
    float now = XPLMGetElapsedTime();
    if (!held || now < baroLastCommandTime) {
        return;
    }

    baroLastCommandTime = now + (baroFast ? kFastRepeatInterval : kSlowRepeatInterval);
    Dataref::getInstance()->executeCommand(held->dataref.c_str());
}

void RotateMD80PDCProfile::buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PDCDatarefType::ADD_BARO_REPEATING) {
        baroPressed(button, phase);
    } else if (phase != xplm_CommandBegin) {
        return;
    } else if (button->datarefType == PDCDatarefType::ADD_RANGE_REPEATING) {
        stepRange(static_cast<int>(button->value));
    } else if (button->datarefType == PDCDatarefType::SET_VALUE) {
        Dataref::getInstance()->set<int>(button->dataref.c_str(), static_cast<int>(button->value));
    }
}

void RotateMD80PDCProfile::baroPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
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

void RotateMD80PDCProfile::stepRange(int delta) {
    auto dr = Dataref::getInstance();
    int current = static_cast<int>(std::lround(dr->get<float>(kRange)));
    dr->set<int>(kRange, std::clamp(current + delta, 0, kMaxRange));
}
