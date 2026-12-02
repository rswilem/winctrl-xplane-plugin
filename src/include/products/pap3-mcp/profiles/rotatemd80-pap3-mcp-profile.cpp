#include "rotatemd80-pap3-mcp-profile.h"

#include "dataref.h"
#include "product-pap3-mcp.h"

#include <algorithm>
#include <cmath>
#include <XPLMUtilities.h>

namespace {
    constexpr const char *kBattery = "Rotate/md80/electrical/battery_on";
    constexpr const char *kSpeed = "Rotate/md80/autopilot/at_target_speed";
    constexpr const char *kMach = "Rotate/md80/autopilot/at_target_mach";
    constexpr const char *kIsMach = "Rotate/md80/autopilot/spd_is_mach";
    constexpr const char *kHeading = "Rotate/md80/autopilot/hdg_sel_deg_pilot";
    constexpr const char *kAltitude = "Rotate/md80/autopilot/alt_sel_ft";
    constexpr const char *kVerticalSpeed = "sim/cockpit/autopilot/vertical_velocity";
    constexpr const char *kCrsCapt = "sim/cockpit2/radios/actuators/nav1_obs_deg_mag_pilot";
    constexpr const char *kCrsFo = "sim/cockpit2/radios/actuators/nav2_obs_deg_mag_pilot";
    constexpr const char *kAutothrottle = "Rotate/md80/autopilot/at_switch";
    constexpr const char *kFlightDirector = "Rotate/md80/autopilot/fd_toggle";
    constexpr const char *kServosOn = "sim/cockpit2/autopilot/servos_on";
    constexpr const char *kApToggle = "Rotate/md80/autopilot/ap_toggle";

    int wrapDegrees(float value) {
        return (static_cast<int>(std::lround(value)) % 360 + 360) % 360;
    }
} // namespace

RotateMD80PAP3MCPProfile::RotateMD80PAP3MCPProfile(ProductPAP3MCP *product) :
    PAP3MCPAircraftProfile(product) {
    product->setAllLedsEnabled(false);

    Dataref::getInstance()->monitorExistingDataref<bool>(kBattery, [product](bool batteryOn) {
        uint8_t target = batteryOn ? 255 : 0;
        product->setLedBrightness(PAP3MCPLed::BACKLIGHT, target);
        product->setLedBrightness(PAP3MCPLed::LCD_BACKLIGHT, target);
        product->setLedBrightness(PAP3MCPLed::OVERALL_LED_BRIGHTNESS, target);
        product->forceStateSync();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<int>(kAutothrottle, [product](int engaged) {
        product->setATSolenoid(engaged > 0);
    },
        this);
}

bool RotateMD80PAP3MCPProfile::IsEligible() {
    return Dataref::getInstance()->exists("Rotate/md80/autopilot/alt_sel_ft");
}

const std::vector<std::string> &RotateMD80PAP3MCPProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {
        kBattery,
        kSpeed,
        kMach,
        kIsMach,
        kHeading,
        kAltitude,
        kVerticalSpeed,
        kCrsCapt,
        kCrsFo,
    };
    return datarefs;
}

const std::unordered_map<uint16_t, PAP3MCPButtonDef> &RotateMD80PAP3MCPProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, PAP3MCPButtonDef> buttons = {
        {1, {"SPEED", "Rotate/md80/autopilot/spd_sel", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {2, {"VNAV", "Rotate/md80/autopilot/vnav_sel", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {3, {"LVL CHG", "Rotate/md80/autopilot/ias_mach_sel", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {4, {"HDG SEL", "Rotate/md80/autopilot/hdg_sel_mode", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {5, {"LNAV", "Rotate/md80/autopilot/nav_mode", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {6, {"VOR LOC", "Rotate/md80/autopilot/vorloc_mode", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {7, {"APP", "Rotate/md80/autopilot/ils_mode", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {8, {"ALT HLD", "Rotate/md80/autopilot/alt_hold_arm", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {9, {"V/S", "Rotate/md80/autopilot/v_speed_sel", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {10, {"CMD A", kApToggle, PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {12, {"CMD B", kApToggle, PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},
        {14, {"C/O", "Rotate/md80/autopilot/spd_mach_toggle", PAP3MCPDatarefType::EXECUTE_CMD_PHASED}},

        {17, {"CRS CAPT DEC", "Rotate/md80/autopilot/nav1_crs_less"}},
        {18, {"CRS CAPT INC", "Rotate/md80/autopilot/nav1_crs_more"}},
        {19, {"SPD DEC", "Rotate/md80/autopilot/speed_sel_less"}},
        {20, {"SPD INC", "Rotate/md80/autopilot/speed_sel_more"}},
        {21, {"HDG DEC", "Rotate/md80/autopilot/hdg_sel_less"}},
        {22, {"HDG INC", "Rotate/md80/autopilot/hdg_sel_more"}},
        {23, {"ALT DEC", "Rotate/md80/autopilot/alt_sel_less"}},
        {24, {"ALT INC", "Rotate/md80/autopilot/alt_sel_more"}},
        {25, {"CRS FO DEC", "Rotate/md80/autopilot/nav2_crs_less"}},
        {26, {"CRS FO INC", "Rotate/md80/autopilot/nav2_crs_more"}},
        {38, {"VS DEC", "Rotate/md80/autopilot/pcw_less"}},
        {39, {"VS INC", "Rotate/md80/autopilot/pcw_more"}},
    };
    return buttons;
}

const std::vector<PAP3MCPEncoderDef> &RotateMD80PAP3MCPProfile::encoderDefs() const {
    static const std::vector<PAP3MCPEncoderDef> encoders = {
        {0, "CRS CAPT", "Rotate/md80/autopilot/nav1_crs_more", "Rotate/md80/autopilot/nav1_crs_less"},
        {1, "SPD", "Rotate/md80/autopilot/speed_sel_more", "Rotate/md80/autopilot/speed_sel_less"},
        {2, "HDG", "Rotate/md80/autopilot/hdg_sel_more", "Rotate/md80/autopilot/hdg_sel_less"},
        {3, "ALT", "Rotate/md80/autopilot/alt_sel_more", "Rotate/md80/autopilot/alt_sel_less"},
        {4, "V/S", "Rotate/md80/autopilot/pcw_more", "Rotate/md80/autopilot/pcw_less"},
        {5, "CRS FO", "Rotate/md80/autopilot/nav2_crs_more", "Rotate/md80/autopilot/nav2_crs_less"},
    };
    return encoders;
}

void RotateMD80PAP3MCPProfile::updateDisplayData(PAP3MCPDisplayData &data) {
    auto dr = Dataref::getInstance();

    data.displayEnabled = dr->getCached<bool>(kBattery);
    data.displayTest = false;
    data.showLabels = false;
    data.showLabelsWhenInactive = false;
    data.showDashesWhenInactive = false;
    data.showCourse = true;
    data.speedVisible = true;
    data.headingVisible = true;
    data.altitudeVisible = true;
    data.verticalSpeedVisible = true;
    data.headingTrk = false;
    data.vsFpa = false;
    data.digitA = false;
    data.digitB = false;
    data.machDigits = 2;

    data.spdMach = dr->getCached<bool>(kIsMach);
    if (data.spdMach) {
        data.speed = std::round(dr->getCached<float>(kMach) * 100.0f) / 100.0f;
    } else {
        data.speed = std::max(0.0f, std::round(dr->getCached<float>(kSpeed)));
    }

    data.heading = wrapDegrees(dr->getCached<float>(kHeading));
    data.altitude = static_cast<int>(std::lround(dr->getCached<float>(kAltitude)));
    data.verticalSpeed = std::round(dr->getCached<float>(kVerticalSpeed) / 100.0f) * 100.0f;
    data.crsCapt = wrapDegrees(dr->getCached<float>(kCrsCapt));
    data.crsFo = wrapDegrees(dr->getCached<float>(kCrsFo));
}

void RotateMD80PAP3MCPProfile::buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    if (button->datarefType == PAP3MCPDatarefType::EXECUTE_CMD_PHASED) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str(), phase);
    } else if (phase == xplm_CommandBegin) {
        Dataref::getInstance()->executeCommand(button->dataref.c_str());
    }
}

void RotateMD80PAP3MCPProfile::encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) {
    if (!encoder || delta == 0) {
        return;
    }

    const char *cmd = (delta > 0) ? encoder->incCmd.c_str() : encoder->decCmd.c_str();
    int steps = std::abs(static_cast<int>(delta));

    for (int i = 0; i < steps; i++) {
        Dataref::getInstance()->executeCommand(cmd);
    }
}

void RotateMD80PAP3MCPProfile::handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) {
    auto dr = Dataref::getInstance();

    if (byteOffset == 0x04 && (bitMask == 0x08 || bitMask == 0x20)) {
        setSwitch(kFlightDirector, state);
        return;
    }

    if (byteOffset == 0x04 && bitMask == 0x80 && state) {
        if (dr->get<bool>(kServosOn)) {
            dr->executeCommand(kApToggle);
        }
        return;
    }

    if (byteOffset == 0x06 && (bitMask == 0x01 || bitMask == 0x02) && state) {
        bool armed = bitMask == 0x01;
        product->setATSolenoid(armed);
        setSwitch(kAutothrottle, armed);
    }
}

void RotateMD80PAP3MCPProfile::setSwitch(const char *ref, bool on) {
    auto dr = Dataref::getInstance();
    if (!dr->exists(ref)) {
        dr->executeCommand(ref);
        return;
    }

    if (dr->get<bool>(ref) != on) {
        dr->set<int>(ref, on ? 1 : 0);
    }
}
