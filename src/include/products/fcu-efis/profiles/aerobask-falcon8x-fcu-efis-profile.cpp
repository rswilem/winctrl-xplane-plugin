#include "aerobask-falcon8x-fcu-efis-profile.h"

#include "dataref.h"
#include "product-fcu-efis.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <XPLMUtilities.h>

// Aerobask Falcon 8X. The EASy FGP runs on X-Plane's generic autopilot: most FGP keys fire
// sim/autopilot/* directly, and the key lights are aerobask/otto/lit_*. The FGP has SPD, HDG and
// ALT windows but no vertical speed window, so V/S stays blank. SPD is only shown with MAN speed
// selected; in FMS speed the window displays dashes with the managed dot lit.
// SPEED FMS/MAN, HDG/TRK and ALT 100/1000 are two-position selectors on the FGP; the hardware keys
// and encoder switches flip them by reading the selector position.

static constexpr const char *kSpeedSelector = "aerobask/otto/knob_at_man_fms";      // 1 = FMS, 0 = MAN
static constexpr const char *kHdgTrkSelector = "aerobask/otto/knob_hdg_trk";        // 1 = TRK, 0 = HDG
static constexpr const char *kAltIncSelector = "aerobask/otto/knob_alt_increment";  // 1 = 1000 ft, 0 = 100 ft
static constexpr const char *kApSource = "sim/cockpit2/autopilot/autopilot_source"; // 0 = pilot, 1 = copilot

// Pseudo datarefs resolved in buttonPressed.
static constexpr const char *kSpeedFms = "speed/fms";
static constexpr const char *kSpeedMan = "speed/man";
static constexpr const char *kAltInc100 = "alt_inc/100";
static constexpr const char *kAltInc1000 = "alt_inc/1000";
static constexpr const char *kSidePilot = "side/pilot";
static constexpr const char *kSideCopilot = "side/copilot";
static constexpr const char *kBaroUnitLeftInHg = "baro_unit/left_inhg";
static constexpr const char *kBaroUnitLeftHpa = "baro_unit/left_hpa";
static constexpr const char *kBaroUnitRightInHg = "baro_unit/right_inhg";
static constexpr const char *kBaroUnitRightHpa = "baro_unit/right_hpa";

static void monitorLight(ProductFCUEfis *product, void *owner, const char *dataref, FCUEfisLed led) {
    Dataref::getInstance()->monitorExistingDataref<float>(dataref, [product, led](float value) {
        product->setLedBrightness(led, value > 0.5f ? 1 : 0);
    },
        owner);
}

static int wrapHeading(int degrees) {
    return ((degrees % 360) + 360) % 360;
}

AerobaskFalcon8XFCUEfisProfile::AerobaskFalcon8XFCUEfisProfile(ProductFCUEfis *product) :
    FCUEfisAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autopilot_has_power", [product](bool hasPower) {
        uint8_t backlight = hasPower ? 200 : 0;
        uint8_t screenBrightness = hasPower ? 180 : 0;
        uint8_t ledBrightness = hasPower ? 255 : 0;

        product->setLedBrightness(FCUEfisLed::BACKLIGHT, backlight);
        product->setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, backlight);
        product->setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, backlight);
        product->setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, backlight);

        product->setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, screenBrightness);
        product->setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, screenBrightness);
        product->setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, screenBrightness);

        product->setLedBrightness(FCUEfisLed::OVERALL_GREEN, ledBrightness);
        product->setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, ledBrightness);
        product->setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, ledBrightness);

        product->forceStateSync();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/servos_on", [product](bool isAutopilotEngaged) {
        product->setLedBrightness(FCUEfisLed::AP1_GREEN, isAutopilotEngaged ? 1 : 0);
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<float>("aerobask/otto/lit_side_copilot", [product](float value) {
        uint8_t brightness = value > 0.5f ? 1 : 0;
        product->setLedBrightness(FCUEfisLed::AP2_GREEN, brightness);
        product->setLedBrightness(FCUEfisLed::EFISR_LS_GREEN, brightness);
    },
        this);

    monitorLight(product, this, "aerobask/otto/lit_side_pilot", FCUEfisLed::EFISL_LS_GREEN);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autothrottle_on", [product](bool autothrottleOn) {
        product->setLedBrightness(FCUEfisLed::ATHR_GREEN, autothrottleOn ? 1 : 0);
    },
        this);

    monitorLight(product, this, "aerobask/otto/lit_lnav_arm", FCUEfisLed::LOC_GREEN);
    monitorLight(product, this, "aerobask/otto/lit_app_arm", FCUEfisLed::APPR_GREEN);
    monitorLight(product, this, "aerobask/otto/lit_clb", FCUEfisLed::EXPED_GREEN);
    monitorLight(product, this, "aerobask/otto/lit_fd_td_pilot", FCUEfisLed::EFISL_FD_GREEN);
    monitorLight(product, this, "aerobask/otto/lit_fd_td_copilot", FCUEfisLed::EFISR_FD_GREEN);

    product->setLedBrightness(FCUEfisLed::EFISL_CSTR_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISL_WPT_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISL_VORD_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISL_NDB_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISL_ARPT_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISR_CSTR_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISR_WPT_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISR_VORD_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISR_NDB_GREEN, 0);
    product->setLedBrightness(FCUEfisLed::EFISR_ARPT_GREEN, 0);

    bindHeadingStep("sim/autopilot/heading_up", 1);
    bindHeadingStep("sim/autopilot/heading_down", -1);
    bindHeadingSync();
    bindAltitudeStep("sim/autopilot/altitude_up", 1);
    bindAltitudeStep("sim/autopilot/altitude_down", -1);

    Dataref::getInstance()->executeChangedCallbacksForDataref("sim/cockpit2/autopilot/autopilot_has_power");
}

bool AerobaskFalcon8XFCUEfisProfile::isHeadingModeEngaged() {
    return Dataref::getInstance()->getCached<float>("aerobask/otto/lit_hdg_trk") > 0.5f;
}

// The FGP keeps its HDG/TRK preselect internally and only copies it to the sim dial while
// HDG/TRK is engaged, so count the knob clicks ourselves in other modes. Until HDG/TRK has
// been engaged once the starting value is unknown, so the clicks have nothing to step from.
void AerobaskFalcon8XFCUEfisProfile::bindHeadingStep(const char *command, int direction) {
    Dataref::getInstance()->bindExistingCommand(command, [this, direction](XPLMCommandPhase phase) {
        if (phase != xplm_CommandBegin || isHeadingModeEngaged() || !headingPreselectKnown) {
            return;
        }

        headingPreselectDeg = wrapHeading(headingPreselectDeg + direction);
        product->updateDisplays();
    },
        this);
}

// HDG sync on the knob sets the preselect to the current heading.
void AerobaskFalcon8XFCUEfisProfile::bindHeadingSync() {
    Dataref::getInstance()->bindExistingCommand("sim/autopilot/heading_sync", [this](XPLMCommandPhase phase) {
        if (phase != xplm_CommandBegin) {
            return;
        }

        float headingDeg = Dataref::getInstance()->get<float>("sim/cockpit2/gauges/indicators/heading_AHARS_deg_mag_pilot");
        headingPreselectDeg = wrapHeading(static_cast<int>(std::lround(headingDeg)));
        headingPreselectKnown = true;
        product->updateDisplays();
    },
        this);
}

void AerobaskFalcon8XFCUEfisProfile::syncHeadingPreselect() {
    if (!isHeadingModeEngaged()) {
        return;
    }

    float dialDeg = Dataref::getInstance()->getCached<float>("sim/cockpit2/autopilot/heading_dial_deg_mag_pilot");
    headingPreselectDeg = wrapHeading(static_cast<int>(std::lround(dialDeg)));
    headingPreselectKnown = true;
}

bool AerobaskFalcon8XFCUEfisProfile::isAltitudeHoldEngaged() {
    return Dataref::getInstance()->getCached<int>("sim/cockpit2/autopilot/altitude_hold_status") != 0;
}

// The FGP keeps its ALT preselect internally and only copies it to the sim dial in some
// vertical modes (CLB does, no mode and ALT HLD do not), so count the knob clicks ourselves.
// An unset preselect steps from 0, like the FGP's own.
void AerobaskFalcon8XFCUEfisProfile::bindAltitudeStep(const char *command, int direction) {
    Dataref::getInstance()->bindExistingCommand(command, [this, direction](XPLMCommandPhase phase) {
        if (phase != xplm_CommandBegin) {
            return;
        }

        bool thousands = Dataref::getInstance()->get<float>(kAltIncSelector) > 0.5f;
        altitudePreselectFt = std::max(0, altitudePreselectFt + direction * (thousands ? 1000 : 100));
        altitudePreselectKnown = true;
        product->updateDisplays();
    },
        this);
}

// A change of the sim dial outside ALT HLD is the FGP copying its preselect over, so take it.
// ALT HLD writes unrelated values into the dial, and the dial at load is a stale default.
void AerobaskFalcon8XFCUEfisProfile::syncAltitudePreselect() {
    int dialFt = static_cast<int>(std::lround(Dataref::getInstance()->getCached<float>("sim/cockpit2/autopilot/altitude_dial_ft")));
    bool dialChanged = lastAltitudeDialFt.has_value() && *lastAltitudeDialFt != dialFt;
    lastAltitudeDialFt = dialFt;

    if (dialChanged && !isAltitudeHoldEngaged()) {
        altitudePreselectFt = dialFt;
        altitudePreselectKnown = true;
    }
}

bool AerobaskFalcon8XFCUEfisProfile::IsEligible() {
    return Dataref::getInstance()->exists("aerobask/otto/knob_at_man_fms");
}

const std::vector<std::string> &AerobaskFalcon8XFCUEfisProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {
        "sim/cockpit2/autopilot/autopilot_has_power",
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit2/autopilot/airspeed_is_mach",
        kSpeedSelector,
        kHdgTrkSelector,
        "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot",
        "aerobask/otto/lit_hdg_trk",
        "aerobask/otto/lit_lnav_arm",
        "aerobask/otto/lit_vnav_arm",
        "sim/cockpit2/autopilot/altitude_dial_ft",
        "sim/cockpit2/autopilot/altitude_hold_status",
        "sim/cockpit2/gauges/actuators/barometer_setting_in_hg_pilot",
        "sim/cockpit2/gauges/actuators/barometer_setting_in_hg_copilot",
        "sim/cockpit2/gauges/actuators/barometer_setting_is_std_pilot",
        "sim/cockpit2/gauges/actuators/barometer_setting_is_std_copilot",
    };
    return datarefs;
}

const std::unordered_map<uint16_t, FCUEfisButtonDef> &AerobaskFalcon8XFCUEfisProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, FCUEfisButtonDef> buttons = {
        // FCU main buttons
        {0, {"SPD/MACH", "sim/autopilot/knots_mach_toggle"}},
        {1, {"LOC", "aerobask/otto/ap_nav"}},
        {2, {"TRK", kHdgTrkSelector}},
        {3, {"AP1", "sim/autopilot/servos_toggle"}},
        {4, {"AP2", "sim/autopilot/source_01"}},
        {5, {"A/THR", "sim/autopilot/autothrottle_toggle"}},
        {6, {"EXPED", "sim/autopilot/level_change"}},
        {7, {"METRIC", "sim/autopilot/altitude_hold"}},
        {8, {"APPR", "aerobask/otto/ap_app"}},

        // Speed encoder
        {9, {"SPD DEC", "aerobask/otto/spd_dn"}},
        {10, {"SPD INC", "aerobask/otto/spd_up"}},
        {11, {"SPD PUSH", kSpeedFms}},
        {12, {"SPD PULL", kSpeedMan}},

        // Heading encoder
        {13, {"HDG DEC", "sim/autopilot/heading_down"}},
        {14, {"HDG INC", "sim/autopilot/heading_up"}},
        {15, {"HDG PUSH", "sim/autopilot/heading_sync"}},
        {16, {"HDG PULL", "sim/autopilot/heading"}},

        // Altitude encoder & 100/1000 outer ring
        {17, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {18, {"ALT INC", "sim/autopilot/altitude_up"}},
        {19, {"ALT PUSH", "sim/autopilot/vnav"}},
        {20, {"ALT PULL", "sim/autopilot/level_change"}},
        {25, {"ALT 100", kAltInc100}},
        {26, {"ALT 1000", kAltInc1000}},

        // Vertical speed encoder
        {21, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {22, {"VS INC", "sim/autopilot/vertical_speed_up"}},
        {23, {"VS PUSH", "sim/autopilot/altitude_hold"}},
        {24, {"VS PULL", "sim/autopilot/vertical_speed"}},

        // EFIS Left (Pilot)
        {32, {"L_FD", "aerobask/otto/fd_td_pilot"}},
        {33, {"L_LS", kSidePilot}},
        {39, {"L_STD PUSH", "aerobask/baro/std_pilot"}},
        {40, {"L_STD PULL", "aerobask/baro/std_pilot"}},
        {41, {"L_PRESS DEC", "sim/instruments/barometer_down"}},
        {42, {"L_PRESS INC", "sim/instruments/barometer_up"}},
        {43, {"L_inHg", kBaroUnitLeftInHg}},
        {44, {"L_hPa", kBaroUnitLeftHpa}},

        // EFIS Right (Copilot)
        {64, {"R_FD", "aerobask/otto/fd_td_copilot"}},
        {65, {"R_LS", kSideCopilot}},
        {71, {"R_STD PUSH", "aerobask/baro/std_copilot"}},
        {72, {"R_STD PULL", "aerobask/baro/std_copilot"}},
        {73, {"R_PRESS DEC", "sim/instruments/barometer_down"}},
        {74, {"R_PRESS INC", "sim/instruments/barometer_up"}},
        {75, {"R_inHg", kBaroUnitRightInHg}},
        {76, {"R_hPa", kBaroUnitRightHpa}},
    };
    return buttons;
}

void AerobaskFalcon8XFCUEfisProfile::updateDisplayData(FCUDisplayData &data) {
    auto datarefManager = Dataref::getInstance();

    bool hasPower = datarefManager->getCached<bool>("sim/cockpit2/autopilot/autopilot_has_power");
    data.displayEnabled = hasPower;
    data.displayTest = false;
    data.displayEnabledWindowsFlag =
        FCUDisplayData::Window::SpeedMachHeader |
        FCUDisplayData::Window::SpeedMachValue |
        FCUDisplayData::Window::HeadingTrackHeader |
        FCUDisplayData::Window::HeadingTrackValue |
        FCUDisplayData::Window::AltitudeHeader |
        FCUDisplayData::Window::AltitudeValue;

    // Speed
    bool isFmsSpeed = datarefManager->getCached<float>(kSpeedSelector) > 0.5f;
    if (isFmsSpeed) {
        data.spdManaged = true;
        data.spdMach = false;
        data.speed = "---";
    } else {
        data.spdManaged = false;
        data.spdMach = datarefManager->getCached<bool>("sim/cockpit2/autopilot/airspeed_is_mach");
        float speed = datarefManager->getCached<float>("sim/cockpit2/autopilot/airspeed_dial_kts_mach");
        int speedVal = data.spdMach
                           ? std::max(0, static_cast<int>(std::lround(speed * 100.0f)))
                           : std::max(0, static_cast<int>(std::lround(speed)));
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(3) << speedVal;
        data.speed = ss.str();
    }

    // Heading / Track
    data.headingTrk = datarefManager->getCached<float>(kHdgTrkSelector) > 0.5f;
    data.headingHdg = !data.headingTrk;
    data.headingLat = false;
    data.hdgManaged = datarefManager->getCached<float>("aerobask/otto/lit_lnav_arm") > 0.5f;
    syncHeadingPreselect();
    if (headingPreselectKnown) {
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(3) << headingPreselectDeg;
        data.heading = ss.str();
    } else {
        data.heading = "---";
    }

    // Altitude
    syncAltitudePreselect();
    data.altIndication = true;
    data.altManaged = datarefManager->getCached<float>("aerobask/otto/lit_vnav_arm") > 0.5f;
    data.lvlChange = false;
    data.lvlChangeLeft = false;
    data.lvlChangeRight = false;
    if (altitudePreselectKnown) {
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(5) << std::clamp(altitudePreselectFt, 0, 99999);
        data.altitude = ss.str();
    } else {
        data.altitude = "-----";
    }

    // Vertical Speed (the FGP has no V/S window)
    data.verticalSpeed = "";
    data.vsMode = false;
    data.fpaMode = false;
    data.vsIndication = false;
    data.fpaIndication = false;
    data.vsHorizontalLine = false;
    data.vsVerticalLine = false;
    data.fpaComma = false;

    // EFIS Left & Right baro displays
    for (int i = 0; i < 2; i++) {
        bool isCaptain = i == 0;
        bool isBaroHpa = isCaptain ? isBaroHpaLeft : isBaroHpaRight;
        bool isStd = datarefManager->getCached<bool>(isCaptain ? "sim/cockpit2/gauges/actuators/barometer_setting_is_std_pilot" : "sim/cockpit2/gauges/actuators/barometer_setting_is_std_copilot");
        float baroValue = datarefManager->getCached<float>(isCaptain ? "sim/cockpit2/gauges/actuators/barometer_setting_in_hg_pilot" : "sim/cockpit2/gauges/actuators/barometer_setting_in_hg_copilot");

        EfisDisplayValue value = {
            .displayEnabled = hasPower,
            .displayTest = false,
            .baro = "",
            .unitIsInHg = false,
            .isStd = isStd,
            .showQfe = false,
        };

        if (!isStd && baroValue > 0.0f) {
            value.setBaro(baroValue, !isBaroHpa);
        }

        if (isCaptain) {
            data.efisLeft = value;
        } else {
            data.efisRight = value;
        }
    }
}

void AerobaskFalcon8XFCUEfisProfile::buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    auto datarefManager = Dataref::getInstance();

    if (button->dataref == kSidePilot || button->dataref == kSideCopilot) {
        int wantSource = button->dataref == kSidePilot ? 0 : 1;
        if (datarefManager->get<int>(kApSource) != wantSource) {
            datarefManager->executeCommand("sim/autopilot/source_01");
        }
        return;
    }

    if (button->dataref == kHdgTrkSelector) {
        bool isTrk = datarefManager->get<float>(kHdgTrkSelector) > 0.5f;
        datarefManager->executeCommand(isTrk ? "aerobask/otto/hdg_trk_hdg" : "aerobask/otto/hdg_trk_trk");
        return;
    }

    if (button->dataref == kSpeedFms || button->dataref == kSpeedMan) {
        bool isFms = datarefManager->get<float>(kSpeedSelector) > 0.5f;
        if (button->dataref == kSpeedFms && !isFms) {
            datarefManager->executeCommand("aerobask/otto/at_man_fms_fms");
        } else if (button->dataref == kSpeedMan && isFms) {
            datarefManager->executeCommand("aerobask/otto/at_man_fms_man");
        }
        return;
    }

    if (button->dataref == kAltInc100 || button->dataref == kAltInc1000) {
        bool isThousands = datarefManager->get<float>(kAltIncSelector) > 0.5f;
        if (button->dataref == kAltInc100 && isThousands) {
            datarefManager->executeCommand("aerobask/otto/hun_tho_hun");
        } else if (button->dataref == kAltInc1000 && !isThousands) {
            datarefManager->executeCommand("aerobask/otto/hun_tho_tho");
        }
        return;
    }

    if (button->dataref == kBaroUnitLeftInHg || button->dataref == kBaroUnitLeftHpa) {
        isBaroHpaLeft = (button->dataref == kBaroUnitLeftHpa);
        product->updateDisplays();
        return;
    }

    if (button->dataref == kBaroUnitRightInHg || button->dataref == kBaroUnitRightHpa) {
        isBaroHpaRight = (button->dataref == kBaroUnitRightHpa);
        product->updateDisplays();
        return;
    }

    datarefManager->executeCommand(button->dataref.c_str());
}
