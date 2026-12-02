#include "q4xp-pdc-profile.h"

#include "dataref.h"
#include "product-pdc.h"

#include <algorithm>
#include <cmath>
#include <vector>
#include <XPLMProcessing.h>

namespace {
    constexpr float kRepeatDelay = 0.5f;
    constexpr float kSlowRepeatInterval = 0.15f;
    constexpr float kFastReleaseWindow = 0.3f;
}

Q4XPPDCProfile::Q4XPPDCProfile(ProductPDC *product) :
    PDCAircraftProfile(product) {
    baroKnob.fastRepeatInterval = 0.03f;
    minimumsKnob.fastRepeatInterval = 0.05f;

    Dataref::getInstance()->monitorExistingDataref<std::vector<float>>("FJS/Q4XP/Lights/panelText_LIT", [product](const std::vector<float> &brightness) {
        if (brightness.size() <= 1) {
            return;
        }

        product->setLedBrightness(PDCLed::BACKLIGHT, static_cast<uint8_t>(std::clamp(brightness[1], 0.0f, 1.0f) * 255));
        product->forceStateSync();
    },
        this);
}

bool Q4XPPDCProfile::IsEligible() {
    return Dataref::getInstance()->exists("FJS/Q4XP/cdu1/text_line_0");
}

const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &Q4XPPDCProfile::buttonDefs() const {
    static std::unordered_map<PDCDeviceVariant, std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    const bool captain = product->isCaptainSide();
    const std::string icp = captain ? "FJS/Q4XP/ICP1/" : "FJS/Q4XP/ICP2/";
    const std::string efis = captain ? "FJS/Q4XP/Knobs/efis_left_" : "FJS/Q4XP/Knobs/efis_right_";
    const std::string baroDown = captain ? "sim/instruments/barometer_down" : "sim/instruments/barometer_copilot_down";
    const std::string baroUp = captain ? "sim/instruments/barometer_up" : "sim/instruments/barometer_copilot_up";
    const std::string rangeCmds = efis + "range_dn," + efis + "range_up";
    const std::string dhMdaSel = captain ? "FJS/Q4XP/Knobs/icp_dh_mda_sel_pilot_" : "FJS/Q4XP/Knobs/icp_dh_mda_sel_copilot_";

    return cache.try_emplace(product->deviceVariant,
                    std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>{
                        {{0, 0}, {"FPV", ""}},
                        {{1, 1}, {"MTRS", ""}},
                        {{-1, 2}, {"3M VSD", ""}},
                        {{2, 3}, {"WXR", ""}},
                        {{3, 4}, {"STA", ""}},
                        {{4, 5}, {"WPT", ""}},
                        {{5, 6}, {"ARPT", ""}},
                        {{6, 7}, {"DATA", ""}},
                        {{7, 8}, {"POS", ""}},
                        {{8, 9}, {"TERR", ""}},
                        {{9, 10}, {"LEFT VOR1", ""}},
                        {{10, 11}, {"LEFT OFF", ""}},
                        {{11, 12}, {"LEFT ADF1", ""}},
                        {{12, 13}, {"RIGHT VOR2", ""}},
                        {{13, 14}, {"RIGHT OFF", ""}},
                        {{14, 15}, {"RIGHT ADF2", ""}},
                        {{15, 16}, {"Mins RST", ""}},
                        {{16, 17}, {"VOR MAP CTR", ""}},
                        {{17, 18}, {"RANGE TFC", ""}},
                        {{18, 19}, {"Baro STD", icp + "Push_to_Std", PDCDatarefType::EXECUTE_CMD_PHASED}},
                        {{-1, 20}, {"3M Range Minus", efis + "range_dn"}},
                        {{-1, 21}, {"3M Range Plus", efis + "range_up"}},
                        {{21, 22}, {"Baro knob left fast", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -10.0}},
                        {{22, 23}, {"Baro knob right fast", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 10.0}},
                        {{23, 24}, {"Mins RADIO", dhMdaSel + "dn"}},
                        {{24, 25}, {"Mins BARO", dhMdaSel + "up"}},
                        {{25, 26}, {"Baro inHg", ""}},
                        {{26, 27}, {"Baro HPA", ""}},
                        {{27, 28}, {"Map APP", ""}},
                        {{28, 29}, {"Map VOR", ""}},
                        {{29, 30}, {"Map MAP", ""}},
                        {{30, 31}, {"Map PLN", ""}},
                        {{31, -1}, {"3N Map range 5", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
                        {{32, -1}, {"3N Map range 10", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
                        {{33, -1}, {"3N Map range 20", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
                        {{34, -1}, {"3N Map range 40", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
                        {{35, -1}, {"3N Map range 80", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
                        {{36, -1}, {"3N Map range 160", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
                        {{37, -1}, {"3N Map range 320", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 6.0}},
                        {{38, -1}, {"3N Map range 640", rangeCmds, PDCDatarefType::SET_VALUE_USING_COMMANDS, 7.0}},
                        {{19, 32}, {"Mins knob left fast", icp + "HD_MDA_Knob_Down", PDCDatarefType::ADD_MINIMUMS_REPEATING, -10.0}},
                        {{39, 33}, {"Mins knob left slow", icp + "HD_MDA_Knob_Down", PDCDatarefType::ADD_MINIMUMS_REPEATING, -1.0}},
                        {{40, 34}, {"Mins knob center", ""}},
                        {{41, 35}, {"Mins knob right slow", icp + "HD_MDA_Knob_Up", PDCDatarefType::ADD_MINIMUMS_REPEATING, 1.0}},
                        {{20, 36}, {"Mins knob right fast", icp + "HD_MDA_Knob_Up", PDCDatarefType::ADD_MINIMUMS_REPEATING, 10.0}},
                        {{42, 37}, {"Baro knob left slow", baroDown, PDCDatarefType::ADD_BARO_REPEATING, -1.0}},
                        {{43, 38}, {"Baro knob center", ""}},
                        {{44, 39}, {"Baro knob right slow", baroUp, PDCDatarefType::ADD_BARO_REPEATING, 1.0}},
                    })
        .first->second;
}

void Q4XPPDCProfile::update() {
    float now = XPLMGetElapsedTime();

    for (KnobState *knob : {&baroKnob, &minimumsKnob}) {
        const PDCButtonDef *held = knob->fast ? knob->fast : knob->slow;
        if (!held || now < knob->lastCommandTime) {
            continue;
        }

        knob->lastCommandTime = now + (knob->fast ? knob->fastRepeatInterval : kSlowRepeatInterval);
        Dataref::getInstance()->executeCommand(held->dataref.c_str());
    }
}

void Q4XPPDCProfile::buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PDCDatarefType::ADD_BARO_REPEATING) {
        knobPressed(baroKnob, button, phase);
    } else if (button->datarefType == PDCDatarefType::ADD_MINIMUMS_REPEATING) {
        knobPressed(minimumsKnob, button, phase);
    } else if (phase == xplm_CommandBegin && button->datarefType == PDCDatarefType::SET_VALUE_USING_COMMANDS) {
        stepRange(button);
    } else if (phase == xplm_CommandBegin && button->datarefType == PDCDatarefType::EXECUTE_CMD_ONCE) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str());
    } else if (button->datarefType == PDCDatarefType::EXECUTE_CMD_PHASED) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
    }
}

void Q4XPPDCProfile::knobPressed(KnobState &knob, const PDCButtonDef *button, XPLMCommandPhase phase) {
    bool isFast = std::abs(button->value) > 1.0;
    float now = XPLMGetElapsedTime();

    if (phase == xplm_CommandBegin) {
        knob.lastCommandTime = now + kRepeatDelay;

        if (isFast) {
            knob.fast = button;
            Dataref::getInstance()->executeCommand(button->dataref.c_str());
        } else {
            knob.slow = button;
            if (now - knob.fastReleaseTime >= kFastReleaseWindow) {
                Dataref::getInstance()->executeCommand(button->dataref.c_str());
            }
        }
        return;
    }

    if (isFast) {
        knob.fast = nullptr;
        knob.fastReleaseTime = now;
        knob.lastCommandTime = now + kRepeatDelay;
    } else {
        knob.slow = nullptr;
    }
}

void Q4XPPDCProfile::stepRange(const PDCButtonDef *button) {
    size_t comma = button->dataref.find(',');
    if (comma == std::string::npos) {
        return;
    }

    int position = static_cast<int>(button->value);
    if (lastRangePosition >= 0) {
        const std::string cmd = position > lastRangePosition ? button->dataref.substr(comma + 1) : button->dataref.substr(0, comma);
        for (int i = std::abs(position - lastRangePosition); i > 0; i--) {
            Dataref::getInstance()->executeCommand(cmd.c_str());
        }
    }

    lastRangePosition = position;
}
