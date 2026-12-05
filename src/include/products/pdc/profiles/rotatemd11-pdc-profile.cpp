#include "rotatemd11-pdc-profile.h"

#include "dataref.h"
#include "product-pdc.h"

#include <algorithm>
#include <cmath>
#include <vector>
#include <XPLMProcessing.h>

// The PDC works its own side's EIS control panel: the ND mode and range, the display options and
// the bearing needles, plus the side's baro setting and minimums. TERR and CTR have no counterpart,
// RANGE TFC selects the TCAS mode and FPV the MAG/TRU selector. MTRS switches the FGS altitude
// between feet and metres.

namespace {
    constexpr const char *kPowered = "Rotate/aircraft/systems/elec_dc_batt_bus_pwrd";
    // The PDC sits on the glareshield like the FGS panel
    constexpr const char *kPanelLighting = "Rotate/aircraft/systems/light_fgs_panel_brt_ratio";

    // The aircraft's per-side state, indexed by side
    constexpr const char *kVorShown[] = {"Rotate/aircraft/systems/gcp_vor1_show", "Rotate/aircraft/systems/gcp_vor2_show"};
    constexpr const char *kAdfShown[] = {"Rotate/aircraft/systems/gcp_adf1_show", "Rotate/aircraft/systems/gcp_adf2_show"};
    // 0 for inHg, 1 for hPa
    constexpr const char *kBaroUnits = "Rotate/aircraft/systems/gcp_baro_inhg_hpa_mode";
    // A float array, in nautical miles, from 10 to 640, doubling with each step
    constexpr const char *kRange = "Rotate/aircraft/systems/gcp_range_nm";
    constexpr int kMinimumRange = 10;

    // Button entries that name an action on the selected side, not a command
    constexpr const char *kSelectNeedle1 = "needle 1";
    constexpr const char *kSelectNeedle2 = "needle 2";
    constexpr const char *kSelectBaroUnits = "baro units";
    constexpr const char *kSelectRange = "range";

    // A held knob steps again after this delay, and then at these intervals. Each step is one
    // command: 0.01 inHg or 1 hPa of baro, 1 ft of minimums.
    constexpr float kRepeatDelay = 0.5f;
    constexpr float kSlowRepeatInterval = 0.15f;
    constexpr float kFastRepeatInterval = 0.05f;
    // The slow contact closes again briefly on the way back from the fast detent
    constexpr float kFastReleaseWindow = 0.3f;

    bool isFast(const PDCButtonDef *button) {
        return std::abs(button->value) > 1.0;
    }
} // namespace

RotateMD11PDCProfile::RotateMD11PDCProfile(ProductPDC *product) :
    PDCAircraftProfile(product),
    side(product->isCaptainSide() ? "l" : "r"),
    sideIndex(product->isCaptainSide() ? 0 : 1) {
    Dataref::getInstance()->monitorExistingDataref<bool>(kPowered, [this](bool) {
        updateBacklight();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<float>(kPanelLighting, [this](float) {
        updateBacklight();
    },
        this);

    // The monitors only report changes, so a dark panel would otherwise keep the product's default brightness
    updateBacklight();
}

bool RotateMD11PDCProfile::IsEligible() {
    return Dataref::getInstance()->exists("Rotate/aircraft/systems/gcp_alt_presel_ft");
}

std::string RotateMD11PDCProfile::command(const std::string &name, const std::string &suffix) const {
    return "Rotate/aircraft/controls_c/" + name + "_" + side + suffix;
}

const std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef> &RotateMD11PDCProfile::buttonDefs() const {
    static std::unordered_map<PDCDeviceVariant, std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>> cache;

    auto it = cache.find(product->deviceVariant);
    if (it != cache.end()) {
        return it->second;
    }

    constexpr auto phased = PDCDatarefType::EXECUTE_CMD_PHASED;
    // The value of a needle selector entry is its Needle enumerator, of a range position its range in nm
    return cache.try_emplace(product->deviceVariant,
                    std::unordered_map<PDCButtonIndex3N3M, PDCButtonDef>{
                        {{0, 0}, {"FPV", command("mag_tru"), phased}},
                        {{1, 1}, {"MTRS", "Rotate/aircraft/controls_c/fgs_ft_m", phased}},
                        {{2, 3}, {"WXR", command("eis_wx_on"), phased}},
                        {{3, 4}, {"STA", command("eis_show_vor"), phased}},
                        {{4, 5}, {"WPT", command("eis_show_wpt"), phased}},
                        {{5, 6}, {"ARPT", command("eis_show_apt"), phased}},
                        {{6, 7}, {"DATA", command("eis_show_data"), phased}},
                        {{7, 8}, {"POS", command("eis_show_traffic"), phased}},
                        {{15, 16}, {"Mins RST", command("minim_reset"), phased}},
                        {{17, 18}, {"RANGE TFC", command("eis_mode_tcas"), phased}},
                        {{18, 19}, {"Baro STD", command("baro_std_set"), phased}},

                        {{9, 10}, {"LEFT VOR1", kSelectNeedle1, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::VOR)}},
                        {{10, 11}, {"LEFT OFF", kSelectNeedle1, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::Off)}},
                        {{11, 12}, {"LEFT ADF1", kSelectNeedle1, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::ADF)}},
                        {{12, 13}, {"RIGHT VOR2", kSelectNeedle2, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::VOR)}},
                        {{13, 14}, {"RIGHT OFF", kSelectNeedle2, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::Off)}},
                        {{14, 15}, {"RIGHT ADF2", kSelectNeedle2, PDCDatarefType::SET_VALUE, static_cast<double>(Needle::ADF)}},

                        {{23, 24}, {"Mins RADIO", command("minim_ra_baro", "_dn")}},
                        {{24, 25}, {"Mins BARO", command("minim_ra_baro", "_up")}},
                        {{25, 26}, {"Baro inHg", kSelectBaroUnits, PDCDatarefType::SET_VALUE, 0.0}},
                        {{26, 27}, {"Baro HPA", kSelectBaroUnits, PDCDatarefType::SET_VALUE, 1.0}},

                        {{27, 28}, {"Map APP", command("eis_mode_appr")}},
                        {{28, 29}, {"Map VOR", command("eis_mode_vor")}},
                        {{29, 30}, {"Map MAP", command("eis_mode_map")}},
                        {{30, 31}, {"Map PLN", command("eis_mode_plan")}},

                        {{-1, 20}, {"3M Range Minus", command("eis_range_decr"), phased}},
                        {{-1, 21}, {"3M Range Plus", command("eis_range_incr"), phased}},
                        {{31, -1}, {"3N Map range 5", kSelectRange, PDCDatarefType::SET_VALUE, 5.0}},
                        {{32, -1}, {"3N Map range 10", kSelectRange, PDCDatarefType::SET_VALUE, 10.0}},
                        {{33, -1}, {"3N Map range 20", kSelectRange, PDCDatarefType::SET_VALUE, 20.0}},
                        {{34, -1}, {"3N Map range 40", kSelectRange, PDCDatarefType::SET_VALUE, 40.0}},
                        {{35, -1}, {"3N Map range 80", kSelectRange, PDCDatarefType::SET_VALUE, 80.0}},
                        {{36, -1}, {"3N Map range 160", kSelectRange, PDCDatarefType::SET_VALUE, 160.0}},
                        {{37, -1}, {"3N Map range 320", kSelectRange, PDCDatarefType::SET_VALUE, 320.0}},
                        {{38, -1}, {"3N Map range 640", kSelectRange, PDCDatarefType::SET_VALUE, 640.0}},

                        // The knob values give the direction, and the fast detent with ±10
                        {{21, 22}, {"Baro knob left fast", command("baro_set", "_dn"), PDCDatarefType::ADD_BARO_REPEATING, -10.0}},
                        {{42, 37}, {"Baro knob left slow", command("baro_set", "_dn"), PDCDatarefType::ADD_BARO_REPEATING, -1.0}},
                        {{44, 39}, {"Baro knob right slow", command("baro_set", "_up"), PDCDatarefType::ADD_BARO_REPEATING, 1.0}},
                        {{22, 23}, {"Baro knob right fast", command("baro_set", "_up"), PDCDatarefType::ADD_BARO_REPEATING, 10.0}},
                        {{19, 32}, {"Mins knob left fast", command("minim_alt_set", "_dn"), PDCDatarefType::ADD_MINIMUMS_REPEATING, -10.0}},
                        {{39, 33}, {"Mins knob left slow", command("minim_alt_set", "_dn"), PDCDatarefType::ADD_MINIMUMS_REPEATING, -1.0}},
                        {{41, 35}, {"Mins knob right slow", command("minim_alt_set", "_up"), PDCDatarefType::ADD_MINIMUMS_REPEATING, 1.0}},
                        {{20, 36}, {"Mins knob right fast", command("minim_alt_set", "_up"), PDCDatarefType::ADD_MINIMUMS_REPEATING, 10.0}},
                    })
        .first->second;
}

void RotateMD11PDCProfile::update() {
    float now = XPLMGetElapsedTime();

    for (KnobState *knob : {&baroKnob, &minimumsKnob}) {
        const PDCButtonDef *held = knob->fast ? knob->fast : knob->slow;
        if (!held || now < knob->nextStepTime) {
            continue;
        }

        knob->nextStepTime = now + (knob->fast ? kFastRepeatInterval : kSlowRepeatInterval);
        Dataref::getInstance()->executeCommand(held->dataref.c_str());
    }
}

void RotateMD11PDCProfile::buttonPressed(const PDCButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PDCDatarefType::ADD_BARO_REPEATING) {
        knobPressed(baroKnob, button, phase);
        return;
    }

    if (button->datarefType == PDCDatarefType::ADD_MINIMUMS_REPEATING) {
        knobPressed(minimumsKnob, button, phase);
        return;
    }

    // Push buttons are held for as long as the hardware button
    if (button->datarefType == PDCDatarefType::EXECUTE_CMD_PHASED) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
        return;
    }

    // Selector positions act once, as they are reached
    if (phase != xplm_CommandBegin) {
        return;
    }

    if (button->dataref == kSelectNeedle1 || button->dataref == kSelectNeedle2) {
        selectNeedle(button->dataref == kSelectNeedle1 ? 1 : 2, static_cast<Needle>(static_cast<int>(button->value)));
    } else if (button->dataref == kSelectBaroUnits) {
        selectBaroUnits(static_cast<int>(button->value));
    } else if (button->dataref == kSelectRange) {
        selectRange(static_cast<int>(button->value));
    } else {
        Dataref::getInstance()->executeCommand(button->dataref.c_str());
    }
}

int RotateMD11PDCProfile::sideValue(const char *dataref) const {
    std::vector<int> values = Dataref::getInstance()->get<std::vector<int>>(dataref);
    return sideIndex < static_cast<int>(values.size()) ? values[sideIndex] : 0;
}

int RotateMD11PDCProfile::sideRange() const {
    std::vector<float> ranges = Dataref::getInstance()->get<std::vector<float>>(kRange);
    return sideIndex < static_cast<int>(ranges.size()) ? static_cast<int>(std::lround(ranges[sideIndex])) : 0;
}

void RotateMD11PDCProfile::selectNeedle(int needle, Needle position) {
    // The VOR and ADF buttons toggle their needle, and showing one hides the other
    bool vorShown = sideValue(kVorShown[needle - 1]) == 1;
    bool adfShown = sideValue(kAdfShown[needle - 1]) == 1;
    std::string number = std::to_string(needle);

    if (position == Needle::VOR && !vorShown) {
        Dataref::getInstance()->executeCommand(command("eis_vor" + number + "_show").c_str());
    } else if (position == Needle::ADF && !adfShown) {
        Dataref::getInstance()->executeCommand(command("eis_adf" + number + "_show").c_str());
    } else if (position == Needle::Off && vorShown) {
        Dataref::getInstance()->executeCommand(command("eis_vor" + number + "_show").c_str());
    } else if (position == Needle::Off && adfShown) {
        Dataref::getInstance()->executeCommand(command("eis_adf" + number + "_show").c_str());
    }
}

void RotateMD11PDCProfile::selectBaroUnits(int hectopascals) {
    // The aircraft has a single button switching between the two
    if (sideValue(kBaroUnits) != hectopascals) {
        Dataref::getInstance()->executeCommand(command("baro_units").c_str());
    }
}

void RotateMD11PDCProfile::selectRange(int nauticalMiles) {
    // The aircraft only steps its range, so step it by the doublings between the two
    int current = std::max(sideRange(), kMinimumRange);
    int target = std::max(nauticalMiles, kMinimumRange);
    int steps = static_cast<int>(std::lround(std::log2(static_cast<double>(target) / current)));

    std::string step = command(steps > 0 ? "eis_range_incr" : "eis_range_decr");
    for (int i = std::abs(steps); i > 0; i--) {
        Dataref::getInstance()->executeCommand(step.c_str());
    }
}

void RotateMD11PDCProfile::knobPressed(KnobState &knob, const PDCButtonDef *button, XPLMCommandPhase phase) {
    float now = XPLMGetElapsedTime();

    if (phase == xplm_CommandBegin) {
        if (isFast(button)) {
            knob.fast = button;
            knob.nextStepTime = now + kFastRepeatInterval;
            Dataref::getInstance()->executeCommand(button->dataref.c_str());
        } else {
            knob.slow = button;
            knob.nextStepTime = now + kRepeatDelay;
            // Skip the step while the fast detent is engaged or being released through
            if (!knob.fast && now - knob.fastReleaseTime > kFastReleaseWindow) {
                Dataref::getInstance()->executeCommand(button->dataref.c_str());
            }
        }
        return;
    }

    if (isFast(button)) {
        knob.fast = nullptr;
        knob.fastReleaseTime = now;
        knob.nextStepTime = now + kRepeatDelay;
    } else {
        knob.slow = nullptr;
    }
}

void RotateMD11PDCProfile::updateBacklight() {
    auto dataref = Dataref::getInstance();
    bool powered = dataref->getCached<bool>(kPowered);
    float level = std::clamp(dataref->getCached<float>(kPanelLighting), 0.0f, 1.0f);
    product->setLedBrightness(PDCLed::BACKLIGHT, powered ? static_cast<uint8_t>(level * 255) : 0);
}
