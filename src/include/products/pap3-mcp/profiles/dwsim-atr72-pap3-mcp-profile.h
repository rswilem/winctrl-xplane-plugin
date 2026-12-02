#ifndef DWSIM_ATR72_PAP3_MCP_PROFILE_H
#define DWSIM_ATR72_PAP3_MCP_PROFILE_H

#include "pap3-mcp-aircraft-profile.h"

#include <string>
#include <unordered_map>
#include <vector>

class DWSimATR72PAP3MCPProfile : public PAP3MCPAircraftProfile {
    private:
        bool hwFDCaptOn = false;
        bool hwFDFoOn = false;

    public:
        DWSimATR72PAP3MCPProfile(ProductPAP3MCP *product);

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
