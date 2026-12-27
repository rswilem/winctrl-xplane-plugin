#include "product-fcu-efis.h"

#include "appstate.h"
#include "config.h"
#include "dataref.h"
#include "plugins-menu.h"
#include "profiles/a220-fcu-efis-profile.h"
#include "profiles/aerobask-falcon8x-fcu-efis-profile.h"
#include "profiles/b58-fcu-efis-profile.h"
#include "profiles/c172-afl-fcu-efis-profile.h"
#include "profiles/c172-laminar-fcu-efis-profile.h"
#include "profiles/cis-seneca-fcu-efis-profile.h"
#include "profiles/cl650-fcu-efis-profile.h"
#include "profiles/dwsim-atr72-fcu-efis-profile.h"
#include "profiles/fbwa380-fcu-efis-profile.h"
#include "profiles/ff350-fcu-efis-profile.h"
#include "profiles/ffa320-fcu-efis-profile.h"
#include "profiles/ff767-fcu-efis-profile.h"
#include "profiles/ff777-fcu-efis-profile.h"
#include "profiles/fps748-fcu-efis-profile.h"
#include "profiles/jar330-fcu-efis-profile.h"
#include "profiles/jf146-fcu-efis-profile.h"
#include "profiles/kingair350-fcu-efis-profile.h"
#include "profiles/laminar-737-fcu-efis-profile.h"
#include "profiles/laminar-a333-fcu-efis-profile.h"
#include "profiles/magknight787-fcu-efis-profile.h"
#include "profiles/pa28-fcu-efis-profile.h"
#include "profiles/q4xp-fcu-efis-profile.h"
#include "profiles/rotatemd11-fcu-efis-profile.h"
#include "profiles/sparky744-fcu-efis-profile.h"
#include "profiles/stratosphere77w-fcu-efis-profile.h"
#include "profiles/toliss-fcu-efis-profile.h"
#include "profiles/xcrafts-ejets-fcu-efis-profile.h"
#include "profiles/fps-ejets-fcu-efis-profile.h"
#include "profiles/xcrafts-erj-fcu-efis-profile.h"
#include "profiles/zibo-fcu-efis-profile.h"
#include "segment-display.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <XPLMDataAccess.h>
#include <XPLMDisplay.h>
#include <XPLMProcessing.h>
#include <XPLMUtilities.h>

ProductFCUEfis::ProductFCUEfis(HIDDeviceHandle hidDevice, uint16_t vendorId, uint16_t productId, std::string vendorName, std::string productName) : USBDevice(hidDevice, vendorId, productId, vendorName, productName) {
    profile = nullptr;
    menuItemId = -1;
    displayData = {};
    lastUpdateCycle = 0;
    pressedButtonIndices = {};
    forwardButtonReports = true;

    connect();
}

ProductFCUEfis::~ProductFCUEfis() {
    AppState::getInstance()->cancelTasksForOwner(this);
    blackout();

    PluginsMenu::getInstance()->removeItem(menuItemId);

    if (profile) {
        delete profile;
        profile = nullptr;
    }
}

void ProductFCUEfis::setProfileForCurrentAircraft() {
    if (RotateMD11FCUEfisProfile::IsEligible()) {
        profile = new RotateMD11FCUEfisProfile(this);
        profileReady = true;
    } else if (JAR330FCUEfisProfile::IsEligible()) {
        profile = new JAR330FCUEfisProfile(this);
        profileReady = true;
    } else if (FF350FCUEfisProfile::IsEligible()) {
        profile = new FF350FCUEfisProfile(this);
        profileReady = true;
    } else if (FFA320FCUEfisProfile::IsEligible()) {
        profile = new FFA320FCUEfisProfile(this);
        profileReady = true;
    } else if (XCraftsEjetsFCUEfisProfile::IsEligible()) {
        profile = new XCraftsEjetsFCUEfisProfile(this);
        profileReady = true;
    } else if (FPSEjetsFCUEfisProfile::IsEligible()) {
        profile = new FPSEjetsFCUEfisProfile(this);
        profileReady = true;
    } else if (XCraftsErjFCUEfisProfile::IsEligible()) {
        profile = new XCraftsErjFCUEfisProfile(this);
        profileReady = true;
    } else if (Q4XPFCUEfisProfile::IsEligible()) {
        profile = new Q4XPFCUEfisProfile(this);
        profileReady = true;
    } else if (DWSimATR72FCUEfisProfile::IsEligible()) {
        profile = new DWSimATR72FCUEfisProfile(this);
        profileReady = true;
    } else if (CL650FCUEfisProfile::IsEligible()) {
        profile = new CL650FCUEfisProfile(this);
        profileReady = true;
    } else if (TolissFCUEfisProfile::IsEligible()) {
        profile = new TolissFCUEfisProfile(this);
        profileReady = true;
    } else if (C172AFLFCUEfisProfile::IsEligible()) {
        profile = new C172AFLFCUEfisProfile(this);
        profileReady = true;
    } else if (C172LaminarFCUEfisProfile::IsEligible()) {
        profile = new C172LaminarFCUEfisProfile(this);
        profileReady = true;
    } else if (CISSenecaFCUEfisProfile::IsEligible()) {
        profile = new CISSenecaFCUEfisProfile(this);
        profileReady = true;
    } else if (PA28FCUEfisProfile::IsEligible()) {
        profile = new PA28FCUEfisProfile(this);
        profileReady = true;
    } else if (B58FCUEfisProfile::IsEligible()) {
        profile = new B58FCUEfisProfile(this);
        profileReady = true;
    } else if (LaminarA333FCUEfisProfile::IsEligible()) {
        profile = new LaminarA333FCUEfisProfile(this);
        profileReady = true;
    } else if (Strato77WFCUEfisProfile::IsEligible()) {
        profile = new Strato77WFCUEfisProfile(this);
        profileReady = true;
    } else if (FF777FCUEfisProfile::IsEligible()) {
        profile = new FF777FCUEfisProfile(this);
        profileReady = true;
    } else if (FF767FCUEfisProfile::IsEligible()) {
        profile = new FF767FCUEfisProfile(this);
        profileReady = true;
    } else if (FPS748FCUEfisProfile::IsEligible()) {
        profile = new FPS748FCUEfisProfile(this);
        profileReady = true;
    } else if (SparkyB744FCUEfisProfile::IsEligible()) {
        profile = new SparkyB744FCUEfisProfile(this);
        profileReady = true;
    } else if (JF146FCUEfisProfile::IsEligible()) {
        profile = new JF146FCUEfisProfile(this);
        profileReady = true;
    } else if (KingAir350FCUEfisProfile::IsEligible()) {
        profile = new KingAir350FCUEfisProfile(this);
        profileReady = true;
    } else if (ZiboFCUEfisProfile::IsEligible()) {
        profile = new ZiboFCUEfisProfile(this);
        profileReady = true;
    } else if (Laminar737FCUEfisProfile::IsEligible()) {
        profile = new Laminar737FCUEfisProfile(this);
        profileReady = true;
    } else if (A220FCUEfisProfile::IsEligible()) {
        profile = new A220FCUEfisProfile(this);
        profileReady = true;
    } else if (Magknight787FCUEfisProfile::IsEligible()) {
        profile = new Magknight787FCUEfisProfile(this);
        profileReady = true;
    } else if (AerobaskFalcon8XFCUEfisProfile::IsEligible()) {
        profile = new AerobaskFalcon8XFCUEfisProfile(this);
        profileReady = true;
    } else if (FBWA380FCUEfisProfile::IsEligible()) {
        profile = new FBWA380FCUEfisProfile(this);
        profileReady = true;
    } else {
        profile = nullptr;
        profileReady = false;
    }
}

const char *ProductFCUEfis::classIdentifier() {
    return "FCU-EFIS";
}

const char *ProductFCUEfis::activeProfileName() const {
    return profile ? typeid(*profile).name() : "none";
}

bool ProductFCUEfis::connect() {
    if (USBDevice::connect()) {
        encoderCountsValid = false;
        clearPendingEncoderClicks();
        initializeDisplays();

        // Set initial LED brightness
        setLedBrightness(FCUEfisLed::BACKLIGHT, 0);
        setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, 0);
        setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, 0);
        setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, 0);
        setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, 0);
        setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, 0);

        setLedBrightness(FCUEfisLed::EXPED_GREEN, 0);
        setLedBrightness(FCUEfisLed::EXPED_BACKLIGHT, 0);

        if (!profile) {
            setProfileForCurrentAircraft();
        }

        menuItemId = PluginsMenu::getInstance()->addItem(
            classIdentifier(),
            std::vector<MenuItem>{
                PluginsMenu::deviceEnabledItem(productId),
                MenuItem::Separator(),
                {.name = "Identify", .content = [this](int menuId) {
                     setLedBrightness(FCUEfisLed::BACKLIGHT, 180);
                     setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, 180);
                     setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, 180);
                     setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, 180);
                     setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, 180);
                     setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, 180);

                     setLedBrightness(FCUEfisLed::OVERALL_GREEN, 255);
                     setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, 255);
                     setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, 255);
                     setAllLedsEnabled(true);
                     AppState::getInstance()->executeAfter(2000, this, [this]() {
                         setAllLedsEnabled(false);
                     });
                 }},
                backlight.menuItem([this]() {
                    for (FCUEfisLed led : {FCUEfisLed::BACKLIGHT, FCUEfisLed::EFISL_BACKLIGHT, FCUEfisLed::EFISR_BACKLIGHT}) {
                        setLedBrightness(led, backlight.requested(static_cast<int>(led)));
                    }
                }),
            });

        return true;
    }

    return false;
}

void ProductFCUEfis::blackout() {
    backlight.release();
    setLedBrightness(FCUEfisLed::BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::SCREEN_BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::OVERALL_GREEN, 0);

    setLedBrightness(FCUEfisLed::EFISR_BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::EFISR_SCREEN_BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::EFISR_OVERALL_GREEN, 0);

    setLedBrightness(FCUEfisLed::EFISL_BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::EFISL_SCREEN_BACKLIGHT, 0);
    setLedBrightness(FCUEfisLed::EFISL_OVERALL_GREEN, 0);
    setAllLedsEnabled(false);

    clearDisplays();
}

void ProductFCUEfis::update() {
    if (!connected) {
        return;
    }

    if (!profile) {
        if (shouldRetryProfileMatch()) {
            setProfileForCurrentAircraft();
        }
        return;
    }

    USBDevice::update();
    releasePendingEncoderClicks();

    if (++displayUpdateFrameCounter >= getDisplayUpdateFrameInterval()) {
        displayUpdateFrameCounter = 0;
        updateDisplays(false);
    }
}

void ProductFCUEfis::updateDisplays(bool force) {
    if (!connected || !profile) {
        return;
    }

    bool shouldUpdate = force;
    auto datarefManager = Dataref::getInstance();
    datarefManager->pollDisplayDatarefs(profile->displayDatarefs());

    for (const std::string &dataref : profile->displayDatarefs()) {
        if (!lastUpdateCycle || datarefManager->getCachedLastUpdate(dataref.c_str()) > lastUpdateCycle) {
            shouldUpdate = true;
            break;
        }
    }

    if (!shouldUpdate) {
        return;
    }

    // Save old display data for comparison
    FCUDisplayData oldDisplayData = displayData;
    profile->updateDisplayData(displayData);

    // Update FCU display if data changed
    if (displayData != oldDisplayData) {
        sendFCUDisplay(displayData.speed, displayData.heading, displayData.altitude, displayData.verticalSpeed);
    }

    // Update EFIS Right display if data changed
    if (profile->hasEfisRight() && displayData.efisRight != oldDisplayData.efisRight) {
        sendEfisDisplayWithFlags(&displayData.efisRight, true);
    }

    // Update EFIS Left display if data changed
    if (profile->hasEfisLeft() && displayData.efisLeft != oldDisplayData.efisLeft) {
        sendEfisDisplayWithFlags(&displayData.efisLeft, false);
    }

    if (shouldUpdate) {
        lastUpdateCycle = XPLMGetCycleNumber();
    }
}

void ProductFCUEfis::initializeDisplays() {
    // Initialize displays with proper init sequence
    std::vector<uint8_t> initCmd = {
        0xF0, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    writeData(initCmd);
}

void ProductFCUEfis::clearDisplays() {
    displayData = {
        .displayEnabled = false,
    };

    sendFCUDisplay("", "", "", "");

    EfisDisplayValue empty = {
        .displayEnabled = false,
    };
    sendEfisDisplayWithFlags(&empty, false);
    sendEfisDisplayWithFlags(&empty, true);
}

void ProductFCUEfis::sendFCUDisplay(const std::string &speed, const std::string &heading, const std::string &altitude, const std::string &vs) {
    // Encode strings to 7-segment data
    auto speedData = SegmentDisplay::encodeString(3, SegmentDisplay::fixStringLength(speed, 3));
    auto headingData = SegmentDisplay::encodeStringSwapped(3, SegmentDisplay::fixStringLength(heading, 3));
    auto altitudeData = SegmentDisplay::encodeStringSwapped(5, SegmentDisplay::fixStringLength(altitude, 5));
    auto vsData = SegmentDisplay::encodeStringSwapped(4, SegmentDisplay::fixStringLength(vs, 4));

    // Create flag bytes array
    std::vector<uint8_t> flagBytes(17, 0);

    // Set flags based on display data
    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::SpeedMachHeader) {
        if (displayData.spdMach) {
            flagBytes[static_cast<int>(DisplayByteIndex::H3)] |= 0x04; // Mach
        } else {
            flagBytes[static_cast<int>(DisplayByteIndex::H3)] |= 0x08; // SPD
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::SpeedMachValue) {
        if (displayData.spdMach) {
            flagBytes[static_cast<int>(DisplayByteIndex::S1)] |= 0x01; // Mach comma
        }

        if (displayData.spdManaged) {
            flagBytes[static_cast<int>(DisplayByteIndex::H3)] |= 0x02;
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::HeadingTrackHeader) {
        if (displayData.headingHdg) {
            flagBytes[static_cast<int>(DisplayByteIndex::H0)] |= 0x80; // HDG
        }

        if (displayData.headingTrk) {
            flagBytes[static_cast<int>(DisplayByteIndex::H0)] |= 0x40; // TRK
        }

        if (displayData.headingLat) {
            flagBytes[static_cast<int>(DisplayByteIndex::H0)] |= 0x20; // LAT
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::HeadingTrackValue) {
        if (displayData.hdgManaged) {
            flagBytes[static_cast<int>(DisplayByteIndex::H0)] |= 0x10;
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::HdgTrkVsFpaHeader) {
        if (displayData.vsMode) {
            flagBytes[static_cast<int>(DisplayByteIndex::A5)] |= 0x04; // V/S
        }
        if (displayData.fpaMode) {
            flagBytes[static_cast<int>(DisplayByteIndex::A5)] |= 0x01; // FPA
        }

        if (displayData.headingHdg) {
            flagBytes[static_cast<int>(DisplayByteIndex::A5)] |= 0x08; // HDG
        }
        if (displayData.headingTrk) {
            flagBytes[static_cast<int>(DisplayByteIndex::A5)] |= 0x02; // TRK
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::AltitudeHeader) {
        if (displayData.altIndication) {
            flagBytes[static_cast<int>(DisplayByteIndex::A4)] |= 0x10; // ALT
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::AltitudeValue) {
        if (displayData.altManaged) {
            flagBytes[static_cast<int>(DisplayByteIndex::V1)] |= 0x10;
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::LevelChangeHeader) {
        if (displayData.lvlChange) {
            flagBytes[static_cast<int>(DisplayByteIndex::A2)] |= 0x10;
        }
        if (displayData.lvlChangeLeft) {
            flagBytes[static_cast<int>(DisplayByteIndex::A3)] |= 0x10;
        }
        if (displayData.lvlChangeRight) {
            flagBytes[static_cast<int>(DisplayByteIndex::A1)] |= 0x10;
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::VerticalSpeedFPAHeader) {
        if (displayData.vsIndication) {
            flagBytes[static_cast<int>(DisplayByteIndex::V0)] |= 0x40;
        }
        if (displayData.fpaIndication) {
            flagBytes[static_cast<int>(DisplayByteIndex::V0)] |= 0x80;
        }
    }

    if (displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::VerticalSpeedFPAValue) {
        if (displayData.vsHorizontalLine) {
            flagBytes[static_cast<int>(DisplayByteIndex::A0)] |= 0x10;
        }
        if (displayData.vsVerticalLine) {
            flagBytes[static_cast<int>(DisplayByteIndex::V2)] |= 0x20; // Move to different bit
        }
        if (displayData.fpaComma) {
            flagBytes[static_cast<int>(DisplayByteIndex::V3)] |= 0x10; // Decimal after 1st digit for X.XX format
        }
        if (displayData.vsSign) {
            flagBytes[static_cast<int>(DisplayByteIndex::V2)] |= 0x10; // VS sign: true = positive, false = negative
        }
    }

    bool displayOffOrTesting = !displayData.displayEnabled || displayData.displayTest;
    if (displayOffOrTesting || !(displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::SpeedMachValue)) {
        std::fill(speedData.begin(), speedData.end(), displayData.displayTest ? 0xFF : 0);
    }
    if (displayOffOrTesting || !(displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::HeadingTrackValue)) {
        std::fill(headingData.begin(), headingData.end(), displayData.displayTest ? 0xFF : 0);
    }
    if (displayOffOrTesting || !(displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::AltitudeValue)) {
        std::fill(altitudeData.begin(), altitudeData.end(), displayData.displayTest ? 0xFF : 0);
    }
    if (displayOffOrTesting || !(displayData.displayEnabledWindowsFlag & FCUDisplayData::Window::VerticalSpeedFPAValue)) {
        std::fill(vsData.begin(), vsData.end(), displayData.displayTest ? 0xFF : 0);
    }
    if (displayOffOrTesting) {
        std::fill(flagBytes.begin(), flagBytes.end(), displayData.displayTest ? 0xFF : 0);
    }

    // First request - send display data
    std::vector<uint8_t> packet = {
        0xF0, 0x00, packetNumber, 0x31, ProductFCUEfis::FCUIdentifierByte, 0xBB, 0x00, 0x00, 0x02, 0x01, 0x00, 0x00, 0xFF, 0xFF, 0x02, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    // Add speed data (3 bytes)
    packet.push_back(speedData[2]);
    packet.push_back(speedData[1] | flagBytes[static_cast<int>(DisplayByteIndex::S1)]);
    packet.push_back(speedData[0]);

    // Add heading data (4 bytes)
    packet.push_back(headingData[3] | flagBytes[static_cast<int>(DisplayByteIndex::H3)]);
    packet.push_back(headingData[2]);
    packet.push_back(headingData[1]);
    packet.push_back(headingData[0] | flagBytes[static_cast<int>(DisplayByteIndex::H0)]);

    // Add altitude data (6 bytes)
    packet.push_back(altitudeData[5] | flagBytes[static_cast<int>(DisplayByteIndex::A5)]);
    packet.push_back(altitudeData[4] | flagBytes[static_cast<int>(DisplayByteIndex::A4)]);
    packet.push_back(altitudeData[3] | flagBytes[static_cast<int>(DisplayByteIndex::A3)]);
    packet.push_back(altitudeData[2] | flagBytes[static_cast<int>(DisplayByteIndex::A2)]);
    packet.push_back(altitudeData[1] | flagBytes[static_cast<int>(DisplayByteIndex::A1)]);
    packet.push_back(altitudeData[0] | vsData[4] | flagBytes[static_cast<int>(DisplayByteIndex::A0)]);

    // Add vertical speed data (4 bytes)
    packet.push_back(vsData[3] | flagBytes[static_cast<int>(DisplayByteIndex::V3)]);
    packet.push_back(vsData[2] | flagBytes[static_cast<int>(DisplayByteIndex::V2)]);
    packet.push_back(vsData[1] | flagBytes[static_cast<int>(DisplayByteIndex::V1)]);
    packet.push_back(vsData[0] | flagBytes[static_cast<int>(DisplayByteIndex::V0)]);

    // Pad to 64 bytes
    while (packet.size() < 64) {
        packet.push_back(0x00);
    }

    writeData(packet);

    // Second request - commit display data
    std::vector<uint8_t> commitPacket = {
        0xF0, 0x00, packetNumber, 0x11, ProductFCUEfis::FCUIdentifierByte, 0xBB, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0xFF, 0xFF, 0x02, 0x00};

    // Pad to 64 bytes
    while (commitPacket.size() < 64) {
        commitPacket.push_back(0x00);
    }

    writeData(commitPacket);
    if (++packetNumber == 0) {
        packetNumber = 1;
    }
}

void ProductFCUEfis::sendEfisDisplayWithFlags(EfisDisplayValue *data, bool isRightSide) {
    std::vector<uint8_t> flagBytes(17, 0);
    flagBytes[static_cast<int>(isRightSide ? DisplayByteIndex::EFISR_B0 : DisplayByteIndex::EFISL_B0)] |= data->isStd ? 0x00 : (data->showQfe ? 0x01 : 0x02);
    if (data->unitIsInHg) { // Show comma
        flagBytes[static_cast<int>(isRightSide ? DisplayByteIndex::EFISR_B2 : DisplayByteIndex::EFISL_B2)] |= 0x80;
    }

    // EFIS display protocol
    std::vector<uint8_t> packet = {
        0xF0, 0x00, packetNumber, 0x1A, static_cast<uint8_t>(isRightSide ? ProductFCUEfis::EfisRightIdentifierByte : ProductFCUEfis::EfisLeftIdentifierByte), 0xBF, 0x00, 0x00, 0x02, 0x01, 0x00, 0x00, 0xFF, 0xFF, 0x1D, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    // Add barometric data
    auto baroData = SegmentDisplay::encodeStringEfis(4, SegmentDisplay::fixStringLength(data->isStd ? "STD " : data->baro, 4));

    if (!data->displayEnabled) {
        packet.push_back(0x00);
        packet.push_back(0x00);
        packet.push_back(0x00);
        packet.push_back(0x00);
        packet.push_back(0x00);
    } else if (data->displayTest) {
        packet.push_back(SegmentDisplay::getSegmentMask('8'));
        packet.push_back(SegmentDisplay::getSegmentMask('8') | 0x80);
        packet.push_back(SegmentDisplay::getSegmentMask('8'));
        packet.push_back(SegmentDisplay::getSegmentMask('8'));
        packet.push_back(0xFF);
    } else {
        packet.push_back(baroData[3]);
        packet.push_back(baroData[2] | flagBytes[static_cast<int>(isRightSide ? DisplayByteIndex::EFISR_B2 : DisplayByteIndex::EFISL_B2)]);
        packet.push_back(baroData[1]);
        packet.push_back(baroData[0]);
        packet.push_back(flagBytes[static_cast<int>(isRightSide ? DisplayByteIndex::EFISR_B0 : DisplayByteIndex::EFISL_B0)]);
    }

    // Pad to 64 bytes
    while (packet.size() < 64) {
        packet.push_back(0x00);
    }

    writeData(packet);

    std::vector<uint8_t> commitPacket = {
        0xF0, 0x00, packetNumber, 0x11, static_cast<uint8_t>(isRightSide ? ProductFCUEfis::EfisRightIdentifierByte : ProductFCUEfis::EfisLeftIdentifierByte),
        0xBF, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0x4C, 0x0C, 0x1D, 0x00};
    commitPacket.resize(64, 0x00);
    writeData(commitPacket);
    if (++packetNumber == 0) {
        packetNumber = 1;
    }
}

void ProductFCUEfis::setAllLedsEnabled(bool enable) {
    for (unsigned char i = static_cast<unsigned char>(FCUEfisLed::_FCU_START); i <= static_cast<unsigned char>(FCUEfisLed::_FCU_END); ++i) {
        FCUEfisLed led = static_cast<FCUEfisLed>(i);
        setLedBrightness(led, enable ? 1 : 0);
    }

    for (unsigned char i = static_cast<unsigned char>(FCUEfisLed::_EFISR_START); i <= static_cast<unsigned char>(FCUEfisLed::_EFISR_END); ++i) {
        FCUEfisLed led = static_cast<FCUEfisLed>(i);
        setLedBrightness(led, enable ? 1 : 0);
    }

    for (unsigned char i = static_cast<unsigned char>(FCUEfisLed::_EFISL_START); i <= static_cast<unsigned char>(FCUEfisLed::_EFISL_END); ++i) {
        FCUEfisLed led = static_cast<FCUEfisLed>(i);
        setLedBrightness(led, enable ? 1 : 0);
    }
}

void ProductFCUEfis::setLedBrightness(FCUEfisLed led, uint8_t brightness) {
    std::vector<uint8_t> data;

    int ledValue = static_cast<int>(led);

    if (led == FCUEfisLed::BACKLIGHT || led == FCUEfisLed::EFISL_BACKLIGHT || led == FCUEfisLed::EFISR_BACKLIGHT) {
        brightness = backlight.resolve(ledValue, brightness);
    }

    // Profiles that mirror a live value re-assert every lamp each frame, which
    // would put dozens of identical packets a frame ahead of the display writes.
    auto last = lastLedBrightness.find(ledValue);
    if (last != lastLedBrightness.end() && last->second == brightness) {
        return;
    }

    if (ledValue < 100) {
        // FCU LEDs
        data = {0x02, ProductFCUEfis::FCUIdentifierByte, 0xBB, 0x00, 0x00, 0x03, 0x49, static_cast<uint8_t>(ledValue), brightness, 0x00, 0x00, 0x00, 0x00, 0x00};
    } else if (ledValue < 200) {
        // EFIS Right LEDs
        data = {0x02, ProductFCUEfis::EfisRightIdentifierByte, 0xBF, 0x00, 0x00, 0x03, 0x49, static_cast<uint8_t>(ledValue - 100), brightness, 0x00, 0x00, 0x00, 0x00, 0x00};
    } else if (ledValue < 300) {
        // EFIS Left LEDs
        data = {0x02, ProductFCUEfis::EfisLeftIdentifierByte, 0xBF, 0x00, 0x00, 0x03, 0x49, static_cast<uint8_t>(ledValue - 200), brightness, 0x00, 0x00, 0x00, 0x00, 0x00};
    }

    if (!data.empty() && writeData(data)) {
        lastLedBrightness[ledValue] = brightness;
    }
}

void ProductFCUEfis::forceStateSync() {
    pressedButtonIndices.clear();
    lastButtonStateLo = 0;
    lastButtonStateHi = 0;

    USBDevice::forceStateSync();
}

namespace {
    struct CountedEncoder {
            int countOffset;
            uint16_t decreaseButton;
            uint16_t increaseButton;
    };

    constexpr CountedEncoder countedEncoders[] = {
        {29, 9, 10},
        {31, 13, 14},
        {33, 17, 18},
        {35, 21, 22},
        {37, 41, 42},
        {39, 73, 74},
    };

    constexpr int maxEncoderStepsPerReport = 50;
    constexpr size_t maxPendingEncoderClicks = 1000;
    constexpr int encoderVerificationQuietReports = 20;
    constexpr int encoderVerificationPulses = 3;

    bool buttonBit(uint64_t buttonsLo, uint32_t buttonsHi, uint16_t hardwareButtonIndex) {
        return hardwareButtonIndex < 64 ? (buttonsLo >> hardwareButtonIndex) & 1 : (buttonsHi >> (hardwareButtonIndex - 64)) & 1;
    }
}

void ProductFCUEfis::processEncoderCounts(const uint8_t *report, int reportLength, uint64_t buttonsLo, uint32_t buttonsHi) {
    static_assert(sizeof(countedEncoders) / sizeof(countedEncoders[0]) == EncoderCount);

    if (reportLength < countedEncoders[EncoderCount - 1].countOffset + 2) {
        return;
    }

    bool baseline = !encoderCountsValid;
    encoderCountsValid = true;

    for (int i = 0; i < EncoderCount; ++i) {
        const CountedEncoder &encoder = countedEncoders[i];
        uint16_t count = report[encoder.countOffset] | (report[encoder.countOffset + 1] << 8);
        int16_t delta = static_cast<int16_t>(count - lastEncoderCounts[i]);
        lastEncoderCounts[i] = count;

        if (baseline) {
            continue;
        }

        if (std::abs(delta) > maxEncoderStepsPerReport) {
            unverifiedCountBalance[i] = 0;
            unverifiedPulseCount[i] = 0;
            encoderQuietReports[i] = 0;
            continue;
        }

        if (encoderCountsVerified[i]) {
            uint16_t button = delta > 0 ? encoder.increaseButton : encoder.decreaseButton;
            std::deque<uint16_t> &clicks = pendingEncoderClicks[i];
            for (int step = 0; step < std::abs(delta) && clicks.size() < maxPendingEncoderClicks; ++step) {
                clicks.push_back(button);
            }
            continue;
        }

        bool increaseHeld = buttonBit(buttonsLo, buttonsHi, encoder.increaseButton);
        bool decreaseHeld = buttonBit(buttonsLo, buttonsHi, encoder.decreaseButton);
        int pulses = (increaseHeld && !buttonBit(lastButtonStateLo, lastButtonStateHi, encoder.increaseButton) ? 1 : 0) -
                     (decreaseHeld && !buttonBit(lastButtonStateLo, lastButtonStateHi, encoder.decreaseButton) ? 1 : 0);

        unverifiedCountBalance[i] += delta - pulses;
        unverifiedPulseCount[i] += std::abs(pulses);

        if (delta != 0 || increaseHeld || decreaseHeld) {
            encoderQuietReports[i] = 0;
            continue;
        }

        if (++encoderQuietReports[i] != encoderVerificationQuietReports) {
            continue;
        }

        if (unverifiedCountBalance[i] != 0) {
            unverifiedCountBalance[i] = 0;
            unverifiedPulseCount[i] = 0;
        } else if (unverifiedPulseCount[i] >= encoderVerificationPulses) {
            encoderCountsVerified[i] = true;
        }
    }
}

void ProductFCUEfis::releasePendingEncoderClicks() {
    for (std::deque<uint16_t> &clicks : pendingEncoderClicks) {
        if (clicks.empty()) {
            continue;
        }

        uint16_t button = clicks.front();
        clicks.pop_front();
        handleButton(button, true);
        handleButton(button, false);
    }
}

void ProductFCUEfis::clearPendingEncoderClicks() {
    for (std::deque<uint16_t> &clicks : pendingEncoderClicks) {
        clicks.clear();
    }
}

bool ProductFCUEfis::isCountedEncoderButton(uint16_t hardwareButtonIndex) const {
    for (int i = 0; i < EncoderCount; ++i) {
        if (encoderCountsVerified[i] && (countedEncoders[i].decreaseButton == hardwareButtonIndex || countedEncoders[i].increaseButton == hardwareButtonIndex)) {
            return true;
        }
    }

    return false;
}

void ProductFCUEfis::didReceiveData(int reportId, uint8_t *report, int reportLength) {
    if (!connected || !profile || !report || reportLength <= 0) {
        encoderCountsValid = false;
        clearPendingEncoderClicks();
        return;
    }

    if (reportId != 1 || reportLength < 13) {
        return;
    }

    uint64_t buttonsLo = 0;
    uint32_t buttonsHi = 0;
    for (int i = 0; i < 8 && i + 1 < reportLength; ++i) {
        buttonsLo |= ((uint64_t) report[i + 1]) << (8 * i);
    }
    for (int i = 0; i < 4 && i + 9 < reportLength; ++i) {
        buttonsHi |= ((uint32_t) report[i + 9]) << (8 * i);
    }

    processEncoderCounts(report, reportLength, buttonsLo, buttonsHi);

    if (buttonsLo == lastButtonStateLo && buttonsHi == lastButtonStateHi) {
        return;
    }

    lastButtonStateLo = buttonsLo;
    lastButtonStateHi = buttonsHi;

#if APL
    return;
#endif

    // Process FCU buttons (bytes 1-4 = buttons 0-31)
    for (int byteIndex = 1; byteIndex <= 4 && byteIndex < reportLength; byteIndex++) {
        uint8_t buttonByte = report[byteIndex];

        for (int bitIndex = 0; bitIndex < 8; bitIndex++) {
            int hardwareButtonIndex = (byteIndex - 1) * 8 + bitIndex; // Subtract 1 to start at button 0
            bool pressed = (buttonByte & (1 << bitIndex)) != 0;
            didReceiveButton(hardwareButtonIndex, pressed);
        }
    }

    // Process EFIS-R buttons (bytes 9-12 = buttons 32-63)
    for (int byteIndex = 9; byteIndex <= 12 && byteIndex < reportLength; byteIndex++) {
        uint8_t buttonByte = report[byteIndex];

        for (int bitIndex = 0; bitIndex < 8; bitIndex++) {
            int hardwareButtonIndex = 64 + (byteIndex - 9) * 8 + bitIndex; // EFIS-R starts at button 64
            bool pressed = (buttonByte & (1 << bitIndex)) != 0;
            didReceiveButton(hardwareButtonIndex, pressed);
        }
    }

    // Process EFIS-L buttons (bytes 5-8 = buttons 64-95)
    for (int byteIndex = 5; byteIndex <= 8 && byteIndex < reportLength; byteIndex++) {
        uint8_t buttonByte = report[byteIndex];

        for (int bitIndex = 0; bitIndex < 8; bitIndex++) {
            int hardwareButtonIndex = 32 + (byteIndex - 5) * 8 + bitIndex; // EFIS-L starts at button 32
            bool pressed = (buttonByte & (1 << bitIndex)) != 0;
            didReceiveButton(hardwareButtonIndex, pressed);
        }
    }
}

void ProductFCUEfis::didReceiveButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count) {
    handleButton(hardwareButtonIndex, pressed && !isCountedEncoderButton(hardwareButtonIndex), count);
}

void ProductFCUEfis::handleButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count) {
    USBDevice::didReceiveButton(hardwareButtonIndex, pressed, count);

    if (!connected || !profile) {
        return;
    }

    if (isButtonHandledByXPlane(hardwareButtonIndex)) {
        return;
    }

    auto &buttons = profile->buttonDefs();
    auto it = buttons.find(hardwareButtonIndex);
    if (it == buttons.end()) {
        return;
    }

    const FCUEfisButtonDef *buttonDef = &it->second;

    if (buttonDef->dataref.empty()) {
        return;
    }

    bool pressedButtonIndexExists = pressedButtonIndices.find(hardwareButtonIndex) != pressedButtonIndices.end();
    if (pressed && !pressedButtonIndexExists) {
        pressedButtonIndices.insert(hardwareButtonIndex);
        profile->buttonPressed(buttonDef, xplm_CommandBegin);
    } else if (pressed && pressedButtonIndexExists) {
        profile->buttonPressed(buttonDef, xplm_CommandContinue);
    } else if (!pressed && pressedButtonIndexExists) {
        pressedButtonIndices.erase(hardwareButtonIndex);
        profile->buttonPressed(buttonDef, xplm_CommandEnd);
    }
}
