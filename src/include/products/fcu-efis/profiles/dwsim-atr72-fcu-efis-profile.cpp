#include "dwsim-atr72-fcu-efis-profile.h"

#include "dataref.h"
#include "product-fcu-efis.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <XPLMUtilities.h>

// ---------------------------------------------------------------------------
// Dataref dell'ATR 72-600 (DeltaWing). Da verificare in DataRefTool.
// ---------------------------------------------------------------------------
static const std::string ATR_ALT_SEL = "DWSim/ATR_Series/afcs/alt_sel_ft";
static const std::string ATR_HDG_SEL = "DWSim/ATR_Series/afcs/hdg_sel_deg";
static const std::string ATR_CRS_CAPT_SEL = "DWSim/ATR_Series/afcs/crs_capt_deg";
static const std::string ATR_SPD_MODE = "DWSim/ATR_Series/afcs/spd_mode_auto";
static const std::string ATR_CRS_FO_SEL = "DWSim/ATR_Series/afcs/crs_fo_deg";
static const std::string ATR_SPD_SEL = "DWSim/ATR_Series/afcs/spd_target_kt";
static const std::string ATR_VS_SEL = "DWSim/ATR_Series/afcs/vs_target_fpm";
static const std::string ATR_BARO_LEFT = "sim/cockpit/misc/barometer_setting";
static const std::string ATR_BARO_RIGHT = "sim/cockpit/misc/barometer_setting2";
static const std::string ATR_BARO_STD_CAPT = "DWSim/ATR_Series/afcs/baro_std_capt";
static const std::string ATR_TRACK_TOGGLE = "winctrl/TRACK_TOGGLE";
// static const std::string ATR_TRACK_TOGGLE = "TRACK_TOGGLE";

static const std::string ATR_HDG_KNOB_LEFT  = "DWSim/ATR_Series/commands/front/afcs/headingKnob/rotateLeft";
static const std::string ATR_HDG_KNOB_RIGHT = "DWSim/ATR_Series/commands/front/afcs/headingKnob/rotateRight";
static const std::string ATR_ALT_KNOB_LEFT  = "DWSim/ATR_Series/commands/front/afcs/altSel/rotateLeft";
static const std::string ATR_ALT_KNOB_RIGHT = "DWSim/ATR_Series/commands/front/afcs/altSel/rotateRight";

static const std::string ATR_CRS_KNOB_LEFT  = "DWSim/ATR_Series/commands/front/afcs/courseKnobLeft/rotateLeft";
static const std::string ATR_CRS_KNOB_RIGHT = "DWSim/ATR_Series/commands/front/afcs/courseKnobLeft/rotateRight";
static const std::string ATR_ALT_STEP_100   = "WINCTRL_ALT_STEP_100";    // segnaposto, non e' un dataref
static const std::string ATR_ALT_STEP_1000  = "WINCTRL_ALT_STEP_1000";   // segnaposto, non e' un dataref

static bool gAltStep1000 = false;   // false = 100 ft, true = 1000 ft
static bool trackMode = false;

static XPLMDataRef trackModeRef = nullptr;

static int readTrackMode(void * /*refcon*/) {
    return trackMode ? 1 : 0;
}

static void writeTrackMode(void * /*refcon*/, int value) {
    trackMode = (value != 0);

}
//DWSim/ATR_Series/commands/efcpl/mfd/perf_toggle
//DWSim/ATR_Series/commands/efcpl/mfd/map_toggle
//DWSim/ATR_Series/commands/efcpl/mfd/perf_toggle
// Converte una luminosita' da 0..1 (anche 0.2, 0.3, ...) in un valore LED 0..255.
// Valori fuori scala vengono limitati; valori non numerici diventano 0.
static uint8_t brightnessToLed(float level) {
    if (!std::isfinite(level)) {
        return 0;
    }

    float clamped = std::clamp(level, 0.0f, 1.0f);
    long scaled = std::lround(clamped * 255.0f);
    return static_cast<uint8_t>(std::clamp(scaled, 0L, 255L));
}

DWSimATR72FCUEfisProfile::DWSimATR72FCUEfisProfile(ProductFCUEfis *product) : FCUEfisAircraftProfile(product) {
    trackModeRef = XPLMRegisterDataAccessor(
        ATR_TRACK_TOGGLE.c_str(),
        xplmType_Int,
        1,                           // scrivibile
        readTrackMode, writeTrackMode, // int
        nullptr, nullptr,            // float
        nullptr, nullptr,            // double
        nullptr, nullptr,            // int array
        nullptr, nullptr,            // float array
        nullptr, nullptr,            // data
        nullptr, nullptr);           // refcon


    Dataref::getInstance()->monitorExistingDataref<float>("DWSim/ATR_Series/lit/cockpit/mipPed/brightness", [product](float brightness) {
        float level = std::isfinite(brightness) ? std::clamp(brightness, 0.0f, 1.0f) : 0.0f;
        uint8_t target = static_cast<uint8_t>(std::clamp(std::lround(level * 255.0f), 0L, 255L));
        product->setLedBrightness(FCUEfisLed::BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, target);
        product->forceStateSync();
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<int>("DWSim/ATR_Series/datarefs/front/afcs/vilsKnobLeft/rotation", [product](int engaged) {
        product->setLedBrightness(FCUEfisLed::EFISL_LS_GREEN, engaged ? 255 : 0);
    },
        this);
    
    Dataref::getInstance()->monitorExistingDataref<int>("DWSim/ATR_Series/afcs/fd_capt", [product](int engaged) {
        product->setLedBrightness(FCUEfisLed::EFISL_FD_GREEN, engaged ? 255 : 0);
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<int>("DWSim/ATR_Series/afcs/ap_engaged", [product](int engaged) {
        product->setLedBrightness(FCUEfisLed::AP1_GREEN, engaged ? 255 : 0);
    },
        this);
        
    Dataref::getInstance()->monitorExistingDataref<int>("DWSim/ATR_Series/afcs/yd_engaged", [product](int engaged) {
        product->setLedBrightness(FCUEfisLed::ATHR_GREEN, engaged ? 255 : 0);
    },
        this);

    Dataref::getInstance()->monitorExistingDataref<std::string>("DWSim/ATR_Series/afcs/fma_lat_active", [product](std::string mode) {
        bool navMode = false;
        for (const char *prefix : {"LNAV", "VOR", "LOC", "BC", "L-LOC"}) {
            navMode = navMode || mode.starts_with(prefix);
        }
        product->setLedBrightness(FCUEfisLed::LOC_GREEN, navMode ? 255 : 0);
    },
        this);
       
    product->setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, 255);
    product->setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, 255);
    product->setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, 255);
    product->setLedBrightness(FCUEfisLed::OVERALL_GREEN, 255);
    product->setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, 255);
    product->setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, 255);

    product->forceStateSync();
}

DWSimATR72FCUEfisProfile::~DWSimATR72FCUEfisProfile() {
    if (trackModeRef) {
        XPLMUnregisterDataAccessor(trackModeRef);
        trackModeRef = nullptr;
    }
}

bool DWSimATR72FCUEfisProfile::IsEligible() {
    return Dataref::getInstance()->exists("DWSim/ATR_Series/afcs/alt_sel_ft");
}

const std::vector<std::string> &DWSimATR72FCUEfisProfile::displayDatarefs() const {
    static const std::vector<std::string> datarefs = [] {
        std::vector<std::string> list = {
            ATR_BARO_STD_CAPT,
            ATR_ALT_SEL,
            ATR_HDG_SEL,
            ATR_BARO_LEFT,
            ATR_BARO_RIGHT,
            ATR_SPD_MODE,
            "DWSim/ATR_Series/afcs/fma_vert_active",
            ATR_TRACK_TOGGLE,
            ATR_CRS_CAPT_SEL,
        };
        if (!ATR_SPD_SEL.empty()) {
            list.push_back(ATR_SPD_SEL);
        }
        if (!ATR_VS_SEL.empty()) {
            list.push_back(ATR_VS_SEL);
        }
        return list;
    }();
    return datarefs;
}

const std::unordered_map<uint16_t, FCUEfisButtonDef> &DWSimATR72FCUEfisProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, FCUEfisButtonDef> buttons = {
        // FCU buttons
        {0, {"MACH", "DWSim/ATR_Series/commands/front/133vm/warnPushButton/toggle"}},
        {1, {"LOC", "DWSim/ATR_Series/commands/front/afcs/navPushButton"}},
        {2, {"TRK", ATR_TRACK_TOGGLE}},
        {3, {"AP1",  "DWSim/ATR_Series/commands/front/afcs/apPushButton"}},
        // {4, {"AP2",  "DWSim/ATR_Series/commands/front/afcs/apPushButton"}},
        {5, {"A/THR", "DWSim/ATR_Series/commands/front/afcs/ydPushButton"}},
        {6, {"EXPED", "DWSim/ATR_Series/commands/front/afcs/bcPushButton"}},
        {7, {"METRIC", ""}},
        {8, {"APPR", "DWSim/ATR_Series/commands/front/afcs/appPushButton"}},

        // Speed encoder
        {9, {"SPD DEC",  "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateLeft"}},
        {10, {"SPD INC",  "DWSim/ATR_Series/commands/front/icp/left/spdTgtRotationKnob/rotateRight"}},
        {11, {"SPD PUSH", "DWSim/ATR_Series/commands/front/icp/left/autoManPushButton/toggle"}},
        {12, {"SPD PULL", "DWSim/ATR_Series/commands/front/icp/left/autoManPushButton/toggle"}},

        // Heading encoder
        {13, {"HDG DEC",  "DWSim/ATR_Series/commands/front/afcs/headingKnob/rotateLeft",  FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        {14, {"HDG INC",  "DWSim/ATR_Series/commands/front/afcs/headingKnob/rotateRight", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        {15, {"HDG PUSH", "DWSim/ATR_Series/commands/front/afcs/headingKnob/push"}},
        {16, {"HDG PULL", "DWSim/ATR_Series/commands/front/afcs/hdgPushButton"}},

        // Altitude encoder
        {17, {"ALT DEC",  ATR_ALT_KNOB_LEFT, FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        {18, {"ALT INC",  ATR_ALT_KNOB_RIGHT, FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        {19, {"ALT PUSH", "DWSim/ATR_Series/commands/front/afcs/altPushButton"}},
        {20, {"ALT PULL", "DWSim/ATR_Series/commands/front/afcs/iasPushButton"}},
        {18, {"ALT INC",  "DWSim/ATR_Series/commands/front/afcs/altSel/rotateRight"}},
        {19, {"ALT PUSH", "DWSim/ATR_Series/commands/front/afcs/vnavPushButton"}},
        {20, {"ALT PULL", "DWSim/ATR_Series/commands/front/afcs/iasPushButton"}},

        // Vertical Speed encoder
        {21, {"VS DEC",  "DWSim/ATR_Series/commands/front/afcs/vsSpeed/rotateDn"}},
        {22, {"VS INC",  "DWSim/ATR_Series/commands/front/afcs/vsSpeed/rotateUp"}},
        {23, {"VS PUSH", "DWSim/ATR_Series/commands/front/afcs/altPushButton"}},
        {24, {"VS PULL", "DWSim/ATR_Series/commands/front/afcs/vsPushButton"}},
        {25, {"ALT 100",  "WINCTRL_ALT_STEP_100",  FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        {26, {"ALT 1000", "WINCTRL_ALT_STEP_1000", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},

        {32, {"L_FD", "DWSim/ATR_Series/commands/front/afcs/left/fdPush"}},
        {33, {"L_LS", "DWSim/ATR_Series/datarefs/front/afcs/vilsKnobLeft/rotation", FCUEfisDatarefType::TOGGLE_VALUE, 0}},
        {34, {"L_CSTR", "DWSim/ATR_Series/commands/efcpl/mfd/nd_toggle"}},
        {35, {"L_WPT", "DWSim/ATR_Series/commands/efcpl/mfd/sys_toggle"}},
        {36, {"L_VOR.D", "DWSim/ATR_Series/commands/efcpl/nav/brg1_toggle"}},
        {37, {"L_NDB", "DWSim/ATR_Series/commands/efcpl/mfd/perf_toggle"}},
        {38, {"L_ARPT", "DWSim/ATR_Series/commands/efcpl/mfd/map_toggle"}},
        {39, {"L_STD PUSH", "DWSim/ATR_Series/commands/front/icp/left/baroSetRotationKnob/push"}},
        {40, {"L_STD PULL", "DWSim/ATR_Series/commands/front/icp/left/baroSetRotationKnob/push"}},
        {41, {"L_BARO DEC", "DWSim/ATR_Series/commands/front/icp/left/baroSetRotationKnob/rotateLeft"}},
        {42, {"L_BARO INC", "DWSim/ATR_Series/commands/front/icp/left/baroSetRotationKnob/rotateRight"}},
        // {43, {"L_inHg", "", FCUEfisDatarefType::SET_VALUE, 0.0}},
        // {44, {"L_hPa", "", FCUEfisDatarefType::SET_VALUE, 1.0}},
        // DWSim/ATR_Series/commands/front/icp/left/innerRotationKnob/rotateLeft
        // DWSim/ATR_Series/commands/front/icp/left/innerRotationKnob/rotateRight


        // {45, {"L_MODE LS", "", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        // {46, {"L_MODE VOR", "", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        // {47, {"L_MODE NAV", "", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        // {48, {"L_MODE ARC", "", FCUEfisDatarefType::EXECUTE_CMD_ONCE}},
        // {49, {"L_MODE PLAN", "AirbusFBW/NDmodeCapt", FCUEfisDatarefType::SET_VALUE, 4.0}},

        //sim/cockpit2/EFIS/map_range_nm 4,10,20,40,80,160
        //sim/cockpit/switches/EFIS_map_range_selector
        //sim/cockpit2/EFIS/map_range 1,2,3,4,5,6 
        //DWSim/ATR_Series/commands/efcpl/nav/minus_toggle
        //DWSim/ATR_Series/commands/efcpl/nav/plus_toggle
        //DWSim/ATR_Series/audio/radio/dme/key
        //DWSim/ATR_Series/datarefs/efcpl/nav/minus
        //DWSim/ATR_Series/commands/front/afcs/vilsKnobLeft/rotateLeft
        //DWSim/ATR_Series/commands/front/afcs/vilsKnobLeft/rotateRight

        // {50, {"L_RANGE 10", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 1.0}},
        // {51, {"L_RANGE 20", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 2.0}},
        // {52, {"L_RANGE 40", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 3.0}},
        // {53, {"L_RANGE 80", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 4.0}},
        // {54, {"L_RANGE 160", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 5.0}},
        // {55, {"L_RANGE 320", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 6.0}},
        // {56, {"L_1 ADF", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        // {57, {"L_1 OFF", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        // {58, {"L_1 VOR", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 2.0}},
        // {59, {"L_2 ADF", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        // {60, {"L_2 OFF", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        // {61, {"L_2 VOR", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 2.0}},

        // EFIS Right — Baro
        {71, {"R_STD PUSH", "DWSim/ATR_Series/commands/front/icp/right/baroSetRotationKnob/push"}},
        {72, {"R_STD PULL", "DWSim/ATR_Series/commands/front/icp/right/baroSetRotationKnob/push"}},
        {73, {"R_BARO DEC", "DWSim/ATR_Series/commands/front/icp/right/baroSetRotationKnob/rotateLeft"}},
        {74, {"R_BARO INC", "DWSim/ATR_Series/commands/front/icp/right/baroSetRotationKnob/rotateRight"}},
    };

    return buttons;
}

void DWSimATR72FCUEfisProfile::updateDisplayData(FCUDisplayData &data) {
    data.displayEnabled = true;
    auto datarefManager = Dataref::getInstance();

    // Speed
    float spd = datarefManager->getCached<float>(ATR_SPD_SEL.c_str());
    {
        int spdInt = std::max(0, static_cast<int>(std::round(spd)));
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << spdInt;
        data.speed = oss.str();
    }

    data.spdManaged = datarefManager->getCached<bool>(ATR_SPD_MODE.c_str()) != 0.0f;
    data.spdMach = false;

    // HDG/TRK mode
    data.headingTrk = datarefManager->getCached<bool>(ATR_TRACK_TOGGLE.c_str());
    // data.headingTrk = trackMode;
    data.headingHdg = !data.headingTrk;

    // Heading
    float hdg =  data.headingTrk ? datarefManager->getCached<float>(ATR_CRS_CAPT_SEL.c_str()) : datarefManager->getCached<float>(ATR_HDG_SEL.c_str());
    {
        int hdgInt = static_cast<int>(std::round(hdg)) % 360;
        if (hdgInt < 0) {
            hdgInt += 360;
        }
        std::ostringstream oss;
        oss << std::setw(3) << std::setfill('0') << hdgInt;
        data.heading = oss.str();
    }
    data.headingLat = false;
    data.hdgManaged = false;

    // Altitude
    float alt = datarefManager->getCached<float>(ATR_ALT_SEL.c_str());
    {
        int altInt = std::clamp(static_cast<int>(std::round(alt)), 0, 99999);
        std::ostringstream oss;
        oss << std::internal << std::setw(5) << std::setfill('0') << altInt;
        data.altitude = oss.str();
    }
    data.altManaged = false;
    data.altIndication = true;
    data.lvlChange = false;

    bool vsDashed = datarefManager->getCached<std::string>("DWSim/ATR_Series/afcs/fma_vert_active") != "VS";
    // Vertical Speed
    float vs = datarefManager->getCached<float>(ATR_VS_SEL.c_str());
    {
        if (vsDashed) {
            // When dashed, show 5 dashes with minus sign
            data.verticalSpeed = "-----";
            data.vsSign = false;          // Show minus sign for dashes
            data.vsHorizontalLine = false; // Show horizontal line only when VS is non-zero
        } else {
            int vsAbs = std::min(9999, static_cast<int>(std::round(std::abs(vs))));
            std::ostringstream oss;
            if (vsAbs % 100 == 0) {
                oss << std::setfill('0') << std::setw(2) << (vsAbs / 100) << "##";
            } else {
                oss << std::setfill('0') << std::setw(4) << vsAbs;
            }
            data.verticalSpeed = oss.str();
            data.vsSign = vsAbs > 0 && vs > 0;
            data.vsHorizontalLine = vsAbs > 0;
        }
    }
    data.vsMode = true;
    data.fpaMode = false;
    data.vsIndication = true;
    // data.vsVerticalLine = false;

    // EFIS Baro
    bool isStd1 = datarefManager->getCached<bool>("DWSim/ATR_Series/afcs/baro_std_capt");
    float baro1 = datarefManager->getCached<float>(ATR_BARO_LEFT.c_str());
    data.efisLeft.baro = "";
    data.efisLeft.displayEnabled = true;
    data.efisLeft.unitIsInHg = false;
    data.efisLeft.isStd = isStd1;
    if (!isStd1 && baro1 > 0) {
        data.efisLeft.setBaro(baro1, false);
    }

    bool isStd2 = datarefManager->getCached<bool>("DWSim/ATR_Series/afcs/baro_std_fo");
    float baro2 = datarefManager->getCached<float>(ATR_BARO_RIGHT.c_str());
    data.efisRight.baro = "";
    data.efisRight.displayEnabled = true;
    data.efisRight.unitIsInHg = false;
    data.efisRight.isStd = isStd2;
    if (!isStd2 && baro2 > 0) {
        data.efisRight.setBaro(baro2, false);
    }
}

void DWSimATR72FCUEfisProfile::buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) {
    
    // XPLMDebugString((button->dataref + "\n").c_str());
    
    if (!button || button->dataref.empty() || phase == xplm_CommandContinue) {
        return;
    }

    auto datarefManager = Dataref::getInstance();
    
    // Selettore passo altitudine: 100 ft / 1000 ft
    if (button->dataref == ATR_ALT_STEP_100 || button->dataref == ATR_ALT_STEP_1000) {
        if (phase == xplm_CommandBegin) {
            gAltStep1000 = (button->dataref == ATR_ALT_STEP_1000);
        }
        return;
    }
    
    if (button->dataref == ATR_TRACK_TOGGLE) {
        if (phase == xplm_CommandBegin) {
            bool current = datarefManager->getCached<bool>(ATR_TRACK_TOGGLE.c_str());
            datarefManager->set<bool>(ATR_TRACK_TOGGLE.c_str(), !current);
        }
        return;
    }

    if (phase == xplm_CommandBegin && (button->datarefType == FCUEfisDatarefType::BAROMETER_PILOT || button->datarefType == FCUEfisDatarefType::BAROMETER_FO)) {
        bool isStd = datarefManager->getCached<bool>("DWSim/ATR_Series/afcs/baro_std_capt");
        if (isStd) {
            return;
        }
    } else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::ADJUST_VALUE) {
        float current = datarefManager->get<float>(button->dataref.c_str());
        datarefManager->set<float>(button->dataref.c_str(), current + static_cast<float>(button->value));
    } else if (phase == xplm_CommandBegin && (button->datarefType == FCUEfisDatarefType::SET_VALUE || button->datarefType == FCUEfisDatarefType::TOGGLE_VALUE)) {
        bool wantsToggle = button->datarefType == FCUEfisDatarefType::TOGGLE_VALUE;
        if (wantsToggle) {
            int currentValue = datarefManager->get<int>(button->dataref.c_str());
            int newValue = currentValue ? 0 : 1;
            datarefManager->set<int>(button->dataref.c_str(), newValue);
            if (button->dataref == "DWSim/ATR_Series/datarefs/front/afcs/vilsKnobLeft/rotation") {
                if (newValue == 1) {
                    datarefManager->executeCommand("DWSim/ATR_Series/commands/front/afcs/vilsKnobLeft/rotateRight");
                } else {
                    datarefManager->executeCommand("DWSim/ATR_Series/commands/front/afcs/vilsKnobLeft/rotateLeft");
                }
            }
        } else {
            datarefManager->set<float>(button->dataref.c_str(), button->value);
        }
    } else if (phase == xplm_CommandBegin && button->datarefType == FCUEfisDatarefType::EXECUTE_CMD_ONCE) {
        std::string command = button->dataref;
        int repeat = 1;
        // Rotazione HDG: con TRACK_TOGGLE true usa i comandi originali, altrimenti quelli alternativi
        bool trackMode = datarefManager->get<int>(ATR_TRACK_TOGGLE.c_str()) != 0;
        if (trackMode) {
            if (command == ATR_HDG_KNOB_LEFT) {
                command = ATR_CRS_KNOB_LEFT;
            } else if (command == ATR_HDG_KNOB_RIGHT) {
                command = ATR_CRS_KNOB_RIGHT;
            }
        }
         // Rotazione ALT: con passo 1000 ripete il comando 10 volte (1 scatto = 100 ft)
        if ((command == ATR_ALT_KNOB_LEFT || command == ATR_ALT_KNOB_RIGHT) && gAltStep1000) {
            repeat = 10;
        }
        if (!command.empty()) {
            for (int i = 0; i < repeat; ++i) {
                datarefManager->executeCommand(command.c_str());
            }
        }
    }
}
