#ifndef PRODUCT_FMC_H
#define PRODUCT_FMC_H

#include "fmc-aircraft-profile.h"
#include "font.h"
#include "backlight-override.h"
#include "usbdevice.h"

#include <chrono>
#include <map>
#include <set>

class ProductFMC : public USBDevice {
    private:
        FMCAircraftProfile *profile = nullptr;
        std::vector<std::vector<char>> page;
        int lastUpdateCycle = 0;
        int displayUpdateFrameCounter = 0;
        // Display datarefs missing from the cache at the last updatePage(); -1 before the first count.
        int lastUncachedCount = -1;
        std::set<int> pressedButtonIndices;
        uint64_t lastButtonStateLo = 0;
        uint32_t lastButtonStateHi = 0;
        // Last brightness written per LED. Profiles drive brightness from
        // continuously jittering datarefs (e.g. ToLiss *_Raw), so unchanged
        // values must not become USB packets.
        std::map<uint8_t, uint8_t> lastLedBrightness;
        int menuItemId = -1;
        BacklightOverride backlight{productId};
        int fontsMenuItemId = -1;
        FontVariant preferredFontVariant = FontVariant::Default;

        // Identity of the font currently on the device: preference + variant +
        // cell geometry. setFont skips the upload when this already matches, so
        // the repeated profile loads on an aircraft/scenery change cost nothing.
        // Empty means "nothing uploaded yet"; cleared on connect().
        std::string uploadedFontKey = {};

        // Display handshake. The firmware needs ~40 ms to render a 0xF2 page and
        // ~28 ms for refreshLCD, and wedges when new text or drawing arrives
        // sooner (glyph pages hang it until a power cycle). Each page is followed
        // by an acked getCDUScreenLogicVersion (0x11b), each drawing by an acked
        // refreshLCD (0x103); the device answers once done, in order. Nothing new
        // is sent until that reply, or a timeout.
        bool displayAckPending = false;
        uint16_t displayAckFid = 0;
        std::chrono::steady_clock::time_point displayAckSentAt{};
        std::chrono::milliseconds displayAckTimeout{0};
        int displayAckTimeouts = 0;
        bool pendingForcedPageUpdate = false;
        // Latest page held back while the display is busy (latest wins).
        std::vector<uint8_t> deferredTextPage;

        // Queued lcdFillRect/colour blocks, sent by presentDrawing().
        std::vector<uint8_t> drawStream;
        uint32_t drawFillColor = 0; // ARGB last sent to the device
        bool drawFillColorKnown = false;

        bool drawingPageActive = false;

        std::vector<std::vector<unsigned char>> pendingFontPackets;
        bool pendingFontFinish = false;
        unsigned char pendingScreenX = 0;
        unsigned char pendingScreenY = 0;

        void sendTextPage(std::vector<uint8_t> cells);
        void writeTextReports(const std::vector<uint8_t> &cells);
        void sendDrawingPage(const std::vector<std::vector<char>> &p);
        void appendArgbBlock(std::vector<uint8_t> &stream, uint16_t fid, uint32_t argb);
        void appendFillBlock(std::vector<uint8_t> &stream, uint16_t x, uint16_t y, uint16_t w, uint16_t h);
        bool displayGateOpen();
        bool displayReady();
        void sendDisplaySync();
        void serviceDisplay();
        void queueFontUpload(std::vector<std::vector<unsigned char>> font, unsigned char x, unsigned char y);
        void waitForDisplayGate();
        bool isDisplayAck(const uint8_t *report, int reportLength) const;
        void appendCommandBlock(std::vector<uint8_t> &stream, uint16_t fid, const uint8_t *data, uint32_t length, bool respond);
        void sendCommandStream(const std::vector<uint8_t> &stream);
        void expectDisplayAck(uint16_t fid);

        void draw(const std::vector<std::vector<char>> *pagePtr = nullptr);
        std::pair<uint8_t, uint8_t> dataFromColFont(char color, bool fontSmall = false);

        void setProfileForCurrentAircraft();

        // SimAppPro "Screen Position": the top-left corner of the screen content.
        // Sends one 0x2a packet carrying the 0x18 grid block with left = 36+x,
        // top = 20+y. Always applied as part of setScreenLayout (X/Y belong with the
        // character size).
        void setScreenPosition(unsigned char x, unsigned char y);

    public:
        ProductFMC(HIDDeviceHandle hidDevice, uint16_t vendorId, uint16_t productId, std::string vendorName, std::string productName, FMCHardwareType hardwareType, FMCDeviceVariant variant, unsigned char identifierByte);
        ~ProductFMC();

        static constexpr unsigned int PageLines = 14; // Header + 6 * label + 6 * cont + textbox
        static constexpr unsigned int PageCharsPerLine = 24;
        static constexpr unsigned int PageBytesPerChar = 3;
        static constexpr unsigned int PageBytesPerLine = PageCharsPerLine * PageBytesPerChar;
        FMCHardwareType hardwareType;
        const unsigned char identifierByte;
        const FMCDeviceVariant deviceVariant;

        const char *classIdentifier() override;
        const char *activeProfileName() const override;
        // Submenu id of this device's Plugins menu entry, for profiles that add
        // their own items to it. -1 before connect().
        int deviceMenuItemId() const {
            return menuItemId;
        }
        bool connect() override;
        void unloadProfile();
        void update() override;
        void blackout() override;
        void updatePage(bool forceUpdate = false);
        void didReceiveData(int reportId, uint8_t *report, int reportLength) override;
        void didReceiveButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count = 1) override;

        char getPageCharacter(std::vector<std::vector<char>> &page, int line, int pos);
        void writeLineToPage(std::vector<std::vector<char>> &page, int line, int pos, const std::string &text, char color, bool fontSmall = false);
        // Uploads the font for the current preference and hardware. Skipped when the
        // same font at the same cell geometry is already on the device; pass force to
        // re-send anyway (menu picks, so a manual selection always reaches the device).
        void setFont(FontVariant preferredVariant, bool force = false);

        // Apply the SimAppPro "Screen Layout Settings" as one unit: Character Size
        // (width x height of each character) plus Screen Position (top-left x/y). Used
        // for PFP devices whose 14 display rows must line up with the physical LSK keys.
        // Defaults are the MCDU spec (character 23 x 29, position 16/17).
        void setScreenLayout(FontVariant variant, unsigned char characterHeight = 29, unsigned char characterWidth = 23, unsigned char x = 16, unsigned char y = 17);

        void setAllLedsEnabled(bool enable);
        void setLedBrightness(FMCLed led, uint8_t brightness);

        void clearDisplay();
        void showBackground(FMCBackgroundVariant variant);

        // Pixel drawing (verified on the MCDU, 2026-10-31). Fills go to a back buffer
        // that keeps its content across presents and sits under the text layer;
        // nothing shows until presentDrawing(). Coordinates are in the 640x480 LCD
        // space; the visible area starts ~20 px in from each edge. The screen init
        // (connect) clears all drawings.
        static constexpr uint16_t ScreenWidth = 640;
        static constexpr uint16_t ScreenHeight = 480;
        void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t r, uint8_t g, uint8_t b);
        // Sends the queued fills plus an acked refreshLCD. False while the display is
        // still busy with the previous page or drawing: call again next frame.
        bool presentDrawing();
        bool hasPendingDrawing() const {
            return !drawStream.empty();
        }

        void setDeviceVariant(FMCDeviceVariant variant);

        void reloadFontsMenu();
};

#endif
