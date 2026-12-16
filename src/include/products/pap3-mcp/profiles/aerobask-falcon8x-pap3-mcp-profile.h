#ifndef AEROBASK_FALCON8X_PAP3MCP_PROFILE_H
#define AEROBASK_FALCON8X_PAP3MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class AerobaskFalcon8XPAP3MCPProfile : public PAP3MCPAircraftProfile {
    private:
        int headingPreselectDeg = 0;
        bool headingPreselectKnown = false;
        int altitudePreselectFt = 0;
        bool altitudePreselectKnown = false;
        std::optional<int> lastAltitudeDialFt;

        static bool isHeadingModeEngaged();
        void bindHeadingStep(const char *command, int direction);
        void bindHeadingSync();
        void syncHeadingPreselect();
        static bool isAltitudeHoldEngaged();
        void bindAltitudeStep(const char *command, int direction);
        void syncAltitudePreselect();

    public:
        AerobaskFalcon8XPAP3MCPProfile(ProductPAP3MCP *product);

        static bool IsEligible();

        const std::vector<std::string> &displayDatarefs() const override;
        const std::unordered_map<uint16_t, PAP3MCPButtonDef> &buttonDefs() const override;
        const std::vector<PAP3MCPEncoderDef> &encoderDefs() const override;
        void updateDisplayData(PAP3MCPDisplayData &data) override;
        void buttonPressed(const PAP3MCPButtonDef *button, XPLMCommandPhase phase) override;
        void encoderRotated(const PAP3MCPEncoderDef *encoder, int8_t delta) override;
        void handleSwitchChanged(uint8_t byteOffset, uint8_t bitMask, bool state) override;
};

#endif
