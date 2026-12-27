#include "product-fmc.h"

#include "appstate.h"
#include "config.h"
#include "dataref.h"
#include "plugins-menu.h"
#include "profiles/a220-fmc-profile.h"
#include "profiles/aerobask-phenom-fmc-profile.h"
#include "profiles/akd-glf650-fmc-profile.h"
#include "profiles/assp-a300-fmc-profile.h"
#include "profiles/bae146-fmc-profile.h"
#include "profiles/c525-fmc-profile.h"
#include "profiles/dwsim-atr72-fmc-profile.h"
#include "profiles/ff350-fmc-profile.h"
#include "profiles/ffa320-fmc-profile.h"
#include "profiles/ff767-fmc-profile.h"
#include "profiles/ff777-fmc-profile.h"
#include "profiles/felis-742-fmc-profile.h"
#include "profiles/felis742-ltn-fmc-profile.h"
#include "profiles/fjs732-fmc-profile.h"
#include "profiles/fps748-fmc-profile.h"
#include "profiles/ixeg733-fmc-profile.h"
#include "profiles/jar330-fmc-profile.h"
#include "profiles/laminar-a333-fmc-profile.h"
#include "profiles/laminar-citx-fmc-profile.h"
#include "profiles/magknight787-fmc-profile.h"
#include "profiles/aerobask-falcon8x-fmc-profile.h"
#include "profiles/pa28-fmc-profile.h"
#include "profiles/q4xp-fmc-profile.h"
#include "profiles/rotatemd11-fmc-profile.h"
#include "profiles/sparky744-fmc-profile.h"
#include "profiles/stratosphere77w-fmc-profile.h"
#include "profiles/cl650-fmc-profile.h"
#include "profiles/toliss-fmc-profile.h"
#include "profiles/tu-154-ce-fmc-profile.h"
#include "profiles/xcrafts-ejets-fmc-profile.h"
#include "profiles/fps-ejets-fmc-profile.h"
#include "profiles/xcrafts-erj-fmc-profile.h"
#include "profiles/zibo-fmc-profile.h"
#include "usbcontroller.h"

#include <algorithm>
#include <chrono>
#include <iterator>
#include <thread>
#include <XPLMProcessing.h>

ProductFMC::ProductFMC(HIDDeviceHandle hidDevice, uint16_t vendorId, uint16_t productId, std::string vendorName, std::string productName, FMCHardwareType hardwareType, FMCDeviceVariant variant, unsigned char identifierByte) : USBDevice(hidDevice, vendorId, productId, vendorName, productName), hardwareType(hardwareType), identifierByte(identifierByte), deviceVariant(variant) {
    profile = nullptr;
    page = std::vector<std::vector<char>>(ProductFMC::PageLines, std::vector<char>(ProductFMC::PageBytesPerLine, ' '));
    lastUpdateCycle = 0;
    lastUncachedCount = -1;
    lastButtonStateLo = 0;
    lastButtonStateHi = 0;
    menuItemId = -1;
    fontsMenuItemId = -1;

    pressedButtonIndices = {};

    connect();

#ifdef DEBUG
    Dataref::getInstance()->createCommand(
        PRODUCT_NAME "/debug/reload_active_font", "Reloads the active font on the FMC", [this](XPLMCommandPhase inPhase) {
            if (inPhase != xplm_CommandBegin) {
                return;
            }

            std::string fontFile = AppState::getInstance()->readPreference("FMCFont", "default");
            Logger::getInstance()->info("Reloading active font (\"%s\") on FMC...\n", fontFile.c_str());

            setFont(preferredFontVariant, true);
            updatePage(true);
        });
#endif
}

ProductFMC::~ProductFMC() {
    AppState::getInstance()->cancelTasksForOwner(this);
    blackout();
    if (fontsMenuItemId >= 0) {
        PluginsMenu::getInstance()->removeItem(fontsMenuItemId);
        fontsMenuItemId = -1;
    }
    if (menuItemId >= 0) {
        PluginsMenu::getInstance()->removeItem(menuItemId);
    }
    unloadProfile();
}

void ProductFMC::setProfileForCurrentAircraft() {
    if (JAR330FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new JAR330FMCProfile(this);
        profileReady = true;
    } else if (FF350FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FF350FMCProfile(this);
        profileReady = true;
    } else if (FFA320FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FFA320FMCProfile(this);
        profileReady = true;
    } else if (TolissFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new TolissFMCProfile(this);
        profileReady = true;
    } else if (CL650FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new CL650FMCProfile(this);
        profileReady = true;
    } else if (Q4XPFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Q4XPFMCProfile(this);
        profileReady = true;
    } else if (C525FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new C525FMCProfile(this);
        profileReady = true;
    } else if (FJS732FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FJS732FMCProfile(this);
        profileReady = true;
    } else if (LaminarA333FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new LaminarA333FMCProfile(this);
        profileReady = true;
    } else if (LaminarCitXFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new LaminarCitXFMCProfile(this);
        profileReady = true;
    } else if (XCraftsEjetsFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new XCraftsEjetsFMCProfile(this);
        profileReady = true;
    } else if (FPSEjetsFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FPSEjetsFMCProfile(this);
        profileReady = true;
    } else if (XCraftsErjFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new XCraftsErjFMCProfile(this);
        profileReady = true;
    } else if (ZiboFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new ZiboFMCProfile(this);
        profileReady = true;
    } else if (RotateMD11FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new RotateMD11FMCProfile(this);
        profileReady = true;
    } else if (FlightFactor767FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FlightFactor767FMCProfile(this);
        profileReady = true;
    } else if (Strato77WFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Strato77WFMCProfile(this);
        profileReady = true;
    } else if (FlightFactor777FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FlightFactor777FMCProfile(this);
        profileReady = true;
    } else if (FPS748FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new FPS748FMCProfile(this);
        profileReady = true;
    } else if (BAE146FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new BAE146FMCProfile(this);
        profileReady = true;
    } else if (SparkyB744FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new SparkyB744FMCProfile(this);
        profileReady = true;
    } else if (Felis742FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Felis742FMCProfile(this);
        profileReady = true;
    } else if (IXEG733FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new IXEG733FMCProfile(this);
        profileReady = true;
    } else if (PA28FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new PA28FMCProfile(this);
        profileReady = true;
    } else if (A220FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new A220FMCProfile(this);
        profileReady = true;
    } else if (Felis742LTNFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Felis742LTNFMCProfile(this);
        profileReady = true;
    } else if (Magknight787FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Magknight787FMCProfile(this);
        profileReady = true;
    } else if (Tu154CEFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new Tu154CEFMCProfile(this);
        profileReady = true;
    } else if (AerobaskPhenomFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new AerobaskPhenomFMCProfile(this);
        profileReady = true;
    } else if (DWSimATR72FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new DWSimATR72FMCProfile(this);
        profileReady = true;
    } else if (AerobaskFalcon8XFMCProfile::IsEligible()) {
        clearDisplay();
        profile = new AerobaskFalcon8XFMCProfile(this);
        profileReady = true;
    } else if (ASSPA300FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new ASSPA300FMCProfile(this);
        profileReady = true;
    } else if (AKDGLF650FMCProfile::IsEligible()) {
        clearDisplay();
        profile = new AKDGLF650FMCProfile(this);
        profileReady = true;
    } else {
        profile = nullptr;
        profileReady = false;
    }
}

const char *ProductFMC::classIdentifier() {
    if (hardwareType == FMCHardwareType::HARDWARE_MCDU) {
        return "FMC (MCDU)";
    } else if (hardwareType == FMCHardwareType::HARDWARE_PFP3N) {
        return "FMC (PFP3N)";
    } else if (hardwareType == FMCHardwareType::HARDWARE_PFP4) {
        return "FMC (PFP4)";
    } else if (hardwareType == FMCHardwareType::HARDWARE_PFP7) {
        return "FMC (PFP7)";
    }

    return "FMC (unknown hardware)";
}

const char *ProductFMC::activeProfileName() const {
    return profile ? typeid(*profile).name() : "none";
}

bool ProductFMC::connect() {
    if (USBDevice::connect()) {
        // A freshly enumerated device is back on its factory font, so nothing we
        // uploaded before survives; the next setFont must not be skipped.
        uploadedFontKey = {};
        displayAckPending = false;
        deferredTextPage.clear();
        pendingFontPackets.clear();
        pendingFontFinish = false;
        drawingPageActive = false;
        drawStream.clear();
        drawFillColorKnown = false;

        uint8_t col_bg[] = {0x00, 0x00, 0x00};

        writeData({0xf0, 0x0, 0x1, 0x38, identifierByte, 0xbb, 0x0, 0x0, 0x1e, 0x1, 0x0, 0x0, 0xc4, 0x24, 0xa, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x18, 0x1, 0x0, 0x0, 0xc4, 0x24, 0xa, 0x0, 0x0, 0x8, 0x0, 0x0, 0x0, 0x34, 0x0, 0x18, 0x0, 0xe, 0x0, 0x18, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0xc4, 0x24, 0xa, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x2, 0x38, 0x0, 0x0, 0x0, 0x1, 0x0, 0x5, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0xc4, 0x24, 0xa, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x1, 0x0, 0x6, 0x0, 0x0, 0x0, 0x3, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x3, 0x38, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x0, 0x0, 0xff, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0xa5, 0xff, 0xff, 0x5, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x4, 0x38, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0xff, 0xff, 0xff, 0xff, 0x6, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0xff, 0xff, 0x0, 0xff, 0x7, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x5, 0x38, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x3d, 0xff, 0x0, 0xff, 0x8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0xff, 0x63, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x6, 0x38, 0xff, 0xff, 0x9, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x0, 0x0, 0xff, 0xff, 0xa, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x7, 0x38, 0x0, 0x0, 0x2, 0x0, 0x0, 0xff, 0xff, 0xff, 0xb, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x42, 0x5c, 0x61, 0xff, 0xc, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x8, 0x38, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x77, 0x77, 0x77, 0xff, 0xd, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x2, 0x0, 0x5e, 0x73, 0x79, 0xff, 0xe, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x9, 0x38, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, col_bg[0], col_bg[1], col_bg[2], 0xff, 0xf, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x0, 0xa5, 0xff, 0xff, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xa, 0x38, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0xff, 0xff, 0xff, 0xff, 0x11, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0xff, 0xff, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xb, 0x38, 0xff, 0x12, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x3d, 0xff, 0x0, 0xff, 0x13, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xc, 0x38, 0x0, 0x3, 0x0, 0xff, 0x63, 0xff, 0xff, 0x14, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x0, 0x0, 0xff, 0xff, 0x15, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xd, 0x38, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x0, 0xff, 0xff, 0xff, 0x16, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x42, 0x5c, 0x61, 0xff, 0x17, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xe, 0x38, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x77, 0x77, 0x77, 0xff, 0x18, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x3, 0x0, 0x5e, 0x73, 0x79, 0xff, 0x19, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0xf, 0x38, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x4, 0x0, 0x0, 0x0, 0x0, 0x0, 0x1a, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x4, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x10, 0x38, 0x1b, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x19, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0xe, 0x0, 0x0, 0x0, 0x4, 0x0, 0x2, 0x0, 0x0, 0x0, 0x1c, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, identifierByte, 0xbb, 0x0, 0x0, 0x1a, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});
        writeData({0xf0, 0x0, 0x11, 0x12, 0x2, identifierByte, 0xbb, 0x0, 0x0, 0x1c, 0x1, 0x0, 0x0, 0x76, 0x72, 0x19, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0});

        setLedBrightness(FMCLed::BACKLIGHT, 128);
        setLedBrightness(FMCLed::SCREEN_BACKLIGHT, 128);
        setLedBrightness(FMCLed::OVERALL_LEDS_BRIGHTNESS, 255);
        setAllLedsEnabled(false);
        showBackground(FMCBackgroundVariant::WINCTRL_LOGO);

        setLedBrightness(FMCLed::MCDU_FAIL, 1);
        setLedBrightness(FMCLed::PFP_FAIL, 1);

        std::vector<MenuItem> menuItems = {
            PluginsMenu::deviceEnabledItem(productId),
            MenuItem::Separator(),
            {.name = "Identify", .content = [this](int menuId) {
                 setLedBrightness(FMCLed::OVERALL_LEDS_BRIGHTNESS, 255);
                 setAllLedsEnabled(true);
                 AppState::getInstance()->executeAfter(2000, this, [this]() {
                     setAllLedsEnabled(false);
                 });
             }},
            backlight.menuItem([this]() {
                setLedBrightness(FMCLed::BACKLIGHT, backlight.requested(0));
            }),
        };

        // For now, disable side switching on the PFP since it seems to cause
        // the device to reboot as a MCDU in some cases.
        // The sniffed packets are from an MCDU, which is probably why.
        if (hardwareType == FMCHardwareType::HARDWARE_MCDU) {
            menuItems.push_back(
                {.name = "Device variant", .content = std::vector<MenuItem>{
                                               {.name = "Captain", .checked = deviceVariant == FMCDeviceVariant::VARIANT_CAPTAIN, .content = [this](int menuId) {
                                                    setDeviceVariant(FMCDeviceVariant::VARIANT_CAPTAIN);
                                                }},
                                               {.name = "First officer", .checked = deviceVariant == FMCDeviceVariant::VARIANT_FIRSTOFFICER, .content = [this](int menuId) {
                                                    setDeviceVariant(FMCDeviceVariant::VARIANT_FIRSTOFFICER);
                                                }},
                                               {.name = "Observer", .checked = deviceVariant == FMCDeviceVariant::VARIANT_OBSERVER, .content = [this](int menuId) {
                                                    setDeviceVariant(FMCDeviceVariant::VARIANT_OBSERVER);
                                                }},
                                           }});
        }

        menuItemId = PluginsMenu::getInstance()->addItem(classIdentifier(), menuItems);
        reloadFontsMenu();

        if (!profile) {
            setProfileForCurrentAircraft();
        }

        return true;
    }

    return false;
}

void ProductFMC::blackout() {
    backlight.release();
    setLedBrightness(FMCLed::BACKLIGHT, 0);
    setLedBrightness(FMCLed::SCREEN_BACKLIGHT, 0);
    setAllLedsEnabled(false);

    // Runs right before disconnect: a page deferred behind the handshake would never be sent.
    pendingFontPackets.clear();
    pendingFontFinish = false;
    waitForDisplayGate();
    clearDisplay();
}

void ProductFMC::unloadProfile() {
    profileReady = false;

    if (!profile) {
        return;
    }

    delete profile;
    profile = nullptr;
}

void ProductFMC::update() {
    if (!connected) {
        return;
    }

    // Also without a profile: the handshake reply and a deferred page (e.g. the
    // clearDisplay before a profile loads) must still be handled.
    USBDevice::update();
    serviceDisplay();

    if (!profile) {
        if (shouldRetryProfileMatch()) {
            setProfileForCurrentAircraft();
        }
        return;
    }

    if (++displayUpdateFrameCounter >= std::max(getDisplayUpdateFrameInterval(), 4)) {
        displayUpdateFrameCounter = 0;
        updatePage();
    }
}

void ProductFMC::didReceiveData(int reportId, uint8_t *report, int reportLength) {
    if (!connected || !report || reportLength <= 0) {
        return;
    }

    if (reportId == 0xf0) {
        if (isDisplayAck(report, reportLength)) {
            displayAckPending = false;
        }
        return;
    }

    if (!profile || reportId != 1 || reportLength < 13) {
        return;
    }

    uint64_t buttonsLo = 0;
    uint32_t buttonsHi = 0;
    for (int i = 0; i < 8; ++i) {
        buttonsLo |= ((uint64_t) report[i + 1]) << (8 * i);
    }
    for (int i = 0; i < 4; ++i) {
        buttonsHi |= ((uint32_t) report[i + 9]) << (8 * i);
    }

    if (buttonsLo == lastButtonStateLo && buttonsHi == lastButtonStateHi) {
        return;
    }

    lastButtonStateLo = buttonsLo;
    lastButtonStateHi = buttonsHi;

    for (int i = 0; i < 96; ++i) {
        bool pressed;

        if (i < 64) {
            pressed = (buttonsLo >> i) & 1;
        } else {
            pressed = (buttonsHi >> (i - 64)) & 1;
        }

        didReceiveButton(i, pressed);
    }
}

void ProductFMC::didReceiveButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count) {
    USBDevice::didReceiveButton(hardwareButtonIndex, pressed, count);

    if (!connected || !profile) {
        return;
    }

    if (isButtonHandledByXPlane(hardwareButtonIndex)) {
        return;
    }

    bool pressedButtonIndexExists = pressedButtonIndices.find(hardwareButtonIndex) != pressedButtonIndices.end();
    XPLMCommandPhase command = -1;
    if (pressed && !pressedButtonIndexExists) {
        command = xplm_CommandBegin;
    } else if (pressed && pressedButtonIndexExists) {
        command = xplm_CommandContinue;
    } else if (!pressed && pressedButtonIndexExists) {
        command = xplm_CommandEnd;
    }

    if (command < 0) {
        return;
    }

    if (command == xplm_CommandBegin) {
        pressedButtonIndices.insert(hardwareButtonIndex);
    }

    FMCKey key = FMCHardwareMapping::ButtonIdentifierForIndex(hardwareType, hardwareButtonIndex);
    if (key == FMCKey::INVALID_UNKNOWN) {
        // For reference, we often get: [WINCTRL] Received unknown key from hardwareType 1 - hardwareButtonIndex: 207
        Logger::getInstance()->debug("Received unknown key from hardwareType %i - hardwareButtonIndex: %i\n", (int) hardwareType, hardwareButtonIndex);
        return;
    }

    const auto &buttonKeyMap = profile->buttonKeyMap();
    auto it = buttonKeyMap.find(key);
    if (it != buttonKeyMap.end()) {
        profile->buttonPressed(it->second, command);
    }

    if (command == xplm_CommandEnd) {
        pressedButtonIndices.erase(hardwareButtonIndex);
    }
}

void ProductFMC::updatePage(bool forceUpdate) {
    if (!connected || !profile) {
        return;
    }

    // Previous page still rendering. lastUpdateCycle is untouched, so dataref
    // changes are picked up on the next call; only a forced update must be kept.
    if (!displayReady()) {
        pendingForcedPageUpdate = pendingForcedPageUpdate || forceUpdate;
        return;
    }
    forceUpdate = forceUpdate || pendingForcedPageUpdate;
    pendingForcedPageUpdate = false;

    auto datarefManager = Dataref::getInstance();
    bool shouldUpdate = forceUpdate;

    datarefManager->pollDisplayDatarefs(profile->displayDatarefs());

    int uncachedCount = 0;

    for (const std::string &dataref : profile->displayDatarefs()) {
        int lastUpdate = datarefManager->getCachedLastUpdate(dataref.c_str());
        if (!lastUpdate) {
            uncachedCount++;
        }

        if (!lastUpdateCycle || lastUpdate > lastUpdateCycle) {
            shouldUpdate = true;
        }
    }

    // A ref with no cache entry is never polled, so it can never report a change.
    // That is the state after clearCache() on an aircraft switch, until the
    // profile's own getCached() calls put the entries back, and without a repaint
    // to run those calls the page stays blank forever. Refs still missing after a
    // repaint are ones the profile never reads (e.g. listed but undrawn lines), so
    // only keep repainting while each repaint changes how many are missing.
    // Repainting until all of them were there flooded the MCDU-32 off the bus.
    if (uncachedCount > 0 && uncachedCount != lastUncachedCount) {
        shouldUpdate = true;
    }
    lastUncachedCount = uncachedCount;

    if (shouldUpdate) {
        profile->updatePage(page);
        lastUpdateCycle = XPLMGetCycleNumber();
        draw();
    }
}

void ProductFMC::draw(const std::vector<std::vector<char>> *pagePtr) {
    if (!connected || !profile) {
        return;
    }

    const auto &p = pagePtr ? *pagePtr : page;
    if (!drawStream.empty()) {
        sendDrawingPage(p);
        return;
    }

    std::vector<uint8_t> buf;

    for (int i = 0; i < ProductFMC::PageLines; ++i) {
        for (int j = 0; j < ProductFMC::PageCharsPerLine; ++j) {
            char color = p[i][j * ProductFMC::PageBytesPerChar];
            bool fontSmall = p[i][j * ProductFMC::PageBytesPerChar + 1];
            auto [dataLow, dataHigh] = dataFromColFont(color, fontSmall);
            buf.push_back(dataLow);
            buf.push_back(dataHigh);

            char val = p[i][j * ProductFMC::PageBytesPerChar + ProductFMC::PageBytesPerChar - 1];
            profile->mapCharacter(&buf, val, fontSmall);
        }
    }

    sendTextPage(std::move(buf));
}

void ProductFMC::sendTextPage(std::vector<uint8_t> cells) {
    if (!displayReady()) {
        deferredTextPage = std::move(cells);
        return;
    }
    deferredTextPage.clear();
    drawingPageActive = false;

    writeTextReports(cells);
    sendDisplaySync();
}

void ProductFMC::writeTextReports(const std::vector<uint8_t> &cells) {
    for (size_t offset = 0; offset < cells.size(); offset += 63) {
        size_t length = std::min<size_t>(63, cells.size() - offset);
        std::vector<uint8_t> usbBuf(64, 0);
        usbBuf[0] = 0xf2;
        std::copy(cells.begin() + offset, cells.begin() + offset + length, usbBuf.begin() + 1);
        writeData(usbBuf);
    }
}

void ProductFMC::appendArgbBlock(std::vector<uint8_t> &stream, uint16_t fid, uint32_t argb) {
    const uint8_t colour[] = {(uint8_t) (argb >> 24), (uint8_t) (argb >> 16), (uint8_t) (argb >> 8), (uint8_t) argb};
    appendCommandBlock(stream, fid, colour, sizeof(colour), false);
}

void ProductFMC::appendFillBlock(std::vector<uint8_t> &stream, uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    const uint8_t rect[] = {(uint8_t) x, (uint8_t) (x >> 8), (uint8_t) y, (uint8_t) (y >> 8), (uint8_t) w, (uint8_t) (w >> 8), (uint8_t) h, (uint8_t) (h >> 8)};
    appendCommandBlock(stream, 0x110, rect, sizeof(rect), false);
}

void ProductFMC::sendDrawingPage(const std::vector<std::vector<char>> &p) {
    static constexpr uint32_t FormatColours[] = {0xff000000, 0xffffa500, 0xffffffff, 0xff00ffff, 0xff00ff3d, 0xffff63ff, 0xffff0000, 0xffffff00, 0xff615c42, 0xff777777, 0xff79735e};
    static constexpr int FormatColourCount = sizeof(FormatColours) / sizeof(FormatColours[0]);
    static constexpr uint32_t LargeFontId = 5;
    static constexpr uint32_t SmallFontId = 6;

    const FMCScreenLayout layout = FMCHardwareMapping::ScreenLayoutForHardware(hardwareType);
    const uint16_t left = 36 + layout.x;
    const uint16_t top = 20 + layout.y;

    std::vector<uint8_t> stream;
    appendArgbBlock(stream, 0x112, FormatColours[0]);
    appendFillBlock(stream, 0, 0, ScreenWidth, ScreenHeight);

    for (int i = 0; i < ProductFMC::PageLines; ++i) {
        int column = 0;
        while (column < ProductFMC::PageCharsPerLine) {
            const int start = column;
            int format = -1;
            bool onlySpaces = true;
            std::vector<uint8_t> text;

            for (; column < ProductFMC::PageCharsPerLine; ++column) {
                char color = p[i][column * ProductFMC::PageBytesPerChar];
                bool fontSmall = p[i][column * ProductFMC::PageBytesPerChar + 1];
                auto [dataLow, dataHigh] = dataFromColFont(color, fontSmall);
                int cellFormat = dataLow | (dataHigh << 8);
                if (format >= 0 && cellFormat != format) {
                    break;
                }
                format = cellFormat;

                char val = p[i][column * ProductFMC::PageBytesPerChar + ProductFMC::PageBytesPerChar - 1];
                std::vector<uint8_t> glyph;
                profile->mapCharacter(&glyph, val, fontSmall);
                glyph.erase(std::remove(glyph.begin(), glyph.end(), 0), glyph.end());
                if (glyph.empty()) {
                    glyph.push_back(' ');
                }
                onlySpaces = onlySpaces && glyph.size() == 1 && glyph[0] == ' ';
                text.insert(text.end(), glyph.begin(), glyph.end());
            }

            const bool small = format / 363 == 1;
            const int textColour = std::min((format % 363) / 33, FormatColourCount - 1);
            const int backColour = std::min((format % 33) / 3, FormatColourCount - 1);
            const uint16_t x = left + start * layout.characterWidth;
            const uint16_t y = top + i * layout.characterHeight;

            if (backColour != 0) {
                appendArgbBlock(stream, 0x112, FormatColours[backColour]);
                appendFillBlock(stream, x, y, (column - start) * layout.characterWidth, layout.characterHeight);
            }

            if (onlySpaces) {
                continue;
            }

            const uint32_t fontId = small ? SmallFontId : LargeFontId;
            const uint8_t font[] = {(uint8_t) fontId, (uint8_t) (fontId >> 8), (uint8_t) (fontId >> 16), (uint8_t) (fontId >> 24)};
            appendCommandBlock(stream, 0x111, font, sizeof(font), false);
            appendArgbBlock(stream, 0x112, FormatColours[textColour]);
            appendArgbBlock(stream, 0x113, FormatColours[backColour]);

            std::vector<uint8_t> data = {(uint8_t) x, (uint8_t) (x >> 8), (uint8_t) y, (uint8_t) (y >> 8)};
            data.insert(data.end(), text.begin(), text.end());
            data.push_back(0x00);
            appendCommandBlock(stream, 0x114, data.data(), (uint32_t) data.size(), false);
        }
    }

    stream.insert(stream.end(), drawStream.begin(), drawStream.end());
    drawStream.clear();
    drawFillColorKnown = false;
    appendCommandBlock(stream, 0x103, nullptr, 0, true);

    if (!drawingPageActive) {
        std::vector<uint8_t> blank;
        blank.reserve(ProductFMC::PageLines * ProductFMC::PageCharsPerLine * 3);
        for (unsigned int i = 0; i < ProductFMC::PageLines * ProductFMC::PageCharsPerLine; ++i) {
            blank.insert(blank.end(), {0x42, 0x00, ' '});
        }
        writeTextReports(blank);
        drawingPageActive = true;
    }

    sendCommandStream(stream);
    expectDisplayAck(0x103);
}

void ProductFMC::sendDisplaySync() {
    // getCDUScreenLogicVersion, acked: answered once everything sent before it is done.
    std::vector<uint8_t> sync;
    appendCommandBlock(sync, 0x11b, nullptr, 0, true);
    sendCommandStream(sync);
    expectDisplayAck(0x11b);
}

void ProductFMC::fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t r, uint8_t g, uint8_t b) {
    if (w == 0 || h == 0 || x >= ScreenWidth || y >= ScreenHeight) {
        return;
    }
    w = std::min<uint16_t>(w, ScreenWidth - x);
    h = std::min<uint16_t>(h, ScreenHeight - y);

    uint32_t argb = 0xff000000u | (r << 16) | (g << 8) | b;
    if (!drawFillColorKnown || argb != drawFillColor) {
        // Fill colour (0x112), bytes A,R,G,B.
        const uint8_t colour[] = {0xff, r, g, b};
        appendCommandBlock(drawStream, 0x112, colour, sizeof(colour), false);
        drawFillColor = argb;
        drawFillColorKnown = true;
    }

    // lcdFillRect (0x110): x, y, w, h as LE uint16.
    const uint8_t rect[] = {(uint8_t) x, (uint8_t) (x >> 8), (uint8_t) y, (uint8_t) (y >> 8), (uint8_t) w, (uint8_t) (w >> 8), (uint8_t) h, (uint8_t) (h >> 8)};
    appendCommandBlock(drawStream, 0x110, rect, sizeof(rect), false);
}

bool ProductFMC::presentDrawing() {
    if (drawStream.empty()) {
        return true;
    }
    if (!displayReady()) {
        return false;
    }

    // refreshLCD (0x103), acked: answered once the back buffer is on screen.
    appendCommandBlock(drawStream, 0x103, nullptr, 0, true);
    sendCommandStream(drawStream);
    drawStream.clear();
    drawFillColorKnown = false;
    expectDisplayAck(0x103);
    return true;
}

void ProductFMC::appendCommandBlock(std::vector<uint8_t> &stream, uint16_t fid, const uint8_t *data, uint32_t length, bool respond) {
    // <id> bb 00 00 <fid u16> 00 00 <token:4> <isRespon> <len u32> <data>; token copied from SimAppPro captures.
    const uint8_t header[] = {identifierByte, 0xbb, 0x00, 0x00, (uint8_t) fid, (uint8_t) (fid >> 8), 0x00, 0x00, 0x76, 0x72, 0x19, 0x00, (uint8_t) (respond ? 1 : 0), (uint8_t) length, (uint8_t) (length >> 8), (uint8_t) (length >> 16), (uint8_t) (length >> 24)};
    stream.insert(stream.end(), std::begin(header), std::end(header));
    if (data && length) {
        stream.insert(stream.end(), data, data + length);
    }
}

void ProductFMC::sendCommandStream(const std::vector<uint8_t> &stream) {
    // 0xF0 reports carry up to 60 stream bytes each; blocks may span reports.
    uint8_t seq = 1;
    for (size_t offset = 0; offset < stream.size(); offset += 60) {
        size_t length = std::min<size_t>(60, stream.size() - offset);
        std::vector<uint8_t> usbBuf(64, 0);
        usbBuf[0] = 0xf0;
        usbBuf[1] = 0x00;
        usbBuf[2] = seq++;
        usbBuf[3] = (uint8_t) length;
        std::copy(stream.begin() + offset, stream.begin() + offset + length, usbBuf.begin() + 4);
        writeData(usbBuf);
    }
}

void ProductFMC::expectDisplayAck(uint16_t fid) {
    displayAckPending = true;
    displayAckFid = fid;
    displayAckSentAt = std::chrono::steady_clock::now();
    // Packets drain at ~1 per ms, so a backlog ahead of the request (font upload, big drawing) extends the wait.
    displayAckTimeout = std::chrono::milliseconds(150 + getWriteQueueSize());
}

bool ProductFMC::displayGateOpen() {
    if (!displayAckPending) {
        return true;
    }

    if (std::chrono::steady_clock::now() - displayAckSentAt < displayAckTimeout) {
        return false;
    }

    displayAckPending = false;
    displayAckTimeouts++;
    Logger::getInstance()->debug("%s: no display handshake reply (0x%03x) within %lld ms (%d timeouts)\n", productName.c_str(), displayAckFid, (long long) displayAckTimeout.count(), displayAckTimeouts);
    return true;
}

bool ProductFMC::displayReady() {
    return pendingFontPackets.empty() && !pendingFontFinish && displayGateOpen();
}

void ProductFMC::serviceDisplay() {
    if (!displayGateOpen()) {
        return;
    }

    if (!pendingFontPackets.empty()) {
        for (auto &packet : pendingFontPackets) {
            writeData(packet);
        }
        pendingFontPackets.clear();
        pendingFontFinish = true;
        sendDisplaySync();
        return;
    }

    if (pendingFontFinish) {
        pendingFontFinish = false;
        showBackground(FMCBackgroundVariant::BLACK);
        setScreenPosition(pendingScreenX, pendingScreenY);

        std::map<uint8_t, uint8_t> brightnessToRestore = std::move(lastLedBrightness);
        lastLedBrightness.clear();
        for (const auto &[led, brightness] : brightnessToRestore) {
            setLedBrightness(static_cast<FMCLed>(led), brightness);
        }
        sendDisplaySync();
        return;
    }

    if (!deferredTextPage.empty()) {
        std::vector<uint8_t> cells = std::move(deferredTextPage);
        deferredTextPage.clear();
        sendTextPage(std::move(cells));
        return;
    }

    if (hasPendingDrawing()) {
        presentDrawing();
    }
}

void ProductFMC::queueFontUpload(std::vector<std::vector<unsigned char>> font, unsigned char x, unsigned char y) {
    Font::RemoveCommandBlocks(font, 0x11d);
    pendingFontPackets = std::move(font);
    pendingFontFinish = false;
    pendingScreenX = x;
    pendingScreenY = y;
    lastUpdateCycle = 0;
    serviceDisplay();
}

void ProductFMC::waitForDisplayGate() {
    auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
    while (!displayGateOpen() && std::chrono::steady_clock::now() < deadline) {
        USBDevice::update();
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

bool ProductFMC::isDisplayAck(const uint8_t *report, int reportLength) const {
    // f0 00 <seq> <len> <id> cb 00 00 <fid u16> ...: replies use cb where requests use bb.
    return reportLength >= 10 && report[1] == 0x00 && report[4] == identifierByte && report[5] == 0xcb && report[8] == (uint8_t) displayAckFid && report[9] == (uint8_t) (displayAckFid >> 8);
}

std::pair<uint8_t, uint8_t> ProductFMC::dataFromColFont(char color, bool fontSmall) {
    if (!profile) {
        return {0x42, 0x00}; // Default white
    }

    const std::map<char, FMCTextColor> &col_map = profile->colorMap();

    auto it = col_map.find(color);
    int value = it != col_map.end() ? it->second : FMCTextColor::COLOR_WHITE;
    if (fontSmall) {
        value += 0x016b;
    }

    return {static_cast<uint8_t>(value & 0xFF), static_cast<uint8_t>((value >> 8) & 0xFF)};
}

char ProductFMC::getPageCharacter(std::vector<std::vector<char>> &page, int line, int pos) {
    if (line < 0 || line >= static_cast<int>(page.size()) || line >= ProductFMC::PageLines) {
        return 0;
    }

    if (pos < 0 || pos >= ProductFMC::PageCharsPerLine) {
        return 0;
    }

    pos = pos * ProductFMC::PageBytesPerChar;
    return page[line][pos + ProductFMC::PageBytesPerChar - 1];
}

void ProductFMC::writeLineToPage(std::vector<std::vector<char>> &page, int line, int pos, const std::string &text, char color, bool fontSmall) {
    if (line < 0 || line >= ProductFMC::PageLines) {
        Logger::getInstance()->debug("Not writing line %i: Line number is out of range!\n", line);
        return;
    }
    if (pos < 0 || pos + text.length() > ProductFMC::PageCharsPerLine) {
        Logger::getInstance()->debug("Not writing line %i: Position number (%i) is out of range!\n", line, pos);
        return;
    }
    if (text.length() > ProductFMC::PageCharsPerLine) {
        Logger::getInstance()->debug("Not writing line %i: Text is too long (%zu) for line.\n", line, text.length());
        return;
    }

    pos = pos * ProductFMC::PageBytesPerChar;
    for (size_t c = 0; c < text.length(); ++c) {
        page[line][pos + c * ProductFMC::PageBytesPerChar] = color;
        page[line][pos + c * ProductFMC::PageBytesPerChar + 1] = fontSmall;
        page[line][pos + c * ProductFMC::PageBytesPerChar + ProductFMC::PageBytesPerChar - 1] = text[c];
    }
}

void ProductFMC::clearDisplay() {
    page = std::vector<std::vector<char>>(ProductFMC::PageLines, std::vector<char>(ProductFMC::PageBytesPerLine, ' '));

    // One full blank page (white space cells) through the paced path.
    std::vector<uint8_t> cells;
    cells.reserve(ProductFMC::PageLines * ProductFMC::PageCharsPerLine * 3);
    for (unsigned int i = 0; i < ProductFMC::PageLines * ProductFMC::PageCharsPerLine; ++i) {
        cells.insert(cells.end(), {0x42, 0x00, ' '});
    }
    sendTextPage(std::move(cells));

    // The device no longer shows what `page` holds, so the next updatePage()
    // must repaint even when no display dataref changed.
    lastUpdateCycle = 0;
}

void ProductFMC::setFont(FontVariant preferredVariant, bool force) {
    std::string fontPreference = AppState::getInstance()->readPreference("FMCFont", "default");

    if (fontPreference == "no_font") {
        return;
    }

    preferredFontVariant = preferredVariant;

    FMCScreenLayout layout = FMCHardwareMapping::ScreenLayoutForHardware(hardwareType);

    bool shouldLoadDefaultFont = fontPreference == "default";
    if (!shouldLoadDefaultFont && !Font::IsCustomFontAvailable(fontPreference)) {
        Logger::getInstance()->critical("Font file not found for font '%s', using the plugin font for now; the selection is kept\n", fontPreference.c_str());
        shouldLoadDefaultFont = true;
    }

    // A font is several hundred packets, and profile loads repeat on aircraft and
    // scenery changes, so without this the same font is uploaded several times per
    // flight. The key identifies what actually reaches the device: the font that
    // will be sent plus the cell geometry it is rebuilt for. It tracks the
    // fallbacks below so a later attempt with a working file still uploads.
    std::string fontId = shouldLoadDefaultFont ? "variant:" + std::to_string(static_cast<int>(preferredVariant)) : fontPreference;
    auto fontKeyFor = [&layout](const std::string &id) {
        return id + "|" + std::to_string(layout.characterWidth) + "x" + std::to_string(layout.characterHeight);
    };
    if (!force && fontKeyFor(fontId) == uploadedFontKey) {
        Logger::getInstance()->debug("Font '%s' is already on the device, skipping upload\n", uploadedFontKey.c_str());
        return;
    }

    std::vector<std::vector<unsigned char>> font = {};
    if (!shouldLoadDefaultFont) {
        font = Font::GlyphData(fontPreference, identifierByte, hardwareType);
        if (font.empty()) {
            Logger::getInstance()->critical("Failed to load font data for font '%s', falling back to the plugin font; the selection is kept\n", fontPreference.c_str());
        }
    }

    if (font.empty()) {
        fontId = "variant:" + std::to_string(static_cast<int>(preferredVariant));
        font = Font::GlyphData(preferredVariant, identifierByte, hardwareType);
    }

    if (font.empty()) {
        Logger::getInstance()->critical("No font data available, leaving the current device font in place. Is the fonts/ directory present next to the plugin?\n");
        return;
    }

    // Apply the SimAppPro "Screen Layout" for the connected hardware so the 14 display
    // rows line up with the physical LSK keys. ResizeCellHeight is best-effort: it
    // no-ops at the authored height (MCDU 29) and leaves `font` untouched if it cannot
    // parse the structure, so we always send whatever we have.
    Font::ResizeCellHeight(font, layout.characterHeight, layout.characterWidth);

    uploadedFontKey = fontKeyFor(fontId);
    Logger::getInstance()->info("Uploading font '%s' (%zu packets)\n", uploadedFontKey.c_str(), font.size());
    queueFontUpload(std::move(font), layout.x, layout.y);
}

void ProductFMC::setScreenLayout(FontVariant variant, unsigned char characterHeight, unsigned char characterWidth, unsigned char x, unsigned char y) {
    preferredFontVariant = variant;
    std::vector<std::vector<unsigned char>> font = Font::GlyphData(variant, identifierByte, hardwareType);
    if (font.empty()) {
        Logger::getInstance()->critical("setScreenLayout: failed to load font data\n");
        return;
    }

    if (!Font::ResizeCellHeight(font, characterHeight, characterWidth)) {
        return;
    }

    // Record the geometry that is actually on the device, not the hardware default,
    // so a following setFont() for the hardware layout is not skipped as a duplicate.
    uploadedFontKey = "variant:" + std::to_string(static_cast<int>(variant)) + "|" + std::to_string(characterWidth) + "x" + std::to_string(characterHeight);

    // Screen position belongs with the character size: applied after the same upload.
    queueFontUpload(std::move(font), x, y);
}

void ProductFMC::setScreenPosition(unsigned char x, unsigned char y) {
    // SAP "Screen Layout Settings" position update: one 0x2a packet carrying the
    // 0x18 text-grid block (25 bytes) + COMMIT (17 bytes) = 42 = 0x2a.
    // left = x + 36, top = y + 20 (verified from SAP captures).
    std::vector<unsigned char> packet(64, 0);
    packet[0] = 0xf0;
    packet[1] = 0x00;
    packet[2] = 0x00; // sequence (tolerant)
    packet[3] = 0x2a; // TYPE = 42 meaningful bytes

    // 0x18 grid block at payload offset 0 (packet byte 4)
    unsigned char *p = packet.data() + 4;
    p[ 0] = identifierByte; p[ 1] = 0xbb; p[ 2] = 0x00; p[ 3] = 0x00;
    p[ 4] = 0x18;           p[ 5] = 0x01; p[ 6] = 0x00; p[ 7] = 0x00;
    p[ 8] = 0x00; p[ 9] = 0x00; p[10] = 0x00; p[11] = 0x00; // addr (tolerant = 0)
    p[12] = 0x00;
    p[13] = 0x08; p[14] = 0x00; p[15] = 0x00; p[16] = 0x00; // payload length = 8
    p[17] = static_cast<unsigned char>(36 + x); p[18] = 0x00; // left as LE uint16
    p[19] = static_cast<unsigned char>(20 + y); p[20] = 0x00; // top as LE uint16
    p[21] = 0x0e; p[22] = 0x00; p[23] = 0x18; p[24] = 0x00; // 14 cols, 24 rows

    // COMMIT block at payload offset 25 (packet byte 29)
    unsigned char *c = packet.data() + 29;
    c[ 0] = identifierByte; c[ 1] = 0xbb; c[ 2] = 0x00; c[ 3] = 0x00;
    c[ 4] = 0x05;           c[ 5] = 0x01; c[ 6] = 0x00; c[ 7] = 0x00;
    c[ 8] = 0x00; c[ 9] = 0x00; c[10] = 0x00; c[11] = 0x00; // addr
    c[12] = 0x01; c[13] = 0x00; c[14] = 0x00; c[15] = 0x00; c[16] = 0x00;

    writeData(packet);
}

void ProductFMC::showBackground(FMCBackgroundVariant variant) {
    std::vector<uint8_t> data;

    switch (variant) {
        case FMCBackgroundVariant::GRAY:
            data = {0xf0, 0x00, 0x02, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0x53, 0x20, 0x07, 0x00};
            break;

        case FMCBackgroundVariant::BLACK:
            data = {0xf0, 0x00, 0x03, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0xfd, 0x24, 0x07, 0x00};
            break;

        case FMCBackgroundVariant::RED:
            data = {0xf0, 0x00, 0x04, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0x55, 0x29, 0x07, 0x00};
            break;

        case FMCBackgroundVariant::GREEN:
            data = {0xf0, 0x00, 0x06, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0xad, 0x95, 0x09, 0x00};
            break;

        case FMCBackgroundVariant::BLUE:
            data = {0xf0, 0x00, 0x07, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0xa7, 0x9b, 0x09, 0x00};
            break;

        case FMCBackgroundVariant::YELLOW:
            data = {0xf0, 0x00, 0x08, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0x09, 0xa1, 0x09, 0x00};
            break;

        case FMCBackgroundVariant::PURPLE:
            data = {0xf0, 0x00, 0x09, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0x05, 0xa7, 0x09, 0x00};
            break;

        case FMCBackgroundVariant::WINCTRL_LOGO:
            data = {0xf0, 0x00, 0x0a, 0x12, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x01, 0x00, 0x00, 0xd4, 0xac, 0x09, 0x00};
            break;

        default:
            return;
    }

    std::vector<uint8_t> extra = {
        0x00, 0x01, 0x00, 0x00, 0x00, static_cast<uint8_t>(0x0c + (int) variant), 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    data.insert(data.end(), extra.begin(), extra.end());

    writeData(data);
}

void ProductFMC::setAllLedsEnabled(bool enable) {
    unsigned char start = FMCLed::_PFP_START;
    unsigned char end = FMCLed::_PFP_END;

    if (hardwareType == FMCHardwareType::HARDWARE_MCDU) {
        start = FMCLed::_MCDU_START;
        end = FMCLed::_MCDU_END;
    }

    for (unsigned char i = start; i <= end; ++i) {
        FMCLed led = static_cast<FMCLed>(i);
        setLedBrightness(led, enable ? 1 : 0);
    }
}

void ProductFMC::setLedBrightness(FMCLed led, uint8_t brightness) {
    if (led > FMCLed::OVERALL_LEDS_BRIGHTNESS && hardwareType == FMCHardwareType::HARDWARE_MCDU && led >= FMCLed::_PFP_START && led <= FMCLed::_PFP_END) {
        // Tried setting a PFP led on MCDU hardware, ignore.
        return;
    } else if (led > FMCLed::OVERALL_LEDS_BRIGHTNESS && hardwareType != FMCHardwareType::HARDWARE_MCDU && led >= FMCLed::_MCDU_START && led <= FMCLed::_MCDU_END) {
        // Tried setting a MCDU led on PFP hardware, ignore.
        return;
    }

    if (led == FMCLed::BACKLIGHT) {
        brightness = backlight.resolve(0, brightness);
    }

    auto it = lastLedBrightness.find(led);
    if (it != lastLedBrightness.end() && it->second == brightness) {
        return;
    }
    lastLedBrightness[led] = brightness;

    writeData({0x02, identifierByte, 0xbb, 0x00, 0x00, 0x03, 0x49, led, brightness, 0x00, 0x00, 0x00, 0x00, 0x00});
}

void ProductFMC::setDeviceVariant(FMCDeviceVariant variant) {
    if (deviceVariant == variant) {
        return;
    }

    writeData({0x02, identifierByte, 0xbb, 0x00, 0x00, 0x04, 0x05, 0xcc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00});
    writeData({0x02, identifierByte, 0xbb, 0x00, 0x00, 0x08, 0x06, 0xcc, 0x00, 0x00, 0x01, static_cast<uint8_t>(variant), 0xff, 0xff});

    // Mark as not ready. The firmware reprogramming causes the device to
    // physically disconnect and reconnect under a different USB product ID.
    // The OS removal callback (macOS) or poll (Windows) handles full cleanup;
    // calling disconnect() here would null hidDevice and break the callback's
    // device-lookup by handle, causing the old menu entry to leak.
    profileReady = false;
}

void ProductFMC::reloadFontsMenu() {
    if (menuItemId < 0) {
        return;
    }

    if (fontsMenuItemId >= 0) {
        PluginsMenu::getInstance()->removeItem(fontsMenuItemId);
        fontsMenuItemId = -1;
    }

    std::vector<std::string> customFontFiles = Font::ReadCustomFontFiles();
    std::string fmcFontPreference = AppState::getInstance()->readPreference("FMCFont", "default");
    std::vector<MenuItem> fontMenuItems = {
        {
            .name = "Managed by plugin",
            .checked = fmcFontPreference == "default",
            .content = [this](int itemId) {
                AppState::getInstance()->writePreference("FMCFont", "default");
                PluginsMenu::getInstance()->uncheckSubmenuSiblings(itemId);
                PluginsMenu::getInstance()->setItemChecked(itemId, true);

                setFont(preferredFontVariant, true);
                updatePage(true);
            },
        },
        {
            .name = "No custom font (reconnect USB to apply)",
            .checked = fmcFontPreference == "no_font",
            .content = [this](int itemId) {
                AppState::getInstance()->writePreference("FMCFont", "no_font");
                PluginsMenu::getInstance()->uncheckSubmenuSiblings(itemId);
                PluginsMenu::getInstance()->setItemChecked(itemId, true);

                // No font updating - expect USB reconnect to clear the custom font.
            },
        },
        MenuItem::Separator(),
        {
            .name = "Reload font list",
            .checked = false,
            .content = [this](int itemId) {
                reloadFontsMenu();
            },
        },
    };

    if (customFontFiles.size() > 0) {
        fontMenuItems.push_back(MenuItem::Separator());

        for (const std::string &fontFile : customFontFiles) {
            fontMenuItems.push_back(
                {
                    .name = Font::DisplayNameForFile(fontFile),
                    .checked = fmcFontPreference == fontFile,
                    .content = [this, fontFile](int itemId) {
                        AppState::getInstance()->writePreference("FMCFont", fontFile);
                        PluginsMenu::getInstance()->uncheckSubmenuSiblings(itemId);
                        PluginsMenu::getInstance()->setItemChecked(itemId, true);

                        setFont(preferredFontVariant, true);
                        updatePage(true);
                    },
                });
        }
    }

    fontsMenuItemId = PluginsMenu::getInstance()->addItem("Display font", fontMenuItems, false, menuItemId);
}
