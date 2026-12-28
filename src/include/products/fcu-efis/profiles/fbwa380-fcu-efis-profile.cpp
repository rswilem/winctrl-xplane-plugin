#include "fbwa380-fcu-efis-profile.h"

#include "dataref.h"
#include "product-fcu-efis.h"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>

FBWA380FCUEfisProfile::FBWA380FCUEfisProfile(ProductFCUEfis *product) : FCUEfisAircraftProfile(product) {
    Dataref::getInstance()->monitorExistingDataref<float>(
        "fbw/cockpit/lt/LIGHTING_Knob_Pedestal",
        [product](float brightness) {
            bool hasPower = Dataref::getInstance()->get<bool>("sim/cockpit/electrical/avionics_on");
            uint8_t target = hasPower ? static_cast<uint8_t>(brightness * 255.0f) : 0;

            product->setLedBrightness(FCUEfisLed::BACKLIGHT, target);
            product->setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, target);
            product->setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, target);
            product->setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, target);

            uint8_t screenBrightness = hasPower ? 200 : 0;
            product->setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, screenBrightness);
            product->setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, screenBrightness);
            product->setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, screenBrightness);

            uint8_t ledBrightness = 255;
            product->setLedBrightness(FCUEfisLed::OVERALL_GREEN, hasPower ? ledBrightness : 0);
            product->setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, hasPower ? ledBrightness : 0);
            product->setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, hasPower ? ledBrightness : 0);

            product->forceStateSync();
        },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>(
        "sim/cockpit/electrical/avionics_on",
        [product](bool hasPower) {
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/cockpit/lt/LIGHTING_Knob_Pedestal");
        },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_AP_1_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::AP1_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_AP_2_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::AP2_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_ATHR_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::ATHR_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_LOC_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::LOC_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_APPR_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::APPR_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_AFS_DISPLAY_TRUE_MODE",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EXPED_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_FD_LIGHT_ON",
        [this, product](bool on) {
            int val = (on || isTestMode()) ? 1 : 0;
            product->setLedBrightness(FCUEfisLed::EFISL_FD_GREEN, val);
            product->setLedBrightness(FCUEfisLed::EFISR_FD_GREEN, val);
        },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_LS_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_CSTR_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_WPT_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_VORD_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_NDB_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISL_ARPT_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);

    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_LS_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_CSTR_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_WPT_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_VORD_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_NDB_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);
    Dataref::getInstance()->monitorExistingDataref<bool>(
        "fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON",
        [this, product](bool on) {
            product->setLedBrightness(FCUEfisLed::EFISR_ARPT_GREEN, on || isTestMode() ? 1 : 0);
        },
        this);

    Dataref::getInstance()->monitorExistingDataref<int>(
        "fbw/A380X_OVHD_INTLT_ANN",
        [this, product](int annMode) {
            Dataref::getInstance()->executeChangedCallbacksForDataref("sim/cockpit/electrical/avionics_on");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AP_1_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AP_2_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_ATHR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_LOC_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_APPR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_AFS_DISPLAY_TRUE_MODE");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_FD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON");
            Dataref::getInstance()->executeChangedCallbacksForDataref("fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON");
        },
        this);
}

bool FBWA380FCUEfisProfile::IsEligible() {
    std::string name = Dataref::getInstance()->get<std::string>("sim/aircraft/view/acf_ui_name");

    return name.starts_with("A380 for X-Plane 12");
}

const std::vector<std::string> &FBWA380FCUEfisProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = {

        "sim/cockpit/electrical/avionics_on",
        "fbw/A380X_OVHD_INTLT_ANN",
        "fbw/cockpit/lt/LIGHTING_Knob_Pedestal",

        "fbw/A32NX_FCU_SPD_MANAGED_DOT",
        "fbw/A32NX_FCU_SPD_MANAGED_DASHES",
        "fbw/A32NX_FCU_HDG_MANAGED_DOT",
        "fbw/A32NX_FCU_HDG_MANAGED_DASHES",
        "fbw/A32NX_FCU_ALT_MANAGED",
        "fbw/A32NX_FCU_VS_MANAGED",
        "fbw/A32NX_TRK_FPA_MODE_ACTIVE",

        "sim/cockpit/autopilot/airspeed",
        "sim/cockpit/autopilot/airspeed_is_mach",
        "fbw/A32NX_FCU_AFS_DISPLAY_SPD_MACH_VALUE",
        "fbw/A32NX_FCU_AFS_DISPLAY_HDG_TRK_VALUE",
        "sim/cockpit/autopilot/altitude",
        "fbw/A32NX_FCU_AFS_DISPLAY_ALT_VALUE",
        "fbw/A32NX_FCU_AFS_DISPLAY_VS_FPA_VALUE",

        "fbw/A32NX_FCU_AP_1_LIGHT_ON",
        "fbw/A32NX_FCU_AP_2_LIGHT_ON",
        "fbw/A32NX_FCU_ATHR_LIGHT_ON",
        "fbw/A32NX_FCU_LOC_LIGHT_ON",
        "fbw/A32NX_FCU_APPR_LIGHT_ON",
        "fbw/A32NX_FCU_EXPED_LIGHT_ON",
        "fbw/A32NX_FCU_ALT_INCREMENT_1000",

        "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_MODE",
        "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_MODE",
        "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_VALUE",
        "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_VALUE",
        "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG",
        "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG",

        "fbw/cockpit/KNOB_EFIS_CS_ROSE",
        "fbw/cockpit/KNOB_EFIS_FO_ROSE",
        "fbw/A380X_EFIS_L_ND_RANGE",
        "fbw/A380X_EFIS_R_ND_RANGE",
        "fbw/A32NX_FCU_EFIS_L_NAVAID_1_MODE",
        "fbw/A32NX_FCU_EFIS_L_NAVAID_2_MODE",
        "fbw/A32NX_FCU_EFIS_R_NAVAID_1_MODE",
        "fbw/A32NX_FCU_EFIS_R_NAVAID_2_MODE",
        "fbw/A32NX_FCU_EFIS_L_EFIS_MODE",
        "fbw/A32NX_FCU_EFIS_R_EFIS_MODE",

        "fbw/A32NX_FCU_EFIS_L_LS_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_LS_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_L_CSTR_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_CSTR_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_L_WPT_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_WPT_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_L_VORD_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_VORD_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_L_NDB_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_NDB_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_L_ARPT_LIGHT_ON",
        "fbw/A32NX_FCU_EFIS_R_ARPT_LIGHT_ON"};

    return datarefs;
}

const std::unordered_map<uint16_t, FCUEfisButtonDef> &FBWA380FCUEfisProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, FCUEfisButtonDef> buttons = {

        {0, {"MACH", "fbw/cockpit/PUSH_FCU_SPDMACH_click"}},
        {1, {"LOC", "fbw/cockpit/PUSH_FCU_LOC_click"}},
        {2, {"TRK", "fbw/cockpit/PUSH_FCU_HDGTRK_click"}},
        {3, {"AP1", "fbw/cockpit/PUSH_FCU_AP1_click"}},
        {4, {"AP2", "fbw/cockpit/PUSH_FCU_AP2_click"}},
        {5, {"A/THR", "fbw/cockpit/PUSH_FCU_ATHR_click"}},
        {6, {"EXPED", "fbw/cockpit/PUSH_FCU_TRUEMAG_click"}},
        {7, {"METRIC", "fbw/cockpit/PUSH_FCU_METER_click"}},
        {8, {"APPR", "fbw/cockpit/PUSH_FCU_APPR_click"}},

        {9, {"SPD DEC", "fbw/cockpit/KNOB_FCU_SPEED_down"}},
        {10, {"SPD INC", "fbw/cockpit/KNOB_FCU_SPEED_up"}},
        {11, {"SPD PUSH", "fbw/cockpit/KNOB_FCU_SPEED_push"}},
        {12, {"SPD PULL", "fbw/cockpit/KNOB_FCU_SPEED_pull"}},

        {13, {"HDG DEC", "fbw/cockpit/KNOB_FCU_HDG_down"}},
        {14, {"HDG INC", "fbw/cockpit/KNOB_FCU_HDG_up"}},
        {15, {"HDG PUSH", "fbw/cockpit/KNOB_FCU_HDG_push"}},
        {16, {"HDG PULL", "fbw/cockpit/KNOB_FCU_HDG_pull"}},

        {17, {"ALT DEC", "fbw/cockpit/KNOB_FCU_ALT_down"}},
        {18, {"ALT INC", "fbw/cockpit/KNOB_FCU_ALT_up"}},
        {19, {"ALT PUSH", "fbw/cockpit/KNOB_FCU_ALT_push"}},
        {20, {"ALT PULL", "fbw/cockpit/KNOB_FCU_ALT_pull"}},

        {21, {"VS DEC", "fbw/cockpit/KNOB_FCU_UPDN_down"}},
        {22, {"VS INC", "fbw/cockpit/KNOB_FCU_UPDN_up"}},
        {23, {"VS PUSH", "fbw/cockpit/KNOB_FCU_UPDN_push"}},
        {24, {"VS PULL", "fbw/cockpit/KNOB_FCU_UPDN_pull"}},

        {25, {"ALT 100", "fbw/A32NX_FCU_ALT_INCREMENT_1000", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {26, {"ALT 1000", "fbw/A32NX_FCU_ALT_INCREMENT_1000", FCUEfisDatarefType::SET_VALUE, 1.0}},

        {32, {"L_FD", "fbw/cockpit/PUSH_FCU_FD_click"}},

        {33, {"L_LS", "fbw/cockpit/PUSH_EFIS_CS_LS_click"}},

        {34, {"L_CSTR", "fbw/cockpit/PUSH_EFIS_CS_CSTR_click"}},
        {35, {"L_WPT", "fbw/cockpit/PUSH_EFIS_CS_WPT_click"}},
        {36, {"L_VOR.D", "fbw/cockpit/PUSH_EFIS_CS_VORD_click"}},
        {37, {"L_NDB", "fbw/cockpit/PUSH_EFIS_CS_NDB_click"}},
        {38, {"L_ARPT", "fbw/cockpit/PUSH_EFIS_CS_ARPT_click"}},

        {39, {"L_STD PUSH", "fbw/event/A32NX_FCU_EFIS_L_BARO_PUSH"}},
        {40, {"L_STD PULL", "fbw/event/A32NX_FCU_EFIS_L_BARO_PULL"}},
        {41, {"L_PRESS DEC", "fbw/event/A32NX_FCU_EFIS_L_BARO_DEC"}},
        {42, {"L_PRESS INC", "fbw/event/A32NX_FCU_EFIS_L_BARO_INC"}},
        {43, {"L_inHg", "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {44, {"L_hPa", "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 0.0}},

        {45, {"L_MODE LS", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {46, {"L_MODE VOR", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {47, {"L_MODE NAV", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
        {48, {"L_MODE ARC", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
        {49, {"L_MODE PLAN", "fbw/A32NX_FCU_EFIS_L_EFIS_MODE,fbw/cockpit/KNOB_EFIS_CS_ROSE_down,fbw/cockpit/KNOB_EFIS_CS_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},

        {50, {"L_RANGE 10", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {51, {"L_RANGE 20", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {52, {"L_RANGE 40", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
        {53, {"L_RANGE 80", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
        {54, {"L_RANGE 160", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
        {55, {"L_RANGE 320", "fbw/A380X_EFIS_L_ND_RANGE,fbw/cockpit/KNOB_EFIS_CS_RANGE_down,fbw/cockpit/KNOB_EFIS_CS_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 6.0}},

        {56, {"L_1 ADF", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {57, {"L_1 OFF", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
        {58, {"L_1 VOR", "custom_vor_switch:L_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {59, {"L_2 ADF", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {60, {"L_2 OFF", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
        {61, {"L_2 VOR", "custom_vor_switch:L_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},

        {64, {"R_FD", "fbw/cockpit/PUSH_FCU_FD_click"}},

        {65, {"R_LS", "fbw/cockpit/PUSH_EFIS_FO_LS_click"}},

        {66, {"R_CSTR", "fbw/cockpit/PUSH_EFIS_FO_CSTR_click"}},
        {67, {"R_WPT", "fbw/cockpit/PUSH_EFIS_FO_WPT_click"}},
        {68, {"R_VOR.D", "fbw/cockpit/PUSH_EFIS_FO_VORD_click"}},
        {69, {"R_NDB", "fbw/cockpit/PUSH_EFIS_FO_NDB_click"}},
        {70, {"R_ARPT", "fbw/cockpit/PUSH_EFIS_FO_ARPT_click"}},

        {71, {"R_STD PUSH", "fbw/event/A32NX_FCU_EFIS_R_BARO_PUSH"}},
        {72, {"R_STD PULL", "fbw/event/A32NX_FCU_EFIS_R_BARO_PULL"}},
        {73, {"R_PRESS DEC", "fbw/event/A32NX_FCU_EFIS_R_BARO_DEC"}},
        {74, {"R_PRESS INC", "fbw/event/A32NX_FCU_EFIS_R_BARO_INC"}},
        {75, {"R_inHg", "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {76, {"R_hPa", "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG", FCUEfisDatarefType::SET_VALUE, 0.0}},

        {77, {"R_MODE LS", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {78, {"R_MODE VOR", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {79, {"R_MODE NAV", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
        {80, {"R_MODE ARC", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
        {81, {"R_MODE PLAN", "fbw/A32NX_FCU_EFIS_R_EFIS_MODE,fbw/cockpit/KNOB_EFIS_FO_ROSE_down,fbw/cockpit/KNOB_EFIS_FO_ROSE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},

        {82, {"R_RANGE 10", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {83, {"R_RANGE 20", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {84, {"R_RANGE 40", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 3.0}},
        {85, {"R_RANGE 80", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 4.0}},
        {86, {"R_RANGE 160", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 5.0}},
        {87, {"R_RANGE 320", "fbw/A380X_EFIS_R_ND_RANGE,fbw/cockpit/KNOB_EFIS_FO_RANGE_down,fbw/cockpit/KNOB_EFIS_FO_RANGE_up", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 6.0}},

        {88, {"R_1 VOR", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {89, {"R_1 OFF", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
        {90, {"R_1 ADF", "custom_vor_switch:R_1", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},
        {91, {"R_2 VOR", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 2.0}},
        {92, {"R_2 OFF", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 0.0}},
        {93, {"R_2 ADF", "custom_vor_switch:R_2", FCUEfisDatarefType::SET_VALUE_USING_COMMANDS, 1.0}},

    };
    return buttons;
}

void FBWA380FCUEfisProfile::updateDisplayData(FCUDisplayData &data) {
    auto datarefManager = Dataref::getInstance();

    bool fcuAvail = datarefManager->getCached<bool>("sim/cockpit/electrical/avionics_on");
    data.displayEnabled = fcuAvail;
    data.displayTest = isTestMode();

    data.spdManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_SPD_MANAGED_DOT");
    data.hdgManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_HDG_MANAGED_DOT");
    data.altManaged = datarefManager->getCached<bool>("fbw/A32NX_FCU_ALT_MANAGED");

    data.spdMach = datarefManager->getCached<bool>("sim/cockpit/autopilot/airspeed_is_mach");
    float speed = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_SPD_MACH_VALUE");
    bool spdDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_SPD_MANAGED_DASHES");

    if (speed > 0 && !spdDashed) {
        std::stringstream ss;
        if (data.spdMach) {
            int machHundredths = static_cast<int>(std::round(speed * 100));
            ss << std::setfill('0') << std::setw(3) << machHundredths;
        } else {
            ss << std::setfill('0') << std::setw(3) << static_cast<int>(speed);
        }
        data.speed = ss.str();
    } else {
        data.speed = "---";
    }

    float heading = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_HDG_TRK_VALUE");
    bool hdgDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_HDG_MANAGED_DASHES");

    if (heading >= 0 && !hdgDashed) {
        int hdgDisplay = static_cast<int>(std::round(heading)) % 360;
        std::stringstream ss;
        ss << std::setfill('0') << std::setw(3) << hdgDisplay;
        data.heading = ss.str();
    } else {
        data.heading = "---";
    }

    float altitude = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_ALT_VALUE");
    if (altitude >= 0) {
        int altInt = static_cast<int>(std::round(altitude));
        std::stringstream ss;
        ss << std::setfill('0') << std::setw(5) << altInt;
        data.altitude = ss.str();
    } else {
        data.altitude = "-----";
    }

    float vs = datarefManager->getCached<float>("fbw/A32NX_FCU_AFS_DISPLAY_VS_FPA_VALUE");
    bool vsDashed = datarefManager->getCached<bool>("fbw/A32NX_FCU_VS_MANAGED");

    data.headingTrk = datarefManager->getCached<bool>("fbw/A32NX_TRK_FPA_MODE_ACTIVE");
    data.headingHdg = !data.headingTrk;
    data.vsMode = !data.headingTrk;
    data.fpaMode = data.headingTrk;

    if (vsDashed) {
        data.verticalSpeed = "-----";
        data.vsSign = false;
        data.fpaComma = data.fpaMode;
    } else if (data.fpaMode) {
        float fpa = (std::abs(vs) > 20.0f) ? (vs / 1000.0f) : vs;
        float absFpa = std::abs(fpa);
        int fpaTenths = static_cast<int>(std::round(absFpa * 10));

        std::stringstream ss;
        ss << std::setfill('0') << std::setw(2) << fpaTenths << "  ";
        data.verticalSpeed = ss.str();

        data.fpaComma = true;
        data.vsSign = (fpa >= 0);
    } else {
        std::stringstream ss;
        int vsInt = static_cast<int>(std::round(vs));
        int absVs = std::abs(vsInt);

        if (absVs % 100 == 0) {
            ss << std::setfill('0') << std::setw(2) << (absVs / 100) << "##";
        } else {
            ss << std::setfill('0') << std::setw(4) << absVs;
        }
        data.verticalSpeed = ss.str();

        data.vsSign = (vs >= 0);
        data.fpaComma = false;
    }

    data.vsIndication = data.vsMode;
    data.fpaIndication = data.fpaMode;
    data.vsVerticalLine = data.vsMode && (data.verticalSpeed != "-----");
    data.headingLat = true;

    for (int i = 0; i < 2; i++) {
        bool isCaptain = (i == 0);

        int baroMode = datarefManager->getCached<int>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_MODE" : "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_MODE");
        bool isStd = (baroMode == 0);
        bool isBaroInHg = datarefManager->getCached<bool>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_BARO_IS_INHG" : "fbw/A32NX_FCU_EFIS_R_BARO_IS_INHG");
        float baroVal = datarefManager->getCached<float>(isCaptain ? "fbw/A32NX_FCU_EFIS_L_DISPLAY_BARO_VALUE" : "fbw/A32NX_FCU_EFIS_R_DISPLAY_BARO_VALUE");

        EfisDisplayValue value = {
            .displayEnabled = fcuAvail,
            .displayTest = isTestMode(),
            .baro = "",
            .unitIsInHg = isBaroInHg,
            .isStd = isStd,
        };

        if (!isStd && baroVal > 0) {
            std::stringstream ss;
            if (isBaroInHg) {
                int inHgHundredths = static_cast<int>(std::round(baroVal * 100.0f));
                ss << std::setfill('0') << std::setw(4) << inHgHundredths;
            } else {
                int hPaInt = static_cast<int>(std::round(baroVal));
                ss << std::setfill('0') << std::setw(4) << hPaInt;
            }
            value.baro = ss.str();
        }

        if (isCaptain) {
            data.efisLeft = value;
        } else {
            data.efisRight = value;
        }
    }
}

struct NavaidSyncTarget {
        std::string stateDataref;
        std::string clickCmd;
        int targetMode = -1;
        int clicksLeft = 0;
};

static constexpr int kMaxNavaidClicks = 6;
static std::map<std::string, NavaidSyncTarget> g_navaidTargets;
static XPLMFlightLoopID g_navaidFlightLoop = nullptr;

static float NavaidSyncFlightLoopCallback(float inElapsedSinceLastCall,
    float inElapsedTimeSinceLastFlightLoop,
    int inCounter,
    void *inRefcon) {
    bool stillPending = false;

    for (auto &pair : g_navaidTargets) {
        auto &item = pair.second;
        if (item.targetMode < 0) {
            continue;
        }

        XPLMDataRef dr = XPLMFindDataRef(item.stateDataref.c_str());
        if (!dr) {
            continue;
        }

        int currentMode = (XPLMGetDataRefTypes(dr) & xplmType_Float)
                            ? static_cast<int>(std::round(XPLMGetDataf(dr)))
                            : XPLMGetDatai(dr);

        if (currentMode != item.targetMode && item.clicksLeft > 0) {
            item.clicksLeft--;
            XPLMCommandRef cmd = XPLMFindCommand(item.clickCmd.c_str());
            if (cmd) {
                XPLMCommandOnce(cmd);
            }
            stillPending = true;
        } else {
            item.targetMode = -1;
        }
    }

    return stillPending ? -3.0f : 0.0f;
}

void FBWA380FCUEfisProfile::buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    auto datarefManager = Dataref::getInstance();

    if (phase == xplm_CommandBegin && button->dataref.rfind("custom_vor_switch:", 0) == 0) {
        std::string target = button->dataref.substr(std::string("custom_vor_switch:").size());
        int targetMode = static_cast<int>(button->value);

        char sideChar = target[0];
        char numChar = target[2];

        std::string stateDataref = std::string("fbw/A32NX_FCU_EFIS_") + sideChar + "_NAVAID_" + numChar + "_MODE";
        std::string sidePrefix = (sideChar == 'L') ? "CS" : "FO";
        std::string btnName = (numChar == '1') ? "VOR" : "ADF";
        std::string clickCmd = "fbw/cockpit/PUSH_EFIS_" + sidePrefix + "_" + btnName + "_click";

        g_navaidTargets[target] = {stateDataref, clickCmd, targetMode, kMaxNavaidClicks};

        if (!g_navaidFlightLoop) {
            XPLMCreateFlightLoop_t params = {
                sizeof(XPLMCreateFlightLoop_t),
                xplm_FlightLoop_Phase_AfterFlightModel,
                NavaidSyncFlightLoopCallback,
                nullptr};
            g_navaidFlightLoop = XPLMCreateFlightLoop(&params);
        }
        XPLMScheduleFlightLoop(g_navaidFlightLoop, -1.0f, 1);
        return;
    }

    if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::SET_VALUE) {
        datarefManager->set<float>(button->dataref.c_str(), button->value);
    } else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::TOGGLE_VALUE) {
        int currentValue = datarefManager->get<int>(button->dataref.c_str());
        int newValue = currentValue ? 0 : 1;
        datarefManager->set<int>(button->dataref.c_str(), newValue);
    } else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::SET_VALUE_USING_COMMANDS) {
        std::stringstream ss(button->dataref);
        std::string item;
        std::vector<std::string> parts;
        while (std::getline(ss, item, ',')) {
            parts.push_back(item);
        }

        if (parts.size() >= 3) {
            auto posRef = parts[0];
            auto leftCmd = parts[1];
            auto rightCmd = parts[2];

            int current = datarefManager->get<int>(posRef.c_str());
            int target = static_cast<int>(button->value);

            if (current < target) {
                for (int i = current; i < target; i++) {
                    datarefManager->executeCommand(rightCmd.c_str());
                }
            } else if (current > target) {
                for (int i = current; i > target; i--) {
                    datarefManager->executeCommand(leftCmd.c_str());
                }
            }
        }
    } else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::EXECUTE_CMD_ONCE) {
        datarefManager->executeCommand(button->dataref.c_str());
    }
}

bool FBWA380FCUEfisProfile::isTestMode() {
    return Dataref::getInstance()->get<int>("fbw/A380X_OVHD_INTLT_ANN") == 0;
}
