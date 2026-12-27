#include "magknight787-fcu-efis-profile.h"

#include "dataref.h"
#include "product-fcu-efis.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <utility>
#include <XPLMDataAccess.h>
#include <XPLMUtilities.h>

static constexpr const char *kTotalWatts = "aero787/electrical/totalWatts";
static constexpr const char *kAircraftBaroStd[2] = {"aero787/cockpit/left/baroStd", "aero787/cockpit/right/baroStd"};
static constexpr const char *kAircraftBaroHpa[2] = {"aero787/cockpit/left/baroHpa", "aero787/cockpit/right/baroHpa"};
static constexpr const char *kBaro[2] = {"sim/cockpit2/gauges/actuators/barometer_setting_in_hg_pilot", "sim/cockpit2/gauges/actuators/barometer_setting_in_hg_copilot"};
static constexpr const char *kBaroStd[2] = {"sim/cockpit2/gauges/actuators/barometer_setting_is_std_pilot", "sim/cockpit2/gauges/actuators/barometer_setting_is_std_copilot"};
static constexpr const char *kFlightDirector[2] = {"aero787/cockpit/mcp/leftFlightDirector", "aero787/cockpit/mcp/rightFlightDirector"};
static constexpr const char *kAircraftBaroSetting[2] = {"aero787/cockpit/left/baroSetting", "aero787/cockpit/right/baroSetting"};
static constexpr const char *kAltStep = "sim/aircraft/autopilot/alt_step_ft";
static constexpr float kPoweredWatts = 2000.0f;

static int datarefTypes(const char *ref) {
    XPLMDataRef handle = XPLMFindDataRef(ref);
    return handle ? XPLMGetDataRefTypes(handle) : 0;
}

Magknight787FCUEfisProfile::Magknight787FCUEfisProfile(ProductFCUEfis *product) : FCUEfisAircraftProfile(product) {
    auto dm = Dataref::getInstance();

    aircraftBaroStdTypes[0] = datarefTypes(kAircraftBaroStd[0]);
    aircraftBaroStdTypes[1] = datarefTypes(kAircraftBaroStd[1]);
    aircraftBaroUnitTypes[0] = datarefTypes(kAircraftBaroHpa[0]);
    aircraftBaroUnitTypes[1] = datarefTypes(kAircraftBaroHpa[1]);
    bool metric = dm->get<int>("sim/physics/metric_press") != 0;
    baroIsHpa[0] = metric;
    baroIsHpa[1] = metric;

    datarefs = {
        kTotalWatts,
        "sim/cockpit2/autopilot/airspeed_is_mach",
        "sim/cockpit2/autopilot/airspeed_dial_kts_mach",
        "sim/cockpit2/autopilot/heading_dial_deg_mag_pilot",
        "sim/cockpit2/autopilot/altitude_dial_ft",
        "sim/cockpit2/autopilot/vvi_dial_fpm",
        "sim/cockpit2/autopilot/fpa",
        "sim/cockpit2/autopilot/vvi_status",
        "sim/cockpit2/autopilot/fpa_status",
        "sim/cockpit2/autopilot/trk_fpa",
        kBaro[0],
        kBaro[1],
        kBaroStd[0],
        kBaroStd[1],
    };

    for (int side = 0; side < 2; ++side) {
        if (aircraftBaroStdTypes[side]) {
            datarefs.push_back(kAircraftBaroStd[side]);
        }
    }

    for (int side = 0; side < 2; ++side) {
        if (aircraftBaroUnitTypes[side]) {
            datarefs.push_back(kAircraftBaroHpa[side]);
        }
    }

    dm->monitorExistingDataref<float>(kTotalWatts, [product](float watts) {
        uint8_t target = watts > kPoweredWatts ? 255 : 0;

        product->setLedBrightness(FCUEfisLed::BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, target);

        product->setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, target);
        product->setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, target);

        product->setLedBrightness(FCUEfisLed::OVERALL_GREEN, target);
        product->setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, target);
        product->setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, target);

        product->forceStateSync();
    },
        this);

    const std::vector<std::pair<const char *, FCUEfisLed>> leds = {
        {"sim/cockpit2/autopilot/servos_on", FCUEfisLed::AP1_GREEN},
        {"sim/cockpit2/autopilot/autothrottle_on", FCUEfisLed::ATHR_GREEN},
        {"sim/cockpit2/autopilot/nav_status", FCUEfisLed::LOC_GREEN},
        {"sim/cockpit2/autopilot/approach_status", FCUEfisLed::APPR_GREEN},
        {"sim/cockpit2/autopilot/fms_vnav", FCUEfisLed::EXPED_GREEN},
        {"sim/cockpit2/EFIS/EFIS_weather_on", FCUEfisLed::EFISL_LS_GREEN},
        {"sim/cockpit2/EFIS/EFIS_data_on", FCUEfisLed::EFISL_CSTR_GREEN},
        {"sim/cockpit2/EFIS/EFIS_fix_on", FCUEfisLed::EFISL_WPT_GREEN},
        {"sim/cockpit2/EFIS/EFIS_vor_on", FCUEfisLed::EFISL_VORD_GREEN},
        {"sim/cockpit2/EFIS/EFIS_tcas_on", FCUEfisLed::EFISL_NDB_GREEN},
        {"sim/cockpit2/EFIS/EFIS_airport_on", FCUEfisLed::EFISL_ARPT_GREEN},
        {"sim/cockpit2/EFIS/EFIS_weather_on_copilot", FCUEfisLed::EFISR_LS_GREEN},
        {"sim/cockpit2/EFIS/EFIS_data_on_copilot", FCUEfisLed::EFISR_CSTR_GREEN},
        {"sim/cockpit2/EFIS/EFIS_fix_on_copilot", FCUEfisLed::EFISR_WPT_GREEN},
        {"sim/cockpit2/EFIS/EFIS_vor_on_copilot", FCUEfisLed::EFISR_VORD_GREEN},
        {"sim/cockpit2/EFIS/EFIS_tcas_on_copilot", FCUEfisLed::EFISR_NDB_GREEN},
        {"sim/cockpit2/EFIS/EFIS_airport_on_copilot", FCUEfisLed::EFISR_ARPT_GREEN},
    };

    for (const auto &entry : leds) {
        FCUEfisLed led = entry.second;
        dm->monitorExistingDataref<int>(entry.first, [product, led](int value) {
            product->setLedBrightness(led, value > 0 ? 255 : 0);
        },
            this);
    }

    product->setLedBrightness(FCUEfisLed::AP2_GREEN, 0);

    for (int side = 0; side < 2; ++side) {
        FCUEfisLed led = side ? FCUEfisLed::EFISR_FD_GREEN : FCUEfisLed::EFISL_FD_GREEN;
        if (datarefTypes(kFlightDirector[side]) & xplmType_Int) {
            dm->monitorExistingDataref<int>(kFlightDirector[side], [product, led](int on) {
                product->setLedBrightness(led, on ? 255 : 0);
            },
                this);
        } else {
            dm->monitorExistingDataref<float>(kFlightDirector[side], [product, led](float on) {
                product->setLedBrightness(led, on > 0.5f ? 255 : 0);
            },
                this);
        }
        dm->executeChangedCallbacksForDataref(kFlightDirector[side]);
    }

    dm->executeChangedCallbacksForDataref(kTotalWatts);
    for (const auto &entry : leds) {
        dm->executeChangedCallbacksForDataref(entry.first);
    }
}

bool Magknight787FCUEfisProfile::IsEligible() {
    return Dataref::getInstance()->exists("aero787/cduL/ExecD");
}

const std::vector<std::string> &Magknight787FCUEfisProfile::displayDatarefs() const {
    return datarefs;
}

const std::unordered_map<uint16_t, FCUEfisButtonDef> &Magknight787FCUEfisProfile::buttonDefs() const {
    static const std::unordered_map<uint16_t, FCUEfisButtonDef> buttons = {
        {0, {"IAS/MACH", "sim/autopilot/knots_mach_toggle"}},
        {1, {"LOC", "sim/autopilot/NAV"}},
        {2, {"HDG/TRK", "sim/autopilot/trkfpa"}},
        {3, {"A/P", "sim/autopilot/servos_on"}},
        {4, {"A/P DISENGAGE", "sim/autopilot/servos_off_any"}},
        {5, {"A/T", "sim/autopilot/autothrottle_on"}},
        {6, {"VNAV", "sim/autopilot/FMS"}},
        {8, {"APP", "sim/autopilot/approach"}},

        {9, {"SPD DEC", "sim/autopilot/airspeed_down"}},
        {10, {"SPD INC", "sim/autopilot/airspeed_up"}},
        {11, {"SPD PUSH", "sim/autopilot/spd_intv"}},
        {12, {"SPD PULL", "sim/autopilot/level_change"}},

        {13, {"HDG DEC", "sim/autopilot/heading_down"}},
        {14, {"HDG INC", "sim/autopilot/heading_up"}},
        {15, {"HDG PUSH", "sim/autopilot/gpss"}},
        {16, {"HDG PULL", "sim/autopilot/heading"}},

        {17, {"ALT DEC", "sim/autopilot/altitude_down"}},
        {18, {"ALT INC", "sim/autopilot/altitude_up"}},
        {19, {"ALT PUSH", "sim/autopilot/alt_intv"}},
        {20, {"ALT PULL", "sim/autopilot/level_change"}},

        {21, {"VS DEC", "sim/autopilot/vertical_speed_down"}},
        {22, {"VS INC", "sim/autopilot/vertical_speed_up"}},
        {23, {"VS PUSH", "sim/autopilot/altitude_hold"}},
        {24, {"VS PULL", "sim/autopilot/vertical_speed"}},

        {25, {"ALT STEP", kAltStep, FCUEfisDatarefType::SET_VALUE, 100.0}},
        {26, {"ALT STEP", kAltStep, FCUEfisDatarefType::SET_VALUE, 1000.0}},

        {32, {"L_FD", "custom", FCUEfisDatarefType::TOGGLE_VALUE, 0.0}},
        {33, {"L_WXR", "sim/instruments/EFIS_wxr"}},
        {34, {"L_DATA", "sim/cockpit2/EFIS/EFIS_data_on", FCUEfisDatarefType::TOGGLE_VALUE}},
        {35, {"L_WPT", "sim/instruments/EFIS_fix"}},
        {36, {"L_STA", "custom", FCUEfisDatarefType::TOGGLE_VALUE, 0.0}},
        {37, {"L_TFC", "sim/instruments/EFIS_tcas"}},
        {38, {"L_ARPT", "sim/instruments/EFIS_apt"}},
        {39, {"L_STD", "custom", FCUEfisDatarefType::EXECUTE_CMD_ONCE, 0.0}},
        {40, {"L_STD", "custom", FCUEfisDatarefType::EXECUTE_CMD_ONCE, 0.0}},
        {41, {"L_PRESS DEC", "custom", FCUEfisDatarefType::BAROMETER_PILOT, -1.0}},
        {42, {"L_PRESS INC", "custom", FCUEfisDatarefType::BAROMETER_PILOT, 1.0}},
        {43, {"L_BARO UNIT", "custom", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {44, {"L_BARO UNIT", "custom", FCUEfisDatarefType::SET_VALUE, 1.0}},

        {45, {"L_MODE", "sim/cockpit2/EFIS/map_mode", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {46, {"L_MODE", "sim/cockpit2/EFIS/map_mode", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {47, {"L_MODE", "sim/cockpit2/EFIS/map_mode", FCUEfisDatarefType::SET_VALUE, 3.0}},
        {48, {"L_MODE", "sim/cockpit2/EFIS/map_mode", FCUEfisDatarefType::SET_VALUE, 2.0}},
        {49, {"L_MODE", "sim/cockpit2/EFIS/map_mode", FCUEfisDatarefType::SET_VALUE, 4.0}},

        {50, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 10.0}},
        {51, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 20.0}},
        {52, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 40.0}},
        {53, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 80.0}},
        {54, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 160.0}},
        {55, {"L_RANGE", "sim/cockpit2/EFIS/map_range", FCUEfisDatarefType::SET_VALUE, 320.0}},

        {56, {"L_1 ADF", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {57, {"L_1 OFF", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {58, {"L_1 VOR", "sim/cockpit2/EFIS/EFIS_1_selection_pilot", FCUEfisDatarefType::SET_VALUE, 2.0}},
        {59, {"L_2 ADF", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {60, {"L_2 OFF", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {61, {"L_2 VOR", "sim/cockpit2/EFIS/EFIS_2_selection_pilot", FCUEfisDatarefType::SET_VALUE, 2.0}},

        {64, {"R_FD", "custom", FCUEfisDatarefType::TOGGLE_VALUE, 1.0}},
        {65, {"R_WXR", "sim/instruments/EFIS_copilot_wxr"}},
        {66, {"R_DATA", "sim/cockpit2/EFIS/EFIS_data_on_copilot", FCUEfisDatarefType::TOGGLE_VALUE}},
        {67, {"R_WPT", "sim/instruments/EFIS_copilot_fix"}},
        {68, {"R_STA", "custom", FCUEfisDatarefType::TOGGLE_VALUE, 1.0}},
        {69, {"R_TFC", "sim/instruments/EFIS_copilot_tcas"}},
        {70, {"R_ARPT", "sim/instruments/EFIS_copilot_apt"}},
        {71, {"R_STD", "custom", FCUEfisDatarefType::EXECUTE_CMD_ONCE, 1.0}},
        {72, {"R_STD", "custom", FCUEfisDatarefType::EXECUTE_CMD_ONCE, 1.0}},
        {73, {"R_PRESS DEC", "custom", FCUEfisDatarefType::BAROMETER_FO, -1.0}},
        {74, {"R_PRESS INC", "custom", FCUEfisDatarefType::BAROMETER_FO, 1.0}},
        {75, {"R_BARO UNIT", "custom", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {76, {"R_BARO UNIT", "custom", FCUEfisDatarefType::SET_VALUE, 1.0}},

        {77, {"R_MODE", "sim/cockpit2/EFIS/map_mode_copilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {78, {"R_MODE", "sim/cockpit2/EFIS/map_mode_copilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {79, {"R_MODE", "sim/cockpit2/EFIS/map_mode_copilot", FCUEfisDatarefType::SET_VALUE, 3.0}},
        {80, {"R_MODE", "sim/cockpit2/EFIS/map_mode_copilot", FCUEfisDatarefType::SET_VALUE, 2.0}},
        {81, {"R_MODE", "sim/cockpit2/EFIS/map_mode_copilot", FCUEfisDatarefType::SET_VALUE, 4.0}},

        {82, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 10.0}},
        {83, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 20.0}},
        {84, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 40.0}},
        {85, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 80.0}},
        {86, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 160.0}},
        {87, {"R_RANGE", "sim/cockpit2/EFIS/map_range_copilot", FCUEfisDatarefType::SET_VALUE, 320.0}},

        {88, {"R_1 ADF", "sim/cockpit2/EFIS/EFIS_1_selection_copilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {89, {"R_1 OFF", "sim/cockpit2/EFIS/EFIS_1_selection_copilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {90, {"R_1 VOR", "sim/cockpit2/EFIS/EFIS_1_selection_copilot", FCUEfisDatarefType::SET_VALUE, 2.0}},
        {91, {"R_2 ADF", "sim/cockpit2/EFIS/EFIS_2_selection_copilot", FCUEfisDatarefType::SET_VALUE, 0.0}},
        {92, {"R_2 OFF", "sim/cockpit2/EFIS/EFIS_2_selection_copilot", FCUEfisDatarefType::SET_VALUE, 1.0}},
        {93, {"R_2 VOR", "sim/cockpit2/EFIS/EFIS_2_selection_copilot", FCUEfisDatarefType::SET_VALUE, 2.0}},
    };

    return buttons;
}

bool Magknight787FCUEfisProfile::isPowered() {
    return Dataref::getInstance()->getCached<float>(kTotalWatts) > kPoweredWatts;
}

int Magknight787FCUEfisProfile::readAircraftSlot(const char *ref, int types, int side, bool cached) {
    auto dm = Dataref::getInstance();

    if (types & xplmType_IntArray) {
        auto values = cached ? dm->getCached<std::vector<int>>(ref) : dm->get<std::vector<int>>(ref);
        return side < static_cast<int>(values.size()) ? values[side] : 0;
    }

    if (types & xplmType_FloatArray) {
        auto values = cached ? dm->getCached<std::vector<float>>(ref) : dm->get<std::vector<float>>(ref);
        return side < static_cast<int>(values.size()) ? static_cast<int>(std::lround(values[side])) : 0;
    }

    if (types & xplmType_Int) {
        return cached ? dm->getCached<int>(ref) : dm->get<int>(ref);
    }

    return static_cast<int>(std::lround(cached ? dm->getCached<float>(ref) : dm->get<float>(ref)));
}

void Magknight787FCUEfisProfile::writeAircraftSlot(const char *ref, int types, int side, int value) {
    auto dm = Dataref::getInstance();

    if (types & xplmType_IntArray) {
        auto values = dm->get<std::vector<int>>(ref);
        if (side < static_cast<int>(values.size())) {
            values[side] = value;
            dm->set<std::vector<int>>(ref, values);
        }
    } else if (types & xplmType_FloatArray) {
        auto values = dm->get<std::vector<float>>(ref);
        if (side < static_cast<int>(values.size())) {
            values[side] = static_cast<float>(value);
            dm->set<std::vector<float>>(ref, values);
        }
    } else if (types & xplmType_Int) {
        dm->set<int>(ref, value);
    } else {
        dm->set<float>(ref, static_cast<float>(value));
    }
}

bool Magknight787FCUEfisProfile::baroUnitIsHpa(int side) {
    if (aircraftBaroUnitTypes[side]) {
        return readAircraftSlot(kAircraftBaroHpa[side], aircraftBaroUnitTypes[side], 0, true) != 0;
    }

    return baroIsHpa[side];
}

bool Magknight787FCUEfisProfile::baroIsStd(int side) {
    if (aircraftBaroStdTypes[side]) {
        return readAircraftSlot(kAircraftBaroStd[side], aircraftBaroStdTypes[side], 0, true) != 0;
    }

    return Dataref::getInstance()->getCached<int>(kBaroStd[side]) != 0;
}

void Magknight787FCUEfisProfile::toggleStd(int side) {
    if (aircraftBaroStdTypes[side]) {
        writeAircraftSlot(kAircraftBaroStd[side], aircraftBaroStdTypes[side], 0, readAircraftSlot(kAircraftBaroStd[side], aircraftBaroStdTypes[side], 0, false) ? 0 : 1);
        return;
    }

    auto dm = Dataref::getInstance();
    dm->set<int>(kBaroStd[side], dm->get<int>(kBaroStd[side]) ? 0 : 1);
}

void Magknight787FCUEfisProfile::setBaroUnit(int side, bool hpa) {
    if (aircraftBaroUnitTypes[side]) {
        writeAircraftSlot(kAircraftBaroHpa[side], aircraftBaroUnitTypes[side], 0, hpa ? 1 : 0);
        return;
    }

    baroIsHpa[side] = hpa;
    product->updateDisplays(true);
}

void Magknight787FCUEfisProfile::adjustBaro(int side, bool increase) {
    auto dm = Dataref::getInstance();

    if (dm->exists(kAircraftBaroSetting[side])) {
        float setting = dm->get<float>(kAircraftBaroSetting[side]);
        if (baroUnitIsHpa(side)) {
            setting = std::round(setting) + (increase ? 1.0f : -1.0f);
        } else {
            setting = (std::round(setting * 100.0f) + (increase ? 1.0f : -1.0f)) / 100.0f;
        }

        dm->set<float>(kAircraftBaroSetting[side], setting);
        return;
    }

    float baro = dm->get<float>(kBaro[side]);

    if (baroUnitIsHpa(side)) {
        baro = (std::round(baro * 33.8639f) + (increase ? 1.0f : -1.0f)) / 33.8639f;
    } else {
        baro = (std::round(baro * 100.0f) + (increase ? 1.0f : -1.0f)) / 100.0f;
    }

    dm->set<float>(kBaro[side], baro);
}

void Magknight787FCUEfisProfile::selectRange(const char *dataref, int rangeNm) {
    auto dm = Dataref::getInstance();
    std::vector<int> steps = dm->get<std::vector<int>>("sim/cockpit2/EFIS/map_range_steps");

    int index = static_cast<int>(std::lround(std::log2(rangeNm / 10.0)));
    int lastIndex = -1;
    for (int i = 0; i < static_cast<int>(steps.size()) && steps[i] > 0; ++i) {
        lastIndex = i;
        if (steps[i] == rangeNm) {
            index = i;
            lastIndex = -1;
            break;
        }
    }

    if (lastIndex >= 0 && rangeNm > steps[lastIndex]) {
        index = lastIndex + static_cast<int>(std::lround(std::log2(static_cast<double>(rangeNm) / steps[lastIndex])));
    }

    dm->set<int>(dataref, std::max(0, index));
}

void Magknight787FCUEfisProfile::toggleStations(bool copilot) {
    auto dm = Dataref::getInstance();
    const char *vor = copilot ? "sim/cockpit2/EFIS/EFIS_vor_on_copilot" : "sim/cockpit2/EFIS/EFIS_vor_on";
    const char *ndb = copilot ? "sim/cockpit2/EFIS/EFIS_ndb_on_copilot" : "sim/cockpit2/EFIS/EFIS_ndb_on";
    int target = dm->get<int>(vor) ? 0 : 1;
    dm->set<int>(vor, target);
    dm->set<int>(ndb, target);
}

void Magknight787FCUEfisProfile::updateDisplayData(FCUDisplayData &data) {
    auto dm = Dataref::getInstance();

    data.displayEnabledWindowsFlag = FCUDisplayData::Window::All & ~FCUDisplayData::Window::LevelChangeHeader;
    data.displayTest = false;

    if (!isPowered()) {
        data.speed = "";
        data.heading = "";
        data.altitude = "";
        data.verticalSpeed = "";
        data.efisLeft = {};
        data.efisLeft.displayEnabled = false;
        data.efisRight = data.efisLeft;
        data.displayEnabled = false;
        return;
    }

    data.displayEnabled = true;
    data.spdManaged = false;
    data.hdgManaged = false;
    data.altManaged = false;

    data.spdMach = dm->getCached<int>("sim/cockpit2/autopilot/airspeed_is_mach") != 0;
    float speed = dm->getCached<float>("sim/cockpit2/autopilot/airspeed_dial_kts_mach");
    if (speed > 0) {
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(3) << static_cast<int>(std::round(data.spdMach ? speed * 100 : speed));
        data.speed = ss.str();
    } else {
        data.speed = "---";
    }

    bool trackFpa = dm->getCached<int>("sim/cockpit2/autopilot/trk_fpa") != 0;
    data.headingHdg = !trackFpa;
    data.headingTrk = trackFpa;
    data.headingLat = false;

    float heading = dm->getCached<float>("sim/cockpit2/autopilot/heading_dial_deg_mag_pilot");
    std::ostringstream headingSs;
    headingSs << std::setfill('0') << std::setw(3) << (static_cast<int>(std::round(heading)) % 360 + 360) % 360;
    data.heading = headingSs.str();

    float altitude = dm->getCached<float>("sim/cockpit2/autopilot/altitude_dial_ft");
    std::ostringstream altSs;
    altSs << std::setfill('0') << std::setw(5) << std::clamp(static_cast<int>(std::round(altitude)), 0, 99999);
    data.altitude = altSs.str();

    bool vsActive = dm->getCached<int>("sim/cockpit2/autopilot/vvi_status") == 2 || dm->getCached<int>("sim/cockpit2/autopilot/fpa_status") == 2;
    data.vsMode = !trackFpa;
    data.fpaMode = trackFpa;
    data.vsIndication = !trackFpa;
    data.fpaIndication = trackFpa;
    data.fpaComma = false;
    data.vsVerticalLine = vsActive;

    if (!vsActive) {
        data.displayEnabledWindowsFlag &= ~FCUDisplayData::Window::VerticalSpeedFPAHeader;
        data.displayEnabledWindowsFlag &= ~FCUDisplayData::Window::VerticalSpeedFPAValue;
        data.verticalSpeed = "----";
        data.vsSign = true;
    } else if (trackFpa) {
        float fpa = dm->getCached<float>("sim/cockpit2/autopilot/fpa");
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(2) << static_cast<int>(std::round(std::abs(fpa) * 10)) << "  ";
        data.verticalSpeed = ss.str();
        data.fpaComma = true;
        data.vsSign = fpa >= 0;
    } else {
        float vs = dm->getCached<float>("sim/cockpit2/autopilot/vvi_dial_fpm");
        std::ostringstream ss;
        ss << std::setfill('0') << std::setw(4) << std::abs(static_cast<int>(std::round(vs)));
        data.verticalSpeed = ss.str();
        data.vsSign = vs >= 0;
    }

    for (int side = 0; side < 2; ++side) {
        bool hpa = baroUnitIsHpa(side);
        bool isStd = baroIsStd(side);
        float baro = dm->getCached<float>(kBaro[side]);

        EfisDisplayValue value = {};
        value.unitIsInHg = !hpa;
        value.isStd = isStd;
        if (!isStd && baro > 0) {
            value.setBaro(baro, !hpa);
        }

        if (side == 0) {
            data.efisLeft = value;
        } else {
            data.efisRight = value;
        }
    }
}

void Magknight787FCUEfisProfile::buttonPressed(const FCUEfisButtonDef *button, XPLMCommandPhase phase) {
    if (!button || button->dataref.empty() || phase != xplm_CommandBegin) {
        return;
    }

    auto dm = Dataref::getInstance();
    int side = button->name.starts_with("R_") ? 1 : 0;

    if (button->datarefType == FCUEfisDatarefType::BAROMETER_PILOT || button->datarefType == FCUEfisDatarefType::BAROMETER_FO) {
        adjustBaro(button->datarefType == FCUEfisDatarefType::BAROMETER_FO ? 1 : 0, button->value > 0);
    } else if (button->name.ends_with("_STD")) {
        toggleStd(side);
    } else if (button->name.ends_with("_BARO UNIT")) {
        setBaroUnit(side, button->value > 0.5);
    } else if (button->name.ends_with("_FD")) {
        int types = datarefTypes(kFlightDirector[side]);
        writeAircraftSlot(kFlightDirector[side], types, 0, readAircraftSlot(kFlightDirector[side], types, 0, false) ? 0 : 1);
    } else if (button->name.ends_with("_STA")) {
        toggleStations(side == 1);
    } else if (button->name.ends_with("_RANGE")) {
        selectRange(button->dataref.c_str(), static_cast<int>(button->value));
    } else if (button->datarefType == FCUEfisDatarefType::TOGGLE_VALUE) {
        dm->set<int>(button->dataref.c_str(), dm->get<int>(button->dataref.c_str()) ? 0 : 1);
    } else if (button->datarefType == FCUEfisDatarefType::SET_VALUE) {
        if (button->dataref == kAltStep) {
            dm->set<float>(kAltStep, static_cast<float>(button->value));
        } else {
            dm->set<int>(button->dataref.c_str(), static_cast<int>(button->value));
        }
    } else {
        dm->executeCommand(button->dataref.c_str());
    }
}
