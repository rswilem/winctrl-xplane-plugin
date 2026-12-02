#include "dwsim-atr72-pap3-mcp-profile.h"

#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cmath>
#include <XPLMUtilities.h>

namespace {
    constexpr const char *kAfcs = "DWSim/ATR_Series/commands/front/afcs/";
    constexpr const char *kBacklight = "DWSim/ATR_Series/lit/cockpit/mipPed/brightness";
    constexpr const char *kApEngaged = "DWSim/ATR_Series/afcs/ap_engaged";
    constexpr const char *kSpeed = "DWSim/ATR_Series/afcs/spd_target_kt";
    constexpr const char *kHeading = "DWSim/ATR_Series/afcs/hdg_sel_deg";
    constexpr const char *kAltitude = "DWSim/ATR_Series/afcs/alt_sel_ft";
    constexpr const char *kVerticalSpeed = "DWSim/ATR_Series/afcs/vs_target_fpm";
    constexpr const char *kCrsCapt = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_pilot";
    constexpr const char *kCrsFo = "sim/cockpit2/radios/actuators/hsi_obs_deg_mag_copilot";

    std::string afcs(const char *suffix) {
        return std::string(kAfcs) + suffix;
    }

    int wrapDegrees(float value) {
        return (static_cast<int>(std::lround(value)) % 360 + 360) % 360;
    }
} // namespace

DWSimATR72PAP3MCPProfile::DWSimATR72PAP3MCPProfile(ProductPAP3MCP *product) :
    PAP3MCPAircraftProfile(product) {
    product->setAllLedsEnabled(false);
    product->setATSolenoid(false);

    Dataref::getInstance()->monitorExistingDataref<float>(kBacklight, [product](float brightness) {
        float level = std::isfinite(brightness) ? std::clamp(brightness, 0.0f, 1.0f) : 0.0f;
        uint8_t target = static_cast<uint8_t>(std::lround(level * 255.0f));
        product->setLedBrightness(PAP3MCPLed::BACKLIGHT, target);
        product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, target);
        product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, target);
        product->forceStateSync();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<int>(kApEngaged, [product](int engaged) {
        product->setLedBrightness(PAP3MCPLed::CMD_A, engaged ? 1 : 0);
        product->setLedBrightness(PAP3MCPLed::CMD_B, engaged ? 1 : 0);
    },
        this);
}

bool DWSimATR72PAP3MCPProfile::IsEligible() {
    return Dataref::getInstance()->exists("DWSim/ATR_Series/afcs/alt_sel_ft");
}

const std::vector<std::string> &DWSimATR72PAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {
        kSpeed,
        kHeading,
        kAltitude,
        kVerticalSpeed,
        kCrsCapt,
        kCrsFo,
    };
    return datarefs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &DWSimATR72PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {0, {"N1", afcs("ydPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {1, {"SPEED", afcs("spdHldPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {2, {"VNAV", afcs("vnavPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {3, {"LVL CHG", afcs("iasPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {4, {"HDG SEL", afcs("hdgPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {5, {"LNAV", afcs("navPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {6, {"VOR LOC", afcs("navPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {7, {"APP", afcs("appPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {8, {"ALT HLD", afcs("altPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {9, {"V/S", afcs("vsPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {10, {"CMD A", afcs("apPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {11, {"CWS A", afcs("tcsPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {12, {"CMD B", afcs("apPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {13, {"CWS B", afcs("tcsPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {14, {"C/O", afcs("cplPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {15, {"SPD INTV", afcs("bcPushButton"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {16, {"ALT INTV", afcs("altSel/push"), PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},

        {17, {"CRS CAPT DEC", afcs("courseKnobLeft/rotateLeft")}},
        {18, {"CRS CAPT INC", afcs("courseKnobLeft/rotateRight")}},
        {19, {"SPD DEC", "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateLeft"}},
        {20, {"SPD INC", "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateRight"}},
        {21, {"HDG DEC", afcs("headingKnob/rotateLeft")}},
        {22, {"HDG INC", afcs("headingKnob/rotateRight")}},
        {23, {"ALT DEC", afcs("altSel/rotateLeft")}},
        {24, {"ALT INC", afcs("altSel/rotateRight")}},
        {25, {"CRS FO DEC", afcs("courseKnobRight/rotateLeft")}},
        {26, {"CRS FO INC", afcs("courseKnobRight/rotateRight")}},
        {38, {"VS DEC", afcs("vsSpeed/rotateDn")}},
        {39, {"VS INC", afcs("vsSpeed/rotateUp")}},
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &DWSimATR72PAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CRS CAPT", afcs("courseKnobLeft/rotateRight"), afcs("courseKnobLeft/rotateLeft")},
        {1, "SPD", "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateRight", "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateLeft"},
        {2, "HDG", afcs("headingKnob/rotateRight"), afcs("headingKnob/rotateLeft")},
        {3, "ALT", afcs("altSel/rotateRight"), afcs("altSel/rotateLeft")},
        {4, "V/S", afcs("vsSpeed/rotateUp"), afcs("vsSpeed/rotateDn")},
        {5, "CRS FO", afcs("courseKnobRight/rotateRight"), afcs("courseKnobRight/rotateLeft")},
    };
    return encoders;
}

void DWSimATR72PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto dr = Dataref::getInstance();

    data.displayEnabled = true;
    data.displayTest = false;
    data.showLabels = false;
    data.showLabelsWhenInactive = false;
    data.showDashesWhenInactive = false;
    data.showCourse = true;
    data.speedVisible = true;
    data.headingVisible = true;
    data.altitudeVisible = true;
    data.verticalSpeedVisible = true;
    data.spdMach = false;
    data.headingTrk = false;
    data.vsFpa = false;
    data.digitA = false;
    data.digitB = false;

    data.speed = std::max(0.0f, std::round(dr->getCached<float>(kSpeed)));
    data.heading = wrapDegrees(dr->getCached<float>(kHeading));
    data.altitude = static_cast<int>(std::lround(dr->getCached<float>(kAltitude)));
    data.verticalSpeed = std::round(dr->getCached<float>(kVerticalSpeed) / 100.0f) * 100.0f;
    data.crsCapt = wrapDegrees(dr->getCached<float>(kCrsCapt));
    data.crsFo = wrapDegrees(dr->getCached<float>(kCrsFo));
}

void DWSimATR72PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PAP3MCPDatarefType::EXECUTE_CMD_PHASED) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
    } else if (phase == xplm_CommandBegin) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str());
    }
}

void DWSimATR72PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || delta == 0) {
        return;
    }

    const char *cmd = (delta > 0) ? encoder->incCmd.c_str() : encoder->decCmd.c_str();
    int steps = std::abs(static_cast<int>(delta));

    for (int i = 0; i < steps; i++) {
        Dataref::getInstance()->executeCommand(cmd);
    }
}

void DWSimATR72PAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    auto dr = Dataref::getInstance();

    if (byteOffset == 0x04 && bitMask == 0x08) {
        if (state != hwFDCaptOn) {
            hwFDCaptOn = state;
            dr->executeCommand(afcs("left/fdPush").c_str());
        }
        return;
    }

    if (byteOffset == 0x04 && bitMask == 0x20) {
        if (state != hwFDFoOn) {
            hwFDFoOn = state;
            dr->executeCommand(afcs("right/fdPush").c_str());
        }
        return;
    }

    if (byteOffset == 0x04 && bitMask == 0x80 && state) {
        dr->executeCommand(afcs("quickDisconnect").c_str());
    }
}
