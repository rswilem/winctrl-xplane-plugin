#include "aerobask-falcon8x-pap3-mcp-profile.h"

#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cmath>
#include <XPLMUtilities.h>

// Aerobask Falcon 8X. The EASy FGP runs on X-Plane's generic autopilot: most FGP keys fire
// sim/autopilot/* directly, and the key lights are aerobask/otto/lit_*. The FGP has SPD, HDG and
// ALT windows but no course or vertical speed windows, so CRS and V/S stay blank. SPD is only
// shown with MAN speed selected, the FGP has no value to show while the FMS manages speed.
// SPEED FMS/MAN, HDG/TRK and ALT 100/1000 are two-position selectors on the FGP; the hardware keys
// flip them by reading the selector position.

static constexpr const char *kSpeedSelector = "aerobask/otto/knob_at_man_fms";      // 1 = FMS, 0 = MAN
static constexpr const char *kHdgTrkSelector = "aerobask/otto/knob_hdg_trk";        // 1 = TRK, 0 = HDG
static constexpr const char *kAltIncSelector = "aerobask/otto/knob_alt_increment";  // 1 = 1000 ft, 0 = 100 ft
static constexpr const char *kApSource = "sim/cockpit2/autopilot/autopilot_source"; // 0 = pilot, 1 = copilot

// Pseudo datarefs for the coupling side keys, resolved in buttonPressed.
static constexpr const char *kSidePilot = "side/pilot";
static constexpr const char *kSideCopilot = "side/copilot";

struct SelectorCommands {
        const char *whenHigh; // fired when the selector is in its 1 position
        const char *whenLow;  // fired when the selector is in its 0 position
};

static const std::unordered_map<std::string, SelectorCommands> kSelectors = {
    {kSpeedSelector, {"aerobask/otto/at_man_fms_man", "aerobask/otto/at_man_fms_fms"}},
    {kHdgTrkSelector, {"aerobask/otto/hdg_trk_hdg", "aerobask/otto/hdg_trk_trk"}},
    {kAltIncSelector, {"aerobask/otto/hun_tho_hun", "aerobask/otto/hun_tho_tho"}},
};

static void monitorLight(ProductPAP3MCP *product, void *owner, const char *dataref, PAP3MCPLed led) {
    Dataref::getInstance()->monitorExistingDataref<float>(dataref, [product, led](float value) {
        product->setLedBrightness(led, value > 0.5f ? 1 : 0);
    },
        owner);
}

AerobaskFalcon8XPAP3MCPProfile::AerobaskFalcon8XPAP3MCPProfile(ProductPAP3MCP *product) :
    PAP3MCPAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autopilot_has_power", [product](bool hasPower) {
        product->setLedBrightness(PAP3MCPLed::BACKLIGHT, hasPower ? 255 : 0);
        product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, hasPower ? 180 : 0);
        product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, hasPower ? 180 : 0);
        product->forceStateSync();
    },
        this);

    monitorLight(product, this, kSpeedSelector, PAP3MCPLed::SPEED);
    monitorLight(product, this, "aerobask/otto/lit_vnav_arm", PAP3MCPLed::VNAV);
    monitorLight(product, this, "aerobask/otto/lit_clb", PAP3MCPLed::LVL_CHG);
    monitorLight(product, this, "aerobask/otto/lit_hdg_trk", PAP3MCPLed::HDG_SEL);
    monitorLight(product, this, "aerobask/otto/lit_app_arm", PAP3MCPLed::APP);
    monitorLight(product, this, "aerobask/otto/lit_alt", PAP3MCPLed::ALT_HLD);
    monitorLight(product, this, "aerobask/otto/lit_vs", PAP3MCPLed::VS);
    monitorLight(product, this, "aerobask/otto/lit_side_pilot", PAP3MCPLed::CWS_A);
    monitorLight(product, this, kHdgTrkSelector, PAP3MCPLed::CMD_B);
    monitorLight(product, this, "aerobask/otto/lit_side_copilot", PAP3MCPLed::CWS_B);

    monitorLight(product, this, "aerobask/otto/lit_lnav_arm", PAP3MCPLed::LNAV);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/servos_on", [product](bool isAutopilotEngaged) {
        product->setLedBrightness(PAP3MCPLed::CMD_A, isAutopilotEngaged ? 1 : 0);
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>("sim/cockpit2/autopilot/autothrottle_on", [product](bool autothrottleOn) {
        product->setLedBrightness(PAP3MCPLed::AT_ARM, autothrottleOn ? 1 : 0);
        product->setATSolenoid(autothrottleOn);
    },
        this);

    // No N1 key and no go-around lights on the FGP, and VOR LOC is HDG sync.
    product->setLedBrightness(PAP3MCPLed::N1, 0);
    product->setLedBrightness(PAP3MCPLed::VORLOC, 0);
    product->setLedBrightness(PAP3MCPLed::MA_CAPT, 0);
    product->setLedBrightness(PAP3MCPLed::MA_FO, 0);

    bindHeadingStep("sim/autopilot/heading_up", 1);
    bindHeadingStep("sim/autopilot/heading_down", -1);
    bindHeadingSync();
    bindAltitudeStep("sim/autopilot/altitude_up", 1);
    bindAltitudeStep("sim/autopilot/altitude_down", -1);

    Dataref::getInstance()->executeChangedCallbacksForDataref("sim/cockpit2/autopilot/autopilot_has_power");
}

bool AerobaskFalcon8XPAP3MCPProfile::isHeadingModeEngaged() {
    return Dataref::getInstance()->getCached<float>("aerobask/otto/lit_hdg_trk") > 0.5f;
}

static int wrapHeading(int degrees) {
    return ((degrees % 360) + 360) % 360;
}

// The FGP keeps its HDG/TRK preselect internally and only copies it to the sim dial while
// HDG/TRK is engaged, so count the knob clicks ourselves in other modes. Until HDG/TRK has
// been engaged once the starting value is unknown, so the clicks have nothing to step from.
void AerobaskFalcon8XPAP3MCPProfile::bindHeadingStep(const char *command, int direction) {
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
void AerobaskFalcon8XPAP3MCPProfile::bindHeadingSync() {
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

void AerobaskFalcon8XPAP3MCPProfile::syncHeadingPreselect() {
    if (!isHeadingModeEngaged()) {
        return;
    }

    float dialDeg = Dataref::getInstance()->getCached<float>("sim/cockpit2/autopilot/heading_dial_deg_mag_pilot");
    headingPreselectDeg = wrapHeading(static_cast<int>(std::lround(dialDeg)));
    headingPreselectKnown = true;
}

bool AerobaskFalcon8XPAP3MCPProfile::isAltitudeHoldEngaged() {
    return Dataref::getInstance()->getCached<int>("sim/cockpit2/autopilot/altitude_hold_status") != 0;
}

// The FGP keeps its ALT preselect internally and only copies it to the sim dial in some
// vertical modes (CLB does, no mode and ALT HLD do not), so count the knob clicks ourselves.
// An unset preselect steps from 0, like the FGP's own.
void AerobaskFalcon8XPAP3MCPProfile::bindAltitudeStep(const char *command, int direction) {
    Dataref::getInstance()->bindExistingCommand(command, [this, direction](XPLMCommandPhase phase) {
        if (phase != xplm_CommandBegin) {
            return;
        }

        bool thousands = Dataref::getInstance()->getCached<float>(kAltIncSelector) > 0.5f;
        altitudePreselectFt = std::max(0, altitudePreselectFt + direction * (thousands ? 1000 : 100));
        altitudePreselectKnown = true;
        product->updateDisplays();
    },
        this);
}

// A change of the sim dial outside ALT HLD is the FGP copying its preselect over, so take it.
// ALT HLD writes unrelated values into the dial, and the dial at load is a stale default.
void AerobaskFalcon8XPAP3MCPProfile::syncAltitudePreselect() {
    int dialFt = static_cast<int>(std::lround(Dataref::getInstance()->getCached<float>("sim/cockpit2/autopilot/altitude_dial_ft")));
    bool dialChanged = lastAltitudeDialFt.has_value() && *lastAltitudeDialFt != dialFt;
    lastAltitudeDialFt = dialFt;

    if (dialChanged && !isAltitudeHoldEngaged()) {
        altitudePreselectFt = dialFt;
        altitudePreselectKnown = true;
    }
}

bool AerobaskFalcon8XPAP3MCPProfile::IsEligible() {
    return Dataref::getInstance()->exists("aerobask/otto/knob_at_man_fms");
}

const std::vector<std::string> &AerobaskFalcon8XPAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {
        "sim/cockpit2/autopilot/autopilot_has_power",
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit2/autopilot/airspeed_is_mach",
        kSpeedSelector,
        "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot",
        "aerobask/otto/lit_hdg_trk",
        "sim/cockpit2/autopilot/altitude_dial_ft",
        "sim/cockpit2/autopilot/altitude_hold_status",
    };
    return datarefs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &AerobaskFalcon8XPAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        // Row 1 (byte 0x01)
        // 0: N1 unmapped, FD/TD is on the FD CAPT/FO switches.
        {1, {"SPEED", kSpeedSelector}},
        {2, {"VNAV", "sim/autopilot/vnav"}},
        {3, {"LVL CHG", "sim/autopilot/level_change"}},
        {4, {"HDG SEL", "sim/autopilot/heading"}},
        {5, {"LNAV", "aerobask/otto/ap_nav"}},
        {6, {"VOR LOC", "sim/autopilot/heading_sync"}},
        {7, {"APP", "aerobask/otto/ap_app"}},

        // Row 2 (byte 0x02). CWS A/B pick the coupling side, like the FGP side arrows.
        {8, {"ALT HLD", "sim/autopilot/altitude_hold"}},
        {9, {"V/S", "sim/autopilot/vertical_speed"}},
        {10, {"CMD A", "sim/autopilot/servos_toggle"}},
        {11, {"CWS A", kSidePilot}},
        {12, {"CMD B", kHdgTrkSelector}},
        {13, {"CWS B", kSideCopilot}},
        {14, {"C/O", "sim/autopilot/knots_mach_toggle"}},
        {15, {"SPD INTV", kSpeedSelector}},

        // Row 3 (byte 0x03)
        {16, {"ALT INTV", kAltIncSelector}},

        // Encoder rotations (exposed as button pairs by the hardware).
        // CRS CAPT/FO (17/18, 25/26) unmapped: the FGP has no course knobs.
        {19, {"SPD DEC", "aerobask/otto/spd_dn"}},
        {20, {"SPD INC", "aerobask/otto/spd_up"}},
        {21, {"HDG DEC", "sim/autopilot/heading_down"}},
        {22, {"HDG INC", "sim/autopilot/heading_up"}},
        {23, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {24, {"ALT INC", "sim/autopilot/altitude_up"}},
        {38, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {39, {"VS INC", "sim/autopilot/vertical_speed_up"}},

        // 27/29: FD CAPT/FO   - handled by handleSwitchChanged (byte 0x04, bits 0x08 / 0x20)
        // 31/32: AP DISC bar  - handled by handleSwitchChanged (byte 0x04 bit 0x80)
        // 33-37: Bank angle   - unmapped, the FGP has no bank limit selector
        // 40/41: A/T ARM      - handled by handleSwitchChanged (byte 0x06, bits 0x01 / 0x02)
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &AerobaskFalcon8XPAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {1, "SPD", "aerobask/otto/spd_up", "aerobask/otto/spd_dn"},
        {2, "HDG", "sim/autopilot/heading_up", "sim/autopilot/heading_down"},
        {3, "ALT", "sim/autopilot/altitude_up", "sim/autopilot/altitude_down"},
        {4, "V/S", "sim/autopilot/vertical_speed_up", "sim/autopilot/vertical_speed_down"},
    };
    return encoders;
}

void AerobaskFalcon8XPAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto datarefManager = Dataref::getInstance();

    data.displayEnabled = datarefManager->getCached<bool>("sim/cockpit2/autopilot/autopilot_has_power");
    data.displayTest = false;

    data.showCourse = false;
    data.verticalSpeedVisible = false;
    data.speedVisible = datarefManager->getCached<float>(kSpeedSelector) <= 0.5f;
    syncHeadingPreselect();
    data.headingVisible = headingPreselectKnown;
    syncAltitudePreselect();
    data.altitudeVisible = altitudePreselectKnown;
    data.showDashesWhenInactive = true;
    data.showLabels = false;
    data.showLabelsWhenInactive = false;

    data.speed = datarefManager->getCached<float>("sim/cockpit2/autopilot/airspeed_dial_kts_mach");
    data.spdMach = datarefManager->getCached<bool>("sim/cockpit2/autopilot/airspeed_is_mach");
    data.heading = headingPreselectDeg;
    data.altitude = altitudePreselectFt;

    data.verticalSpeed = 0.0f;
    data.crsCapt = 0;
    data.crsFo = 0;
    data.digitA = false;
    data.digitB = false;
}

void AerobaskFalcon8XPAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    auto datarefManager = Dataref::getInstance();

    // Coupling side keys only act when the other side is coupled, since source_01 is a toggle.
    if (button->dataref == kSidePilot || button->dataref == kSideCopilot) {
        int wantSource = button->dataref == kSidePilot ? 0 : 1;
        if (datarefManager->get<int>(kApSource) != wantSource) {
            datarefManager->executeCommand("sim/autopilot/source_01");
        }
        return;
    }

    // Two-position selectors: move to the other position. The knob datarefs animate between
    // 0 and 1, so read the side the knob is on rather than an exact value.
    auto selector = kSelectors.find(button->dataref);
    if (selector != kSelectors.end()) {
        bool isHigh = datarefManager->get<float>(button->dataref.c_str()) > 0.5f;
        datarefManager->executeCommand(isHigh ? selector->second.whenHigh : selector->second.whenLow);
        return;
    }

    datarefManager->executeCommand(button->dataref.c_str());
}

void AerobaskFalcon8XPAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || delta == 0) {
        return;
    }

    const char *cmd = (delta > 0) ? encoder->incCmd.c_str() : encoder->decCmd.c_str();
    int steps = std::abs(static_cast<int>(delta));

    for (int i = 0; i < steps; i++) {
        Dataref::getInstance()->executeCommand(cmd);
    }
}

void AerobaskFalcon8XPAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    auto datarefManager = Dataref::getInstance();

    // FD CAPT (bit 0x08) and FD FO (bit 0x20) drive the FD/TD keys. Those are toggles, so sync
    // to the switch position against the key light instead of pressing blindly.
    if (byteOffset == 0x04 && (bitMask == 0x08 || bitMask == 0x20)) {
        bool isCapt = bitMask == 0x08;
        bool fdOn = datarefManager->get<float>(isCapt ? "aerobask/otto/lit_fd_td_pilot" : "aerobask/otto/lit_fd_td_copilot") > 0.5f;
        if (fdOn != state) {
            datarefManager->executeCommand(isCapt ? "aerobask/otto/fd_td_pilot" : "aerobask/otto/fd_td_copilot");
        }
        return;
    }

    // A/T ARM: bit 0x01 = armed line, bit 0x02 = disarmed line. The FGP AT key is a toggle, so
    // sync to the switch position. Hold the magnetic switch right away, the sim only reports
    // autothrottle_on a frame later.
    if (byteOffset == 0x06 && (bitMask == 0x01 || bitMask == 0x02)) {
        if (!state) {
            return;
        }

        bool wantOn = bitMask == 0x01;
        product->setATSolenoid(wantOn);
        if (datarefManager->get<bool>("sim/cockpit2/autopilot/autothrottle_on") != wantOn) {
            datarefManager->executeCommand("sim/autopilot/autothrottle_toggle");
        }
        return;
    }

    // AP disconnect bar down drops the servos. Raising it only clears the bar: the autopilot
    // re-engages from the AP key, not from the bar.
    if (byteOffset == 0x04 && bitMask == 0x80 && state) {
        datarefManager->executeCommand("sim/autopilot/servos_off_any");
    }
}
