#ifndef PRODUCT_FCUEFIS_H
#define PRODUCT_FCUEFIS_H

#include "fcu-efis-aircraft-profile.h"
#include "backlight-override.h"
#include "usbdevice.h"

#include <array>
#include <deque>
#include <map>
#include <set>

class ProductFCUEfis : public USBDevice {
    private:
        uint8_t packetNumber = 1;
        FCUEfisAircraftProfile *profile = nullptr;
        int menuItemId = -1;
        BacklightOverride backlight{productId};
        FCUDisplayData displayData;
        int lastUpdateCycle = 0;
        int displayUpdateFrameCounter = 0;
        std::set<int> pressedButtonIndices;
        std::map<std::string, int> selectorPositions;
        std::map<int, uint8_t> lastLedBrightness;

        uint64_t lastButtonStateLo = 0;
        uint32_t lastButtonStateHi = 0;

        static constexpr int EncoderCount = 6;
        std::array<uint16_t, EncoderCount> lastEncoderCounts{};
        std::array<bool, EncoderCount> encoderCountsVerified{};
        std::array<int, EncoderCount> unverifiedCountBalance{};
        std::array<int, EncoderCount> unverifiedPulseCount{};
        std::array<int, EncoderCount> encoderQuietReports{};
        std::array<std::deque<uint16_t>, EncoderCount> pendingEncoderClicks;
        bool encoderCountsValid = false;

        void setProfileForCurrentAircraft();
        void processEncoderCounts(const uint8_t *report, int reportLength, uint64_t buttonsLo, uint32_t buttonsHi);
        void releasePendingEncoderClicks();
        void clearPendingEncoderClicks();
        bool isCountedEncoderButton(uint16_t hardwareButtonIndex) const;
        void handleButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count = 1);

    public:
        ProductFCUEfis(HIDDeviceHandle hidDevice, uint16_t vendorId, uint16_t productId, std::string vendorName, std::string productName);
        ~ProductFCUEfis();

        static constexpr unsigned char FCUIdentifierByte = 0x10;
        static constexpr unsigned char EfisRightIdentifierByte = 0x0E;
        static constexpr unsigned char EfisLeftIdentifierByte = 0x0D;

        const char *classIdentifier() override;
        const char *activeProfileName() const override;
        bool connect() override;
        void update() override;
        void blackout() override;
        void didReceiveData(int reportId, uint8_t *report, int reportLength) override;
        void didReceiveButton(uint16_t hardwareButtonIndex, bool pressed, uint8_t count = 1) override;
        void forceStateSync() override;

        void updateDisplays(bool force = true);

        void setAllLedsEnabled(bool enable);
        void setLedBrightness(FCUEfisLed led, uint8_t brightness);

        void initializeDisplays();
        void clearDisplays();
        void sendFCUDisplay(const std::string &speed, const std::string &heading, const std::string &altitude, const std::string &vs);
        void sendEfisDisplayWithFlags(EfisDisplayValue *data, bool isRightSide);
};

#endif
